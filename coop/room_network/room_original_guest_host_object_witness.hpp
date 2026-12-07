// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Original guest BLACK thread consumes exact host-authenticated object events.
// Only values are queued. No door/NPC object, engine memory, or AI is changed.
#pragma once
#include "coop/room_original_guest_host_object_contract.hpp"
#include "coop/room_original_guest_launch_match_witness.hpp"
#include "coop/room_world_tick.hpp"
#include <jni.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_system.h>
#include <array>
#include <cstdint>
namespace blackcoop {
// Rechecks only the current signed room scope. Never call under a native
// publication lock; JNI can run Java code. No reference escapes this call.
inline bool OriginalHostObjectAuthorityCurrent(JNIEnv* env,jobject activity,
    const OriginalGuestLaunchMatchKey& key,uint32_t sequence)noexcept{
 if(!env||!activity||!sequence||sequence>INT32_MAX||env->ExceptionCheck())return false;
 if(env->PushLocalFrame(4)<0){
  if(env->ExceptionCheck())env->ExceptionClear();
  return false;
 }
 bool accepted=false;
 const auto cls=env->GetObjectClass(activity);
 const auto method=cls&&!env->ExceptionCheck()?
     env->GetMethodID(cls,"coopOriginalHostObjectScopeCurrent","([II)Z"):nullptr;
 if(method&&!env->ExceptionCheck()){
  const auto scope=env->NewIntArray(9);
  if(scope&&!env->ExceptionCheck()){
   const jint values[]{static_cast<jint>(key.originalEpisode),key.level,key.stage,
     static_cast<jint>(key.sceneEpoch),static_cast<jint>(key.rosterRevision),
     static_cast<jint>(key.tokenHi),static_cast<jint>(key.tokenLo),key.selfSlot,key.participants};
   env->SetIntArrayRegion(scope,0,9,values);
   if(!env->ExceptionCheck()){
    const auto result=env->CallBooleanMethod(activity,method,scope,static_cast<jint>(sequence));
    accepted=!env->ExceptionCheck()&&result==JNI_TRUE;
   }
  }
 }
 if(env->ExceptionCheck())env->ExceptionClear();
 env->PopLocalFrame(nullptr);
 return accepted;
}
// Host counterpart: exact committed ticket values cross the JNI boundary
// before the original call; no JNI reference survives that call.
inline bool CaptureOriginalHostPropTicket(JNIEnv* env,jobject activity,
    const OriginalHostPropSourceScope& source,std::array<jint,9>& out) noexcept {
 if(!env||!activity||env->ExceptionCheck()||!source.episode||source.episode>INT32_MAX)return false;
 if(env->PushLocalFrame(4)<0){
   if(env->ExceptionCheck())env->ExceptionClear();
   return false;
 }
 bool valid=false;
 const auto cls=env->GetObjectClass(activity);
 const auto method=cls&&!env->ExceptionCheck()?
     env->GetMethodID(cls,"coopCaptureOriginalHostPropTicket","(III)[I"):nullptr;
 if(method&&!env->ExceptionCheck()){
   const auto values=static_cast<jintArray>(env->CallObjectMethod(activity,method,
       static_cast<jint>(source.episode),static_cast<jint>(source.level),
       static_cast<jint>(source.stage)));
   if(values&&!env->ExceptionCheck()&&env->GetArrayLength(values)==9&&!env->ExceptionCheck()){
     std::array<jint,9> copy{};
     env->GetIntArrayRegion(values,0,9,copy.data());
     if(!env->ExceptionCheck()&&copy[0]>0){out=copy;valid=true;}
   }
 }
 if(env->ExceptionCheck())env->ExceptionClear();
 env->PopLocalFrame(nullptr);
 return valid;
}

// Only marshals the independently constructed host payload. Check the local
// source once more AFTER JNI array setup and immediately before calling Java.
// Never run this under a native publication lease.
enum class OriginalHostPropOfferResult : int {
 SourceInvalid=2139,BridgeUnavailable=2140,NotAccepted=2141,Accepted=2142
};
template<class Current>
inline OriginalHostPropOfferResult OfferOriginalHostPropPayload(JNIEnv* env,jobject activity,
    const std::array<jint,9>& ticket,const OriginalHostPartDepletionPayload& payload,
    Current&& current) noexcept {
 using Result=OriginalHostPropOfferResult;
 if(ticket[0]<=0)return Result::NotAccepted;
 if(!env||!activity||env->ExceptionCheck())return Result::BridgeUnavailable;
 if(env->PushLocalFrame(4)<0){
   if(env->ExceptionCheck())env->ExceptionClear();
   return Result::BridgeUnavailable;
 }
 auto outcome=Result::BridgeUnavailable;
 const auto cls=env->GetObjectClass(activity);
 const auto method=cls&&!env->ExceptionCheck()?
   env->GetMethodID(cls,"coopOfferOriginalHostPropDepletion","([IIIIJIIII)Z"):nullptr;
 if(method&&!env->ExceptionCheck()){
   const auto expected=env->NewIntArray(9);
   if(expected&&!env->ExceptionCheck())env->SetIntArrayRegion(expected,0,9,ticket.data());
   if(expected&&!env->ExceptionCheck()){
     if(!current())outcome=Result::SourceInvalid;
     else {
       const auto accepted=env->CallBooleanMethod(activity,method,expected,static_cast<jint>(payload.episode),
           static_cast<jint>(payload.level),static_cast<jint>(payload.stage),static_cast<jlong>(payload.stableKey),
           static_cast<jint>(payload.partIndex),static_cast<jint>(payload.partCount),
           static_cast<jint>(payload.definition),static_cast<jint>(payload.previousHealthBits));
       if(!env->ExceptionCheck())outcome=accepted==JNI_TRUE?Result::Accepted:Result::NotAccepted;
     }
   }
 }
 if(env->ExceptionCheck())env->ExceptionClear();
 env->PopLocalFrame(nullptr);
 return outcome;
}

inline OriginalGuestHostObjectInbox& GuestOriginalHostObjects()noexcept{
 static OriginalGuestHostObjectInbox inbox;
 return inbox;
}
inline void PollHostObjectEventsOnOriginalGuestThread(
 JNIEnv* env,jobject activity,jclass cls,uint32_t world,bool verifiedOriginalScene)noexcept{
 if(!verifiedOriginalScene){
  GuestOriginalHostObjects().Reset();return;
 }
 OriginalGuestLaunchMatchKey key{};
 if(!world||!GuestOriginalLaunchMatch().ReadMatchedKey(key,world)){
  GuestOriginalHostObjects().Reset();return;
 }
 if(!GuestOriginalHostObjects().CheckLocalLaunch(key))return;
 // Before invoking Java, no event can have been dequeued by this poll.
 // A temporary bridge failure must not erase the accepted FIFO or its
 // sequence watermark. The consumer still checks live Java authority.
 if(!env)return;
 if(env->ExceptionCheck()){env->ExceptionClear();return;}
 if(!activity||!cls)return;
 jmethodID method=env->GetMethodID(cls,
    "coopPollHostObjectEventFromGameThread","([IZ)[I");
 if(env->ExceptionCheck()){env->ExceptionClear();return;}
 if(!method)return;
 // Pin the independently matched native launch before the irreversible
 // Java FIFO pop. A replacement Java ticket must not supply its events
 // to this older native request, even if the mission/stage is identical.
 const jint fields[]{static_cast<jint>(key.originalEpisode),key.level,key.stage,
     static_cast<jint>(key.sceneEpoch),static_cast<jint>(key.rosterRevision),
     static_cast<jint>(key.tokenHi),static_cast<jint>(key.tokenLo),key.selfSlot,key.participants};
 const auto scope=env->NewIntArray(9);
 if(scope&&!env->ExceptionCheck())env->SetIntArrayRegion(scope,0,9,fields);
 if(env->ExceptionCheck()||!scope){
  if(env->ExceptionCheck())env->ExceptionClear();
  if(scope)env->DeleteLocalRef(scope);
  return; // no dequeue attempted
 }
 OriginalGuestLaunchMatchKey live{};
 if(!GuestOriginalLaunchMatch().ReadMatchedKey(live,world)||
    !SameOriginalGuestCanonicalScope(key,live)){
  env->DeleteLocalRef(scope);return;
 }
 // At capacity, request source status ONLY. Still observe a signed
 // revocation or age pause, but do not irreversibly remove a Java event.
 // No lock spans JNI; the FIFO is owned by this original game thread.
 const bool canDequeue=GuestOriginalHostObjects().CanAcceptPolledEvent();
 // A status-only call cannot pop a Java event. An unavailable reply
 // must not discard the complete ordered prefix or its watermark.
 // With dequeue enabled, a failed reply may have lost an event: retain
 // the existing conservative reset. Authority is rechecked at use.
 const auto unavailable=[&]() noexcept {
  if(canDequeue)GuestOriginalHostObjects().Reset();
 };
 jobject response=env->CallObjectMethod(activity,method,scope,static_cast<jboolean>(canDequeue));
 env->DeleteLocalRef(scope);
 if(env->ExceptionCheck()){
  env->ExceptionClear();unavailable();return;
 }
 if(!response){unavailable();return;}
 jintArray arr=static_cast<jintArray>(response);
 const jsize n=env->GetArrayLength(arr);
  constexpr auto kObjectWords=static_cast<jsize>(OriginalGuestHostObjectInbox::kFrameWords);
  constexpr auto kPartWords=static_cast<jsize>(OriginalGuestHostObjectInbox::kPartFrameWords);
 if(env->ExceptionCheck()){
  env->ExceptionClear();unavailable();env->DeleteLocalRef(arr);return;
 }
 if((!canDequeue&&n!=1)||(n!=1&&n!=kObjectWords&&n!=kPartWords)){
  // A structurally invalid response is not merely unavailable.
  GuestOriginalHostObjects().Reset();env->DeleteLocalRef(arr);return;
 }
  std::array<jint,kPartWords> raw{};
 env->GetIntArrayRegion(arr,0,n,raw.data());
 if(env->ExceptionCheck()){
  env->ExceptionClear();unavailable();
  env->DeleteLocalRef(arr);return;
 }
 env->DeleteLocalRef(arr);
 // The reply belongs to the captured native launch, not merely the
 // signed Java scope. A launch retired during JNI cannot retain either
 // the old pending prefix or a newly popped event. Use the same local
 // launch reset/rebind policy as the entry guard, before any reply status
 // or frame can mutate the inbox.
 OriginalGuestLaunchMatchKey completed{};
 if(!GuestOriginalLaunchMatch().ReadMatchedKey(completed,world)){
  GuestOriginalHostObjects().Reset();return;
 }
 if(!SameOriginalGuestCanonicalScope(key,completed)){
  (void)GuestOriginalHostObjects().CheckLocalLaunch(completed);return;
 }
 if(n==1){
  // -2: the Java source identity is unchanged but its age is invalid.
  // No dequeue occurred; preserve the ordered inbox and replay watermark.
  // Apply still needs the independent fresh Java authority at every use.
  if(raw[0]!=0&&raw[0]!=-2)GuestOriginalHostObjects().Reset();
  return; // zero = eligible/no pop; -2 = temporarily unavailable
 }
  std::array<int32_t,kPartWords> safe{};
  for(jsize i=0;i<n;i++)safe[static_cast<size_t>(i)]=
  static_cast<int32_t>(raw[static_cast<size_t>(i)]);
  if(!GuestOriginalHostObjects().Ingest(safe.data(),static_cast<size_t>(n),key)){
   GuestOriginalHostObjects().QuarantineRejectedPoll();
   return; // a dequeued event was not retained: stop the partial stream
  }
  static bool first=false;
  if(!first){first=true;SendSafeWorldCodeToAndroid(103);}
}
} // namespace blackcoop
