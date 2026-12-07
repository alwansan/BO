// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Original BLACK game-thread read of authenticated HOST canonical world data
// on each connected guest. NO scene loader, actor creation, NPC AI or game
// memory writes. Uses same JNI class/activity as the 40Hz trusted input poll.
#pragma once
#include "coop/room_original_guest_host_world_contract.hpp"
#include "coop/room_world_tick.hpp"
#include "coop/room_original_guest_launch_match_witness.hpp"
#include <jni.h>
#include <SDL3/SDL.h>
#include <array>
#include <atomic>
#include <cstdint>
namespace blackcoop {
inline OriginalGuestHostWorldInbox& OriginalGuestHostWorld()noexcept{
    static OriginalGuestHostWorldInbox world;
    return world;
}
inline void PollOriginalGuestHostWorld(JNIEnv* env,jobject activity,jclass cls)noexcept{
    if(!env||!activity||!cls){OriginalGuestHostWorld().InvalidateValues();return;}
    OriginalGuestLaunchMatchKey captured{};
    if(!GuestOriginalLaunchMatch().ReadMatchedKey(captured)||
       !ValidOriginalGuestCanonicalScope(captured)){
     OriginalGuestHostWorld().InvalidateValues();return;
    }
    jmethodID method=env->GetMethodID(cls,
        "coopPollHostWorldSnapshotFromGameThread","()[I");
    if(env->ExceptionCheck()){env->ExceptionClear();OriginalGuestHostWorld().InvalidateValues();return;}
    if(!method){OriginalGuestHostWorld().InvalidateValues();return;}
    // Start the native duration no later than the Java receive-age read.
    const uint64_t queryStarted=static_cast<uint64_t>(SDL_GetTicks());
    jobject response=env->CallObjectMethod(activity,method);
    if(env->ExceptionCheck()){
        env->ExceptionClear();OriginalGuestHostWorld().InvalidateValues();
        if(response)env->DeleteLocalRef(response);
        return;
    }
    if(!response){OriginalGuestHostWorld().InvalidateValues();return;}
    jintArray frame=static_cast<jintArray>(response);
    const jsize n=env->GetArrayLength(frame);
    if(env->ExceptionCheck()||n<4||n>37){
        if(env->ExceptionCheck())env->ExceptionClear();
        OriginalGuestHostWorld().InvalidateValues();env->DeleteLocalRef(frame);return;
    }
    std::array<jint,37> received{};
    env->GetIntArrayRegion(frame,0,n,received.data());
    if(env->ExceptionCheck()){
        env->ExceptionClear();OriginalGuestHostWorld().InvalidateValues();
        env->DeleteLocalRef(frame);return;
    }
    env->DeleteLocalRef(frame);
    std::array<int32_t,37> safe{};
    for(jsize i=0;i<n;i++)safe[static_cast<size_t>(i)]=
        static_cast<int32_t>(received[static_cast<size_t>(i)]);
    auto& inbox=OriginalGuestHostWorld();
    OriginalGuestLaunchMatchKey scope{};
    if(!DecodeOriginalGuestCanonicalScope(safe.data(),static_cast<size_t>(n),scope)||
       n<13||safe[11]<2||safe[11]>4||n!=13+6*safe[11]||
       safe[static_cast<size_t>(n)-1]<0||safe[static_cast<size_t>(n)-1]>350||
       !queryStarted){
        inbox.InvalidateValues();return;
    }
    // An authenticated Java reply still needs the same independently
    // matched native launch before any scoped tick is accepted.
    OriginalGuestLaunchMatchKey live{};
    if(!SameOriginalGuestCanonicalScope(captured,scope)||
       !GuestOriginalLaunchMatch().ReadMatchedKey(live)||
       !SameOriginalGuestCanonicalScope(captured,live)){
     inbox.InvalidateValues();return;
    }
    const auto budget=static_cast<uint32_t>(safe[static_cast<size_t>(n)-1]);
    if(inbox.IngestScoped(scope,safe.data()+kOriginalCanonicalScopeWords,
                       static_cast<size_t>(n)-kOriginalCanonicalScopeWords-1u,
                       queryStarted,budget,[]()noexcept{return static_cast<uint64_t>(SDL_GetTicks());})&&
       inbox.Fresh(static_cast<uint64_t>(SDL_GetTicks()))){
        static std::atomic<bool> logged{false};
        bool prior=false;
        if(logged.compare_exchange_strong(prior,true,std::memory_order_acq_rel))
            SendSafeWorldCodeToAndroid(16);
    }
}
} // namespace blackcoop
