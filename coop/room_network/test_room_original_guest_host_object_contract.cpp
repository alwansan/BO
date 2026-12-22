// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "room_original_guest_host_object_contract.hpp"
#include "room_original_authorized_part_adapter.hpp"
#include <cassert>
#include <iostream>
#include <thread>
struct ObjectIO {
 uint64_t scene=99,generation=8;
 bool resolved=false,owns=true,apply=true,verify=true;
 unsigned calls=0;uint8_t state=0;
 uint64_t OriginalScene()const{return scene;}
 bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
  if(!resolved||key!=555||kind!=1)return false;
  actor=0x100000;gen=generation;return true;
 }
 bool StillOwnsOriginalObject(uint64_t,uint8_t,uint32_t,uint64_t gen){return owns&&gen==generation;}
 bool ApplyOriginalHostState(uint32_t,uint8_t,uint8_t value){++calls;state=value;return apply;}
 bool VerifyOriginalHostState(uint32_t,uint8_t,uint8_t value){return verify&&value==state;}
};

struct PartIO:ObjectIO {
 using Sample=blackcoop::OriginalUnitPropPartSample;
 using Key=blackcoop::OriginalUnitPropKey;
 Sample sample{{0x200000u,0x210000u,0x220000u,9},0x230000u,3,0x3F800000u,1,2};
 unsigned samples=0,scopeChecks=0;
  bool available=true,recycleOnRecheck=false,expireOnRecheck=false,invalidateDefinition=true;
  unsigned revokeOnScopeCheck=0;

 bool CurrentOriginalPartEvent(const blackcoop::OriginalGuestLaunchMatchKey&,
                              const blackcoop::OriginalHostObjectEvent&){
   ++scopeChecks;
   return !(scopeChecks==2&&expireOnRecheck)&&
       (!revokeOnScopeCheck||scopeChecks!=revokeOnScopeCheck);
 }
 bool SampleOriginalPart(const Key& key,uint8_t part,Sample& out){
  assert(key.unitIndex==7&&key.recordCount==20&&key.ordinal==14&&part==1);
  if(++samples==2&&recycleOnRecheck)++sample.prop.generation;
  out=sample;
  return available;
 }
 bool DepleteOriginalPart(const Key&,const Sample& before){
  assert(before==sample);
  ++calls;
  sample.healthBits=0;
  if(invalidateDefinition)sample.definition=UINT32_MAX;
  return true;
 }
};

// Synthetic lifecycle transitions only; no native game object or asset is used.
enum class LifecycleChange { None, ResolveScene, OwnershipScene, ResolveGeneration };
struct LifecycleIO:ObjectIO {
 LifecycleChange change=LifecycleChange::None;
 unsigned resolutions=0,ownershipChecks=0,readbacks=0;
 bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
  ++resolutions;
  if(!ObjectIO::ResolveOriginalObject(key,kind,actor,gen))return false;
  if(change==LifecycleChange::ResolveScene)scene=100;
  if(change==LifecycleChange::ResolveGeneration)++generation;
  return true;
 }
 bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t gen){
  ++ownershipChecks;
  const bool live=ObjectIO::StillOwnsOriginalObject(key,kind,actor,gen);
  if(live&&change==LifecycleChange::OwnershipScene)scene=100;
  return live;
 }
 bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
  ++readbacks;return ObjectIO::VerifyOriginalHostState(actor,kind,value);
 }
};

