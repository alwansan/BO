// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Ordinary accepted pose rows, detached display lifetimes only.
#pragma once
#include "committed_body_display_consumer.hpp"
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
            BodyDisplayChange frame{};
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
                poll();assert(!frame.current.visibleMask&&!frame.retiredMask);
                assert(gate.AcceptContinuing(pool,generations,sample,now,accepted));
                poll();full();assert(frame.replaceAll&&frame.addedMask==other&&!frame.retiredMask);
                assert(retained.bodies[moving].xCm+45==frame.current.bodies[moving].xCm);
                now+=10;
            }
        }
    }
    std::cout<<"ORIGINAL_COMMITTED_BODY_DISPLAY_TRANSITIONS_PASS each perspective, absolute rows, stationary tick, independent motion, hide and replace, new stage without loading poll; detached only\n";
}
} // namespace bo_story
