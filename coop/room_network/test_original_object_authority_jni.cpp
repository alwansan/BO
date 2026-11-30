// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Real JVM/JNI + real loopback TLS; synthetic native part storage, no BLACK.
#include "room_original_guest_host_object_witness.hpp"
#include "room_original_authorized_part_adapter.hpp"
#include <cassert>

using namespace blackcoop;
struct TestPartIO {
 JNIEnv* env;
 jobject activity;
 OriginalGuestLaunchMatchKey scope;
 OriginalUnitPropPartSample sample;
 unsigned writes=0;
 bool cancelAfterReadback=false;
 bool identityAvailable=true;
 unsigned reads=0;
 uint64_t OriginalScene()const{return 99;}
 bool CurrentOriginalPartEvent(const OriginalGuestLaunchMatchKey&,
                               const OriginalHostObjectEvent& event){
   return event.sequence==1&&scope.originalEpisode==61;
 }
 bool SampleOriginalPart(const OriginalUnitPropKey& key,uint8_t index,
                          OriginalUnitPropPartSample& out){
  assert(key.unitIndex==7&&key.recordCount==20&&key.ordinal==14&&index==1);
   if(!identityAvailable)return false;
   ++reads;out=sample;
   if(cancelAfterReadback&&writes){
    const auto cls=env->GetObjectClass(activity);
    const auto cancel=env->GetMethodID(cls,"cancel","()V");
    env->CallVoidMethod(activity,cancel);
    assert(!env->ExceptionCheck());
    env->DeleteLocalRef(cls);
   }
   return true;
 }
 bool DepleteOriginalPart(const OriginalUnitPropKey&,const OriginalUnitPropPartSample& before){
  assert(before==sample);
  ++writes;sample.healthBits=0;sample.definition=UINT32_MAX;
  const auto cls=env->GetObjectClass(activity);
  const auto applied=env->GetMethodID(cls,"applied","()V");
  env->CallVoidMethod(activity,applied);env->DeleteLocalRef(cls);
  assert(!env->ExceptionCheck());return true;
 }
 bool ResolveOriginalObject(uint64_t,uint8_t,uint32_t&,uint64_t&){return false;}
 bool StillOwnsOriginalObject(uint64_t,uint8_t,uint32_t,uint64_t){return false;}
 bool ApplyOriginalHostState(uint32_t,uint8_t,uint8_t){return false;}
 bool VerifyOriginalHostState(uint32_t,uint8_t,uint8_t){return false;}
};
extern "C" JNIEXPORT jboolean JNICALL
Java_com_racas_black_coop_NativeObjectAuthorityHarness_verify(
    JNIEnv* env,jclass,jobject activity,jint mode){
  assert(mode>=0&&mode<9);
  const auto cls=env->GetObjectClass(activity);
  assert(cls&&!env->ExceptionCheck());
  const auto readScope=env->GetMethodID(cls,"scope","()[I");
  const auto readEvent=env->GetMethodID(cls,"event","()[I");
  auto scopeArray=static_cast<jintArray>(env->CallObjectMethod(activity,readScope));
  assert(!env->ExceptionCheck());
  auto eventArray=static_cast<jintArray>(env->CallObjectMethod(activity,readEvent));
  assert(!env->ExceptionCheck());
  jint raw[9]{},frame[14]{};
  env->GetIntArrayRegion(scopeArray,0,9,raw);
  assert(!env->ExceptionCheck());
  env->GetIntArrayRegion(eventArray,0,14,frame);
  assert(!env->ExceptionCheck());
  OriginalGuestLaunchMatchKey key{};
  key.originalEpisode=raw[0];key.level=raw[1];key.stage=raw[2];key.sceneEpoch=raw[3];
  key.rosterRevision=raw[4];key.tokenHi=raw[5];key.tokenLo=raw[6];
  key.selfSlot=raw[7];key.participants=raw[8];
  assert(!OriginalHostObjectAuthorityCurrent(nullptr,activity,key,1));
  assert(!OriginalHostObjectAuthorityCurrent(env,nullptr,key,1));
  const auto objectClass=env->FindClass("java/lang/Object");
  assert(objectClass&&!env->ExceptionCheck());
  const auto emptyConstructor=env->GetMethodID(objectClass,"<init>","()V");
  assert(emptyConstructor&&!env->ExceptionCheck());
  const auto missingMethodObject=env->NewObject(objectClass,emptyConstructor);
  assert(missingMethodObject&&!env->ExceptionCheck());
  assert(!OriginalHostObjectAuthorityCurrent(env,missingMethodObject,key,1)&&!env->ExceptionCheck());
  env->DeleteLocalRef(missingMethodObject);env->DeleteLocalRef(objectClass);
  assert(OriginalHostObjectAuthorityCurrent(env,activity,key,1));
  assert(!OriginalHostObjectAuthorityCurrent(env,activity,key,2));
  auto bad=key;++bad.tokenLo;
  assert(!OriginalHostObjectAuthorityCurrent(env,activity,bad,1));
  const auto throwField=env->GetFieldID(cls,"throwDuringCheck","Z");
  env->SetBooleanField(activity,throwField,JNI_TRUE);
  assert(!OriginalHostObjectAuthorityCurrent(env,activity,key,1)&&!env->ExceptionCheck());
  env->SetBooleanField(activity,throwField,JNI_FALSE);
  OriginalGuestHostObjectInbox inbox;
  assert(inbox.Ingest(frame,14,key));
  // Separate fixture storage: no guest prestate is copied from the TLS event.
  // Host and guest agree only in the positive control, not by construction.
  const OriginalUnitPropPartSample matching{{0x200000,0x210000,0x220000,9},
      0x230000,3,0x420c0000u,1,2}; // guest fixture health 35
  assert(frame[6]==7&&frame[7]==((20<<16)|14)&&frame[10]==1&&
      frame[11]==2&&frame[12]==3&&uint32_t(frame[13])==0x420c0000u);
  TestPartIO io{env,activity,key,matching};
  if(mode==4)io.sample.healthBits=0x41700000u; // independent guest health 15
  if(mode==5)io.sample.definition=9;
  if(mode==6)io.sample.partCount=3;
  if(mode==7)io.identityAvailable=false;
  if(mode==8){
   env->CallVoidMethod(activity,env->GetMethodID(cls,"reload","()V"));
   assert(!env->ExceptionCheck());
   assert(!OriginalHostObjectAuthorityCurrent(env,activity,key,1));
  }
  const auto guestBefore=io.sample;
  if(mode==1){
   env->CallVoidMethod(activity,env->GetMethodID(cls,"cancel","()V"));
   assert(!env->ExceptionCheck());
  }
  if(mode==2)env->SetBooleanField(activity,env->GetFieldID(cls,"cancelDuringApply","Z"),JNI_TRUE);
  io.cancelAfterReadback=mode==3;
  auto authority=[&](const OriginalGuestLaunchMatchKey& current,uint32_t sequence){
   return OriginalHostObjectAuthorityCurrent(env,activity,current,sequence);
  };
  OriginalAuthorizedPartAdapter adapter(io,authority);
  const auto result=inbox.ApplyNext(adapter,key,99);
  if(mode==0)assert(result==OriginalObjectApplyResult::Applied&&io.writes==1&&inbox.Pending()==0);
  if(mode==1)assert(result==OriginalObjectApplyResult::Rejected&&io.writes==0);
  if(mode==2||mode==3){
   assert(result==OriginalObjectApplyResult::Quarantined&&io.writes==1);
   assert(inbox.ApplyNext(adapter,key,99)==OriginalObjectApplyResult::Quarantined&&io.writes==1);
  }
  if(mode>=4&&mode<=6){
   assert(result==OriginalObjectApplyResult::Quarantined&&inbox.Poisoned()&&
       io.writes==0&&io.reads==1&&io.sample==guestBefore);
   // Correcting local data later is not permission to replay a quarantined event.
   io.sample=matching;
   assert(inbox.ApplyNext(adapter,key,99)==OriginalObjectApplyResult::Quarantined&&
       io.writes==0&&io.reads==1);
  }
  if(mode==7){
   assert(result==OriginalObjectApplyResult::WaitingForIdentity&&
       !inbox.Poisoned()&&inbox.Pending()==1&&io.writes==0&&io.reads==0&&io.sample==guestBefore);
   io.identityAvailable=true;
   assert(inbox.ApplyNext(adapter,key,99)==OriginalObjectApplyResult::Applied&&
       io.writes==1&&inbox.Pending()==0);
   assert(inbox.ApplyNext(adapter,key,99)==OriginalObjectApplyResult::Empty&&io.writes==1);
  }
  if(mode==8){
   assert(result==OriginalObjectApplyResult::Rejected&&io.writes==0&&
       io.reads==0&&io.sample==guestBefore);
   assert(inbox.ApplyNext(adapter,key,99)==OriginalObjectApplyResult::Rejected&&io.writes==0);
  }
  env->DeleteLocalRef(eventArray);env->DeleteLocalRef(scopeArray);env->DeleteLocalRef(cls);
  return JNI_TRUE;
}
