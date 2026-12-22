// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Read-only guest values from authenticated HOST's REAL original NPC pool.
// Does NOT replace guest engine AI/health/objectives or prove a shared world.
#pragma once
#include "room_original_guest_launch_match_contract.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <thread>
namespace blackcoop {
struct OriginalNpcValue{
 uint8_t slot=255u,flags=0;
 int32_t x=0,y=0,z=0,healthCenti=0;
 bool operator==(const OriginalNpcValue&)const noexcept=default;
};
class OriginalGuestHostNpcInbox final {
 std::array<OriginalNpcValue,32> npcs_{};
 uint32_t epoch_=0,tick_=0;
 uint64_t receivedAt_=0;
 // Keep the last scoped acceptance time even when values are revoked.
 uint64_t scopedAcceptedAt_=0;
 uint32_t freshBudget_=350u;
 OriginalGuestLaunchMatchKey sourceScope_{};
 std::thread::id sourceThread_{};
 bool bound_=false;
 bool owner()const noexcept{
  return !bound_||sourceThread_==std::this_thread::get_id();
 }
public:
 // A temporarily unavailable read revokes values, not the signed tick
 // or scoped clock watermark.
 void InvalidateValues()noexcept{
  if(owner())receivedAt_=0;
 }
 void Clear()noexcept{
  if(!owner())return;
  npcs_={};epoch_=tick_=0;receivedAt_=scopedAcceptedAt_=0;
  freshBudget_=350u;sourceScope_={};
 }
 // [epoch,tick,count,(original host slot,xCm,yCm,zCm,hpCenti,dead)].
 // [0,0,0] immediately revokes an old trusted NPC world.
 bool Ingest(const int32_t* f,size_t n,uint64_t now)noexcept{
  if(!owner()||!f||n<3||n>195)return false;
  if(n==3&&f[0]==0&&f[1]==0&&f[2]==0){
   Clear();return true;
  }
  if(f[0]<=0||f[1]<=0||f[2]<0||f[2]>32||
     n!=3u+static_cast<size_t>(f[2])*6u||!now)return false;
  if(epoch_&&static_cast<uint32_t>(f[0])<epoch_)return false;
  if(receivedAt_&&now<receivedAt_)return false;
  std::array<OriginalNpcValue,32> next{};
  for(auto& e:next)e.slot=255u;
  int prev=-1;
  for(int32_t i=0;i<f[2];i++){
   size_t k=3u+static_cast<size_t>(i)*6u;
   int32_t slot=f[k];
   if(slot<=prev||slot<0||slot>=32||
      f[k+1]<-20000000||f[k+1]>20000000||
      f[k+2]<-20000000||f[k+2]>20000000||
      f[k+3]<-20000000||f[k+3]>20000000||
      f[k+4]<0||f[k+4]>1000000||
      f[k+5]<0||f[k+5]>1)return false;
   prev=slot;
   next[static_cast<size_t>(slot)]={
    static_cast<uint8_t>(slot),static_cast<uint8_t>(f[k+5]),
    f[k+1],f[k+2],f[k+3],f[k+4]};
  }
  if(epoch_==static_cast<uint32_t>(f[0])&&
     static_cast<uint32_t>(f[1])<=tick_)return false;
  if(!bound_){sourceThread_=std::this_thread::get_id();bound_=true;}
  npcs_=next;epoch_=static_cast<uint32_t>(f[0]);
  tick_=static_cast<uint32_t>(f[1]);receivedAt_=now;freshBudget_=350u;
  scopedAcceptedAt_=0;
  sourceScope_={}; // raw transport values are not local launch authority
  return true;
 }
 template<class Clock>
 bool IngestScoped(const OriginalGuestLaunchMatchKey& scope,
                   const int32_t* f,size_t n,uint64_t now,
                   uint32_t remainingMs,Clock&& clock)noexcept{
  if(!owner())return false;
  // A conflicting or invalid scoped poll revokes availability, not the
  // previous signed scope/tick/time watermarks. Raw Ingest remains unchanged.
  const auto reject=[&]()noexcept{receivedAt_=0;return false;};
  if(remainingMs>350u||!ValidOriginalGuestCanonicalScope(scope)||!f||n<3||
     f[0]<=0||static_cast<uint32_t>(f[0])!=scope.sceneEpoch)return reject();
  OriginalGuestHostNpcInbox candidate;
  if(!candidate.Ingest(f,n,now))return reject();
  // JNI and detached decoding spend the original receive budget.
  // Reject expiry/rollback before committing a tick or live values.
  const uint64_t checkedAt=clock();
  if(checkedAt<now||checkedAt-now>remainingMs)return reject();
  if(SameOriginalGuestCanonicalScope(scope,sourceScope_)){
   if(candidate.tick_<tick_||now<scopedAcceptedAt_)return reject();
   if(candidate.tick_==tick_){
    if(candidate.npcs_!=npcs_)return reject();
    return false; // exact duplicate never renews or revives values
   }
  }
  candidate.sourceScope_=scope;candidate.freshBudget_=remainingMs;
  candidate.scopedAcceptedAt_=now;
  *this=candidate;return true;
 }
 // Fixed-time adapter for source fixtures; live JNI supplies a fresh clock.
 bool IngestScoped(const OriginalGuestLaunchMatchKey& scope,
                   const int32_t* f,size_t n,uint64_t now,
                   uint32_t remainingMs=350u)noexcept{
  return IngestScoped(scope,f,n,now,remainingMs,[now]()noexcept{return now;});
 }
 bool MatchesSourceScope(const OriginalGuestLaunchMatchKey& scope)const noexcept{
  return owner()&&receivedAt_&&ValidOriginalGuestCanonicalScope(scope)&&
         SameOriginalGuestCanonicalScope(sourceScope_,scope);
 }
 // A detached frame is only usable while the exact accepted inbox still
 // owns it. Compare the stamp, local scope and values, not only its tick.
 bool SameAcceptedFrame(const OriginalGuestHostNpcInbox& captured,uint64_t now)const noexcept{
  return Fresh(now)&&captured.Fresh(now)&&epoch_==captured.epoch_&&
      tick_==captured.tick_&&receivedAt_==captured.receivedAt_&&
      freshBudget_==captured.freshBudget_&&
      SameOriginalGuestCanonicalScope(sourceScope_,captured.sourceScope_)&&
      npcs_==captured.npcs_;
 }
 bool Read(uint8_t slot,uint64_t now,OriginalNpcValue& out)const noexcept{
  if(!owner()||!bound_||!epoch_||!tick_||!receivedAt_||
     slot>=32||npcs_[slot].slot!=slot||
     now<receivedAt_||now-receivedAt_>freshBudget_)return false;
  out=npcs_[slot];return true;
 }
 uint32_t Tick()const noexcept{return owner()?tick_:0;}
 uint32_t Epoch()const noexcept{return owner()?epoch_:0;}
 bool Fresh(uint64_t now)const noexcept{
  return owner()&&bound_&&epoch_&&tick_&&receivedAt_&&
         now>=receivedAt_&&now-receivedAt_<=freshBudget_;
 }
};
// A host slot is not an original object identity. IO must independently
// corroborate the stable original identity and lifetime before mutation.
// No production resolver or original callback is enabled.
enum class OriginalNpcApplyStatus:uint8_t {
 Rejected, AlreadyApplied, WaitingForIdentity, Applied, Quarantined
};
class OriginalGuestNpcApplyBatch final {
 const std::thread::id thread_=std::this_thread::get_id();
 uint64_t scene_=0;uint32_t epoch_=0,lastTick_=0;
 bool poisoned_=false;
 struct Target {OriginalNpcValue value{};uint32_t actor=0;uint64_t generation=0;};
public:
 template<class IO>OriginalNpcApplyStatus Apply(IO& io,const OriginalGuestHostNpcInbox& inbox,
    uint64_t nativeScene,uint32_t signedEpoch,uint64_t now){
  return Apply(io,inbox,nativeScene,signedEpoch,now,[]()noexcept{return true;});
 }
 template<class IO,class Current>OriginalNpcApplyStatus Apply(IO& io,const OriginalGuestHostNpcInbox& inbox,
    uint64_t nativeScene,uint32_t signedEpoch,uint64_t now,const Current& authorized){
  if(thread_!=std::this_thread::get_id())return OriginalNpcApplyStatus::Rejected;
  if(poisoned_)return OriginalNpcApplyStatus::Quarantined;
  if(!nativeScene||!signedEpoch||inbox.Epoch()!=signedEpoch||!inbox.Fresh(now))
   return OriginalNpcApplyStatus::Rejected;
  if(scene_&&(scene_!=nativeScene||epoch_!=signedEpoch)){
   poisoned_=true;return OriginalNpcApplyStatus::Quarantined;
  }
  const auto tick=inbox.Tick();
  if(tick<=lastTick_)return OriginalNpcApplyStatus::AlreadyApplied;
  // Snapshot every value before calling an external resolver. An owner
  // thread callback may replace or revoke the source during preparation.
  const OriginalGuestHostNpcInbox captured=inbox;
  const auto current=[&]()noexcept{return inbox.SameAcceptedFrame(captured,now);};
  std::array<Target,32> targets{};unsigned count=0;
  bool attempted=false;
  const auto changed=[&]()noexcept{
   if(attempted){poisoned_=true;return OriginalNpcApplyStatus::Quarantined;}
   return OriginalNpcApplyStatus::Rejected;
  };
  try{
   if(io.OriginalScene()!=nativeScene)return OriginalNpcApplyStatus::Rejected;
   for(uint8_t slot=0;slot<32;++slot){
    OriginalNpcValue value{};
    if(!captured.Read(slot,now,value))continue;
    Target target{};target.value=value;
    if(!io.ResolveOriginalNpc(slot,target.actor,target.generation)||
       target.actor<0x10000u||!target.generation)
     return OriginalNpcApplyStatus::WaitingForIdentity;
    if(io.OriginalScene()!=nativeScene||!current())return changed();
    if(!io.StillOwnsOriginalNpc(slot,target.actor,target.generation))
     return OriginalNpcApplyStatus::WaitingForIdentity;
    if(io.OriginalScene()!=nativeScene||!current())return changed();
    for(unsigned j=0;j<count;++j)
     if(targets[j].actor==target.actor)return OriginalNpcApplyStatus::WaitingForIdentity;
    targets[count++]=target;
   }
   if(io.OriginalScene()!=nativeScene)return OriginalNpcApplyStatus::Rejected;
   for(unsigned i=0;i<count;++i){
    const auto& t=targets[i];
    if(!io.StillOwnsOriginalNpc(t.value.slot,t.actor,t.generation))
     return OriginalNpcApplyStatus::WaitingForIdentity;
    if(io.OriginalScene()!=nativeScene||!current())return changed();
   }
   for(unsigned i=0;i<count;++i){
    const auto& t=targets[i];
    if(io.OriginalScene()!=nativeScene||
       !io.StillOwnsOriginalNpc(t.value.slot,t.actor,t.generation)){
     if(!attempted)return OriginalNpcApplyStatus::WaitingForIdentity;
     poisoned_=true;return OriginalNpcApplyStatus::Quarantined;
    }
    // The identity probes may revoke the companion player frame or quorum.
    if(io.OriginalScene()!=nativeScene||!current()||!authorized())return changed();
    attempted=true;
    // Readback can race a scene replacement or a recycled actor generation.
    const auto live=[&]{
     return current()&&io.OriginalScene()==nativeScene&&
       io.StillOwnsOriginalNpc(t.value.slot,t.actor,t.generation)&&
       io.OriginalScene()==nativeScene&&current();
    };
    if(!io.ApplyOriginalNpc(t.actor,t.value)||
       !live()||!io.VerifyOriginalNpc(t.actor,t.value)||!live()){
     poisoned_=true;return OriginalNpcApplyStatus::Quarantined;
    }
   }
  }catch(...){
   if(attempted){poisoned_=true;return OriginalNpcApplyStatus::Quarantined;}
   return OriginalNpcApplyStatus::Rejected;
  }
  if(!current())return changed();
  scene_=nativeScene;epoch_=signedEpoch;lastTick_=tick;
  return OriginalNpcApplyStatus::Applied;
 }
 bool AfterVerifiedEngineTeardown(bool verified)noexcept{
  if(thread_!=std::this_thread::get_id()||!verified)return false;
  scene_=0;epoch_=lastTick_=0;poisoned_=false;return true;
 }
};
}
