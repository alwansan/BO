// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCanonicalPartReceiptDuringNpcWait(){
 using namespace blackcoop;
 struct IO {
  OriginalGuestLaunchMatchKey key{};
  OriginalHostPropSourceScope source{};
  OriginalGuestLocalPartReceipts receipts;
  OriginalUnitPropKey authored{};
  OriginalUnitPropPartSample before{},live{};
  std::array<OriginalNpcValue,32> rows{};
  std::array<uint8_t,5> ordinary{};
  bool natural=false;
  uint64_t generation=0,now=0;
  unsigned attempts=0,resolved=0,nw=0,nv=0,done=0,samples=0,authority=0,
           recorded=0,convergences=0,partWrites=0,objectWrites=0,objectVerified=0;
  uint64_t OriginalScene()const{return source.world;}
  uint32_t NpcActor(uint8_t slot)const{return source.world+0x4000u+uint32_t(slot)*0x100u;}
  uint32_t Actor(unsigned i)const{return source.world+0x8000u+i*0x100u;}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   constexpr std::array<uint8_t,6> order{7,18,7,18,7,31};
   assert(attempts<order.size()&&slot==order[attempts]&&!nw&&!nv&&!done);
   ++attempts;if(slot==18)return false;
   actor=NpcActor(slot);gen=generation;++resolved;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return (slot==7||slot==31)&&actor==NpcActor(slot)&&gen==generation;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   const std::array<OriginalNpcValue,2> want{{{7,0,170,270,370,540},{31,0,310,410,510,720}}};
   assert(attempts==6&&resolved==4&&nw<2&&nw==nv&&!done&&v==want[nw]&&actor==NpcActor(v.slot));
   rows[v.slot]=v;++nw;return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nw==nv+1&&actor==NpcActor(v.slot)&&rows[v.slot]==v);++nv;return true;
  }
  bool CurrentOriginalPartEvent(const OriginalGuestLaunchMatchKey& k,const OriginalHostObjectEvent& e){
   OriginalUnitPropKey a{};
   assert(nv==2&&done<=1&&SameOriginalGuestCanonicalScope(k,key)&&
          MatchOriginalHostPartDepletion(e,key,a)&&a==authored&&e.sequence==1&&
          e.partIndex==before.partIndex&&e.partCount==before.partCount&&
          e.partDefinition==before.definition&&e.previousHealthBits==before.healthBits);
   ++authority;return true;
  }
  bool SampleOriginalPart(const OriginalUnitPropKey& a,uint8_t index,OriginalUnitPropPartSample& out){
   assert(nv==2&&done<=1&&a==authored&&index==before.partIndex);++samples;out=live;return true;
  }
  bool DepleteOriginalPart(const OriginalUnitPropKey& a,const OriginalUnitPropPartSample& b){
   assert(nv==2&&!done&&!natural&&!recorded&&a==authored&&b==before&&b==live);
   live.healthBits=0;live.definition=UINT32_MAX;
   assert(IsOriginalPartDepletion(before,live));++partWrites;++done;return true;
  }
  bool ConfirmNaturallyDepletedPart(const OriginalGuestLaunchMatchKey& k,
      const OriginalHostObjectEvent& e,const OriginalUnitPropKey& a,const OriginalUnitPropPartSample& v){
   assert(nv==2&&!done&&natural&&recorded==1&&a==authored&&v==live&&IsOriginalPartDepletion(before,v));
   assert(receipts.Consume(k,source.world,source.boundaries,generation,now,e,a,v));
   ++convergences;++done;return true;
  }
  bool ResolveOriginalObject(uint64_t k,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(nv==2&&done>=1&&done<6&&objectWrites==objectVerified&&k==9800u+done&&kind==3);
   actor=Actor(done-1u);gen=generation;return true;
  }
  bool StillOwnsOriginalObject(uint64_t k,uint8_t kind,uint32_t actor,uint64_t gen)const{
   return k>=9801u&&k<=9805u&&kind==3&&actor==Actor(unsigned(k-9801u))&&gen==generation;
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t v){
   assert(done>=1&&done<6&&actor==Actor(done-1u)&&kind==3&&v==done%4u&&objectWrites==objectVerified);
   ordinary[done-1u]=v;++objectWrites;return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t v){
   assert(done>=1&&done<6&&actor==Actor(done-1u)&&kind==3&&v==done%4u&&ordinary[done-1u]==v&&objectWrites==objectVerified+1);
   ++objectVerified;++done;return true;
  }
 };
 unsigned cases=0,guests=0,hostCaptures=0,humanAccepted=0,npcAccepted=0,accepted=0,polls=0,
          waiting=0,deferred=0,complete=0,quiet=0,recorded=0,npcAttempts=0,npcResolved=0,npcWrites=0,
          partWrites=0,convergences=0,objectWrites=0,objectVerified=0,samples=0,authority=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;
  const uint8_t stageId=uint8_t(stage+1u);
  const OriginalUnitPropKey authored{0,stageId,8,30,17};
  const OriginalHostPropSourceScope host{650u+stage,0x100000u,0,stageId,{}};
  const OriginalUnitPropPartSample hostBefore{{0x200000u,0x210000u,0x220000u,11u},0x23000Cu,43u,0x40000000u,1,2};
  auto hostAfter=hostBefore;hostAfter.healthBits=0;hostAfter.definition=UINT32_MAX;
  OriginalHostPartDepletionPayload q{};
  assert(BuildOriginalHostPartDepletionPayload(host,host,authored,hostBefore,hostAfter,11u,q));++hostCaptures;
  for(uint8_t self=2;self<=count;++self){
   ++guests;
   OriginalGuestLaunchMatchKey key{};
   key.originalEpisode=660u+stage;key.sceneEpoch=4300u+stage;key.rosterRevision=111;
   key.tokenLo=4320u+stage;key.stage=stageId;key.selfSlot=self;key.participants=uint8_t((1u<<count)-1u);
   const uint64_t start=210000u+1000u*stage+100u*count+self;
   IO io;io.key=key;io.source={key.originalEpisode,0x400000u+uint32_t(self)*0x10000u,0,stageId,{}};
   io.authored=authored;io.generation=1200u+uint64_t(self)*10u+stage;io.natural=self==count;
   io.before={{io.source.world+0x1000u,io.source.world+0x2000u,io.source.world+0x2100u,io.generation},
      io.source.world+0x220Cu,q.definition,q.previousHealthBits,q.partIndex,q.partCount};
   io.live=io.before;
   OriginalGuestHostWorldInbox humans;OriginalGuestHostNpcInbox npcs;OriginalGuestHostObjectInbox objects;
   OriginalGuestCanonicalSourceBarrier barrier;OriginalGuestCanonicalApplyFrame apply;
   const int32_t first[]={int32_t(key.sceneEpoch),121,2,7,160,260,360,640,0,18,180,280,380,740,0};
   assert(npcs.IngestScoped(key,first,15,start,40));++npcAccepted;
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
   const int32_t part[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),0,int32_t(key.tokenLo),
      1,950,int32_t(q.stableKey>>32),int32_t(uint32_t(q.stableKey)),4,1,
      q.partIndex,q.partCount,int32_t(q.definition),int32_t(q.previousHealthBits)};
   assert(objects.CanAcceptPolledEvent()&&objects.Ingest(part,14,key));++accepted;
   for(unsigned i=1;i<=5;++i){
    const int32_t e[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),0,int32_t(key.tokenLo),
       int32_t(i+1),int32_t(950u+i),0,int32_t(9800u+i),3,int32_t(i%4u)};
    assert(objects.CanAcceptPolledEvent()&&objects.Ingest(e,10,key));++accepted;
   }
   for(unsigned phase=0;phase<5;++phase){
    constexpr std::array<unsigned,5> offsets{10,15,20,30,60};
    const auto offset=offsets[phase];io.now=start+offset;
    // Only after the first NPC wait, independently observe a natural
    // local before/after transition. It must stay unspent until NPC
    // identity preparation succeeds for the newer complete frame.
    if(phase==1&&io.natural){
     assert(io.live==io.before&&!io.done&&!io.recorded);
     io.live.healthBits=0;io.live.definition=UINT32_MAX;
     assert(io.receipts.Record(key,io.source,io.source,authored,io.before,io.live,io.generation,start+12u));
     ++io.recorded;
    }
    if(phase==2){
     const int32_t latest[]={int32_t(key.sceneEpoch),122,2,7,170,270,370,540,0,31,310,410,510,720,0};
     assert(npcs.IngestScoped(key,latest,15,io.now,40));++npcAccepted;
     assert(barrier.Observe(key,io.source.world,humans,npcs,io.now));
    }
    if(phase==3)human(4,30,30);
    const auto pinnedHumans=humans;const auto pinnedNpcs=npcs;
    assert(apply.Tick(io,barrier,key,io.source.world,humans,npcs,objects,io.now)==
           (phase<3?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied));
    const unsigned done=phase<2?0u:phase==2?4u:6u;
    assert(!objects.Poisoned()&&objects.Pending()==6u-done&&io.done==done);
    assert(io.attempts==(phase<2?2u*(phase+1u):6u)&&io.resolved==(phase<2?phase+1u:4u)&&
           io.nw==(phase<2?0u:2u)&&io.nv==io.nw);
    const unsigned partDone=done?1u:0u;
    assert(io.convergences==(io.natural?partDone:0u)&&io.partWrites==(io.natural?0u:partDone)&&
           io.samples==(io.natural?2u:3u)*partDone&&io.authority==(io.natural?2u:4u)*partDone);
    assert(io.objectWrites==(done?done-1u:0u)&&io.objectVerified==io.objectWrites);
    auto expected=io.before;
    if(done||(phase>=1&&io.natural)){expected.healthBits=0;expected.definition=UINT32_MAX;}
    assert(io.live==expected&&io.recorded==(phase>=1&&io.natural?1u:0u));
    for(unsigned i=0;i<5;++i)assert(io.ordinary[i]==(i<io.objectWrites?(i+1u)%4u:0u));
    for(uint8_t slot=0;slot<32;++slot){
     OriginalNpcValue local{};
     if(phase>=2&&slot==7)local={7,0,170,270,370,540};
     if(phase>=2&&slot==31)local={31,0,310,410,510,720};
     assert(io.rows[slot]==local);
    }
    assert(humans.SameAcceptedFrame(pinnedHumans,io.now)&&npcs.SameAcceptedFrame(pinnedNpcs,io.now)&&!barrier.OriginalGuestEngineApplied());
    const unsigned tick=phase<3?3u:4u;
    for(uint8_t id=1;id<=count;++id){
     OriginalHostAvatar row{};assert(humans.ReadRemote(id,io.now,row)==(id!=self));
     if(id!=self){const OriginalHostAvatar want{id,100*id+int32_t(tick),-200*id,300*id,500*id+int32_t(tick),0};assert(row==want);}
    }
    ++polls;if(phase<3)++waiting;if(phase<2)++deferred;if(phase==3)++complete;
    if(phase==4){
     assert(humans.Fresh(io.now)&&!humans.Fresh(io.now+1u)&&npcs.Fresh(io.now)&&!npcs.Fresh(io.now+1u));
     ++quiet;recorded+=io.recorded;npcAttempts+=io.attempts;npcResolved+=io.resolved;npcWrites+=io.nw;
     partWrites+=io.partWrites;convergences+=io.convergences;objectWrites+=io.objectWrites;
     objectVerified+=io.objectVerified;samples+=io.samples;authority+=io.authority;
    }
   }
  }
 }
 assert(cases==6&&guests==12&&hostCaptures==6&&humanAccepted==48&&npcAccepted==24&&accepted==72&&
        polls==60&&waiting==36&&deferred==24&&complete==12&&quiet==12&&recorded==6&&
        npcAttempts==72&&npcResolved==48&&npcWrites==24&&partWrites==6&&convergences==6&&
        objectWrites==60&&objectVerified==60&&samples==30&&authority==36);
 std::cout<<"ORIGINAL_CANONICAL_PART_RECEIPT_DURING_NPC_WAIT_PASS cases="<<cases<<" guests="<<guests
          <<" hostCaptures="<<hostCaptures<<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted
          <<" accepted="<<accepted<<" polls="<<polls<<" waiting="<<waiting<<" deferred="<<deferred
          <<" complete="<<complete<<" quiet="<<quiet<<" recorded="<<recorded<<" npcAttempts="<<npcAttempts
          <<" npcResolved="<<npcResolved<<" npcWrites="<<npcWrites<<" partWrites="<<partWrites
          <<" convergences="<<convergences<<" objectWrites="<<objectWrites<<" objectVerified="<<objectVerified
          <<" samples="<<samples<<" authority="<<authority<<" synthetic callbacks only\n";
}
} // namespace bo_story
