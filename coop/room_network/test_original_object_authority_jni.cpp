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
  // Host storage is an independent fixture with different local addresses
  // and publication lifetime; the guest's prestate is declared below.
  const OriginalHostPropSourceScope hostScene{55,0x110000,0,1};
  const OriginalUnitPropKey hostKey{0,1,7,20,14};
  const OriginalUnitPropPartSample hostBefore{{0x120000,0x130000,0x140000,17},
      0x150000,3,0x420c0000u,1,2};
  std::array<jint,9> hostTicket{};
  assert(!CaptureOriginalHostPropTicket(nullptr,activity,hostScene,hostTicket));
  assert(!CaptureOriginalHostPropTicket(env,nullptr,hostScene,hostTicket));
  auto staleScene=hostScene;++staleScene.episode;
  assert(!CaptureOriginalHostPropTicket(env,activity,staleScene,hostTicket));
  const auto captureFault=env->GetFieldID(cls,"captureFault","I");
  assert(captureFault&&!env->ExceptionCheck());
  for(jint fault=1;fault<=3;++fault){
    env->SetIntField(activity,captureFault,fault);
    assert(!CaptureOriginalHostPropTicket(env,activity,hostScene,hostTicket));
    assert(!hostTicket[0]&&!env->ExceptionCheck());
  }
  env->SetIntField(activity,captureFault,0);
  assert(CaptureOriginalHostPropTicket(env,activity,hostScene,hostTicket));
  // The actual source predicate sees depletion only after the synthetic host
  // action. No native guest sample or transport frame enters its construction.
  auto hostAfter=hostBefore;
  hostAfter.healthBits=0;hostAfter.definition=UINT32_MAX;
  OriginalHostPartDepletionPayload payload{};
  assert(!BuildOriginalHostPartDepletionPayload(hostScene,staleScene,hostKey,hostBefore,hostAfter,17,payload));
  assert(!BuildOriginalHostPartDepletionPayload(hostScene,hostScene,hostKey,hostBefore,hostAfter,18,payload));
  assert(!BuildOriginalHostPartDepletionPayload(hostScene,hostScene,hostKey,hostBefore,hostBefore,17,payload));
  assert(BuildOriginalHostPartDepletionPayload(hostScene,hostScene,hostKey,hostBefore,hostAfter,17,payload));
  using OfferResult=OriginalHostPropOfferResult;
  const auto current=[]() noexcept {return true;};
  const auto notCurrent=[]() noexcept {return false;};
  assert(OfferOriginalHostPropPayload(env,activity,hostTicket,payload,notCurrent)==OfferResult::SourceInvalid);
  auto wrongTicket=hostTicket;wrongTicket[3]^=1;
  assert(OfferOriginalHostPropPayload(env,activity,wrongTicket,payload,current)==OfferResult::NotAccepted);
  assert(OfferOriginalHostPropPayload(env,activity,std::array<jint,9>{},payload,current)==OfferResult::NotAccepted);
  const auto offerFault=env->GetFieldID(cls,"throwDuringHostOffer","Z");
  assert(offerFault&&!env->ExceptionCheck());
  env->SetBooleanField(activity,offerFault,JNI_TRUE);
  assert(OfferOriginalHostPropPayload(env,activity,hostTicket,payload,current)==OfferResult::BridgeUnavailable);
  assert(!env->ExceptionCheck());
  env->SetBooleanField(activity,offerFault,JNI_FALSE);
  assert(OfferOriginalHostPropPayload(env,activity,hostTicket,payload,current)==OfferResult::Accepted);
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
