// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "guest_committed_display_loop.hpp"
#include "guest_scene_display_model.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void TestCommittedDisplaySkippedEmptyNpcFrame(){
 using namespace blackcoop;
 constexpr std::array<OriginalObjectiveDescriptorId,2> ids{{
  {1,5,2,6,3,7,4,8},{8,4,7,3,6,2,5,1}}};
 struct IO {
  uint8_t self=0;uint64_t scene=0;bool blocked=false;
  OriginalNpcValue npc{},expectedNpc{};
  std::array<unsigned,32> npcSlotWrites{},npcSlotVerified{};
  unsigned npcAttempts=0,npcDeferred=0;
  std::array<uint8_t,6> states{{255,255,255,255,255,255}};
  unsigned nr=0,nw=0,nv=0,attempts=0,orr=0,ow=0,ov=0;
  uint64_t OriginalScene()const{return scene;}
  uint32_t NpcActor(uint8_t slot)const{return 0xD10000u+uint32_t(self)*0x10000u+uint32_t(slot)*0x100u;}
  uint32_t Actor(unsigned i)const{return 0xD60000u+uint32_t(self)*0x10000u+i*0x100u;}
  static uint8_t Value(unsigned i){return uint8_t((i+1u)%4u);}
  bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& gen){
   assert(slot==expectedNpc.slot&&(slot==7||slot==18)&&nr==nw&&nw==nv&&!npcSlotWrites[slot]);
   ++npcAttempts;if(blocked&&slot==7){++npcDeferred;return false;}
   actor=NpcActor(slot);gen=850u+uint64_t(self)*32u+slot;++nr;return true;
  }
  bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t gen)const{
   return slot==expectedNpc.slot&&(slot==7||slot==18)&&actor==NpcActor(slot)&&gen==850u+uint64_t(self)*32u+slot;
  }
  bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nr==nw+1u&&nw==nv&&actor==NpcActor(v.slot)&&v==expectedNpc&&!npcSlotWrites[v.slot]);
   npc=v;++nw;++npcSlotWrites[v.slot];return true;
  }
  bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& v){
   assert(nw==nv+1u&&actor==NpcActor(v.slot)&&npc==v&&v==expectedNpc&&npcSlotWrites[v.slot]==1&&!npcSlotVerified[v.slot]);
   ++nv;++npcSlotVerified[v.slot];return true;
  }
  bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& gen){
   assert((expectedNpc.slot==255u||(nv&&npc==expectedNpc))&&nr==nw&&nw==nv&&orr==ow&&ov==ow&&ow<states.size()&&key==8401u+ow&&kind==3);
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
          npcAttempts=0,npcDeferred=0,npcVerified=0,emptyFrames=0,restoredFrames=0,skippedInstalls=0,recoveredInstalls=0,waitingWithoutWrites=0;
 for(unsigned stage=0;stage<2;++stage)for(uint8_t count=2;count<=4;++count){
  ++cases;
  const auto mask=uint8_t((1u<<count)-1u);
  const MissionTicket ticket{940u+stage,5800u+stage,0,stage+1u,5900u+stage,mask};
  HostMissionBarrier host;
  assert(host.Prepare(ticket,true)&&host.Ready(ticket,1,ticket.scene_epoch,true));
  OriginalObjectiveStoryScope scope{};
  scope.session[0]=42;scope.session[15]=uint8_t(70u+stage);
  scope.token=int64_t(ticket.nonce);scope.rosterRevision=181;scope.mission=0;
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
  const OriginalNpcValue firstNpc{7,0,130,240,350,750},nextNpc{18,0,170,280,390,620};
  auto npc=[&](Guest& g,const OriginalNpcValue& v,unsigned tick,unsigned offset,unsigned budget){
   g.io.expectedNpc=v;
   const int32_t words[]={scope.sceneEpoch,int32_t(tick),1,v.slot,v.x,v.y,v.z,v.healthCenti,v.flags};
   assert(g.npcs.IngestScoped(g.key,words,9,g.start+offset,budget));++npcAccepted;
  };
  for(uint8_t self=2;self<=count;++self){
   auto& g=peers[self-2u];++guests;
   assert(g.mission.AcceptPrepare(ticket,self,true)&&g.mission.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
   assert(host.Ready(ticket,self,ticket.scene_epoch,true));
   g.key.originalEpisode=950u+stage;g.key.sceneEpoch=ticket.scene_epoch;g.key.rosterRevision=181;
   g.key.tokenLo=uint32_t(ticket.nonce);g.key.stage=uint8_t(ticket.stage);
   g.key.selfSlot=self;g.key.participants=mask;
   g.io.self=self;g.io.scene=2700u+100u*stage+10u*count+self;g.io.blocked=self==count;
   g.start=510000u+1000u*stage+100u*count+self;
   npc(g,firstNpc,91,0,60);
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
    if(phase==1){
     // An authenticated empty NPC table is a valid source, not a hide or
     // a native removal instruction. It supersedes the deferred identity.
     const int32_t empty[]={scope.sceneEpoch,92,0};
     io.expectedNpc={};
     assert(g.npcs.IngestScoped(g.key,empty,3,at,40));++npcAccepted;
     assert(g.barrier.Observe(g.key,io.scene,g.humans,g.npcs,at));
    }
    if(phase==2){
     npc(g,nextNpc,93,offset,30);human(g,4,offset,40);io.blocked=false;
    }
    const unsigned expectedNpcWrites=delayed?(phase<2?0u:1u):(phase<2?1u:2u);
    const bool waitingNpc=delayed&&phase==0;
    const unsigned done=delayed?(phase==0?0u:phase==1?4u:6u):(phase==0?4u:6u);
    const bool waits=done<6;
    const auto oldModel=g.model.ReadInstalled();assert(oldModel);
    const auto pinnedHumans=g.humans;const auto pinnedNpcs=g.npcs;
    const auto status=g.apply.Tick(io,g.barrier,g.key,io.scene,g.humans,g.npcs,g.objects,at);
    assert(status==(waits?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
           !g.objects.Poisoned()&&g.objects.Pending()==6u-done&&io.ow==done&&io.ov==done&&io.orr==done);
    assert(io.nr==expectedNpcWrites&&io.nw==expectedNpcWrites&&io.nv==expectedNpcWrites&&
           io.npc==(phase<2?(delayed?OriginalNpcValue{}:firstNpc):nextNpc)&&
           io.npcSlotWrites[7]==(delayed?0u:1u)&&io.npcSlotWrites[18]==(phase>=2?1u:0u)&&
           io.npcSlotVerified==io.npcSlotWrites);
    if(waitingNpc){assert(!io.attempts&&!io.ow&&g.objects.Pending()==6);++waitingWithoutWrites;}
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
    const unsigned npcTick=phase==0?91u:phase==1?92u:93u;
    const uint32_t npcMask=phase==0?(1u<<7):phase==1?0u:(1u<<18);
    const uint32_t changed=phase<2?(1u<<7):phase==2?(1u<<18):0u;
    assert(b.visible&&b.replaceAll==(phase==0)&&b.humanTick==humanTick&&b.npcTick==npcTick&&
           b.allyMask==allyMask&&b.allyChangedMask==((phase==0||phase==2)?allyMask:0)&&
           b.npcMask==npcMask&&b.npcChangedMask==changed);
    assert(b.npcs[7]==(phase==0?firstNpc:OriginalNpcValue{})&&
           b.npcs[18]==(phase>=2?nextNpc:OriginalNpcValue{}));
    if(phase==1)++emptyFrames;
    if(phase==2)++restoredFrames;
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
    // The delayed guests miss the entire empty-table installation,
    // including its two objective changes. The producer still advances
    // its baseline. The next patch has no slot-7 removal or row-0 hint.
    const bool skip=delayed&&phase==1;
    if(skip){
     ++skippedInstalls;
     assert(oldModel->visible&&oldModel->npcMask==(1u<<7)&&oldModel->npcs[7]==firstNpc&&
            oldModel->objectives.size()==2&&oldModel->objectives[0]==(OriginalObjectiveValue{ids[0],1u,1u}));
    }else{
     if(delayed&&phase==2){
      assert(oldModel->visible&&oldModel->npcMask==(1u<<7)&&oldModel->npcs[7]==firstNpc&&
             oldModel->objectives.size()==2&&oldModel->objectives[0]==(OriginalObjectiveValue{ids[0],1u,1u}));
      assert(!b.replaceAll&&b.npcChangedMask==(1u<<18)&&rows.size()==1&&rows[0].row==1);
      ++recoveredInstalls;
     }
     assert(g.model.Install(frame));++installs;
    }
    const auto model=g.model.ReadInstalled();
    if(skip){
     assert(model&&model->visible==oldModel->visible&&model->npcMask==oldModel->npcMask&&
            model->npcs==oldModel->npcs&&model->objectives==oldModel->objectives&&model->allies==oldModel->allies);
    }else{
    assert(model&&model->visible&&model->scope==scope&&SameOriginalGuestCanonicalScope(model->launch,g.key)&&
           model->humanTick==humanTick&&model->npcTick==npcTick&&model->allyMask==allyMask&&model->npcMask==npcMask&&
           model->objectives==frame.objectiveRows&&model->npcs==b.npcs&&model->allies==b.allies);
    for(uint8_t id=1;id<=count;++id){
     if(id==self){assert(model->allies[id].id==0);continue;}
     const OriginalHostAvatar want{id,100*id+int32_t(humanTick),-200*id,300*id,500*id+int32_t(humanTick),0};
     assert(model->allies[id]==want);
    }
    }
    assert(io.attempts==beforeAttempts&&io.npcAttempts==beforeNpcAttempts&&io.nw==beforeNpcWrites&&
           io.ow==done&&io.ov==done&&g.objects.Pending()==6u-done&&
           g.humans.SameAcceptedFrame(pinnedHumans,at)&&g.npcs.SameAcceptedFrame(pinnedNpcs,at)&&!g.barrier.OriginalGuestEngineApplied());
    ++polls;if(waits){++waiting;++pendingVisible;}
    if((delayed&&phase==2)||(!delayed&&phase==1))++completed;
    if(phase==4){
     ++quiet;assert(g.npcs.Fresh(at)&&!g.npcs.Fresh(at+1u)&&g.humans.Fresh(at+1u));
     npcWrites+=io.nw;npcVerified+=io.nv;npcAttempts+=io.npcAttempts;npcDeferred+=io.npcDeferred;
     attempts+=io.attempts;objectWrites+=io.ow;objectVerified+=io.ov;
    }
   }
  }
 }
 assert(cases==6&&guests==12&&humanAccepted==48&&npcAccepted==36&&accepted==72&&captures==18&&
        polls==60&&waiting==18&&completed==12&&quiet==12&&replaceRows==24&&patchRows==36&&pendingVisible==18&&
        installs==54&&npcWrites==18&&npcVerified==18&&npcAttempts==24&&npcDeferred==6&&
        attempts==72&&objectWrites==72&&objectVerified==72&&emptyFrames==12&&restoredFrames==12&&
        skippedInstalls==6&&recoveredInstalls==6&&waitingWithoutWrites==6);
 std::cout<<"ORIGINAL_COMMITTED_DISPLAY_SKIPPED_EMPTY_NPC_FRAME_PASS cases="<<cases<<" guests="<<guests
          <<" humanAccepted="<<humanAccepted<<" npcAccepted="<<npcAccepted<<" accepted="<<accepted
          <<" captures="<<captures<<" polls="<<polls<<" waiting="<<waiting<<" completed="<<completed
          <<" quiet="<<quiet<<" replaceRows="<<replaceRows<<" patchRows="<<patchRows
          <<" pendingVisible="<<pendingVisible<<" installs="<<installs<<" npcWrites="<<npcWrites
          <<" attempts="<<attempts<<" objectWrites="<<objectWrites<<" objectVerified="<<objectVerified
          <<" npcAttempts="<<npcAttempts<<" npcDeferred="<<npcDeferred<<" npcVerified="<<npcVerified
          <<" emptyFrames="<<emptyFrames<<" restoredFrames="<<restoredFrames
          <<" skippedInstalls="<<skippedInstalls<<" recoveredInstalls="<<recoveredInstalls<<" waitingWithoutWrites="<<waitingWithoutWrites
          <<" synthetic callbacks and detached display only\n";
}
} // namespace bo_story
