// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// ORIGINAL BLACK launch call wrapper sub_00124CF0, which the pinned source
// documents as "mission starts on chosen difficulty, nothing if closed."
// Observe the source-confirmed difficulty BEFORE that call; ZERO original
// game writes. Never auto prepare the story, READY, COMMIT, or call a loader.
#pragma once
#include "coop/room_original_launch_difficulty_contract.hpp"
#include "coop/room_original_guest_launch_match_witness.hpp"
#include "coop/room_original_guest_prepared_story_witness.hpp"
#include "coop/room_original_frame_continuity_contract.hpp"
#include "coop/room_world_tick.hpp"
#include "kernel/coop_stage_resource_contract.hpp"
#include "coop/room_original_mission_field_hint.hpp"
#include "coop/room_original_running_scene_source_gate.hpp"
#include "coop/room_original_scene_scope_witness.hpp"
#include "coop/room_original_guest_span.hpp"
#include "game/layout.h"
#include "xdk/hle.h"
#include "core/log.h"
#include <cstdint>
namespace blackcoop {
// Reuse the independently qualified original scene and thread witness.
// Unreadable/replaced world or changed stage is NOT positive unload evidence.
inline OriginalUnloadPhaseSample ReadOriginalUnloadPhase(
        uint32_t episode,uint32_t world,int level,int stage)noexcept{
    OriginalUnloadPhaseSample value{episode,world,0,0,level,stage};
    constexpr uint32_t root=0x002D45D4u;
    if(!value.Exact()||g_originalStageFileOpen.ActiveEpisode()!=episode||
       !OriginalGuestSpanCommitted(root,4u)||kernel::R32(root)!=world||
       !OriginalGuestSpanCommitted(world+0x5AE0u,14u)||
       kernel::G<uint8_t>(world+0x5AECu)!=level||
       kernel::G<uint8_t>(world+0x5AEDu)!=stage)return {};
    value.load=kernel::R32(world+0x5AE0u);
    value.unload=kernel::R32(world+0x5AE4u);
    if(kernel::R32(root)!=world||g_originalStageFileOpen.ActiveEpisode()!=episode)
        return {};
    return value;
}
inline OriginalUnloadPhaseSample ObserveOriginalUnloadBefore()noexcept{
    const auto now=static_cast<uint64_t>(SDL_GetTicks());
    ModHumanOriginalScene scene{};
    if(!OriginalModHumanScenes().Read(now,scene)||
       !OriginalModHumanSceneCurrent(scene,now))return {};
    const auto sample=ReadOriginalUnloadPhase(scene.episode,scene.world,
        static_cast<int>(scene.level),static_cast<int>(scene.stage));
    return IsOriginalWorldRunning(sample.load,sample.unload)?sample:OriginalUnloadPhaseSample{};
}
inline void ObserveOriginalUnloadAfter(const OriginalUnloadPhaseSample& before)noexcept{
    if(!before.Exact())return;
    const auto after=ReadOriginalUnloadPhase(before.episode,before.world,before.level,before.stage);
    if(!ObservedOriginalRunningUnload(before,after))return;
    // Revoke the native scene and guest launch evidence even if Android
    // cannot receive the callback. This is local authority, not a loader.
    if(!OriginalModHumanScenes().Retire(before.episode,before.world,
        static_cast<uint32_t>(before.level),static_cast<uint32_t>(before.stage)))return;
    GuestOriginalLaunchMatch().RetireOriginalUnload(before.episode);
    // No pointer, memory bytes or engine operation crosses JNI. Java
    // independently checks the matching source and role on its game thread.
    JNIEnv* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    if(!env||env->ExceptionCheck())return;
    if(env->PushLocalFrame(2)<0){
        if(env->ExceptionCheck())env->ExceptionClear();
        return;
    }
    jobject activity=static_cast<jobject>(SDL_GetAndroidActivity());
    if(activity&&!env->ExceptionCheck()){
        jclass cls=env->GetObjectClass(activity);
        if(cls&&!env->ExceptionCheck()){
            jmethodID method=env->GetMethodID(cls,"coopRetireOriginalSceneUnload","(III)V");
            if(method&&!env->ExceptionCheck())
                env->CallVoidMethod(activity,method,static_cast<jint>(before.episode),
                    static_cast<jint>(before.level),static_cast<jint>(before.stage));
        }
    }
    if(env->ExceptionCheck())env->ExceptionClear();
    env->PopLocalFrame(nullptr);
}
inline uint32_t ObserveOriginalLaunchDifficulty() noexcept{
    OriginalLocalFrameGapTrace().LifecycleBoundary(); // shadow diagnostic only
    // Source proof: pinned Black-Android cheats.cpp kDifficulty=0x2014C,
    // layout.h kGame=0x2D45F0. This field is not mission/stage selection.
    // New original launch attempt invalidates all previous observed files.
    // Its epoch is diagnostic only; it NEVER creates a story ticket.
    const uint32_t epoch=g_originalStageFileOpen.BeginOriginalLaunchAttempt();
    GuestOriginalLaunchMatch().ObserveOriginalLaunchAttempt(epoch);
    // Exact pre-call guest PREPARE capture, not the periodic frontend cache.
    // Host/no pending story returns empty; no READY or game write here.
    if(epoch)ObserveOriginalGuestPreparedStoryFrontend(epoch);
    const auto diagnostic=g_originalStageFileOpen.ObserveDiagnosticLifecycle(4);
    if(diagnostic.emit)
        LOGR("BO_STAGE_OPEN_DIAG_R%u_C%u_W%u_B%u_E%u",diagnostic.route,diagnostic.classification,diagnostic.reason,diagnostic.elapsedBucket,unsigned(diagnostic.episodePresent));
    // Private original XBE WIDTH source evidence CI44977857722:
    // 0x2D0D60 and 0x2D0D68 accessed as WORD, not DWORD! A 32-bit
    // read included unrelated neighboring memory. The menu 0x2EC598
    // is another WORD-write candidate; no field is a proven mission ID.
    // All reads strictly source-sized and NEVER written to original game.
    g_originalMissionFieldHints.CaptureAtOriginalLaunch(
        epoch,kernel::R16(0x2D0D60),kernel::R16(0x2D0D68),
        kernel::R16(0x2EC598));
    constexpr uint32_t kDifficulty=0x2014C;
    uint32_t game=kernel::R32(layout::kGame);
    uint32_t value=game?kernel::R32(game+kDifficulty):0xffffffffu;
    static OriginalLaunchDifficultyOnce events;
    const int code=events.Observe(game!=0,value);
    if(code)SendSafeWorldCodeToAndroid(static_cast<jint>(code));
    return epoch;
}
// The native original function has a source-observed WORD write inside it.
// Read B again AFTER it returns; still no proof of mission or stage identity.
inline void ObserveOriginalLaunchReturn(uint32_t episode) noexcept {
    if(episode)g_originalMissionFieldHints.CompleteOriginalLaunch(
        episode,kernel::R16(0x2D0D68));
}
} // namespace blackcoop
