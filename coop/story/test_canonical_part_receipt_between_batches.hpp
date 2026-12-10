// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCanonicalPartReceiptBetweenBatches(){
 using namespace blackcoop;
 struct IO {
  OriginalGuestLaunchMatchKey key{};
  OriginalHostPropSourceScope source{};
  OriginalGuestLocalPartReceipts receipts;
  std::array<OriginalUnitPropKey,3> authored{};
  std::array<OriginalUnitPropPartSample,3> pre{},live{};
  std::array<bool,3> natural{},finished{};
  std::array<uint8_t,3> ordinary{};
  OriginalNpcValue npc{},expectedNpc{};
  uint64_t now=0,generation=0,recordedAt=0;
  std::array<unsigned,3> sampled{};
  unsigned nr=0,nw=0,nv=0,done=0,partWrites=0,convergences=0,objectWrites=0,objectVerified=0;
  unsigned samples=0,authority=0;
  uint64_t OriginalScene()const{return source.world;}
  uint32_t NpcActor()const{return source.world+0x5000u;}
  uint32_t Actor(unsigned i)const{return source.world+0x6000u+i*0x100u;}
  unsigned Find(const OriginalUnitPropKey& a,uint8_t part)const{
   for(unsigned i=0;i<3;++i)if(authored[i]==a&&pre[i].partIndex==part)return i;
   assert(false);return 3;
  }
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(slot==7&&nr==nw&&nw==nv&&((nv==0&&done==0)||(nv==1&&done==4)));actor=NpcActor();gen=generation;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return slot==7&&actor==NpcActor()&&gen==generation;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nr==nw+1u&&nw==nv&&actor==NpcActor()&&v==expectedNpc);npc=v;++nw;return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nw==nv+1u&&actor==NpcActor()&&npc==v&&v==expectedNpc);++nv;return true;
  }
  bool CurrentOriginalPartEvent(const OriginalGuestLaunchMatchKey& k,const OriginalHostObjectEvent& e){
   OriginalUnitPropKey a{};
   assert(nv==(done>=4?2u:1u)&&npc==expectedNpc&&SameOriginalGuestCanonicalScope(k,key)&&MatchOriginalHostPartDepletion(e,key,a));
   const unsigned i=Find(a,e.partIndex);
   assert(e.sequence==2u*i+1u&&e.partCount==pre[i].partCount&&
          e.partDefinition==pre[i].definition&&e.previousHealthBits==pre[i].healthBits&&
          (done==2u*i||(done==2u*i+1u&&finished[i])));
   ++authority;return true;
  }
  bool SampleOriginalPart(const OriginalUnitPropKey& a,uint8_t part,OriginalUnitPropPartSample& out){
   const auto i=Find(a,part);
   assert(i<3&&(done==2u*i||(done==2u*i+1u&&finished[i]))&&nv==(i==2?2u:1u)&&npc==expectedNpc);
   out=live[i];++samples;++sampled[i];return true;
  }
  void Finish(unsigned i){
   assert(!finished[i]&&done==2u*i&&nv==(i==2?2u:1u)&&npc==expectedNpc);finished[i]=true;++done;
  }
  bool DepleteOriginalPart(const OriginalUnitPropKey& a,const OriginalUnitPropPartSample& before){
   const auto i=Find(a,before.partIndex);
   assert(i<3&&!natural[i]&&before==pre[i]&&live[i]==before);
   live[i].healthBits=0;live[i].definition=UINT32_MAX;
   assert(IsOriginalPartDepletion(pre[i],live[i]));++partWrites;Finish(i);return true;
  }
  bool ConfirmNaturallyDepletedPart(const OriginalGuestLaunchMatchKey& k,
      const OriginalHostObjectEvent& e,const OriginalUnitPropKey& a,const OriginalUnitPropPartSample& endpoint){
   const auto i=Find(a,e.partIndex);
   assert(i==2&&natural[i]&&recordedAt&&now-recordedAt==5u&&endpoint==live[i]&&IsOriginalPartDepletion(pre[i],endpoint));
   assert(receipts.Consume(k,source.world,source.boundaries,generation,now,e,a,endpoint));
   ++convergences;Finish(i);return true;
  }
  bool ResolveOriginalObject(uint64_t k,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(nv==(done>=4?2u:1u)&&npc==expectedNpc&&done<6&&done%2==1&&objectWrites==objectVerified&&kind==1&&k==9501u+done/2u);
   actor=Actor(done/2u);gen=generation;return true;
  }
  bool StillOwnsOriginalObject(uint64_t k,uint8_t kind,uint32_t actor,uint64_t gen)const{
   return k>=9501u&&k<=9503u&&kind==1&&actor==Actor(unsigned(k-9501u))&&gen==generation;
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(done<6&&done%2==1&&actor==Actor(done/2u)&&kind==1&&value==1&&
          finished[done/2u]&&ordinary[done/2u]==0&&objectWrites==objectVerified);
   ordinary[done/2u]=value;++objectWrites;return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(done<6&&done%2==1&&actor==Actor(done/2u)&&kind==1&&value==1&&
          ordinary[done/2u]==1&&objectWrites==objectVerified+1u);
   ++objectVerified;++done;return true;
  }
 };
 unsigned cases=0,guests=0,hostCaptures=0,humanAccepted=0,npcAccepted=0,accepted=0,
          polls=0,waiting=0,complete=0,quiet=0,recorded=0,npcWrites=0,
          partWrites=0,convergences=0,objectWrites=0,objectVerified=0,samples=0,authority=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;
  // Two different authored props share part index one; the third event
  // targets part zero of the second prop. Host values are independent of
  // each guest's local handles and generations.
  const uint8_t stageId=uint8_t(stage+1u);
  const std::array<OriginalUnitPropKey,3> authored{{
    {0,stageId,7,20,15},{0,stageId,7,20,14},{0,stageId,7,20,14}}};
  const OriginalHostPropSourceScope host{730u+stage,0x100000u,0,stageId,{}};
  const std::array<uint32_t,3> definition{{31,32,33}};
  const std::array<uint32_t,3> health{{0x3F800000u,0x40000000u,0x40400000u}};
  auto sample=[&](unsigned i,uint32_t base,uint64_t gen){
   const uint32_t obj=base+(i==0?0x1000u:0x2000u);
   const uint8_t part=i==2?0:1;
   return OriginalUnitPropPartSample{{base,obj,obj+0x100u,gen},
           obj+0x200u+12u*part,definition[i],health[i],part,2};
  };
  std::array<OriginalHostPartDepletionPayload,3> payloads{};
  for(unsigned i=0;i<3;++i){
   const auto before=sample(i,0x200000u,9u);
   auto after=before;after.healthBits=0;after.definition=UINT32_MAX;
   assert(BuildOriginalHostPartDepletionPayload(host,host,authored[i],before,after,9u,payloads[i]));
   ++hostCaptures;
  }
  assert(payloads[0].stableKey!=payloads[1].stableKey&&
         payloads[0].partIndex==payloads[1].partIndex&&
         payloads[1].stableKey==payloads[2].stableKey&&payloads[1].partIndex!=payloads[2].partIndex);
  for(uint8_t self=2;self<=count;++self){
   ++guests;
   OriginalGuestLaunchMatchKey key{};
   key.originalEpisode=740u+stage;key.sceneEpoch=4900u+stage;key.rosterRevision=141;
   key.tokenLo=4920u+stage;key.stage=stageId;key.selfSlot=self;key.participants=uint8_t((1u<<count)-1u);
   const uint64_t start=300000u+1000u*stage+100u*count+self;
   IO io;io.key=key;io.source={key.originalEpisode,0x300000u+uint32_t(self)*0x10000u,0,stageId,{}};
   io.generation=1500u+uint64_t(self)*10u+stage;io.authored=authored;
   // All three parts start live. The third part has no receipt when
   // the first four ordered events exhaust the per-tick apply budget.
   for(unsigned i=0;i<3;++i){io.pre[i]=sample(i,io.source.world,io.generation);io.live[i]=io.pre[i];}
   OriginalGuestHostWorldInbox humans;OriginalGuestHostNpcInbox npcs;OriginalGuestHostObjectInbox objects;
   OriginalGuestCanonicalSourceBarrier barrier;OriginalGuestCanonicalApplyFrame apply;
   auto npc=[&](unsigned phase,unsigned offset,unsigned budget){
    io.expectedNpc={7,0,150+int32_t(phase)*10,260,370,650-int32_t(phase)*10};
    const auto& v=io.expectedNpc;
    const int32_t words[]={int32_t(key.sceneEpoch),int32_t(111u+phase),1,7,v.x,v.y,v.z,v.healthCenti,0};
    assert(npcs.IngestScoped(key,words,9,start+offset,budget));++npcAccepted;
   };
   npc(0,0,60);
   auto human=[&](unsigned tick,unsigned offset,unsigned budget){
    std::array<int32_t,28> words{};
    words[0]=int32_t(key.sceneEpoch);words[1]=int32_t(tick);words[2]=self;words[3]=count;
    size_t n=4;
    for(uint8_t id=1;id<=count;++id){
     const int32_t row[]={id,100*id+int32_t(tick),-200*id,300*id,500*id+int32_t(tick),0};
     for(auto v:row)words[n++]=v;
    }
    const auto at=start+offset;
    assert(humans.IngestScoped(key,words.data(),n,at,budget));++humanAccepted;
    assert(barrier.Observe(key,io.source.world,humans,npcs,at)==(tick>=3));
   };
   for(unsigned tick=1;tick<=3;++tick)human(tick,5u*(tick-1u),50);
   for(unsigned i=0;i<3;++i){
    const auto& q=payloads[i];
    const int32_t part[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),0,int32_t(key.tokenLo),
      int32_t(2u*i+1u),int32_t(900u+i),int32_t(q.stableKey>>32),int32_t(uint32_t(q.stableKey)),
      4,1,q.partIndex,q.partCount,int32_t(q.definition),int32_t(q.previousHealthBits)};
    const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),0,int32_t(key.tokenLo),
      int32_t(2u*i+2u),int32_t(900u+i),0,int32_t(9501u+i),1,1};
    assert(objects.CanAcceptPolledEvent()&&objects.Ingest(part,14,key));++accepted;
    assert(objects.CanAcceptPolledEvent()&&objects.Ingest(event,10,key));++accepted;
   }
   for(unsigned phase=0;phase<3;++phase){
    const unsigned offset=phase==0?10u:phase==1?20u:60u;
    if(phase==1){
     // The queued fifth event now has a natural local observation on
     // the last guest only. Other guests still use the direct callback.
     assert(io.done==4&&!io.sampled[2]&&!io.recordedAt&&io.live[2]==io.pre[2]&&objects.Pending()==2);
     if(self==count){
      io.natural[2]=true;io.live[2].healthBits=0;io.live[2].definition=UINT32_MAX;io.recordedAt=start+15u;
      assert(io.receipts.Record(key,io.source,io.source,authored[2],io.pre[2],io.live[2],io.generation,io.recordedAt));
      ++recorded;
     }
     // Both sources advance before the fifth event may be consumed.
     npc(1,20,40);human(4,20,40);
    }
    io.now=start+offset;
    const auto pinnedHumans=humans;const auto pinnedNpcs=npcs;
    assert(apply.Tick(io,barrier,key,io.source.world,humans,npcs,objects,io.now)==
           (phase==0?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied));
    const unsigned done=phase==0?4u:6u;
    assert(!objects.Poisoned()&&objects.Pending()==6u-done&&io.done==done&&
           io.nr==(phase?2u:1u)&&io.nw==io.nr&&io.nv==io.nr&&io.npc==io.expectedNpc&&
           io.objectWrites==done/2u&&io.objectVerified==done/2u);
    unsigned naturalDone=0;
    for(unsigned i=0;i<3;++i){
     const bool finished=i<done/2u;
     assert(io.finished[i]==finished&&io.ordinary[i]==unsigned(finished)&&
             io.sampled[i]==(finished?(io.natural[i]?2u:3u):0u));
     auto expected=io.pre[i];
     if(finished||io.natural[i]){expected.healthBits=0;expected.definition=UINT32_MAX;}
     assert(io.live[i]==expected);
     if(finished&&io.natural[i])++naturalDone;
    }
    assert(io.convergences==naturalDone&&io.partWrites==done/2u-naturalDone&&
           io.samples==2u*naturalDone+3u*io.partWrites&&io.authority==2u*naturalDone+4u*io.partWrites);
    assert(humans.SameAcceptedFrame(pinnedHumans,io.now)&&npcs.SameAcceptedFrame(pinnedNpcs,io.now)&&!barrier.OriginalGuestEngineApplied());
    const unsigned tick=phase==0?3u:4u;
    for(uint8_t id=1;id<=count;++id){
     OriginalHostAvatar row{};assert(humans.ReadRemote(id,io.now,row)==(id!=self));
     if(id!=self){const OriginalHostAvatar want{id,100*id+int32_t(tick),-200*id,300*id,500*id+int32_t(tick),0};assert(row==want);}
    }
    ++polls;if(phase==0)++waiting;
    if(phase==1)++complete;
    if(phase==2){
     assert(humans.Fresh(io.now)&&!humans.Fresh(io.now+1u)&&npcs.Fresh(io.now)&&!npcs.Fresh(io.now+1u));
     ++quiet;npcWrites+=io.nw;partWrites+=io.partWrites;convergences+=io.convergences;
     objectWrites+=io.objectWrites;objectVerified+=io.objectVerified;samples+=io.samples;authority+=io.authority;
    }
   }
  }
 }
 assert(cases==6&&guests==12&&hostCaptures==18&&humanAccepted==48&&npcAccepted==24&&accepted==72&&
        polls==36&&waiting==12&&complete==12&&quiet==12&&recorded==6&&npcWrites==24&&
        partWrites==30&&convergences==6&&objectWrites==36&&objectVerified==36&&samples==102&&authority==132);
 std::cout<<"ORIGINAL_CANONICAL_PART_RECEIPT_BETWEEN_BATCHES_PASS cases="<<cases<<" guests="<<guests
          <<" hostCaptures="<<hostCaptures<<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted
          <<" accepted="<<accepted<<" polls="<<polls<<" waiting="<<waiting<<" complete="<<complete
          <<" quiet="<<quiet<<" recorded="<<recorded<<" npcWrites="<<npcWrites<<" partWrites="<<partWrites
          <<" convergences="<<convergences<<" objectWrites="<<objectWrites<<" objectVerified="<<objectVerified
          <<" samples="<<samples<<" authority="<<authority<<" synthetic callbacks only\n";
}
} // namespace bo_story
