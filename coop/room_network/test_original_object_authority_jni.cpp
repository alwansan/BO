// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Real JVM/JNI + real loopback TLS; synthetic native part storage, no BLACK.
#include "room_original_guest_host_object_witness.hpp"
#include "room_original_authorized_part_adapter.hpp"
#include <cassert>

using namespace blackcoop;
// The real JNI poll is exercised below. No Android activity or diagnostic
// provider is installed in this desktop fixture.
void* SDL_GetAndroidJNIEnv(){return nullptr;}
void* SDL_GetAndroidActivity(){return nullptr;}
struct TestPartIO {
 JNIEnv* env;
 jobject activity;
 OriginalGuestLaunchMatchKey scope;
 OriginalUnitPropPartSample sample;
 unsigned writes=0;
 bool cancelAfterReadback=false;
 bool identityAvailable=true;
 unsigned reads=0;
 bool localCurrent=true;
 uint64_t OriginalScene()const{return 99;}
 bool CurrentOriginalPartEvent(const OriginalGuestLaunchMatchKey& key,
                               const OriginalHostObjectEvent& event){
   return localCurrent&&event.sequence==1&&scope.originalEpisode==61&&
       SameOriginalGuestCanonicalScope(scope,key);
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
  assert(mode>=0&&mode<12);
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
  unsigned authorityCalls=0;
  auto authority=[&](const OriginalGuestLaunchMatchKey& current,uint32_t sequence){
   const bool accepted=OriginalHostObjectAuthorityCurrent(env,activity,current,sequence);
   ++authorityCalls;
   // Real Java authority remains valid; only synthetic native admission
   // changes during the JNI boundary. The numeric scene ID stays 99.
   if(mode>=9&&authorityCalls==static_cast<unsigned>(mode-8)){
    assert(accepted);io.localCurrent=false;
   }
   return accepted;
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
  if(mode==9||mode==10){
   assert(result==OriginalObjectApplyResult::Rejected&&!inbox.Poisoned()&&
       inbox.Pending()==1&&io.writes==0&&io.reads==static_cast<unsigned>(mode-9)&&
       io.sample==guestBefore);
   assert(OriginalHostObjectAuthorityCurrent(env,activity,key,1));
   io.localCurrent=true;
   assert(inbox.ApplyNext(adapter,key,99)==OriginalObjectApplyResult::Applied&&
       io.writes==1&&inbox.Pending()==0);
  }
  if(mode==11){
   assert(result==OriginalObjectApplyResult::Quarantined&&inbox.Poisoned()&&io.writes==1);
   io.localCurrent=true;
   assert(inbox.ApplyNext(adapter,key,99)==OriginalObjectApplyResult::Quarantined&&io.writes==1);
  }
  env->DeleteLocalRef(eventArray);env->DeleteLocalRef(scopeArray);env->DeleteLocalRef(cls);
  return JNI_TRUE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_racas_black_coop_NativeObjectAuthorityHarness_verifyPoll(
    JNIEnv* env,jclass,jobject activity){
 const auto cls=env->GetObjectClass(activity);
 assert(cls&&!env->ExceptionCheck());
 const auto readScope=env->GetMethodID(cls,"scope","()[I");
 assert(readScope&&!env->ExceptionCheck());
 const auto scopeArray=static_cast<jintArray>(env->CallObjectMethod(activity,readScope));
 assert(scopeArray&&!env->ExceptionCheck());
 jint raw[9]{};
 env->GetIntArrayRegion(scopeArray,0,9,raw);
 assert(!env->ExceptionCheck());
 env->DeleteLocalRef(scopeArray);
 const OriginalGuestPreparedStory plan{uint32_t(raw[3]),uint32_t(raw[4]),
     uint32_t(raw[5]),uint32_t(raw[6]),uint8_t(raw[1]),uint8_t(raw[2]),
     uint8_t(raw[7]),uint8_t(raw[8])};
 auto& gate=GuestOriginalLaunchMatch();
 gate.Reset();
 assert(gate.ObserveOriginalStreamingEntry(uint32_t(raw[0]),raw[1],raw[2],&plan)==78);
 for(unsigned i=0;i<30;++i)gate.ObserveOriginalRunningWorld(
     uint32_t(raw[0]),0x100000u,raw[1],raw[2],true);
 OriginalGuestLaunchMatchKey key{};
 assert(gate.ReadMatchedKey(key));
 auto& inbox=GuestOriginalHostObjects();
 inbox.Reset();
 const auto offer=env->GetMethodID(cls,"queuePollFixtureEvent","(I)V");
 assert(offer&&!env->ExceptionCheck());
 const auto fault=env->GetFieldID(cls,"throwAfterObjectDequeue","Z");
 assert(fault&&!env->ExceptionCheck());
 const auto wait=env->GetFieldID(cls,"waitForObjectPoll","Z");
 assert(wait&&!env->ExceptionCheck());
 const auto stale=env->GetFieldID(cls,"staleObjectSource","Z");
 assert(stale&&!env->ExceptionCheck());
 const auto noPollClass=env->FindClass("java/lang/Object");
 assert(noPollClass&&!env->ExceptionCheck());
 const auto exceptionClass=env->FindClass("java/lang/IllegalStateException");
 assert(exceptionClass&&!env->ExceptionCheck());
 auto queue=[&](jint ordinal){
  env->CallVoidMethod(activity,offer,ordinal);
  assert(!env->ExceptionCheck());
 };
 auto poll=[&](){PollHostObjectEventsOnOriginalGuestThread(env,activity,cls,0x100000u,true);};
 env->SetBooleanField(activity,wait,JNI_TRUE);
 queue(14);poll();
 assert(inbox.Pending()==1&&!inbox.Poisoned());
 // The lookup cannot invoke Java. Missing resources and a pending JNI
 // exception also cannot remove the next frame from the Java queue.
 queue(15);
 PollHostObjectEventsOnOriginalGuestThread(nullptr,activity,cls,0x100000u,true);
 PollHostObjectEventsOnOriginalGuestThread(env,nullptr,cls,0x100000u,true);
 PollHostObjectEventsOnOriginalGuestThread(env,activity,nullptr,0x100000u,true);
 PollHostObjectEventsOnOriginalGuestThread(env,activity,noPollClass,0x100000u,true);
 assert(!env->ExceptionCheck()&&inbox.Pending()==1);
 assert(env->ThrowNew(exceptionClass,"Synthetic pre-call fault")==0);
 PollHostObjectEventsOnOriginalGuestThread(env,activity,cls,0x100000u,true);
 assert(!env->ExceptionCheck()&&inbox.Pending()==1);
 // Real Java source-age denial (not a fabricated JNI return): already
 // accepted seq1 stays pending, seq2 is not removed, authority is false.
 env->SetBooleanField(activity,stale,JNI_TRUE);
 poll();poll();
 assert(!env->ExceptionCheck()&&inbox.Pending()==1&&!inbox.Poisoned());
 assert(!OriginalHostObjectAuthorityCurrent(env,activity,key,1));
 env->SetBooleanField(activity,stale,JNI_FALSE);
 poll();
 assert(inbox.Pending()==2&&!inbox.Poisoned());
 assert(OriginalHostObjectAuthorityCurrent(env,activity,key,1)&&
        OriginalHostObjectAuthorityCurrent(env,activity,key,2));
 OriginalHostObjectEvent first{},second{};
 assert(inbox.Take(first)&&inbox.Take(second)&&inbox.Pending()==0);
 assert(first.sequence==1&&second.sequence==2&&first.objectKey!=second.objectKey);
 env->SetBooleanField(activity,wait,JNI_FALSE);
 poll(); // successful zero result must retain the sequence watermark
 env->SetBooleanField(activity,wait,JNI_TRUE);
 queue(16);poll();assert(inbox.Pending()==1);
 // Once Java has actually removed an event, its exception is not
 // equivalent to a failed method lookup. Do not retain a partial stream.
 env->SetBooleanField(activity,fault,JNI_TRUE);
 queue(17);poll();
 assert(!env->ExceptionCheck()&&inbox.Pending()==0);
 env->SetBooleanField(activity,fault,JNI_FALSE);
 queue(18);poll();
 assert(inbox.Pending()==0&&!inbox.Take(first)); // cannot restart at seq 5
 PollHostObjectEventsOnOriginalGuestThread(env,activity,cls,0x100000u,false);
 assert(inbox.Pending()==0);
 env->DeleteLocalRef(exceptionClass);
 env->DeleteLocalRef(noPollClass);
 env->DeleteLocalRef(cls);
 return JNI_TRUE;
}


// Synthetic positive unload in the independent native launch gate, called
// from Java AFTER the real TLS-backed pop and before the JNI reply returns.
// Java's authenticated ticket is intentionally still committed.
extern "C" JNIEXPORT void JNICALL
Java_com_racas_black_coop_NativeObjectAuthorityHarness_retireNativeObjectLaunch(
    JNIEnv*,jclass,jint episode){
 GuestOriginalLaunchMatch().RetireOriginalUnload(static_cast<uint32_t>(episode));
}

// A real TLS event is popped by Java, then the fixture corrupts exactly
// one field or retires the native launch before the existing native poll.
// No original object is written.
extern "C" JNIEXPORT jboolean JNICALL
Java_com_racas_black_coop_NativeObjectAuthorityHarness_verifyRejectedPoll(
    JNIEnv* env,jclass,jobject activity,jint fault){
 assert(fault>=1&&fault<=5);
 const auto cls=env->GetObjectClass(activity);
 assert(cls&&!env->ExceptionCheck());
 const auto readScope=env->GetMethodID(cls,"scope","()[I");
 const auto arr=static_cast<jintArray>(env->CallObjectMethod(activity,readScope));
 assert(arr&&!env->ExceptionCheck());
 jint raw[9]{};
 env->GetIntArrayRegion(arr,0,9,raw);
 assert(!env->ExceptionCheck());env->DeleteLocalRef(arr);
 const OriginalGuestPreparedStory plan{uint32_t(raw[3]),uint32_t(raw[4]),
     uint32_t(raw[5]),uint32_t(raw[6]),uint8_t(raw[1]),uint8_t(raw[2]),
     uint8_t(raw[7]),uint8_t(raw[8])};
 auto& gate=GuestOriginalLaunchMatch();gate.Reset();
 assert(gate.ObserveOriginalStreamingEntry(uint32_t(raw[0]),raw[1],raw[2],&plan)==78);
 for(unsigned i=0;i<30;++i)gate.ObserveOriginalRunningWorld(
     uint32_t(raw[0]),0x100000u,raw[1],raw[2],true);
 OriginalGuestLaunchMatchKey key{};assert(gate.ReadMatchedKey(key));
 auto& inbox=GuestOriginalHostObjects();inbox.Reset();
 const auto offer=env->GetMethodID(cls,"queuePollFixtureEvent","(I)V");
 const auto corrupt=env->GetFieldID(cls,"corruptDequeuedObject","I");
 const auto wait=env->GetFieldID(cls,"waitForObjectPoll","Z");
 assert(offer&&corrupt&&wait&&!env->ExceptionCheck());
 auto queue=[&](jint ordinal){
  env->CallVoidMethod(activity,offer,ordinal);
  assert(!env->ExceptionCheck());
 };
 auto poll=[&](){
  PollHostObjectEventsOnOriginalGuestThread(env,activity,cls,0x100000u,true);
  assert(!env->ExceptionCheck());
 };
 env->SetBooleanField(activity,wait,JNI_TRUE);
 queue(14);poll();
 assert(inbox.Pending()==1&&!inbox.Poisoned());
 assert(OriginalHostObjectAuthorityCurrent(env,activity,key,1));
 env->SetIntField(activity,corrupt,fault);
 queue(15);poll(); // Java really dequeued seq2, native rejected its contents
 assert(OriginalHostObjectAuthorityCurrent(env,activity,key,2));
 if(fault==5){
  // The Java pop succeeded, but an independent original unload occurred
  // before the native copy was admitted. Neither event may remain visible.
  OriginalGuestLaunchMatchKey retired{};
  OriginalHostObjectEvent event{};
  assert(!gate.ReadMatchedKey(retired,0x100000u));
  assert(!inbox.Poisoned()&&inbox.Pending()==0&&!inbox.Take(event));
  assert(gate.ObserveOriginalStreamingEntry(key.originalEpisode,key.level,key.stage,&plan)==0);
  for(unsigned i=0;i<30;++i)gate.ObserveOriginalRunningWorld(
      key.originalEpisode,0x100000u,key.level,key.stage,true);
  assert(!gate.ReadMatchedKey(retired));
  env->SetIntField(activity,corrupt,0);
  queue(16);poll();
  assert(!inbox.Pending()&&!OriginalHostObjectAuthorityCurrent(env,activity,key,3));
  env->DeleteLocalRef(cls);
  return JNI_TRUE;
 }
 assert(inbox.Poisoned()&&inbox.Pending()==0&&!inbox.CanAcceptPolledEvent());
 OriginalHostObjectEvent event{};OriginalUnitPropKey authored{};
 assert(!inbox.Take(event)&&!inbox.PeekPart(key,event,authored));
 env->SetIntField(activity,corrupt,0);
 queue(16);poll(); // no further dequeue while the same stream is quarantined
 assert(inbox.Poisoned()&&!OriginalHostObjectAuthorityCurrent(env,activity,key,3));
 PollHostObjectEventsOnOriginalGuestThread(env,activity,cls,0x100000u,false);
 assert(!inbox.Poisoned()&&inbox.Pending()==0);
 env->DeleteLocalRef(cls);
 return JNI_TRUE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_com_racas_black_coop_NativeObjectAuthorityHarness_verifyCapacity(
    JNIEnv* env,jclass,jobject activity,jboolean revoke){
 const auto cls=env->GetObjectClass(activity);
 assert(cls&&!env->ExceptionCheck());
 const auto readScope=env->GetMethodID(cls,"scope","()[I");
 assert(readScope&&!env->ExceptionCheck());
 const auto scopeArray=static_cast<jintArray>(env->CallObjectMethod(activity,readScope));
 assert(scopeArray&&!env->ExceptionCheck());
 jint raw[9]{};
 env->GetIntArrayRegion(scopeArray,0,9,raw);
 assert(!env->ExceptionCheck());
 env->DeleteLocalRef(scopeArray);
 const OriginalGuestPreparedStory plan{uint32_t(raw[3]),uint32_t(raw[4]),
     uint32_t(raw[5]),uint32_t(raw[6]),uint8_t(raw[1]),uint8_t(raw[2]),
     uint8_t(raw[7]),uint8_t(raw[8])};
 auto& gate=GuestOriginalLaunchMatch();
 gate.Reset();
 assert(gate.ObserveOriginalStreamingEntry(uint32_t(raw[0]),raw[1],raw[2],&plan)==78);
 for(unsigned i=0;i<30;++i)gate.ObserveOriginalRunningWorld(
     uint32_t(raw[0]),0x100000u,raw[1],raw[2],true);
 OriginalGuestLaunchMatchKey key{};
 assert(gate.ReadMatchedKey(key));
 auto& inbox=GuestOriginalHostObjects();
 inbox.Reset();
 const auto offer=env->GetMethodID(cls,"queuePollFixtureEvent","(I)V");
 const auto cancel=env->GetMethodID(cls,"cancel","()V");
 const auto wait=env->GetFieldID(cls,"waitForObjectPoll","Z");
 const auto stale=env->GetFieldID(cls,"staleObjectSource","Z");
 const auto statusCalls=env->GetFieldID(cls,"objectStatusOnlyCalls","I");
 const auto statusFault=env->GetFieldID(cls,"objectStatusReplyFault","I");
 assert(offer&&cancel&&wait&&stale&&statusCalls&&statusFault&&!env->ExceptionCheck());
 auto queue=[&](jint ordinal){
  env->CallVoidMethod(activity,offer,ordinal);
  assert(!env->ExceptionCheck());
 };
 auto poll=[&](){
  PollHostObjectEventsOnOriginalGuestThread(env,activity,cls,0x100000u,true);
  assert(!env->ExceptionCheck());
 };
 env->SetBooleanField(activity,wait,JNI_TRUE);
 for(unsigned seq=1;seq<=64;++seq){
  assert(inbox.CanAcceptPolledEvent());
  queue(static_cast<jint>((seq-1)%20));
  poll();
  assert(inbox.Pending()==seq&&!inbox.Poisoned());
 }
 assert(!inbox.CanAcceptPolledEvent());
 queue(4); // seq65, retained on the Java side while the native FIFO is full
 const jint before=env->GetIntField(activity,statusCalls);
 poll();poll();
 assert(env->GetIntField(activity,statusCalls)==before+2);
 assert(inbox.Pending()==64&&!inbox.Poisoned());
 assert(OriginalHostObjectAuthorityCurrent(env,activity,key,64));
 assert(!OriginalHostObjectAuthorityCurrent(env,activity,key,65));
 // Neither failed status reply can remove sequence 65, nor lend
 // authority to the existing prefix when the actual source is stale.
 env->SetBooleanField(activity,stale,JNI_TRUE);
 for(jint fault=1;fault<=2;++fault){
  env->SetIntField(activity,statusFault,fault);
  poll();
  assert(inbox.Pending()==64&&!inbox.Poisoned()&&!inbox.CanAcceptPolledEvent());
  assert(!OriginalHostObjectAuthorityCurrent(env,activity,key,64));
  assert(!OriginalHostObjectAuthorityCurrent(env,activity,key,65));
 }
 env->SetIntField(activity,statusFault,0);
 poll();
 assert(inbox.Pending()==64&&!inbox.Poisoned());
 assert(!OriginalHostObjectAuthorityCurrent(env,activity,key,64));
 env->SetBooleanField(activity,stale,JNI_FALSE);
 poll();
 assert(inbox.Pending()==64&&!inbox.Poisoned());
 assert(OriginalHostObjectAuthorityCurrent(env,activity,key,64));
 assert(!OriginalHostObjectAuthorityCurrent(env,activity,key,65));
 if(revoke){
  env->CallVoidMethod(activity,cancel);
  assert(!env->ExceptionCheck());
  poll(); // full FIFO must not hide an actual Java ABORT
  assert(env->GetIntField(activity,statusCalls)==before+7);
  assert(inbox.Pending()==0&&!inbox.Poisoned());
  assert(!OriginalHostObjectAuthorityCurrent(env,activity,key,1));
 }else{
  OriginalHostObjectEvent event{};
  assert(inbox.Take(event)&&event.sequence==1&&inbox.CanAcceptPolledEvent());
  poll(); // only now may Java deliver seq65
  assert(inbox.Pending()==64&&!inbox.Poisoned());
  assert(OriginalHostObjectAuthorityCurrent(env,activity,key,65));
  for(unsigned seq=2;seq<=65;++seq)
   assert(inbox.Take(event)&&event.sequence==seq&&
          (event.objectKey&0xffffu)==((seq-1)%20));
  assert(inbox.Pending()==0&&inbox.CanAcceptPolledEvent());
 }
 env->DeleteLocalRef(cls);
 return JNI_TRUE;
}
