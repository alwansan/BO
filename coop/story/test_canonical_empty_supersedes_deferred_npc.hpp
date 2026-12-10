// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include "test_canonical_guest_arrival_cadence.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCanonicalEmptySupersedesDeferredNpc(){
 using namespace blackcoop;
 // Detached positive ordinary source fixture. No real actor or engine IO.
 struct IO {
  uint64_t scene=0;
  std::array<OriginalNpcValue,32> rows{};
  const std::array<OriginalNpcValue,2> targets{{{7,0,110,220,330,800},{31,0,310,320,330,900}}};
  const std::array<uint8_t,6> events{{1,2,3,0,2,3}};
  std::array<uint8_t,2> states{};
  std::array<char,8> order{};
  std::array<uint8_t,4> slots{};
  unsigned attempts=0,deferred=0,resolved=0,npcWrites=0,npcVerified=0,
           objectResolved=0,objectWrites=0,objectVerified=0,used=0;
  uint64_t OriginalScene()const{return scene;}
  uint32_t NpcActor(uint8_t slot)const{return 0x910000u+uint32_t(slot)*0x100u;}
  uint32_t ObjectActor(unsigned i)const{return 0x920000u+i*0x100u;}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(attempts<slots.size());slots[attempts++]=slot;
   if(slot==18){++deferred;return false;}
   assert(slot==7||slot==31);actor=NpcActor(slot);gen=181u+slot;++resolved;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return (slot==7||slot==31)&&actor==NpcActor(slot)&&gen==181u+slot;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
   assert(npcWrites<targets.size()&&npcVerified==npcWrites&&value==targets[npcWrites]&&
          actor==NpcActor(value.slot)&&used<order.size());
   assert(objectWrites==(npcWrites?5u:0u));
   rows[value.slot]=value;++npcWrites;order[used++]='N';return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
   assert(npcVerified<targets.size()&&npcWrites==npcVerified+1&&value==targets[npcVerified]&&
          actor==NpcActor(value.slot)&&rows[value.slot]==value);
   ++npcVerified;return true;
  }
  bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(objectResolved<events.size()&&objectResolved==objectWrites&&objectVerified==objectWrites&&
          kind==3&&key==5401u+objectResolved%2u&&npcVerified==(objectResolved==5?2u:1u));
   const unsigned i=objectResolved%2u;actor=ObjectActor(i);gen=191u+i;++objectResolved;return true;
  }
  bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t gen)const{
   return kind==3&&(key==5401u||key==5402u)&&actor==ObjectActor(unsigned(key-5401u))&&gen==191u+key-5401u;
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(objectWrites<events.size()&&objectResolved==objectWrites+1&&objectVerified==objectWrites&&
          actor==ObjectActor(objectWrites%2u)&&kind==3&&value==events[objectWrites]&&used<order.size());
   states[objectWrites%2u]=value;++objectWrites;order[used++]='O';return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(objectVerified<events.size()&&objectWrites==objectVerified+1&&
          actor==ObjectActor(objectVerified%2u)&&kind==3&&value==events[objectVerified]&&states[objectVerified%2u]==value);
   ++objectVerified;return true;
  }
 };
 unsigned cases=0,guests=0,humanAccepted=0,npcAccepted=0,polls=0,waiting=0,
          attempts=0,deferred=0,resolved=0,npcWrites=0,npcVerified=0,
          objectResolved=0,objectWrites=0,objectVerified=0,quiet=0,boundary=0,remoteRows=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;
  for(uint8_t self=2;self<=count;++self){
   OriginalGuestLaunchMatchKey key{};
   key.originalEpisode=410u+stage;key.sceneEpoch=3000u+stage;key.rosterRevision=57;
   key.tokenLo=3010u+stage;key.stage=uint8_t(stage+1u);key.selfSlot=self;key.participants=uint8_t((1u<<count)-1u);
   OriginalGuestHostWorldInbox players;OriginalGuestHostNpcInbox npcs;OriginalGuestHostObjectInbox objects;
   OriginalGuestCanonicalSourceBarrier barrier;OriginalGuestCanonicalApplyFrame frame;IO io;
   io.scene=2000u+10u*stage+self;
   const uint64_t start=100000u+1000u*stage+100u*self,deadline=start+50u;
   const int32_t first[]={int32_t(key.sceneEpoch),11,1,7,110,220,330,800,0};
   assert(npcs.IngestScoped(key,first,9,start,50));++npcAccepted;
   for(unsigned i=0;i<3;++i){
    std::array<int32_t,28> words{};
    words[0]=int32_t(key.sceneEpoch);words[1]=int32_t(701u+i);words[2]=self;words[3]=count;
    size_t n=4;
    for(uint8_t id=1;id<=count;++id){
     const int32_t row[]={id,100*id,-200*id,300*id,500*id,0};
     for(auto value:row)words[n++]=value;
    }
    const auto at=start+5u*i;
    assert(players.IngestScoped(key,words.data(),n,at,50));++humanAccepted;
    assert(barrier.Observe(key,io.scene,players,npcs,at)==(i==2));
   }
   const auto pinnedPlayers=players;
   unsigned seq=0;
   auto enqueue=[&](unsigned n){
    while(n--){
     assert(seq<io.events.size());
     const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),int32_t(key.tokenHi),
       int32_t(key.tokenLo),int32_t(seq+1u),int32_t(9700u+seq),0,int32_t(5401u+seq%2u),3,int32_t(io.events[seq])};
     const auto pending=objects.Pending();
     assert(objects.CanAcceptPolledEvent()&&objects.Ingest(event,10,key)&&objects.Pending()==pending+1u);++seq;
    }
   };
   constexpr std::array<unsigned,5> offsets{10,15,20,30,50},done{1,1,5,6,6},
      wantAttempts{1,3,3,4,4},wantResolved{1,2,2,3,3},wantNpc{1,1,1,2,2};
   constexpr std::array<std::array<uint8_t,2>,5> wantStates{{{1,0},{1,0},{2,0},{2,3},{2,3}}};
   constexpr std::array<char,8> wantOrder{'N','O','O','O','O','O','N','O'};
   constexpr std::array<uint8_t,4> wantSlots{7,7,18,31};
   for(unsigned step=0;step<5;++step){
    const auto at=start+offsets[step];
    if(step==0)enqueue(1);
    if(step==1){
     const int32_t next[]={int32_t(key.sceneEpoch),12,2,7,111,221,331,700,0,18,180,280,380,600,0};
     assert(npcs.IngestScoped(key,next,15,at,35));++npcAccepted;enqueue(2);
     assert(barrier.Observe(key,io.scene,players,npcs,at));
    }
    if(step==2){
     const int32_t empty[]={int32_t(key.sceneEpoch),13,0};
     assert(npcs.IngestScoped(key,empty,3,at,30));++npcAccepted;enqueue(3);
     assert(barrier.Observe(key,io.scene,players,npcs,at));
    }
    if(step==3){
     const int32_t next[]={int32_t(key.sceneEpoch),14,1,31,310,320,330,900,0};
     assert(npcs.IngestScoped(key,next,9,at,20));++npcAccepted;
     assert(barrier.Observe(key,io.scene,players,npcs,at));
    }
    const auto pinnedNpcs=npcs;
    assert(players.Tick()==703&&npcs.Tick()==(step==4?14u:11u+step)&&
           players.SameAcceptedFrame(pinnedPlayers,at)&&players.Fresh(start+60)&&!players.Fresh(start+61)&&
           npcs.Fresh(deadline)&&!npcs.Fresh(deadline+1)&&barrier.MatchesForApplication(key,io.scene,players,npcs,at));
    const auto status=frame.Tick(io,barrier,key,io.scene,players,npcs,objects,at);
    assert(status==((step==1||step==2)?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
           !objects.Poisoned()&&objects.Pending()==seq-done[step]&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
           io.attempts==wantAttempts[step]&&io.deferred==(step?1u:0u)&&io.resolved==wantResolved[step]&&
           io.npcWrites==wantNpc[step]&&io.npcVerified==wantNpc[step]&&io.objectResolved==done[step]&&
           io.objectWrites==done[step]&&io.objectVerified==done[step]&&io.used==wantNpc[step]+done[step]&&io.states==wantStates[step]);
    for(unsigned i=0;i<io.used;++i)assert(io.order[i]==wantOrder[i]);
    for(unsigned i=0;i<io.attempts;++i)assert(io.slots[i]==wantSlots[i]);
    for(uint8_t slot=0;slot<32;++slot){
     OriginalNpcValue row{},local{},source{};
     if(slot==7)local=io.targets[0];
     if(slot==31&&step>=3)local=io.targets[1];
     const bool present=step==0?slot==7:step==1?(slot==7||slot==18):step==2?false:slot==31;
     if(step==0&&slot==7)source=io.targets[0];
     if(step==1&&slot==7)source={7,0,111,221,331,700};
     if(step==1&&slot==18)source={18,0,180,280,380,600};
     if(step>=3&&slot==31)source=io.targets[1];
     assert(io.rows[slot]==local&&npcs.Read(slot,at,row)==present);
     if(present)assert(row==source);
    }
    for(uint8_t id=1;id<=count;++id){
     OriginalHostAvatar row{};
     assert(players.ReadRemote(id,at,row)==(id!=self));
     if(id!=self){const OriginalHostAvatar want{id,100*id,-200*id,300*id,500*id,0};assert(row==want);++remoteRows;}
    }
    ++polls;if(step==1||step==2)++waiting;
    if(step==4){assert(at==deadline&&!objects.Pending());++quiet;++boundary;}
   }
   assert(seq==6&&io.order==wantOrder&&io.slots==wantSlots&&!barrier.OriginalGuestEngineApplied());
   ++guests;attempts+=io.attempts;deferred+=io.deferred;resolved+=io.resolved;npcWrites+=io.npcWrites;
   npcVerified+=io.npcVerified;objectResolved+=io.objectResolved;objectWrites+=io.objectWrites;objectVerified+=io.objectVerified;
  }
 }
 assert(cases==6&&guests==12&&humanAccepted==36&&npcAccepted==48&&polls==60&&waiting==24&&
        attempts==48&&deferred==12&&resolved==36&&npcWrites==24&&npcVerified==24&&objectResolved==72&&
        objectWrites==72&&objectVerified==72&&quiet==12&&boundary==12&&remoteRows==140);
 std::cout<<"ORIGINAL_CANONICAL_EMPTY_SUPERSEDES_DEFERRED_NPC_PASS cases="<<cases<<" guests="<<guests
          <<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted<<" polls="<<polls<<" waiting="<<waiting
          <<" npcAttempts="<<attempts<<" npcDeferred="<<deferred<<" npcResolved="<<resolved<<" npcWrites="<<npcWrites
          <<" npcVerified="<<npcVerified<<" objectResolved="<<objectResolved<<" objectWrites="<<objectWrites
          <<" objectVerified="<<objectVerified<<" quiet="<<quiet<<" boundary="<<boundary<<" remoteRows="<<remoteRows<<" synthetic callbacks only\n";
 TestCanonicalGuestArrivalCadence();
}
} // namespace bo_story
