// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Real TLS trusted remote human input -> ORIGINAL BLACK game thread inbox.
// No AI, original actor writes, guest CallGuest, client snapshots or READY.
// A source-verified local player update is the sole caller of this adapter.
#pragma once
#include "coop/room_original_host_inbox.hpp"
#include "coop/room_original_host_remote_pad_plan.hpp"
#include "coop/room_original_guest_host_world_witness.hpp"
#include "coop/room_original_guest_pad_witness.hpp"
#include "coop/room_world_tick.hpp"
#include <jni.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_system.h>
#include <array>
#include <atomic>
#include <cstdint>
namespace blackcoop {
// This uses REAL TLS game-thread intake, not synthetic network fixtures.
// Live Android original player2/3/4 engine setup is NOT implemented.
// Read-only until independent source-backed native actor readiness exists.
inline bool PreviewOriginalAuthenticatedRemotePort(uint32_t epoch,uint8_t port,
    bool originalSceneVerified,bool originalNativeActorReady,
    OriginalHostRemotePadValue& candidate)noexcept{
    return OriginalHostRemotePadPlan::Preview(OriginalHostHumanInputs(),epoch,
        port,originalSceneVerified,originalNativeActorReady,candidate);
}
inline void PollOriginalHostHumanInputs(JNIEnv* env,jobject activity,jclass cls)noexcept{
    auto& inbox=OriginalHostHumanInputs();
    if(!env||!activity||!cls){inbox.ClearCommands();return;}
    jmethodID method=env->GetMethodID(cls,
        "coopPollTrustedHumanInputsFromGameThread","()[I");
    if(env->ExceptionCheck()){env->ExceptionClear();inbox.ClearCommands();return;}
    if(!method){inbox.ClearCommands();return;}
    const auto queryStarted=std::chrono::steady_clock::now();
    jobject reply=env->CallObjectMethod(activity,method);
    if(env->ExceptionCheck()){
        env->ExceptionClear();
        inbox.ClearCommands();
        return;
    }
    if(!reply){inbox.ClearCommands();return;}
    jintArray frame=static_cast<jintArray>(reply);
    const jsize n=env->GetArrayLength(frame);
    if(env->ExceptionCheck()){
        env->ExceptionClear();env->DeleteLocalRef(frame);inbox.ClearCommands();return;
    }
    constexpr auto kMaxFrame=OriginalHostHumanInbox::kMaxScopedFrame;
    if(n<2||n>static_cast<jsize>(kMaxFrame)){
        inbox.ClearCommands();
        env->DeleteLocalRef(frame);
        return;
    }
    std::array<jint,kMaxFrame> raw{};
    env->GetIntArrayRegion(frame,0,n,raw.data());
    if(env->ExceptionCheck()){
        env->ExceptionClear();
        inbox.ClearCommands();
        env->DeleteLocalRef(frame);
        return;
    }
    env->DeleteLocalRef(frame);
    std::array<int32_t,kMaxFrame> safe{};
    for(jsize i=0;i<n;++i)safe[static_cast<size_t>(i)]=static_cast<int32_t>(raw[static_cast<size_t>(i)]);
    if(inbox.IngestScoped(safe.data(),static_cast<size_t>(n),
                    std::chrono::steady_clock::now(),queryStarted,
                    []()noexcept{return std::chrono::steady_clock::now();})!=0){
        // Once per process; no input renewal, second poll or actor dispatch.
        const unsigned intent=inbox.PairIntent();
        static std::atomic<unsigned> reported{0};
        const unsigned fresh=intent&~reported.fetch_or(intent,std::memory_order_relaxed);
        if(fresh&1u)SendSafeWorldCodeToAndroid(2157);
        if(fresh&2u)SendSafeWorldCodeToAndroid(2158);
        static std::atomic<bool> first{false};
        bool expected=false;
        if(first.compare_exchange_strong(expected,true,std::memory_order_acq_rel))
            SendSafeWorldCodeToAndroid(15); // first verified game-thread input ONLY
    }
}
// Unlike the original camera diagnostics (10Hz), human movement ingress is
// sampled from the same ORIGINAL player game-thread hook at <=40Hz. This is
// transport intake only; no original character/body or mission writes.
inline void ObserveOriginalHostInputTick(uint32_t originalPlayer)noexcept{
    static std::atomic<uint64_t> lastPollMs{0};
    const uint64_t now=static_cast<uint64_t>(SDL_GetTicks());
    uint64_t last=lastPollMs.load(std::memory_order_relaxed);
    if(last&&now>=last&&now-last<25)return;
    if(!lastPollMs.compare_exchange_strong(last,now,std::memory_order_acq_rel))
        return;
    // Both reads share this JNI acquisition boundary. A failed outer
    // acquisition must not bypass the guest world's normal revocation.
    const auto clearReads=[]()noexcept{
        OriginalHostHumanInputs().ClearCommands();
        OriginalGuestHostWorld().InvalidateValues();
        OriginalGuestPadReports().Reset();
    };
    JNIEnv* env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    if(!env){clearReads();return;}
    jobject activity=static_cast<jobject>(SDL_GetAndroidActivity());
    if(!activity||env->ExceptionCheck()){
        if(env->ExceptionCheck())env->ExceptionClear();
        if(activity)env->DeleteLocalRef(activity);
        clearReads();return;
    }
    jclass cls=env->GetObjectClass(activity);
    if(!cls||env->ExceptionCheck()){
        if(env->ExceptionCheck())env->ExceptionClear();
        if(cls)env->DeleteLocalRef(cls);
        env->DeleteLocalRef(activity);
        clearReads();return;
    }
    PollOriginalHostHumanInputs(env,activity,cls);
    PollOriginalGuestHostWorld(env,activity,cls);
    OfferOriginalGuestController(env,activity,cls,originalPlayer);
    env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
}
} // namespace blackcoop