void TestObjectPreApplyLifecycle(){
 using namespace blackcoop;
 OriginalGuestLaunchMatchKey key{};
 key.originalEpisode=77;key.sceneEpoch=7;key.rosterRevision=5;
 key.tokenHi=3;key.tokenLo=9;key.selfSlot=2;key.participants=3;
 const int32_t message[]={7,5,3,9,1,6,0,555,1,1};
 for(unsigned mode=0;mode<3;++mode){
  OriginalGuestHostObjectInbox inbox;
  struct IO:LifecycleIO{
   unsigned mode=0;
   bool StillOwnsOriginalObject(uint64_t id,uint8_t kind,uint32_t actor,uint64_t gen){
    const bool live=LifecycleIO::StillOwnsOriginalObject(id,kind,actor,gen);
    if(mode==0&&ownershipChecks==2)++scene;
    return live;
   }
   bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
    if(mode==1)++scene;
    if(mode==2)++generation;
    return LifecycleIO::VerifyOriginalHostState(actor,kind,value);
   }
  } io;
  io.resolved=true;io.mode=mode;
  assert(inbox.Ingest(message,10,key));
  assert(inbox.ApplyNext(io,key,99)==OriginalObjectApplyResult::Quarantined);
  assert(io.calls==1&&io.readbacks==unsigned(mode!=0)&&inbox.Poisoned());
  assert(inbox.ApplyNext(io,key,99)==OriginalObjectApplyResult::Quarantined&&io.calls==1);
 }
 for(const auto change:{LifecycleChange::ResolveScene,LifecycleChange::OwnershipScene}){
  OriginalGuestHostObjectInbox inbox;LifecycleIO io;
  io.resolved=true;io.change=change;
  assert(inbox.Ingest(message,10,key));
  assert(inbox.ApplyNext(io,key,99)==OriginalObjectApplyResult::Rejected);
  assert(io.scene==100&&io.resolutions==1);
  assert(io.ownershipChecks==(change==LifecycleChange::ResolveScene?0u:1u));
  assert(io.calls==0&&io.readbacks==0&&io.state==0);
  assert(inbox.Pending()==1&&!inbox.Poisoned());
  // Another poll cannot write into the replacement scene. Do not pretend
  // that restoring a numeric scene ID proves a real engine teardown.
  assert(inbox.ApplyNext(io,key,99)==OriginalObjectApplyResult::Rejected);
  assert(io.resolutions==1&&io.calls==0&&io.readbacks==0);
  OriginalHostObjectEvent retained{};
  assert(inbox.Take(retained)&&inbox.Pending()==0);
  assert(retained.sceneEpoch==7&&retained.revision==5&&retained.sequence==1&&
         retained.tick==6&&retained.token==((uint64_t(3)<<32)|9u)&&
         retained.objectKey==555&&retained.kind==1&&retained.state==1);
 }
 {
  OriginalGuestHostObjectInbox inbox;LifecycleIO io;
  io.resolved=true;io.change=LifecycleChange::ResolveGeneration;
  assert(inbox.Ingest(message,10,key));
  assert(inbox.ApplyNext(io,key,99)==OriginalObjectApplyResult::WaitingForIdentity);
  assert(io.scene==99&&io.generation==9&&io.ownershipChecks==1);
  assert(io.calls==0&&io.readbacks==0&&io.state==0);
  assert(inbox.Pending()==1&&!inbox.Poisoned());
  // Resolve the replacement generation afresh; never reuse the old output.
  io.change=LifecycleChange::None;
  assert(inbox.ApplyNext(io,key,99)==OriginalObjectApplyResult::Applied);
  assert(io.resolutions==2&&io.ownershipChecks==4);
  assert(io.calls==1&&io.readbacks==1&&io.state==1&&inbox.Pending()==0);
  assert(inbox.ApplyNext(io,key,99)==OriginalObjectApplyResult::Empty);
  assert(io.resolutions==2&&io.calls==1&&io.readbacks==1);
 }
 std::cout<<"SYNTHETIC_OBJECT_LIFECYCLE_PASS scenarios=3 NO_ANDROID_ENGINE\n";
}

