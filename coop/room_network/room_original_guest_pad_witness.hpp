// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Genuine ORIGINAL BLACK player update -> already polled and TOUCH-MERGED
// Xbox port0 values -> room GUEST TLS queue after Java verifies COMMIT.
// Android touchscreen is confirmed by source native/input.cpp::Poll/Apply
// and by owner CL/video 2026-11-22. No duplicate Poll or guest memory writes.
#pragma once
#include "coop/room_original_guest_pad_contract.hpp"
#include "coop/room_original_eye_contract.hpp"
#include "coop/room_original_guest_span.hpp"
#include "coop/room_original_scene_scope_witness.hpp"
#include "coop/room_original_running_scene_source_gate.hpp"
#include "coop/room_original_guest_launch_match_witness.hpp"
#include "game/layout.h"
#include "kernel/kernel.h"
#include "coop/room_original_local_pad_tap.hpp"
#include "coop/room_world_tick.hpp"
#include <jni.h>
#include <atomic>
namespace blackcoop {
// The original player callback alone is not local admission to a still
// committed room. Require the independently matched current original world
// AND launch ticket; live load/unload fields close the gap between eye polls.
inline bool ReadOriginalGuestPadScope(uint32_t player,uint64_t now,
        ModHumanOriginalScene& scene,OriginalGuestLaunchMatchKey& key)noexcept{
    if(!OriginalModHumanScenes().Read(now,scene)||
       !OriginalModHumanSceneCurrent(scene,now)||
       !GuestOriginalLaunchMatch().ReadMatchedKey(key,scene.world)||
       !ValidOriginalGuestCanonicalScope(key)||
       key.originalEpisode!=scene.episode||key.level!=scene.level||key.stage!=scene.stage||
       uint64_t(scene.world)+layout::kWorldPlayer!=player||
       !OriginalGuestSpanCommitted(layout::kWorld,4u)||kernel::R32(layout::kWorld)!=scene.world||
       !OriginalGuestSpanCommitted(scene.world+0x5AE0u,14u)||
       !IsOriginalWorldRunning(kernel::R32(scene.world+0x5AE0u),kernel::R32(scene.world+0x5AE4u))||
       kernel::G<uint8_t>(scene.world+0x5AECu)!=key.level||
       kernel::G<uint8_t>(scene.world+0x5AEDu)!=key.stage)return false;
    return kernel::R32(layout::kWorld)==scene.world&&OriginalModHumanSceneCurrent(scene,now);
}
inline void OfferOriginalGuestController(JNIEnv* env,jobject activity,
                                         jclass cls,uint32_t originalPlayer)noexcept{
    auto& reports=OriginalGuestPadReports();
    if(!env||!activity||!cls){reports.Reset();return;}
    // SOURCE capture is made in native/input.cpp only once, AFTER touch::Apply
    // but BEFORE the ORIGINAL upstream app::kGame.pad callback. No second
    // Poll is allowed here: the original game controls must remain intact.
    const auto now=static_cast<uint64_t>(SDL_GetTicks());
    ModHumanOriginalScene scene{};
    OriginalGuestLaunchMatchKey scope{};
    const bool qualified=ReadOriginalGuestPadScope(originalPlayer,now,scene,scope);
    // Establish the qualification floor before any JNI preparation. Do
    // not retain this first report as the one to publish.
    (void)reports.Observe(LocalPadTap(),qualified,scope,scene.world,now);
    if(!qualified)return;
    jmethodID method=env->GetMethodID(cls,
        "coopOfferOriginalGuestController","(IIIIIIIIIIIIIIZZI)Z");
    if(env->ExceptionCheck()){env->ExceptionClear();reports.Reset();return;}
    if(!method){reports.Reset();return;}
    // Source-verified ORIGINAL actor forward (the gun uses player+0xF0).
    // A missing/invalid forward retains legacy 0 but logs separately.
    int32_t yaw=0;
    const bool actualYaw=originalPlayer&&
      static_cast<uint64_t>(originalPlayer)+0xFCu<=0x100000000ull&&
      OriginalGuestSpanCommitted(originalPlayer+0xF0u,12u)&&
      QuantizeOriginalForwardYaw(
        kernel::G<float>(originalPlayer+0xF0u),
        kernel::G<float>(originalPlayer+0xF8u),yaw);
    if(!actualYaw){
      static std::atomic<bool> reportedMissing{false};
      bool expected=false;
      if(reportedMissing.compare_exchange_strong(expected,true))
        SendSafeWorldCodeToAndroid(104); // source yaw missing, not fake heading
    }
    ModHumanOriginalScene currentScene{};
    OriginalGuestLaunchMatchKey currentScope{};
    if(!ReadOriginalGuestPadScope(originalPlayer,SDL_GetTicks(),currentScene,currentScope)||
       currentScene.world!=scene.world||!SameOriginalGuestCanonicalScope(scope,currentScope)){
        reports.Reset();return;
    }
    // Method lookup and heading/scene checks may have taken time. Use
    // the latest already captured report, at the final native time, so a
    // release or expiry during preparation cannot renew held controls.
    // No second input::Poll, new wire field, or engine input callback.
    const auto sendAt=static_cast<uint64_t>(SDL_GetTicks());
    if(!OriginalModHumanSceneCurrent(currentScene,sendAt)){
        reports.Reset();return;
    }
    const OriginalLocalPadFrame report=reports.Observe(LocalPadTap(),true,
        currentScope,currentScene.world,sendAt);
    const auto command=QuantizeOriginalGuestPad(report.connected,report.lx,
        report.ly,report.a,report.rightTrigger);
    const jboolean accepted=env->CallBooleanMethod(activity,method,
        static_cast<jint>(scope.originalEpisode),static_cast<jint>(scope.level),
        static_cast<jint>(scope.stage),static_cast<jint>(scope.sceneEpoch),
        static_cast<jint>(scope.rosterRevision),static_cast<jint>(scope.tokenHi),
        static_cast<jint>(scope.tokenLo),static_cast<jint>(scope.selfSlot),
        static_cast<jint>(scope.participants),
        static_cast<jint>(command.moveX),static_cast<jint>(command.moveY),
        static_cast<jint>(yaw),static_cast<jint>(report.connected?report.rx:0),
        static_cast<jint>(report.connected?report.ry:0),static_cast<jboolean>(command.fire),
        static_cast<jboolean>(command.jump),
        // A disconnected/expired report produces a new neutral command.
        // Otherwise carry the age of the exact captured axes and buttons,
        // never a raw SDL timestamp in Java's different monotonic domain.
        static_cast<jint>(report.connected?report.ageMs:0u));
    if(env->ExceptionCheck()){env->ExceptionClear();reports.Reset();return;}
    if(accepted){
        static std::atomic<bool> firstAccepted{false},firstTouch{false};
        bool expected=false;
        if(firstAccepted.compare_exchange_strong(expected,true,
             std::memory_order_acq_rel))
            SendSafeWorldCodeToAndroid(65);
        expected=false;
        if(report.fromTouch&&firstTouch.compare_exchange_strong(expected,true,
             std::memory_order_acq_rel))
            SendSafeWorldCodeToAndroid(66);
    }
}
} // namespace blackcoop
