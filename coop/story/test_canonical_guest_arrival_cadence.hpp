// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include "test_canonical_guest_requalification_fifo.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCanonicalGuestArrivalCadence(){
 using namespace blackcoop;
 // All peers are detached, with independent local clocks and identity providers.
 struct IO {
  uint8_t self=0;uint64_t scene=0;bool latest=false;unsigned firstDone=0;
  const std::array<OriginalNpcValue,3> targets{{{7,0,110,220,330,800},{7,0,112,222,332,700},{18,0,410,420,430,900}}};
  const std::array<uint8_t,6> events{{1,1,2,2,3,3}};
  std::array<OriginalNpcValue,32> rows{};
  std::array<unsigned,32> npcBySlot{};
  std::array<uint8_t,2> states{};
  std::array<unsigned,2> objectByKey{};
  std::array<char,9> order{};
  unsigned npcResolved=0,npcApplied=0,npcVerified=0,objectResolved=0,objectApplied=0,objectVerified=0,used=0;
  uint64_t OriginalScene()const{return scene;}
  uint32_t NpcActor(uint8_t slot)const{return 0x930000u+uint32_t(self)*0x10000u+uint32_t(slot)*0x100u;}
  uint32_t ObjectActor(unsigned i)const{return 0x980000u+uint32_t(self)*0x10000u+i*0x100u;}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(npcResolved<targets.size()&&slot==targets[npcResolved].slot&&
          (latest?(npcApplied==1&&npcVerified==1&&npcResolved>=1):(npcResolved==0&&npcApplied==0&&npcVerified==0)));
   actor=NpcActor(slot);gen=201u+uint64_t(self)*32u+slot;++npcResolved;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return (slot==7||(latest&&slot==18))&&actor==NpcActor(slot)&&gen==201u+uint64_t(self)*32u+slot;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
   assert(npcApplied<targets.size()&&npcResolved==(latest?3u:1u)&&npcVerified==npcApplied&&
          value==targets[npcApplied]&&actor==NpcActor(value.slot)&&used<order.size());
   assert(objectApplied==(latest?firstDone:0u));
   rows[value.slot]=value;++npcBySlot[value.slot];++npcApplied;order[used++]='N';return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
   assert(npcVerified<targets.size()&&npcApplied==npcVerified+1u&&value==targets[npcVerified]&&
          actor==NpcActor(value.slot)&&rows[value.slot]==value);
   ++npcVerified;return true;
  }
  bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(objectResolved<events.size()&&objectResolved==objectApplied&&objectVerified==objectApplied&&
          kind==3&&key==5501u+objectResolved%2u&&npcVerified==(latest?3u:1u));
   const unsigned i=objectResolved%2u;actor=ObjectActor(i);gen=301u+uint64_t(self)*2u+i;++objectResolved;return true;
  }
  bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t gen)const{
   return kind==3&&(key==5501u||key==5502u)&&actor==ObjectActor(unsigned(key-5501u))&&
          gen==301u+uint64_t(self)*2u+key-5501u;
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(objectApplied<events.size()&&objectResolved==objectApplied+1u&&objectVerified==objectApplied&&
          actor==ObjectActor(objectApplied%2u)&&kind==3&&value==events[objectApplied]&&used<order.size());
   const unsigned i=objectApplied%2u;states[i]=value;++objectByKey[i];++objectApplied;order[used++]='O';return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(objectVerified<events.size()&&objectApplied==objectVerified+1u&&actor==ObjectActor(objectVerified%2u)&&
          kind==3&&value==events[objectVerified]&&states[objectVerified%2u]==value);
   ++objectVerified;return true;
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
  std::array<unsigned,2> objectByKey{};
  std::array<char,9> order{};
  unsigned npcResolved=0,npcApplied=0,npcVerified=0,objectResolved=0,objectApplied=0,objectVerified=0,used=0;
  size_t pending=0;
  bool operator==(const Witness&)const=default;
 };
 auto witness=[](const Guest& g){
  return Witness{g.io.rows,g.io.npcBySlot,g.io.states,g.io.objectByKey,g.io.order,
                 g.io.npcResolved,g.io.npcApplied,g.io.npcVerified,g.io.objectResolved,g.io.objectApplied,
                 g.io.objectVerified,g.io.used,g.objects.Pending()};
 };
 unsigned cases=0,guests=0,humanAccepted=0,npcAccepted=0,firstAccepted=0,firstApplied=0,accepted=0,polls=0,
          waiting=0,npcResolved=0,npcWrites=0,npcVerified=0,objectResolved=0,objectWrites=0,objectVerified=0,
          quiet=0,boundary=0,npcRows=0,remoteRows=0,crossChecks=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;const unsigned active=count-1u;std::array<Guest,3> peers{};
  auto enqueue=[&](Guest& g,unsigned end){
   while(g.seq<end){
    assert(g.seq<g.io.events.size());
    const int32_t event[]={int32_t(g.key.sceneEpoch),int32_t(g.key.rosterRevision),int32_t(g.key.tokenHi),
      int32_t(g.key.tokenLo),int32_t(g.seq+1u),int32_t(9800u+g.seq),0,int32_t(5501u+g.seq%2u),3,int32_t(g.io.events[g.seq])};
    const auto pending=g.objects.Pending();
    assert(g.objects.CanAcceptPolledEvent()&&g.objects.Ingest(event,10,g.key)&&g.objects.Pending()==pending+1u);
    ++g.seq;++accepted;
   }
  };
  for(unsigned p=0;p<active;++p){
   auto& g=peers[p];const auto self=uint8_t(p+2u);
   g.key.originalEpisode=420u+stage;g.key.sceneEpoch=3100u+stage;g.key.rosterRevision=58;
   g.key.tokenLo=3110u+stage;g.key.stage=uint8_t(stage+1u);g.key.selfSlot=self;
   g.key.participants=uint8_t((1u<<count)-1u);g.io.self=self;
   g.io.scene=2100u+10u*stage+self;g.start=110000u+1000u*stage+100u*self;
   const unsigned initial=2u*(p+1u);g.io.firstDone=initial<4u?initial:4u;
   const int32_t first[]={int32_t(g.key.sceneEpoch),21,1,7,110,220,330,800,0};
   assert(g.npcs.IngestScoped(g.key,first,9,g.start,50));++npcAccepted;
   for(unsigned i=0;i<3;++i){
    std::array<int32_t,28> words{};
    words[0]=int32_t(g.key.sceneEpoch);words[1]=int32_t(801u+i);words[2]=self;words[3]=count;
    size_t n=4;
    for(uint8_t id=1;id<=count;++id){
     const int32_t row[]={id,100*id,-200*id,300*id,500*id,0};
     for(auto value:row)words[n++]=value;
    }
    const auto at=g.start+5u*i;
    assert(g.players.IngestScoped(g.key,words.data(),n,at,50));++humanAccepted;
    assert(g.barrier.Observe(g.key,g.io.scene,g.players,g.npcs,at)==(i==2));
   }
   enqueue(g,initial);firstAccepted+=initial;
   ++guests;
  }
  for(unsigned step=0;step<3;++step){
   if(step==1)for(unsigned p=0;p<active;++p){
    auto& g=peers[p];const auto at=g.start+20u;
    const int32_t second[]={int32_t(g.key.sceneEpoch),22,2,7,112,222,332,700,0,18,410,420,430,900,0};
    assert(g.npcs.IngestScoped(g.key,second,15,at,30));++npcAccepted;
    g.io.latest=true;enqueue(g,6);
    assert(g.barrier.Observe(g.key,g.io.scene,g.players,g.npcs,at));
   }
   for(unsigned turn=0;turn<active;++turn){
    const unsigned p=step==1?active-1u-turn:turn;auto& g=peers[p];auto& io=g.io;
    const uint64_t at=g.start+(step==0?10u:step==1?20u:50u),deadline=g.start+50u;
    std::array<Witness,3> before{};
    for(unsigned q=0;q<active;++q)before[q]=witness(peers[q]);
    const auto pinnedPlayers=g.players;const auto pinnedNpcs=g.npcs;
    assert(g.players.Tick()==803&&g.npcs.Tick()==(step?22u:21u)&&
           g.players.Fresh(g.start+60)&&!g.players.Fresh(g.start+61)&&
           g.npcs.Fresh(deadline)&&!g.npcs.Fresh(deadline+1)&&
           g.barrier.MatchesForApplication(g.key,io.scene,g.players,g.npcs,at));
    const auto result=g.frame.Tick(io,g.barrier,g.key,io.scene,g.players,g.npcs,g.objects,at);
    const unsigned done=step?6u:io.firstDone,npcDone=step?3u:1u;
    const bool backlog=step==0&&g.seq>done;
    assert(result==(backlog?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
           !g.objects.Poisoned()&&g.objects.Pending()==g.seq-done&&
           g.players.SameAcceptedFrame(pinnedPlayers,at)&&g.npcs.SameAcceptedFrame(pinnedNpcs,at)&&
           io.npcResolved==npcDone&&io.npcApplied==npcDone&&io.npcVerified==npcDone&&
           io.objectResolved==done&&io.objectApplied==done&&io.objectVerified==done&&io.used==done+npcDone);
    assert(io.states[0]==done/2u&&io.states[1]==done/2u&&io.objectByKey[0]==done/2u&&io.objectByKey[1]==done/2u);
    assert(io.order[0]=='N');
    for(unsigned i=0;i<io.firstDone;++i)assert(io.order[1u+i]=='O');
    if(step){
     assert(io.order[1u+io.firstDone]=='N'&&io.order[2u+io.firstDone]=='N');
     for(unsigned i=io.firstDone;i<done;++i)assert(io.order[3u+i]=='O');
    }
    for(uint8_t slot=0;slot<32;++slot){
     OriginalNpcValue want{},row{};
     const bool present=slot==7||(step&&slot==18);
     if(slot==7)want=io.targets[step?1u:0u];
     if(step&&slot==18)want=io.targets[2];
     assert(io.rows[slot]==want&&io.npcBySlot[slot]==(slot==7?(step?2u:1u):step&&slot==18?1u:0u)&&
            g.npcs.Read(slot,at,row)==present);
     if(present){assert(row==want);++npcRows;}
    }
    for(uint8_t id=1;id<=count;++id){
     OriginalHostAvatar row{};assert(g.players.ReadRemote(id,at,row)==(id!=g.key.selfSlot));
     if(id!=g.key.selfSlot){const OriginalHostAvatar want{id,100*id,-200*id,300*id,500*id,0};assert(row==want);++remoteRows;}
    }
    for(unsigned q=0;q<active;++q)if(q!=p){assert(witness(peers[q])==before[q]);++crossChecks;}
    if(step==0)firstApplied+=done;
    if(backlog)++waiting;
    if(step==2){assert(at==deadline&&witness(g)==before[p]);++quiet;++boundary;}
    ++polls;
   }
  }
  for(unsigned p=0;p<active;++p){
   const auto& g=peers[p];const auto& io=g.io;
   assert(g.seq==6&&!g.objects.Pending()&&!g.barrier.OriginalGuestEngineApplied()&&
          io.rows==peers[0].io.rows&&io.states==peers[0].io.states);
   npcResolved+=io.npcResolved;npcWrites+=io.npcApplied;npcVerified+=io.npcVerified;
   objectResolved+=io.objectResolved;objectWrites+=io.objectApplied;objectVerified+=io.objectVerified;
  }
 }
 assert(cases==6&&guests==12&&humanAccepted==36&&npcAccepted==24&&firstAccepted==40&&firstApplied==36&&
        accepted==72&&polls==36&&waiting==2&&npcResolved==36&&npcWrites==36&&npcVerified==36&&
        objectResolved==72&&objectWrites==72&&objectVerified==72&&quiet==12&&boundary==12&&npcRows==60&&remoteRows==84&&crossChecks==48);
 std::cout<<"ORIGINAL_CANONICAL_GUEST_ARRIVAL_CADENCE_PASS cases="<<cases<<" guests="<<guests
          <<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted<<" firstAccepted="<<firstAccepted
          <<" firstApplied="<<firstApplied<<" accepted="<<accepted<<" polls="<<polls<<" waiting="<<waiting
          <<" npcResolved="<<npcResolved<<" npcWrites="<<npcWrites<<" npcVerified="<<npcVerified
          <<" objectResolved="<<objectResolved<<" objectWrites="<<objectWrites<<" objectVerified="<<objectVerified
          <<" quiet="<<quiet<<" boundary="<<boundary<<" npcRows="<<npcRows<<" remoteRows="<<remoteRows
          <<" crossChecks="<<crossChecks<<" synthetic callbacks only\n";
 TestCanonicalGuestRequalificationFifo();
}
} // namespace bo_story