// The wire and JNI facade preserve an unsigned 32-bit roster revision.
// Its high bit is not a negative scope. All other positive signed bounds
// and exact launch checks remain unchanged.
static void TestUnsignedObjectRevision(){
 using namespace blackcoop;
 OriginalGuestHostObjectInbox inbox;
 OriginalGuestLaunchMatchKey key{};
 key.originalEpisode=77;key.sceneEpoch=7;key.tokenHi=3;key.tokenLo=9;
 key.selfSlot=2;key.participants=3;
 const int32_t words[]={INT32_MAX,INT32_MIN,-1};
 OriginalGuestLaunchMatchKey prior{};
 for(unsigned i=0;i<3;++i){
  key.rosterRevision=static_cast<uint32_t>(words[i]);
  key.tokenLo=9+i;
  assert(inbox.CheckLocalLaunch(key));
  assert(inbox.Pending()==0);
  int32_t event[]={7,words[i],3,static_cast<int32_t>(key.tokenLo),1,6,0,555,1,1};
  int32_t part[]={7,words[i],3,static_cast<int32_t>(key.tokenLo),2,7,7,(20<<16)|14,4,1,1,2,3,0x3F800000};
  auto invalid=key;invalid.rosterRevision=0;
  event[1]=0;
  assert(!inbox.Ingest(event,10,invalid));
  assert(!inbox.Ingest(event,10,key));
  event[1]=words[i];
  if(i){
   assert(!inbox.Ingest(event,10,prior));
   int32_t obsolete[]={7,words[i-1],3,static_cast<int32_t>(prior.tokenLo),1,6,0,555,1,1};
   assert(!inbox.Ingest(obsolete,10,prior));
  }
  assert(inbox.Ingest(event,10,key)&&inbox.Pending()==1);
  part[1]=0;
  assert(!inbox.Ingest(part,14,key)&&inbox.Pending()==1);
  part[1]=i==0?INT32_MIN:INT32_MAX;
  assert(!inbox.Ingest(part,14,key)&&inbox.Pending()==1);
  part[1]=words[i];
  assert(inbox.Ingest(part,14,key)&&inbox.Pending()==2&&!inbox.Poisoned());
  OriginalHostObjectEvent got{};
  assert(inbox.Take(got)&&got.revision==key.rosterRevision&&got.sequence==1&&got.kind==1);
  OriginalUnitPropKey authored{};
  assert(inbox.PeekPart(key,got,authored)&&got.revision==key.rosterRevision&&got.sequence==2);
  assert(authored.unitIndex==7&&authored.recordCount==20&&authored.ordinal==14);
  assert(inbox.Take(got)&&got.revision==key.rosterRevision&&got.sequence==2&&inbox.Pending()==0);
  prior=key;
 }
 assert(key.rosterRevision==UINT32_MAX);
 std::cout<<"ORIGINAL_OBJECT_UNSIGNED_REVISION_PASS full revision bits, exact scope, both event layouts and unsigned progression; synthetic only\n";
}

static void TestNaturallyDepletedPart(){
 using namespace blackcoop;
 const OriginalGuestLaunchMatchKey match{77,7,5,3,9,0,0,2,3};
 const OriginalUnitPropKey key{0,0,7,20,14};
 const OriginalHostPropSourceScope source{77,0x100000,0,0,{}};
 const int32_t frame[]={7,5,3,9,1,6,7,(20<<16)|14,4,1,1,2,3,0x3F800000};
 const OriginalUnitPropPartSample before{{0x200000u,0x210000u,0x220000u,9},
     0x230000u,3,0x3F800000u,1,2};
 auto after=before;after.healthBits=0;after.definition=UINT32_MAX;
 struct ProofIO:PartIO{
  OriginalGuestLocalPartReceipts receipts;
  OriginalHostPropSourceScope source{};
  uint64_t at=1001,generation=9;
  bool ConfirmNaturallyDepletedPart(const OriginalGuestLaunchMatchKey& k,
      const OriginalHostObjectEvent& e,const Key& key,const Sample& live){
   return receipts.Consume(k,source.world,source.boundaries,generation,at,e,key,live);
  }
 };
 for(unsigned mode=0;mode<11;++mode){
  OriginalGuestHostObjectInbox inbox;ProofIO io;
  io.source=source;io.sample=after;
  auto captured=source;auto recorded=match;auto pre=before;auto endpoint=after;
  if(mode==2)++recorded.tokenLo;
  if(mode==3)pre.healthBits=0x40000000u;
  if(mode==4){++pre.prop.generation;++endpoint.prop.generation;}
  if(mode==5)io.source.boundaries[0]=0x20000u;
  if(mode==6)io.at=4001; // one ms beyond the 3000ms receipt bound
  if(mode==7)io.at=999; // rollback
  if(mode==8)io.recycleOnRecheck=true;
  if(mode!=1){
   assert(io.receipts.Record(recorded,captured,captured,key,pre,endpoint,
                            pre.prop.generation,1000));
  }
  unsigned queries=0;
  auto authority=[&](const OriginalGuestLaunchMatchKey&,uint32_t){
   ++queries;return mode!=9||queries<2;
  };
  OriginalAuthorizedPartAdapter composed(io,authority);
  assert(inbox.Ingest(frame,std::size(frame),match));
  if(mode==10){io.at=4000;} // inclusive boundary, never renewed
  auto result=inbox.ApplyNext(composed,match,99);
  assert(io.calls==0);
  if(mode==0||mode==10){
   assert(result==OriginalObjectApplyResult::AlreadyConverged&&
          !inbox.Poisoned()&&inbox.Pending()==0);
   assert(inbox.ApplyNext(composed,match,99)==OriginalObjectApplyResult::Empty);
   // A different sequence cannot spend the same natural observation.
   auto replay=std::to_array(frame);replay[4]=2;
   assert(inbox.Ingest(replay.data(),replay.size(),match));
   assert(inbox.ApplyNext(composed,match,99)==OriginalObjectApplyResult::Quarantined);
  }else if(mode==9){
   assert(result==OriginalObjectApplyResult::Rejected&&inbox.Pending()==1&&!inbox.Poisoned());
   // Authority was not granted: receipt remains available to a later
   // authorized read, without a second original callback.
   auto allowed=[](const OriginalGuestLaunchMatchKey&,uint32_t){return true;};
   OriginalAuthorizedPartAdapter again(io,allowed);
   assert(inbox.ApplyNext(again,match,99)==OriginalObjectApplyResult::AlreadyConverged);
  }else assert(result==OriginalObjectApplyResult::Quarantined&&inbox.Poisoned());
  assert(io.calls==0);
 }
 // Endpoint alone, missing prestate, or in-flight boundary cannot create
 // a receipt. Reset (observed scene loss) also removes otherwise valid ones.
 OriginalGuestLocalPartReceipts receipts;
 auto busy=source;busy.boundaries[0]=1;
 assert(!receipts.Record(match,busy,busy,key,before,after,9,1000));
 assert(!receipts.Record(match,source,source,key,after,after,9,1001));
 assert(receipts.Record(match,source,source,key,before,after,9,1002));
 OriginalHostObjectEvent event{7,5,1,6,(uint64_t(3)<<32)|9u,
     (uint64_t(7)<<32)|(20u<<16)|14u,4,1,1,2,3,0x3F800000u};
 receipts.Reset();
 assert(!receipts.Consume(match,source.world,source.boundaries,9,1003,event,key,after));
 std::cout<<"ORIGINAL_GUEST_PART_NATURAL_CONVERGENCE_PASS exact local before/after receipt, authority and lifetime checks, single spend, no writer; synthetic only\n";
}

