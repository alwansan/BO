// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Host's NPC state arrives on an original BLACK GUEST engine thread via
// authenticated TLS->JNI. Values ONLY; never edits guest NPC AI or health.
#pragma once
#include "coop/room_original_guest_host_npc_contract.hpp"
#include "coop/room_world_tick.hpp"
#include "coop/room_original_guest_launch_match_witness.hpp"
#include <jni.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_system.h>
#include <array>
#include <cstdint>
namespace blackcoop {
inline OriginalGuestHostNpcInbox& GuestOriginalHostNpcs()noexcept {
 static OriginalGuestHostNpcInbox inbox;return inbox;
}
inline void PollHostNpcValuesOnOriginalGuestThread(
 JNIEnv* env,jobject activity,jclass cls,bool originalSceneVerified)noexcept{
 if(!originalSceneVerified){GuestOriginalHostNpcs().InvalidateValues();return;}
 if(!env||!activity||!cls){GuestOriginalHostNpcs().InvalidateValues();return;}
 OriginalGuestLaunchMatchKey captured{};
 if(!GuestOriginalLaunchMatch().ReadMatchedKey(captured)||
    !ValidOriginalGuestCanonicalScope(captured)){
  GuestOriginalHostNpcs().InvalidateValues();return;
 }
 jmethodID method=env->GetMethodID(cls,
  "coopPollHostOriginalNpcWorldFromGameThread","()[I");
 if(env->ExceptionCheck()){env->ExceptionClear();GuestOriginalHostNpcs().InvalidateValues();return;}
 if(!method){GuestOriginalHostNpcs().InvalidateValues();return;}
 // The Java remainder is a duration, not an absolute native timestamp.
 const uint64_t queryStarted=static_cast<uint64_t>(SDL_GetTicks());
 jobject reply=env->CallObjectMethod(activity,method);
 if(env->ExceptionCheck()){
  env->ExceptionClear();GuestOriginalHostNpcs().InvalidateValues();
  if(reply)env->DeleteLocalRef(reply);
  return;
 }
 if(!reply){GuestOriginalHostNpcs().InvalidateValues();return;}
 jintArray arr=static_cast<jintArray>(reply);
 const jsize n=env->GetArrayLength(arr);
 if(env->ExceptionCheck()||n<3||n>204){
  if(env->ExceptionCheck())env->ExceptionClear();
  GuestOriginalHostNpcs().InvalidateValues();env->DeleteLocalRef(arr);return;
 }
 std::array<jint,204> raw{};
 env->GetIntArrayRegion(arr,0,n,raw.data());
 if(env->ExceptionCheck()){
  env->ExceptionClear();GuestOriginalHostNpcs().InvalidateValues();
  env->DeleteLocalRef(arr);return;
 }
 env->DeleteLocalRef(arr);
 std::array<int32_t,204> safe{};
 for(jsize i=0;i<n;i++)safe[static_cast<size_t>(i)]=
   static_cast<int32_t>(raw[static_cast<size_t>(i)]);
 auto& inbox=GuestOriginalHostNpcs();
 OriginalGuestLaunchMatchKey scope{};
 if(!DecodeOriginalGuestCanonicalScope(safe.data(),static_cast<size_t>(n),scope)||
    n<12||safe[10]<0||safe[10]>32||n!=12+6*safe[10]||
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
  static bool logged=false;
  if(!logged&&safe[0]>0){logged=true;SendSafeWorldCodeToAndroid(102);}
 }
}
} // namespace blackcoop
