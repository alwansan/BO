// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCanonicalRepeatedObjectIdentity(){
 using namespace blackcoop;
 // The kind-3 states are opaque accepted values, not proven native
 // objective transitions. Two stable local identities, eight ordered
 // events: each event must be confirmed even when a key appears again.
 struct IO {
  uint8_t self=0;uint64_t scene=0;bool blocked=false;
  OriginalNpcValue npc{};
  std::array<uint8_t,2> states{{255,255}};
  std::array<uint8_t,8> history{};
  unsigned nr=0,nw=0,nv=0,attempts=0,resolved=0,writes=0,verified=0;
  static unsigned Index(unsigned i){return std::array<unsigned,8>{0,1,0,0,1,0,1,0}[i];}
  static uint8_t State(unsigned i){return std::array<uint8_t,8>{1,1,2,3,2,0,3,1}[i];}
  uint64_t OriginalScene()const{return scene;}
  uint32_t NpcActor()const{return 0xE10000u+uint32_t(self)*0x10000u;}
  uint32_t Actor(unsigned i)const{return 0xE60000u+uint32_t(self)*0x10000u+i*0x100u;}
  uint64_t Gen(unsigned i)const{return 1100u+uint64_t(self)*32u+i;}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(slot==7&&!nr&&!nw&&!nv&&!writes);
   actor=NpcActor();gen=1000u+self;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return slot==7&&actor==NpcActor()&&gen==1000u+self;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
   const OriginalNpcValue want{7,0,140,250,360,700};
   assert(nr==1&&!nw&&!nv&&!writes&&actor==NpcActor()&&value==want);
   npc=value;++nw;return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
   assert(nw==1&&!nv&&actor==NpcActor()&&npc==value);++nv;return true;
  }
  bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(nv==1&&resolved==writes&&verified==writes&&writes<8&&kind==3&&key==9101u+Index(writes));
   ++attempts;
   const auto i=Index(writes);
   if(blocked&&i==1)return false;
   actor=Actor(i);gen=Gen(i);++resolved;return true;
  }
  bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t gen)const{
   if(key<9101u||key>9102u)return false;
   const auto i=unsigned(key-9101u);
   return kind==3&&actor==Actor(i)&&gen==Gen(i);
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(writes<8&&resolved==writes+1&&verified==writes&&kind==3&&
          actor==Actor(Index(writes))&&value==State(writes));
   // Check the previous confirmed state on that same identity before
   // updating it. Intermediate values cannot be coalesced into an endpoint.
   uint8_t prior=255;
   for(unsigned i=0;i<writes;++i)if(Index(i)==Index(writes))prior=State(i);
   assert(states[Index(writes)]==prior);
   states[Index(writes)]=value;history[writes]=value;++writes;return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(verified<8&&writes==verified+1&&actor==Actor(Index(verified))&&kind==3&&
          states[Index(verified)]==value&&history[verified]==value&&value==State(verified));
   ++verified;return true;
  }
 };
 struct Guest {
  OriginalGuestLaunchMatchKey key{};
  OriginalGuestHostWorldInbox humans;
  OriginalGuestHostNpcInbox npcs;
  OriginalGuestHostObjectInbox objects;
  OriginalGuestCanonicalSourceBarrier barrier;
  OriginalGuestCanonicalApplyFrame apply;
  IO io;
  uint64_t start=0;
  unsigned sent=0;
 };
 unsigned cases=0,guests=0,humanAccepted=0,npcAccepted=0,accepted=0,
          polls=0,waiting=0,complete=0,quiet=0,crossChecks=0,
          npcWrites=0,attempts=0,objectResolved=0,objectWrites=0,objectVerified=0,repeated=0;
 const OriginalNpcValue wantNpc{7,0,140,250,360,700};
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;
  std::array<Guest,3> peers{};
  const auto mask=uint8_t((1u<<count)-1u);
  auto human=[&](Guest& g,unsigned tick,unsigned offset,unsigned budget){
   std::array<int32_t,28> words{};
   words[0]=int32_t(g.key.sceneEpoch);words[1]=int32_t(tick);words[2]=g.key.selfSlot;words[3]=count;
   size_t n=4;
   for(uint8_t id=1;id<=count;++id){
    const int32_t row[]={id,100*id+int32_t(tick),-200*id,300*id,500*id+int32_t(tick),0};
    for(auto v:row)words[n++]=v;
   }
   const auto at=g.start+offset;
   assert(g.humans.IngestScoped(g.key,words.data(),n,at,budget));++humanAccepted;
   assert(g.barrier.Observe(g.key,g.io.scene,g.humans,g.npcs,at)==(tick>=3));
  };
  auto enqueue=[&](Guest& g,unsigned end){
   while(g.sent<end){
    const auto i=g.sent;
    const int32_t event[]={int32_t(g.key.sceneEpoch),int32_t(g.key.rosterRevision),0,int32_t(g.key.tokenLo),
      int32_t(i+1u),i<4?800:801,0,int32_t(9101u+IO::Index(i)),3,IO::State(i)};
    assert(g.objects.CanAcceptPolledEvent()&&g.objects.Ingest(event,10,g.key));
    ++g.sent;++accepted;if(i>=2)++repeated;
   }
  };
  for(uint8_t self=2;self<=count;++self){
   auto& g=peers[self-2u];++guests;
   g.key.originalEpisode=490u+stage;g.key.sceneEpoch=3900u+stage;
   g.key.rosterRevision=91;g.key.tokenLo=3920u+stage;
   g.key.stage=uint8_t(stage+1);g.key.selfSlot=self;g.key.participants=mask;
   g.start=180000u+1000u*stage+100u*count+self;
   g.io.self=self;g.io.scene=2900u+100u*stage+10u*count+self;g.io.blocked=self==count;
   const int32_t npc[]={int32_t(g.key.sceneEpoch),101,1,7,140,250,360,700,0};
   assert(g.npcs.IngestScoped(g.key,npc,9,g.start,60));++npcAccepted;
   for(unsigned tick=1;tick<=3;++tick)human(g,tick,5u*(tick-1u),50);
   enqueue(g,5);
  }
  for(unsigned phase=0;phase<5;++phase){
   constexpr std::array<unsigned,5> offsets{10,20,30,40,60};
   const auto offset=offsets[phase];
   if(phase==1)for(uint8_t self=2;self<=count;++self){
    auto& g=peers[self-2u];enqueue(g,8);human(g,4,offset,40);
   }
   if(phase==2)peers[count-2u].io.blocked=false;
   // Alternate poll order; one guest's locally missing identity must
   // not change either accepted frames or another guest's applied rows.
   for(uint8_t j=0;j<count-1u;++j){
    const uint8_t self=phase%2u?uint8_t(count-j):uint8_t(j+2u);
    auto& g=peers[self-2u];auto& io=g.io;const bool slow=self==count;
    const auto at=g.start+offset;
    const unsigned done=slow?(phase<2?1u:phase==2?5u:8u):(phase==0?4u:8u);
    const auto pinnedPlayers=g.humans;const auto pinnedNpcs=g.npcs;
    std::array<IO,3> witnesses{};
    std::array<size_t,3> pending{};
    for(uint8_t k=2;k<=count;++k){witnesses[k-2u]=peers[k-2u].io;pending[k-2u]=peers[k-2u].objects.Pending();}
    const bool waits=done<8;
    assert(g.apply.Tick(io,g.barrier,g.key,io.scene,g.humans,g.npcs,g.objects,at)==
           (waits?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied));
    assert(!g.objects.Poisoned()&&g.objects.Pending()==g.sent-done&&io.nr==1&&io.nw==1&&io.nv==1&&io.npc==wantNpc);
    assert(io.resolved==done&&io.writes==done&&io.verified==done);
    std::array<uint8_t,2> expected{{255,255}};
    for(unsigned i=0;i<done;++i){expected[IO::Index(i)]=IO::State(i);assert(io.history[i]==IO::State(i));}
    assert(io.states==expected);
    for(uint8_t k=2;k<=count;++k)if(k!=self){
     const auto& other=peers[k-2u];const auto& before=witnesses[k-2u];
     assert(other.io.states==before.states&&other.io.history==before.history&&
            other.io.writes==before.writes&&other.io.verified==before.verified&&
            other.io.attempts==before.attempts&&other.io.nw==before.nw&&other.objects.Pending()==pending[k-2u]);
     ++crossChecks;
    }
    assert(g.humans.SameAcceptedFrame(pinnedPlayers,at)&&g.npcs.SameAcceptedFrame(pinnedNpcs,at)&&!g.barrier.OriginalGuestEngineApplied());
    const unsigned tick=phase==0?3u:4u;
    for(uint8_t id=1;id<=count;++id){
     OriginalHostAvatar row{};assert(g.humans.ReadRemote(id,at,row)==(id!=self));
     if(id!=self){const OriginalHostAvatar want{id,100*id+int32_t(tick),-200*id,300*id,500*id+int32_t(tick),0};assert(row==want);}
    }
    ++polls;if(waits)++waiting;
    if((slow&&phase==3)||(!slow&&phase==1))++complete;
    if(phase==4){
     assert(g.humans.Fresh(at)&&!g.humans.Fresh(at+1)&&g.npcs.Fresh(at)&&!g.npcs.Fresh(at+1));
     const std::array<uint8_t,2> finalStates{{1,3}};
     assert(io.states==finalStates&&io.attempts==8u+(slow?2u:0u));
     ++quiet;npcWrites+=io.nw;attempts+=io.attempts;objectResolved+=io.resolved;
     objectWrites+=io.writes;objectVerified+=io.verified;
    }
   }
  }
 }
 assert(cases==6&&guests==12&&humanAccepted==48&&npcAccepted==12&&accepted==96&&repeated==72&&
        polls==60&&waiting==24&&complete==12&&quiet==12&&crossChecks==80&&npcWrites==12&&attempts==108&&
        objectResolved==96&&objectWrites==96&&objectVerified==96);
 std::cout<<"ORIGINAL_CANONICAL_REPEATED_OBJECT_IDENTITY_PASS cases="<<cases<<" guests="<<guests
          <<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted<<" accepted="<<accepted
          <<" repeated="<<repeated<<" polls="<<polls<<" waiting="<<waiting<<" complete="<<complete
          <<" quiet="<<quiet<<" crossChecks="<<crossChecks<<" npcWrites="<<npcWrites<<" attempts="<<attempts
          <<" objectResolved="<<objectResolved<<" objectWrites="<<objectWrites<<" objectVerified="<<objectVerified
          <<" opaque synthetic states only\n";
}
} // namespace bo_story
