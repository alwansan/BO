// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// READ ONLY! The original BLACK player-update hook already independently
// confirms the local original first-person player kind and identity.
// The source-confirmed eye at +0x100 is CAMERA EYE, NOT body root or stage ID.
// Native state is only read. Java checks the room and scene before publication.
#pragma once
#include "core/log.h"
#include "coop/room_original_eye_contract.hpp"
#include "coop/room_original_local_pad_tap.hpp"
#include "coop/room_original_frame_continuity_contract.hpp"
#include "coop/room_original_scene_lifetime_trace.hpp"
#include "kernel/memory.h"
#include "coop/room_nonfrontend_original_player.hpp"
#include "coop/room_original_guest_span.hpp"
#include "coop/room_world_tick.hpp"
#include "kernel/coop_stage_resource_contract.hpp"
#include "coop/room_original_mission_field_hint.hpp"
#include "coop/room_original_streaming_stage_contract.hpp"
#include "coop/room_original_core_phase_witness.hpp"
#include "coop/room_original_core_stage_identity_contract.hpp"
#include "coop/room_original_bot_pool_witness.hpp"
#include "coop/room_original_guest_launch_match_witness.hpp"
#include "coop/room_original_running_scene_source_gate.hpp"
#include "coop/room_other_human_body_source_witness.hpp"
#include "coop/room_mod_human_presentation_witness.hpp"
#include "coop/room_original_ai_target_witness.hpp"
#include "coop/room_original_host_physics_proxy_witness.hpp"
#include "coop/room_original_host_extra_actor_witness.hpp"
#include "coop/room_original_host_npc_source_witness.hpp"
#include "coop/room_original_guest_host_npc_witness.hpp"
#include "coop/room_original_eye_value_bridge.hpp"
#include "coop/room_original_guest_host_object_witness.hpp"
#include "coop/room_original_objective_source.hpp"
#include "game/layout.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_system.h>
#include <jni.h>
#include <atomic>
#include <cstdint>
#include <new>

namespace blackcoop {
enum class OriginalObjectivePayload { BindingIds, StateRecords };
inline jbyteArray ReadOriginalObjectivePayload(JNIEnv* env, uint32_t world,
    uint8_t level,uint8_t stage,OriginalObjectivePayload kind,
    bool* unstableState=nullptr) noexcept {
    if(unstableState)*unstableState=false;
    struct Memory {
        bool Contains(uint32_t at, uint32_t bytes) const {
            return OriginalGuestSpanCommitted(at, bytes);
        }
        uint32_t Read32(uint32_t at) const { return kernel::R32(at); }
        uint8_t Read8(uint32_t at) const { return kernel::G<uint8_t>(at); }
    };
    std::vector<uint8_t> records;
    objective_source::Table capturedTable{};
    try {
        const bool captured=kind==OriginalObjectivePayload::BindingIds?
            CaptureOriginalObjectiveBindingIds(Memory{},world,level,stage,records,&capturedTable):
            CaptureOriginalObjectiveRecords(Memory{},world,level,stage,records,&capturedTable);
        if(!captured)return nullptr;
    } catch (const std::bad_alloc&) {
        return nullptr;
    }
    jbyteArray bytes = env->NewByteArray(static_cast<jsize>(records.size()));
    if (!env->ExceptionCheck() && bytes && !records.empty())
        env->SetByteArrayRegion(bytes, 0, static_cast<jsize>(records.size()),
                                reinterpret_cast<const jbyte*>(records.data()));
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        if (bytes) env->DeleteLocalRef(bytes);
        return nullptr;
    }
    // A changed authored binding during array preparation cannot become
    // the guest's local identity proof. Natural counter/state changes do
    // not invalidate this compact identity-only path.
    if(bytes&&kind==OriginalObjectivePayload::BindingIds&&
       !objective_source::BindingIdsStillCurrent(Memory{},world,level,stage,capturedTable,records)){
        env->DeleteLocalRef(bytes);
        return nullptr;
    }
    // A state change or table replacement during NewByteArray/SetByteArrayRegion
    // must not publish the older host values.
    if(bytes&&kind==OriginalObjectivePayload::StateRecords&&
       !objective_source::RecordsStillCurrent(Memory{},world,level,stage,capturedTable,records)){
        env->DeleteLocalRef(bytes);
        if(unstableState)*unstableState=true;
        return nullptr;
    }
    return bytes;
}

inline uint32_t OriginalDispatchOrdinal() noexcept {
    // Android hooks.cpp kFrameCount, advanced before the original
    // dispatcher calls 1F1080. Never use this counter outside its frame.
    return OriginalGuestSpanCommitted(0x002F4368u,4u)?kernel::R32(0x002F4368u):0u;
}
inline OriginalFrameSceneScope ReadOriginalDispatchScope() noexcept {
    const auto episode=g_originalStageFileOpen.ActiveEpisode();
    if(!episode||!OriginalGuestSpanCommitted(layout::kWorld,4u))return {};
    const auto world=kernel::R32(layout::kWorld);
    const auto stream=g_originalStreamingStageHints.ForCorrelatedEpisode(episode);
    OriginalFrameSceneScope scope{episode,world,stream.level,stream.stage};
    if(!scope.Exact()||stream.episode!=episode||!OriginalGuestSpanCommitted(world+0x5AE0u,14u)||
       !IsOriginalWorldRunning(kernel::R32(world+0x5AE0u),kernel::R32(world+0x5AE4u))||
       kernel::G<uint8_t>(world+0x5AECu)!=stream.level||
       kernel::G<uint8_t>(world+0x5AEDu)!=stream.stage||
       kernel::R32(layout::kWorld)!=world)return {};
    return scope;
}

