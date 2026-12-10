// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCanonicalSameTickObjectFifo(){
 using namespace blackcoop;
 // Distinct ordered events from a single host simulation tick are normal.
 // The next tick can arrive before the previous tick's FIFO tail is applied.
 struct IO {
  uint8_t self=0;uint64_t scene=0;
  OriginalNpcValue row{};
  const OriginalNpcValue target{7,0,130,240,350,750};
  std::array<uint8_t,10> states{};
  unsigned nr=0,nw=0,nv=0,orr=0,ow=0,ov=0;
  IO(){states.fill(255);}
  uint64_t OriginalScene()const{return scene;}
  uint32_t NpcActor()const{return 0xC10000u+uint32_t(self)*0x10000u;}
  uint32_t Actor(unsigned i)const{return 0xC60000u+uint32_t(self)*0x10000u+i*0x100u;}
  static uint8_t Kind(unsigned i){return uint8_t(1u+i%3u);}
  static uint8_t Value(unsigned i){return Kind(i)==1?1u:uint8_t((i/3u+Kind(i))%4u);}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(slot==7&&!nr&&!nw&&!nv&&!ow);actor=NpcActor();gen=800u+self;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return slot==7&&actor==NpcActor()&&gen==800u+self;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nr==1&&!nw&&!nv&&!ow&&actor==NpcActor()&&v==target);row=v;++nw;return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nw==1&&!nv&&actor==NpcActor()&&row==target&&v==target);++nv;return true;
  }
  bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(nv==1&&orr==ow&&ov==ow&&ow<states.size()&&key==7301u+ow&&kind==Kind(ow));
   actor=Actor(ow);gen=900u+uint64_t(self)*32u+ow;++orr;return true;
  }
  bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t gen)const{
   if(key<7301u||key>=7311u)return false;
   const auto i=unsigned(key-7301u);
   return kind==Kind(i)&&actor==Actor(i)&&gen==900u+uint64_t(self)*32u+i;
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(ow<states.size()&&orr==ow+1u&&ov==ow&&actor==Actor(ow)&&kind==Kind(ow)&&value==Value(ow)&&states[ow]==255);
   states[ow]=value;++ow;return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(ov<states.size()&&ow==ov+1u&&actor==Actor(ov)&&kind==Kind(ov)&&value==Value(ov)&&states[ov]==value);
   ++ov;return true;
  }
 };
 unsigned cases=0,guests=0,humans=0,npcAccepted=0,accepted=0,sameTick=0,nextTick=0,
          polls=0,waiting=0,complete=0,quiet=0,npcWrites=0,objectResolved=0,objectWrites=0,objectVerified=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;
  for(uint8_t self=2;self<=count;++self){
   ++guests;
   OriginalGuestLaunchMatchKey key{};
   key.originalEpisode=460u+stage;key.sceneEpoch=3500u+stage;
   key.rosterRevision=71;key.tokenLo=3520u+stage;
   key.stage=uint8_t(stage+1u);key.selfSlot=self;key.participants=uint8_t((1u<<count)-1u);
   const uint64_t start=150000u+1000u*stage+100u*count+self;
   IO io;io.self=self;io.scene=2500u+100u*stage+10u*count+self;
   OriginalGuestHostWorldInbox players;OriginalGuestHostNpcInbox npcs;OriginalGuestHostObjectInbox objects;
   OriginalGuestCanonicalSourceBarrier barrier;OriginalGuestCanonicalApplyFrame apply;
   const int32_t npc[]={int32_t(key.sceneEpoch),81,1,7,130,240,350,750,0};
   assert(npcs.IngestScoped(key,npc,9,start,60));++npcAccepted;
   auto publishHuman=[&](unsigned i,unsigned offset,unsigned budget){
    std::array<int32_t,28> words{};
    words[0]=int32_t(key.sceneEpoch);words[1]=int32_t(301u+i);words[2]=self;words[3]=count;
    size_t n=4;
    for(uint8_t id=1;id<=count;++id){
     const int32_t values[]={id,100*id+int32_t(i),-200*id,300*id,500*id+int32_t(i),0};
     for(auto v:values)words[n++]=v;
    }
    assert(players.IngestScoped(key,words.data(),n,start+offset,budget));++humans;
    assert(barrier.Observe(key,io.scene,players,npcs,start+offset)==(i>=2));
   };
   for(unsigned i=0;i<3;++i)publishHuman(i,5u*i,50);
   unsigned sent=0;
   auto enqueue=[&](unsigned end){
    while(sent<end){
     const auto tick=sent<7?400:401;
     const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
       int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(sent+1u),tick,
       0,int32_t(7301u+sent),IO::Kind(sent),IO::Value(sent)};
     const auto pending=objects.Pending();
     assert(objects.CanAcceptPolledEvent()&&objects.Ingest(event,10,key)&&objects.Pending()==pending+1u);
     ++sent;++accepted;if(tick==400)++sameTick;else ++nextTick;
    }
   };
   auto poll=[&](unsigned offset,unsigned applied,unsigned humanIndex,OriginalCanonicalApplyStatus status){
    const uint64_t at=start+offset;const auto capturedPlayers=players;const auto capturedNpcs=npcs;
    assert(barrier.MatchesForApplication(key,io.scene,players,npcs,at));
    assert(apply.Tick(io,barrier,key,io.scene,players,npcs,objects,at)==status);
    assert(!objects.Poisoned()&&objects.Pending()==sent-applied&&io.nr==1&&io.nw==1&&io.nv==1&&io.row==io.target);
    assert(io.orr==applied&&io.ow==applied&&io.ov==applied&&
           players.Tick()==301u+humanIndex&&npcs.Tick()==81&&players.SameAcceptedFrame(capturedPlayers,at)&&
           npcs.SameAcceptedFrame(capturedNpcs,at));
    for(unsigned i=0;i<io.states.size();++i)assert(io.states[i]==(i<applied?IO::Value(i):255u));
    for(uint8_t slot=0;slot<32;++slot){
     OriginalNpcValue r{};assert(npcs.Read(slot,at,r)==(slot==7));if(slot==7)assert(r==io.target);
    }
    for(uint8_t id=1;id<=count;++id){
     OriginalHostAvatar r{};assert(players.ReadRemote(id,at,r)==(id!=self));
     if(id!=self){const OriginalHostAvatar want{id,100*id+int32_t(humanIndex),-200*id,300*id,500*id+int32_t(humanIndex),0};assert(r==want);}
    }
    assert(!barrier.OriginalGuestEngineApplied());++polls;
    if(status==OriginalCanonicalApplyStatus::Waiting)++waiting;
   };
   enqueue(6);poll(10,4,2,OriginalCanonicalApplyStatus::Waiting);
   // Sequence seven shares the earlier source tick, including across
   // admission calls; the following three events advance the source tick.
   enqueue(10);publishHuman(3,20,40);
   poll(20,8,3,OriginalCanonicalApplyStatus::Waiting);
   poll(25,10,3,OriginalCanonicalApplyStatus::Applied);++complete;
   assert(players.Fresh(start+60u)&&!players.Fresh(start+61u)&&npcs.Fresh(start+60u)&&!npcs.Fresh(start+61u));
   poll(60,10,3,OriginalCanonicalApplyStatus::Applied);++quiet;
   npcWrites+=io.nw;objectResolved+=io.orr;objectWrites+=io.ow;objectVerified+=io.ov;
  }
 }
 assert(cases==6&&guests==12&&humans==48&&npcAccepted==12&&accepted==120&&sameTick==84&&nextTick==36&&
        polls==48&&waiting==24&&complete==12&&quiet==12&&npcWrites==12&&objectResolved==120&&objectWrites==120&&objectVerified==120);
 std::cout<<"ORIGINAL_CANONICAL_SAME_TICK_OBJECT_FIFO_PASS cases="<<cases<<" guests="<<guests
          <<" humans="<<humans<<" npcAccepted="<<npcAccepted<<" accepted="<<accepted<<" sameTick="<<sameTick
          <<" nextTick="<<nextTick<<" polls="<<polls<<" waiting="<<waiting<<" complete="<<complete
          <<" quiet="<<quiet<<" npcWrites="<<npcWrites<<" objectResolved="<<objectResolved
          <<" objectWrites="<<objectWrites<<" objectVerified="<<objectVerified<<" synthetic callbacks only\n";
}
} // namespace bo_story
