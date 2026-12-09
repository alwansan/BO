// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Ordinary accepted pose rows, detached display lifetimes only.
#pragma once
#include "committed_body_display_consumer.hpp"
#include "committed_body_motion_display.hpp"
#include "host_committed_puppet_values.hpp"
#include "guest_committed_puppet_values.hpp"
#include <cassert>
#include <iostream>

namespace bo_story {
inline void OrdinaryCommittedBodyDisplayTransitions(){
    using namespace blackcoop;
    using namespace bo_bridge;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        for(uint8_t self=1;self<=count;++self){
            const uint8_t other=uint8_t(mask&~(1u<<(self-1)));
            HostMissionBarrier host;
            GuestMissionBarrier guest;
            CommittedBodyDisplayConsumer consumer;
            CommittedBodyMotionDisplay motion;
            BodyDisplayChange frame{};
            CommittedBodyMotionDisplayState motionFrame{};
            MissionTicket ticket{171,990,0,1,990,mask},commit{};
            uint64_t now=14000,lifetime=1;
            for(unsigned stage=0;stage<2;++stage){
                if(!stage){
                    assert(host.Prepare(ticket,true));
                    if(self!=1)assert(guest.AcceptPrepare(ticket,self,true));
                }else{
                    const MissionTicket next{171,991,0,2,991,mask};
                    assert(host.PrepareNext(ticket,next,true,true));
                    if(self!=1)assert(guest.AcceptNextPrepare(ticket,next,true));
                    // The consumer deliberately skips loading-time polls.
                    ticket=next;++lifetime;
                }
                if(self!=1)assert(guest.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
                for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
                assert(host.Commit(commit)&&commit==ticket);
                if(self!=1)assert(guest.AcceptCommit(commit,true));
                OriginalBotPuppetPlanner planner;
                OriginalPuppetCanonicalPoseGate gate;
                std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
                pool[7]={111,222,333,444,555};
                for(uint8_t i=0;i<3;++i)
                    pool[31-i]={0,0,uint32_t(10+i),uint32_t(20+i),uint32_t(30+i)};
                const std::array<uint64_t,5> generations{0,11,22,33,44};
                OriginalBotLookPlan plan{};
                assert(planner.Bind(ticket.scene_epoch,self,mask,true,true)&&planner.Plan(pool,generations,plan));
                assert(gate.Arm(ticket.scene_epoch,ticket.nonce,self,mask,true,true));
                OriginalAllOtherHumansSource hostSource;
                OriginalGuestHostWorldInbox world;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=100+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=30;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                CanonicalHumanFrame sample{};
                sample.sceneEpoch=ticket.scene_epoch;sample.self=self;sample.rosterMask=mask;
                for(uint8_t id=1;id<=count;++id)
                    sample.humans[id]={id,1000*id,200*id,-300*id,1000*id,0};
                auto publish=[&]{
                    ++sample.tick;sample.receiptMs=now;
                    std::array<int32_t,28> words{};
                    size_t at=0;
                    words[at++]=int32_t(ticket.scene_epoch);
                    if(self==1){
                        words[at++]=30;words[at++]=int32_t(sample.tick);
                        words[at++]=1;words[at++]=count-1;
                    }else{
                        words[at++]=int32_t(sample.tick);words[at++]=self;words[at++]=count;
                    }
                    for(uint8_t id=1;id<=count;++id){
                        if(self==1&&id==1)continue;
                        const auto& v=sample.humans[id];
                        const int32_t row[]={v.id,v.xCm,v.yCm,v.zCm,v.yawCentiDeg,v.flags};
                        for(auto x:row)words[at++]=x;
                    }
                    if(self==1)assert(hostSource.Ingest(words.data(),at,now));
                    else{
                        assert(world.IngestScoped(key,words.data(),at,now));
                        if(sample.tick==1){
                            const int32_t n[]={int32_t(ticket.scene_epoch),1,0};
                            assert(npcs.IngestScoped(key,n,3,now));
                        }
                        assert(barrier.Observe(key,88,world,npcs,now)==(sample.tick>=3));
                    }
                };
                auto poll=[&]{
                    std::optional<PuppetPoseBatch> current;
                    if(self==1)current=ReadCommittedHostPuppetValues(host,ticket,30,hostSource,
                        gate,pool,generations,true,true,true,now);
                    else current=ReadCommittedGuestPuppetValues(guest,ticket,key,88,barrier,
                        world,npcs,gate,pool,generations,true,true,now);
                    assert(consumer.Poll(ticket,self,lifetime,current,frame));
                    assert(motion.Poll(ticket,self,lifetime,30,current,motionFrame));
                    assert(motionFrame.display.current.visibleMask==frame.current.visibleMask&&
                        motionFrame.display.current.sourceTick==frame.current.sourceTick&&
                        motionFrame.display.current.receiptMs==frame.current.receiptMs);
                    assert(!motionFrame.desiredClip[self]);
                };
                auto full=[&]{
                    assert(frame.current.visibleMask==other&&frame.current.self==self&&
                        frame.current.ticket==ticket&&frame.current.sourceTick==sample.tick&&
                        frame.current.receiptMs==sample.receiptMs&&
                        !frame.current.bodies[self].id);
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self)continue;
                        const auto& row=frame.current.bodies[id];
                        assert(row.id==id&&row.xCm==sample.humans[id].xCm&&
                            row.flags==sample.humans[id].flags&&row.humanGeneration==generations[id]);
                    }
                };
                for(unsigned i=0;i<3;++i){now+=10;publish();}
                PuppetPoseBatch accepted{};
                assert(gate.Accept(plan,pool,generations,sample,now,accepted));
                poll();full();
                for(uint8_t id=1;id<=count;++id)
                    assert(motionFrame.desiredClip[id]==(id==self?0u:1u));
                assert(frame.replaceAll&&frame.addedMask==other&&
                    frame.retiredMask==(stage?other:0)&&!frame.movedMask);
                const auto retained=frame.current;
                now+=10;publish();
                assert(gate.AcceptContinuing(pool,generations,sample,now,accepted));
                poll();full();assert(!frame.replaceAll&&!frame.movedMask&&!frame.addedMask&&!frame.retiredMask);
                const uint8_t moving=self==1?2:1;
                now+=10;sample.humans[moving].xCm+=45;sample.humans[moving].flags=2;publish();
                assert(gate.AcceptContinuing(pool,generations,sample,now,accepted));
                poll();full();
                assert(!frame.replaceAll&&frame.movedMask==uint8_t(1u<<(moving-1))&&
                    !frame.addedMask&&!frame.retiredMask);
                // The next valid source arrives before its pinned pose.
                now+=10;publish();poll();
                assert(!frame.current.visibleMask&&frame.retiredMask==other&&!frame.addedMask);
                for(auto clip:motionFrame.desiredClip)assert(!clip);
                poll();assert(!frame.current.visibleMask&&!frame.retiredMask);
                assert(gate.AcceptContinuing(pool,generations,sample,now,accepted));
                poll();full();assert(frame.replaceAll&&frame.addedMask==other&&!frame.retiredMask);
                assert(retained.bodies[moving].xCm+45==frame.current.bodies[moving].xCm);
                auto clips=[&](uint8_t walking){
                    for(uint8_t id=1;id<=count;++id)
                        assert(motionFrame.desiredClip[id]==(id==self?0u:id==walking?2u:1u));
                };
                auto step=[&]{
                    now+=10;publish();
                    assert(gate.AcceptContinuing(pool,generations,sample,now,accepted));
                    poll();full();
                };
                clips(0); // reacquired body starts idle, not old history
                for(uint8_t peer=1;peer<=count;++peer){
                    if(peer==self)continue;
                    // Distinct accepted X/Z moves establish walking intent
                    // for this peer only; a duplicate poll is not a sample.
                    sample.humans[peer].zCm+=40;step();clips(0);
                    poll();clips(0);
                    sample.humans[peer].xCm+=40;step();clips(peer);
                    poll();clips(peer);
                    // Changing only height/yaw while feet stop is two
                    // ordinary stationary samples under the existing policy.
                    sample.humans[peer].yCm+=20;sample.humans[peer].yawCentiDeg+=100;
                    step();clips(peer);
                    sample.humans[peer].yCm+=20;sample.humans[peer].yawCentiDeg+=100;
                    step();clips(0);
                }
                // Leave one peer walking at the stage boundary so a skipped
                // loading poll cannot carry its clip to the next lifetime.
                sample.humans[moving].zCm+=40;step();clips(0);
                sample.humans[moving].zCm+=40;step();clips(moving);
                now+=10;
            }
        }
    }
    std::cout<<"ORIGINAL_COMMITTED_BODY_DISPLAY_TRANSITIONS_PASS each perspective, absolute rows, stationary tick, independent motion, hide and replace, new stage without loading poll; detached only\n";
    std::cout<<"ORIGINAL_COMMITTED_BODY_MOTION_DISPLAY_PASS gated per-peer feet motion, duplicate poll, stationary feet despite height/yaw changes, source loss and new stage; cosmetic intent only\n";
}
inline void OrdinaryCommittedBodyMotionThresholds(){
    using namespace blackcoop;
    using namespace bo_bridge;
    unsigned perspectives=0, samples=0, duplicates=0, rows=0, walking=0;
    unsigned cadenceFast=0,cadenceSlow=0,cadenceDuplicate=0,cadenceRows=0;
    unsigned cadenceDivergence=0,cadenceFastWalk=0,cadenceSlowWalk=0;
    unsigned burstFrames=0,burstSameReceipt=0,burstAdvancing=0,burstRows=0,burstWalk=0,burstRepeated=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        for(uint8_t self=1;self<=count;++self){
            const uint8_t other=uint8_t(mask&~(1u<<(self-1)));
            HostMissionBarrier host;
            GuestMissionBarrier guest;
            CommittedBodyDisplayConsumer consumer;
            CommittedBodyMotionDisplay motion;
            BodyDisplayChange frame{};
            CommittedBodyMotionDisplayState motionFrame{};
            MissionTicket ticket{171,990,0,1,990,mask},commit{};
            uint64_t now=14000,lifetime=1;
            for(unsigned stage=0;stage<1;++stage){
                if(!stage){
                    assert(host.Prepare(ticket,true));
                    if(self!=1)assert(guest.AcceptPrepare(ticket,self,true));
                }else{
                    const MissionTicket next{171,991,0,2,991,mask};
                    assert(host.PrepareNext(ticket,next,true,true));
                    if(self!=1)assert(guest.AcceptNextPrepare(ticket,next,true));
                    // The consumer deliberately skips loading-time polls.
                    ticket=next;++lifetime;
                }
                if(self!=1)assert(guest.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
                for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
                assert(host.Commit(commit)&&commit==ticket);
                if(self!=1)assert(guest.AcceptCommit(commit,true));
                OriginalBotPuppetPlanner planner;
                OriginalPuppetCanonicalPoseGate gate;
                std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
                pool[7]={111,222,333,444,555};
                for(uint8_t i=0;i<3;++i)
                    pool[31-i]={0,0,uint32_t(10+i),uint32_t(20+i),uint32_t(30+i)};
                const std::array<uint64_t,5> generations{0,11,22,33,44};
                OriginalBotLookPlan plan{};
                assert(planner.Bind(ticket.scene_epoch,self,mask,true,true)&&planner.Plan(pool,generations,plan));
                assert(gate.Arm(ticket.scene_epoch,ticket.nonce,self,mask,true,true));
                OriginalAllOtherHumansSource hostSource;
                OriginalGuestHostWorldInbox world;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=100+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=30;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                CanonicalHumanFrame sample{};
                sample.sceneEpoch=ticket.scene_epoch;sample.self=self;sample.rosterMask=mask;
                for(uint8_t id=1;id<=count;++id)
                    sample.humans[id]={id,1000*id,200*id,-300*id,1000*id,0};
                auto publish=[&]{
                    ++sample.tick;sample.receiptMs=now;
                    std::array<int32_t,28> words{};
                    size_t at=0;
                    words[at++]=int32_t(ticket.scene_epoch);
                    if(self==1){
                        words[at++]=30;words[at++]=int32_t(sample.tick);
                        words[at++]=1;words[at++]=count-1;
                    }else{
                        words[at++]=int32_t(sample.tick);words[at++]=self;words[at++]=count;
                    }
                    for(uint8_t id=1;id<=count;++id){
                        if(self==1&&id==1)continue;
                        const auto& v=sample.humans[id];
                        const int32_t row[]={v.id,v.xCm,v.yCm,v.zCm,v.yawCentiDeg,v.flags};
                        for(auto x:row)words[at++]=x;
                    }
                    if(self==1)assert(hostSource.Ingest(words.data(),at,now));
                    else{
                        assert(world.IngestScoped(key,words.data(),at,now));
                        if(sample.tick==1){
                            const int32_t n[]={int32_t(ticket.scene_epoch),1,0};
                            assert(npcs.IngestScoped(key,n,3,now));
                        }
                        assert(barrier.Observe(key,88,world,npcs,now)==(sample.tick>=3));
                    }
                };
                auto poll=[&]{
                    std::optional<PuppetPoseBatch> current;
                    if(self==1)current=ReadCommittedHostPuppetValues(host,ticket,30,hostSource,
                        gate,pool,generations,true,true,true,now);
                    else current=ReadCommittedGuestPuppetValues(guest,ticket,key,88,barrier,
                        world,npcs,gate,pool,generations,true,true,now);
                    assert(consumer.Poll(ticket,self,lifetime,current,frame));
                    assert(motion.Poll(ticket,self,lifetime,30,current,motionFrame));
                    assert(motionFrame.display.current.visibleMask==frame.current.visibleMask&&
                        motionFrame.display.current.sourceTick==frame.current.sourceTick&&
                        motionFrame.display.current.receiptMs==frame.current.receiptMs);
                    assert(!motionFrame.desiredClip[self]);
                };
                auto full=[&]{
                    assert(frame.current.visibleMask==other&&frame.current.self==self&&
                        frame.current.ticket==ticket&&frame.current.sourceTick==sample.tick&&
                        frame.current.receiptMs==sample.receiptMs&&
                        !frame.current.bodies[self].id);
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self)continue;
                        const auto& row=frame.current.bodies[id];
                        assert(row.id==id&&row.xCm==sample.humans[id].xCm&&
                            row.flags==sample.humans[id].flags&&row.humanGeneration==generations[id]);
                    }
                };
                for(unsigned i=0;i<3;++i){now+=10;publish();}
                PuppetPoseBatch accepted{};
                assert(gate.Accept(plan,pool,generations,sample,now,accepted));
                poll();full();
                const auto initial=frame.current;
                ++perspectives;
                // With 40ms between distinct accepted sources the existing
                // feet threshold is exactly 4cm. Test actual accepted body
                // rows, not raw input magnitude or a new animation policy.
                // Group A: equal boundary, diagonal above, below boundary.
                // Group B: diagonal above, equal boundary, axial above.
                // All coordinates are valid, with independently fixed IDs.
                for(unsigned phase=1;phase<=6;++phase){
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self)continue;
                        const bool groupA=((id<self?id:id-1)%2)==1;
                        auto& body=sample.humans[id];
                        if(groupA){
                            if(phase<=2)body.xCm+=4;
                            else if(phase<=4){body.xCm+=3;body.zCm+=3;}
                            else body.xCm+=3;
                        }else{
                            if(phase<=2){body.xCm+=3;body.zCm+=3;}
                            else if(phase<=4)body.zCm-=4;
                            else body.zCm-=5;
                        }
                    }
                    now+=40;publish();
                    assert(gate.AcceptContinuing(pool,generations,sample,now,accepted));
                    poll();full();++samples;
                    assert(!frame.replaceAll&&!frame.addedMask&&!frame.retiredMask&&frame.movedMask==other);
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self)continue;
                        const bool groupA=((id<self?id:id-1)%2)==1;
                        const bool expectedWalk=groupA?(phase==4||phase==5):(phase==2||phase==3||phase==6);
                        const auto& row=frame.current.bodies[id];
                        const auto& expected=sample.humans[id];
                        assert(SameBodyDisplayAssignment(row,initial.bodies[id])&&
                            row.xCm==expected.xCm&&row.yCm==expected.yCm&&row.zCm==expected.zCm&&
                            row.yawCentiDeg==expected.yawCentiDeg&&row.flags==expected.flags&&
                            motionFrame.desiredClip[id]==(expectedWalk?2u:1u));
                        ++rows;if(expectedWalk)++walking;
                    }
                    const auto clips=motionFrame.desiredClip;
                    poll();full();++duplicates;
                    assert(motionFrame.desiredClip==clips&&!frame.replaceAll&&
                        !frame.addedMask&&!frame.retiredMask&&!frame.movedMask);
                }
                // Separate consumers, seeded from the same still-current
                // committed body batch. Different polling cadence is not a
                // change to the authenticated source or its receive clock.
                CommittedBodyMotionDisplay fast,slow;
                CommittedBodyMotionDisplayState f{},s{};
                const auto currentSource=[&]{
                    if(self==1)return ReadCommittedHostPuppetValues(host,ticket,30,hostSource,
                        gate,pool,generations,true,true,true,now);
                    return ReadCommittedGuestPuppetValues(guest,ticket,key,88,barrier,
                        world,npcs,gate,pool,generations,true,true,now);
                };
                const auto seed=currentSource();
                assert(seed&&fast.Poll(ticket,self,lifetime,30,seed,f)&&
                    slow.Poll(ticket,self,lifetime,30,seed,s));
                const uint8_t moving=self==1?2:1;
                for(uint8_t id=1;id<=count;++id){
                    assert(f.desiredClip[id]==(id==self?0u:1u));
                    assert(s.desiredClip[id]==f.desiredClip[id]);
                }
                // Six new sources at 10ms intervals fit the existing guest
                // NPC budget even after the preceding threshold scenario.
                // The slow consumer skips the first moving and stationary
                // observation, not a source publication.
                for(unsigned phase=1;phase<=6;++phase){
                    if(phase<=3)sample.humans[moving].xCm+=20;
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self)continue;
                        sample.humans[id].yawCentiDeg+=10;
                        sample.humans[id].flags=int32_t((id+phase)%4);
                    }
                    now+=10;publish();
                    assert(gate.AcceptContinuing(pool,generations,sample,now,accepted));
                    const auto selected=currentSource();
                    assert(selected&&fast.Poll(ticket,self,lifetime,30,selected,f));
                    ++cadenceFast;
                    const bool fastWalk=phase>=2&&phase<=4;
                    if(fastWalk)++cadenceFastWalk;
                    assert(f.display.current.visibleMask==other&&
                        f.display.current.sourceTick==sample.tick&&f.display.current.receiptMs==now&&
                        !f.display.replaceAll&&!f.display.retiredMask&&!f.display.addedMask);
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self){assert(!f.desiredClip[id]);continue;}
                        const auto& body=f.display.current.bodies[id];
                        const auto& source=sample.humans[id];
                        assert(SameBodyDisplayAssignment(body,initial.bodies[id])&&
                            body.xCm==source.xCm&&body.yCm==source.yCm&&body.zCm==source.zCm&&
                            body.yawCentiDeg==source.yawCentiDeg&&body.flags==source.flags&&
                            f.desiredClip[id]==(id==moving&&fastWalk?2u:1u));
                        ++cadenceRows;
                    }
                    if(phase==1||phase==4)continue;
                    assert(slow.Poll(ticket,self,lifetime,30,selected,s));
                    ++cadenceSlow;
                    const bool slowWalk=phase==3||phase==5;
                    if(slowWalk)++cadenceSlowWalk;
                    if(fastWalk!=slowWalk)++cadenceDivergence;
                    assert(s.display.current.visibleMask==other&&
                        s.display.current.sourceTick==sample.tick&&s.display.current.receiptMs==now&&
                        !s.display.replaceAll&&!s.display.retiredMask&&!s.display.addedMask);
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self){assert(!s.desiredClip[id]);continue;}
                        const auto& body=s.display.current.bodies[id];
                        assert(SameBodyDisplayAssignment(body,f.display.current.bodies[id])&&
                            SameBodyDisplayPose(body,f.display.current.bodies[id])&&
                            s.desiredClip[id]==(id==moving&&slowWalk?2u:1u));
                        ++cadenceRows;
                    }
                    if(phase==2||phase==5){
                        const auto clips=s.desiredClip;
                        assert(slow.Poll(ticket,self,lifetime,30,selected,s));
                        ++cadenceDuplicate;
                        assert(s.desiredClip==clips&&s.display.current.sourceTick==sample.tick&&
                            s.display.current.receiptMs==now&&!s.display.replaceAll&&
                            !s.display.retiredMask&&!s.display.addedMask&&!s.display.movedMask);
                        for(uint8_t id=1;id<=count;++id)if(id!=self){
                            assert(SameBodyDisplayAssignment(s.display.current.bodies[id],f.display.current.bodies[id])&&
                                SameBodyDisplayPose(s.display.current.bodies[id],f.display.current.bodies[id]));
                            ++cadenceRows;
                        }
                    }
                }
                // Distinct valid source ticks may share one receiver clock
                // millisecond. The absolute pose must still advance, but
                // only a strictly newer receipt can advance the cosmetic
                // motion observation. No source clock is artificially renewed.
                CommittedBodyMotionDisplay burst;
                CommittedBodyMotionDisplayState b{};
                const auto burstSeed=currentSource();
                assert(burstSeed&&burst.Poll(ticket,self,lifetime,30,burstSeed,b));
                const auto baseline=b.display.current;
                for(unsigned phase=1;phase<=8;++phase){
                    const bool coTimed=phase==2||phase==3||phase==6||phase==7;
                    const auto previous=b.display.current;
                    if(!coTimed)++now;
                    if(phase==1||phase==2)sample.humans[moving].xCm+=20;
                    if(phase==3)sample.humans[moving].xCm-=10;
                    if(phase==4)sample.humans[moving].xCm-=20;
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self)continue;
                        sample.humans[id].yawCentiDeg+=1;
                        sample.humans[id].flags=int32_t((id+phase)%4);
                    }
                    publish();
                    assert(gate.AcceptContinuing(pool,generations,sample,now,accepted));
                    const auto selected=currentSource();
                    assert(selected&&burst.Poll(ticket,self,lifetime,30,selected,b));
                    ++burstFrames;
                    if(coTimed)++burstSameReceipt;else ++burstAdvancing;
                    const bool walk=phase>=4&&phase<=7;
                    if(walk)++burstWalk;
                    const auto& actual=b.display.current;
                    assert(actual.visibleMask==other&&actual.sourceTick==sample.tick&&
                        actual.sourceTick==previous.sourceTick+1&&actual.receiptMs==now&&
                        actual.receiptMs==previous.receiptMs+(coTimed?0u:1u)&&
                        !b.display.replaceAll&&!b.display.retiredMask&&!b.display.addedMask&&
                        b.display.movedMask==other);
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self){assert(!b.desiredClip[id]&&!actual.bodies[id].id);continue;}
                        const auto& row=actual.bodies[id];
                        const auto& expected=sample.humans[id];
                        assert(SameBodyDisplayAssignment(row,baseline.bodies[id])&&
                            row.xCm==expected.xCm&&row.yCm==expected.yCm&&row.zCm==expected.zCm&&
                            row.yawCentiDeg==expected.yawCentiDeg&&row.flags==expected.flags&&
                            b.desiredClip[id]==(id==moving&&walk?2u:1u));
                        ++burstRows;
                    }
                    if(coTimed){
                        const auto before=b;
                        const auto again=currentSource();
                        assert(again&&burst.Poll(ticket,self,lifetime,30,again,b));
                        ++burstRepeated;
                        assert(b.desiredClip==before.desiredClip&&
                            b.display.current.sourceTick==before.display.current.sourceTick&&
                            b.display.current.receiptMs==before.display.current.receiptMs&&
                            !b.display.replaceAll&&!b.display.retiredMask&&
                            !b.display.addedMask&&!b.display.movedMask);
                    }
                }
            }
        }
    }
    assert(perspectives==9&&samples==54&&duplicates==54&&rows==120&&walking==47);
    std::cout<<"ORIGINAL_COMMITTED_BODY_MOTION_THRESHOLD_PERSPECTIVES_PASS perspectives="<<perspectives
        <<" samples="<<samples<<" duplicates="<<duplicates<<" rows="<<rows
        <<" walking="<<walking<<" fixture only\n";
    assert(cadenceFast==54&&cadenceSlow==36&&cadenceDuplicate==18&&cadenceRows==240&&
        cadenceDivergence==18&&cadenceFastWalk==27&&cadenceSlowWalk==18);
    std::cout<<"ORIGINAL_COMMITTED_BODY_INDEPENDENT_DISPLAY_CADENCE_PASS perspectives="<<perspectives
        <<" fast="<<cadenceFast<<" slow="<<cadenceSlow<<" duplicates="<<cadenceDuplicate
        <<" rows="<<cadenceRows<<" divergent="<<cadenceDivergence
        <<" fastWalk="<<cadenceFastWalk<<" slowWalk="<<cadenceSlowWalk<<" fixture only\n";
    assert(burstFrames==72&&burstSameReceipt==36&&burstAdvancing==36&&
        burstRows==160&&burstWalk==36&&burstRepeated==36);
    std::cout<<"ORIGINAL_COMMITTED_BODY_MOTION_SAME_RECEIPT_PASS perspectives="<<perspectives
        <<" frames="<<burstFrames<<" sameReceipt="<<burstSameReceipt
        <<" advancing="<<burstAdvancing<<" rows="<<burstRows
        <<" walking="<<burstWalk<<" repeated="<<burstRepeated<<" fixture only\n";
}
} // namespace bo_story
