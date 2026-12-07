// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// READ-ONLY original BLACK character-pool source; genuine verified mission
// update thread only. Produces compact HOST canonical NPC values (not guest
// addresses/pointers), never manipulates AI, health or original actor state.
#pragma once
#include "coop/room_original_bot_pool_witness.hpp"
#include "coop/room_original_eye_contract.hpp"
#include "coop/room_original_scene_scope_witness.hpp"
#include "coop/room_original_running_scene_source_gate.hpp"
#include <jni.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_system.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cmath>
namespace blackcoop {
inline void PublishOriginalHostNpcValues(JNIEnv* env,jobject activity,jclass cls,
    uint32_t episode,uint32_t world,int32_t level,int32_t stage,
    bool originalSceneVerified,int32_t signedHostEpoch)noexcept{
 // A joined roster alone does not authorize even a source scan. Wait
 // for a positive committed host epoch, without spending the read budget.
 // Attempts (including unsuccessful reads) remain capped per scope.
 auto& cadence=OriginalHostNpcCadence();
 if(!env||!activity||!cls)return;
 const uint64_t now=static_cast<uint64_t>(SDL_GetTicks());
 if(!cadence.Take(originalSceneVerified,episode,world,level,stage,signedHostEpoch,now))return;
 ModHumanOriginalScene scene{};
 if(!OriginalModHumanScenes().Read(now,scene)||scene.episode!=episode||
    scene.world!=world||scene.level!=static_cast<uint32_t>(level)||
    scene.stage!=static_cast<uint32_t>(stage))return;
 const auto sceneCurrent=[&]() noexcept {
  // An unchanged character-pool root is not a running scene witness.
  // Check the exact original launch and actual live world identity again.
  return OriginalModHumanSceneCurrent(scene,SDL_GetTicks())&&
      OriginalGuestSpanCommitted(0x002D45D4u,4u)&&
      OriginalGuestSpanCommitted(world,0x5CC0u)&&
      kernel::R32(0x002D45D4u)==world&&
      IsOriginalWorldRunning(kernel::R32(world+0x5AE0u),kernel::R32(world+0x5AE4u))&&
      kernel::R32(world+0x30u)==0x28CFE0u&&kernel::R32(world+0xF4u)==2u&&
      kernel::G<uint8_t>(world+0x5AECu)==scene.level&&
      kernel::G<uint8_t>(world+0x5AEDu)==scene.stage&&
      OriginalModHumanSceneCurrent(scene,SDL_GetTicks());
 };
 if(!sceneCurrent())return;
 // Capture the complete local HOST ticket before reading the NPC pool.
 // One scoped JNI frame releases the ticket and payload on every early exit.
 if(env->PushLocalFrame(4)<0){
  if(env->ExceptionCheck())env->ExceptionClear();
  return;
 }
 struct LocalFrame { JNIEnv* env; ~LocalFrame(){env->PopLocalFrame(nullptr);} } frame{env};
 jmethodID capture=env->GetMethodID(cls,"coopCaptureOriginalHostPropTicket","(III)[I");
 if(env->ExceptionCheck()){env->ExceptionClear();return;}
 if(!capture)return;
 auto expected=static_cast<jintArray>(env->CallObjectMethod(activity,capture,
     static_cast<jint>(episode),static_cast<jint>(level),static_cast<jint>(stage)));
 if(env->ExceptionCheck()){env->ExceptionClear();return;}
 if(!expected)return;
 const jsize words=env->GetArrayLength(expected);
 if(env->ExceptionCheck()){env->ExceptionClear();return;}
 if(words!=9)return;
 jint capturedEpoch=0;
 env->GetIntArrayRegion(expected,0,1,&capturedEpoch);
 if(env->ExceptionCheck()){env->ExceptionClear();return;}
 if(capturedEpoch!=signedHostEpoch)return;
 if(!sceneCurrent())return;
 constexpr uint32_t poolAddr=0x002D1980u,off=0xA0u,stride=0x3C0u;
 uint32_t root=0;
 if(!OriginalBotSlotRead(poolAddr,root)||!root||
    static_cast<uint64_t>(root)+off+stride*32u>0x100000000ull||
    !OriginalGuestSpanCommitted(root+off,stride*32u))return;
 std::array<jint,194> data{};
 std::array<OriginalHostNpcSlotMembership,32> membership{};
 std::array<OriginalHostNpcWireValue,32> values{};
 const auto readValue=[](uint32_t npc,uint32_t model,OriginalHostNpcWireValue& out)noexcept{
  const auto read8=[](uint32_t address,uint8_t& value)noexcept{
   if(!OriginalGuestSpanCommitted(address,1u))return false;
   value=kernel::G<uint8_t>(address);return true;
  };
  return ReadOriginalHostNpcWireValue(npc,model,OriginalBotSlotRead,read8,
       [](uint32_t address,uint32_t size)noexcept{
        return OriginalGuestSpanCommitted(address,size);
       },out);
 };
 data[0]=static_cast<jint>(episode);int count=0;
 for(uint32_t i=0;i<32u;i++){
  const uint32_t npc=root+off+i*stride;
  uint32_t templatePtr=0,controller=0;
  if(!OriginalBotSlotRead(npc+0x320u,templatePtr)||
     !OriginalBotSlotRead(npc+0x324u,controller))return;
  membership[i]={templatePtr,controller};
  // Controllers are genuinely original AI-owned actors. A detached
  // human soldier LOOK deliberately has controller=0 and is excluded.
  if(!templatePtr||!controller)continue;
  // A candidate with any unreadable model/value is not an empty slot.
  // Retain its detached quantized values for the final full-pool check.
  if(!readValue(npc,templatePtr,values[i]))return;
  const auto& value=values[i];
  const size_t at=2u+static_cast<size_t>(count)*6u;
  data[at]=static_cast<jint>(i);data[at+1]=value.x;data[at+2]=value.y;
  data[at+3]=value.z;data[at+4]=value.health;data[at+5]=value.dead;
  ++count;
 }
 uint32_t stillRoot=0;
 if(!OriginalBotSlotRead(poolAddr,stillRoot)||stillRoot!=root)return;
 data[1]=static_cast<jint>(count);
 jmethodID method=env->GetMethodID(cls,
   "coopRecordOriginalHostNpcSampleFromGameThread","([III[II)V");
 if(env->ExceptionCheck()){env->ExceptionClear();return;}
 if(!method)return;
 const jsize size=static_cast<jsize>(2u+static_cast<size_t>(count)*6u);
 jintArray raw=env->NewIntArray(size);
 if(env->ExceptionCheck()||!raw){
  if(env->ExceptionCheck())env->ExceptionClear();
  return;
 }
 env->SetIntArrayRegion(raw,0,size,data.data());
 uint32_t sourceAgeMs=0;
 if(env->ExceptionCheck())env->ExceptionClear();
 else if(ConfirmOriginalHostNpcTimedPublication(now,
     []() noexcept {return static_cast<uint64_t>(SDL_GetTicks());},sceneCurrent,[&]() noexcept {
     return OriginalHostNpcSnapshotStillCurrent(root,membership,values,OriginalBotSlotRead,readValue);
 },sourceAgeMs))
  env->CallVoidMethod(activity,method,expected,static_cast<jint>(level),
      static_cast<jint>(stage),raw,static_cast<jint>(sourceAgeMs));
 if(env->ExceptionCheck())env->ExceptionClear();
 env->DeleteLocalRef(raw);
}
} // namespace blackcoop
