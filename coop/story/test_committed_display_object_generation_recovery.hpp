// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "guest_committed_display_loop.hpp"
#include "guest_scene_display_model.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCommittedDisplayObjectGenerationRecovery(){
 using namespace blackcoop;
 constexpr std::array<OriginalObjectiveDescriptorId,2> ids{{
  {1,5,2,6,3,7,4,8},{8,4,7,3,6,2,5,1}}};
 struct IO {
  uint8_t self=0;uint64_t scene=0;bool blocked=false;
  OriginalNpcValue npc{};
  std::array<uint8_t,6> states{{255,255,255,255,255,255}};
  unsigned nr=0,nw=0,nv=0,attempts=0,orr=0,ow=0,ov=0;
  unsigned rotations=0,staleChecks=0,acceptedOwnership=0,readbackOwnership=0;
  uint64_t resolvedGeneration=0;
  std::array<uint64_t,6> generations{},writtenGenerations{};
  uint64_t OriginalScene()const{return scene;}
  uint32_t NpcActor()const{return 0xD10000u+uint32_t(self)*0x10000u;}
  uint32_t Actor(unsigned i)const{return 0xD60000u+uint32_t(self)*0x10000u+i*0x100u;}
  static uint8_t Value(unsigned i){return uint8_t((i+1u)%4u);}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(slot==7&&!nr&&!nw&&!nv&&!ow);actor=NpcActor();gen=800u+self;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return slot==7&&actor==NpcActor()&&gen==800u+self;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   const OriginalNpcValue want{7,0,130,240,350,750};
   assert(nr==1&&!nw&&!nv&&!ow&&actor==NpcActor()&&v==want);npc=v;++nw;return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nw==1&&!nv&&actor==NpcActor()&&npc==v);++nv;return true;
  }
  bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(nv==1&&orr==ow+rotations&&ov==ow&&ow<states.size()&&key==8401u+ow&&kind==3);
   assert(generations[ow]&&states[ow]==255&&!writtenGenerations[ow]);
   ++attempts;++orr;
   actor=Actor(ow);gen=generations[ow];resolvedGeneration=gen;
   // A successful read-only lookup may become stale before ownership is
   // checked: the same numeric handle has acquired another live generation.
   if(blocked&&ow==1u){++generations[ow];++rotations;}
   return true;
  }
  bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t gen){
   if(key<8401u||key>=8407u)return false;
   const auto i=unsigned(key-8401u);
   if(kind!=3||actor!=Actor(i))return false;
   if(gen!=generations[i]){
    assert(blocked&&i==1&&ow==1&&ov==1&&states[i]==255&&
           !writtenGenerations[i]&&gen==resolvedGeneration&&gen+1u==generations[i]);
    ++staleChecks;return false;
   }
   assert(gen==resolvedGeneration);
   if(ow==ov){
    assert(i==ow&&!writtenGenerations[i]);++acceptedOwnership;
   }else{
    assert(ow==ov+1u&&i==ov&&writtenGenerations[i]==gen);++readbackOwnership;
   }
   return true;
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(ow<states.size()&&orr==ow+rotations+1u&&ov==ow&&actor==Actor(ow)&&kind==3&&value==Value(ow)&&states[ow]==255&&
          acceptedOwnership==ow+1u&&readbackOwnership==ow&&resolvedGeneration==generations[ow]&&!writtenGenerations[ow]);
   states[ow]=value;writtenGenerations[ow]=resolvedGeneration;++ow;return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(ov<states.size()&&ow==ov+1u&&actor==Actor(ov)&&kind==3&&value==Value(ov)&&states[ov]==value&&
          readbackOwnership==ov+1u&&writtenGenerations[ov]==generations[ov]);
   ++ov;return true;
  }
 };
 struct Guest {
  OriginalGuestLaunchMatchKey key{};
  OriginalGuestHostWorldInbox humans;
  OriginalGuestHostNpcInbox npcs;
  OriginalGuestHostObjectInbox objects;
  OriginalGuestCanonicalSourceBarrier barrier;
  OriginalGuestCanonicalApplyFrame apply;
  GuestMissionBarrier mission;
  GuestCommittedDisplayLoop display;
  GuestSceneDisplayModel model;
  IO io;
  uint64_t start=0;
 };
 unsigned cases=0,guests=0,humanAccepted=0,npcAccepted=0,accepted=0,captures=0,
          polls=0,waiting=0,completed=0,quiet=0,replaceRows=0,patchRows=0,
          pendingVisible=0,installs=0,npcWrites=0,attempts=0,objectWrites=0,objectVerified=0,
          resolved=0,rotations=0,staleChecks=0,acceptedOwnership=0,readbackOwnership=0,recovered=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;
  const auto mask=uint8_t((1u<<count)-1u);
  const MissionTicket ticket{1030u+stage,6400u+stage,0,stage+1u,6500u+stage,mask};
  HostMissionBarrier host;
  assert(host.Prepare(ticket,true)&&host.Ready(ticket,1,ticket.scene_epoch,true));
  OriginalObjectiveStoryScope scope{};
  scope.session[0]=42;scope.session[15]=uint8_t(70u+stage);
  scope.token=int64_t(ticket.nonce);scope.rosterRevision=211;scope.mission=0;
  scope.stage=int32_t(ticket.stage);scope.sceneEpoch=int32_t(ticket.scene_epoch);scope.participants=mask;
  std::array<Guest,3> peers{};
  auto human=[&](Guest& g,unsigned tick,unsigned offset,unsigned budget){
   std::array<int32_t,28> words{};
   words[0]=scope.sceneEpoch;words[1]=int32_t(tick);words[2]=g.key.selfSlot;words[3]=count;
   size_t n=4;
   for(uint8_t id=1;id<=count;++id){
    const int32_t row[]={id,100*id+int32_t(tick),-200*id,300*id,500*id+int32_t(tick),0};
    for(auto value:row)words[n++]=value;
   }
   const auto at=g.start+offset;
   assert(g.humans.IngestScoped(g.key,words.data(),n,at,budget));++humanAccepted;
   assert(g.barrier.Observe(g.key,g.io.scene,g.humans,g.npcs,at)==(tick>=3));
  };
  for(uint8_t self=2;self<=count;++self){
   auto& g=peers[self-2u];++guests;
   assert(g.mission.AcceptPrepare(ticket,self,true)&&g.mission.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
   assert(host.Ready(ticket,self,ticket.scene_epoch,true));
   g.key.originalEpisode=1040u+stage;g.key.sceneEpoch=ticket.scene_epoch;g.key.rosterRevision=211;
   g.key.tokenLo=uint32_t(ticket.nonce);g.key.stage=uint8_t(ticket.stage);
   g.key.selfSlot=self;g.key.participants=mask;
   g.io.self=self;g.io.scene=2700u+100u*stage+10u*count+self;g.io.blocked=self==count;
   g.start=570000u+1000u*stage+100u*count+self;
   for(unsigned i=0;i<6;++i)g.io.generations[i]=2200u+uint64_t(self)*32u+i*4u;
   const int32_t npc[]={scope.sceneEpoch,91,1,7,130,240,350,750,0};
   assert(g.npcs.IngestScoped(g.key,npc,9,g.start,60));++npcAccepted;
   for(unsigned tick=1;tick<=3;++tick)human(g,tick,5u*(tick-1u),50);
   for(unsigned i=0;i<6;++i){
    const int32_t event[]={scope.sceneEpoch,int32_t(g.key.rosterRevision),0,int32_t(ticket.nonce),
      int32_t(i+1u),int32_t(100u+i),0,int32_t(8401u+i),3,IO::Value(i)};
    assert(g.objects.CanAcceptPolledEvent()&&g.objects.Ingest(event,10,g.key));++accepted;
   }
  }
  MissionTicket committed{};assert(host.Commit(committed)&&committed==ticket);
  for(uint8_t self=2;self<=count;++self)assert(peers[self-2u].mission.AcceptCommit(committed,true));
  OriginalObjectiveStorySnapshot snapshot{};
  std::array<OriginalObjectiveValue,2> values{};
  auto capture=[&](unsigned version){
   values={{{ids[0],version==0?1u:2u,1u},{ids[1],version==0?0u:version,version==0?0u:1u}}};
   assert(CaptureOriginalObjectiveStorySnapshot(scope,values,snapshot));++captures;
  };
  capture(0);
  const OriginalNpcValue wantNpc{7,0,130,240,350,750};
  for(unsigned phase=0;phase<5;++phase){
   constexpr std::array<unsigned,5> offsets{10,20,30,40,60};
   const unsigned offset=offsets[phase];
   if(phase==1||phase==2)capture(phase);
   for(uint8_t self=2;self<=count;++self){
    auto& g=peers[self-2u];auto& io=g.io;const bool delayed=self==count;
    const auto at=g.start+offset;
    if(phase==2){human(g,4,offset,40);io.blocked=false;}
    const unsigned done=delayed?(phase<2?1u:phase==2?5u:6u):(phase==0?4u:6u);
    const bool waits=done<6;
    const unsigned expectedStale=delayed?(phase<2?phase+1u:2u):0u;
    const auto oldModel=g.model.ReadInstalled();assert(oldModel);
    const auto pinnedHumans=g.humans;const auto pinnedNpcs=g.npcs;
    const auto status=g.apply.Tick(io,g.barrier,g.key,io.scene,g.humans,g.npcs,g.objects,at);
    assert(status==(waits?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
           !g.objects.Poisoned()&&g.objects.Pending()==6u-done&&io.ow==done&&io.ov==done&&
           io.orr==done+expectedStale&&io.attempts==io.orr&&io.rotations==expectedStale&&io.staleChecks==expectedStale&&
           io.acceptedOwnership==done&&io.readbackOwnership==done);
    assert(io.nr==1&&io.nw==1&&io.nv==1&&io.npc==wantNpc);
    for(unsigned i=0;i<6;++i){
     const uint64_t initial=2200u+uint64_t(self)*32u+i*4u;
     assert(io.states[i]==(i<done?IO::Value(i):255u)&&io.generations[i]==initial+(i==1?expectedStale:0u)&&
            io.writtenGenerations[i]==(i<done?io.generations[i]:0u));
    }
    if(delayed&&phase==2){assert(io.writtenGenerations[1]==2200u+uint64_t(self)*32u+6u);++recovered;}
    const auto stillOld=g.model.ReadInstalled();
    assert(stillOld&&stillOld->visible==oldModel->visible&&stillOld->objectives==oldModel->objectives&&
           stillOld->allies==oldModel->allies&&stillOld->npcs==oldModel->npcs);
    const unsigned beforeAttempts=io.attempts,beforeStale=io.staleChecks,beforeAccepted=io.acceptedOwnership,beforeReadback=io.readbackOwnership;
    const auto beforeGenerations=io.generations,beforeWritten=io.writtenGenerations;
    GuestSceneDisplayFrame frame{};
    assert(g.display.RefreshAndPoll(g.mission,committed,&snapshot,scope,ids,g.key,io.scene,g.barrier,g.humans,g.npcs,[at]{return at;},frame));
    const auto& b=frame.battle;const auto& objective=frame.objectives;
    const auto allyMask=uint8_t(mask&~(1u<<(self-1u)));
    const unsigned humanTick=phase<2?3u:4u;
    assert(b.visible&&b.replaceAll==(phase==0)&&b.humanTick==humanTick&&b.npcTick==91&&
           b.allyMask==allyMask&&b.allyChangedMask==((phase==0||phase==2)?allyMask:0)&&
           b.npcMask==(1u<<7)&&b.npcChangedMask==(phase==0?(1u<<7):0)&&b.npcs[7]==wantNpc);
    assert(objective.mode==(phase==0?GuestObjectiveDisplayMode::Replace:GuestObjectiveDisplayMode::Patch)&&
           objective.update.replaceAll==(phase==0)&&frame.objectiveRows.size()==2&&
           frame.objectiveRows[0]==values[0]&&frame.objectiveRows[1]==values[1]);
    const auto& rows=objective.update.rows;
    const size_t expectedRows=phase<2?2u:phase==2?1u:0u;
    assert(rows.size()==expectedRows);
    for(size_t i=0;i<rows.size();++i){
     const size_t row=phase==2?1u:i;
     assert(rows[i].row==row&&rows[i].value==values[row]);
    }
    if(phase==0)replaceRows+=unsigned(rows.size());else patchRows+=unsigned(rows.size());
    assert(g.model.Install(frame));++installs;
    const auto model=g.model.ReadInstalled();
    assert(model&&model->visible&&model->scope==scope&&SameOriginalGuestCanonicalScope(model->launch,g.key)&&
           model->humanTick==humanTick&&model->npcTick==91&&model->allyMask==allyMask&&model->npcMask==(1u<<7)&&
           model->objectives==frame.objectiveRows&&model->npcs==b.npcs&&model->allies==b.allies);
    for(uint8_t id=1;id<=count;++id){
     if(id==self){assert(model->allies[id].id==0);continue;}
     const OriginalHostAvatar want{id,100*id+int32_t(humanTick),-200*id,300*id,500*id+int32_t(humanTick),0};
     assert(model->allies[id]==want);
    }
    assert(io.attempts==beforeAttempts&&io.staleChecks==beforeStale&&io.acceptedOwnership==beforeAccepted&&io.readbackOwnership==beforeReadback&&
           io.generations==beforeGenerations&&io.writtenGenerations==beforeWritten&&io.ow==done&&io.ov==done&&g.objects.Pending()==6u-done&&
           g.humans.SameAcceptedFrame(pinnedHumans,at)&&g.npcs.SameAcceptedFrame(pinnedNpcs,at)&&!g.barrier.OriginalGuestEngineApplied());
    ++polls;if(waits){++waiting;++pendingVisible;}
    if((delayed&&phase==3)||(!delayed&&phase==1))++completed;
    if(phase==4){
     ++quiet;assert(g.npcs.Fresh(at)&&!g.npcs.Fresh(at+1u)&&g.humans.Fresh(at+1u));
     npcWrites+=io.nw;attempts+=io.attempts;objectWrites+=io.ow;objectVerified+=io.ov;
     resolved+=io.orr;rotations+=io.rotations;staleChecks+=io.staleChecks;
     acceptedOwnership+=io.acceptedOwnership;readbackOwnership+=io.readbackOwnership;
    }
   }
  }
 }
 assert(cases==6&&guests==12&&humanAccepted==48&&npcAccepted==12&&accepted==72&&captures==18&&
        polls==60&&waiting==24&&completed==12&&quiet==12&&replaceRows==24&&patchRows==36&&pendingVisible==24&&
        installs==60&&npcWrites==12&&attempts==84&&objectWrites==72&&objectVerified==72&&resolved==84&&
        rotations==12&&staleChecks==12&&acceptedOwnership==72&&readbackOwnership==72&&recovered==6);
 std::cout<<"ORIGINAL_COMMITTED_DISPLAY_OBJECT_GENERATION_RECOVERY_PASS cases="<<cases<<" guests="<<guests
          <<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted<<" accepted="<<accepted
          <<" captures="<<captures<<" polls="<<polls<<" waiting="<<waiting<<" completed="<<completed
          <<" quiet="<<quiet<<" replaceRows="<<replaceRows<<" patchRows="<<patchRows
          <<" pendingVisible="<<pendingVisible<<" installs="<<installs<<" npcWrites="<<npcWrites
          <<" attempts="<<attempts<<" objectWrites="<<objectWrites<<" objectVerified="<<objectVerified
          <<" resolved="<<resolved<<" rotations="<<rotations<<" staleChecks="<<staleChecks
          <<" acceptedOwnership="<<acceptedOwnership<<" readbackOwnership="<<readbackOwnership<<" recovered="<<recovered
          <<" synthetic callbacks and detached display only\n";
}
} // namespace bo_story
