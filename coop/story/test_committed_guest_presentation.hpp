// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Ordinary independent display/body cadence in a detached guest model.
#pragma once
#include "guest_committed_presentation.hpp"
#include "guest_committed_independent_presentation.hpp"
#include "committed_body_motion_display.hpp"
#include "guest_committed_display_sampler.hpp"
#include "host_committed_objective.hpp"
#include <cassert>
#include <iostream>

namespace bo_story {
inline void OrdinaryCommittedGuestPresentation(){
    using namespace blackcoop;
    using namespace bo_bridge;
    constexpr OriginalObjectiveDescriptorId objectiveId{7,2,5,3,9,1,4,8};
    constexpr std::array<OriginalObjectiveDescriptorId,1> ids{objectiveId};
    unsigned motionCases=0,motionPolls=0,motionHidden=0,motionRestored=0,motionRows=0;
    unsigned splitWalk=0,unifiedWalk=0,motionDivergent=0,motionRepeated=0;
    unsigned samplerCases=0,samplerPolls=0,samplerInterpolated=0,samplerEndpoints=0,samplerRows=0,samplerNpcOnly=0;
    unsigned lagCases=0,lagHidden=0,lagRestored=0,lagResumed=0,lagBodyRows=0,lagSampleRows=0;
    unsigned rebindCases=0,rebindPolls=0,rebindReplaced=0,rebindDivergent=0,rebindBodyRows=0,rebindSampleRows=0,rebindEndpoints=0,rebindMidpoints=0;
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

                // Independent current battle/body values remain eligible
                // without a selected objective snapshot. The existing
                // unified view deliberately hides; its own clip history
                // must start fresh when valid objective selection returns.
                CommittedBodyMotionDisplay splitMotion,unifiedMotion;
                CommittedBodyMotionDisplayState splitBody{},unifiedBody{};
                GuestCommittedIndependentPresentationState split{};
                const auto other=uint8_t(mask&~(1u<<(self-1)));
                const auto movingBit=uint8_t(1u<<(moving-1));
                const uint64_t lifetime=stage+1u;
                auto splitPoll=[&](bool available){
                    const auto selected=capture();
                    assert(selected&&PrepareGuestCommittedIndependentPresentation(
                        guest,ticket,available?&*selected:nullptr,scope,ids,key,nativeScene,
                        barrier,world,npcs,gate,pool,generations,true,true,[&]{return now;},split));
                    assert(splitMotion.Poll(ticket,self,lifetime,key.rosterRevision,split.bodies,splitBody));
                };
                auto unifiedPoll=[&](bool available){
                    poll(available);
                    assert(unifiedMotion.Poll(ticket,self,lifetime,key.rosterRevision,state.bodies,unifiedBody));
                };
                splitPoll(true);unifiedPoll(true);
                const auto motionBaseline=splitBody.display.current;
                assert(motionBaseline.visibleMask==other&&unifiedBody.display.current.visibleMask==other);
                for(uint8_t id=1;id<=count;++id){
                    assert(splitBody.desiredClip[id]==(id==self?0u:1u));
                    assert(unifiedBody.desiredClip[id]==splitBody.desiredClip[id]);
                }
                ++motionCases;
                for(unsigned phase=1;phase<=8;++phase){
                    const bool available=phase!=2&&phase!=3;
                    const bool npcPresent=phase>=3;
                    if(phase<=6)canonical.humans[moving].xCm+=20;
                    now+=10;publishHuman(80);
                    if(phase==3)publishNpc(true);
                    if(phase==4)++counter;
                    assert(barrier.Observe(key,nativeScene,world,npcs,now));
                    assert(gate.AcceptContinuing(pool,generations,canonical,now,accepted));
                    splitPoll(available);unifiedPoll(available);++motionPolls;
                    assert(split.battle&&split.bodies&&bool(split.progress)==available&&
                        split.battle->humanTick==canonical.tick&&split.battle->npcTick==npcTick&&
                        split.battle->allyCount==count-1&&split.battle->npcCount==(npcPresent?1:0));
                    if(npcPresent){
                        const auto& n=split.battle->npcs[0];
                        assert(n.slot==9&&n.x==10&&n.y==20&&n.z==30&&n.healthCenti==800&&n.flags==0);
                    }
                    if(available){
                        assert(split.progress->humanTick==canonical.tick&&split.progress->npcTick==npcTick&&
                            split.progress->objectives.values.size()==1&&
                            split.progress->objectives.values[0].descriptorId==objectiveId&&
                            split.progress->objectives.values[0].counter==counter);
                        visible(true,npcPresent);
                    }else{
                        hidden();++motionHidden;
                        assert(!unifiedBody.display.current.visibleMask&&
                            unifiedBody.display.retiredMask==(phase==2?other:0u)&&
                            !unifiedBody.display.addedMask&&!unifiedBody.display.movedMask);
                    }
                    if(phase==4)++motionRestored;
                    const bool splitWalking=phase>=2&&phase<=7;
                    const bool unifiedWalking=phase>=6&&phase<=7;
                    if(splitWalking)++splitWalk;
                    if(unifiedWalking)++unifiedWalk;
                    if(available&&splitWalking!=unifiedWalking)++motionDivergent;
                    const auto& sd=splitBody.display;
                    assert(sd.current.visibleMask==other&&sd.current.sourceTick==canonical.tick&&
                        sd.current.receiptMs==now&&!sd.replaceAll&&!sd.retiredMask&&!sd.addedMask&&
                        sd.movedMask==(phase<=6?movingBit:0u));
                    if(available){
                        const auto& ud=unifiedBody.display;
                        assert(ud.current.visibleMask==other&&ud.current.sourceTick==canonical.tick&&
                            ud.current.receiptMs==now&&!ud.retiredMask&&ud.replaceAll==(phase==4)&&
                            ud.addedMask==(phase==4?other:0u)&&
                            ud.movedMask==(phase<=6&&phase!=4?movingBit:0u));
                    }
                    uint8_t index=0;
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self){assert(!splitBody.desiredClip[id]&&!unifiedBody.desiredClip[id]);continue;}
                        const auto& row=sd.current.bodies[id];
                        const auto& expected=canonical.humans[id];
                        const auto& ally=split.battle->allies[index++];
                        assert(SameBodyDisplayAssignment(row,motionBaseline.bodies[id])&&
                            row.xCm==expected.xCm&&row.yCm==expected.yCm&&row.zCm==expected.zCm&&
                            row.yawCentiDeg==expected.yawCentiDeg&&row.flags==expected.flags&&
                            ally.id==id&&ally.x==row.xCm&&ally.y==row.yCm&&ally.z==row.zCm&&
                            ally.yaw==row.yawCentiDeg&&ally.flags==row.flags&&
                            splitBody.desiredClip[id]==(id==moving&&splitWalking?2u:1u));
                        ++motionRows;
                        if(available){
                            const auto& unified=unifiedBody.display.current.bodies[id];
                            assert(SameBodyDisplayAssignment(row,unified)&&SameBodyDisplayPose(row,unified)&&
                                unifiedBody.desiredClip[id]==(id==moving&&unifiedWalking?2u:1u));
                            ++motionRows;
                        }else assert(!unifiedBody.desiredClip[id]);
                    }
                    if(phase==4){
                        const auto a=splitBody.desiredClip,b=unifiedBody.desiredClip;
                        splitPoll(true);unifiedPoll(true);++motionRepeated;
                        assert(splitBody.desiredClip==a&&unifiedBody.desiredClip==b&&
                            !splitBody.display.replaceAll&&!unifiedBody.display.replaceAll&&
                            !splitBody.display.retiredMask&&!unifiedBody.display.retiredMask&&
                            !splitBody.display.addedMask&&!unifiedBody.display.addedMask&&
                            !splitBody.display.movedMask&&!unifiedBody.display.movedMask&&
                            splitBody.display.current.receiptMs==now&&unifiedBody.display.current.receiptMs==now);
                    }
                }

                // Distinct local samplers can miss different accepted source
                // ticks. Neither may borrow the other sampler's verified
                // inbox history or infer it from the gate's raw pose window.
                GuestCommittedDisplaySampler samplerA,samplerB;
                PuppetDisplaySample sampledA{},sampledB{};
                auto readSample=[&](GuestCommittedDisplaySampler& sampler,uint64_t target,
                    PuppetDisplaySample& out){
                    assert(sampler.Poll(guest,ticket,key,nativeScene,lifetime,barrier,world,npcs,
                        gate,pool,generations,true,true,target,now,out));
                };
                readSample(samplerA,now,sampledA);readSample(samplerB,now,sampledB);
                assert(sampledA.count==count-1&&sampledB.count==count-1&&
                    sampledA.fromTick==canonical.tick&&sampledA.toTick==canonical.tick&&
                    sampledB.fromTick==canonical.tick&&sampledB.toTick==canonical.tick);
                ++samplerCases;
                CanonicalHumanFrame previousCanonical=canonical;
                for(unsigned phase=1;phase<=7;++phase){
                    if(phase==4){
                        // An independent NPC and objective publication does
                        // not alter either sampler's human interval.
                        now+=5;publishNpc(false);++counter;++samplerNpcOnly;
                    }else{
                        previousCanonical=canonical;
                        now+=10;canonical.humans[moving].xCm+=20;
                        for(uint8_t id=1;id<=count;++id){
                            if(id==self)continue;
                            canonical.humans[id].yawCentiDeg+=100;
                            canonical.humans[id].flags=int32_t((id+phase)%4);
                        }
                        publishHuman(80);
                        assert(gate.AcceptContinuing(pool,generations,canonical,now,accepted));
                    }
                    assert(barrier.Observe(key,nativeScene,world,npcs,now));
                    splitPoll(true);unifiedPoll(true);visible(true,phase<4);
                    assert(split.battle&&split.progress&&split.bodies&&
                        split.battle->humanTick==canonical.tick&&split.battle->npcTick==npcTick&&
                        split.progress->objectives.values.size()==1&&
                        split.progress->objectives.values[0].counter==counter);
                    const uint64_t duration=canonical.receiptMs-previousCanonical.receiptMs;
                    const uint64_t target=previousCanonical.receiptMs+duration/2u;
                    assert(duration>0&&target>previousCanonical.receiptMs&&target<canonical.receiptMs);
                    auto checkSample=[&](const PuppetDisplaySample& v,bool endpoint){
                        ++samplerPolls;
                        if(endpoint)++samplerEndpoints;else ++samplerInterpolated;
                        assert(v.count==count-1&&v.sceneEpoch==key.sceneEpoch&&v.story==ticket.nonce&&
                            v.toTick==canonical.tick&&v.toReceiptMs==canonical.receiptMs&&
                            v.fromTick==(endpoint?canonical.tick:previousCanonical.tick)&&
                            v.fromReceiptMs==(endpoint?canonical.receiptMs:previousCanonical.receiptMs)&&
                            v.sampleMs==(endpoint?canonical.receiptMs:target));
                        const int64_t elapsed=int64_t(target-previousCanonical.receiptMs);
                        auto mix=[&](int32_t a,int32_t b){
                            return int32_t(int64_t(a)+(int64_t(b)-a)*elapsed/int64_t(duration));
                        };
                        uint8_t index=0;
                        for(uint8_t id=1;id<=count;++id){
                            if(id==self)continue;
                            const auto& row=v.humans[index++];
                            const auto& before=previousCanonical.humans[id];
                            const auto& after=canonical.humans[id];
                            const auto& absolute=splitBody.display.current.bodies[id];
                            assert(row.id==id&&SameBodyDisplayAssignment(row,absolute)&&
                                row.xCm==(endpoint?after.xCm:mix(before.xCm,after.xCm))&&
                                row.yCm==(endpoint?after.yCm:mix(before.yCm,after.yCm))&&
                                row.zCm==(endpoint?after.zCm:mix(before.zCm,after.zCm))&&
                                row.yawCentiDeg==(endpoint?after.yawCentiDeg:
                                    mix(before.yawCentiDeg,after.yawCentiDeg))&&
                                row.flags==(endpoint?after.flags:before.flags));
                            ++samplerRows;
                        }
                        assert(index==v.count);
                    };
                    if(phase!=5){
                        readSample(samplerA,target,sampledA);
                        checkSample(sampledA,phase==6);
                    }
                    if(phase!=1){
                        readSample(samplerB,target,sampledB);
                        checkSample(sampledB,phase==2);
                    }
                    if(phase==4||phase==7){
                        assert(sampledA.fromTick==sampledB.fromTick&&sampledA.toTick==sampledB.toTick&&
                            sampledA.sampleMs==sampledB.sampleMs&&sampledA.count==sampledB.count);
                        for(uint8_t i=0;i<sampledA.count;++i){
                            assert(SameBodyDisplayAssignment(sampledA.humans[i],sampledB.humans[i])&&
                                SameBodyDisplayPose(sampledA.humans[i],sampledB.humans[i]));
                        }
                    }
                }

                // The complete current human inbox may advance before its
                // independently accepted pose. The battle/progress lanes
                // stay current, while both cosmetic histories must retire.
                assert(splitBody.desiredClip[moving]==2&&unifiedBody.desiredClip[moving]==2);
                const auto lastAccepted=canonical;
                const auto lastAssignment=splitBody.display.current;
                ++lagCases;
                auto advanceLagHuman=[&](uint64_t elapsed=10){
                    now+=elapsed;canonical.humans[moving].xCm+=40;
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self)continue;
                        canonical.humans[id].yawCentiDeg+=100;
                        canonical.humans[id].flags=(canonical.humans[id].flags+1)%4;
                    }
                    publishHuman(80);
                };
                auto checkLagScene=[&](bool bodyPresent){
                    splitPoll(true);unifiedPoll(true);visible(bodyPresent,true);
                    assert(split.battle&&split.progress&&bool(split.bodies)==bodyPresent&&
                        split.battle->humanTick==canonical.tick&&split.battle->npcTick==npcTick&&
                        split.battle->allyCount==count-1&&split.battle->npcCount==1&&
                        split.progress->humanTick==canonical.tick&&split.progress->npcTick==npcTick&&
                        split.progress->objectives.values.size()==1&&
                        split.progress->objectives.values[0].descriptorId==objectiveId&&
                        split.progress->objectives.values[0].counter==counter);
                    uint8_t index=0;
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self)continue;
                        const auto& row=split.battle->allies[index++];
                        const auto& expected=canonical.humans[id];
                        assert(row.id==id&&row.x==expected.xCm&&row.y==expected.yCm&&
                            row.z==expected.zCm&&row.yaw==expected.yawCentiDeg&&row.flags==expected.flags);
                    }
                    const auto& npc=split.battle->npcs[0];
                    assert(npc.slot==9&&npc.x==10&&npc.y==20&&npc.z==30&&npc.healthCenti==800&&npc.flags==0);
                };
                auto checkLagHidden=[&](bool first){
                    checkLagScene(false);
                    readSample(samplerA,lastAccepted.receiptMs,sampledA);
                    readSample(samplerB,lastAccepted.receiptMs,sampledB);
                    ++lagHidden;
                    assert(!sampledA.count&&!sampledB.count&&!sampledA.fromTick&&!sampledB.fromTick&&
                        !sampledA.toTick&&!sampledB.toTick&&!sampledA.sampleMs&&!sampledB.sampleMs);
                    for(const auto* view:{&splitBody,&unifiedBody}){
                        assert(!view->display.current.visibleMask&&
                            view->display.retiredMask==(first?other:0u)&&
                            !view->display.addedMask&&!view->display.movedMask);
                        for(uint8_t id=1;id<=count;++id)assert(!view->desiredClip[id]);
                    }
                };
                advanceLagHuman();publishNpc(true);++counter;
                assert(barrier.Observe(key,nativeScene,world,npcs,now));
                checkLagHidden(true);
                ++now;checkLagHidden(false); // same eligible world, no accepted pose
                advanceLagHuman();++counter;
                assert(barrier.Observe(key,nativeScene,world,npcs,now));
                checkLagHidden(false);
                // Accept only the latest current source, at a later local
                // clock. Keep its original receive time, not the accept time.
                now+=5;
                assert(gate.AcceptContinuing(pool,generations,canonical,now,accepted));
                PuppetPoseWindow rawWindow{};
                assert(gate.ReadPinnedPoseWindow(ticket.scene_epoch,ticket.nonce,self,mask,
                    true,true,pool,generations,now,rawWindow)&&rawWindow.hasPrevious&&
                    rawWindow.previous.sourceTick==lastAccepted.tick&&
                    rawWindow.current.sourceTick==canonical.tick&&
                    rawWindow.current.receiptMs==canonical.receiptMs);
                checkLagScene(true);++lagRestored;
                readSample(samplerA,lastAccepted.receiptMs,sampledA);
                readSample(samplerB,lastAccepted.receiptMs,sampledB);
                auto checkLagVisible=[&](bool replacement,bool walking,
                    const CanonicalHumanFrame& before,uint64_t target){
                    for(const auto* view:{&splitBody,&unifiedBody}){
                        const auto& d=view->display;
                        assert(d.current.visibleMask==other&&d.current.sourceTick==canonical.tick&&
                            d.current.receiptMs==canonical.receiptMs&&d.replaceAll==replacement&&
                            !d.retiredMask&&d.addedMask==(replacement?other:0u)&&
                            d.movedMask==(replacement?0u:other));
                        for(uint8_t id=1;id<=count;++id){
                            if(id==self){assert(!view->desiredClip[id]);continue;}
                            const auto& row=d.current.bodies[id];
                            const auto& value=canonical.humans[id];
                            assert(SameBodyDisplayAssignment(row,lastAssignment.bodies[id])&&
                                row.xCm==value.xCm&&row.yCm==value.yCm&&row.zCm==value.zCm&&
                                row.yawCentiDeg==value.yawCentiDeg&&row.flags==value.flags&&
                                view->desiredClip[id]==(id==moving&&walking?2u:1u));
                            ++lagBodyRows;
                        }
                    }
                    for(const auto* v:{&sampledA,&sampledB}){
                        assert(v->count==count-1&&v->sceneEpoch==key.sceneEpoch&&v->story==ticket.nonce&&
                            v->toTick==canonical.tick&&v->toReceiptMs==canonical.receiptMs&&
                            v->fromTick==(replacement?canonical.tick:before.tick)&&
                            v->fromReceiptMs==(replacement?canonical.receiptMs:before.receiptMs)&&
                            v->sampleMs==(replacement?canonical.receiptMs:target));
                        uint8_t index=0;
                        for(uint8_t id=1;id<=count;++id){
                            if(id==self)continue;
                            const auto& row=v->humans[index++];
                            const auto& a=before.humans[id];
                            const auto& b=canonical.humans[id];
                            assert(SameBodyDisplayAssignment(row,lastAssignment.bodies[id])&&
                                row.xCm==(replacement?b.xCm:(a.xCm+b.xCm)/2)&&
                                row.yCm==b.yCm&&row.zCm==b.zCm&&
                                row.yawCentiDeg==(replacement?b.yawCentiDeg:(a.yawCentiDeg+b.yawCentiDeg)/2)&&
                                row.flags==(replacement?b.flags:a.flags));
                            ++lagSampleRows;
                        }
                    }
                };
                checkLagVisible(true,false,lastAccepted,lastAccepted.receiptMs);
                for(unsigned phase=1;phase<=2;++phase){
                    const auto before=canonical;
                    // Exactly ten milliseconds between the accepted
                    // receipts, including the prior delayed acceptance.
                    advanceLagHuman(before.receiptMs+10-now);
                    assert(barrier.Observe(key,nativeScene,world,npcs,now));
                    assert(gate.AcceptContinuing(pool,generations,canonical,now,accepted));
                    checkLagScene(true);
                    const auto target=before.receiptMs+5;
                    readSample(samplerA,target,sampledA);readSample(samplerB,target,sampledB);
                    checkLagVisible(false,phase==2,before,target);++lagResumed;
                }

                // Independently modeled local appearance recreation in one
                // detached lane, NOT a new story or a real engine allocation.
                // Reuse numeric slots in separate fixture storage, but bind
                // the new generation and local lifetime through a NEW gate.
                // The other lane retains its original qualified assignment.
                assert(splitBody.desiredClip[moving]==2&&unifiedBody.desiredClip[moving]==2);
                const auto oldAssignment=unifiedBody.display.current;
                const auto oldSample=sampledB;
                auto reboundPool=pool;
                auto reboundGenerations=generations;
                for(uint8_t id=1;id<=4;++id)reboundGenerations[id]+=1000;
                const uint64_t reboundLifetime=lifetime+1000;
                OriginalBotPuppetPlanner reboundPlanner;
                OriginalPuppetCanonicalPoseGate reboundGate;
                OriginalBotLookPlan reboundPlan{};
                PuppetPoseBatch reboundAccepted{};
                assert(reboundPlanner.Bind(key.sceneEpoch,self,mask,true,true)&&
                    reboundPlanner.Plan(reboundPool,reboundGenerations,reboundPlan)&&
                    reboundGate.Arm(key.sceneEpoch,ticket.nonce,self,mask,true,true)&&
                    reboundGate.Accept(reboundPlan,reboundPool,reboundGenerations,canonical,now,reboundAccepted));
                ++rebindCases;
                GuestCommittedIndependentPresentationState rebound{};
                for(unsigned phase=0;phase<=2;++phase){
                    const auto before=canonical;
                    if(phase){
                        advanceLagHuman();
                        if(phase==1)++counter;
                        if(phase==2)publishNpc(true);
                        assert(barrier.Observe(key,nativeScene,world,npcs,now));
                        assert(gate.AcceptContinuing(pool,generations,canonical,now,accepted)&&
                            reboundGate.AcceptContinuing(reboundPool,reboundGenerations,canonical,now,reboundAccepted));
                    }
                    const auto selection=capture();
                    assert(selection&&PrepareGuestCommittedIndependentPresentation(
                        guest,ticket,&*selection,scope,ids,key,nativeScene,barrier,world,npcs,
                        reboundGate,reboundPool,reboundGenerations,true,true,[&]{return now;},rebound));
                    assert(splitMotion.Poll(ticket,self,reboundLifetime,key.rosterRevision,rebound.bodies,splitBody));
                    unifiedPoll(true);visible(true,true);
                    const uint64_t target=phase?before.receiptMs+5:oldSample.sampleMs;
                    assert(samplerA.Poll(guest,ticket,key,nativeScene,reboundLifetime,barrier,world,npcs,
                        reboundGate,reboundPool,reboundGenerations,true,true,target,now,sampledA));
                    readSample(samplerB,target,sampledB);
                    ++rebindPolls;
                    const bool replacement=phase==0,walk=phase==2;
                    if(replacement)++rebindReplaced;
                    if(!walk)++rebindDivergent;
                    assert(rebound.battle&&rebound.progress&&rebound.bodies&&
                        rebound.battle->humanTick==canonical.tick&&rebound.battle->npcTick==npcTick&&
                        rebound.battle->allyCount==count-1&&rebound.battle->npcCount==1&&
                        rebound.progress->humanTick==canonical.tick&&rebound.progress->npcTick==npcTick&&
                        rebound.progress->objectives.values.size()==1&&
                        rebound.progress->objectives.values[0].descriptorId==objectiveId&&
                        rebound.progress->objectives.values[0].counter==counter);
                    const auto& a=splitBody.display;
                    const auto& b=unifiedBody.display;
                    assert(a.current.ticket==ticket&&b.current.ticket==ticket&&
                        a.current.localLifetime==reboundLifetime&&b.current.localLifetime==lifetime&&
                        a.current.visibleMask==other&&b.current.visibleMask==other&&
                        a.current.sourceTick==canonical.tick&&b.current.sourceTick==canonical.tick&&
                        a.current.receiptMs==canonical.receiptMs&&b.current.receiptMs==canonical.receiptMs&&
                        a.replaceAll==replacement&&!b.replaceAll&&
                        a.retiredMask==(replacement?other:0u)&&a.addedMask==(replacement?other:0u)&&
                        !b.retiredMask&&!b.addedMask&&a.movedMask==(replacement?0u:other)&&
                        b.movedMask==(replacement?0u:other));
                    assert(sampledA.count==count-1&&sampledB.count==count-1&&
                        sampledA.sceneEpoch==key.sceneEpoch&&sampledB.sceneEpoch==key.sceneEpoch&&
                        sampledA.story==ticket.nonce&&sampledB.story==ticket.nonce&&
                        sampledA.toTick==canonical.tick&&sampledB.toTick==canonical.tick&&
                        sampledA.toReceiptMs==canonical.receiptMs&&sampledB.toReceiptMs==canonical.receiptMs&&
                        sampledA.fromTick==(replacement?canonical.tick:before.tick)&&
                        sampledA.fromReceiptMs==(replacement?canonical.receiptMs:before.receiptMs)&&
                        sampledA.sampleMs==(replacement?canonical.receiptMs:target)&&
                        sampledB.fromTick==(replacement?oldSample.fromTick:before.tick)&&
                        sampledB.fromReceiptMs==(replacement?oldSample.fromReceiptMs:before.receiptMs)&&
                        sampledB.sampleMs==target);
                    if(replacement){++rebindEndpoints;++rebindMidpoints;}else rebindMidpoints+=2;
                    uint8_t index=0;
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self){assert(!splitBody.desiredClip[id]&&!unifiedBody.desiredClip[id]);continue;}
                        const auto& newRow=a.current.bodies[id];
                        const auto& oldRow=b.current.bodies[id];
                        const auto& expected=canonical.humans[id];
                        const auto& ally=rebound.battle->allies[index];
                        assert(SameBodyDisplayAssignment(oldRow,oldAssignment.bodies[id])&&
                            !SameBodyDisplayAssignment(newRow,oldRow)&&
                            newRow.id==oldRow.id&&newRow.sceneEpoch==oldRow.sceneEpoch&&
                            newRow.blankSlot==oldRow.blankSlot&&newRow.lookSlot==oldRow.lookSlot&&
                            newRow.opaqueModel==oldRow.opaqueModel&&
                            newRow.humanGeneration==reboundGenerations[id]&&oldRow.humanGeneration==generations[id]&&
                            SameBodyDisplayPose(newRow,oldRow)&&newRow.xCm==expected.xCm&&
                            newRow.yCm==expected.yCm&&newRow.zCm==expected.zCm&&
                            newRow.yawCentiDeg==expected.yawCentiDeg&&newRow.flags==expected.flags&&
                            ally.id==id&&ally.x==expected.xCm&&ally.y==expected.yCm&&
                            ally.z==expected.zCm&&ally.yaw==expected.yawCentiDeg&&ally.flags==expected.flags&&
                            splitBody.desiredClip[id]==(id==moving&&walk?2u:1u)&&
                            unifiedBody.desiredClip[id]==(id==moving?2u:1u));
                        rebindBodyRows+=2;
                        const auto& sa=sampledA.humans[index];
                        const auto& sb=sampledB.humans[index];
                        assert(SameBodyDisplayAssignment(sa,newRow)&&SameBodyDisplayAssignment(sb,oldRow));
                        if(replacement){
                            assert(SameBodyDisplayPose(sa,newRow)&&
                                SameBodyDisplayAssignment(sb,oldSample.humans[index])&&
                                SameBodyDisplayPose(sb,oldSample.humans[index]));
                        }else{
                            const auto& prior=before.humans[id];
                            assert(SameBodyDisplayPose(sa,sb)&&sa.xCm==(prior.xCm+expected.xCm)/2&&
                                sa.yCm==expected.yCm&&sa.zCm==expected.zCm&&
                                sa.yawCentiDeg==(prior.yawCentiDeg+expected.yawCentiDeg)/2&&sa.flags==prior.flags);
                        }
                        rebindSampleRows+=2;++index;
                    }
                    assert(index==sampledA.count);
                }
                now+=10;
            }
        }
    }
    std::cout<<"ORIGINAL_COMMITTED_GUEST_PRESENTATION_PASS current scene and independently available body values, ordinary movement and objective/NPC progress, final budget, recovery and next stage; detached only\n";
    assert(motionCases==12&&motionPolls==96&&motionHidden==24&&motionRestored==12&&
        motionRows==392&&splitWalk==72&&unifiedWalk==24&&motionDivergent==24&&motionRepeated==12);
    std::cout<<"ORIGINAL_COMMITTED_OBJECTIVE_SELECTION_MOTION_CONTINUITY_PASS cases="<<motionCases
        <<" polls="<<motionPolls<<" hidden="<<motionHidden<<" restored="<<motionRestored
        <<" rows="<<motionRows<<" splitWalk="<<splitWalk<<" unifiedWalk="<<unifiedWalk
        <<" divergent="<<motionDivergent<<" repeated="<<motionRepeated<<" fixture only\n";
    assert(samplerCases==12&&samplerPolls==144&&samplerInterpolated==120&&
        samplerEndpoints==24&&samplerRows==336&&samplerNpcOnly==12);
    std::cout<<"ORIGINAL_COMMITTED_GUEST_SAMPLER_INDEPENDENT_HISTORY_PASS cases="<<samplerCases
        <<" polls="<<samplerPolls<<" interpolated="<<samplerInterpolated<<" endpoints="<<samplerEndpoints
        <<" rows="<<samplerRows<<" npcOnly="<<samplerNpcOnly<<" fixture only\n";
    assert(lagCases==12&&lagHidden==36&&lagRestored==12&&lagResumed==24&&
        lagBodyRows==168&&lagSampleRows==168);
    std::cout<<"ORIGINAL_COMMITTED_GUEST_POSE_ACCEPTANCE_LAG_CONTINUITY_PASS cases="<<lagCases
        <<" hidden="<<lagHidden<<" restored="<<lagRestored<<" resumed="<<lagResumed
        <<" bodyRows="<<lagBodyRows<<" sampleRows="<<lagSampleRows<<" fixture only\n";
    assert(rebindCases==12&&rebindPolls==36&&rebindReplaced==12&&rebindDivergent==24&&
        rebindBodyRows==168&&rebindSampleRows==168&&rebindEndpoints==12&&rebindMidpoints==60);
    std::cout<<"ORIGINAL_COMMITTED_GUEST_LOCAL_APPEARANCE_REBIND_PASS cases="<<rebindCases
        <<" polls="<<rebindPolls<<" replaced="<<rebindReplaced<<" divergent="<<rebindDivergent
        <<" bodyRows="<<rebindBodyRows<<" sampleRows="<<rebindSampleRows
        <<" endpoints="<<rebindEndpoints<<" midpoints="<<rebindMidpoints<<" fixture only\n";
}
} // namespace bo_story
