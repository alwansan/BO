// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "mission_barrier.hpp"
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCanonicalRetirePendingStageTail(){
 using namespace blackcoop;
 // A normal independently witnessed stage transition may supersede an
 // unconsumed old-world object event. Keep its inbox intact until the
 // new signed scene is qualified, even before a new object event arrives.
 struct IO {
  uint8_t self=0;unsigned stage=0;uint64_t scene=0,generation=0;
  OriginalNpcValue want{},actual{};
  std::array<uint8_t,5> values{{255,255,255,255,255}};
  unsigned nr=0,nw=0,nv=0,orr=0,ow=0,ov=0;
  uint64_t OriginalScene()const{return scene;}
  uint32_t NpcActor()const{return 0xA00000u+uint32_t(self)*0x10000u;}
  uint32_t Actor(unsigned i)const{return NpcActor()+0x1000u+i*0x100u;}
  uint8_t Value(unsigned i)const{return uint8_t((i+stage)%4u);}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(slot==7&&!nr&&!nw&&!nv&&!ow);actor=NpcActor();gen=generation;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return slot==7&&actor==NpcActor()&&gen==generation;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nr==1&&!nw&&!nv&&actor==NpcActor()&&v==want);actual=v;++nw;return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nw==1&&!nv&&actor==NpcActor()&&actual==want&&v==want);++nv;return true;
  }
  bool ResolveOriginalObject(uint64_t k,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(nv==1&&actual==want&&orr==ow&&ov==ow&&ow<values.size()&&k==11001u+ow&&kind==3);
   actor=Actor(ow);gen=generation;++orr;return true;
  }
  bool StillOwnsOriginalObject(uint64_t k,uint8_t kind,uint32_t actor,uint64_t gen)const{
   return k>=11001u&&k<11006u&&kind==3&&actor==Actor(unsigned(k-11001u))&&gen==generation;
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(ow<values.size()&&orr==ow+1u&&ov==ow&&actor==Actor(ow)&&kind==3&&value==Value(ow)&&values[ow]==255);
   values[ow]=value;++ow;return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(ov<values.size()&&ow==ov+1u&&actor==Actor(ov)&&kind==3&&value==Value(ov)&&values[ov]==value);
   ++ov;return true;
  }
 };
 struct Guest {
  GuestMissionBarrier mission;
  OriginalGuestLaunchMatchKey key{};
  OriginalGuestHostWorldInbox humans;
  OriginalGuestHostNpcInbox npcs;
  OriginalGuestHostObjectInbox objects;
  OriginalGuestCanonicalSourceBarrier barrier;
  OriginalGuestCanonicalApplyFrame apply;
  IO io;
 };
 unsigned rooms=0,stages=0,guestStages=0,transitions=0,humanAccepted=0,npcAccepted=0,events=0,
          polls=0,waiting=0,complete=0,quiet=0,npcWrites=0,objectWrites=0,objectVerified=0,reusedHandles=0,retired=0,emptyNewWorld=0;
 for(uint8_t count=2;count<=4;++count){
  ++rooms;
  const auto mask=uint8_t((1u<<count)-1u);
  HostMissionBarrier host;MissionTicket previous{};
  std::array<Guest,3> peers{};
  for(unsigned stage=0;stage<2;++stage){
   ++stages;
   const MissionTicket ticket{880u+count,5400u+stage,0,stage,5500u+stage,mask};
   if(!stage)assert(host.Prepare(ticket,true));
   else assert(host.PrepareNext(previous,ticket,true,true));
   assert(host.Ready(ticket,1,ticket.scene_epoch,true));
   for(uint8_t self=2;self<=count;++self){
    auto& g=peers[self-2u];++guestStages;
    const auto oldKey=g.key;
    const auto oldScene=g.io.scene,oldGen=g.io.generation;
    const auto oldNpc=g.io.NpcActor(),oldObject=g.io.Actor(0);
    if(!stage)assert(g.mission.AcceptPrepare(ticket,self,true));
    else{
     assert(g.mission.AcceptNextPrepare(previous,ticket,true));
     assert(!g.mission.Committed()&&!g.mission.Ready()&&g.objects.Pending()==1&&g.io.ov==4&&g.io.values[4]==255);
     // Independently witnessed retirement in this fixture; no real engine teardown.
     assert(g.apply.AfterVerifiedEngineTeardown(true));
     g.barrier.Reset();assert(g.humans.Clear());g.npcs.Clear();
     // Deliberately retain the old FIFO and its signed scope; retirement
     // must follow the actual CheckLocalLaunch path, not a manual reset.
     assert(!g.barrier.SourceCoherent(400000u)&&!g.humans.Fresh(400000u)&&!g.npcs.Fresh(400000u)&&g.objects.Pending()==1);
     ++transitions;
    }
    g.key={};g.key.originalEpisode=890u+stage;g.key.sceneEpoch=ticket.scene_epoch;g.key.rosterRevision=161;
    g.key.tokenLo=uint32_t(ticket.nonce);g.key.stage=uint8_t(stage);g.key.selfSlot=self;g.key.participants=mask;
    g.io=IO{};auto& io=g.io;io.self=self;io.stage=stage;
    io.scene=0xB00000u+uint32_t(self)*0x10000u+stage*0x1000u;
    io.generation=1800u+10u*self+stage;
    io.want={7,0,120+int32_t(stage)*40,230,340,800-int32_t(stage)*100};
    if(stage){
     assert(!SameOriginalGuestCanonicalScope(oldKey,g.key)&&io.scene!=oldScene&&io.generation!=oldGen);
     assert(io.NpcActor()==oldNpc&&io.Actor(0)==oldObject);
     assert(!io.StillOwnsOriginalNpc(7,oldNpc,oldGen)&&!io.StillOwnsOriginalObject(11001u,3,oldObject,oldGen));
     ++reusedHandles;
    }
    assert(g.mission.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
    assert(host.Ready(ticket,self,ticket.scene_epoch,true));
   }
   MissionTicket committed{};assert(host.Commit(committed)&&committed==ticket);
   for(uint8_t self=2;self<=count;++self){
    auto& g=peers[self-2u];auto& io=g.io;const auto& key=g.key;
    assert(g.mission.AcceptCommit(committed,true)&&g.mission.MatchesCommitted(ticket,self));
    const uint64_t start=450000u+10000u*count+1000u*stage+self;
    const auto& v=io.want;
    // Sequence and source tick restart normally in the new signed scene.
    const int32_t npc[]={int32_t(key.sceneEpoch),1,1,7,v.x,v.y,v.z,v.healthCenti,0};
    assert(g.npcs.IngestScoped(key,npc,9,start,60));++npcAccepted;
    for(unsigned t=1;t<=3;++t){
     std::array<int32_t,28> words{};
     words[0]=int32_t(key.sceneEpoch);words[1]=int32_t(t);words[2]=self;words[3]=count;
     size_t n=4;
     for(uint8_t id=1;id<=count;++id){
      const int32_t row[]={id,100*id+int32_t(10u*stage+t),-200*id,300*id,500*id+int32_t(t),0};
      for(auto value:row)words[n++]=value;
     }
     const auto at=start+5u*(t-1u);
     assert(g.humans.IngestScoped(key,words.data(),n,at,50));++humanAccepted;
     assert(g.barrier.Observe(key,io.scene,g.humans,g.npcs,at)==(t==3));
    }
    if(stage){
     // No new object packet is present. The next signed scene itself
     // retires the old FIFO before any resolver can see its pending tail.
     const auto at=start+10u;
     assert(g.objects.Pending()==1&&!g.objects.Poisoned());
     const auto capturedHumans=g.humans;const auto capturedNpcs=g.npcs;
     assert(g.apply.Tick(io,g.barrier,key,io.scene,g.humans,g.npcs,g.objects,at)==OriginalCanonicalApplyStatus::Applied);
     assert(!g.objects.Poisoned()&&g.objects.Pending()==0&&io.nr==1&&io.nw==1&&io.nv==1&&io.actual==io.want);
     assert(io.orr==0&&io.ow==0&&io.ov==0);
     for(auto value:io.values)assert(value==255);
     assert(g.humans.SameAcceptedFrame(capturedHumans,at)&&g.npcs.SameAcceptedFrame(capturedNpcs,at));
     ++retired;++emptyNewWorld;++polls;
    }
    // The next valid stage sequence is admitted only after retirement.
    for(unsigned i=0;i<5;++i){
     const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),0,int32_t(key.tokenLo),
       int32_t(i+1u),int32_t(1u+i/4u),0,int32_t(11001u+i),3,io.Value(i)};
     assert(g.objects.CanAcceptPolledEvent()&&g.objects.Ingest(event,10,key));++events;
    }
    for(unsigned phase=0;phase<(stage?3u:1u);++phase){
     const uint64_t at=start+(phase==0?10u:phase==1?20u:60u);
     const unsigned done=phase?5u:4u;
     const auto pinnedHumans=g.humans;const auto pinnedNpcs=g.npcs;
     assert(g.apply.Tick(io,g.barrier,key,io.scene,g.humans,g.npcs,g.objects,at)==
       (phase?OriginalCanonicalApplyStatus::Applied:OriginalCanonicalApplyStatus::Waiting));
     assert(!g.objects.Poisoned()&&g.objects.Pending()==5u-done&&io.nr==1&&io.nw==1&&io.nv==1&&io.actual==io.want&&
       io.orr==done&&io.ow==done&&io.ov==done&&g.humans.SameAcceptedFrame(pinnedHumans,at)&&g.npcs.SameAcceptedFrame(pinnedNpcs,at));
     for(unsigned i=0;i<5;++i)assert(io.values[i]==(i<done?io.Value(i):255u));
     for(uint8_t id=1;id<=count;++id){
      OriginalHostAvatar row{};assert(g.humans.ReadRemote(id,at,row)==(id!=self));
      if(id!=self){const OriginalHostAvatar want{id,100*id+int32_t(10u*stage+3u),-200*id,300*id,500*id+3,0};assert(row==want);}
     }
     assert(!g.barrier.OriginalGuestEngineApplied());++polls;
     if(phase==0)++waiting;
     if(phase==1)++complete;
     if(phase==2){
      assert(g.humans.Fresh(at)&&!g.humans.Fresh(at+1u)&&g.npcs.Fresh(at)&&!g.npcs.Fresh(at+1u));
      ++quiet;
     }
     if((!stage&&phase==0)||(stage&&phase==2)){
      npcWrites+=io.nw;objectWrites+=io.ow;objectVerified+=io.ov;
     }
    }
   }
   previous=ticket;
  }
 }
 assert(rooms==3&&stages==6&&guestStages==12&&transitions==6&&humanAccepted==36&&npcAccepted==12&&events==60&&
        polls==30&&waiting==12&&complete==6&&quiet==6&&npcWrites==12&&objectWrites==54&&objectVerified==54&&reusedHandles==6&&retired==6&&emptyNewWorld==6);
 std::cout<<"ORIGINAL_CANONICAL_RETIRE_PENDING_STAGE_TAIL_PASS rooms="<<rooms<<" stages="<<stages
          <<" guestStages="<<guestStages<<" transitions="<<transitions<<" humanAccepted="<<humanAccepted
          <<" npcAccepted="<<npcAccepted<<" events="<<events<<" polls="<<polls<<" waiting="<<waiting
          <<" complete="<<complete<<" quiet="<<quiet<<" npcWrites="<<npcWrites<<" objectWrites="<<objectWrites
          <<" objectVerified="<<objectVerified<<" reusedHandles="<<reusedHandles
          <<" retired="<<retired<<" emptyNewWorld="<<emptyNewWorld<<" synthetic callbacks and teardown witnesses only\n";
}
} // namespace bo_story
