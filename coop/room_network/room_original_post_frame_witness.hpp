// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// ORIGINAL game-thread hook after 0x001F1080 (same boundary as proven PC
// 2-player runtime). Lifecycle observations and scoped objective replication.
#pragma once
#include "coop/room_original_post_frame_contract.hpp"
#include "coop/room_original_frame_continuity_contract.hpp"
#include "coop/room_original_streaming_stage_contract.hpp"
#include "kernel/coop_stage_resource_contract.hpp"
#include "coop/room_original_host_multi_actor_lanes.hpp"
#include "coop/room_original_host_setup_tick.hpp"
#include "coop/room_original_guest_canonical_source_barrier.hpp"
#include "coop/room_original_guest_host_world_witness.hpp"
#include "coop/room_original_guest_host_npc_witness.hpp"
#include "coop/room_original_guest_host_object_witness.hpp"
#include "coop/room_original_authorized_part_adapter.hpp"
#include "coop/room_original_guest_launch_match_witness.hpp"
#include "coop/room_original_bot_pool_witness.hpp"
#include "coop/room_original_objective_source.hpp"
#include "coop/room_original_eye_contract.hpp"
#include "coop/room_mod_human_presentation_witness.hpp"
#include "coop/room_world_tick.hpp"
#include "kernel/kernel.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <new>
namespace dispatch { X86Func* Find(uint32_t); }
namespace blackcoop {
struct OriginalUnitMembershipMemory {
 bool Contains(uint32_t addr,uint32_t size)const noexcept{
   return OriginalGuestSpanCommitted(addr,size);
 }
 uint32_t Read32(uint32_t addr)const noexcept{return kernel::R32(addr);}
 uint16_t Read16(uint32_t addr)const noexcept{return kernel::R16(addr);}
 uint8_t Read8(uint32_t addr)const noexcept{
   return *static_cast<const uint8_t*>(kernel::HostPtr(addr));
 }
};

#ifndef BO_COOP_ENABLE_GUEST_PART_APPLY
#define BO_COOP_ENABLE_GUEST_PART_APPLY 0
#endif
inline OriginalUnitPublicationActivity& OriginalUnitPublications() noexcept {
#if BO_COOP_ENABLE_GUEST_PART_APPLY
  static OriginalUnitPublicationActivity activity(true);
#else
  static OriginalUnitPublicationActivity activity;
#endif
  return activity;
}

inline OriginalUnitLifecycle* OriginalUnitLifecycleOnFrameThread(bool bind=false)noexcept{
 static std::atomic<OriginalUnitLifecycle*> state{nullptr};
 if(bind){
   static OriginalUnitLifecycle observer;
   state.store(&observer,std::memory_order_release);
 }
 auto* observer=state.load(std::memory_order_acquire);
  return observer&&observer->OnFrameThread()?observer:nullptr;
}

inline bool ResolveOriginalPropOnFrameThread(uint32_t world,const OriginalUnitPropKey& key,
                                             OriginalUnitPropHandle& out) noexcept {
  if(!OriginalUnitLifecycleOnFrameThread())return false;
  return ResolveOriginalUnitProp(OriginalUnitMembershipMemory{},
      [](uint32_t,uint32_t) noexcept {return OriginalUnitPublications().Generation();},
      world,key,out);
}

inline bool SampleOriginalPropPartOnFrameThread(uint32_t world,const OriginalUnitPropKey& key,
      uint8_t partIndex,OriginalUnitPropPartSample& out) noexcept {
  if(!OriginalUnitLifecycleOnFrameThread())return false;
  return SampleOriginalUnitPropPart(OriginalUnitMembershipMemory{},
      [](uint32_t,uint32_t) noexcept {return OriginalUnitPublications().Generation();},
      world,key,partIndex,out);
}

// Observe a native checkpoint callback invoked by the original game.
// No disk save, restore, loading request or authoritative network event.
struct OriginalCheckpointObservation {
 ModHumanOriginalScene scene{};
 OriginalCheckpointState before{};
 OriginalBoundarySnapshot boundaries{};
};
inline OriginalCheckpointObservation ObserveOriginalCheckpointBefore() noexcept {
 if(!OriginalUnitLifecycleOnFrameThread())return {};
 const auto now=static_cast<uint64_t>(SDL_GetTicks());
 OriginalCheckpointObservation result{};
 result.boundaries=ObserveOriginalBoundarySnapshot();
 if(!OriginalModHumanScenes().Read(now,result.scene)||
    !OriginalModHumanSceneCurrent(result.scene,now)||
    !ReadOriginalCheckpointState(OriginalUnitMembershipMemory{},
        {result.scene.episode,result.scene.world,int(result.scene.level),int(result.scene.stage)},result.before)||
    OriginalObservedBoundaryFaults(result.boundaries,ObserveOriginalBoundarySnapshot()))
   return {};
 return result;
}
inline void ObserveOriginalCheckpointAfter(const OriginalCheckpointObservation& prior) noexcept {
 if(!prior.scene.episode||!OriginalUnitLifecycleOnFrameThread())return;
 const auto now=static_cast<uint64_t>(SDL_GetTicks());
 OriginalCheckpointState after{};
 if(!OriginalModHumanSceneCurrent(prior.scene,now)||
    OriginalObservedBoundaryFaults(prior.boundaries,ObserveOriginalBoundarySnapshot())||
    !ReadOriginalCheckpointState(OriginalUnitMembershipMemory{},
        {prior.scene.episode,prior.scene.world,int(prior.scene.level),int(prior.scene.stage)},after)||
    !OriginalModHumanSceneCurrent(prior.scene,SDL_GetTicks())||
    OriginalObservedBoundaryFaults(prior.boundaries,ObserveOriginalBoundarySnapshot())||
    !IsOriginalCheckpointAdvance(prior.before,after))return;
 // Read-only scheduling hint; do not send checkpoint data, alter a save,
 // or grant authority to publish/apply objectives. The next existing eye
 // sample still needs a current exact committed HOST source.
 OriginalHostObjectiveCadence().NoteCheckpointAdvance(prior.scene.episode,
     prior.scene.world,prior.scene.level,prior.scene.stage,SDL_GetTicks());
 // Bounded per launch. A unit number is not an engine object identity.
 static thread_local uint32_t episode=0;
 static thread_local std::array<bool,128> emitted{};
 if(episode!=prior.scene.episode){episode=prior.scene.episode;emitted={};}
 if(!emitted[after.unit]){
   emitted[after.unit]=true;
   SendSafeWorldCodeToAndroid(static_cast<jint>(2400u+after.unit));
 }
}

// The existing natural soldier receiver remains the sole damage caller.
// No new guest call or write. The one-hit-kill option excludes the observation
// at both endpoints so Doom/Spare cannot become a native damage witness.
struct OriginalNpcHitObservation {
 ModHumanOriginalScene scene{};
 OriginalLocalNpcHitSample before{};
 OriginalBoundarySnapshot boundaries{};
};
inline OriginalNpcHitObservation ObserveOriginalNpcHitBefore(
    uint32_t victim,uint32_t stack) noexcept {
 const OriginalUnitMembershipMemory memory;
 if(!OriginalUnitLifecycleOnFrameThread()||(stack&3u)||!memory.Contains(stack,0x1cu))return {};
 OriginalNpcHitObservation result{};
 result.boundaries=ObserveOriginalBoundarySnapshot();
 const auto now=static_cast<uint64_t>(SDL_GetTicks());
 if(!OriginalModHumanScenes().Read(now,result.scene)||
    !OriginalModHumanSceneCurrent(result.scene,now)||
    !ReadOriginalLocalNpcHitSample(memory,
        {result.scene.episode,result.scene.world,int(result.scene.level),int(result.scene.stage)},
        victim,memory.Read32(stack+0x18u),result.before)||
    OriginalObservedBoundaryFaults(result.boundaries,ObserveOriginalBoundarySnapshot()))return {};
 return result;
}
inline OriginalNpcHitPending& PendingOriginalNpcHit() noexcept {
 static thread_local OriginalNpcHitPending pending;
 return pending;
}
inline void ObserveOriginalNpcHitAfter(const OriginalNpcHitObservation& observed) noexcept {
 if(!observed.scene.episode||!OriginalUnitLifecycleOnFrameThread())return;
 const auto now=static_cast<uint64_t>(SDL_GetTicks());
 const OriginalFrameSceneScope scope{observed.scene.episode,observed.scene.world,
                                    int(observed.scene.level),int(observed.scene.stage)};
 OriginalLocalNpcHitSample after{};
 if(!OriginalModHumanSceneCurrent(observed.scene,now)||
    OriginalObservedBoundaryFaults(observed.boundaries,ObserveOriginalBoundarySnapshot())||
    !ReadOriginalLocalNpcHitSample(OriginalUnitMembershipMemory{},scope,
         observed.before.victim,scope.world+0x30u,after)||
    !OriginalModHumanSceneCurrent(observed.scene,SDL_GetTicks())||
    OriginalObservedBoundaryFaults(observed.boundaries,ObserveOriginalBoundarySnapshot())||
    !IsOriginalLocalNpcHealthDecrease(observed.before,after))return;
 // Retain only the observed scene, boundary stamp and local time. No
 // victim identity or damage amount crosses JNI; a local pool slot is
 // not a network key.
 PendingOriginalNpcHit().Record(scope,observed.boundaries,static_cast<uint64_t>(SDL_GetTicks()),
                               observed.before,after);
}
inline void FlushOriginalNpcHit(const OriginalFrameSceneScope& postScope) noexcept {
 auto& pending=PendingOriginalNpcHit();
 const auto observed=pending;
 pending={};
 if(!postScope.Exact()||observed.scope!=postScope||
    OriginalObservedBoundaryFaults(observed.boundaries,ObserveOriginalBoundarySnapshot()))return;
 // A one-shot scheduling hint, only after the same original post-frame
 // scene and observed boundary check. The periodic publisher must still
 // capture the current exact HOST ticket and complete NPC pool itself.
 OriginalHostNpcCadence().NoteNpcHit(postScope.episode,postScope.world,
     postScope.level,postScope.stage,observed.observedAt);
 // A terminal health transition may affect an original objective. It
 // does not prove that it did. Ask for a bounded early table capture
 // through the existing independent committed objective producer.
 if(observed.defeatAt)
  OriginalHostObjectiveCadence().NoteNpcDefeat(postScope.episode,postScope.world,
      postScope.level,postScope.stage,observed.defeatAt);
 static thread_local uint32_t reportedEpisode=0;
 if(reportedEpisode!=postScope.episode){
  reportedEpisode=postScope.episode;
  SendSafeWorldCodeToAndroid(2530);
 }
}

// The numeric world/episode alone is not the complete local launch.
// This predicate is read-only and used on both sides of JNI authority.
inline bool OriginalGuestPartLocalScopeCurrent(uint32_t world,
    const OriginalGuestLaunchMatchKey& match,uint64_t now)noexcept{
 OriginalGuestLaunchMatchKey live{};
 ModHumanOriginalScene scene{};
 return ValidOriginalGuestCanonicalScope(match)&&
    GuestOriginalLaunchMatch().ReadMatchedKey(live,world)&&
    SameOriginalGuestCanonicalScope(match,live)&&
    OriginalModHumanScenes().Read(now,scene)&&scene.world==world&&
    scene.episode==match.originalEpisode&&scene.level==match.level&&
    scene.stage==match.stage&&OriginalModHumanSceneCurrent(scene,now);
}

#if BO_COOP_ENABLE_GUEST_PART_APPLY
inline OriginalGuestLocalPartReceipts& LocalGuestPartReceipts()noexcept{
 static thread_local OriginalGuestLocalPartReceipts receipts;
 return receipts;
}
#endif

struct OriginalPropDamageObservation {
 uint32_t world=0;
 OriginalUnitPropKey key{};
 OriginalUnitPropPartSample before{};
 OriginalHostPropSourceScope source{};
 std::array<jint,9> ticket{};
 OriginalGuestLaunchMatchKey guestMatch{};
};

// SDL obtains a temporary activity reference; the common JNI adapter copies
// the ticket and returns before this scope ends.
inline bool CaptureOriginalHostPropTicket(const OriginalHostPropSourceScope& source,
    std::array<jint,9>& out) noexcept {
 auto* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
 if(!env||env->ExceptionCheck())return false;
 if(env->PushLocalFrame(2)<0){
   if(env->ExceptionCheck())env->ExceptionClear();
   return false;
 }
 const auto activity=static_cast<jobject>(SDL_GetAndroidActivity());
 const bool valid=CaptureOriginalHostPropTicket(env,activity,source,out);
 if(env->ExceptionCheck())env->ExceptionClear();
 env->PopLocalFrame(nullptr);
 return valid;
}

inline void OfferOriginalPropDepletionToHostRoom(const OriginalPropDamageObservation& observed,
    const OriginalUnitPropPartSample& after) noexcept {
  const auto now=static_cast<uint64_t>(SDL_GetTicks());
  static uint32_t diagnosticEpisode=0;
  static uint8_t reported=0;
  const auto episode=g_originalStageFileOpen.ActiveEpisode();
  if(diagnosticEpisode!=episode){
    diagnosticEpisode=episode;
    reported=0;
  }
  const auto report=[&](jint code) noexcept {
    const auto mask=static_cast<uint8_t>(1u<<(code-2139));
    if(!(reported&mask)){
      reported|=mask;
      SendSafeWorldCodeToAndroid(code);
    }
  };
  ModHumanOriginalScene scene{};
  const auto& key=observed.key;
  OriginalHostPartDepletionPayload payload{};
  if(!OriginalModHumanScenes().Read(now,scene)||scene.world!=observed.world||
     !OriginalModHumanSceneCurrent(scene,now)||
     !BuildOriginalHostPartDepletionPayload(observed.source,
       {scene.episode,scene.world,scene.level,scene.stage,ObserveOriginalBoundarySnapshot()},
       key,observed.before,after,
       OriginalUnitPublications().Generation(),payload)){
    report(2139);return;
  }
 if(observed.ticket[0]<=0){report(2141);return;}
 auto* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
 if(!env||env->ExceptionCheck())return;
 if(env->PushLocalFrame(2)<0){
    if(env->ExceptionCheck())env->ExceptionClear();
    report(2140);
    return;
 }
 const auto activity=static_cast<jobject>(SDL_GetAndroidActivity());
 const auto sourceCurrent=[&]() noexcept {
   return OriginalModHumanSceneCurrent(scene,SDL_GetTicks())&&
       OriginalUnitPublications().Generation()==observed.before.prop.generation&&
       !OriginalObservedBoundaryFaults(observed.source.boundaries,ObserveOriginalBoundarySnapshot());
 };
 const auto outcome=OfferOriginalHostPropPayload(env,activity,observed.ticket,payload,sourceCurrent);
 const bool bridgeClean=!env->ExceptionCheck();
 if(!bridgeClean)env->ExceptionClear();
 env->PopLocalFrame(nullptr);
 // The accepted, exact-ticket host event may affect an objective, but
 // neither its acceptance nor local depletion proves any objective changed.
 // Recheck the local source after JNI. Preserve the original observation
 // time, share the existing 250ms budget, and never publish from here.
 if(bridgeClean&&outcome==OriginalHostPropOfferResult::Accepted&&sourceCurrent())
   OriginalHostObjectiveCadence().NotePropDepletion(scene.episode,scene.world,
       scene.level,scene.stage,observed.ticket[0],now);
 report(static_cast<jint>(outcome));
}

inline OriginalPropDamageObservation ObserveOriginalPropDamageBefore(
    uint32_t object,uint32_t stack) noexcept {
 const OriginalUnitMembershipMemory memory;
 if(!OriginalUnitLifecycleOnFrameThread()||(stack&3u)||!memory.Contains(stack,8u))return {};
 const auto caller=memory.Read32(stack);
 if(caller!=0x001E58E8u&&caller!=0x001E55C5u)return {};
 const auto part=memory.Read32(stack+4u);
 if(part>UINT8_MAX)return {};
 // Only negative evidence: an observed lifecycle transition rejects a host
 // event; an unchanged stamp does not certify complete object lifetime.
 const auto boundaries=ObserveOriginalBoundarySnapshot();
 const auto episode=g_originalStageFileOpen.ActiveEpisode();
 const auto generation=OriginalUnitPublications().Generation();
 if(!generation)return {};
 const auto world=unit_observation::World(memory);
 OriginalUnitPropKey key;
 if(!IdentifyOriginalUnitProp(memory,[](uint32_t,uint32_t) noexcept {
      return OriginalUnitPublications().Generation();
    },world,object,key))return {};
 OriginalUnitPropPartSample before;
 if(!SampleOriginalPropPartOnFrameThread(world,key,static_cast<uint8_t>(part),before)||
    before.prop.generation!=generation||before.prop.object!=object||
    !before.healthBits||before.definition==UINT32_MAX)return {};
 // Keep local damage diagnostics even without an eligible source scene, but
 // never promote such a callback to a host event based on a later witness.
 OriginalHostPropSourceScope source{};
 ModHumanOriginalScene scene{};
 const auto now=static_cast<uint64_t>(SDL_GetTicks());
 if(episode&&OriginalModHumanScenes().Read(now,scene)&&
    scene.episode==episode&&scene.world==world&&scene.level==key.level&&
    scene.stage==key.stage&&OriginalModHumanSceneCurrent(scene,now)&&
    OriginalUnitPublications().Generation()==generation&&
    !OriginalObservedBoundaryFaults(boundaries,ObserveOriginalBoundarySnapshot()))
  source={scene.episode,scene.world,scene.level,scene.stage,boundaries};
 OriginalGuestLaunchMatchKey guestMatch{};
#if BO_COOP_ENABLE_GUEST_PART_APPLY
 if(source.episode&&GuestOriginalLaunchMatch().ReadMatchedKey(guestMatch,world)&&
    guestMatch.originalEpisode==source.episode&&guestMatch.level==source.level&&
    guestMatch.stage==source.stage&&
    OriginalGuestPartLocalScopeCurrent(world,guestMatch,SDL_GetTicks())){
  // Captured before the original call; do not reconstruct a guest ticket
  // from its endpoint or from a later host event.
 }else guestMatch={};
#endif
 std::array<jint,9> ticket{};
 if(source.episode&&CaptureOriginalHostPropTicket(source,ticket)){
   OriginalUnitPropPartSample rechecked{};
   if(!OriginalModHumanSceneCurrent(scene,SDL_GetTicks())||
      OriginalUnitPublications().Generation()!=generation||
      !SampleOriginalPropPartOnFrameThread(world,key,static_cast<uint8_t>(part),rechecked)||
      rechecked!=before||OriginalUnitPublications().Generation()!=generation||
      OriginalObservedBoundaryFaults(boundaries,ObserveOriginalBoundarySnapshot()))
     ticket={};
 }else ticket={};
#if BO_COOP_ENABLE_GUEST_PART_APPLY
 if(ValidOriginalGuestCanonicalScope(guestMatch)){
  OriginalUnitPropPartSample rechecked{};
  if(!OriginalGuestPartLocalScopeCurrent(world,guestMatch,SDL_GetTicks())||
     OriginalUnitPublications().Generation()!=generation||
     !SampleOriginalPropPartOnFrameThread(world,key,static_cast<uint8_t>(part),rechecked)||
     rechecked!=before||OriginalUnitPublications().Generation()!=generation||
     !OriginalGuestPartLocalScopeCurrent(world,guestMatch,SDL_GetTicks())||
     OriginalObservedBoundaryFaults(source.boundaries,ObserveOriginalBoundarySnapshot()))
   guestMatch={};
 }
#endif
 return {world,key,before,source,ticket,guestMatch};
}

inline void ObserveOriginalPropDamageAfter(const OriginalPropDamageObservation& observed) noexcept {
 if(!observed.world)return;
 OriginalUnitPropPartSample after;
 if(!SampleOriginalPropPartOnFrameThread(observed.world,observed.key,
      observed.before.partIndex,after)||!IsOriginalPartDepletion(observed.before,after))return;
#if BO_COOP_ENABLE_GUEST_PART_APPLY
 const auto& match=observed.guestMatch;
 if(ValidOriginalGuestCanonicalScope(match)&&
    OriginalGuestPartLocalScopeCurrent(observed.world,match,SDL_GetTicks())){
  const OriginalHostPropSourceScope current{match.originalEpisode,observed.world,
       match.level,match.stage,ObserveOriginalBoundarySnapshot()};
  LocalGuestPartReceipts().Record(match,observed.source,current,observed.key,
      observed.before,after,OriginalUnitPublications().Generation(),SDL_GetTicks());
 }
#endif
 OfferOriginalPropDepletionToHostRoom(observed,after);
 static bool firstDepletion=false;
 if(!firstDepletion){
   firstDepletion=true;
   SendSafeWorldCodeToAndroid(2138);
 }
}

inline void ApplyOriginalGuestObjectiveTransition(
    X86Context& ctx, uint32_t world, const OriginalGuestLaunchMatchKey& key,
    const OriginalGuestCanonicalSourceBarrier& guestBarrier) noexcept {
  static bool quarantined=false;
  static uint64_t lastPollAt=0;
  static OriginalGuestObjectiveCompletionWatermark completed;
  const uint64_t now=SDL_GetTicks();
  if(quarantined||(lastPollAt&&now>=lastPollAt&&now-lastPollAt<250))return;
  const uint64_t nativeScene=(uint64_t(key.originalEpisode)<<32)|world;
  const auto objectiveBoundaries=ObserveOriginalBoundarySnapshot();
  const auto localCurrent=[&]() noexcept {
    OriginalGuestLaunchMatchKey live{};
    ModHumanOriginalScene scene{};
    const auto checkedAt=static_cast<uint64_t>(SDL_GetTicks());
    return GuestOriginalLaunchMatch().ReadMatchedKey(live,world)&&
        SameOriginalGuestCanonicalScope(key,live)&&
        OriginalModHumanScenes().Read(checkedAt,scene)&&scene.world==world&&
        scene.episode==key.originalEpisode&&scene.level==key.level&&scene.stage==key.stage&&
        OriginalModHumanSceneCurrent(scene,checkedAt)&&
        !OriginalObservedBoundaryFaults(objectiveBoundaries,ObserveOriginalBoundarySnapshot());
  };
  const auto sourceCurrent=[&]() noexcept {
    OriginalGuestLaunchMatchKey live{};
    if(!localCurrent()||!GuestOriginalLaunchMatch().ReadMatchedKey(live,world))return false;
    return guestBarrier.MatchesForObjectiveDispatch(key,live,nativeScene,
        OriginalGuestHostWorld(),GuestOriginalHostNpcs(),SDL_GetTicks());
  };
  if(!sourceCurrent())return;
  lastPollAt=now;
  if((ctx.esp&3u)||ctx.esp<16u||!OriginalGuestSpanCommitted(ctx.esp-16u,16u))return;

  JNIEnv* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
  if(!env)return;
  if(env->PushLocalFrame(8)<0){
    if(env->ExceptionCheck())env->ExceptionClear();
    return;
  }
   int diagnostic=0, failedReadback=2135;
  try {
    diagnostic=[&]() -> int {
      jobject activity=static_cast<jobject>(SDL_GetAndroidActivity());
      if(env->ExceptionCheck()||!activity)return 0;
      jclass cls=env->GetObjectClass(activity);
      if(env->ExceptionCheck()||!cls)return 0;
      jmethodID poll=env->GetMethodID(cls,"coopOriginalHostObjectiveFrame","([I)[B");
      if(env->ExceptionCheck()||!poll)return 0;
      jmethodID current=env->GetMethodID(cls,"coopOriginalHostObjectiveCurrent","([IJ)Z");
      if(env->ExceptionCheck()||!current)return 0;
      const jint fields[]{
        static_cast<jint>(key.originalEpisode),key.level,key.stage,
        static_cast<jint>(key.sceneEpoch),static_cast<jint>(key.rosterRevision),
        static_cast<jint>(key.tokenHi),static_cast<jint>(key.tokenLo),key.selfSlot,key.participants
      };
      jintArray scope=env->NewIntArray(9);
      if(env->ExceptionCheck()||!scope)return 0;
      env->SetIntArrayRegion(scope,0,9,fields);
      if(env->ExceptionCheck())return 0;
      auto frame=static_cast<jbyteArray>(env->CallObjectMethod(activity,poll,scope));
      if(env->ExceptionCheck()||!frame)return 0;
      const jsize length=env->GetArrayLength(frame);
      constexpr auto stride=objective_source::kWireRecordSize;
      if(length<8||(length-8)%stride||
         (length-8)/stride>objective_source::kMaxRecords)return 0;
      std::vector<uint8_t> bytes(length);
      env->GetByteArrayRegion(frame,0,length,reinterpret_cast<jbyte*>(bytes.data()));
      if(env->ExceptionCheck())return 0;
      uint64_t sequence=0;
      for(unsigned i=0;i<8;++i)sequence|=uint64_t(bytes[i])<<(8*i);
      if(!completed.Allows(key,world,sequence))return 0;

      OriginalUnitMembershipMemory memory;
      objective_source::Table table{};
      std::vector<uint8_t> local;
      if(!objective_source::ReadTable(memory,world,key.level,key.stage,table)||
         !CaptureOriginalObjectiveRecords(memory,world,key.level,key.stage,local))return 0;
      const auto remote=std::span<const uint8_t>(bytes).subspan(8);
      const auto javaCurrent=[&]() noexcept {
        const auto accepted=env->CallBooleanMethod(activity,current,scope,static_cast<jlong>(sequence));
        return !env->ExceptionCheck()&&accepted==JNI_TRUE;
      };
      const auto markCompleted=[&]() noexcept {
        return completed.Complete(key,world,sequence);
      };
      // Natural original progression can already have reached this
      // complete snapshot. Confirm the exact match after JNI before
      // advancing the same watermark. No writer or apply diagnostic.
      if(std::equal(local.begin(),local.end(),remote.begin(),remote.end())){
        if(ConfirmOriginalObjectiveConvergence(memory,world,key.level,key.stage,
              table,remote,javaCurrent,sourceCurrent))markCompleted();
        return 0;
      }
       OriginalObjectiveActivation target{};
       const bool activation=SelectOriginalObjectiveActivation(local,remote,target);
       if(!activation&&!SelectOriginalSimpleObjectiveCompletion(memory,table,local,remote,target))return 0;
       const auto selected=target;
      if(!javaCurrent())return 0;
      objective_source::Table reread{};
       if(!objective_source::ReadTable(memory,world,key.level,key.stage,reread)||reread!=table||
          !CaptureOriginalObjectiveRecords(memory,world,key.level,key.stage,local))return 0;
       if(!(activation?SelectOriginalObjectiveActivation(local,remote,target):
            SelectOriginalSimpleObjectiveCompletion(memory,table,local,remote,target))||
          target.ordinal!=selected.ordinal||target.selectorLow!=selected.selectorLow||
          target.selectorHigh!=selected.selectorHigh)return 0;
       const uint32_t descriptor=table.descriptors+target.ordinal*objective_source::kDescriptorSize;
       X86Context invocation=ctx;
       uint32_t writer=0, parameter=0, preparedMenu=0;
       if(activation){
         if(memory.Read8(descriptor+0x15u)&0x3Eu)return 0; // exclude initialization rows
         invocation.edi=world+0x930u;
         writer=0x001BA770u;
         parameter=1u; // 001C2290 subtype 0, notify
       }else{
         constexpr uint32_t menuRoot=0x2D45F0u;
         if(!memory.Contains(menuRoot,4u))return 0;
         const auto menu=memory.Read32(menuRoot);
         if(!memory.Contains(menu,0x21074u)||
            memory.Read32(menu+0x21070u)!=menu+0x20F78u)return 0;
         preparedMenu=menu;
         invocation.ebx=world+0x930u;
         writer=0x001BA710u;
         parameter=memory.Read32(descriptor+0x10u); // threshold-1 path uses the local descriptor
         failedReadback=2137;
       }
       // The exact TLS completion may be superseded or aborted during
       // local table reread. Recheck it, then the native source at the
       // current time (the JNI call itself may exhaust its receive budget).
       // No attempted write, sequence advance or quarantine on rejection.
       const auto preparedCurrent=[&]() noexcept {
         return ConfirmOriginalObjectivePreparedState(memory,world,key.level,key.stage,
                    table,remote,selected,activation,parameter,preparedMenu)&&sourceCurrent();
       };
       if(!dispatch::Find(writer)||
          !ConfirmOriginalObjectiveFinalAuthority(javaCurrent,preparedCurrent))return 0;
       quarantined=true;
       kernel::CallGuest(invocation,writer,{target.selectorLow,target.selectorHigh,parameter});
       // A successful value read is not confirmation after an observed
       // launch/stream/unload boundary (even if table addresses are reused).
       // Check local scope before touching the table and after its reread.
       // A newer network completion alone does not invalidate this readback.
       if(!ConfirmOriginalObjectiveReadback(localCurrent,[&] {
          return objective_source::ReadTable(memory,world,key.level,key.stage,reread)&&reread==table&&
              CaptureOriginalObjectiveRecords(memory,world,key.level,key.stage,local)&&
              std::equal(local.begin(),local.end(),remote.begin(),remote.end());
       }))return failedReadback;
      if(!markCompleted())return failedReadback;
      quarantined=false;
       return activation?2134:2136;
    }();
  } catch (...) {
     if(quarantined)diagnostic=failedReadback;
  }
  if(env->ExceptionCheck())env->ExceptionClear();
  env->PopLocalFrame(nullptr);
  if(diagnostic)SendSafeWorldCodeToAndroid(diagnostic);
}

inline void ObserveOriginalGuestPendingPart(uint32_t world,const OriginalGuestLaunchMatchKey& match,
                                             uint64_t now)noexcept{
 OriginalHostObjectEvent event;
 OriginalUnitPropKey key;
 if(!GuestOriginalHostObjects().PeekPart(match,event,key))return;
 if(!OriginalGuestPartLocalScopeCurrent(world,match,now))return;
 static uint64_t lastProbe=0;
 if(lastProbe&&now>=lastProbe&&now-lastProbe<250u)return;
 lastProbe=now;
 const auto boundaries=ObserveOriginalBoundarySnapshot();
 const auto generation=OriginalUnitPublications().Generation();
 if(!generation)return;
 auto* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
 if(!env)return;
 if(env->ExceptionCheck()){env->ExceptionClear();return;}
 const auto activity=static_cast<jobject>(SDL_GetAndroidActivity());
 const bool authorized=OriginalHostObjectAuthorityCurrent(env,activity,match,event.sequence);
 if(activity)env->DeleteLocalRef(activity);
 if(env->ExceptionCheck()){env->ExceptionClear();return;}
 if(!authorized){
  static uint32_t rejectedEpisode=0;
  if(rejectedEpisode!=match.originalEpisode){
   rejectedEpisode=match.originalEpisode;SendSafeWorldCodeToAndroid(2149);
  }
  return; // never inspect a retained event after its room scope is revoked
 }
 // Do not sample or report the retained event on an expired local launch.
 const auto current=[&]() noexcept {
   return OriginalGuestPartLocalScopeCurrent(world,match,SDL_GetTicks())&&
       OriginalUnitPublications().Generation()==generation&&
       !OriginalObservedBoundaryFaults(boundaries,ObserveOriginalBoundarySnapshot());
 };
 if(!current())return;
 OriginalUnitPropPartSample sample{};
 const bool sampled=SampleOriginalPropPartOnFrameThread(world,key,event.partIndex,sample);
 const int code=!sampled?2146:
       OriginalPartDepletionPreStateMatches(event,sample)?2148:2147;
 static uint32_t reportedEpisode=0;
 static int reported=0;
 if(reportedEpisode!=match.originalEpisode||reported!=code){
    // Only re-enter Java for a new diagnostic. A sampled match must not
    // survive a revoked ticket, a unit replacement or a changed part.
    if(!current()||(sampled&&sample.prop.generation!=generation))return;
    const auto liveActivity=static_cast<jobject>(SDL_GetAndroidActivity());
    const bool stillAuthorized=OriginalHostObjectAuthorityCurrent(env,liveActivity,match,event.sequence);
    if(liveActivity)env->DeleteLocalRef(liveActivity);
    if(env->ExceptionCheck()){env->ExceptionClear();return;}
    if(!stillAuthorized||!current())return;
    OriginalUnitPropPartSample verified{};
    const bool resolved=SampleOriginalPropPartOnFrameThread(world,key,event.partIndex,verified);
    if(resolved!=sampled||(resolved&&verified!=sample)||!current())return;
    reportedEpisode=match.originalEpisode;reported=code;
    SendSafeWorldCodeToAndroid(code);
 }
}

// Explicit build opt-in only. This does not establish complete shared gameplay.
inline void ApplyOriginalGuestPartOnFrame(X86Context& ctx,uint32_t world,
                                          const OriginalGuestLaunchMatchKey& match)noexcept{
#if BO_COOP_ENABLE_GUEST_PART_APPLY
 struct NativePartIO {
  X86Context& context;
  uint32_t world;
  OriginalGuestLaunchMatchKey expected;
  OriginalBoundarySnapshot boundaries;
  bool LocalCurrent()const noexcept{
   return OriginalGuestPartLocalScopeCurrent(world,expected,SDL_GetTicks())&&
       !OriginalObservedBoundaryFaults(boundaries,ObserveOriginalBoundarySnapshot());
  }
  uint64_t OriginalScene()const{
   OriginalGuestLaunchMatchKey current{};
   ModHumanOriginalScene scene{};
   const auto now=static_cast<uint64_t>(SDL_GetTicks());
   if(!GuestOriginalLaunchMatch().ReadMatchedKey(current,world)||
      !OriginalModHumanScenes().Read(now,scene)||scene.world!=world||
      scene.episode!=current.originalEpisode||scene.level!=current.level||
      scene.stage!=current.stage||!OriginalModHumanSceneCurrent(scene,now))return 0;
   return (uint64_t(current.originalEpisode)<<32)|world;
  }
  bool CurrentOriginalPartEvent(const OriginalGuestLaunchMatchKey& key,
                                const OriginalHostObjectEvent&)const{
   return SameOriginalGuestCanonicalScope(expected,key)&&LocalCurrent();
  }
  bool SampleOriginalPart(const OriginalUnitPropKey& key,uint8_t index,
                          OriginalUnitPropPartSample& sample)const{
   return SampleOriginalPropPartOnFrameThread(world,key,index,sample);
  }
  bool ConfirmNaturallyDepletedPart(const OriginalGuestLaunchMatchKey& match,
      const OriginalHostObjectEvent& event,const OriginalUnitPropKey& key,
      const OriginalUnitPropPartSample& live)const{
   // No writer and no JNI inside receipt validation. The adapter already
   // rechecked Java authority before the independently sampled endpoint.
   const auto now=static_cast<uint64_t>(SDL_GetTicks());
   if(!SameOriginalGuestCanonicalScope(expected,match)||!LocalCurrent())return false;
   return LocalGuestPartReceipts().Consume(match,world,ObserveOriginalBoundarySnapshot(),
       OriginalUnitPublications().Generation(),now,event,key,live);
  }
  bool DepleteOriginalPart(const OriginalUnitPropKey& key,const OriginalUnitPropPartSample& before){
   return OriginalUnitPublications().TryWithGeneration(before.prop.generation,[&]{
    return RunOriginalPartDepletionWithLocalScope(before,
        [&]{return LocalCurrent();},
        [&](OriginalUnitPropPartSample& sample){
         return SampleOriginalPart(key,before.partIndex,sample);
        },
        [&](const OriginalUnitPropPartSample& current){
         X86Context invocation=context;
         invocation.eax=current.prop.object;
         kernel::CallGuest(invocation,0x001E5070u,{current.partIndex,current.healthBits,1u});
        });
   });
  }
 };
 auto* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
 if(!env||env->ExceptionCheck())return;
 const auto activity=static_cast<jobject>(SDL_GetAndroidActivity());
 if(!activity||env->ExceptionCheck()){
  if(env->ExceptionCheck())env->ExceptionClear();
  if(activity)env->DeleteLocalRef(activity);
  return;
 }
 NativePartIO native{ctx,world,match,ObserveOriginalBoundarySnapshot()};
 auto authority=[&](const OriginalGuestLaunchMatchKey& key,uint32_t sequence){
  return OriginalHostObjectAuthorityCurrent(env,activity,key,sequence);
 };
 OriginalAuthorizedPartAdapter adapter(native,authority);
 const auto result=GuestOriginalHostObjects().ApplyNext(adapter,match,
     (uint64_t(match.originalEpisode)<<32)|world);
 env->DeleteLocalRef(activity);
 static uint32_t reportedEpisode=0;
 static unsigned reported=0;
 if(reportedEpisode!=match.originalEpisode){reportedEpisode=match.originalEpisode;reported=0;}
 const unsigned bit=result==OriginalObjectApplyResult::Applied?1u:
     result==OriginalObjectApplyResult::Quarantined?2u:0u;
 if(bit&&!(reported&bit)){
  reported|=bit;SendSafeWorldCodeToAndroid(bit==1u?2150:2151);
 }
#else
 (void)ctx;(void)world;(void)match;
#endif
}

inline void ObserveOriginalPostWorldFrame(X86Context& ctx)noexcept{
 static OriginalPostFrameGate gate;
 const OriginalPostFrameGate::Dispatch dispatch(gate);
 if(!dispatch)return;
 static OriginalPostFrameSceneGate applicationScene;
 // Three native host-player lanes and guest canonical source are kept
  // separately on the genuine original game thread.
 static OriginalHostHumanLanes humanLanes;
 static OriginalHumanSetupLanes humanSetup; // native guest-call IO unimplemented, no active actor
 static OriginalGuestCanonicalSourceBarrier guestBarrier;
 constexpr uint32_t worldAt=0x002D45D4u,ownerAt=0x002D12B8u;
 constexpr uint32_t physicsAt=0x002D45F4u,npcAt=0x002D1980u;
 if(!OriginalGuestSpanCommitted(worldAt,4u)||
    !OriginalGuestSpanCommitted(ownerAt,4u)||
    !OriginalGuestSpanCommitted(physicsAt,4u)||
    !OriginalGuestSpanCommitted(npcAt,4u)){
   OriginalLocalFrameGapTrace().Post({});
   FlushOriginalNpcHit({});
#if BO_COOP_ENABLE_GUEST_PART_APPLY
   LocalGuestPartReceipts().Reset();
#endif
   gate.Reset();applicationScene.Reset();guestBarrier.Reset();return;
 }
 OriginalPostFrameSample s{};
 s.world=kernel::R32(worldAt);s.owner=kernel::R32(ownerAt);
 s.physics=kernel::R32(physicsAt);s.npcPool=kernel::R32(npcAt);
 if(!OriginalGuestSpanCommitted(s.world,0x5CC0u)||
    !OriginalGuestSpanCommitted(s.owner,0x16C0u)||
    !OriginalGuestSpanCommitted(s.physics,0x2974u)||
    !OriginalGuestSpanCommitted(s.npcPool,0x8540u)){
   OriginalLocalFrameGapTrace().Post({});
   FlushOriginalNpcHit({});
#if BO_COOP_ENABLE_GUEST_PART_APPLY
   LocalGuestPartReceipts().Reset();
#endif
   gate.Reset();applicationScene.Reset();guestBarrier.Reset();return;
 }
 s.corePhase=kernel::R32(s.world+0x5AE0u);
 s.unloadPhase=kernel::R32(s.world+0x5AE4u);
 s.localKind=kernel::R32(s.world+0x30u+0xC4u);
 s.localVtable=kernel::R32(s.world+0x30u); // exact ORIGINAL P1 identity
 // Count the observed post callback even if it is unqualified. Matching
 // scope is a diagnostic correlation, NOT evidence of allocation lifetime.
 OriginalFrameSceneScope postScope{};
 if(IsOriginalWorldRunning(s.corePhase,s.unloadPhase)&&s.localKind==2u&&
    s.localVtable==0x0028CFE0u){
   const auto episode=g_originalStageFileOpen.ActiveEpisode();
   const auto stream=g_originalStreamingStageHints.ForCorrelatedEpisode(episode);
   const OriginalUnitMembershipMemory memory;
   const int level=memory.Read8(s.world+0x5AECu),stage=memory.Read8(s.world+0x5AEDu);
   if(episode&&stream.episode==episode&&stream.level==level&&stream.stage==stage)
     postScope={episode,s.world,level,stage};
 }
 OriginalLocalFrameGapTrace().Post(postScope);
 applicationScene.Observe(postScope);
 FlushOriginalNpcHit(postScope);
 const bool stableFrame=gate.Observe(s,true);
 if(stableFrame){
   const bool hasUnitMembership=HasOriginalWorldUnitMembership(OriginalUnitMembershipMemory{},s.world);
   OriginalUnitLifecycleOnFrameThread(true);
   SendSafeWorldCodeToAndroid(2130); // candidate, NOT P2 ready
   if(hasUnitMembership)
     SendSafeWorldCodeToAndroid(2131); // local membership only; no handles retained
 }
 if(auto* lifecycle=OriginalUnitLifecycleOnFrameThread();
    lifecycle&&lifecycle->ObserveRunningFrame(OriginalUnitMembershipMemory{},s.world))
   SendSafeWorldCodeToAndroid(2133);
 (void)humanLanes.Progress(2);(void)humanLanes.Progress(3);
 (void)humanLanes.Progress(4); // never marks a lane ready
 (void)humanSetup.At(2);(void)humanSetup.At(3);(void)humanSetup.At(4);
 OriginalGuestLaunchMatchKey signedMatch{};
 if(gate.StableOriginalFrames()>=30u&&
     GuestOriginalLaunchMatch().ReadMatchedKey(signedMatch,s.world)&&
     applicationScene.Matches({signedMatch.originalEpisode,s.world,
                               signedMatch.level,signedMatch.stage})){
   const uint64_t nativeScene=(uint64_t(signedMatch.originalEpisode)<<32)|s.world;
   const auto interactionBoundaries=ObserveOriginalBoundarySnapshot();
   const auto interactionAt=static_cast<uint64_t>(SDL_GetTicks());
   ObserveOriginalGuestPendingPart(s.world,signedMatch,interactionAt);
   ApplyOriginalGuestPartOnFrame(ctx,s.world,signedMatch);
   // The interaction may consume source freshness or cross a native
   // lifecycle boundary. Qualify the objective pair at its actual
   // post-interaction time, not the timestamp from before JNI.
   const auto now=static_cast<uint64_t>(SDL_GetTicks());
   const bool localCurrent=OriginalGuestPartLocalScopeCurrent(s.world,signedMatch,now)&&
       !OriginalObservedBoundaryFaults(interactionBoundaries,ObserveOriginalBoundarySnapshot());
   const auto& players=OriginalGuestHostWorld();
   const auto& npcs=GuestOriginalHostNpcs();
   if(guestBarrier.ObserveAfterInteraction(signedMatch,nativeScene,players,npcs,
                                          interactionAt,now,localCurrent))
      ApplyOriginalGuestObjectiveTransition(ctx,s.world,signedMatch,guestBarrier);
 }else{
#if BO_COOP_ENABLE_GUEST_PART_APPLY
   LocalGuestPartReceipts().Reset();
#endif
   guestBarrier.Reset();
 }
}
} // namespace blackcoop
