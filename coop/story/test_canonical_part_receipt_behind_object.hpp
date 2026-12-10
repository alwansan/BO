// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCanonicalPartReceiptBehindObject(){
 using namespace blackcoop;
 struct IO {
  OriginalGuestLaunchMatchKey key{};
  OriginalHostPropSourceScope source{};
  OriginalGuestLocalPartReceipts receipts;
  OriginalUnitPropKey authored{};
  OriginalUnitPropPartSample before{},live{};
  OriginalNpcValue npc{};
  std::array<uint8_t,5> ordinary{{255,255,255,255,255}};
  bool blocked=false,natural=false;
  uint64_t generation=0,now=0;
  unsigned nr=0,nw=0,nv=0,done=0,attempts=0,resolved=0,objectWrites=0,objectVerified=0,
           samples=0,authority=0,recorded=0,convergences=0,partWrites=0;
  uint64_t OriginalScene()const{return source.world;}
  uint32_t NpcActor()const{return source.world+0x5000u;}
  uint32_t Actor(unsigned i)const{return source.world+0x6000u+i*0x100u;}
  unsigned OrdinaryIndex()const{assert(done<6&&done!=2);return done<2?done:done-1u;}
  static uint8_t Value(unsigned i){return uint8_t((i+1u)%4u);}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(slot==7&&!nr&&!nw&&!nv&&!done);actor=NpcActor();gen=generation;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return slot==7&&actor==NpcActor()&&gen==generation;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   const OriginalNpcValue want{7,0,180,280,380,610};
   assert(nr==1&&!nw&&!nv&&!done&&actor==NpcActor()&&v==want);npc=v;++nw;return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nw==1&&!nv&&actor==NpcActor()&&npc==v);++nv;return true;
  }
  bool ResolveOriginalObject(uint64_t k,uint8_t kind,uint32_t& actor,uint64_t& gen){
   const auto i=OrdinaryIndex();
   assert(nv==1&&resolved==objectWrites&&objectVerified==objectWrites&&kind==3&&k==9901u+i);
   ++attempts;if(blocked&&i==1)return false;
   actor=Actor(i);gen=generation;++resolved;return true;
  }
  bool StillOwnsOriginalObject(uint64_t k,uint8_t kind,uint32_t actor,uint64_t gen)const{
   return k>=9901u&&k<=9905u&&kind==3&&actor==Actor(unsigned(k-9901u))&&gen==generation;
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   const auto i=OrdinaryIndex();
   assert(nv==1&&i==objectWrites&&resolved==objectWrites+1&&objectVerified==objectWrites&&
          actor==Actor(i)&&kind==3&&value==Value(i)&&ordinary[i]==255);
   ordinary[i]=value;++objectWrites;return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   const auto i=OrdinaryIndex();
   assert(i==objectVerified&&objectWrites==objectVerified+1&&actor==Actor(i)&&kind==3&&
          value==Value(i)&&ordinary[i]==value);
   ++objectVerified;++done;return true;
  }
  bool CurrentOriginalPartEvent(const OriginalGuestLaunchMatchKey& k,const OriginalHostObjectEvent& e){
   OriginalUnitPropKey a{};
   assert(nv==1&&objectVerified==2&&(done==2||done==3)&&SameOriginalGuestCanonicalScope(k,key)&&
          MatchOriginalHostPartDepletion(e,key,a)&&a==authored&&e.sequence==3&&
          e.partIndex==before.partIndex&&e.partCount==before.partCount&&
          e.partDefinition==before.definition&&e.previousHealthBits==before.healthBits);
   ++authority;return true;
  }
  bool SampleOriginalPart(const OriginalUnitPropKey& a,uint8_t index,OriginalUnitPropPartSample& out){
   assert(nv==1&&objectVerified==2&&(done==2||done==3)&&a==authored&&index==before.partIndex);
   ++samples;out=live;return true;
  }
  bool DepleteOriginalPart(const OriginalUnitPropKey& a,const OriginalUnitPropPartSample& b){
   assert(done==2&&!natural&&!recorded&&!partWrites&&a==authored&&b==before&&b==live);
   live.healthBits=0;live.definition=UINT32_MAX;
   assert(IsOriginalPartDepletion(before,live));++partWrites;++done;return true;
  }
  bool ConfirmNaturallyDepletedPart(const OriginalGuestLaunchMatchKey& k,const OriginalHostObjectEvent& e,
      const OriginalUnitPropKey& a,const OriginalUnitPropPartSample& v){
   assert(done==2&&natural&&recorded==1&&!convergences&&a==authored&&v==live&&IsOriginalPartDepletion(before,v));
   assert(receipts.Consume(k,source.world,source.boundaries,generation,now,e,a,v));
   ++convergences;++done;return true;
  }
 };
 struct Guest {
  IO io;
  OriginalGuestHostWorldInbox humans;
  OriginalGuestHostNpcInbox npcs;
  OriginalGuestHostObjectInbox objects;
  OriginalGuestCanonicalSourceBarrier barrier;
  OriginalGuestCanonicalApplyFrame apply;
  uint64_t start=0;
  unsigned sent=0;
 };
 unsigned cases=0,guests=0,hostCaptures=0,humanAccepted=0,npcAccepted=0,accepted=0,
          polls=0,waiting=0,blockedPolls=0,complete=0,quiet=0,crossChecks=0,recorded=0,
          npcWrites=0,partWrites=0,convergences=0,attempts=0,objectWrites=0,objectVerified=0,samples=0,authority=0;
 const OriginalNpcValue wantNpc{7,0,180,280,380,610};
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;
  const uint8_t stageId=uint8_t(stage+1u);
  const auto mask=uint8_t((1u<<count)-1u);
  const OriginalUnitPropKey authored{0,stageId,9,25,11};
  const OriginalHostPropSourceScope host{680u+stage,0x100000u,0,stageId,{}};
  const OriginalUnitPropPartSample hostBefore{{0x200000u,0x210000u,0x220000u,13u},0x23000Cu,53u,0x40400000u,1,2};
  auto hostAfter=hostBefore;hostAfter.healthBits=0;hostAfter.definition=UINT32_MAX;
  OriginalHostPartDepletionPayload q{};
  assert(BuildOriginalHostPartDepletionPayload(host,host,authored,hostBefore,hostAfter,13u,q));++hostCaptures;
  std::array<Guest,3> peers{};
  auto human=[&](Guest& g,unsigned tick,unsigned offset,unsigned budget){
   const auto& key=g.io.key;
   std::array<int32_t,28> words{};
   words[0]=int32_t(key.sceneEpoch);words[1]=int32_t(tick);words[2]=key.selfSlot;words[3]=count;
   size_t n=4;
   for(uint8_t id=1;id<=count;++id){
    const int32_t row[]={id,100*id+int32_t(tick),-200*id,300*id,500*id+int32_t(tick),0};
    for(auto v:row)words[n++]=v;
   }
   const auto at=g.start+offset;
   assert(g.humans.IngestScoped(key,words.data(),n,at,budget));++humanAccepted;
   assert(g.barrier.Observe(key,g.io.source.world,g.humans,g.npcs,at)==(tick>=3));
  };
  auto enqueue=[&](Guest& g,unsigned end){
   const auto& key=g.io.key;
   while(g.sent<end){
    const unsigned i=g.sent;
    if(i==2){
     const int32_t part[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),0,int32_t(key.tokenLo),
       3,961,int32_t(q.stableKey>>32),int32_t(uint32_t(q.stableKey)),4,1,
       q.partIndex,q.partCount,int32_t(q.definition),int32_t(q.previousHealthBits)};
     assert(g.objects.CanAcceptPolledEvent()&&g.objects.Ingest(part,14,key));
    }else{
     const unsigned j=i<2?i:i-1u;
     const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),0,int32_t(key.tokenLo),
       int32_t(i+1),int32_t(960u+i/2u),0,int32_t(9901u+j),3,IO::Value(j)};
     assert(g.objects.CanAcceptPolledEvent()&&g.objects.Ingest(event,10,key));
    }
    ++g.sent;++accepted;
   }
  };
  for(uint8_t self=2;self<=count;++self){
   auto& g=peers[self-2u];auto& io=g.io;++guests;
   auto& key=io.key;key.originalEpisode=690u+stage;key.sceneEpoch=4500u+stage;
   key.rosterRevision=121;key.tokenLo=4520u+stage;key.stage=stageId;key.selfSlot=self;key.participants=mask;
   g.start=230000u+1000u*stage+100u*count+self;
   io.source={key.originalEpisode,0x500000u+uint32_t(self)*0x10000u,0,stageId,{}};
   io.authored=authored;io.generation=1300u+uint64_t(self)*10u+stage;io.natural=io.blocked=self==count;
   io.before={{io.source.world+0x1000u,io.source.world+0x2000u,io.source.world+0x2100u,io.generation},
      io.source.world+0x220Cu,q.definition,q.previousHealthBits,q.partIndex,q.partCount};
   io.live=io.before;
   const int32_t npc[]={int32_t(key.sceneEpoch),131,1,7,180,280,380,610,0};
   assert(g.npcs.IngestScoped(key,npc,9,g.start,60));++npcAccepted;
   for(unsigned tick=1;tick<=3;++tick)human(g,tick,5u*(tick-1u),50);
   enqueue(g,4);
  }
  for(unsigned phase=0;phase<5;++phase){
   constexpr std::array<unsigned,5> offsets{10,20,30,40,60};
   const auto offset=offsets[phase];
   if(phase==1){
    for(uint8_t self=2;self<=count;++self)enqueue(peers[self-2u],6);
    auto& slow=peers[count-2u];auto& io=slow.io;
    assert(io.done==1&&io.live==io.before&&!io.recorded&&!io.samples&&!io.authority);
    io.live.healthBits=0;io.live.definition=UINT32_MAX;
    assert(io.receipts.Record(io.key,io.source,io.source,authored,io.before,io.live,io.generation,slow.start+15u));++io.recorded;
   }
   if(phase==2){
    peers[count-2u].io.blocked=false;
    for(uint8_t self=2;self<=count;++self)human(peers[self-2u],4,30,30);
   }
   for(uint8_t j=0;j<count-1u;++j){
    const uint8_t self=phase%2u?uint8_t(count-j):uint8_t(j+2u);
    auto& g=peers[self-2u];auto& io=g.io;const bool slow=self==count;
    io.now=g.start+offset;
    const unsigned done=slow?(phase<2?1u:phase==2?5u:6u):(phase==0?4u:6u);
    const auto pinnedHumans=g.humans;const auto pinnedNpcs=g.npcs;
    std::array<unsigned,3> priorDone{},priorAttempts{},priorConvergence{};
    std::array<size_t,3> priorPending{};
    std::array<OriginalUnitPropPartSample,3> priorLive{};
    for(uint8_t k=2;k<=count;++k){
     const auto& other=peers[k-2u];priorDone[k-2u]=other.io.done;priorAttempts[k-2u]=other.io.attempts;
     priorConvergence[k-2u]=other.io.convergences;priorPending[k-2u]=other.objects.Pending();priorLive[k-2u]=other.io.live;
    }
    const bool waits=done<g.sent;
    assert(g.apply.Tick(io,g.barrier,io.key,io.source.world,g.humans,g.npcs,g.objects,io.now)==
           (waits?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied));
    assert(!g.objects.Poisoned()&&g.objects.Pending()==g.sent-done&&io.done==done&&io.nr==1&&io.nw==1&&io.nv==1&&io.npc==wantNpc);
    const unsigned partDone=done>=3?1u:0u,ordinaryDone=done-partDone;
    assert(io.objectWrites==ordinaryDone&&io.objectVerified==ordinaryDone&&io.resolved==ordinaryDone&&
           io.convergences==(slow?partDone:0u)&&io.partWrites==(slow?0u:partDone)&&
           io.samples==(slow?2u:3u)*partDone&&io.authority==(slow?2u:4u)*partDone);
    auto expected=io.before;if(partDone||(slow&&phase>=1)){expected.healthBits=0;expected.definition=UINT32_MAX;}
    assert(io.live==expected&&io.recorded==(slow&&phase>=1?1u:0u));
    for(unsigned i=0;i<5;++i)assert(io.ordinary[i]==(i<ordinaryDone?IO::Value(i):255u));
    for(uint8_t k=2;k<=count;++k)if(k!=self){
     const auto& other=peers[k-2u];
     assert(other.io.done==priorDone[k-2u]&&other.io.attempts==priorAttempts[k-2u]&&
            other.io.convergences==priorConvergence[k-2u]&&other.io.live==priorLive[k-2u]&&
            other.objects.Pending()==priorPending[k-2u]);++crossChecks;
    }
    assert(g.humans.SameAcceptedFrame(pinnedHumans,io.now)&&g.npcs.SameAcceptedFrame(pinnedNpcs,io.now)&&!g.barrier.OriginalGuestEngineApplied());
    const unsigned tick=phase<2?3u:4u;
    for(uint8_t id=1;id<=count;++id){
     OriginalHostAvatar row{};assert(g.humans.ReadRemote(id,io.now,row)==(id!=self));
     if(id!=self){const OriginalHostAvatar want{id,100*id+int32_t(tick),-200*id,300*id,500*id+int32_t(tick),0};assert(row==want);}
    }
    ++polls;if(waits)++waiting;if(slow&&phase<2)++blockedPolls;
    if((slow&&phase==3)||(!slow&&phase==1))++complete;
    if(phase==4){
     assert(g.humans.Fresh(io.now)&&!g.humans.Fresh(io.now+1u)&&g.npcs.Fresh(io.now)&&!g.npcs.Fresh(io.now+1u));
     assert(io.attempts==5u+(slow?2u:0u));
     ++quiet;recorded+=io.recorded;npcWrites+=io.nw;partWrites+=io.partWrites;convergences+=io.convergences;
     attempts+=io.attempts;objectWrites+=io.objectWrites;objectVerified+=io.objectVerified;samples+=io.samples;authority+=io.authority;
    }
   }
  }
 }
 assert(cases==6&&guests==12&&hostCaptures==6&&humanAccepted==48&&npcAccepted==12&&accepted==72&&
        polls==60&&waiting==18&&blockedPolls==12&&complete==12&&quiet==12&&crossChecks==80&&recorded==6&&
        npcWrites==12&&partWrites==6&&convergences==6&&attempts==72&&objectWrites==60&&objectVerified==60&&samples==30&&authority==36);
 std::cout<<"ORIGINAL_CANONICAL_PART_RECEIPT_BEHIND_OBJECT_PASS cases="<<cases<<" guests="<<guests
          <<" hostCaptures="<<hostCaptures<<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted
          <<" accepted="<<accepted<<" polls="<<polls<<" waiting="<<waiting<<" blockedPolls="<<blockedPolls
          <<" complete="<<complete<<" quiet="<<quiet<<" crossChecks="<<crossChecks<<" recorded="<<recorded
          <<" npcWrites="<<npcWrites<<" partWrites="<<partWrites<<" convergences="<<convergences<<" attempts="<<attempts
          <<" objectWrites="<<objectWrites<<" objectVerified="<<objectVerified<<" samples="<<samples<<" authority="<<authority
          <<" synthetic callbacks only\n";
}
} // namespace bo_story
