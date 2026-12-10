// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCanonicalGuestNpcRequalificationFifo(){
 using namespace blackcoop;
 // Independent synthetic guest clocks, signed scopes and local actors.
 struct IO {
  uint8_t self=0;uint64_t scene=0;
  const std::array<OriginalNpcValue,3> targets{{{7,0,110,220,330,800},{7,0,114,224,334,600},{18,0,418,428,438,900}}};
  const std::array<uint8_t,8> values{{1,1,2,2,3,3,0,0}};
  std::array<OriginalNpcValue,32> rows{};
  std::array<unsigned,32> npcBySlot{};
  std::array<uint8_t,2> states{};
  std::array<unsigned,2> writes{};
  std::array<char,11> order{};
  unsigned nr=0,nw=0,nv=0,orr=0,ow=0,ov=0,used=0;
  uint64_t OriginalScene()const{return scene;}
  uint32_t NpcActor(uint8_t slot)const{return 0xB10000u+uint32_t(self)*0x10000u+uint32_t(slot)*0x100u;}
  uint32_t ObjectActor(unsigned i)const{return 0xB60000u+uint32_t(self)*0x10000u+i*0x100u;}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(nr<targets.size()&&slot==targets[nr].slot&&(nr?(nw==1&&nv==1&&ow==4):(nw==0&&nv==0&&ow==0)));
   actor=NpcActor(slot);gen=600u+uint64_t(self)*32u+slot;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return (slot==7||slot==18)&&actor==NpcActor(slot)&&gen==600u+uint64_t(self)*32u+slot;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
   assert(nw<targets.size()&&nr==(nw?3u:1u)&&nv==nw&&actor==NpcActor(value.slot)&&value==targets[nw]&&used<order.size());
   assert(ow==(nw?4u:0u));
   rows[value.slot]=value;++npcBySlot[value.slot];++nw;order[used++]='N';return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
   assert(nv<targets.size()&&nw==nv+1u&&actor==NpcActor(value.slot)&&value==targets[nv]&&rows[value.slot]==value);
   ++nv;return true;
  }
  bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(nv==(ow<4?1u:3u)&&orr==ow&&ov==ow&&ow<values.size()&&kind==3&&key==5701u+ow%2u);
   const unsigned i=ow%2u;actor=ObjectActor(i);gen=700u+uint64_t(self)*2u+i;++orr;return true;
  }
  bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t gen)const{
   return kind==3&&(key==5701u||key==5702u)&&actor==ObjectActor(unsigned(key-5701u))&&gen==700u+uint64_t(self)*2u+key-5701u;
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(ow<values.size()&&orr==ow+1u&&ov==ow&&kind==3&&value==values[ow]&&actor==ObjectActor(ow%2u)&&used<order.size());
   const unsigned i=ow%2u;states[i]=value;++writes[i];++ow;order[used++]='O';return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(ov<values.size()&&ow==ov+1u&&kind==3&&value==values[ov]&&actor==ObjectActor(ov%2u)&&states[ov%2u]==value);
   ++ov;return true;
  }
 };
 struct Guest {
  OriginalGuestLaunchMatchKey key{};
  OriginalGuestHostWorldInbox players;
  OriginalGuestHostNpcInbox npcs;
  OriginalGuestHostObjectInbox objects;
  OriginalGuestCanonicalSourceBarrier barrier;
  OriginalGuestCanonicalApplyFrame frame;
  IO io;
  uint64_t start=0;unsigned seq=0;
 };
 struct Witness {
  std::array<OriginalNpcValue,32> rows{};
  std::array<unsigned,32> npcBySlot{};
  std::array<uint8_t,2> states{};
  std::array<unsigned,2> writes{};
  std::array<char,11> order{};
  unsigned nr=0,nw=0,nv=0,orr=0,ow=0,ov=0,used=0,worldTick=0,npcTick=0;
  size_t pending=0;
  bool operator==(const Witness&)const=default;
 };
 auto witness=[](const Guest& g){
  const auto& io=g.io;
  return Witness{io.rows,io.npcBySlot,io.states,io.writes,io.order,io.nr,io.nw,io.nv,io.orr,io.ow,io.ov,io.used,
                 g.players.Tick(),g.npcs.Tick(),g.objects.Pending()};
 };
 unsigned cases=0,guests=0,humanAccepted=0,npcAccepted=0,accepted=0,polls=0,waiting=0,rejected=0,recovered=0,
          independentComplete=0,npcResolved=0,npcWrites=0,npcVerified=0,objectResolved=0,objectWrites=0,
          objectVerified=0,quiet=0,crossChecks=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=3;count<=4;++count){
  ++cases;const unsigned active=count-1u;std::array<Guest,3> peers{};
  auto enqueue=[&](Guest& g,unsigned end){
   while(g.seq<end){
    assert(g.seq<g.io.values.size());
    const int32_t event[]={int32_t(g.key.sceneEpoch),int32_t(g.key.rosterRevision),int32_t(g.key.tokenHi),
      int32_t(g.key.tokenLo),int32_t(g.seq+1u),int32_t(10000u+g.seq),0,int32_t(5701u+g.seq%2u),3,int32_t(g.io.values[g.seq])};
    const auto pending=g.objects.Pending();
    assert(g.objects.CanAcceptPolledEvent()&&g.objects.Ingest(event,10,g.key)&&g.objects.Pending()==pending+1u);
    ++g.seq;++accepted;
   }
  };
  auto publishNpc=[&](Guest& g,unsigned tick,unsigned offset){
   const int32_t d=int32_t(tick-40u);
   const int32_t frame[]={int32_t(g.key.sceneEpoch),int32_t(tick),2,
      7,110+d,220+d,330+d,800-50*d,0,18,414+d,424+d,434+d,900,0};
   assert(g.npcs.IngestScoped(g.key,frame,15,g.start+offset,50u-offset));++npcAccepted;
  };
  for(unsigned p=0;p<active;++p){
   auto& g=peers[p];const auto self=uint8_t(p+2u);
   g.key.originalEpisode=440u+stage;g.key.sceneEpoch=3300u+stage;g.key.rosterRevision=60;
   g.key.tokenLo=3310u+stage;g.key.stage=uint8_t(stage+1u);g.key.selfSlot=self;
   g.key.participants=uint8_t((1u<<count)-1u);g.io.self=self;
   g.io.scene=2300u+10u*stage+self;g.start=130000u+1000u*stage+100u*self;
   const int32_t first[]={int32_t(g.key.sceneEpoch),41,1,7,110,220,330,800,0};
   assert(g.npcs.IngestScoped(g.key,first,9,g.start,p?50u:15u));++npcAccepted;
   for(unsigned i=0;i<3;++i){
    std::array<int32_t,28> words{};
    words[0]=int32_t(g.key.sceneEpoch);words[1]=int32_t(1001u+i);words[2]=self;words[3]=count;
    size_t n=4;
    for(uint8_t id=1;id<=count;++id){
     const int32_t row[]={id,100*id+int32_t(i),-200*id,300*id,500*id+int32_t(i),0};
     for(auto value:row)words[n++]=value;
    }
    const auto at=g.start+5u*i;
    assert(g.players.IngestScoped(g.key,words.data(),n,at,50));++humanAccepted;
    assert(g.barrier.Observe(g.key,g.io.scene,g.players,g.npcs,at)==(i==2));
   }
   enqueue(g,6);++guests;
  }
  auto poll=[&](unsigned p,unsigned offset,unsigned done,OriginalCanonicalApplyStatus status){
   auto& g=peers[p];auto& io=g.io;const auto at=g.start+offset;
   std::array<Witness,3> before{};
   for(unsigned q=0;q<active;++q)before[q]=witness(peers[q]);
   const auto pinnedPlayers=g.players;const auto tick=g.npcs.Tick();
   const unsigned npcDone=done==8?3u:1u;
   assert(g.players.Tick()==1003&&g.players.Fresh(g.start+60u)&&!g.players.Fresh(g.start+61u)&&
          g.barrier.MatchesForApplication(g.key,io.scene,g.players,g.npcs,at)==(status!=OriginalCanonicalApplyStatus::Rejected));
   assert(g.frame.Tick(io,g.barrier,g.key,io.scene,g.players,g.npcs,g.objects,at)==status&&
          !g.objects.Poisoned()&&g.objects.Pending()==g.seq-done&&g.players.SameAcceptedFrame(pinnedPlayers,at)&&g.npcs.Tick()==tick);
   assert(io.nr==npcDone&&io.nw==npcDone&&io.nv==npcDone&&io.orr==done&&io.ow==done&&io.ov==done&&io.used==npcDone+done);
   const auto want=uint8_t(done==8?0u:2u);
   assert(io.states[0]==want&&io.states[1]==want&&io.writes[0]==done/2u&&io.writes[1]==done/2u);
   constexpr std::array<char,11> wantOrder{'N','O','O','O','O','N','N','O','O','O','O'};
   for(unsigned i=0;i<io.used;++i)assert(io.order[i]==wantOrder[i]);
   for(uint8_t slot=0;slot<32;++slot){
    OriginalNpcValue row{},local{},source{};
    if(slot==7)local=io.targets[npcDone==3?1u:0u];
    if(slot==18&&npcDone==3)local=io.targets[2];
    const bool present=g.npcs.Fresh(at)&&(slot==7||(tick>41&&slot==18));
    if(present){
     const auto d=int32_t(tick-40u);
     if(tick==41)source=io.targets[0];
     else if(slot==7)source={7,0,110+d,220+d,330+d,800-50*d};
     else source={18,0,414+d,424+d,434+d,900};
    }
    assert(io.rows[slot]==local&&io.npcBySlot[slot]==(slot==7?(npcDone==3?2u:1u):slot==18&&npcDone==3?1u:0u)&&
           g.npcs.Read(slot,at,row)==present);
    if(present)assert(row==source);
   }
   for(uint8_t id=1;id<=count;++id){
    OriginalHostAvatar row{};assert(g.players.ReadRemote(id,at,row)==(id!=g.key.selfSlot));
    if(id!=g.key.selfSlot){const OriginalHostAvatar expectedRow{id,100*id+2,-200*id,300*id,500*id+2,0};assert(row==expectedRow);}
   }
   for(unsigned q=0;q<active;++q)if(q!=p){assert(witness(peers[q])==before[q]);++crossChecks;}
   if(status==OriginalCanonicalApplyStatus::Rejected||offset==50)assert(witness(g)==before[p]);
   ++polls;if(status==OriginalCanonicalApplyStatus::Waiting)++waiting;
   if(status==OriginalCanonicalApplyStatus::Rejected)++rejected;
  };
  for(unsigned p=0;p<active;++p)poll(p,10,4,OriginalCanonicalApplyStatus::Waiting);
  for(unsigned p=0;p<active;++p)enqueue(peers[p],8);
  auto& delayed=peers[0];
  assert(delayed.npcs.Fresh(delayed.start+15u)&&!delayed.npcs.Fresh(delayed.start+16u));
  assert(!delayed.barrier.Observe(delayed.key,delayed.io.scene,delayed.players,delayed.npcs,delayed.start+20u));
  poll(0,20,4,OriginalCanonicalApplyStatus::Rejected);
  for(unsigned p=1;p<active;++p){
   auto& g=peers[p];publishNpc(g,44,20);
   assert(g.barrier.Observe(g.key,g.io.scene,g.players,g.npcs,g.start+20u));
   poll(p,20,8,OriginalCanonicalApplyStatus::Applied);++independentComplete;
  }
  for(unsigned i=0;i<3;++i){
   const unsigned offset=25u+5u*i;publishNpc(delayed,42u+i,offset);
   assert(delayed.barrier.Observe(delayed.key,delayed.io.scene,delayed.players,delayed.npcs,delayed.start+offset)==(i==2));
   poll(0,offset,i==2?8u:4u,i==2?OriginalCanonicalApplyStatus::Applied:OriginalCanonicalApplyStatus::Rejected);
  }
  ++recovered;
  for(unsigned p=0;p<active;++p){
   auto& g=peers[p];assert(g.npcs.Fresh(g.start+50u)&&!g.npcs.Fresh(g.start+51u));
   poll(p,50,8,OriginalCanonicalApplyStatus::Applied);++quiet;
   assert(g.seq==8&&!g.objects.Pending()&&!g.barrier.OriginalGuestEngineApplied()&&g.io.rows==delayed.io.rows&&g.io.states==delayed.io.states);
   npcResolved+=g.io.nr;npcWrites+=g.io.nw;npcVerified+=g.io.nv;
   objectResolved+=g.io.orr;objectWrites+=g.io.ow;objectVerified+=g.io.ov;
  }
 }
 assert(cases==4&&guests==10&&humanAccepted==30&&npcAccepted==28&&accepted==80&&polls==42&&waiting==10&&
        rejected==12&&recovered==4&&independentComplete==6&&npcResolved==30&&npcWrites==30&&npcVerified==30&&
        objectResolved==80&&objectWrites==80&&objectVerified==80&&quiet==10&&crossChecks==66);
 std::cout<<"ORIGINAL_CANONICAL_GUEST_NPC_REQUALIFICATION_FIFO_PASS cases="<<cases<<" guests="<<guests
          <<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted<<" accepted="<<accepted
          <<" polls="<<polls<<" waiting="<<waiting<<" rejected="<<rejected<<" recovered="<<recovered
          <<" independentComplete="<<independentComplete<<" npcResolved="<<npcResolved<<" npcWrites="<<npcWrites
          <<" npcVerified="<<npcVerified<<" objectResolved="<<objectResolved<<" objectWrites="<<objectWrites
          <<" objectVerified="<<objectVerified<<" quiet="<<quiet<<" crossChecks="<<crossChecks<<" synthetic callbacks only\n";
}
} // namespace bo_story
