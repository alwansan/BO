// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "guest_committed_display_loop.hpp"
#include "guest_scene_display_model.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCommittedDisplaySupersededNpcBeforeApply(){
 using namespace blackcoop;
 constexpr std::array<OriginalObjectiveDescriptorId,2> ids{{
  {1,5,2,6,3,7,4,8},{8,4,7,3,6,2,5,1}}};
 struct IO {
  uint8_t self=0;uint64_t scene=0;bool delayed=false;
  OriginalNpcValue npc{};
  std::array<uint8_t,6> states{{255,255,255,255,255,255}};
  unsigned nr=0,nw=0,nv=0,orr=0,ow=0,ov=0;
  uint64_t OriginalScene()const{return scene;}
  uint32_t NpcActor()const{return 0xD10000u+uint32_t(self)*0x10000u;}
  uint32_t Actor(unsigned i)const{return 0xD60000u+uint32_t(self)*0x10000u+i*0x100u;}
  static uint8_t Value(unsigned i){return uint8_t((i+1u)%4u);}
  static OriginalNpcValue Npc(unsigned version){
   assert(version<=2);
   if(version==0)return {7,0,130,240,350,750};
   if(version==1)return {7,0,160,260,380,650};
   return {7,0,180,280,390,550};
  }
  unsigned NpcVersion(unsigned writeIndex)const{return delayed&&writeIndex==1?2u:writeIndex;}
  unsigned BeforeNpcWrite(unsigned writeIndex)const{return writeIndex==0?0u:writeIndex==1?2u:6u;}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(slot==7&&nr==nw&&nw==nv&&nw<(delayed?2u:3u)&&ow==BeforeNpcWrite(nw)&&ov==ow);
   actor=NpcActor();gen=800u+self;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return slot==7&&actor==NpcActor()&&gen==800u+self;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nr==nw+1u&&nw==nv&&nw<(delayed?2u:3u)&&actor==NpcActor()&&v==Npc(NpcVersion(nw))&&ow==BeforeNpcWrite(nw));
   npc=v;++nw;return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nw==nv+1u&&actor==NpcActor()&&npc==v&&v==Npc(NpcVersion(nv)));++nv;return true;
  }
  bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert(ow<states.size()&&orr==ow&&ov==ow&&nv==(ow<2?1u:2u)&&
          npc==Npc(ow<2?0u:delayed?2u:1u)&&key==8401u+ow&&kind==3);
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
 unsigned cases=0,guests=0,humanAccepted=0,npcAccepted=0,accepted=0,captures=0,polls=0,completed=0,
          quiet=0,refills=0,previews=0,earlyInstalls=0,replaceRows=0,patchRows=0,installs=0,
          npcWrites=0,npcVerified=0,objectResolved=0,objectWrites=0,objectVerified=0,
          skippedApply=0,skippedNpcVersions=0,retainedEvents=0,npcOnly=0,recovered=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;
  const auto mask=uint8_t((1u<<count)-1u);
  const MissionTicket ticket{1090u+stage,7000u+stage,0,stage+1u,7100u+stage,mask};
  HostMissionBarrier host;
  assert(host.Prepare(ticket,true)&&host.Ready(ticket,1,ticket.scene_epoch,true));
  OriginalObjectiveStoryScope scope{};
  scope.session[0]=42;scope.session[15]=uint8_t(70u+stage);
  scope.token=int64_t(ticket.nonce);scope.rosterRevision=217;scope.mission=0;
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
  auto events=[&](Guest& g,unsigned begin,unsigned end){
   assert(g.objects.Pending()==0);
   for(unsigned i=begin;i<end;++i){
    const int32_t event[]={scope.sceneEpoch,int32_t(g.key.rosterRevision),0,int32_t(ticket.nonce),
      int32_t(i+1u),int32_t(100u+i),0,int32_t(8401u+i),3,IO::Value(i)};
    assert(g.objects.CanAcceptPolledEvent()&&g.objects.Ingest(event,10,g.key));++accepted;
   }
   assert(g.objects.Pending()==end-begin);
  };
  for(uint8_t self=2;self<=count;++self){
   auto& g=peers[self-2u];++guests;
   assert(g.mission.AcceptPrepare(ticket,self,true)&&g.mission.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
   assert(host.Ready(ticket,self,ticket.scene_epoch,true));
   g.key.originalEpisode=1100u+stage;g.key.sceneEpoch=ticket.scene_epoch;g.key.rosterRevision=217;
   g.key.tokenLo=uint32_t(ticket.nonce);g.key.stage=uint8_t(ticket.stage);
   g.key.selfSlot=self;g.key.participants=mask;
   g.io.self=self;g.io.scene=2700u+100u*stage+10u*count+self;g.io.delayed=self==count;
   g.start=630000u+1000u*stage+100u*count+self;
   const int32_t npc[]={scope.sceneEpoch,91,1,7,130,240,350,750,0};
   assert(g.npcs.IngestScoped(g.key,npc,9,g.start,60));++npcAccepted;
   for(unsigned tick=1;tick<=3;++tick)human(g,tick,5u*(tick-1u),50);
   events(g,0,2);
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
    auto& g=peers[self-2u];auto& io=g.io;
    const auto at=g.start+offset;
    const bool early=io.delayed;
    const bool skip=early&&phase==1;
    const bool sourceUpdate=phase<=2;
    const bool newBatch=phase==0||(!early&&phase==1)||(early&&phase==2);
    if(phase==1||phase==2){
     const int32_t npc[]={scope.sceneEpoch,int32_t(91u+phase),1,7,
                         phase==1?160:180,phase==1?260:280,phase==1?380:390,phase==1?650:550,0};
     assert(g.npcs.IngestScoped(g.key,npc,9,at,phase==1?40u:30u));++npcAccepted;
     human(g,phase+3u,offset,phase==1?50u:40u);
     if(phase==1){assert(io.ow==2&&io.ov==2&&io.nv==1&&!g.objects.Pending());events(g,2,6);++refills;}
    }
    const unsigned before=phase==0?0u:phase==1||(phase==2&&early)?2u:6u;
    const unsigned after=phase==0||skip?2u:6u;
    const unsigned beforeNpc=phase==0?0u:phase==1?1u:phase==2?(early?1u:2u):(early?2u:3u);
    const unsigned afterNpc=phase==0||skip?1u:phase==1?2u:(early?2u:3u);
    const unsigned pendingBefore=phase==0?2u:phase==1||(phase==2&&early)?4u:0u;
    const unsigned pendingAfter=skip?4u:0u;
    assert(io.ow==before&&io.ov==before&&io.orr==before&&io.nr==beforeNpc&&io.nw==beforeNpc&&io.nv==beforeNpc&&
           g.objects.Pending()==pendingBefore);
    const auto pinnedHumans=g.humans;const auto pinnedNpcs=g.npcs;
    const auto oldModel=g.model.ReadInstalled();assert(oldModel);
    const auto priorStates=io.states;const auto priorNpc=io.npc;
    // Preview the current authoritative source rows before any local application.
    // This is a detached view, not a claim that an engine actor was updated.
    GuestSceneDisplayFrame frame{};
    assert(g.display.RefreshAndPoll(g.mission,committed,&snapshot,scope,ids,g.key,io.scene,g.barrier,g.humans,g.npcs,[at]{return at;},frame));
    const auto& b=frame.battle;const auto& objective=frame.objectives;
    const auto allyMask=uint8_t(mask&~(1u<<(self-1u)));
    const unsigned version=phase<2?phase:2u;
    const unsigned humanTick=3u+version,npcTick=91u+version;
    const auto wantNpc=IO::Npc(version);
    assert(b.visible&&b.replaceAll==(phase==0)&&b.humanTick==humanTick&&b.npcTick==npcTick&&
           b.allyMask==allyMask&&b.allyChangedMask==(sourceUpdate?allyMask:0)&&
           b.npcMask==(1u<<7)&&b.npcChangedMask==(sourceUpdate?(1u<<7):0)&&b.npcs[7]==wantNpc);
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
    auto install=[&]{
     assert(g.model.Install(frame));++installs;
     const auto model=g.model.ReadInstalled();
     assert(model&&model->visible&&model->scope==scope&&SameOriginalGuestCanonicalScope(model->launch,g.key)&&
            model->humanTick==humanTick&&model->npcTick==npcTick&&model->allyMask==allyMask&&model->npcMask==(1u<<7)&&
            model->objectives==frame.objectiveRows&&model->npcs==b.npcs&&model->allies==b.allies);
     for(uint8_t id=1;id<=count;++id){
      if(id==self){assert(model->allies[id].id==0);continue;}
      const OriginalHostAvatar want{id,100*id+int32_t(humanTick),-200*id,300*id,500*id+int32_t(humanTick),0};
      assert(model->allies[id]==want);
     }
    };
    if(early){install();if(sourceUpdate)++earlyInstalls;}
    else{
     const auto unchanged=g.model.ReadInstalled();
     assert(unchanged&&unchanged->visible==oldModel->visible&&unchanged->objectives==oldModel->objectives&&
            unchanged->allies==oldModel->allies&&unchanged->npcs==oldModel->npcs);
    }
    assert(io.ow==before&&io.ov==before&&io.orr==before&&io.nr==beforeNpc&&io.nw==beforeNpc&&io.nv==beforeNpc&&
           io.states==priorStates&&io.npc==priorNpc&&g.objects.Pending()==pendingBefore&&
           g.humans.SameAcceptedFrame(pinnedHumans,at)&&g.npcs.SameAcceptedFrame(pinnedNpcs,at)&&!g.barrier.OriginalGuestEngineApplied());
    if(sourceUpdate){assert(phase==0||priorNpc!=wantNpc);++previews;}
    if(skip){
     // A valid intermediate frame is visible, but no local application
     // poll happens in this fixture. Its successor must supersede it.
     const auto installed=g.model.ReadInstalled();
     assert(installed&&installed->npcTick==92&&installed->npcs[7]==IO::Npc(1)&&io.npc==IO::Npc(0)&&
            io.nv==1&&io.ow==2&&io.ov==2&&g.objects.Pending()==4);
     ++skippedApply;++skippedNpcVersions;retainedEvents+=g.objects.Pending();++polls;
     continue;
    }
    if(early&&phase==2){
     assert(oldModel->visible&&oldModel->npcTick==92&&oldModel->npcs[7]==IO::Npc(1)&&priorNpc==IO::Npc(0));
     ++recovered;
    }
    const auto status=g.apply.Tick(io,g.barrier,g.key,io.scene,g.humans,g.npcs,g.objects,at);
    assert(status==OriginalCanonicalApplyStatus::Applied&&!g.objects.Poisoned()&&g.objects.Pending()==pendingAfter&&
           io.ow==after&&io.ov==after&&io.orr==after&&io.nr==afterNpc&&io.nw==afterNpc&&io.nv==afterNpc&&io.npc==wantNpc);
    for(unsigned i=0;i<6;++i)assert(io.states[i]==(i<after?IO::Value(i):255u));
    if(!early)install();
    assert(io.ow==after&&io.ov==after&&io.nw==afterNpc&&io.nv==afterNpc&&
           g.humans.SameAcceptedFrame(pinnedHumans,at)&&g.npcs.SameAcceptedFrame(pinnedNpcs,at)&&!g.barrier.OriginalGuestEngineApplied());
    ++polls;
    if(newBatch)++completed;
    else if(phase==2){assert(!early&&before==after&&beforeNpc+1u==afterNpc&&priorStates==io.states&&priorNpc!=io.npc);++npcOnly;}
    else{assert(before==after&&beforeNpc==afterNpc&&priorStates==io.states&&priorNpc==io.npc);++quiet;}
    if(phase==4){
     assert(g.npcs.Fresh(at)&&!g.npcs.Fresh(at+1u)&&g.humans.Fresh(at+1u));
     npcWrites+=io.nw;npcVerified+=io.nv;objectResolved+=io.orr;objectWrites+=io.ow;objectVerified+=io.ov;
    }
   }
  }
 }
 assert(cases==6&&guests==12&&humanAccepted==60&&npcAccepted==36&&accepted==72&&captures==18&&polls==60&&
        completed==24&&quiet==24&&refills==12&&previews==36&&earlyInstalls==18&&replaceRows==24&&patchRows==36&&
        installs==60&&npcWrites==30&&npcVerified==30&&objectResolved==72&&objectWrites==72&&objectVerified==72&&
        skippedApply==6&&skippedNpcVersions==6&&retainedEvents==24&&npcOnly==6&&recovered==6);
 std::cout<<"ORIGINAL_COMMITTED_DISPLAY_SUPERSEDED_NPC_BEFORE_APPLY_PASS cases="<<cases<<" guests="<<guests
          <<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted<<" accepted="<<accepted
          <<" captures="<<captures<<" polls="<<polls<<" completed="<<completed<<" quiet="<<quiet
          <<" refills="<<refills<<" previews="<<previews<<" earlyInstalls="<<earlyInstalls
          <<" replaceRows="<<replaceRows<<" patchRows="<<patchRows<<" installs="<<installs
          <<" npcWrites="<<npcWrites<<" npcVerified="<<npcVerified<<" objectResolved="<<objectResolved
          <<" objectWrites="<<objectWrites<<" objectVerified="<<objectVerified
          <<" skippedApply="<<skippedApply<<" skippedNpcVersions="<<skippedNpcVersions<<" retainedEvents="<<retainedEvents
          <<" npcOnly="<<npcOnly<<" recovered="<<recovered
          <<" synthetic callbacks and detached display only\n";
}
} // namespace bo_story