inline void ObserveOriginalPlayerEye(uint32_t original_player)noexcept{
    if(!original_player){
        OriginalLocalFrameGapTrace().EyeSkipped(OriginalEyeSkip::NoPlayer);return;
    }
    static std::atomic<uint64_t> lastMs{0};
    uint64_t at=static_cast<uint64_t>(SDL_GetTicks());
    uint64_t was=lastMs.load(std::memory_order_relaxed);
    if(was>0&&at>=was&&at-was<100){ // at most 10Hz JNI samples
        OriginalLocalFrameGapTrace().EyeSkipped(OriginalEyeSkip::Throttle);return;
    }
    if(!lastMs.compare_exchange_strong(was,at,std::memory_order_acq_rel)){
        OriginalLocalFrameGapTrace().EyeSkipped(OriginalEyeSkip::Contended);return;
    }
    // The sampled vectors may not borrow a later original launch identity.
    const uint32_t sampledEpisode=g_originalStageFileOpen.ActiveEpisode();
    // Pinned RanggaCasper/Black-Android hooks.cpp: kPlayerEye=0x100,
    // read via G<float> only after current player object was validated.
    const auto readable=[&](uint32_t offset) noexcept {
        return OriginalPlayerVectorReadable(original_player,offset,
            [](uint32_t at,uint32_t bytes) noexcept {
                return OriginalGuestSpanCommitted(at,bytes);
            });
    };
    OriginalEyeCm result{};
    if(!readable(0x100u)||!QuantizeOriginalEye(kernel::G<float>(original_player+0x100),
                            kernel::G<float>(original_player+0x104),
                            kernel::G<float>(original_player+0x108),result)){
        OriginalLocalFrameGapTrace().EyeSkipped(OriginalEyeSkip::Eye);return;
    }
    // The original actor BODY FEET are independently at +0xA0 (source-known
    // from the pinned MIT PC recomp's black_puppet_follow).
    OriginalBodyFeetCm body{};
    if(!readable(0xA0u)||!QuantizeOriginalBodyFeet(kernel::G<float>(original_player+0xA0),
                                  kernel::G<float>(original_player+0xA4),
                                  kernel::G<float>(original_player+0xA8),body)){
        OriginalLocalFrameGapTrace().EyeSkipped(OriginalEyeSkip::Body);return;
    }
    // Pinned original Xbox gameplay uses player+0xF0 forward to fire.
    // Read both feet and look on the same authenticated ORIGINAL thread.
    // An invalid original forward must never fabricate yaw from touch delta.
    if(!readable(0xF0u)){
        OriginalLocalFrameGapTrace().EyeSkipped(OriginalEyeSkip::ForwardSpan);return;
    }
    int32_t sourceYaw=0;
    if(!QuantizeOriginalForwardYaw(
          kernel::G<float>(original_player+0xF0u),
          kernel::G<float>(original_player+0xF8u),sourceYaw)){
        OriginalLocalFrameGapTrace().EyeSkipped(OriginalEyeSkip::Yaw);return;
    }
    // Same frontend state predicate as pinned original exit_menu.cpp.
    // A stable non-frontend original player is a diagnostic candidate only.
    // DO NOT send STORY_READY, PREPARE, COMMIT or modify original game state.
    const auto roots=CaptureOriginalEyeSceneRoots(
        layout::kGame,layout::kWorld,layout::kGameState,layout::kFrontEnd,
        [](uint32_t addr,uint32_t size) noexcept {
            return OriginalGuestSpanCommitted(addr,size);
        },
        [](uint32_t addr) noexcept {return kernel::R32(addr);});
    // Continue the negative observation path when roots are unavailable;
    // the existing scene, resource and publication gates must see the loss.
    const uint32_t game=roots.game,world=roots.world,state=roots.state;
    static NonFrontendOriginalPlayerWitness stable;
    if(stable.Observe(game,state,layout::kFrontEnd,world,true))
        SendSafeWorldCodeToAndroid(13); // coarse fixed event, NOT scene proof
    // A separate read-only source-linked ORIGINAL mission-core PHASE hint.
    // Pinned PC reference uses core+0x5AE0=0x1C to detect a running level;
    // owner original XBE CI44980186959 finds direct uses of +0x5AE0.
    // These facts do NOT yet verify game load completion or remote READY.
    const uint32_t coreEpisode=g_originalStageFileOpen.ActiveEpisode();
    const auto coreStream=g_originalStreamingStageHints.ForCorrelatedEpisode(coreEpisode);
    const auto resourcePair=g_originalStageFileOpen.ResourcePairForEpisode(coreEpisode);
    static OriginalCoreRunningPhaseWitness corePhase;
    // A genuine original core pointer is still a HINT; guard all subsequent
    // source reads with pinned native Xbox guest-page commitment.
    const uint64_t phaseEnd=static_cast<uint64_t>(world)+0x5AE0u+8u;
    const bool phaseReadable=world&&phaseEnd<=0x100000000ull&&
        OriginalGuestSpanCommitted(world+0x5AE0u,8u);
    const bool running=phaseReadable&&IsOriginalWorldRunning(
        kernel::R32(world+0x5AE0u),kernel::R32(world+0x5AE4u));
    // Exact live core/stream identity can retain a currently fresh pair
    // BEFORE stability. Stability/phase/identity/local gates remain separate.
    const uint64_t identityEnd=static_cast<uint64_t>(world)+0x5AEDu+1u;
    const bool identityReadable=world&&identityEnd<=0x100000000ull&&
        OriginalGuestSpanCommitted(world+0x5AECu,2u);
    const int coreLevel=identityReadable?
        static_cast<int>(kernel::G<uint8_t>(world+0x5AECu)):-1;
    const int coreStage=identityReadable?
        static_cast<int>(kernel::G<uint8_t>(world+0x5AEDu)):-1;
    OriginalStageResourceScene resourceScene{};
    if(running&&game&&state&&state!=game+layout::kFrontEnd&&identityReadable&&coreEpisode&&
       coreStream.episode==coreEpisode&&coreLevel==coreStream.level&&coreStage==coreStream.stage)
        resourceScene={coreEpisode,world,coreLevel,coreStage};
    // Shadow only: classify the gap between the exact eye-side observations
    // and original world-frame callbacks on this thread. Never feed the gate.
    const OriginalFrameSceneScope frameScope{
        resourceScene.episode,resourceScene.world,resourceScene.level,resourceScene.stage};
    const auto frameGap=OriginalLocalFrameGapTrace().Eye(frameScope,at);
    if(OriginalLocalFrameGapTrace().SampleSlow(frameGap.slowSegments,at))
        LOGR("BO_EYE_GAP_S%u_G%u_W%u_P%u_Q%u_R%u_V%u",frameGap.slowSegments,frameGap.gridSegments,
             frameGap.bodySegments,frameGap.presentSegments,frameGap.queueSegments,frameGap.replaySegments,
             frameGap.vulkanSegments);
    // Query only exact SDK backing allocations, not arbitrary readable game
    // heap objects. No positive lifetime conclusion from matching endpoints.
    struct BackingIO {
        uint32_t Size(uint32_t a)const noexcept{return mem::AllocationSize(a);}
        uint64_t System(uint32_t a,uint32_t n)const noexcept{
            return mem::CoopSystemAllocationGeneration(a,n);
        }
        uint64_t Contiguous(uint32_t a,uint32_t n)const noexcept{
            return mem::CoopContiguousAllocationGeneration(a,n);
        }
    };
    const auto boundaryBefore=ObserveOriginalBoundarySnapshot();
    auto backing=ObserveOriginalExactBacking(BackingIO{},frameScope);
    const auto boundaryAfter=ObserveOriginalBoundarySnapshot();
    if(OriginalObservedBoundaryFaults(boundaryBefore,boundaryAfter))backing={};
    static thread_local OriginalLifetimeGapTrace lifetimeTrace;
    const auto lifetimeGap=lifetimeTrace.Eye(frameScope,boundaryAfter,backing);
    if(frameGap.report){
        const unsigned key=(frameGap.gapBucket<<9)|(frameGap.entryBucket<<7)|
                           (frameGap.postBucket<<5)|frameGap.faults|
                           (lifetimeGap.boundaryMask<<12)|(lifetimeGap.backingCategory<<15)|
                           (frameGap.skips<<17);
        static std::atomic<unsigned> lastGapKey{UINT32_MAX};
        static std::atomic<unsigned> gapReports{0};
        if(lastGapKey.exchange(key,std::memory_order_relaxed)!=key){
            unsigned count=gapReports.load(std::memory_order_relaxed);
            while(count<16u){
                if(gapReports.compare_exchange_weak(count,count+1u,std::memory_order_relaxed)){
                    // One record prevents pairing unrelated lines across threads.
                    LOGR("OriginalSceneGapV2 gap=%u entry=%u post=%u faults=%u skips=%u boundaries=%u backing=%u",
                         frameGap.gapBucket,frameGap.entryBucket,frameGap.postBucket,frameGap.faults,
                         frameGap.skips,lifetimeGap.boundaryMask,lifetimeGap.backingCategory);
                    break;
                }
            }
        }
    }
    static OriginalStageResourceSceneEvidence resourceEvidence;
    OriginalStageSceneContinuityDiagnostic continuityDiagnostic{};
    const bool timedPair=resourceEvidence.Observe(resourcePair,resourceScene,at,&continuityDiagnostic);
    const bool dispatchPair=OriginalStageFrames().Eye(frameScope,OriginalDispatchOrdinal(),resourcePair.generation);
    static thread_local uint32_t dispatchReported=0;
    if(dispatchPair&&dispatchReported!=coreEpisode){
        dispatchReported=coreEpisode;
        SendSafeWorldCodeToAndroid(2242);
    }
    const bool paired=timedPair||dispatchPair;
    // Independent lifetime cap, change-only, fixed numeric predicates. Include
    // accepted transitions so a later revoke can be distinguished from repeats.
    // This must not reset/renew resourceEvidence or affect any readiness gate.
    // Accepted-sample delta jitter must not consume the revoke report budget.
    const uint32_t continuityCode=continuityDiagnostic.reason?
        continuityDiagnostic.reason*8u+continuityDiagnostic.deltaBucket:0u;
    static std::atomic<uint32_t> lastContinuityCode{0xFFFFFFFFu};
    static std::atomic<uint32_t> continuityReports{0};
    if(lastContinuityCode.exchange(continuityCode,std::memory_order_relaxed)!=continuityCode){
        uint32_t reports=continuityReports.load(std::memory_order_relaxed);
        while(reports<16u){
            if(continuityReports.compare_exchange_weak(reports,reports+1u,std::memory_order_relaxed)){
                LOGR("OriginalSceneContinuity reason=%u deltaBucket=%u",
                     continuityDiagnostic.reason,continuityDiagnostic.deltaBucket);
                break;
            }
        }
    }
    const bool candidateReady=coreEpisode&&world&&running&&
        stable.IsStable()&&paired&&coreStream.episode==coreEpisode;
    static uint32_t phaseQualifiedEpisode=0,phaseQualifiedWorld=0;
    if(!candidateReady){
        phaseQualifiedEpisode=0;phaseQualifiedWorld=0;
    }
    if(corePhase.Observe(coreEpisode,world,running?0x1Cu:0u,
                         stable.IsStable(),paired,coreStream.episode==coreEpisode)){
        phaseQualifiedEpisode=coreEpisode;phaseQualifiedWorld=world;
        SendSafeWorldCodeToAndroid(14); // source-gated RUNNING hint, NOT READY
    }
    // The MIT PC recomp checkpoint source reads canonical CORE level+stage
    // bytes at +0x5AEC/+0x5AED; unlike game+0x2020C/+0x2020E,
    // these may give a second independent stage-identity witness.
    // Guard the whole span on the genuine original game thread; this is
    // not proof of a loaded scene, safe loader ABI or host mission choice.
    static OriginalCoreStageIdentityWitness coreStageIdentity;
    const int identityCode=coreStageIdentity.Observe(
        coreEpisode,world,candidateReady&&
        phaseQualifiedEpisode==coreEpisode&&phaseQualifiedWorld==world,
        coreStream.level,coreStream.stage,identityReadable,coreLevel,coreStage);
    if(identityCode)SendSafeWorldCodeToAndroid(identityCode); // 67..69 hints only
    // Additional P0-readiness proof: at most one safe coarse event per
    // readiness category / launch episode. NO model pointer ever exported,
    // NO original actor/character writes and NO scene/mission READY.
    ObserveOriginalBotPoolSourceHint(coreEpisode,candidateReady&&
        phaseQualifiedEpisode==coreEpisode&&phaseQualifiedWorld==world);
    // The source-match class is a stronger read-only identity than file
    // opens alone. No engine scene-ready callback is inferred from it.
    const bool lookSourceMatched=coreStageIdentity.Matched(coreEpisode,world)&&
        !OriginalModHumanScenes().Retired(coreEpisode);
    // Independent original launch+selected stage+original stable world
    // correlation. Diagnostic only: NO READY and NO guest loader call.
    const int guestLaunchMatch=GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(
        coreEpisode,world,coreLevel,coreStage,lookSourceMatched);
    if(guestLaunchMatch)SendSafeWorldCodeToAndroid(guestLaunchMatch); // 81
    static OriginalRunningSceneSourceGate localSceneRun;
    const bool originalLocalSceneRunning=localSceneRun.Observe(
        coreEpisode,world,coreLevel,coreStage,lookSourceMatched);
    // Read-only gate diagnostic (not READY). Bit mnemonics, low to high:
    // EP, STREAM, PAIR_GEN, PAIR_FRESH, STABLE, RUNNING, ID_READ,
    // LEVEL_EQ, STAGE_EQ, PAIRED, PHASE_QUAL, LOOK_MATCH, LOCAL_RUN.
    // Only predicates leave the process: no identity/value/pointer payload.
    // Existing eye owner is exclusive; atomics also protect diagnostic-only
    // accounting without a lock around original leases or JNI. Lifetime cap
    // never resets on launch/room changes. First snapshot counts toward 16.
    const uint32_t gateMask=
        (coreEpisode?1u:0u) |
        ((coreEpisode&&coreStream.episode==coreEpisode)?1u<<1:0u) |
        (resourcePair.generation?1u<<2:0u) |
        (resourcePair.fresh?1u<<3:0u) |
        (stable.IsStable()?1u<<4:0u) |
        (running?1u<<5:0u) |
        (identityReadable?1u<<6:0u) |
        ((identityReadable&&coreLevel==coreStream.level)?1u<<7:0u) |
        ((identityReadable&&coreStage==coreStream.stage)?1u<<8:0u) |
        (paired?1u<<9:0u) |
        ((candidateReady&&phaseQualifiedEpisode==coreEpisode&&
          phaseQualifiedWorld==world)?1u<<10:0u) |
        (lookSourceMatched?1u<<11:0u) |
        (originalLocalSceneRunning?1u<<12:0u);
    static std::atomic<uint32_t> lastGateMask{0xFFFFFFFFu};
    static std::atomic<uint32_t> gateReports{0};
    if(lastGateMask.exchange(gateMask,std::memory_order_relaxed)!=gateMask){
        uint32_t reports=gateReports.load(std::memory_order_relaxed);
        while(reports<16u){
            if(gateReports.compare_exchange_weak(reports,reports+1u,
                                                 std::memory_order_relaxed)){
                LOGR("OriginalSceneGate mask=%u",static_cast<unsigned>(gateMask));
                break;
            }
        }
    }
    OriginalModHumanScenes().Observe(coreEpisode,world,
        static_cast<uint32_t>(coreLevel),static_cast<uint32_t>(coreStage),
        originalLocalSceneRunning&&lookSourceMatched,at);
    static bool sceneReported=false;
    const bool sceneQualified=originalLocalSceneRunning&&lookSourceMatched;
    if(sceneQualified!=sceneReported){
        sceneReported=sceneQualified;
        SendSafeWorldCodeToAndroid(sceneQualified?2143:2144);
    }
    // Same genuine original game thread and independently stable loaded level.
    // The actual other-human BODY source is checked again at DRAW time.
    // P0: Are real ORIGINAL AI-target slots available for later REAL
    // host-owned humans? Strict read-only; no actor insertion or AI change.
    ObserveOriginalAiTargetPoolSourceHint(coreEpisode,world,
        originalLocalSceneRunning&&lookSourceMatched);
    JNIEnv* env=nullptr;
    jobject activity=nullptr;
    jclass cls=nullptr;
    if(!AcquireOriginalEyeValueBridge(env,activity,cls))return;
    {
        static OriginalScenePadIntent padIntent;
        const int32_t padIntentFlags=padIntent.Observe(LocalPadTap(),sceneQualified,
            coreEpisode,world,coreLevel,coreStage,static_cast<uint64_t>(SDL_GetTicks()));
        jmethodID method=env->GetMethodID(cls,"coopRecordOriginalPlayerEye","(IIIIIIIIIIIZI)V");
        const ModHumanOriginalScene eyeScene{coreEpisode,world,
            static_cast<uint32_t>(coreLevel),static_cast<uint32_t>(coreStage),at};
        const auto eyeSceneCurrent=[&]() noexcept {
                return OriginalModHumanSceneCurrent(eyeScene,SDL_GetTicks())&&
                    OriginalGuestSpanCommitted(layout::kWorld,4u)&&
                    OriginalGuestSpanCommitted(world,0x5CC0u)&&
                    kernel::R32(layout::kWorld)==world&&
                    IsOriginalWorldRunning(kernel::R32(world+0x5AE0u),
                                           kernel::R32(world+0x5AE4u))&&
                    kernel::R32(original_player)==0x28CFE0u&&
                    kernel::R32(original_player+0xC4u)==2u&&
                    kernel::G<uint8_t>(world+0x5AECu)==eyeScene.level&&
                    kernel::G<uint8_t>(world+0x5AEDu)==eyeScene.stage&&
                    OriginalModHumanSceneCurrent(eyeScene,SDL_GetTicks());
            };
        // Read before the final source and age checks. This hint only controls
        // when the offline fixture anchors; never mix it into pad intent.
        struct LocalControlMemory {
            bool Contains(uint32_t p,uint32_t n)const noexcept{return OriginalGuestSpanCommitted(p,n);}
            uint32_t Read32(uint32_t p)const noexcept{return kernel::R32(p);}
            uint8_t Read8(uint32_t p)const noexcept{return kernel::G<uint8_t>(p);}
        };
        const bool padShaped=sceneQualified&&
            ReadOriginalLocalControlHints(LocalControlMemory{},world,original_player)==ControlPadShaped;
        const bool eyeSourceQualified=ConfirmOriginalEyePublication(sceneQualified,
            sampledEpisode,coreEpisode,world,original_player,at,
            []() noexcept {return static_cast<uint64_t>(SDL_GetTicks());},
            eyeSceneCurrent);
        // An unavailable qualified source also retires its pad-report floor.
        // Local diagnostic values are independent, but no expired vector
        // sample is sent at all, even for that diagnostic path.
        if(!eyeSourceQualified)padIntent=OriginalScenePadIntent{};
        uint32_t sourceAgeMs=0;
        if(method&&!env->ExceptionCheck()&&
           OriginalEyeSampleAgeMs(at,SDL_GetTicks(),sourceAgeMs))env->CallVoidMethod(activity,method,
            static_cast<jint>(result.x),static_cast<jint>(result.y),
            static_cast<jint>(result.z),static_cast<jint>(body.x),
            static_cast<jint>(body.y),static_cast<jint>(body.z),
            static_cast<jint>(sourceYaw),
            static_cast<jint>(eyeSourceQualified?coreEpisode:0u),
            static_cast<jint>(eyeSourceQualified?coreLevel:-1),
            static_cast<jint>(eyeSourceQualified?coreStage:-1),
            static_cast<jint>(eyeSourceQualified?padIntentFlags:0),
            static_cast<jboolean>(eyeSourceQualified&&padShaped),
            static_cast<jint>(sourceAgeMs));
        if(env->ExceptionCheck())env->ExceptionClear();
        // Only a source-matched ORIGINAL stage may become a value-only hint
        // for the room, never a scene-loaded report or STORY_READY.
        static uint64_t lastStageRefreshAt=0;
        if(!lookSourceMatched)lastStageRefreshAt=0;
        // Re-offer verified source stage at most every 2s, for late joiners.
        if(lookSourceMatched&&coreEpisode>0&&
           (identityCode==67||!lastStageRefreshAt||
            at<lastStageRefreshAt||at-lastStageRefreshAt>=2000u)){
            lastStageRefreshAt=at;
            jmethodID stageMethod=env->GetMethodID(
                cls,"coopRecordOriginalStageIdentity","(III)V");
            if(env->ExceptionCheck())env->ExceptionClear();
            else if(stageMethod){
                const OriginalStageHintSource expected{coreEpisode,game,world,state,coreLevel,coreStage};
                const auto readCurrent=[&]() noexcept -> OriginalStageHintSource {
                    if(g_originalStageFileOpen.ActiveEpisode()!=coreEpisode||
                       OriginalModHumanScenes().Retired(coreEpisode))return {};
                    const auto live=CaptureOriginalEyeSceneRoots(
                        layout::kGame,layout::kWorld,layout::kGameState,layout::kFrontEnd,
                        [](uint32_t addr,uint32_t size)noexcept{return OriginalGuestSpanCommitted(addr,size);},
                        [](uint32_t addr)noexcept{return kernel::R32(addr);});
                    if(live.game!=game||live.world!=world||live.state!=state||
                       !live.state||live.state==live.game+layout::kFrontEnd||
                       !OriginalGuestSpanCommitted(world+0x5AE0u,14u)||
                       !IsOriginalWorldRunning(kernel::R32(world+0x5AE0u),
                                               kernel::R32(world+0x5AE4u)))return {};
                    const int level=kernel::G<uint8_t>(world+0x5AECu);
                    const int stage=kernel::G<uint8_t>(world+0x5AEDu);
                    const auto stream=g_originalStreamingStageHints.ForCorrelatedEpisode(coreEpisode);
                    if(stream.episode!=coreEpisode||stream.level!=level||stream.stage!=stage||
                       g_originalStageFileOpen.ActiveEpisode()!=coreEpisode||
                       OriginalModHumanScenes().Retired(coreEpisode))return {};
                    return {coreEpisode,live.game,live.world,live.state,level,stage};
                };
                if(ConfirmOriginalStageHintPublication(coreStageIdentity,expected,at,
                     []()noexcept{return static_cast<uint64_t>(SDL_GetTicks());},readCurrent))
                    env->CallVoidMethod(activity,stageMethod,
                        static_cast<jint>(coreEpisode),
                        static_cast<jint>(coreLevel),static_cast<jint>(coreStage));
            }
            if(env->ExceptionCheck())env->ExceptionClear();
        }
        // 2nd independent 30-sample original level-running gate. Host may
        // register its LOCAL stage readiness; guest must ALSO have the exact
        // source-matched original launch and same authenticated TLS ticket.
        static uint64_t lastReadyAt=0;
        const bool sampleScene=originalLocalSceneRunning&&
            (!lastReadyAt||at<lastReadyAt||at-lastReadyAt>=1000u);
        if(sampleScene){
            lastReadyAt=at;
            OriginalGuestLaunchMatchKey guestKey{};
            const bool guestLaunch=GuestOriginalLaunchMatch().ReadMatchedKey(guestKey);
            const auto nativeReadyCurrent=[&]() noexcept {
                return eyeSourceQualified&&ConfirmOriginalEyePublication(sceneQualified,
                    sampledEpisode,coreEpisode,world,original_player,at,
                    []() noexcept {return static_cast<uint64_t>(SDL_GetTicks());},
                    eyeSceneCurrent);
            };
            const auto readySourceCurrent=[&]() noexcept {
                return ConfirmOriginalRunningReadySource(GuestOriginalLaunchMatch(),
                    guestLaunch,guestKey,coreEpisode,world,coreLevel,coreStage,nativeReadyCurrent);
            };
            if(readySourceCurrent()){
                jmethodID readyMethod=env->GetMethodID(
                    cls,"coopAttestOriginalRunningScene","(IIIIIIII[B)V");
                if(env->ExceptionCheck())env->ExceptionClear();
                else if(readyMethod){
                    // Bind the independently read guest identities under the
                    // same ticket check that queues the guest's stage READY.
                    jbyteArray objectives=guestLaunch?
                        ReadOriginalObjectivePayload(env,world,coreLevel,coreStage,
                            OriginalObjectivePayload::BindingIds):nullptr;
                    if(!env->ExceptionCheck()&&readySourceCurrent())
                        env->CallVoidMethod(activity,readyMethod,
                        static_cast<jint>(coreEpisode),
                        static_cast<jint>(coreLevel),static_cast<jint>(coreStage),
                        static_cast<jint>(guestLaunch?guestKey.sceneEpoch:0),
                        static_cast<jint>(guestLaunch?guestKey.rosterRevision:0),
                        static_cast<jint>(guestLaunch?guestKey.tokenHi:0),
                        static_cast<jint>(guestLaunch?guestKey.tokenLo:0),
                        static_cast<jint>(guestLaunch?guestKey.selfSlot:0),objectives);
                    if(objectives)env->DeleteLocalRef(objectives);
                }
                if(env->ExceptionCheck())env->ExceptionClear();
            }
            // Independent guest observation after the existing READY path.
            // Never poll the host inbox or inspect host-only actor resources.
            if(guestLaunch){
                static GuestControlTrace guestControls;
                const uint8_t fresh=guestControls.Sample(guestKey,world,readySourceCurrent,[&]() noexcept {
                    return ReadOriginalLocalControlHints(LocalControlMemory{},world,original_player);
                });
                for(unsigned i=0;i<5u;++i)
                    if(fresh&(1u<<i))SendSafeWorldCodeToAndroid(static_cast<int>(2180u+i));
            }
        }
        int peerMask=0;
        if(lookSourceMatched){
            jmethodID maskMethod=env->GetMethodID(
                cls,"coopHostAppearancePeerMaskFromGameThread","()I");
            if(env->ExceptionCheck())env->ExceptionClear();
            else if(maskMethod){
                peerMask=env->CallIntMethod(activity,maskMethod);
                if(env->ExceptionCheck()){
                    env->ExceptionClear();peerMask=0;
                }
            }
        }
        int signedHostEpoch=0;
        if(peerMask!=0&&originalLocalSceneRunning&&lookSourceMatched){
            jmethodID epochMethod=env->GetMethodID(cls,
               "coopHostCommittedOriginalSceneEpochFromGameThread","()I");
            if(env->ExceptionCheck())env->ExceptionClear();
            else if(epochMethod){
                signedHostEpoch=env->CallIntMethod(activity,epochMethod);
                if(env->ExceptionCheck()){
                    env->ExceptionClear();signedHostEpoch=0;
                }
            }
        }
        ObserveOriginalHumanLookPlanHint(coreEpisode,world,
            lookSourceMatched,static_cast<uint8_t>(peerMask));
        // Passive REAL original host physics pool check. The game can have
        // fewer than 3 safe proxies during NPC spawns; NEVER allocate here.
        ObserveOriginalHostPhysicsProxyReadiness(coreEpisode,
            original_player,static_cast<uint8_t>(peerMask),
            originalLocalSceneRunning&&lookSourceMatched);
        // Candidate readiness for 1-3 genuinely authenticated human inputs
        // plus independent ORIGINAL physics/AI/render resources; all values
        // read-only. No original host player2+ exists until engine ABI and
        // ownership lifecycle are separately implemented and proven.
        ObserveOriginalHostExtraActorGate(coreEpisode,world,original_player,
            static_cast<uint8_t>(peerMask),
            static_cast<uint32_t>(signedHostEpoch>0?signedHostEpoch:0),
            originalLocalSceneRunning&&lookSourceMatched);
        // Actually fetch the other REAL human's HOST-owned feet for a future
        // independent original-bot draw. Still NO original actor memory write.
        PollOriginalOtherHumanBodySource(env,activity,cls,
            originalLocalSceneRunning&&lookSourceMatched);
        // Host is SOLE producer of original AI-owned character source
        // values. Guests see them via signed TLS. Neither action mutates a
        // guest NPC, objective, weapon, damage or scripted scene.
        PublishOriginalHostNpcValues(env,activity,cls,coreEpisode,world,coreLevel,coreStage,
            originalLocalSceneRunning&&lookSourceMatched&&peerMask!=0,signedHostEpoch);
        // A READY sample is not COMMIT. First committed eye sample, then
        // periodic 1Hz or one bounded early capture after a verified
        // original checkpoint advance. No new hook or objective writer.
        auto& objectiveCadence=OriginalHostObjectiveCadence();
        if(objectiveCadence.Take(coreEpisode,world,coreLevel,coreStage,signedHostEpoch,at)){
            const uint64_t objectiveStarted=static_cast<uint64_t>(SDL_GetTicks());
            // Pin the complete HOST ticket BEFORE capturing LevelDat.
            // The shared prop-ticket facade already includes session128,
            // token64, roster revision, epoch and participant mask.
            jmethodID capture=env->GetMethodID(cls,"coopCaptureOriginalHostPropTicket","(III)[I");
            if(env->ExceptionCheck())env->ExceptionClear();
            else if(capture){
                auto expected=static_cast<jintArray>(env->CallObjectMethod(activity,capture,
                    static_cast<jint>(coreEpisode),static_cast<jint>(coreLevel),
                    static_cast<jint>(coreStage)));
                jint capturedEpoch=0;
                if(!env->ExceptionCheck()&&expected&&env->GetArrayLength(expected)==9&&
                   !env->ExceptionCheck()){
                    env->GetIntArrayRegion(expected,0,1,&capturedEpoch);
                    if(!env->ExceptionCheck()&&capturedEpoch==signedHostEpoch){
                        jmethodID publish=env->GetMethodID(cls,
                            "coopPublishOriginalHostObjectives","([IIIIJ[BI)V");
                        ModHumanOriginalScene objectiveScene{};
                        uint32_t objectiveAgeMs=0;
                        if(!env->ExceptionCheck()&&publish&&
                           objectiveStarted>=at&&
                           OriginalHostObjectiveSourceAgeMs(objectiveStarted,SDL_GetTicks(),objectiveAgeMs)&&
                           OriginalModHumanScenes().Read(SDL_GetTicks(),objectiveScene)&&
                           objectiveScene.episode==coreEpisode&&objectiveScene.world==world&&
                           objectiveScene.level==coreLevel&&objectiveScene.stage==coreStage&&
                           OriginalModHumanSceneCurrent(objectiveScene,SDL_GetTicks())){
                            bool unstableState=false;
                            jbyteArray objectives=ReadOriginalObjectivePayload(env,world,coreLevel,coreStage,
                                OriginalObjectivePayload::StateRecords,&unstableState);
                            if(objectives){
                                if(OriginalModHumanSceneCurrent(objectiveScene,SDL_GetTicks())&&
                                   OriginalHostObjectiveSourceAgeMs(objectiveStarted,SDL_GetTicks(),objectiveAgeMs))
                                    env->CallVoidMethod(activity,publish,expected,
                                        static_cast<jint>(coreEpisode),static_cast<jint>(coreLevel),
                                        static_cast<jint>(coreStage),static_cast<jlong>(at),objectives,
                                        static_cast<jint>(objectiveAgeMs));
                                env->DeleteLocalRef(objectives);
                            }else if(unstableState&&!env->ExceptionCheck()&&
                                OriginalModHumanSceneCurrent(objectiveScene,SDL_GetTicks())){
                                // No payload reached Java. One bounded fresh
                                // capture, with a NEW exact ticket query on
                                // the next eligible original eye sample.
                                objectiveCadence.ResampleAfterUnstableRead(coreEpisode,world,
                                    coreLevel,coreStage,signedHostEpoch,at,SDL_GetTicks());
                            }
                        }
                    }
                }
                if(env->ExceptionCheck())env->ExceptionClear();
                if(expected)env->DeleteLocalRef(expected);
            }
        }
        PollHostNpcValuesOnOriginalGuestThread(env,activity,cls,
            originalLocalSceneRunning&&lookSourceMatched);
        // Immutable host-world change events enter a bounded ORIGINAL
        // guest game-thread inbox. Applying them requires a future proven
        // native stable-object identity lookup; NEVER write objects here.
        PollHostObjectEventsOnOriginalGuestThread(env,activity,cls,world,
            originalLocalSceneRunning&&lookSourceMatched);
        env->DeleteLocalRef(cls);
    }
    env->DeleteLocalRef(activity);
    // Only a STABLE original non-frontend player and fresh file-open pair
    // from the SAME original launch episode. No stale previous mission files.
    // This STILL DOES NOT prove selected mission, scene loaded or safe READY.
    if(stable.IsStable()){
        int folder=-1;uint32_t episode=0;
        if(g_originalStageFileOpen.TakeCandidateFromOriginalPlayer(folder,episode)){
            SendSafeWorldCodeToAndroid(30+folder);
            // Pair three unverified original WORD XBE fields sampled only at
            // this launch with the actual later level resource file opens.
            // Exact candidate values 0..7 only, all other values one UNKNOWN
            // bucket. Nothing here calls a stage loader or STORY_READY.
            const auto hints=g_originalMissionFieldHints.ForCorrelatedEpisode(episode);
            if(hints.episode==episode){
                const int a=EncodeOriginalMissionFieldEvent(0,hints.readCandidate,folder);
                const int bPre=EncodeOriginalMissionFieldEvent(1,hints.launchBeforeCandidate,folder);
                const int bPost=EncodeOriginalMissionFieldEvent(2,hints.launchAfterCandidate,folder);
                const int c=EncodeOriginalMissionFieldEvent(3,hints.menuCandidate,folder);
                if(a>=0)SendSafeWorldCodeToAndroid(a);
                if(bPre>=0)SendSafeWorldCodeToAndroid(bPre);
                if(bPost>=0)SendSafeWorldCodeToAndroid(bPost);
                if(c>=0)SendSafeWorldCodeToAndroid(c);
            }
            // A stronger source-proven streaming ENTRY, correlated to the
            // SAME original launch episode and ORIGINAL successful level file
            // opens, but NEVER a loaded scene/mission ID/READY.
            const auto stream=g_originalStreamingStageHints.ForCorrelatedEpisode(episode);
            if(stream.episode==episode){
                const int event=EncodeOriginalStreamingStageHint(
                    stream.level,stream.stage,folder);
                if(event>=0)SendSafeWorldCodeToAndroid(event);
            }
        }
    }
}
} // namespace blackcoop
