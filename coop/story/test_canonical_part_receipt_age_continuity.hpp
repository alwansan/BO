// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCanonicalPartReceiptAgeContinuity(){
 using namespace blackcoop;
 struct IO {
  OriginalGuestLaunchMatchKey key{};
  OriginalHostPropSourceScope source{};
  OriginalGuestLocalPartReceipts receipts;
  OriginalUnitPropKey authored{};
  OriginalUnitPropPartSample before{},live{};
  OriginalNpcValue npc{},expectedNpc{};
  std::array<uint8_t,2> ordinary{{255,255}};
  bool blocked=false,natural=false;
  uint64_t generation=0,now=0,recordedAt=0;
  unsigned nr=0,nw=0,nv=0,done=0,attempts=0,resolved=0,objectWrites=0,objectVerified=0,
           samples=0,authority=0,convergences=0,partWrites=0;
  uint64_t OriginalScene()const{return source.world;}
  uint32_t NpcActor()const{return source.world+0x5000u;}
  uint32_t Actor(unsigned i)const{return source.world+0x6000u+i*0x100u;}
  unsigned OrdinaryIndex()const{assert(done==0||done==2);return done/2u;}
  static uint8_t Value(unsigned i){return uint8_t(i+1u);}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(slot==7&&nr==nw&&nw==nv);actor=NpcActor();gen=generation;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return slot==7&&actor==NpcActor()&&gen==generation;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nr==nw+1u&&nw==nv&&actor==NpcActor()&&v==expectedNpc);
   npc=v;++nw;return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nw==nv+1u&&actor==NpcActor()&&npc==v&&v==expectedNpc);++nv;return true;
  }
  bool ResolveOriginalObject(uint64_t k,uint8_t kind,uint32_t& actor,uint64_t& gen){
   const auto i=OrdinaryIndex();
   assert(nv&&nv==nw&&npc==expectedNpc&&resolved==objectWrites&&objectVerified==objectWrites&&kind==3&&k==10001u+i);
   ++attempts;if(blocked&&i==0)return false;
   actor=Actor(i);gen=generation;++resolved;return true;
  }
  bool StillOwnsOriginalObject(uint64_t k,uint8_t kind,uint32_t actor,uint64_t gen)const{
   return k>=10001u&&k<=10002u&&kind==3&&actor==Actor(unsigned(k-10001u))&&gen==generation;
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   const auto i=OrdinaryIndex();
   assert(i==objectWrites&&resolved==objectWrites+1u&&objectVerified==objectWrites&&
          actor==Actor(i)&&kind==3&&value==Value(i)&&ordinary[i]==255);
   ordinary[i]=value;++objectWrites;return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   const auto i=OrdinaryIndex();
   assert(i==objectVerified&&objectWrites==objectVerified+1u&&actor==Actor(i)&&kind==3&&value==Value(i)&&ordinary[i]==value);
   ++objectVerified;++done;return true;
  }
  bool CurrentOriginalPartEvent(const OriginalGuestLaunchMatchKey& k,const OriginalHostObjectEvent& e){
   OriginalUnitPropKey a{};
   assert(nv&&nv==nw&&npc==expectedNpc&&objectVerified==1&&(done==1||done==2)&&
          SameOriginalGuestCanonicalScope(k,key)&&MatchOriginalHostPartDepletion(e,key,a)&&a==authored&&
          e.sequence==2&&e.partIndex==before.partIndex&&e.partCount==before.partCount&&
          e.partDefinition==before.definition&&e.previousHealthBits==before.healthBits);
   ++authority;return true;
  }
  bool SampleOriginalPart(const OriginalUnitPropKey& a,uint8_t index,OriginalUnitPropPartSample& out){
   assert(nv&&nv==nw&&objectVerified==1&&(done==1||done==2)&&a==authored&&index==before.partIndex);
   ++samples;out=live;return true;
  }
  bool DepleteOriginalPart(const OriginalUnitPropKey& a,const OriginalUnitPropPartSample& b){
   assert(done==1&&!natural&&!recordedAt&&!partWrites&&a==authored&&b==before&&b==live);
   live.healthBits=0;live.definition=UINT32_MAX;
   assert(IsOriginalPartDepletion(before,live));++partWrites;++done;return true;
  }
  bool ConfirmNaturallyDepletedPart(const OriginalGuestLaunchMatchKey& k,const OriginalHostObjectEvent& e,
      const OriginalUnitPropKey& a,const OriginalUnitPropPartSample& v){
   // Exact inclusive existing receipt boundary, not a renewed observation.
   assert(done==1&&natural&&recordedAt&&now-recordedAt==3000u&&!convergences&&a==authored&&v==live&&
          IsOriginalPartDepletion(before,v));
   assert(receipts.Consume(k,source.world,source.boundaries,generation,now,e,a,v));
   ++convergences;++done;return true;
  }
 };
 unsigned cases=0,guests=0,hostCaptures=0,humanAccepted=0,npcAccepted=0,accepted=0,polls=0,
          waiting=0,complete=0,quiet=0,recorded=0,boundary=0,npcWrites=0,npcVerified=0,
          partWrites=0,convergences=0,attempts=0,objectWrites=0,objectVerified=0,samples=0,authority=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;
  const uint8_t stageId=uint8_t(stage+1u);
  const OriginalUnitPropKey authored{0,stageId,10,30,12};
  const OriginalHostPropSourceScope host{710u+stage,0x100000u,0,stageId,{}};
  const OriginalUnitPropPartSample hostBefore{{0x200000u,0x210000u,0x220000u,15u},0x23000Cu,63u,0x40800000u,1,2};
  auto hostAfter=hostBefore;hostAfter.healthBits=0;hostAfter.definition=UINT32_MAX;
  OriginalHostPartDepletionPayload q{};
  assert(BuildOriginalHostPartDepletionPayload(host,host,authored,hostBefore,hostAfter,15u,q));++hostCaptures;
  for(uint8_t self=2;self<=count;++self){
   ++guests;
   OriginalGuestLaunchMatchKey key{};
   key.originalEpisode=720u+stage;key.sceneEpoch=4700u+stage;key.rosterRevision=131;
   key.tokenLo=4720u+stage;key.stage=stageId;key.selfSlot=self;key.participants=uint8_t((1u<<count)-1u);
   const uint64_t start=250000u+10000u*stage+1000u*count+self;
   IO io;io.key=key;io.source={key.originalEpisode,0x600000u+uint32_t(self)*0x10000u,0,stageId,{}};
   io.authored=authored;io.generation=1400u+uint64_t(self)*10u+stage;io.natural=io.blocked=self==count;
   io.before={{io.source.world+0x1000u,io.source.world+0x2000u,io.source.world+0x2100u,io.generation},
     io.source.world+0x220Cu,q.definition,q.previousHealthBits,q.partIndex,q.partCount};
   io.live=io.before;
   OriginalGuestHostWorldInbox humans;OriginalGuestHostNpcInbox npcs;OriginalGuestHostObjectInbox objects;
   OriginalGuestCanonicalSourceBarrier barrier;OriginalGuestCanonicalApplyFrame apply;
   auto npc=[&](unsigned index,uint64_t at){
    io.expectedNpc={7,0,190+int32_t(index),290,390,620-int32_t(index)*10};
    const auto& v=io.expectedNpc;
    const int32_t words[]={int32_t(key.sceneEpoch),int32_t(141u+index),1,7,v.x,v.y,v.z,v.healthCenti,0};
    assert(npcs.IngestScoped(key,words,9,at,350));++npcAccepted;
   };
   auto human=[&](unsigned tick,uint64_t at){
    std::array<int32_t,28> words{};
    words[0]=int32_t(key.sceneEpoch);words[1]=int32_t(tick);words[2]=self;words[3]=count;
    size_t n=4;
    for(uint8_t id=1;id<=count;++id){
     const int32_t row[]={id,100*id+int32_t(tick),-200*id,300*id,500*id+int32_t(tick),0};
     for(auto v:row)words[n++]=v;
    }
    assert(humans.IngestScoped(key,words.data(),n,at,80));++humanAccepted;
    assert(barrier.Observe(key,io.source.world,humans,npcs,at)==(tick>=3));
   };
   npc(0,start);human(1,start);human(2,start+5u);human(3,start+10u);
   const int32_t first[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),0,int32_t(key.tokenLo),1,980,0,10001,3,1};
   const int32_t part[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),0,int32_t(key.tokenLo),2,980,
     int32_t(q.stableKey>>32),int32_t(uint32_t(q.stableKey)),4,1,q.partIndex,q.partCount,int32_t(q.definition),int32_t(q.previousHealthBits)};
   const int32_t last[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),0,int32_t(key.tokenLo),3,981,0,10002,3,2};
   assert(objects.CanAcceptPolledEvent()&&objects.Ingest(first,10,key));++accepted;
   assert(objects.CanAcceptPolledEvent()&&objects.Ingest(part,14,key));++accepted;
   assert(objects.CanAcceptPolledEvent()&&objects.Ingest(last,10,key));++accepted;
   if(io.natural){
    io.live.healthBits=0;io.live.definition=UINT32_MAX;io.recordedAt=start+10u;
    assert(io.receipts.Record(key,io.source,io.source,authored,io.before,io.live,io.generation,io.recordedAt));++recorded;
   }
   for(unsigned step=0;step<=41;++step){
    const auto at=start+10u+75u*(step<41?step:40u)+(step==41?1u:0u);
    io.now=at;
    if(step&&step<=40){
     // No expiration/requalification: humans every 75 ms, NPC every
     // 300 ms. Each advances its own accepted source independently.
     if(step%4u==0)npc(step/4u,at);
     human(3u+step,at);
    }
    if(step==40)io.blocked=false;
    const auto pinnedHumans=humans;const auto pinnedNpcs=npcs;
    const bool waits=io.natural&&step<40;
    assert(apply.Tick(io,barrier,key,io.source.world,humans,npcs,objects,at)==
           (waits?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied));
    const unsigned done=waits?0u:3u,partDone=waits?0u:1u,npcCount=1u+(step<41?step:40u)/4u;
    assert(!objects.Poisoned()&&objects.Pending()==3u-done&&io.done==done&&io.nr==npcCount&&io.nw==npcCount&&io.nv==npcCount&&io.npc==io.expectedNpc);
    assert(io.objectWrites==2u*partDone&&io.objectVerified==io.objectWrites&&io.resolved==io.objectWrites&&
           io.convergences==(io.natural?partDone:0u)&&io.partWrites==(io.natural?0u:partDone)&&
           io.samples==(io.natural?2u:3u)*partDone&&io.authority==(io.natural?2u:4u)*partDone);
    assert(io.attempts==(io.natural?(waits?step+1u:42u):2u));
    auto endpoint=io.before;endpoint.healthBits=0;endpoint.definition=UINT32_MAX;
    assert(io.live==endpoint);
    for(unsigned i=0;i<2;++i)assert(io.ordinary[i]==(waits?255u:IO::Value(i)));
    assert(humans.SameAcceptedFrame(pinnedHumans,at)&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&!barrier.OriginalGuestEngineApplied());
    const unsigned tick=3u+(step<41?step:40u);
    for(uint8_t id=1;id<=count;++id){
     OriginalHostAvatar row{};assert(humans.ReadRemote(id,at,row)==(id!=self));
     if(id!=self){const OriginalHostAvatar want{id,100*id+int32_t(tick),-200*id,300*id,500*id+int32_t(tick),0};assert(row==want);}
    }
    ++polls;if(waits)++waiting;
    if((io.natural&&step==40)||(!io.natural&&step==0))++complete;
    if(step==40&&io.natural){assert(at-io.recordedAt==3000u&&io.convergences==1);++boundary;}
    if(step==41){
     const uint64_t lastReceipt=start+3010u;
     assert(humans.Fresh(lastReceipt+80u)&&!humans.Fresh(lastReceipt+81u)&&
            npcs.Fresh(lastReceipt+350u)&&!npcs.Fresh(lastReceipt+351u));
     ++quiet;npcWrites+=io.nw;npcVerified+=io.nv;partWrites+=io.partWrites;convergences+=io.convergences;
     attempts+=io.attempts;objectWrites+=io.objectWrites;objectVerified+=io.objectVerified;samples+=io.samples;authority+=io.authority;
    }
   }
  }
 }
 assert(cases==6&&guests==12&&hostCaptures==6&&humanAccepted==516&&npcAccepted==132&&accepted==36&&
        polls==504&&waiting==240&&complete==12&&quiet==12&&recorded==6&&boundary==6&&
        npcWrites==132&&npcVerified==132&&partWrites==6&&convergences==6&&attempts==264&&
        objectWrites==24&&objectVerified==24&&samples==30&&authority==36);
 std::cout<<"ORIGINAL_CANONICAL_PART_RECEIPT_AGE_CONTINUITY_PASS cases="<<cases<<" guests="<<guests
          <<" hostCaptures="<<hostCaptures<<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted
          <<" accepted="<<accepted<<" polls="<<polls<<" waiting="<<waiting<<" complete="<<complete<<" quiet="<<quiet
          <<" recorded="<<recorded<<" boundary="<<boundary<<" npcWrites="<<npcWrites<<" npcVerified="<<npcVerified
          <<" partWrites="<<partWrites<<" convergences="<<convergences<<" attempts="<<attempts<<" objectWrites="<<objectWrites
          <<" objectVerified="<<objectVerified<<" samples="<<samples<<" authority="<<authority<<" synthetic clocks and callbacks only\n";
}
} // namespace bo_story