static void TestPartDepletionLocalScope(){
 using namespace blackcoop;
 // Reuse the production local-scope helper with synthetic reads/callback.
 // No engine, JNI or lifetime claim. Failures after a callback are uncertain.
 const OriginalUnitPropPartSample before{{0x200000u,0x210000u,0x220000u,9},
     0x230000u,3,0x3F800000u,1,2};
 for(unsigned mode=0;mode<8;++mode){
  auto state=before;
  bool current=true;
  unsigned reads=0,writes=0,checks=0;
  auto scope=[&]{
   ++checks;
   if(mode==1&&checks==1)current=false;
   return current;
  };
  auto sample=[&](OriginalUnitPropPartSample& out){
   ++reads;out=state;
   if(mode==2&&reads==1)current=false;
   if(mode==3&&reads==1)++out.prop.generation;
   if(mode==5&&reads==2)current=false;
   if(mode==6&&reads==2)return false;
   return true;
  };
  auto write=[&](const OriginalUnitPropPartSample& live){
   assert(live==before);++writes;state.healthBits=0;
   if(mode!=7)state.definition=UINT32_MAX;
   if(mode==4)current=false;
  };
  const bool ok=RunOriginalPartDepletionWithLocalScope(before,scope,sample,write);
  assert(ok==(mode==0));
  assert(writes==(mode==0||mode>=4?1u:0u));
  assert(reads==(mode==1?0u:mode==0||mode>=5?2u:1u));
  if(mode==0)assert(checks==4);
 }
 std::cout<<"ORIGINAL_GUEST_PART_LOCAL_CALLBACK_SCOPE_PASS local scope around sample, callback and readback; synthetic only\n";
}

