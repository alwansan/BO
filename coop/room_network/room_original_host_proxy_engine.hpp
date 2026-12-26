// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#include <array>
#include <memory>
#include <thread>
namespace blackcoop {
// Caller must bind this to its independently verified committed HOST scene
// and completed ORIGINAL kind-2 setup. This adapter never initializes actors.
struct OriginalHostProxyBinding {
 uint64_t scene=0;
 uint32_t world=0,physics=0,actor=0,serial=0,collider=0;
 bool setupComplete=false;
};
struct OriginalHostProxyHandle {
 OriginalHostProxyBinding binding{};uint32_t proxy=0;
};
// Pinned black_proxy_motion read windows. Matching links are necessary,
// never proof of allocation generations or solver retirement.
struct OriginalProxyMotion {
 std::array<uint32_t,3> links{};
 static constexpr std::array<uint32_t,3> bytes{0x10,0x5C,0xB0};
 bool operator==(const OriginalProxyMotion&)const noexcept=default;
 bool overlaps(uint32_t p,uint32_t size)const noexcept{
  for(unsigned i=0;i<3;i++)
   if(uint64_t(links[i])<uint64_t(p)+size&&uint64_t(p)<uint64_t(links[i])+bytes[i])return true;
  return false;
 }
 bool distinct(const OriginalProxyMotion& other)const noexcept{
  for(unsigned i=0;i<3;i++)if(overlaps(other.links[i],bytes[i]))return false;
  return true;
 }
};
inline uint32_t OriginalProxySlotBit(uint32_t physics,uint32_t proxy)noexcept{
 const uint64_t first=uint64_t(physics)+0x2320u;
 if(proxy<first||proxy>=first+20u*0x50u||(proxy-first)%0x50u)return 0;
 return 1u<<((proxy-first)/0x50u);
}
enum class OriginalProxyStatus {Rejected,Owned,Released,RolledBack,RollbackFailed,ScopeLost,OwnershipLost};
// Work48: DBBE0 can leave references in both body (+0, +0x54) and motion.
// Count aligned words pointing into the known 0x60 collider window only.
// This is a read-only observation, never a storage release condition.
struct OriginalRetiredColliderSurvey {
 bool observed=false;
 unsigned body=0,motion=0;
};
// IO contract: safe Read32/Read8/Span; Scene returns the LIVE independent
// committed host scene token; Call executes the real entry synchronously on
// this game thread, returning the C++ CallGuest result, NOT restored ctx.eax.
// No mutex: all operations, including construction/Handle, are game-thread only.

// Host-owned scene-lifetime record, deliberately shared by ALL additional
// original human actor adapters in one committed original engine scene.
// Not a per-adapter guard: dropping an adapter cannot erase an ambiguous
// engine CallGuest side effect. Keep this ledger alive beyond every adapter.
// No arbitrary Clear/Reset method: a new ledger requires PROVEN engine scene
// teardown, never only a network room/epoch change.
class OriginalProxySceneLedger {
 friend class OriginalHostProxyEngine;
 struct Entry {uint32_t actor=0, proxy=0;OriginalProxyMotion motion{};};
 enum class Pending {None,Acquire,Release};
 const std::thread::id thread_=std::this_thread::get_id();
 std::array<Entry,3> entries_{};
 uint64_t scene_=0;
 uint32_t world_=0,physics_=0,actor_=0,proxy_=0;
 Pending pending_=Pending::None;
 bool poisoned_=false;
 bool owner()const noexcept{return std::this_thread::get_id()==thread_;}
 bool same(const OriginalHostProxyBinding& b)const noexcept{
  return scene_&&scene_==b.scene&&world_==b.world&&physics_==b.physics;
 }
 bool bind(const OriginalHostProxyBinding& b)noexcept{
  if(!owner()||poisoned_||pending_!=Pending::None||
     !b.scene||!b.world||!b.physics||!b.actor||!b.setupComplete)return false;
  if(!scene_){scene_=b.scene;world_=b.world;physics_=b.physics;}
  return same(b);
 }
public:
 OriginalProxySceneLedger()=default;
 OriginalProxySceneLedger(const OriginalProxySceneLedger&)=delete;
 OriginalProxySceneLedger& operator=(const OriginalProxySceneLedger&)=delete;
 bool Quarantined()const noexcept{return owner()&&(poisoned_||pending_!=Pending::None);}
 unsigned ActiveCount()const noexcept{
  if(!owner())return 0;
  unsigned n=0;for(const auto& e:entries_)if(e.actor)++n;return n;
 }
 void Poison()noexcept{poisoned_=true;}
 bool HasOwned(const OriginalHostProxyBinding& b,uint32_t proxy)const noexcept{
  if(!owner()||poisoned_||pending_!=Pending::None||!same(b)||!proxy)return false;
  for(const auto& e:entries_)if(e.actor==b.actor&&e.proxy==proxy)return true;
  return false;
 }
  bool BeginAcquire(const OriginalHostProxyBinding& b,uint32_t freeSlots,uint32_t local)noexcept{
  if(!bind(b))return false;
  bool free=false;
  for(const auto& e:entries_){
   if(e.proxy&&(e.proxy==local||(freeSlots&OriginalProxySlotBit(physics_,e.proxy)))){
    poisoned_=true;return false;
   }
   if(e.actor==b.actor)return false;
   if(!e.actor)free=true;
  }
  if(!free)return false;
  actor_=b.actor;proxy_=0;pending_=Pending::Acquire;
  return true;
 }
 bool IndependentMotion(const OriginalProxyMotion& motion)const noexcept{
  if(!owner()||poisoned_||pending_!=Pending::Acquire)return false;
  for(const auto& e:entries_)if(e.actor&&!motion.distinct(e.motion))return false;
  return true;
 }
 bool ConfirmAcquire(const OriginalHostProxyBinding& b,uint32_t proxy,const OriginalProxyMotion& motion)noexcept{
  if(!owner()||poisoned_||pending_!=Pending::Acquire||!same(b)||
     actor_!=b.actor||!OriginalProxySlotBit(physics_,proxy)||!IndependentMotion(motion))return false;
  for(const auto& e:entries_)
   if(e.actor==b.actor||(e.proxy&&e.proxy==proxy))return false;
  for(auto& e:entries_)if(!e.actor){
   e={b.actor,proxy,motion};pending_=Pending::None;actor_=proxy_=0;return true;
  }
  return false;
 }
 bool ConfirmRolledBack(const OriginalHostProxyBinding& b)noexcept{
  if(!owner()||poisoned_||pending_!=Pending::Acquire||!same(b)||actor_!=b.actor)return false;
  pending_=Pending::None;actor_=proxy_=0;return true;
 }
 bool BeginRelease(const OriginalHostProxyBinding& b,uint32_t proxy)noexcept{
  if(!HasOwned(b,proxy))return false;
  actor_=b.actor;proxy_=proxy;pending_=Pending::Release;
  return true;
 }
 bool ConfirmRelease(const OriginalHostProxyBinding& b,uint32_t proxy)noexcept{
  if(!owner()||poisoned_||pending_!=Pending::Release||!same(b)||
     actor_!=b.actor||proxy_!=proxy)return false;
  for(auto& e:entries_)if(e.actor==b.actor&&e.proxy==proxy){
   e={};pending_=Pending::None;actor_=proxy_=0;return true;
  }
  return false;
 }
};
class OriginalHostProxyEngine {
 OriginalProxySceneLedger& ledger_;
 std::thread::id owner_=std::this_thread::get_id();
 OriginalHostProxyHandle handle_{};
 // Keep this allocating IO alive through release, including rollback.
 const void* allocatingIO_=nullptr;
 uint32_t localProxy_=0;
 OriginalProxyMotion localMotion_{},extraMotion_{};
 // A native call can have side effects even if it throws/returns false.
 // Once uncertain, never retry acquire/release without independently proven
 // engine cleanup. A new object instance is NOT proof the scene was cleaned.
 bool uncertain_=false;
 static bool range(uint32_t p,uint32_t n)noexcept{return p>=0x10000u&&uint64_t(p)+n<=0x100000000ull;}
 bool owner()const noexcept{return owner_==std::this_thread::get_id();}
 template<class IO>static bool scope(IO& io,const OriginalHostProxyBinding& b){
  uint32_t world=0,physics=0;
  return b.scene&&io.Scene()==b.scene&&range(b.world,0x5CC0)&&range(b.physics,0x2974)&&
   io.Span(b.world,0x5CC0)&&io.Span(b.physics,0x2974)&&
   io.Read32(0x2D45D4,world)&&world==b.world&&io.Read32(0x2D45F4,physics)&&physics==b.physics;
 }
 template<class IO>static bool actor(IO& io,const OriginalHostProxyBinding& b){
  uint32_t table=0,kind=0,serial=0,collider=0,pool=0;
  if(!b.setupComplete||!io.OwnsActor(b.actor,0x900)||!range(b.actor,0x900)||!io.Span(b.actor,0x900)||b.actor==b.world+0x30||
   !io.Read32(0x2D1980,pool)||!range(pool,0x8540))return false;
  // Never accept any address in the original NPC allocation, not just starts.
  if(uint64_t(b.actor)<uint64_t(pool)+0x8540&&uint64_t(b.actor)+0x900>pool)return false;
  // The original core spans 0x5CC0 (pinned PC original tick); none of its
  // embedded storage may masquerade as an independently owned shadow actor.
  if(uint64_t(b.actor)<uint64_t(b.world)+0x5CC0&&uint64_t(b.actor)+0x900>b.world)return false;
  // A forged kind-2 header inside the live physics allocator is not a
  // separately owned human. Reject every overlap, including interior spans.
  if(uint64_t(b.actor)<uint64_t(b.physics)+0x2974&&
     uint64_t(b.actor)+0x900>b.physics)return false;
  return io.Read32(b.actor,table)&&table==0x28CFE0&&io.Read32(b.actor+0xC4,kind)&&kind==2&&
   io.Read32(b.actor+0x374,serial)&&serial==b.serial&&
   io.Read32(b.actor+0x354,collider)&&collider==b.collider&&range(collider,0x60)&&io.Span(collider,0x60);
 }
 template<class IO>static bool readMotion(IO& io,const OriginalHostProxyBinding& b,
                                         uint32_t proxy,OriginalProxyMotion& result){
  if(!io.Span(proxy,0x50))return false;
  constexpr uint32_t offsets[]={0x34,0xC,0x58};
  uint32_t p=proxy;OriginalProxyMotion chain;
  for(unsigned i=0;i<3;i++){
   uint32_t link=0;
   const auto size=chain.bytes[i];
   if(!io.Read32(p+offsets[i],link)||(link&3u)||!range(link,size)||
      !io.Span(link,size)||chain.overlaps(link,size))return false;
   chain.links[i]=p=link;
  }
  if(chain.overlaps(b.physics+0x2320u,20u*0x50u+20u)||
     chain.overlaps(b.actor,0x900u)||chain.overlaps(b.world+0x30u,0x900u))return false;
  result=chain;return true;
 }
 // A retained row can be rebound even when its occupied byte never clears.
 // Only read links here: another player's allocator belongs to its own IO.
 template<class IO>bool peersCurrent(IO& io,const OriginalHostProxyBinding& b,uint32_t local)const{
  if(!ledger_.owner()||ledger_.poisoned_||!ledger_.same(b))return false;
  for(const auto& e:ledger_.entries_){
   if(!e.actor||e.actor==b.actor)continue;
   uint8_t occupied=0;uint32_t back=0,proxy=0;OriginalProxyMotion motion;
   if(!OriginalProxySlotBit(b.physics,e.proxy)||e.proxy==local||
      !io.Read8(b.physics+0x2960u+(e.proxy-b.physics-0x2320u)/0x50u,occupied)||!occupied||
      !io.Read32(e.proxy+0x30u,back)||back!=e.actor||
      !io.Read32(e.actor+0xB4u,proxy)||proxy!=e.proxy||
      !readMotion(io,b,proxy,motion)||motion!=e.motion||!motion.distinct(localMotion_))return false;
  }
  return true;
 }
 template<class IO>bool localLinksCurrent(IO& io,const OriginalHostProxyBinding& b,uint32_t local)const{
  uint32_t current=0;uint8_t taken=0;
  OriginalProxyMotion motion;
  return OriginalProxySlotBit(b.physics,local)&&
   io.Read32(b.world+0x30+0xB4,current)&&current==local&&
   io.Read8(b.physics+0x2960u+(current-b.physics-0x2320u)/0x50u,taken)&&taken&&
   readMotion(io,b,current,motion)&&motion==localMotion_&&peersCurrent(io,b,local);
 }
 template<class IO>bool localCurrent(IO& io,const OriginalHostProxyBinding& b)const{
  return allocatingIO_==std::addressof(io)&&localLinksCurrent(io,b,localProxy_);
 }
 template<class IO>bool owned(IO& io,const OriginalHostProxyHandle& h)const{
  const auto& b=h.binding;
  if(!OriginalProxySlotBit(b.physics,h.proxy)||!io.Span(h.proxy,0x50))return false;
  uint8_t flag=0;uint32_t back=0,proxy=0;
  OriginalProxyMotion motion;
  const uint32_t slot=(h.proxy-b.physics-0x2320u)/0x50u;
  return io.Read8(b.physics+0x2960u+slot,flag)&&flag!=0&&
   io.Read32(h.proxy+0x30,back)&&back==b.actor&&
   io.Read32(b.actor+0xB4,proxy)&&proxy==h.proxy&&
   localProxy_!=h.proxy&&localCurrent(io,b)&&
   readMotion(io,b,h.proxy,motion)&&motion==extraMotion_&&
   scope(io,b)&&io.OwnsActor(b.actor,0x900)&&io.Scene()==b.scene;
 }
 template<class IO>bool release(IO& io){
  uint32_t ignored=0;
  try{if(!io.Call(0xDBBE0,handle_.binding.physics,handle_.proxy,ignored))return false;}
  catch(...){return false;}
  const auto& b=handle_.binding;uint32_t proxy=1,back=1;uint8_t flag=1;
  // Do not dereference a previous world after the original call changes scope.
  if(!scope(io,b)||!actor(io,b))return false;
  const uint32_t slot=(handle_.proxy-b.physics-0x2320u)/0x50u;
  if(!io.Read32(b.actor+0xB4,proxy)||proxy||!io.Read32(handle_.proxy+0x30,back)||back||
   !io.Read8(b.physics+0x2960u+slot,flag)||flag||!localCurrent(io,b)||!scope(io,b)||!actor(io,b)||
   !io.OwnsActor(b.actor,0x900)||io.Scene()!=b.scene)return false;
  handle_={};allocatingIO_=nullptr;localProxy_=0;uncertain_=false;return true;
 }
public:
 explicit OriginalHostProxyEngine(OriginalProxySceneLedger& ledger):ledger_(ledger){}
 ~OriginalHostProxyEngine(){if(handle_.proxy||uncertain_)ledger_.Poison();}
 OriginalHostProxyEngine()=delete;
 OriginalHostProxyEngine(const OriginalHostProxyEngine&)=delete;
 OriginalHostProxyEngine& operator=(const OriginalHostProxyEngine&)=delete;
 OriginalHostProxyHandle Handle()const noexcept{return owner()?handle_:OriginalHostProxyHandle{};}
 // A positive result requires engine-lifecycle intervention, not a new retry.
 bool RequiresEngineCleanup()const noexcept{return owner()&&uncertain_;}
 template<class IO>OriginalProxyStatus Acquire(IO& io,const OriginalHostProxyBinding b){
  if(!owner()||uncertain_||handle_.proxy||!scope(io,b)||!actor(io,b))return OriginalProxyStatus::Rejected;
  uint32_t previous=0;if(!io.Read32(b.actor+0xB4,previous)||previous)return OriginalProxyStatus::Rejected;
  unsigned free=0;uint32_t expected=0,freeSlots=0,local=0;
  for(uint32_t i=0;i<20;i++){uint8_t flag=0;if(!io.Read8(b.physics+0x2960+i,flag))return OriginalProxyStatus::Rejected;
   if(!flag){freeSlots|=1u<<i;if(!expected)expected=b.physics+0x2320+i*0x50;++free;}}
  if(free<2||!expected||!io.Span(expected,0x50)||!scope(io,b)||!actor(io,b)||
   !io.Read32(b.actor+0xB4,previous)||previous||
   !io.Read32(b.world+0x30+0xB4,local)||!OriginalProxySlotBit(b.physics,local)||
   (freeSlots&OriginalProxySlotBit(b.physics,local))||
   !readMotion(io,b,local,localMotion_)||
   !scope(io,b)||!io.OwnsActor(b.actor,0x900)||io.Scene()!=b.scene)return OriginalProxyStatus::Rejected;
  // DF400 has no exhaustion guard. The free scan and call must run on the
  // original engine thread without yielding or concurrent engine allocation.
  // The original DF400 may allocate before its return value or failure.
  // Quarantine immediately before touching the engine; later failures must
  // not permit another DF400 against the possibly occupied slot.
  if(!ledger_.BeginAcquire(b,freeSlots,local))return OriginalProxyStatus::Rejected;
   allocatingIO_=std::addressof(io);localProxy_=local;
   if(!localCurrent(io,b)||!scope(io,b)||!actor(io,b)||io.Scene()!=b.scene){
    ledger_.Poison();return OriginalProxyStatus::Rejected;
   }
  uncertain_=true;
  uint32_t result=0;bool called=false;
  try{called=io.Call(0xDF400,b.physics,b.actor,result);}
  catch(...){return OriginalProxyStatus::OwnershipLost;}
  if(!scope(io,b))return OriginalProxyStatus::ScopeLost;
  uint32_t proxy=0;
  if(!actor(io,b)||!io.Read32(b.actor+0xB4,proxy))return OriginalProxyStatus::OwnershipLost;
  OriginalHostProxyHandle candidate{b,proxy};
  // A changed backlink alone cannot authorize destruction of an existing slot.
  if(proxy!=expected||!readMotion(io,b,proxy,extraMotion_)||!localMotion_.distinct(extraMotion_)||
     !ledger_.IndependentMotion(extraMotion_)||!owned(io,candidate))return OriginalProxyStatus::OwnershipLost;
  handle_=candidate;
  if(called&&(result&255u)==1u){
   if(!ledger_.ConfirmAcquire(b,proxy,extraMotion_)){ledger_.Poison();return OriginalProxyStatus::OwnershipLost;}
   uncertain_=false;return OriginalProxyStatus::Owned;
  }
  // Even a failed result may have acquired a native object. Release only an
  // exact same-scene slot whose owner/backlink is still exclusively ours.
  if(release(io)&&ledger_.ConfirmRolledBack(b))return OriginalProxyStatus::RolledBack;
  ledger_.Poison();uncertain_=true;return OriginalProxyStatus::RollbackFailed;
 }
 template<class IO>OriginalProxyStatus Release(IO& io){
  if(!owner()||uncertain_||!handle_.proxy)return OriginalProxyStatus::Rejected;
  if(allocatingIO_!=std::addressof(io)){
   uncertain_=true;ledger_.Poison();return OriginalProxyStatus::OwnershipLost;
  }
  if(!scope(io,handle_.binding)){uncertain_=true;ledger_.Poison();return OriginalProxyStatus::ScopeLost;}
  if(!actor(io,handle_.binding)||!owned(io,handle_)||
     !ledger_.HasOwned(handle_.binding,handle_.proxy)){
   uncertain_=true;ledger_.Poison();return OriginalProxyStatus::OwnershipLost;
  }
  const auto binding=handle_.binding;const uint32_t proxy=handle_.proxy;
  if(!ledger_.BeginRelease(binding,proxy))return OriginalProxyStatus::Rejected;
   // Even destructor failure/throw can release a proxy before reporting status.
    // Released covers the pool slot and backlinks only. The old solver body
    // and motion row can each retain collider references independently.
  uncertain_=true;
  if(release(io)&&ledger_.ConfirmRelease(binding,proxy))return OriginalProxyStatus::Released;
  ledger_.Poison();uncertain_=true;return OriginalProxyStatus::RollbackFailed;
 }
 // Opt-in only: the caller must supply a real lifetime for each readable
 // window, including after release. Page commitment is insufficient.
 template<class IO>OriginalProxyStatus ReleaseWithSurvey(IO& io,OriginalRetiredColliderSurvey& out)try{
  out={};
  if(!owner()||uncertain_||!handle_.proxy)return OriginalProxyStatus::Rejected;
  const auto h=handle_;
  const auto& b=h.binding;
  const auto chain=extraMotion_;
  const auto local=localProxy_;
  if(allocatingIO_!=std::addressof(io)||!ledger_.HasOwned(b,h.proxy)||
     !scope(io,b)||!actor(io,b)||!owned(io,h)||chain.overlaps(b.collider,0x60u)){
   ledger_.Poison();uncertain_=true;return OriginalProxyStatus::OwnershipLost;
  }
  const auto generations=[&]{
   return std::array<uint64_t,3>{io.WindowGeneration(chain.links[1],chain.bytes[1]),
    io.WindowGeneration(chain.links[2],chain.bytes[2]),io.WindowGeneration(b.collider,0x60u)};
  };
  const auto pins=generations();
  if(!pins[0]||!pins[1]||!pins[2])return OriginalProxyStatus::Rejected;
  const auto status=Release(io);
  if(status!=OriginalProxyStatus::Released)return status;
  const auto detachedNow=[&]{
   uint32_t proxy=0,back=0;uint8_t flag=1;
   const bool detached=!ledger_.Quarantined()&&!handle_.proxy&&!uncertain_&&scope(io,b)&&actor(io,b)&&
    io.Read32(b.actor+0xB4u,proxy)&&!proxy&&io.Read32(h.proxy+0x30u,back)&&!back&&
    io.Read8(b.physics+0x2960u+(h.proxy-b.physics-0x2320u)/0x50u,flag)&&!flag&&
    localLinksCurrent(io,b,local)&&scope(io,b)&&actor(io,b);
   if(!detached){ledger_.Poison();uncertain_=true;return false;}
   return true;
  };
  const auto current=[&]{
   if(!detachedNow())return false;
   const bool live=generations()==pins;
   // Even a declining provider may have changed the scene or actor links.
   return detachedNow()&&live;
  };
  OriginalRetiredColliderSurvey sample;
  // A failed sample can coincide with a lost backlink. Check both outcomes.
  const auto incomplete=[&]{
   current();
   return uncertain_?OriginalProxyStatus::OwnershipLost:status;
  };
  std::array<uint32_t,(0x5Cu+0xB0u)/4u> first{};
  for(unsigned pass=0;pass<2;++pass){
   if(!current())return uncertain_?OriginalProxyStatus::OwnershipLost:status;
   unsigned n=0;
   for(unsigned i=1;i<=2;++i){
    if(!io.Span(chain.links[i],chain.bytes[i]))return incomplete();
    for(uint32_t offset=0;offset<chain.bytes[i];offset+=4u,++n){
     uint32_t word=0;
     if(!io.Read32(chain.links[i]+offset,word))return incomplete();
     if(pass){if(word!=first[n])return incomplete();}
     else{
      first[n]=word;
      if(word>=b.collider&&word-b.collider<0x60u)++(i==1?sample.body:sample.motion);
     }
    }
   }
  }
  if(current()){sample.observed=true;out=sample;}
  return uncertain_?OriginalProxyStatus::OwnershipLost:status;
 }catch(...){
  // The native release may already have completed. Never repeat it.
  out={};ledger_.Poison();uncertain_=true;
  return OriginalProxyStatus::OwnershipLost;
 }
};
}
