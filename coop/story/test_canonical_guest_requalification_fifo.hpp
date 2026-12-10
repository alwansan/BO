// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include "test_canonical_guest_npc_requalification_fifo.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCanonicalGuestRequalificationFifo(){
 using namespace blackcoop;
 // Detached sources, local clocks and actors; never original engine IO.
 struct IO {
  uint8_t self=0;
  uint64_t scene=0;
  const OriginalNpcValue target{7,0,110,220,330,800};
  OriginalNpcValue row{};
  const std::array<uint8_t,8> values{{1,1,2,2,3,3,0,0}};
  std::array<uint8_t,2> states{};
  std::array<unsigned,2> writes{};
  std::array<char,9> order{};
  unsigned nr=0,nw=0,nv=0,orr=0,ow=0,ov=0,used=0;
  uint64_t OriginalScene()const{return scene;}
  uint32_t NpcActor()const{return 0xA10000u+uint32_t(self)*0x10000u;}
  uint32_t ObjectActor(unsigned i)const{return 0xA60000u+uint32_t(self)*0x10000u+i*0x100u;}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(slot==7&&!nr&&!nw&&!nv&&!used);actor=NpcActor();gen=400u+self;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return slot==7&&actor==NpcActor()&&gen==400u+self;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
   assert(nr==1&&!nw&&!nv&&!used&&actor==NpcActor()&&value==target);
   row=value;++nw;order[used++]='N';return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
   assert(nw==1&&!nv&&actor==NpcActor()&&value==target&&row==value);++nv;return true;
  }
  bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(nv==1&&orr==ow&&ov==ow&&ow<values.size()&&kind==3&&key==5601u+ow%2u);
   const unsigned i=ow%2u;actor=ObjectActor(i);gen=500u+uint64_t(self)*2u+i;++orr;return true;
  }
  bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t gen)const{
   return kind==3&&(key==5601u||key==5602u)&&actor==ObjectActor(unsigned(key-5601u))&&gen==500u+uint64_t(self)*2u+key-5601u;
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
  OriginalNpcValue row{};
  std::array<uint8_t,2> states{};
  std::array<unsigned,2> writes{};
  std::array<char,9> order{};
  unsigned nr=0,nw=0,nv=0,orr=0,ow=0,ov=0,used=0,worldTick=0,npcTick=0;
  size_t pending=0;
  bool operator==(const Witness&)const=default;
 };
 auto witness=[](const Guest& g){
  const auto& io=g.io;
  return Witness{io.row,io.states,io.writes,io.order,io.nr,io.nw,io.nv,io.orr,io.ow,io.ov,io.used,
                 g.players.Tick(),g.npcs.Tick(),g.objects.Pending()};
 };
 unsigned cases=0,guests=0,humanAccepted=0,npcAccepted=0,accepted=0,polls=0,waiting=0,rejected=0,recovered=0,
          independentComplete=0,npcResolved=0,npcWrites=0,npcVerified=0,objectResolved=0,objectWrites=0,
          objectVerified=0,quiet=0,crossChecks=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;const unsigned active=count-1u;std::array<Guest,3> peers{};
  auto publish=[&](Guest& g,unsigned i,uint64_t at,uint32_t budget){
   std::array<int32_t,28> words{};
   words[0]=int32_t(g.key.sceneEpoch);words[1]=int32_t(901u+i);words[2]=g.key.selfSlot;words[3]=count;
   size_t n=4;
   for(uint8_t id=1;id<=count;++id){
    const int32_t row[]={id,100*id+int32_t(i),-200*id,300*id,500*id+int32_t(i),0};
    for(auto value:row)words[n++]=value;
   }
   assert(g.players.IngestScoped(g.key,words.data(),n,at,budget));++humanAccepted;
  };
  auto enqueue=[&](Guest& g,unsigned end){
   while(g.seq<end){
    assert(g.seq<g.io.values.size());
    const int32_t event[]={int32_t(g.key.sceneEpoch),int32_t(g.key.rosterRevision),int32_t(g.key.tokenHi),
      int32_t(g.key.tokenLo),int32_t(g.seq+1u),int32_t(9900u+g.seq),0,int32_t(5601u+g.seq%2u),3,int32_t(g.io.values[g.seq])};
    const auto pending=g.objects.Pending();
    assert(g.objects.CanAcceptPolledEvent()&&g.objects.Ingest(event,10,g.key)&&g.objects.Pending()==pending+1u);
    ++g.seq;++accepted;
   }
  };
  for(unsigned p=0;p<active;++p){
   auto& g=peers[p];const auto self=uint8_t(p+2u);
   g.key.originalEpisode=430u+stage;g.key.sceneEpoch=3200u+stage;g.key.rosterRevision=59;
   g.key.tokenLo=3210u+stage;g.key.stage=uint8_t(stage+1u);g.key.selfSlot=self;
   g.key.participants=uint8_t((1u<<count)-1u);g.io.self=self;
   g.io.scene=2200u+10u*stage+self;g.start=120000u+1000u*stage+100u*self;
   const int32_t fixed[]={int32_t(g.key.sceneEpoch),31,1,7,110,220,330,800,0};
   assert(g.npcs.IngestScoped(g.key,fixed,9,g.start,50));++npcAccepted;
   for(unsigned i=0;i<3;++i){
    const auto at=g.start+5u*i;publish(g,i,at,p?50u:5u);
    assert(g.barrier.Observe(g.key,g.io.scene,g.players,g.npcs,at)==(i==2));
   }
   enqueue(g,6);++guests;
  }
  auto poll=[&](unsigned p,unsigned offset,unsigned done,OriginalCanonicalApplyStatus status){
   auto& g=peers[p];auto& io=g.io;const auto at=g.start+offset;
   std::array<Witness,3> before{};
   for(unsigned q=0;q<active;++q)before[q]=witness(peers[q]);
   const auto pinnedNpcs=g.npcs;
   assert(g.npcs.Tick()==31&&g.npcs.Fresh(g.start+50u)&&!g.npcs.Fresh(g.start+51u)&&
          g.barrier.MatchesForApplication(g.key,io.scene,g.players,g.npcs,at)==(status!=OriginalCanonicalApplyStatus::Rejected));
   assert(g.frame.Tick(io,g.barrier,g.key,io.scene,g.players,g.npcs,g.objects,at)==status&&
          !g.objects.Poisoned()&&g.objects.Pending()==g.seq-done&&g.npcs.SameAcceptedFrame(pinnedNpcs,at));
   assert(io.nr==1&&io.nw==1&&io.nv==1&&io.row==io.target&&io.orr==done&&io.ow==done&&io.ov==done&&io.used==1u+done);
   const auto want=uint8_t(done==8?0u:done/2u);
   assert(io.states[0]==want&&io.states[1]==want&&io.writes[0]==done/2u&&io.writes[1]==done/2u&&io.order[0]=='N');
   for(unsigned i=1;i<io.used;++i)assert(io.order[i]=='O');
   for(uint8_t slot=0;slot<32;++slot){
    OriginalNpcValue row{};assert(g.npcs.Read(slot,at,row)==(slot==7));
    if(slot==7)assert(row==io.target);
   }
   const auto shift=int32_t(g.players.Tick()-901u);
   for(uint8_t id=1;id<=count;++id){
    OriginalHostAvatar row{};const bool remote=g.players.Fresh(at)&&id!=g.key.selfSlot;
    assert(g.players.ReadRemote(id,at,row)==remote);
    if(remote){const OriginalHostAvatar wantRow{id,100*id+shift,-200*id,300*id,500*id+shift,0};assert(row==wantRow);}
   }
   for(unsigned q=0;q<active;++q)if(q!=p){assert(witness(peers[q])==before[q]);++crossChecks;}
   if(status==OriginalCanonicalApplyStatus::Rejected||offset==50)assert(witness(g)==before[p]);
   ++polls;
   if(status==OriginalCanonicalApplyStatus::Waiting)++waiting;
   if(status==OriginalCanonicalApplyStatus::Rejected)++rejected;
  };
  for(unsigned p=0;p<active;++p)poll(p,10,4,OriginalCanonicalApplyStatus::Waiting);
  for(unsigned p=0;p<active;++p)enqueue(peers[p],8);
  // Let the short-lived guest's source expire without changing the NPC source.
  auto& delayed=peers[0];
  assert(delayed.players.Fresh(delayed.start+15u)&&!delayed.players.Fresh(delayed.start+16u));
  assert(!delayed.barrier.Observe(delayed.key,delayed.io.scene,delayed.players,delayed.npcs,delayed.start+20u));
  poll(0,20,4,OriginalCanonicalApplyStatus::Rejected);
  for(unsigned p=1;p<active;++p){
   auto& g=peers[p];assert(g.players.Fresh(g.start+60u)&&!g.players.Fresh(g.start+61u));
   poll(p,20,8,OriginalCanonicalApplyStatus::Applied);++independentComplete;
  }
  // Fresh but distinct human frames must rebuild the delayed guest's quorum.
  for(unsigned i=0;i<3;++i){
   const unsigned offset=25u+5u*i;const auto at=delayed.start+offset;
   publish(delayed,3u+i,at,50u);
   assert(delayed.barrier.Observe(delayed.key,delayed.io.scene,delayed.players,delayed.npcs,at)==(i==2));
   poll(0,offset,i==2?8u:4u,i==2?OriginalCanonicalApplyStatus::Applied:OriginalCanonicalApplyStatus::Rejected);
  }
  assert(delayed.players.Fresh(delayed.start+85u)&&!delayed.players.Fresh(delayed.start+86u));++recovered;
  for(unsigned p=0;p<active;++p){
   auto& g=peers[p];poll(p,50,8,OriginalCanonicalApplyStatus::Applied);++quiet;
   assert(g.seq==8&&!g.objects.Pending()&&!g.barrier.OriginalGuestEngineApplied()&&g.io.row==delayed.io.row&&g.io.states==delayed.io.states);
   npcResolved+=g.io.nr;npcWrites+=g.io.nw;npcVerified+=g.io.nv;
   objectResolved+=g.io.orr;objectWrites+=g.io.ow;objectVerified+=g.io.ov;
  }
 }
 assert(cases==6&&guests==12&&humanAccepted==54&&npcAccepted==12&&accepted==96&&polls==54&&waiting==12&&
        rejected==18&&recovered==6&&independentComplete==6&&npcResolved==12&&npcWrites==12&&npcVerified==12&&
        objectResolved==96&&objectWrites==96&&objectVerified==96&&quiet==12&&crossChecks==66);
 std::cout<<"ORIGINAL_CANONICAL_GUEST_REQUALIFICATION_FIFO_PASS cases="<<cases<<" guests="<<guests
          <<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted<<" accepted="<<accepted
          <<" polls="<<polls<<" waiting="<<waiting<<" rejected="<<rejected<<" recovered="<<recovered
          <<" independentComplete="<<independentComplete<<" npcResolved="<<npcResolved<<" npcWrites="<<npcWrites
          <<" npcVerified="<<npcVerified<<" objectResolved="<<objectResolved<<" objectWrites="<<objectWrites
          <<" objectVerified="<<objectVerified<<" quiet="<<quiet<<" crossChecks="<<crossChecks<<" synthetic callbacks only\n";
 TestCanonicalGuestNpcRequalificationFifo();
}
} // namespace bo_story
