// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Ordinary detached guest body publication; no engine or TLS execution.
#pragma once
#include "guest_committed_puppet_values.hpp"
#include <cassert>
#include <iostream>

namespace bo_story {
inline void OrdinaryCommittedGuestPuppetValues(){
    using namespace blackcoop;
    using namespace bo_bridge;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        for(uint8_t self=2;self<=count;++self){
            HostMissionBarrier host;
            GuestMissionBarrier guest;
            MissionTicket ticket{125,700,0,1,920,mask},committed{};
            OriginalPuppetCanonicalPoseGate gate;
            OriginalBotPuppetPlanner planner;
            std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
            pool[6]={111,222,333,444,555};
            for(uint8_t i=0;i<3;++i)
                pool[28-i]={0,0,uint32_t(101+i),uint32_t(201+i),uint32_t(301+i)};
            const std::array<uint64_t,5> generations{0,11,22,33,44};
            uint64_t now=5000;
            for(unsigned stage=0;stage<2;++stage){
                if(!stage){
                    assert(host.Prepare(ticket,true));
                    assert(guest.AcceptPrepare(ticket,self,true));
                }else{
                    const MissionTicket next{125,701,0,2,921,mask};
                    assert(host.PrepareNext(ticket,next,true,true));
                    assert(guest.AcceptNextPrepare(ticket,next,true));
                    ticket=next;
                    // Detached fixture explicitly initializes a new lifetime.
                    assert(gate.Reset());
                }
                OriginalGuestHostWorldInbox world;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=500+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=19;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                const uint64_t nativeScene=800+stage;
                CanonicalHumanFrame canonical{};
                canonical.sceneEpoch=key.sceneEpoch;canonical.self=self;canonical.rosterMask=mask;
                for(uint8_t peer=1;peer<=count;++peer)
                    canonical.humans[peer]={peer,1000*peer+int32_t(stage)*50,
                        -200*peer,300*peer,1000*peer,0};
                uint32_t npcTick=0;
                auto publishNpc=[&]{
                    const int32_t words[]={int32_t(key.sceneEpoch),int32_t(++npcTick),0};
                    assert(npcs.IngestScoped(key,words,3,now));
                };
                auto publishHuman=[&](uint32_t budget){
                    ++canonical.tick;canonical.receiptMs=now;
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(key.sceneEpoch);words[1]=int32_t(canonical.tick);
                    words[2]=self;words[3]=count;size_t at=4;
                    for(uint8_t peer=1;peer<=count;++peer){
                        const auto& v=canonical.humans[peer];
                        const int32_t row[]={v.id,v.xCm,v.yCm,v.zCm,v.yawCentiDeg,v.flags};
                        for(auto value:row)words[at++]=value;
                    }
                    assert(world.IngestScoped(key,words.data(),at,now,budget));
                };
                auto read=[&](bool verifiedCommit){
                    return ReadCommittedGuestPuppetValues(guest,ticket,key,nativeScene,
                        barrier,world,npcs,gate,pool,generations,true,verifiedCommit,now);
                };
                publishNpc();
                for(unsigned tick=1;tick<=3;++tick){
                    now+=10;publishHuman(tick==3?25u:350u);
                    assert(barrier.Observe(key,nativeScene,world,npcs,now)==(tick==3));
                }
                assert(guest.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
                for(uint8_t peer=1;peer<=count;++peer)
                    assert(host.Ready(ticket,peer,ticket.scene_epoch,true));
                assert(!read(false));
                assert(host.Commit(committed)&&guest.AcceptCommit(committed,true));
                assert(!read(true)); // no accepted appearance/pose yet
                OriginalBotLookPlan plan{};PuppetPoseBatch accepted{};
                assert(planner.Bind(key.sceneEpoch,self,mask,true,true)&&planner.Plan(pool,generations,plan));
                assert(gate.Arm(key.sceneEpoch,ticket.nonce,self,mask,true,true));
                assert(gate.Accept(plan,pool,generations,canonical,now,accepted));
                auto check=[&]{
                    const auto batch=read(true);
                    assert(batch&&batch->count==count-1&&batch->sourceTick==canonical.tick&&
                        batch->receiptMs==canonical.receiptMs&&batch->story==ticket.nonce);
                    for(uint8_t i=0;i<batch->count;++i){
                        const auto& pose=batch->humans[i];
                        const auto& expected=canonical.humans[pose.id];
                        assert(pose.id!=self&&pose.xCm==expected.xCm&&pose.yCm==expected.yCm&&
                            pose.zCm==expected.zCm&&pose.yawCentiDeg==expected.yawCentiDeg&&
                            pose.flags==expected.flags&&pose.humanGeneration==generations[pose.id]&&
                            pose.blankSlot==plan.remotes[i].emptyOriginalCharacterSlot);
                    }
                    return *batch;
                };
                const auto retained=check();
                now+=10;publishNpc();assert(barrier.Observe(key,nativeScene,world,npcs,now));
                check(); // NPC-only update does not invalidate the current human tick
                now+=15;check(); // exact shortened source budget boundary
                ++now;assert(!read(true)); // no reuse of longer puppet age
                // A new ordinary accepted world moves just one other human.
                const uint8_t moving=self==2?(count==2?1:3):2;
                now+=5;canonical.humans[moving].xCm+=25;
                canonical.humans[moving].yawCentiDeg+=100;
                canonical.humans[moving].flags=1;
                publishHuman(350);assert(barrier.Observe(key,nativeScene,world,npcs,now));
                assert(!read(true)); // world is ahead of the accepted body values
                assert(gate.AcceptContinuing(pool,generations,canonical,now,accepted));
                const auto current=check();
                for(uint8_t i=0;i<current.count;++i){
                    const auto& a=retained.humans[i];const auto& b=current.humans[i];
                    assert(a.id==b.id&&a.blankSlot==b.blankSlot);
                    assert(b.xCm-a.xCm==(b.id==moving?25:0));
                }
                now+=10;
            }
        }
    }
    std::cout<<"ORIGINAL_COMMITTED_GUEST_PUPPET_VALUES_PASS current committed source and pinned body values, independent peers, NPC-only tick, shortened source budget, ordinary recovery and next stage; detached only\n";
}
} // namespace bo_story
