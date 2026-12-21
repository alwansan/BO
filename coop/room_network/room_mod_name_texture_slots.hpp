// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "kernel/kernel.h"
#include "kernel/memory.h"
#include "gpu/texture.h"
#include "room_mod_name_texture.hpp"
#include <cstring>
#include <thread>

namespace blackcoop {
// Three fixed mod-owned texture slots, reserved on the backend owner thread
// before the first original draw can populate address-keyed target caches.
// The caller must establish that timing; allocation alone is not proof.
// No automatic release or recycling of addresses into the game's allocator.
// This class does not submit draws, select peers, or prove a live camera.
class ModNameTextureSlots {
  static constexpr uint32_t Capacity=768u*64u*4u;
  struct Slot {
    uint32_t header=0,data=0,format=0,size=0,bytes=0;
    uint64_t lastUse=0;
  };
  gpu::Backend* const backend_;
  const std::thread::id owner_=std::this_thread::get_id();
  std::array<Slot,3> slots_{};
  uint64_t present_=1;
  bool unchanged(const Slot& s,const ModNameTexture& t)const{
    return s.bytes==t.bgra.size()&&s.format==t.format&&s.size==t.size&&
        std::memcmp(kernel::HostPtr(s.data),t.bgra.data(),t.bgra.size())==0;
  }
  bool reserved_=false,retired_=false;
  bool owner()const noexcept{return owner_==std::this_thread::get_id();}
  void release()noexcept{
    for(auto& s:slots_){
      if(s.header)mem::FreeSystem(s.header);
      if(s.data)mem::FreeContiguous(s.data);
      s={};
    }
  }
  static bool valid(const ModNameTexture& t)noexcept{
    if(t.width<3||t.width>768||t.height<3||t.height>64||
       t.pitch!=((t.width*4u+63u)&~63u)||t.bgra.size()!=size_t(t.pitch)*t.height||
       t.bgra.size()>Capacity||t.format!=((0x12u<<8)|(2u<<4)|(1u<<16)))return false;
    return t.size==((t.width-1)|((t.height-1)<<12)|((t.pitch/64-1)<<24));
  }
public:
  explicit ModNameTextureSlots(gpu::Backend& b):backend_(&b){}
  ModNameTextureSlots(const ModNameTextureSlots&)=delete;
  ModNameTextureSlots& operator=(const ModNameTextureSlots&)=delete;
  bool ReserveBeforeFirstDraw(gpu::Backend& b){
    if(!owner()||backend_!=&b||retired_)return false;
    if(reserved_)return true;
    try{
      for(auto& s:slots_){
        s.data=mem::AllocContiguous(Capacity,0,0xffffffffu,4096);
        if(!s.data){release();return false;}
        s.header=mem::AllocSystem(20);
        if(!s.header){release();return false;}
        std::memset(kernel::HostPtr(s.header),0,20);
      }
      reserved_=true;return true;
    }catch(...){release();return false;}
  }
  // Read-only reuse never rewrites or dirties the backing texture.
  bool ReuseUnchanged(gpu::Backend& b,size_t slot,const ModNameTexture& t,uint32_t& header){
    if(!owner()||backend_!=&b||!reserved_||retired_||slot>=slots_.size()||!valid(t))return false;
    auto& s=slots_[slot];
    if(!unchanged(s,t))return false;
    s.lastUse=present_;header=s.header;return true;
  }
  // Only call AFTER the actual original backend.Present has been submitted
  // on this same owner thread. A fence alone, a new camera or a game tick
  // cannot establish a new texture-cache present. Do not call from JNI.
  bool ConfirmSubmittedPresent(gpu::Backend& b){
    if(!owner()||backend_!=&b||!reserved_||retired_||present_==UINT64_MAX)return false;
    try{
      const uint32_t fence=b.Fence();
      if(!fence)return false;
      b.WaitFence(fence);
      if(b.FencePending(fence))return false;
      ++present_;return true;
    }catch(...){return false;}
  }
  // A successful acquire conservatively counts as a use even if the
  // caller later rejects the draw. Bytes identical to the last upload
  // are safe to sample without rewriting even inside one present.
  bool Acquire(gpu::Backend& b,size_t slot,const ModNameTexture& t,uint32_t& header){
    if(!owner()||backend_!=&b||!reserved_||retired_||slot>=slots_.size()||!valid(t))return false;
    try{
      auto& s=slots_[slot];
      if(!unchanged(s,t)){
        if(s.lastUse==present_||b.Busy(s.header))return false;
        // Mark as consumed before any potentially failing SDK call.
        s.lastUse=present_;
        s.bytes=0;
        std::memcpy(kernel::HostPtr(s.data),t.bgra.data(),t.bgra.size());
        kernel::W32(s.header,0x40001u);
        kernel::W32(s.header+4,mem::PhysicalFromVirtual(s.data));
        kernel::W32(s.header+8,0);
        kernel::W32(s.header+12,t.format);kernel::W32(s.header+16,t.size);
        gpu::MarkDirty(s.header);
        s.format=t.format;s.size=t.size;s.bytes=uint32_t(t.bgra.size());
      }
      s.lastUse=present_;header=s.header;return true;
    }catch(...){return false;}
  }
  // Explicit test/teardown only: caller must have destroyed the backend,
  // not merely waited a fence. Do not release on room exit or scene change.
  void ReleaseAfterBackendStopped()noexcept{
    if(!owner()||retired_)return;
    release();reserved_=false;retired_=true;
  }
};
} // namespace blackcoop