void TestExclusiveHead(){
 using namespace blackcoop;
 using Result=OriginalObjectApplyResult;
 const OriginalGuestLaunchMatchKey key{77,7,5,3,9,0,0,2,3};
 const int32_t first[]={7,5,3,9,1,6,0,555,1,1};
 const int32_t second[]={7,5,3,9,2,7,0,555,1,1};
 for(bool reset:{false,true}){
  OriginalGuestHostObjectInbox inbox;
  const int32_t part[]={7,5,3,9,1,6,7,(20<<16)|14,4,1,1,2,3,0x3F800000};
  assert(inbox.Ingest(part,14,key));
  struct PartCallback:PartIO{
   OriginalGuestHostObjectInbox& queue;
   bool reset;
   PartCallback(OriginalGuestHostObjectInbox& q,bool r):queue(q),reset(r){}
   bool DepleteOriginalPart(const Key& k,const Sample& before){
    OriginalHostObjectEvent event{};
    assert(!queue.Take(event));
    if(reset)queue.Reset();
    return PartIO::DepleteOriginalPart(k,before);
   }
  } io(inbox,reset);
  assert(inbox.ApplyNext(io,key,99)==(reset?Result::Quarantined:Result::Applied));
  assert(io.calls==1&&io.samples==(reset?2u:3u)&&inbox.Poisoned()==reset);
  assert(inbox.Pending()==0);
 }
 for(unsigned mode=0;mode<5;++mode){
  OriginalGuestHostObjectInbox inbox;
  struct IO:ObjectIO{
   OriginalGuestHostObjectInbox& queue;
   OriginalGuestLaunchMatchKey launch;
   const int32_t* next;
   unsigned mode;
   IO(OriginalGuestHostObjectInbox& q,OriginalGuestLaunchMatchKey k,const int32_t* n,unsigned m)
    :queue(q),launch(k),next(n),mode(m){resolved=true;}
   bool ResolveOriginalObject(uint64_t id,uint8_t kind,uint32_t& actor,uint64_t& gen){
    if(mode==1)queue.Reset();
    if(mode==2){auto newer=launch;++newer.sceneEpoch;assert(!queue.CheckLocalLaunch(newer));}
    return ObjectIO::ResolveOriginalObject(id,kind,actor,gen);
   }
   bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
    OriginalHostObjectEvent event{};
    ObjectIO nested;nested.resolved=true;
    assert(!queue.Take(event)&&!queue.CanAcceptPolledEvent());
    assert(!queue.Ingest(next,10,launch));
    assert(queue.ApplyNext(nested,launch,99)==Result::Rejected&&nested.calls==0);
    if(mode==3)queue.QuarantineRejectedPoll();
    if(mode==4)queue.Reset();
    return ObjectIO::VerifyOriginalHostState(actor,kind,value);
   }
  } io(inbox,key,second,mode);
  assert(inbox.Ingest(first,10,key));
  assert(inbox.ApplyNext(io,key,99)==(mode?Result::Quarantined:Result::Applied));
  assert(io.calls==unsigned(mode!=1&&mode!=2)&&inbox.Pending()==0);
  assert(inbox.Poisoned()==bool(mode));
  if(mode){
   assert(inbox.ApplyNext(io,key,99)==Result::Quarantined);
   inbox.Reset();assert(inbox.Ingest(first,10,key));
  }
  assert(inbox.CanAcceptPolledEvent()&&inbox.Ingest(second,10,key));
  assert(inbox.Pending()==(mode?2u:1u));
 }
}

