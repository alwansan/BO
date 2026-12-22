// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Strict host-signed object-event inbox on one ORIGINAL BLACK guest game thread.
// Stores opaque, stable source object keys ONLY. No original game memory writes,
// physics, collision, AI/quests or claim that a door was actually destroyed.
#pragma once
#include "room_original_guest_launch_match_contract.hpp"
#include "room_original_post_frame_contract.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <thread>
namespace blackcoop {
struct OriginalHostObjectEvent {
 uint32_t sceneEpoch=0,revision=0,sequence=0,tick=0;
 uint64_t token=0,objectKey=0;
 uint8_t kind=0,state=0;
 uint8_t partIndex=0,partCount=0;
 uint32_t partDefinition=0,previousHealthBits=0;
 static constexpr uint8_t PartDepleted=4;
};
inline bool MatchOriginalHostPartDepletion(const OriginalHostObjectEvent& event,
    const OriginalGuestLaunchMatchKey& scene,OriginalUnitPropKey& key) noexcept {
 const auto records=uint32_t(event.objectKey>>16)&0xFFFFu;
 const auto ordinal=uint32_t(event.objectKey)&0xFFFFu;
 const uint64_t token=(uint64_t(scene.tokenHi)<<32)|scene.tokenLo;
 if(event.kind!=OriginalHostObjectEvent::PartDepleted||event.state!=1||
    !scene.originalEpisode||!scene.sceneEpoch||!scene.rosterRevision||!token||
    event.sceneEpoch!=scene.sceneEpoch||event.revision!=scene.rosterRevision||event.token!=token||
    !event.objectKey||(event.objectKey>>63)||ordinal>=records||
    event.partIndex>=event.partCount||event.partDefinition==UINT32_MAX||
    !event.previousHealthBits||event.previousHealthBits>=0x7F800000u)
  return false;
 key={scene.level,scene.stage,uint32_t(event.objectKey>>32),records,ordinal};
 return true;
}

inline bool OriginalPartDepletionPreStateMatches(const OriginalHostObjectEvent& event,
    const OriginalUnitPropPartSample& sample) noexcept {
 return sample.prop.generation&&sample.part&&sample.partIndex==event.partIndex&&
     sample.partCount==event.partCount&&sample.definition==event.partDefinition&&
     sample.healthBits==event.previousHealthBits;
}

// Local-only observation of a natural part depletion. The remote endpoint
// alone (zero health/invalid definition) is NOT enough to acknowledge it.
// Store a short, bounded receipt of the independently resolved before/after
// transition; require the same signed launch, native world, publication
// generation and idle boundary stamps at use. No causal claim about a shot.
class OriginalGuestLocalPartReceipts final {
 struct Receipt {
  OriginalUnitPropKey key{};
  OriginalUnitPropPartSample before{},after{};
  OriginalBoundarySnapshot boundaries{};
  uint64_t at=0;
 };
 static constexpr uint64_t kReceiptMs=3000u;
 std::array<Receipt,64> receipts_{};
 OriginalGuestLaunchMatchKey scope_{};
 uint32_t world_=0;
 uint64_t last_=0;
 size_t next_=0;
 bool Observe(const OriginalGuestLaunchMatchKey& scope,uint32_t world,uint64_t now)noexcept{
  if(!ValidOriginalGuestCanonicalScope(scope)||!world||!now){Reset();return false;}
  if(last_&&now<last_){Reset();return false;}
  if(!SameOriginalGuestCanonicalScope(scope_,scope)||world_!=world){
   Reset();scope_=scope;world_=world;
  }
  last_=now;return true;
 }
public:
 void Reset()noexcept{receipts_={};scope_={};world_=0;last_=0;next_=0;}
 bool Record(const OriginalGuestLaunchMatchKey& scope,
     const OriginalHostPropSourceScope& captured,const OriginalHostPropSourceScope& current,
     const OriginalUnitPropKey& key,const OriginalUnitPropPartSample& before,
     const OriginalUnitPropPartSample& after,uint64_t generation,uint64_t now)noexcept{
  if(!Observe(scope,current.world,now))return false;
  OriginalHostPartDepletionPayload proof{};
  if(scope.originalEpisode!=captured.episode||scope.level!=captured.level||
     scope.stage!=captured.stage||
     !BuildOriginalHostPartDepletionPayload(captured,current,key,before,after,generation,proof))
   return false;
  Receipt receipt{key,before,after,captured.boundaries,now};
  // A later observation for this part replaces the prior one, never
  // creating two spendable receipts for the same local transition.
  for(auto& entry:receipts_)if(entry.at&&entry.key==key&&entry.before.partIndex==before.partIndex){
   entry=receipt;return true;
  }
  receipts_[next_]=receipt;next_=(next_+1u)%receipts_.size();return true;
 }
 bool Consume(const OriginalGuestLaunchMatchKey& scope,uint32_t world,
     const OriginalBoundarySnapshot& boundaries,uint64_t generation,uint64_t now,
     const OriginalHostObjectEvent& event,const OriginalUnitPropKey& key,
     const OriginalUnitPropPartSample& live)noexcept{
  if(!Observe(scope,world,now))return false;
  OriginalUnitPropKey expected{};
  if(!generation||live.prop.generation!=generation||
     !MatchOriginalHostPartDepletion(event,scope,expected)||expected!=key)return false;
  for(auto& entry:receipts_){
   if(!entry.at||entry.key!=key||entry.before.partIndex!=event.partIndex)continue;
   if(now<entry.at||now-entry.at>kReceiptMs||
      OriginalObservedBoundaryFaults(entry.boundaries,boundaries)||
      !OriginalPartDepletionPreStateMatches(event,entry.before)||
      entry.after!=live||!IsOriginalPartDepletion(entry.before,live))return false;
   entry={};return true; // one ordered event, no second original writer
  }
  return false;
 }
};

enum class OriginalObjectApplyResult:uint8_t { Empty, WaitingForIdentity, Applied, Quarantined, Rejected, AlreadyConverged };
class OriginalGuestHostObjectInbox final {
 static constexpr size_t kCapacity=64u;
 std::array<OriginalHostObjectEvent,kCapacity> queue_{};
 std::thread::id gameThread_{};
 bool bound_=false,scoped_=false,poisoned_=false,revoked_=false;
 bool applying_=false;
 OriginalGuestLaunchMatchKey next_{};
 uint32_t epoch_=0,revision_=0,seq_=0,tick_=0,episode_=0;
 uint8_t level_=0,stage_=0,self_=0,participants_=0;
 uint64_t token_=0;
 size_t head_=0,count_=0;
 static bool sameKey(const OriginalGuestLaunchMatchKey& a,const OriginalGuestLaunchMatchKey& b)noexcept{
  return a.originalEpisode==b.originalEpisode&&a.sceneEpoch==b.sceneEpoch&&
   a.rosterRevision==b.rosterRevision&&a.tokenHi==b.tokenHi&&a.tokenLo==b.tokenLo&&
   a.level==b.level&&a.stage==b.stage&&a.selfSlot==b.selfSlot&&a.participants==b.participants;
 }
 static bool newer(uint32_t epoch,uint32_t revision,uint32_t oldEpoch,uint32_t oldRevision)noexcept{
  return epoch>oldEpoch||(epoch==oldEpoch&&revision>oldRevision);
 }
 bool owner()const noexcept{
   return !bound_||gameThread_==std::this_thread::get_id();
 }
 void PopHead()noexcept{
   queue_[head_]={};head_=(head_+1u)%kCapacity;--count_;
 }
 template<class IO,class Current> OriginalObjectApplyResult ApplyPart(IO& io,
     const OriginalHostObjectEvent& event,const OriginalGuestLaunchMatchKey& matched,
     uint64_t nativeScene,const Current& authorized){
   if constexpr(requires(OriginalUnitPropKey key,OriginalUnitPropPartSample sample) {
     io.SampleOriginalPart(key,event.partIndex,sample);
     io.CurrentOriginalPartEvent(matched,event);
     io.DepleteOriginalPart(key,sample);
   }){
    OriginalUnitPropKey key;
    if(!MatchOriginalHostPartDepletion(event,matched,key)||
       io.OriginalScene()!=nativeScene||!io.CurrentOriginalPartEvent(matched,event))
     return OriginalObjectApplyResult::Rejected;
    OriginalUnitPropPartSample before,rechecked,after;
    if(!io.SampleOriginalPart(key,event.partIndex,before))
     return OriginalObjectApplyResult::WaitingForIdentity;
    if(!OriginalPartDepletionPreStateMatches(event,before)){
     // Optional native evidence path: acknowledge only an already observed
     // exact natural transition, not an arbitrary zero/dead local endpoint.
     // Recheck authority and current endpoint before spending the receipt.
     if constexpr(requires {io.ConfirmNaturallyDepletedPart(matched,event,key,before);}){
      if(!before.healthBits&&before.definition==UINT32_MAX){
       if(io.OriginalScene()!=nativeScene||!io.CurrentOriginalPartEvent(matched,event))
        return OriginalObjectApplyResult::Rejected;
       if(io.SampleOriginalPart(key,event.partIndex,rechecked)&&rechecked==before){
        if(!authorized())return OriginalObjectApplyResult::Rejected;
        if(io.ConfirmNaturallyDepletedPart(matched,event,key,rechecked))
         return OriginalObjectApplyResult::AlreadyConverged;
       }
      }
     }
     poisoned_=true;return OriginalObjectApplyResult::Quarantined;
    }
    if(io.OriginalScene()!=nativeScene||!io.CurrentOriginalPartEvent(matched,event))
     return OriginalObjectApplyResult::Rejected;
    if(!io.SampleOriginalPart(key,event.partIndex,rechecked)||rechecked!=before){
     poisoned_=true;return OriginalObjectApplyResult::Quarantined;
    }
    if(!authorized())return OriginalObjectApplyResult::Rejected;
    // IO owns native scene and writer-specific checks. It must hold that
    // scope through the call and must not reenter the object inbox.
     if(!io.DepleteOriginalPart(key,before)||poisoned_||io.OriginalScene()!=nativeScene||
        !io.CurrentOriginalPartEvent(matched,event)||
        !io.SampleOriginalPart(key,event.partIndex,after)||
        !IsOriginalPartDepletion(before,after)||
        io.OriginalScene()!=nativeScene||!io.CurrentOriginalPartEvent(matched,event)){
     poisoned_=true;return OriginalObjectApplyResult::Quarantined;
    }
    return OriginalObjectApplyResult::Applied;
   }
   return OriginalObjectApplyResult::WaitingForIdentity;
 }
 public:
 static constexpr size_t kFrameWords=10,kPartFrameWords=14;
 void Reset()noexcept{
  if(!owner())return;
  if(applying_){poisoned_=true;return;}
  queue_={};scoped_=poisoned_=revoked_=false;next_={};
  epoch_=revision_=seq_=tick_=episode_=0;token_=0;head_=count_=0;
  level_=stage_=self_=participants_=0;
 }
 // The local original launch can change even with no new object packets.
 // Revoke pending events for any mismatched launch. Same signed scope with
 // a different original identity is poisoned until explicit teardown/reset.
 bool CheckLocalLaunch(const OriginalGuestLaunchMatchKey& key)noexcept{
  if(!owner()||poisoned_)return false;
  if(!scoped_)return true;
  if(revoked_){
   if(sameKey(key,next_))return true;
   if(!newer(key.sceneEpoch,key.rosterRevision,next_.sceneEpoch,next_.rosterRevision))return false;
   next_=key;return true;
  }
  const uint64_t token=(uint64_t(key.tokenHi)<<32)|key.tokenLo;
  if(key.sceneEpoch!=epoch_||key.rosterRevision!=revision_||token!=token_){
   if(applying_){poisoned_=true;return false;}
   // Discard old pending values, but retain replay watermarks until a
   // strictly newer signed scope is accepted by Ingest.
   queue_={};head_=count_=0;
   if(!newer(key.sceneEpoch,key.rosterRevision,epoch_,revision_)){
    poisoned_=true;return false;
   }
   revoked_=true;next_=key;return true;
  }
  if(key.originalEpisode!=episode_||key.level!=level_||key.stage!=stage_||
     key.selfSlot!=self_||key.participants!=participants_){
   queue_={};head_=count_=0;poisoned_=true;return false;
  }
  return true;
 }
 // [epoch, revision, tokenHi, tokenLo, sequence, sourceTick,
  //  objectKeyHi, objectKeyLo, kind, state], with four extra part fields
  // only for PartDepleted.
 // Expected key comes only from an independently matched ORIGINAL guest stage
 // and its signed HOST PREPARE. Java TLS has already checked the room session.
 bool Ingest(const int32_t* data,size_t n,
             const OriginalGuestLaunchMatchKey& matched)noexcept{
   if(!owner()||applying_||!data||(n!=kFrameWords&&n!=kPartFrameWords)||poisoned_)return false;
  if(!matched.originalEpisode||matched.sceneEpoch==0||
     matched.rosterRevision==0||matched.selfSlot<2||matched.selfSlot>4||
     (matched.participants!=3&&matched.participants!=7&&matched.participants!=15)||
     !(matched.participants&(1u<<(matched.selfSlot-1)))||
     (matched.tokenHi==0&&matched.tokenLo==0))return false;
  const uint64_t token=(static_cast<uint64_t>(matched.tokenHi)<<32)|
                       static_cast<uint64_t>(matched.tokenLo);
  if(token>0x7fffffffffffffffull)return false;
  const uint64_t fromWire=
       (static_cast<uint64_t>(static_cast<uint32_t>(data[2]))<<32)|
       static_cast<uint32_t>(data[3]);
  const uint64_t key=
       (static_cast<uint64_t>(static_cast<uint32_t>(data[6]))<<32)|
       static_cast<uint32_t>(data[7]);
  // JNI jint carries the unsigned roster revision's exact 32 bits.
  // Only zero is invalid; epoch, sequence and tick remain positive signed.
  if(data[0]<=0||data[1]==0||data[4]<=0||data[5]<=0||
     data[0]!=static_cast<int32_t>(matched.sceneEpoch)||
     static_cast<uint32_t>(data[1])!=matched.rosterRevision||
     fromWire!=token||!key||key>0x7fffffffffffffffull||
      data[8]<1||data[8]>OriginalHostObjectEvent::PartDepleted||data[9]<0||data[9]>3||
      (data[8]==1&&data[9]!=1))return false;
   const bool isPart=data[8]==OriginalHostObjectEvent::PartDepleted;
   if(isPart!=(n==kPartFrameWords))return false;
   const uint32_t seq=static_cast<uint32_t>(data[4]);
   const uint32_t tick=static_cast<uint32_t>(data[5]);
   OriginalHostObjectEvent event{matched.sceneEpoch,matched.rosterRevision,seq,tick,token,key,
      static_cast<uint8_t>(data[8]),static_cast<uint8_t>(data[9])};
   if(isPart){
    if(data[10]<0||data[10]>=data[11]||data[11]>255)return false;
    event.partIndex=static_cast<uint8_t>(data[10]);
    event.partCount=static_cast<uint8_t>(data[11]);
    event.partDefinition=static_cast<uint32_t>(data[12]);
    event.previousHealthBits=static_cast<uint32_t>(data[13]);
    OriginalUnitPropKey scopedKey;
    if(!MatchOriginalHostPartDepletion(event,matched,scopedKey))return false;
   }
  // Older authenticated stories/revisions must never displace a newer
  // canonical guest object queue; token switches require an explicit reset.
  if(scoped_&&(matched.sceneEpoch<epoch_||
      (matched.sceneEpoch==epoch_&&matched.rosterRevision<revision_)||
      (matched.sceneEpoch==epoch_&&matched.rosterRevision==revision_&&
       token!=token_)))return false;
  if(revoked_&&!sameKey(matched,next_))return false;
  bool sameScope=scoped_&&
      epoch_==matched.sceneEpoch&&revision_==matched.rosterRevision&&
      token_==token;
  if(sameScope){
   if(!CheckLocalLaunch(matched))return false;
   if(seq_==0x7fffffffu||seq!=seq_+1u||tick<tick_){
    poisoned_=true;return false;
   }
  }else{
   // Different authenticated story: old changes never survive a restart.
   if(seq!=1u)return false; // invalid first packet cannot erase watermark
   Reset();
  }
  if(count_>=kCapacity){
   poisoned_=true;return false; // no silent drops on overflow
  }
  if(!bound_){gameThread_=std::this_thread::get_id();bound_=true;}
  scoped_=true;epoch_=matched.sceneEpoch;revision_=matched.rosterRevision;
  token_=token;seq_=seq;tick_=tick;episode_=matched.originalEpisode;
  level_=matched.level;stage_=matched.stage;self_=matched.selfSlot;
  participants_=matched.participants;
   queue_[(head_+count_)%kCapacity]=event;
  ++count_;
  return true;
 }
 // Future engine object-identity matcher must call Take() on the SAME
 // original guest thread, and then map the stable key to a proven actor.
  bool Take(OriginalHostObjectEvent& output)noexcept{
   if(!owner()||applying_||!scoped_||poisoned_||!count_)return false;
   output=queue_[head_];
    PopHead();return true;
  }
  bool PeekPart(const OriginalGuestLaunchMatchKey& matched,
                OriginalHostObjectEvent& output,OriginalUnitPropKey& key)noexcept{
   if(!CheckLocalLaunch(matched)||!count_||
      !MatchOriginalHostPartDepletion(queue_[head_],matched,key))return false;
   output=queue_[head_];return true;
  }
 // Transactional engine-side consumer. Do not pop until the exact live
 // original object is resolved and its authoritative state is read back.
 // IO must prove scene, stable identity, generation and real original
 // callback semantics; no production engine adapter exists yet.
 // Its probes must be read-only on the owner thread; ownership validation
 // must establish the generation before dereferencing a possibly stale handle.
 template<class IO>OriginalObjectApplyResult ApplyNext(IO& io,
     const OriginalGuestLaunchMatchKey& matched,uint64_t nativeScene){
   return ApplyNext(io,matched,nativeScene,[]()noexcept{return true;});
 }
 template<class IO,class Current>OriginalObjectApplyResult ApplyNext(IO& io,
     const OriginalGuestLaunchMatchKey& matched,uint64_t nativeScene,const Current& authorized){
  if(!owner()||applying_||!nativeScene)return OriginalObjectApplyResult::Rejected;
  if(poisoned_||!CheckLocalLaunch(matched))return OriginalObjectApplyResult::Quarantined;
  if(!count_)return OriginalObjectApplyResult::Empty;
  // A callback may re-enter this inbox without going through the frame guard.
  // Keep the head exclusive until readback, including natural convergence.
  applying_=true;
  struct Guard {bool& busy;~Guard(){busy=false;}} guard{applying_};
  const auto valid=[&]{return !poisoned_&&authorized()&&!poisoned_;};
  const auto result=ApplyHead(io,matched,nativeScene,valid);
  if(poisoned_)return OriginalObjectApplyResult::Quarantined;
  if(result==OriginalObjectApplyResult::Applied||
     result==OriginalObjectApplyResult::AlreadyConverged)PopHead();
  return result;
 }
 private:
 template<class IO,class Current>OriginalObjectApplyResult ApplyHead(IO& io,
     const OriginalGuestLaunchMatchKey& matched,uint64_t nativeScene,const Current& authorized){
   const auto event=queue_[head_];
   uint32_t actor=0;uint64_t generation=0;
   try{
    if(event.kind==OriginalHostObjectEvent::PartDepleted)
     return ApplyPart(io,event,matched,nativeScene,authorized);
   if(io.OriginalScene()!=nativeScene)return OriginalObjectApplyResult::Rejected;
   if(!io.ResolveOriginalObject(event.objectKey,event.kind,actor,generation))
    return OriginalObjectApplyResult::WaitingForIdentity;
   // Resolution may have observed a scene transition. Do not inspect the
   // resolved handle against another scene, or consume the pending event.
   if(io.OriginalScene()!=nativeScene)return OriginalObjectApplyResult::Rejected;
   if(actor<0x10000u||!generation||
      !io.StillOwnsOriginalObject(event.objectKey,event.kind,actor,generation))
    return OriginalObjectApplyResult::WaitingForIdentity;
   // Confirm the scene again after the lifetime probe and before the first
   // application callback. A pre-apply mismatch has made no object write.
   if(io.OriginalScene()!=nativeScene||!authorized())return OriginalObjectApplyResult::Rejected;
   // Once attempted, an uncertain mutation cannot be replayed blindly.
   const auto live=[&]{
    return !poisoned_&&io.OriginalScene()==nativeScene&&!poisoned_&&
      io.StillOwnsOriginalObject(event.objectKey,event.kind,actor,generation)&&
      !poisoned_&&io.OriginalScene()==nativeScene&&!poisoned_;
   };
   if(!io.ApplyOriginalHostState(actor,event.kind,event.state)||
      !live()||!io.VerifyOriginalHostState(actor,event.kind,event.state)||!live()){
    poisoned_=true;return OriginalObjectApplyResult::Quarantined;
   }
  }catch(...){
   poisoned_=true;return OriginalObjectApplyResult::Quarantined;
  }
  return OriginalObjectApplyResult::Applied;
 }
 public:
 // A returned event has already left Java's ordered FIFO. A failed
 // native decode/ingest is not a harmless unavailable read: the missing
 // sequence cannot be recovered by applying the retained prefix.
 // Preserve the existing quarantine/reset boundary and sequence watermark.
 void QuarantineRejectedPoll()noexcept{
  if(owner())poisoned_=true;
 }
 // Only the original owner may ask for another irreversible Java pop.
 // The caller checks local launch first; a new signed scope may empty FIFO.
 bool CanAcceptPolledEvent()const noexcept{
  return owner()&&!applying_&&!poisoned_&&count_<kCapacity;
 }
 size_t Pending()const noexcept{return owner()&&!poisoned_?count_:0u;}
 bool Poisoned()const noexcept{return owner()&&poisoned_;}
};
} // namespace blackcoop
