// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Test the original backend lifecycle adapter with a synthetic queue.
// Actual slot storage and pixel reuse are separately exercised by WARP.
#include "room_mod_name_texture_lifetime.hpp"
#include <cassert>
#include <iostream>
struct Backend : gpu::Backend {
  unsigned presents=0;
  bool Init(uint32_t,uint32_t)override{return true;}
  void Clear(const gpu::State&,uint32_t,const uint8_t*,uint32_t,uint32_t,float,uint32_t)override{}
  void Draw(const gpu::State&,uint32_t,uint32_t,uint32_t,const uint8_t*)override{}
  void Copy(const gpu::Surface&,const gpu::Surface&,uint32_t,uint32_t,uint32_t)override{}
  void Present(const gpu::Surface&)override{++presents;}
  void Sync(uint32_t,uint32_t)override{}
  void SyncLate(uint32_t)override{}
  void Flush()override{}
  void SetGamma(const uint8_t*)override{}
};
struct Slots {
  static inline unsigned reserves=0,confirms=0,acquires=0;
  static inline bool reserveOk=true,confirmOk=true;
  static inline bool identical=false;
  bool ReuseUnchanged(gpu::Backend&,size_t,const blackcoop::ModNameTexture&,uint32_t& header){
    if(!identical)return false;
    header=17;return true;
  }
  Backend& backend;
  explicit Slots(gpu::Backend& b):backend(static_cast<Backend&>(b)){}
  bool ReserveBeforeFirstDraw(gpu::Backend& b){
    assert(&b==&backend&&!backend.presents);++reserves;return reserveOk;
  }
  bool ConfirmSubmittedPresent(gpu::Backend& b){
    assert(&b==&backend&&backend.presents);++confirms;return confirmOk;
  }
  bool Acquire(gpu::Backend& b,size_t,const blackcoop::ModNameTexture&,uint32_t& header){
    assert(&b==&backend);++acquires;header=17;return true;
  }
};
int main(){
  using namespace blackcoop;
  Backend b,foreign;
  ModNameTextureLifetime<Slots> life;
  ModNameTexture t;uint32_t h=0;
  assert(!life.Acquire(b,0,t,h));
  assert(life.ReserveAtBackendInit(b)&&life.ReserveAtBackendInit(b));
  assert(Slots::reserves==1&&!life.ReserveAtBackendInit(foreign));
  assert(!life.Acquire(foreign,0,t,h));
  assert(life.Acquire(b,0,t,h)&&h==17&&Slots::confirms==0);
  // Actual call order is checked by the source staging fixture. Here we
  // verify that note is not itself a wait, even for repeated presents.
  b.Present({});life.ObserveSubmittedPresent(b);
  b.Present({});life.ObserveSubmittedPresent(b);
  assert(Slots::confirms==0);
  Slots::confirmOk=false;
  assert(!life.Acquire(b,0,t,h)&&Slots::confirms==1&&Slots::acquires==1);
  Slots::confirmOk=true;
  assert(life.Acquire(b,0,t,h)&&Slots::confirms==2&&Slots::acquires==2);
  assert(life.Acquire(b,1,t,h)&&Slots::confirms==2&&Slots::acquires==3);
  life.ObserveSubmittedPresent(foreign);
  std::thread worker([&]{
    life.ObserveSubmittedPresent(b);
    uint32_t x=0;assert(!life.Acquire(b,0,t,x));
  });
  worker.join();
  assert(life.Acquire(b,0,t,h)&&Slots::confirms==2);
  ModNameTextureLifetime<Slots> unavailable;
  Backend failed;
  Slots::reserveOk=false;
  assert(!unavailable.ReserveAtBackendInit(failed));
  Slots::reserveOk=true;
  assert(!unavailable.ReserveAtBackendInit(failed)&&Slots::reserves==2);
  failed.Present({});unavailable.ObserveSubmittedPresent(failed);
  assert(!unavailable.Acquire(failed,0,t,h)&&Slots::confirms==2);
  b.Present({});life.ObserveSubmittedPresent(b);
  Slots::identical=true;h=0;
  assert(life.Acquire(b,0,t,h,true)&&h==17&&Slots::confirms==2);
  Slots::identical=false;
  assert(life.Acquire(b,0,t,h,true)&&Slots::confirms==2);
  b.Present({});life.ObserveSubmittedPresent(b);
  assert(life.Acquire(b,0,t,h,true)&&Slots::confirms==3);
  std::cout<<"MOD_NAME_TEXTURE_LIFETIME_PASS init-only reserve, deferred present confirmation, owner/backend isolation; synthetic only\n";
}