int main(){
 TestExclusiveHead();
 TestPartDepletionLocalScope();
 TestUnsignedObjectRevision();
 TestNaturallyDepletedPart();
 using namespace blackcoop;
 OriginalGuestHostObjectInbox inbox;
 OriginalGuestLaunchMatchKey key{};
 key.originalEpisode=77;key.sceneEpoch=7;key.rosterRevision=5;
 key.tokenHi=3;key.tokenLo=9;key.selfSlot=2;key.participants=3;
 {
  OriginalGuestHostObjectInbox parts;
  int32_t part[]={7,5,3,9,1,6,7,(20<<16)|14,4,1,1,2,3,0x3F800000};
  assert(!parts.Ingest(part,10,key));
  part[10]=2;assert(!parts.Ingest(part,std::size(part),key));part[10]=1;
  part[12]=-1;assert(!parts.Ingest(part,std::size(part),key));part[12]=3;
  part[13]=0;assert(!parts.Ingest(part,std::size(part),key));part[13]=0x3F800000;
   assert(parts.Ingest(part,std::size(part),key));
   ObjectIO io;
   assert(parts.ApplyNext(io,key,99)==OriginalObjectApplyResult::WaitingForIdentity&&io.calls==0);
   OriginalHostObjectEvent value{};
   OriginalUnitPropKey authored{};
   assert(parts.PeekPart(key,value,authored)&&parts.Pending()==1&&value.sequence==1&&
          authored.unitIndex==7&&authored.recordCount==20&&authored.ordinal==14);
   std::thread foreign([&]{
    OriginalHostObjectEvent offThread{};
    OriginalUnitPropKey ignored{};
    assert(!parts.PeekPart(key,offThread,ignored));
   });
   foreign.join();
   assert(parts.Take(value)&&value.kind==OriginalHostObjectEvent::PartDepleted&&
          value.partIndex==1&&value.partCount==2&&value.partDefinition==3&&
           value.previousHealthBits==0x3F800000u);
   assert(!parts.PeekPart(key,value,authored));
    for(unsigned mode=0;mode<8;++mode){
    OriginalGuestHostObjectInbox transaction;
    PartIO writer;
    if(mode==1)writer.available=false;
    if(mode==2)writer.expireOnRecheck=true;
    if(mode==3)writer.recycleOnRecheck=true;
    if(mode==4)writer.invalidateDefinition=false;
     if(mode==5)writer.sample.healthBits=0x40000000u;
     if(mode==6)writer.revokeOnScopeCheck=3; // revoked during native call
     if(mode==7)writer.revokeOnScopeCheck=4; // revoked during readback
    assert(transaction.Ingest(part,std::size(part),key));
    const auto result=transaction.ApplyNext(writer,key,99);
    if(mode==0){
     assert(result==OriginalObjectApplyResult::Applied&&transaction.Pending()==0&&writer.calls==1);
     assert(transaction.ApplyNext(writer,key,99)==OriginalObjectApplyResult::Empty&&writer.calls==1);
    }else if(mode<=2){
     assert(result==(mode==1?OriginalObjectApplyResult::WaitingForIdentity:
                             OriginalObjectApplyResult::Rejected));
     assert(transaction.Pending()==1&&writer.calls==0);
    }else{
     assert(result==OriginalObjectApplyResult::Quarantined&&transaction.Poisoned());
      assert(writer.calls==((mode==4||mode>=6)?1u:0u));
     assert(transaction.ApplyNext(writer,key,99)==OriginalObjectApplyResult::Quarantined);
      assert(writer.calls==((mode==4||mode>=6)?1u:0u));
    }
   }
 }
 // Exact host-signed change of a stable, non-pointer object identity.
 int32_t msg[]={7,5,3,9,1,6,0,123456,1,1};
 assert(inbox.Ingest(msg,10,key));
 assert(inbox.Pending()==1);
 OriginalHostObjectEvent first{};
 assert(inbox.Take(first)&&first.sequence==1&&first.tick==6&&
        first.objectKey==123456u&&first.kind==1&&first.state==1);
 assert(inbox.Pending()==0);
 assert(!inbox.Ingest(msg,10,key)); // replay/gap fail closed
 assert(inbox.Poisoned());
 inbox.Reset();
 assert(inbox.Ingest(msg,10,key));
 msg[4]=2;msg[5]=7;msg[6]=1;msg[7]=-1;msg[8]=2;msg[9]=3;
 assert(inbox.Ingest(msg,10,key));
 OriginalHostObjectEvent event{};
 assert(inbox.Take(event)&&event.sequence==1);
 assert(inbox.Take(event)&&event.sequence==2&&
        event.objectKey==0x00000001ffffffffull);
 assert(!inbox.Take(event));
 bool remoteAccepted=true;
 std::thread outsider([&]{remoteAccepted=inbox.Ingest(msg,10,key);
                           OriginalHostObjectEvent tmp{};
                           assert(!inbox.Take(tmp));});
 outsider.join();assert(!remoteAccepted);
 inbox.Reset();
 key.sceneEpoch=8;key.tokenLo=10;
 msg[0]=8;msg[3]=10;msg[4]=1;msg[5]=1;msg[6]=0;msg[7]=555;msg[8]=1;msg[9]=1;
 assert(inbox.Ingest(msg,10,key));
 auto old=key;old.sceneEpoch=7;assert(!inbox.Ingest(msg,10,old));
 auto rollback=key;rollback.sceneEpoch=7;rollback.tokenLo=9;
 int32_t obsolete[]={7,5,3,9,1,1,0,1000,1,1};
 assert(!inbox.Ingest(obsolete,10,rollback));
 assert(inbox.Pending()==1);
 msg[9]=0;assert(!inbox.Ingest(msg,10,key));
 msg[9]=1;msg[7]=0;assert(!inbox.Ingest(msg,10,key));
 msg[7]=555;msg[0]=7;assert(!inbox.Ingest(msg,10,key));
 msg[0]=8;
 inbox.Reset();
 assert(inbox.Pending()==0);
 assert(inbox.Ingest(msg,10,key));
 // Long sequence is bounded to 64; never silently drop on overflow.
 for(int i=2;i<=64;i++){
  msg[4]=i;msg[5]=i;assert(inbox.Ingest(msg,10,key));
 }
 assert(inbox.Pending()==64);
 msg[4]=65;msg[5]=65;assert(!inbox.Ingest(msg,10,key));
 assert(inbox.Poisoned());
 assert(!inbox.Take(event));
 inbox.Reset();assert(inbox.Pending()==0&&!inbox.Poisoned());
 // Revocation must happen even if the next poll has no object event.
 for(int variant=0;variant<3;variant++){
  OriginalGuestHostObjectInbox fresh;
  msg[4]=1;msg[5]=1;
  assert(fresh.Ingest(msg,10,key)&&fresh.Pending()==1);
  auto altered=key;
  if(variant==0)++altered.originalEpisode;
  if(variant==1)++altered.level;
  if(variant==2)++altered.stage;
  assert(!fresh.CheckLocalLaunch(altered)&&fresh.Poisoned());
  assert(!fresh.Take(event)&&fresh.Pending()==0);
 }
 {
  OriginalGuestHostObjectInbox fresh;
  assert(fresh.Ingest(msg,10,key));
  auto next=key;++next.sceneEpoch;++next.tokenLo;
  assert(fresh.CheckLocalLaunch(next)&&fresh.Pending()==0);
  assert(!fresh.Take(event));
  msg[4]=2;msg[5]=2;
  assert(!fresh.Ingest(msg,10,key)&&!fresh.CheckLocalLaunch(key));
  msg[4]=1;msg[5]=1;
  // A new signed scope can start from sequence 1, not inherit old events.
  msg[0]=static_cast<int32_t>(next.sceneEpoch);
  msg[3]=static_cast<int32_t>(next.tokenLo);
  msg[4]=2;
  assert(!fresh.Ingest(msg,10,next));
  assert(!fresh.CheckLocalLaunch(key)); // malformed new first packet did not reset revocation
  msg[4]=1;
  assert(fresh.Ingest(msg,10,next)&&fresh.Pending()==1);
 }
 {
  OriginalGuestHostObjectInbox fresh;ObjectIO io;
  msg[0]=static_cast<int32_t>(key.sceneEpoch);
  msg[3]=static_cast<int32_t>(key.tokenLo);msg[4]=1;msg[5]=1;
  assert(fresh.Ingest(msg,10,key));
  assert(fresh.ApplyNext(io,key,99)==OriginalObjectApplyResult::WaitingForIdentity);
  assert(fresh.Pending()==1&&io.calls==0);
  io.resolved=true;
  assert(fresh.ApplyNext(io,key,100)==OriginalObjectApplyResult::Rejected);
  assert(fresh.ApplyNext(io,key,99)==OriginalObjectApplyResult::Applied);
  assert(fresh.Pending()==0&&io.calls==1&&io.state==1);
  msg[4]=2;msg[5]=2;assert(fresh.Ingest(msg,10,key));
  io.verify=false;
  assert(fresh.ApplyNext(io,key,99)==OriginalObjectApplyResult::Quarantined);
  assert(fresh.ApplyNext(io,key,99)==OriginalObjectApplyResult::Quarantined);
  assert(io.calls==2);
 }
 TestObjectPreApplyLifecycle();
 std::cout<<"ORIGINAL_GUEST_HOST_OBJECT_INBOX_PASS: native 64 FIFO, exact original stage/token, replay/overflow/cross-thread/abort; NO engine object write"<<std::endl;
}
