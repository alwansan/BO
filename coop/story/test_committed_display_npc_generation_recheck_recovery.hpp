// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "guest_committed_display_loop.hpp"
#include "guest_scene_display_model.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCommittedDisplayNpcGenerationRecheckRecovery(){
 using namespace blackcoop;
 constexpr std::array<OriginalObjectiveDescriptorId,2> ids{{
  {1,5,2,6,3,7,4,8},{8,4,7,3,6,2,5,1}}};
 struct IO {
  uint8_t self=0;uint64_t scene=0;bool blocked=false;
  std::array<OriginalNpcValue,2> actual{},expected{};
  unsigned prefixResolved=0,rotations=0,staleChecks=0;
  uint64_t prefixGeneration=1900u;
  std::array<uint64_t,2> resolvedGeneration{};
  static unsigned Index(uint8_t slot){assert(slot==7||slot==18);return slot==7?0u:1u;}
  std::array<unsigned,32> npcSlotWrites{},npcSlotVerified{};
  unsigned npcAttempts=0,npcDeferred=0;
  std::array<uint8_t,6> states{{255,255,255,255,255,255}};
  unsigned nr=0,nw=0,nv=0,attempts=0,orr=0,ow=0,ov=0;
  uint64_t OriginalScene()const{return scene;}
  uint32_t NpcActor(uint8_t slot)const{return 0xD10000u+uint32_t(self)*0x10000u+uint32_t(slot)*0x100u;}
  uint32_t Actor(unsigned i)const{return 0xD60000u+uint32_t(self)*0x10000u+i*0x100u;}
  static uint8_t Value(unsigned i){return uint8_t((i+1u)%4u);}
  uint64_t NpcGeneration(uint8_t slot)const{return slot==7?prefixGeneration:850u+uint64_t(self)*32u+slot;}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   const unsigned i=Index(slot);
   assert(slot==expected[i].slot&&!nw&&!nv&&!ow&&!npcSlotWrites[slot]&&i==npcAttempts%2u);
   ++npcAttempts;
   if(slot==7)++prefixResolved;
   // Both lookups return valid live identities. Resolving the second row
   // can observe a new lifetime for the first numeric actor handle.
   if(blocked&&slot==18){++prefixGeneration;++rotations;}
   actor=NpcActor(slot);gen=NpcGeneration(slot);resolvedGeneration[i]=gen;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen){
   if((slot!=7&&slot!=18)||expected[Index(slot)].slot!=slot||actor!=NpcActor(slot))return false;
   if(gen!=NpcGeneration(slot)){
    assert(slot==7&&blocked&&!nw&&!nv&&!ow&&gen==resolvedGeneration[0]&&gen+1u==prefixGeneration);
    ++staleChecks;++npcDeferred;return false;
   }
   return true;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nw<2&&nv==nw&&nr>=2&&npcAttempts%2u==0&&actor==NpcActor(v.slot)&&
          v==expected[nw]&&!npcSlotWrites[v.slot]&&!ow&&resolvedGeneration[nw]==NpcGeneration(v.slot));
   actual[nw]=v;++nw;++npcSlotWrites[v.slot];return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nv<2&&nw==nv+1u&&actor==NpcActor(v.slot)&&actual[nv]==v&&v==expected[nv]&&
          npcSlotWrites[v.slot]==1&&!npcSlotVerified[v.slot]&&resolvedGeneration[nv]==NpcGeneration(v.slot));
   ++nv;++npcSlotVerified[v.slot];return true;
  }
  bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(nv==2&&nw==2&&actual==expected&&orr==ow&&ov==ow&&ow<states.size()&&key==8401u+ow&&kind==3);
   ++attempts;
   actor=Actor(ow);gen=900u+uint64_t(self)*32u+ow;++orr;return true;
  }
  bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t gen)const{
   if(key<8401u||key>=8407u)return false;
   const auto i=unsigned(key-8401u);
   return kind==3&&actor==Actor(i)&&gen==900u+uint64_t(self)*32u+i;
  }
  bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(ow<states.size()&&orr==ow+1u&&ov==ow&&actor==Actor(ow)&&kind==3&&value==Value(ow)&&states[ow]==255);
   states[ow]=value;++ow;return true;
  }
  bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
   assert(ov<states.size()&&ow==ov+1u&&actor==Actor(ov)&&kind==3&&value==Value(ov)&&states[ov]==value);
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
          npcAttempts=0,npcDeferred=0,npcVerified=0,resolved=0,prefixResolved=0,sameFrameRecovery=0,waitingWithoutWrites=0,rotations=0,staleChecks=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;
  const auto mask=uint8_t((1u<<count)-1u);
  const MissionTicket ticket{1000u+stage,6200u+stage,0,stage+1u,6300u+stage,mask};
  HostMissionBarrier host;
  assert(host.Prepare(ticket,true)&&host.Ready(ticket,1,ticket.scene_epoch,true));
  OriginalObjectiveStoryScope scope{};
  scope.session[0]=42;scope.session[15]=uint8_t(70u+stage);
  scope.token=int64_t(ticket.nonce);scope.rosterRevision=201;scope.mission=0;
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
  const OriginalNpcValue firstNpc{7,0,130,240,350,750},secondNpc{18,0,170,280,390,620};
  const std::array<OriginalNpcValue,2> expectedNpcs{{firstNpc,secondNpc}};
  auto npc=[&](Guest& g){
   g.io.expected=expectedNpcs;
   const int32_t words[]={scope.sceneEpoch,91,2,
     firstNpc.slot,firstNpc.x,firstNpc.y,firstNpc.z,firstNpc.healthCenti,firstNpc.flags,
     secondNpc.slot,secondNpc.x,secondNpc.y,secondNpc.z,secondNpc.healthCenti,secondNpc.flags};
   assert(g.npcs.IngestScoped(g.key,words,15,g.start,60));++npcAccepted;
  };
  for(uint8_t self=2;self<=count;++self){
   auto& g=peers[self-2u];++guests;
   assert(g.mission.AcceptPrepare(ticket,self,true)&&g.mission.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
   assert(host.Ready(ticket,self,ticket.scene_epoch,true));
   g.key.originalEpisode=1010u+stage;g.key.sceneEpoch=ticket.scene_epoch;g.key.rosterRevision=201;
   g.key.tokenLo=uint32_t(ticket.nonce);g.key.stage=uint8_t(ticket.stage);
   g.key.selfSlot=self;g.key.participants=mask;
   g.io.self=self;g.io.scene=2700u+100u*stage+10u*count+self;g.io.blocked=self==count;
   g.start=550000u+1000u*stage+100u*count+self;
   g.io.prefixGeneration=1900u+uint64_t(self)*16u;
   npc(g);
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
  for(unsigned phase=0;phase<5;++phase){
   constexpr std::array<unsigned,5> offsets{10,20,30,40,60};
   const unsigned offset=offsets[phase];
   if(phase==1||phase==2)capture(phase);
   for(uint8_t self=2;self<=count;++self){
    auto& g=peers[self-2u];auto& io=g.io;const bool delayed=self==count;
    const auto at=g.start+offset;
    if(phase==2){
     // The local generation stabilizes and the human source advances.
     // The still-fresh accepted NPC frame is not re-ingested or renewed.
     human(g,4,offset,40);io.blocked=false;
    }
    const unsigned expectedNpcWrites=delayed&&phase<2?0u:2u;
    const unsigned expectedResolved=delayed?(phase<2?2u*(phase+1u):6u):2u;
    const bool waitingNpc=delayed&&phase<2;
    const unsigned done=delayed?(phase<2?0u:phase==2?4u:6u):(phase==0?4u:6u);
    const bool waits=done<6;
    const auto oldModel=g.model.ReadInstalled();assert(oldModel);
    const auto pinnedHumans=g.humans;const auto pinnedNpcs=g.npcs;
    const auto status=g.apply.Tick(io,g.barrier,g.key,io.scene,g.humans,g.npcs,g.objects,at);
    assert(status==(waits?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
           !g.objects.Poisoned()&&g.objects.Pending()==6u-done&&io.ow==done&&io.ov==done&&io.orr==done);
    assert(io.nr==expectedResolved&&io.nw==expectedNpcWrites&&io.nv==expectedNpcWrites&&
           io.npcSlotWrites[7]==expectedNpcWrites/2u&&io.npcSlotWrites[18]==expectedNpcWrites/2u&&
           io.npcSlotVerified==io.npcSlotWrites);
    if(waitingNpc){
     assert(io.actual[0]==OriginalNpcValue{}&&io.actual[1]==OriginalNpcValue{}&&
            io.prefixResolved==phase+1u&&io.npcDeferred==phase+1u&&io.rotations==phase+1u&&io.staleChecks==phase+1u&&
            io.resolvedGeneration[0]+1u==io.prefixGeneration&&
            !io.attempts&&!io.ow&&g.objects.Pending()==6);
     ++waitingWithoutWrites;
    }else{
     assert(io.actual==expectedNpcs);
     if(delayed&&phase==2){assert(io.npcAttempts==6&&io.npcDeferred==2&&io.prefixResolved==3&&
       io.rotations==2&&io.staleChecks==2&&io.resolvedGeneration[0]==io.prefixGeneration);++sameFrameRecovery;}
    }
    for(unsigned i=0;i<6;++i)assert(io.states[i]==(i<done?IO::Value(i):255u));
    const auto stillOld=g.model.ReadInstalled();
    assert(stillOld&&stillOld->visible==oldModel->visible&&stillOld->objectives==oldModel->objectives&&
           stillOld->allies==oldModel->allies&&stillOld->npcs==oldModel->npcs);
    const unsigned beforeAttempts=io.attempts,beforeNpcAttempts=io.npcAttempts,beforeNpcWrites=io.nw;
    GuestSceneDisplayFrame frame{};
    assert(g.display.RefreshAndPoll(g.mission,committed,&snapshot,scope,ids,g.key,io.scene,g.barrier,g.humans,g.npcs,[at]{return at;},frame));
    const auto& b=frame.battle;const auto& objective=frame.objectives;
    const auto allyMask=uint8_t(mask&~(1u<<(self-1u)));
    const unsigned humanTick=phase<2?3u:4u;
    const unsigned npcTick=91u;
    const uint32_t npcMask=(1u<<7)|(1u<<18);
    const uint32_t changed=phase==0?npcMask:0u;
    assert(b.visible&&b.replaceAll==(phase==0)&&b.humanTick==humanTick&&b.npcTick==npcTick&&
           b.allyMask==allyMask&&b.allyChangedMask==((phase==0||phase==2)?allyMask:0)&&
           b.npcMask==npcMask&&b.npcChangedMask==changed&&b.npcs[7]==firstNpc&&b.npcs[18]==secondNpc);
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
           model->humanTick==humanTick&&model->npcTick==npcTick&&model->allyMask==allyMask&&model->npcMask==npcMask&&
           model->objectives==frame.objectiveRows&&model->npcs==b.npcs&&model->allies==b.allies);
    for(uint8_t id=1;id<=count;++id){
     if(id==self){assert(model->allies[id].id==0);continue;}
     const OriginalHostAvatar want{id,100*id+int32_t(humanTick),-200*id,300*id,500*id+int32_t(humanTick),0};
     assert(model->allies[id]==want);
    }
    assert(io.attempts==beforeAttempts&&io.npcAttempts==beforeNpcAttempts&&io.nw==beforeNpcWrites&&
           io.ow==done&&io.ov==done&&g.objects.Pending()==6u-done&&
           g.humans.SameAcceptedFrame(pinnedHumans,at)&&g.npcs.SameAcceptedFrame(pinnedNpcs,at)&&!g.barrier.OriginalGuestEngineApplied());
    ++polls;if(waits){++waiting;++pendingVisible;}
    if((delayed&&phase==3)||(!delayed&&phase==1))++completed;
    if(phase==4){
     ++quiet;assert(g.npcs.Fresh(at)&&!g.npcs.Fresh(at+1u)&&g.humans.Fresh(at+1u));
     npcWrites+=io.nw;npcVerified+=io.nv;npcAttempts+=io.npcAttempts;npcDeferred+=io.npcDeferred;
     resolved+=io.nr;prefixResolved+=io.prefixResolved;rotations+=io.rotations;staleChecks+=io.staleChecks;
     attempts+=io.attempts;objectWrites+=io.ow;objectVerified+=io.ov;
    }
   }
  }
 }
 assert(cases==6&&guests==12&&humanAccepted==48&&npcAccepted==12&&accepted==72&&captures==18&&
        polls==60&&waiting==24&&completed==12&&quiet==12&&replaceRows==24&&patchRows==36&&pendingVisible==24&&
        installs==60&&npcWrites==24&&npcVerified==24&&npcAttempts==48&&npcDeferred==12&&resolved==48&&prefixResolved==24&&rotations==12&&staleChecks==12&&
        attempts==72&&objectWrites==72&&objectVerified==72&&sameFrameRecovery==6&&waitingWithoutWrites==12);
 std::cout<<"ORIGINAL_COMMITTED_DISPLAY_NPC_GENERATION_RECHECK_RECOVERY_PASS cases="<<cases<<" guests="<<guests
          <<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted<<" accepted="<<accepted
          <<" captures="<<captures<<" polls="<<polls<<" waiting="<<waiting<<" completed="<<completed
          <<" quiet="<<quiet<<" replaceRows="<<replaceRows<<" patchRows="<<patchRows
          <<" pendingVisible="<<pendingVisible<<" installs="<<installs<<" npcWrites="<<npcWrites
          <<" attempts="<<attempts<<" objectWrites="<<objectWrites<<" objectVerified="<<objectVerified
          <<" npcAttempts="<<npcAttempts<<" npcDeferred="<<npcDeferred<<" npcVerified="<<npcVerified
          <<" resolved="<<resolved<<" prefixResolved="<<prefixResolved<<" sameFrameRecovery="<<sameFrameRecovery
          <<" waitingWithoutWrites="<<waitingWithoutWrites<<" rotations="<<rotations<<" staleChecks="<<staleChecks
          <<" synthetic callbacks and detached display only\n";
}
} // namespace bo_story
