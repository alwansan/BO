// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Ordinary independent display/body cadence in a detached guest model.
#pragma once
#include "guest_committed_presentation.hpp"
#include "host_committed_objective.hpp"
#include <cassert>
#include <iostream>

namespace bo_story {
inline void OrdinaryCommittedGuestPresentation(){
    using namespace blackcoop;
    using namespace bo_bridge;
    constexpr OriginalObjectiveDescriptorId objectiveId{7,2,5,3,9,1,4,8};
    constexpr std::array<OriginalObjectiveDescriptorId,1> ids{objectiveId};
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        for(uint8_t self=2;self<=count;++self){
            HostMissionBarrier host;
            GuestMissionBarrier guest;
            GuestCommittedPresentation presentation;
            GuestCommittedPresentationState state{};
            OriginalBotPuppetPlanner planner;
            OriginalPuppetCanonicalPoseGate gate;
            std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
            pool[6]={101,102,103,104,105};
            for(uint8_t i=0;i<3;++i)
                pool[31-i]={0,0,uint32_t(10+i),uint32_t(20+i),uint32_t(30+i)};
            const std::array<uint64_t,5> generations{0,11,22,33,44};
            MissionTicket ticket{151,950,0,1,970,mask},committed{};
            uint64_t now=10000;
            for(unsigned stage=0;stage<2;++stage){
                if(!stage){
                    assert(host.Prepare(ticket,true)&&guest.AcceptPrepare(ticket,self,true));
                }else{
                    const MissionTicket next{151,951,0,2,971,mask};
                    assert(host.PrepareNext(ticket,next,true,true));
                    assert(guest.AcceptNextPrepare(ticket,next,true));
                    ticket=next;assert(gate.Reset());
                }
                OriginalObjectiveStoryScope scope{};
                scope.session[0]=151;scope.token=int64_t(ticket.nonce);
                scope.rosterRevision=26;scope.sceneEpoch=int32_t(ticket.scene_epoch);
                scope.stage=uint8_t(ticket.stage);scope.participants=mask;
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=750+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=26;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                const uint64_t nativeScene=850+stage;
                OriginalGuestHostWorldInbox world;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestCanonicalSourceBarrier barrier;
                CanonicalHumanFrame canonical{};
                canonical.sceneEpoch=key.sceneEpoch;canonical.self=self;canonical.rosterMask=mask;
                for(uint8_t id=1;id<=count;++id)
                    canonical.humans[id]={id,1000*id,200*id,-300*id,1000*id,0};
                uint32_t npcTick=0,counter=1;
                auto publishHuman=[&](uint32_t budget){
                    ++canonical.tick;canonical.receiptMs=now;
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(key.sceneEpoch);words[1]=int32_t(canonical.tick);
                    words[2]=self;words[3]=count;size_t at=4;
                    for(uint8_t id=1;id<=count;++id){
                        const auto& v=canonical.humans[id];
                        const int32_t row[]={v.id,v.xCm,v.yCm,v.zCm,v.yawCentiDeg,v.flags};
                        for(auto x:row)words[at++]=x;
                    }
                    assert(world.IngestScoped(key,words.data(),at,now,budget));
                };
                auto publishNpc=[&](bool present){
                    const int32_t words[]={int32_t(key.sceneEpoch),int32_t(++npcTick),
                        present?1:0,9,10,20,30,800,0};
                    assert(npcs.IngestScoped(key,words,present?9u:3u,now));
                };
                auto capture=[&]{
                    const std::array<OriginalObjectiveValue,1> values{{{objectiveId,counter,1}}};
                    return CaptureCommittedHostObjectives(host,ticket,scope,values);
                };
                auto poll=[&](bool available,uint64_t finalDelay=0){
                    const auto selected=capture();unsigned reads=0;
                    assert(presentation.Poll(guest,ticket,available&&selected?&*selected:nullptr,
                        scope,ids,key,nativeScene,barrier,world,npcs,gate,pool,generations,
                        true,true,[&]{return now+(++reads>=3?finalDelay:0);},state));
                    now+=finalDelay;
                };
                auto visible=[&](bool bodies,bool npc){
                    assert(state.scene.visible&&bool(state.bodies)==bodies&&
                        state.scene.humanTick==canonical.tick&&state.scene.npcTick==npcTick&&
                        state.scene.allyMask==uint8_t(mask&~(1u<<(self-1)))&&
                        state.scene.npcMask==(npc?uint32_t(1)<<9:0u)&&
                        state.scene.objectives.size()==1&&state.scene.objectives[0].counter==counter);
                    if(bodies){
                        assert(state.bodies->sourceTick==state.scene.humanTick&&
                            state.bodies->count==count-1&&state.bodies->sceneEpoch==key.sceneEpoch);
                        for(uint8_t i=0;i<state.bodies->count;++i){
                            const auto& body=state.bodies->humans[i];
                            const auto& row=state.scene.allies[body.id];
                            assert(body.id!=self&&body.id==row.id&&body.xCm==row.x&&
                                body.yCm==row.y&&body.zCm==row.z&&
                                body.yawCentiDeg==row.yaw&&body.flags==row.flags);
                        }
                    }
                };
                auto hidden=[&]{assert(!state.scene.visible&&!state.bodies&&
                    !state.scene.allyMask&&!state.scene.npcMask&&state.scene.objectives.empty());};
                poll(true);hidden(); // loading, including the second stage
                assert(guest.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
                for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
                assert(host.Commit(committed)&&guest.AcceptCommit(committed,true));
                publishNpc(true);
                for(unsigned i=1;i<=3;++i){
                    now+=10;publishHuman(350);
                    assert(barrier.Observe(key,nativeScene,world,npcs,now)==(i==3));
                }
                poll(true);visible(false,true); // body acceptance is independent
                OriginalBotLookPlan plan{};PuppetPoseBatch accepted{};
                assert(planner.Bind(key.sceneEpoch,self,mask,true,true)&&planner.Plan(pool,generations,plan));
                assert(gate.Arm(key.sceneEpoch,ticket.nonce,self,mask,true,true)&&
                    gate.Accept(plan,pool,generations,canonical,now,accepted));
                poll(true);visible(true,true);const auto retained=state;
                const uint8_t moving=self==2?1:2;
                now+=10;canonical.humans[moving].xCm+=35;canonical.humans[moving].flags=2;
                publishHuman(20);assert(barrier.Observe(key,nativeScene,world,npcs,now));
                ++counter;poll(true);visible(false,true);
                assert(state.scene.allies[moving].x==canonical.humans[moving].xCm);
                assert(gate.AcceptContinuing(pool,generations,canonical,now,accepted));
                poll(true);visible(true,true);
                now+=5;publishNpc(false);assert(barrier.Observe(key,nativeScene,world,npcs,now));
                ++counter;poll(true);visible(true,false);
                // Both independent sources were valid at preparation, but
                // absolute installation spends the shortened receive budget.
                now+=5;poll(true,11);hidden();
                now+=5;publishHuman(350);assert(barrier.Observe(key,nativeScene,world,npcs,now));
                assert(gate.AcceptContinuing(pool,generations,canonical,now,accepted));
                poll(true);visible(true,false);
                poll(false);hidden(); // unavailable objective selection, not empty layout
                poll(true);visible(true,false);
                assert(retained.scene.objectives[0].counter==1&&retained.bodies&&
                    retained.scene.allies[moving].x+35==state.scene.allies[moving].x);
                now+=10;
            }
        }
    }
    std::cout<<"ORIGINAL_COMMITTED_GUEST_PRESENTATION_PASS current scene and independently available body values, ordinary movement and objective/NPC progress, final budget, recovery and next stage; detached only\n";
}
} // namespace bo_story
