// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Shared acquisition for the eye-thread value reads; not a network reset.
#pragma once
#include "coop/room_original_guest_host_npc_witness.hpp"
#include "coop/room_other_human_body_source_witness.hpp"
#include <jni.h>
#include <SDL3/SDL_system.h>

namespace blackcoop {
// An unavailable bridge has not dequeued object events. Revoke only the
// two cached value sources; the ordered object FIFO has its own authority.
inline bool AcquireOriginalEyeValueBridge(JNIEnv*& env,jobject& activity,
                                          jclass& cls) noexcept {
    env=static_cast<JNIEnv*>(SDL_GetAndroidJNIEnv());
    activity=nullptr;cls=nullptr;
    const auto unavailable=[&]() noexcept {
        if(env){
            if(env->ExceptionCheck())env->ExceptionClear();
            if(cls)env->DeleteLocalRef(cls);
            if(activity)env->DeleteLocalRef(activity);
        }
        activity=nullptr;cls=nullptr;
        AllOtherHumanBodies().Reset();
        GuestOriginalHostNpcs().InvalidateValues();
        return false;
    };
    if(!env||env->ExceptionCheck())return unavailable();
    activity=static_cast<jobject>(SDL_GetAndroidActivity());
    if(!activity||env->ExceptionCheck())return unavailable();
    cls=env->GetObjectClass(activity);
    if(!cls||env->ExceptionCheck())return unavailable();
    return true; // caller owns both local refs
}
} // namespace blackcoop
