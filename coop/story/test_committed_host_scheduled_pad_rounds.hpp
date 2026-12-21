// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Positive integration fixture for existing staged contracts. All IO and
// positions below are synthetic; no original engine calls or input writes.
#pragma once
#include "committed_host_pad_batch.hpp"
#include "committed_host_world_readback.hpp"
#include "host_readback_perspectives.hpp"
#include "committed_body_display_consumer.hpp"
#include "committed_body_motion_display.hpp"
#include "host_committed_puppet_values.hpp"
#include "guest_committed_puppet_values.hpp"
#include "guest_committed_pose_ingress.hpp"
#include "host_committed_pose_ingress.hpp"
#include "host_actor_pose_readback.hpp"
#include "committed_host_actor_frame.hpp"
#include "committed_host_readback_offer.hpp"
#include "guest_committed_presentation.hpp"
#include "guest_committed_display_sampler.hpp"
#include "host_committed_objective.hpp"
#include "../room_network/original_all_other_humans_contract.hpp"
#include "../room_network/room_original_host_setup_tick.hpp"
#include <cassert>
#include <iostream>
#include <cstdlib>
#include <fstream>

namespace bo_story {
inline void OrdinaryCommittedHostScheduledPadRounds(){
    using namespace blackcoop;
    using namespace bo_bridge;
    using Clock=std::chrono::steady_clock;
    using namespace std::chrono;
    // Optional build-only handoff of these SYNTHETIC fixture values to the
    // existing Java wire/packing classes. Never enabled by a runtime hook.
    std::ofstream wireFixture;
    const char* wireFixturePath=std::getenv("BO_COMMITTED_READBACK_FIXTURE");
    if(wireFixturePath){
        wireFixture.open(wireFixturePath,std::ios::out|std::ios::trunc);
        assert(wireFixture.is_open()&&wireFixture.good());
    }
    // Optional positive host input fixture generated using the actual
    // Java RoomHumanInputWire codec. No network authentication is inferred.
    std::ifstream wireInputs;
    const char* wireInputsPath=std::getenv("BO_COMMITTED_HOST_INPUT_FIXTURE");
    unsigned importedBatches=0,importedRows=0;
    if(wireInputsPath){
        wireInputs.open(wireInputsPath);
        assert(wireInputs.is_open()&&wireInputs.good());
    }
    struct FixtureWorld {
        uint8_t active=1;
        uint32_t worldFrames=0;
        std::array<int32_t,5> x{},y{};
        std::array<unsigned,5> updates{},connected{};
        std::array<uint8_t,3> order{};
        unsigned visits=0;
        uint8_t suppressedDisplacementMask=0; // detached fixture premise only
        const CommittedHostPadBatch* batch=nullptr;
    };
    struct FixtureIO {
        FixtureWorld* world=nullptr;
        OriginalSetupScene scope{};
        uint64_t OriginalScene()const{return scope.nativeScene;}
        uint32_t CorePhase(uint32_t root)const{return root==scope.world?0x1Cu:0u;}
        bool OwnsMaterializedActor(uint32_t actor,uint32_t size)const{
            return actor==scope.ownedActor&&size==0x900u;
        }
        bool OwnsOriginalCamera(uint32_t owner,uint32_t size)const{
            return owner==scope.ownedOwner&&size==0x16C0u;
        }
        bool Read32(uint32_t address,uint32_t& value)const{
            if(address==0x2D45D4u)value=scope.world;
            else if(address==0x2D12B8u)value=scope.p1Owner;
            else if(address==scope.p1Actor)value=0x28CFE0u;
            else if(address==scope.p1Actor+0xC4u)value=2u;
            else return false;
            return true;
        }
        bool EnterOwnedOriginalContext(const OriginalSetupScene& s){
            assert(world->active==1&&s.peer==scope.peer);
            world->active=s.peer;return true;
        }
        bool GuestSetup1E0E40(uint32_t root,uint32_t arg,uint32_t& result){
            assert(world->active==scope.peer&&root==scope.world&&!arg);
            result=1;return true; // synthetic setup completion only
        }
        bool RestoreOriginalP1(const OriginalSetupScene& s){
            assert(world->active==s.peer&&s.peer==scope.peer);
            world->active=1;return true;
        }
        bool FullP1Restored(const OriginalSetupScene&)const{return world->active==1;}
        bool ReadyForOriginalHumanUpdate(const OriginalSetupScene& s,uint32_t frame)const{
            const auto* batch=world->batch;
            return world->active==1&&s.peer==scope.peer&&batch&&
                batch->originalFrame==frame&&batch->ticket.scene_epoch==s.signedEpoch&&
                (batch->reservedPeerMask&(1u<<(s.peer-1)));
        }
        bool EnterOwnedOriginalHumanContext(const OriginalSetupScene& s){
            return EnterOwnedOriginalContext(s);
        }
        bool CallOriginalHumanUpdate(const OriginalSetupScene& s,uint32_t frame){
            assert(world->active==s.peer&&world->batch&&world->batch->originalFrame==frame&&
                world->visits<world->order.size());
            world->order[world->visits++]=s.peer;
            ++world->updates[s.peer];
            const auto& pad=world->batch->ports[s.peer-2];
            if(pad.connected){
                assert(pad.port==s.peer-1&&pad.epoch==s.signedEpoch&&pad.sequence);
                ++world->connected[s.peer];
                // Fixture-only movement on independent rows, not BLACK
                // physics, controller polling, firing or actor mutation.
                if(!(world->suppressedDisplacementMask&(1u<<(s.peer-1)))){
                    world->x[s.peer]+=pad.lx;world->y[s.peer]+=pad.ly;
                }
            }else{
                assert(!pad.sequence&&!pad.lx&&!pad.ly&&!pad.analog[0]&&!pad.analog[7]);
            }
            return true;
        }
    };
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1),remote=uint8_t(mask&~1u);
        HostMissionBarrier host;
        std::array<GuestMissionBarrier,3> guestMissions{};
        // Keep the presentation consumer across original stage boundaries.
        std::array<CommittedBodyDisplayConsumer,5> displays{};
        std::array<GuestCommittedPresentation,3> presentations{};
        MissionTicket ticket{201,1300,0,1,1310,mask},committed{};
        OriginalHostHumanInbox inbox;
        uint64_t now=24000;
        for(unsigned stage=0;stage<2;++stage){
            if(!stage){
                assert(host.Prepare(ticket,true));
                for(uint8_t self=2;self<=count;++self)
                    assert(guestMissions[self-2].AcceptPrepare(ticket,self,true));
            }else{
                const MissionTicket next{201,1301,0,2,1311,mask};
                assert(host.PrepareNext(ticket,next,true,true));
                for(uint8_t self=2;self<=count;++self)
                    assert(guestMissions[self-2].AcceptNextPrepare(ticket,next,true));
                ticket=next;
            }
            for(uint8_t self=2;self<=count;++self)
                assert(guestMissions[self-2].MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self)
                assert(guestMissions[self-2].AcceptCommit(committed,true));
            FixtureWorld world{};
            world.x[1]=77;world.y[1]=-88;
            OriginalHostHumanLanes lanes;
            const OriginalHumanHostScene scene{101+stage,ticket.scene_epoch,
                0x300000,0x300030,0x400000,0x480000,0x490000,mask};
            assert(lanes.Bind(scene));
            OriginalSetupFrameScheduler scheduler;
            std::array<FixtureIO,3> engines{};
            std::array<FixtureIO*,3> io{};
            std::array<OriginalHumanProof,5> proofs{};
            for(uint8_t id=2;id<=count;++id){
                const uint32_t start=0x100000u+uint32_t(id)*0x40000u;
                auto& engine=engines[id-2];engine.world=&world;
                engine.scope={scene.originalScene,scene.signedEpoch,scene.world,
                    scene.p1Actor,scene.p1Owner,start,start+0x1000u*2u,id};
                // Camera range is disjoint from the actor and other peers.
                io[id-2]=&engine;assert(scheduler.Bind(engine,engine.scope,mask));
                auto& proof=proofs[id];proof.peer=id;
                proof.resources={start,start+0x2000,start+0x4000,start+0x6000,
                    start+0x8000,start+0xa000,start+0xc000,start+0xe000,
                    start+0x10000,start+0x12000};
                proof.nativeOwned=proof.setupDone=proof.proxyOwned=proof.aiBound=true;
                proof.animationOwned=proof.audioOwned=proof.weaponOwned=proof.bodyVisible=true;
                proof.engineTeardownProven=proof.hostWorldAuthoritative=true;
            }
            assert(scheduler.Tick(io,1)==OriginalSetupState::SetupFinished);
            assert(world.active==1&&!world.visits);
            for(unsigned phase=1;phase<=5;++phase){
                for(uint8_t id=2;id<=count;++id){
                    auto& proof=proofs[id];proof.phase=static_cast<OriginalHumanPhase>(phase);
                    proof.frame=phase;assert(lanes.Advance(proof));
                }
            }
            const std::array<uint64_t,5> generations{0,11,22,33,44};
            std::array<OriginalGuestHostWorldInbox,3> guestWorlds{};
            OriginalAllOtherHumansSource hostOthers;
            std::array<OriginalGuestHostNpcInbox,3> guestNpcs{};
            std::array<OriginalGuestCanonicalSourceBarrier,3> guestBarriers{};
            std::array<OriginalPuppetCanonicalPoseGate,5> gates{};
            std::array<OriginalBotLookPlan,5> plans{};
            std::array<std::array<OriginalBotSlotSource,kOriginalBotPoolSlots>,5> pools{};
            std::array<std::array<uint64_t,5>,5> appearanceGenerations{};
            // Independently scoped fixture appearance resources, not host
            // actor lifetimes, and never installed into original memory.
            for(uint8_t self=1;self<=count;++self){
                auto& pool=pools[self];
                pool[7]={111u+self,222,333,444,555};
                for(uint8_t i=0;i<3;++i)
                    pool[31-i]={0,0,uint32_t(10+i),uint32_t(20+i),uint32_t(30+i)};
                for(uint8_t id=1;id<=count;++id)
                    appearanceGenerations[self][id]=1000u*(stage+1)+100u*self+id;
                OriginalBotPuppetPlanner planner;
                assert(planner.Bind(ticket.scene_epoch,self,mask,true,true)&&
                    planner.Plan(pool,appearanceGenerations[self],plans[self]));
                assert(gates[self].Arm(ticket.scene_epoch,ticket.nonce,self,mask,true,true));
            }
            // Independent synthetic host progress source. These values
            // are NOT inferred from movement, hits or native combat.
            constexpr OriginalObjectiveDescriptorId objectiveId{7,2,5,3,9,1,4,8};
            constexpr std::array<OriginalObjectiveDescriptorId,1> objectiveIds{objectiveId};
            OriginalObjectiveStoryScope objectiveScope{};
            objectiveScope.session[0]=201;
            objectiveScope.token=int64_t(ticket.nonce);objectiveScope.rosterRevision=42;
            objectiveScope.sceneEpoch=int32_t(ticket.scene_epoch);
            objectiveScope.stage=uint8_t(ticket.stage);objectiveScope.participants=mask;
            auto captureProgress=[&](uint32_t counter){
                const std::array<OriginalObjectiveValue,1> values{{{objectiveId,counter,1}}};
                return CaptureCommittedHostObjectives(host,ticket,objectiveScope,values);
            };
            CommittedHostReadbackOffer publisher;
            uint32_t wireTick=0;
            std::optional<CommittedHostWorldReadback> previousReadback;
            uint32_t frame=5,sequence=0;
            auto observe=[&]{
                return PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,Clock::time_point{milliseconds(now)});
            };
            auto publish=[&](uint8_t moving,bool shortBudget){
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(91+stage),0,int32_t(ticket.stage),42,0,
                    int32_t(ticket.nonce),mask,201,22,33,44,int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;for(auto x:prefix)words[at++]=x;
                ++sequence;
                for(uint8_t id=2;id<=count;++id){
                    const bool active=id==moving;
                    const int32_t row[]={id,int32_t(sequence),active?100*id:0,
                        active?-100*id:0,active?1000*id:0,
                        active?(shortBudget?1:2):0,active?800*id:0,active?-700*id:0,
                        shortBudget&&id==2?20:250};
                    for(auto x:row)words[at++]=x;
                }
                if(wireInputsPath){
                    unsigned actualCount=0,actualStage=0,actualSequence=0;
                    std::size_t size=0;
                    assert(bool(wireInputs>>actualCount>>actualStage>>actualSequence>>size));
                    assert(actualCount==count&&actualStage==stage+1&&
                        actualSequence==sequence&&size==at);
                    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> imported{};
                    for(std::size_t i=0;i<size;++i){
                        assert(bool(wireInputs>>imported[i]));
                        assert(imported[i]==words[i]);
                    }
                    // Only actual Java round-tripped words enter this inbox.
                    words=imported;++importedBatches;importedRows+=count-1;
                }
                const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==unsigned(count-1));
            };
            auto round=[&](uint8_t freshMask,uint8_t moving){
                ++frame;
                assert(!observe());
                for(uint8_t id=2;id<=count;++id){
                    proofs[id].frame=frame;assert(lanes.Advance(proofs[id]));
                }
                const auto batch=observe();
                assert(batch&&batch->reservedPeerMask==remote&&batch->freshPeerMask==freshMask);
                const auto x=world.x,y=world.y;
                const auto connected=world.connected,updates=world.updates;
                ++world.worldFrames; // fixture's one post-world frame
                world.visits=0;world.batch=&*batch;
                const auto updated=scheduler.TickHumans(io,frame);
                assert(updated==OriginalHumanUpdateStatus::Updated);
                world.batch=nullptr;
                assert(world.active==1&&world.visits==unsigned(count-1)&&world.x[1]==77&&world.y[1]==-88);
                assert(world.updates[1]==0&&world.connected[1]==0);
                for(uint8_t id=2;id<=count;++id){
                    const auto& pad=batch->ports[id-2];
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1);
                    assert(world.connected[id]==connected[id]+(pad.connected?1u:0u));
                    const bool moved=id==moving&&(freshMask&(1u<<(id-1)));
                    assert(pad.rx==(moved?800*id:0)&&pad.ry==(moved?-700*id:0));
                    assert(pad.yawCentiDegrees==(moved?1000*id:0));
                    assert(pad.analog[0]==(moved&&sequence!=count?255:0)&&
                        pad.analog[7]==(moved&&sequence==count?255:0));
                    assert(pad.lx==(moved?ExpandOriginalPadAxis(100*id):0)&&
                        pad.ly==(moved?ExpandOriginalPadAxis(-100*id):0));
                    assert(world.x[id]-x[id]==(moved?pad.lx:0));
                    assert(world.y[id]-y[id]==(moved?pad.ly:0));
                }
                // Independently read fixture positions after the scheduler;
                // the source is NOT the pad values or a guessed trajectory.
                // Source-layout fixture: an independent bounded memory
                // reader exposes the original actor fields after Update.
                // The provider attests lifetime only in this fixture.
                struct PoseMemory {
                    uint32_t actor=0;
                    std::array<float,5> fields{};
                    bool Contains(uint32_t address,uint32_t n)const noexcept{
                        return address>=actor&&uint64_t(address)+n<=uint64_t(actor)+0x900u;
                    }
                    bool Read32(uint32_t address,uint32_t& value)const noexcept{
                        if(!Contains(address,4u))return false;
                        switch(address-actor){
                        case 0:value=0x28CFE0u;return true;
                        case 0xC4:value=2u;return true;
                        case 0xA0:value=std::bit_cast<uint32_t>(fields[0]);return true;
                        case 0xA4:value=std::bit_cast<uint32_t>(fields[1]);return true;
                        case 0xA8:value=std::bit_cast<uint32_t>(fields[2]);return true;
                        case 0xF0:value=std::bit_cast<uint32_t>(fields[3]);return true;
                        case 0xF8:value=std::bit_cast<uint32_t>(fields[4]);return true;
                        default:return false;
                        }
                    }
                };
                constexpr std::array<float,5> fx{0.f,0.f,1.f,0.f,-1.f};
                constexpr std::array<float,5> fz{0.f,1.f,0.f,-1.f,0.f};
                constexpr std::array<int32_t,5> yaw{0,0,9000,18000,-9000};
                std::array<HostActorPoseBinding,4> bindings{};
                std::array<PoseMemory,5> memories{};
                for(uint8_t id=1;id<=count;++id){
                    const uint32_t actor=id==1?scene.p1Actor:proofs[id].resources.actor;
                    bindings[count-id]={scene.originalScene,generations[id],frame,actor,id,0};
                    memories[id]={actor,{float(world.x[id])/100.f,
                        float(world.y[id])/100.f,float(id),fx[id],fz[id]}};
                }
                unsigned frameChecks=0,visits=0;
                std::array<unsigned,5> witnessed{};
                std::array<uint8_t,8> readOrder{};
                // Even permissive provider callbacks must not expose the
                // wrong lane to the memory reader, including a P1/P2 swap.
                for(unsigned fault=0;fault<4;++fault){
                    auto wrong=bindings;
                    auto native=scene.originalScene;
                    if(fault==0)std::swap(wrong[count-1].actor,wrong[count-2].actor);
                    if(fault==1)wrong[count-2].actor+=0x1000u;
                    if(fault==2)wrong[count-1].actor+=0x1000u;
                    if(fault==3){
                        ++native;
                        for(auto& b:wrong)b.nativeScene=native;
                    }
                    assert(!ReadCommittedHostActorFrame(host,ticket,lanes,native,
                        frame,42,updated,generations,
                        std::span<const HostActorPoseBinding>(wrong.data(),count),
                        [&](const HostActorPoseBinding& b)noexcept -> const PoseMemory& {
                            ++visits;return memories[b.peer];
                        },[](const auto&...)noexcept{return true;},
                        [](const auto&)noexcept{return true;}));
                    assert(!visits);
                }
                // The first frame callback must not repair an invalid
                // caller-supplied generation before the rows are pinned.
                auto invalid=bindings;
                ++invalid[0].actorGeneration;
                unsigned repairs=0;
                assert(!ReadCommittedHostActorFrame(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,generations,
                    std::span<const HostActorPoseBinding>(invalid.data(),count),
                    [&](const HostActorPoseBinding& b)noexcept -> const PoseMemory& {
                        ++visits;return memories[b.peer];
                    },[&](const auto&...)noexcept{
                        ++repairs;invalid=bindings;return true;
                    },[](const auto&)noexcept{return true;}));
                assert(!repairs&&!visits);
                // A provider may retire the generation of another member
                // while inspecting this one. Stop before the next read.
                for(unsigned fault=0;fault<3;++fault){
                    auto live=generations;
                    unsigned readers=0,checks=0;
                    assert(!ReadCommittedHostActorFrame(host,ticket,lanes,
                        scene.originalScene,frame,42,updated,live,
                        std::span<const HostActorPoseBinding>(bindings.data(),count),
                        [&](const HostActorPoseBinding& b)noexcept -> const PoseMemory& {
                            if(++readers==1&&fault==1)++live[1];
                            return memories[b.peer];
                        },[&](const auto&...)noexcept{
                            if(fault==0)++live[1];
                            return true;
                        },[&](const auto&)noexcept{
                            if(++checks==1&&fault==2)++live[1];
                            return true;
                        }));
                    assert(readers==(fault==0?0u:1u)&&checks==(fault==2?1u:0u));
                }
                // A successful bounds check or word read can also retire
                // another actor. No later access may use the stale roster.
                struct RetiringReader {
                    const PoseMemory& memory;
                    uint64_t& generation;
                    unsigned& accesses;
                    unsigned retireAt;
                    void after()const noexcept{
                        if(++accesses==retireAt)++generation;
                    }
                    bool Contains(uint32_t address,uint32_t n)const noexcept{
                        const bool ok=memory.Contains(address,n);
                        after();return ok;
                    }
                    bool Read32(uint32_t address,uint32_t& value)const noexcept{
                        const bool ok=memory.Read32(address,value);
                        after();return ok;
                    }
                };
                // Four span checks and seven words per raw observation.
                for(unsigned retireAt:{1u,4u,5u,7u,10u,11u,12u,21u,22u,22u*count+1u}){
                    auto live=generations;
                    unsigned accesses=0;
                    assert(!ReadCommittedHostActorFrame(host,ticket,lanes,
                        scene.originalScene,frame,42,updated,live,
                        std::span<const HostActorPoseBinding>(bindings.data(),count),
                        [&](const HostActorPoseBinding& b)noexcept{
                            return RetiringReader{memories[b.peer],live[b.peer==1?2:1],accesses,retireAt};
                        },[](const auto&...)noexcept{return true;},
                        [](const auto&)noexcept{return true;}));
                    assert(accesses==retireAt);
                }
                const auto captured=ReadCommittedHostActorFrame(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,generations,
                    std::span<const HostActorPoseBinding>(bindings.data(),count),
                    [&](const HostActorPoseBinding& b)noexcept -> const PoseMemory& {
                        assert(visits<readOrder.size());
                        readOrder[visits++]=b.peer;
                        return memories[b.peer];
                    },
                    [&](const MissionTicket& current,uint64_t native,uint32_t observedFrame,
                        uint32_t revision)noexcept{
                        ++frameChecks;
                        return current==ticket&&native==scene.originalScene&&
                            observedFrame==frame&&revision==42&&world.active==1&&!world.batch&&
                            updated==OriginalHumanUpdateStatus::Updated;
                    },
                    [&](const HostActorPoseBinding& live)noexcept{
                        const uint8_t id=live.peer;
                        if(id<1||id>count)return false;
                        ++witnessed[id];
                        return world.active==1&&!world.batch&&
                            updated==OriginalHumanUpdateStatus::Updated&&
                            live.nativeScene==scene.originalScene&&live.originalFrame==frame&&
                            live.actorGeneration==generations[id]&&
                            live.actor==(id==1?scene.p1Actor:proofs[id].resources.actor)&&
                            (id==1||lanes.PadReady(id,ticket.scene_epoch))&&!live.flags;
                    });
                assert(frameChecks==4&&visits==2u*count);
                for(uint8_t id=1;id<=count;++id){
                    assert(witnessed[id]==10&&readOrder[count-id]==id&&readOrder[count+id-1]==id);
                    assert(captured&&captured->humans[id].id==id&&
                        captured->humans[id].x==world.x[id]&&captured->humans[id].y==world.y[id]&&
                        captured->humans[id].z==100*id&&captured->humans[id].yaw==yaw[id]&&
                        !captured->humans[id].flags);
                }
                assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame&&
                    captured->rosterRevision==42&&captured->humans[1].x==77);
                for(uint8_t id=1;id<=count;++id){
                    assert(captured->humans[id].id==id&&captured->humans[id].x==world.x[id]&&
                        captured->humans[id].y==world.y[id]);
                    if(previousReadback&&id!=moving)
                        assert(previousReadback->humans[id]==captured->humans[id]);
                }
                // Staged sink owns accepted sequence, not the readback.
                // The real Java/TLS sequencer is not used by this fixture.
                unsigned offers=0;
                const auto accepted=publisher.Offer(host,ticket,*captured,now,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                        uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&
                            originalFrame==frame&&revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return now+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        assert(proposed.views.wireTick==wireTick+1&&
                            proposed.capturedAtMs==now&&proposed.nativeScene==scene.originalScene&&
                            proposed.rosterRevision==42);
                        // Independent fixture sink acceptance with its own
                        // clock. No live queue or transport is asserted.
                        const uint64_t sinkAt=now+2;
                        return sinkAt>=proposed.capturedAtMs&&
                            sinkAt-proposed.capturedAtMs<=350u;
                    });
                assert(accepted&&offers==1&&publisher.AcceptedTick()==wireTick+1);
                wireTick=accepted->views.wireTick;
                const bool finalRound=wireTick==unsigned(count+2);
                const uint32_t npcTick=finalRound?2u:1u;
                const int32_t health=finalRound?400:900;
                const uint32_t counter=finalRound?2u:1u;
                const auto progress=captureProgress(counter);
                const auto completedProgress=finalRound?captureProgress(3):std::nullopt;
                assert(progress&&bool(completedProgress)==finalRound);
                // Consume only the accepted publication's projections.
                const auto* views=&accepted->views;
                assert(views&&views->ticket==ticket&&views->originalFrame==frame&&
                    views->wireTick==wireTick&&views->hostOthers.count==5u+6u*unsigned(count-1));
                if(wireFixturePath){
                    // Input is the independent accepted readback, expected
                    // output is the native guest projection for each slot.
                    // This text is a test fixture, NOT a new wire format.
                    wireFixture<<unsigned(count)<<' '<<ticket.session<<' '<<ticket.nonce
                        <<' '<<ticket.mission<<' '<<ticket.stage<<' '<<ticket.scene_epoch
                        <<' '<<captured->rosterRevision<<' '<<views->wireTick
                        <<' '<<views->originalFrame<<' '<<accepted->capturedAtMs;
                    for(uint8_t id=1;id<=count;++id){
                        const auto& row=captured->humans[id];
                        wireFixture<<' '<<unsigned(row.id)<<' '<<row.x<<' '<<row.y
                            <<' '<<row.z<<' '<<row.yaw<<' '<<row.flags;
                    }
                    for(uint8_t self=2;self<=count;++self){
                        const auto& projection=views->guests[self-2];
                        wireFixture<<' '<<projection.count;
                        for(std::size_t i=0;i<projection.count;++i)
                            wireFixture<<' '<<projection.words[i];
                    }
                    wireFixture<<'\n';
                    assert(wireFixture.good());
                }
                // Host pose input is obtained from its newly accepted
                // other-human source; only P1 needs the full readback.
                const uint64_t hostCheckedAt=now+2;
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,wireTick,hostOthers,now,hostCheckedAt);
                assert(hostSample&&hostSample->receiptMs==now&&hostSample->tick==wireTick&&
                    hostSample->self==1&&hostOthers.Self()==1);
                for(uint8_t id=1;id<=count;++id){
                    const auto& p=hostSample->humans[id];
                    const auto& expected=captured->humans[id];
                    assert(p.id==id&&p.xCm==expected.x&&p.yCm==expected.y&&
                        p.zCm==expected.z&&p.yawCentiDeg==expected.yaw&&p.flags==expected.flags);
                }
                for(uint8_t id=count+1;id<=4;++id)assert(!hostSample->humans[id].id);
                OriginalOtherHumanBody boundary{};
                assert(hostOthers.Read(2,now+350,boundary)&&!hostOthers.Read(2,now+351,boundary));
                OriginalOtherHumanBody omitted{};
                assert(!hostOthers.Read(1,hostCheckedAt,omitted));
                for(uint8_t id=2;id<=count;++id){
                    OriginalOtherHumanBody body{};
                    const auto& expected=captured->humans[id];
                    assert(hostOthers.Read(id,hostCheckedAt,body)&&body.self==1&&body.peer==id&&
                        body.epoch==ticket.scene_epoch&&body.revision==42&&body.tick==wireTick&&
                        body.x==expected.x&&body.y==expected.y&&body.z==expected.z&&
                        body.yaw==expected.yaw&&body.flags==expected.flags);
                }
                // Poll the existing unified guest scene consumer. Body,
                // ally, NPC and objective lanes must agree on this exact
                // accepted human/NPC pair; objective values have their
                // own explicitly selected snapshot, not a movement tick.
                auto pollGuest=[&](uint8_t self,const OriginalGuestLaunchMatchKey& key,
                    uint64_t localScene,uint64_t checkedAt,uint64_t receipt,bool qualified,
                    const OriginalObjectiveStorySnapshot& snapshot,uint32_t expectedNpcTick,
                    int32_t expectedHealth,uint32_t expectedCounter){
                    GuestCommittedPresentationState view{};
                    assert(presentations[self-2].Poll(guestMissions[self-2],ticket,
                        &snapshot,objectiveScope,objectiveIds,key,localScene,
                        guestBarriers[self-2],guestWorlds[self-2],guestNpcs[self-2],
                        gates[self],pools[self],appearanceGenerations[self],true,true,
                        [checkedAt]()noexcept{return checkedAt;},view));
                    assert(view.scene.visible==qualified&&bool(view.bodies)==qualified);
                    if(!qualified){
                        assert(!view.scene.allyMask&&!view.scene.npcMask&&view.scene.objectives.empty());
                        return view.bodies;
                    }
                    const auto& model=view.scene;
                    assert(model.scope==objectiveScope&&model.humanTick==wireTick&&
                        model.npcTick==expectedNpcTick&&
                        model.allyMask==uint8_t(mask&~(1u<<(self-1)))&&
                        model.npcMask==(expectedHealth?uint32_t(1)<<9:0u)&&
                        model.objectives.size()==1&&model.objectives[0].descriptorId==objectiveId&&
                        model.objectives[0].counter==expectedCounter);
                    if(expectedHealth)
                        assert(model.npcs[9]==(OriginalNpcValue{9,0,100,200,300,expectedHealth}));
                    assert(view.bodies->sourceTick==wireTick&&view.bodies->receiptMs==receipt&&
                        view.bodies->count==count-1&&!model.allies[self].id);
                    for(uint8_t id=1;id<=count;++id)
                        if(id!=self)assert(model.allies[id]==captured->humans[id]);
                    return view.bodies;
                };
                // Each perspective supplies its actual accepted sample.
                // Host readback rows are expectations for the displayed
                // bodies, rather than an alternative display input.
                auto display=[&](uint8_t self,const CanonicalHumanFrame& sample,
                    uint64_t checkedAt,bool qualified,
                    const OriginalGuestLaunchMatchKey& key,uint64_t localScene){
                    const uint64_t receipt=sample.receiptMs;
                    assert(sample.self==self&&sample.tick==wireTick&&
                        sample.sceneEpoch==ticket.scene_epoch&&sample.rosterMask==mask);
                    const auto& pool=pools[self];
                    const auto& identities=appearanceGenerations[self];
                    auto& gate=gates[self];
                    const uint32_t firstVisible=self==1?1u:3u;
                    if(qualified){
                        PuppetPoseBatch accepted{};
                        if(wireTick==firstVisible)
                            assert(gate.Accept(plans[self],pool,identities,sample,checkedAt,accepted));
                        else
                            assert(gate.AcceptContinuing(pool,identities,sample,checkedAt,accepted));
                    }
                    std::optional<PuppetPoseBatch> current;
                    if(self==1)current=ReadCommittedHostPuppetValues(host,ticket,42,hostOthers,
                        gate,pool,identities,true,true,true,checkedAt);
                    else current=pollGuest(self,key,localScene,checkedAt,receipt,qualified,
                        *progress,npcTick,health,counter);
                    assert(bool(current)==qualified);
                    BodyDisplayChange out{};
                    assert(displays[self].Poll(ticket,self,stage+1,current,out));
                    const uint8_t other=uint8_t(mask&~(1u<<(self-1)));
                    if(!qualified){
                        assert(!out.current.visibleMask&&!out.addedMask&&!out.movedMask);
                        assert(out.retiredMask==(stage&&wireTick==1?other:0));
                        return;
                    }
                    const auto& visible=out.current;
                    assert(visible.ticket==ticket&&visible.self==self&&visible.visibleMask==other&&
                        visible.sourceTick==wireTick&&visible.receiptMs==receipt&&
                        visible.localLifetime==stage+1&&!visible.bodies[self].id);
                    uint8_t moved=0;
                    for(uint8_t id=1;id<=count;++id){
                        if(id==self)continue;
                        const auto& body=visible.bodies[id];
                        const auto& expected=captured->humans[id];
                        assert(body.id==id&&body.sceneEpoch==ticket.scene_epoch&&
                            body.humanGeneration==identities[id]&&body.opaqueModel==111u+self&&
                            body.xCm==expected.x&&body.yCm==expected.y&&body.zCm==expected.z&&
                            body.yawCentiDeg==expected.yaw&&body.flags==expected.flags);
                        if(previousReadback&&previousReadback->humans[id]!=expected)
                            moved|=uint8_t(1u<<(id-1));
                    }
                    if(wireTick==firstVisible){
                        assert(out.replaceAll&&out.addedMask==other&&!out.movedMask);
                        assert(out.retiredMask==(stage&&self==1?other:0));
                    }else{
                        assert(!out.replaceAll&&!out.retiredMask&&!out.addedMask&&out.movedMask==moved);
                    }
                };
                display(1,*hostSample,hostCheckedAt,true,{},scene.originalScene);
                for(uint8_t self=count+1;self<=4;++self){
                    const auto& unused=views->guests[self-2];
                    assert(!unused.count);
                    for(auto word:unused.words)assert(!word);
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=140+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& guestView=views->guests[self-2];
                    assert(guestView.count==4u+6u*unsigned(count));
                    auto& received=guestWorlds[self-2];
                    // Model distinct local receive clocks; never substitute
                    // the host's fixture time for the guest receive stamp.
                    const uint64_t guestNow=now+1000u*self;
                    const uint64_t guestScene=200u+4u*stage+self;
                    // Spend three milliseconds of each independent receive
                    // budget before using the accepted detached pose frame.
                    const uint64_t checkedAt=guestNow+3;
                    const uint32_t budget=40u+10u*self;
                    unsigned clockReads=0;
                    const auto guestSample=IngestCommittedGuestPoseFrame(guestMissions[self-2],
                        ticket,key,true,received,
                        std::span<const int32_t>(guestView.words.data(),guestView.count),
                        guestNow,budget,[&]()noexcept{++clockReads;return checkedAt;});
                    assert(guestSample&&clockReads==1&&guestSample->receiptMs==guestNow&&
                        guestSample->tick==wireTick&&guestSample->self==self);
                    for(uint8_t id=1;id<=count;++id){
                        const auto& p=guestSample->humans[id];
                        const auto& expected=captured->humans[id];
                        assert(p.id==id&&p.xCm==expected.x&&p.yCm==expected.y&&
                            p.zCm==expected.z&&p.yawCentiDeg==expected.yaw&&p.flags==expected.flags);
                    }
                    assert(received.Tick()==wireTick&&received.PlayerMask(checkedAt)==mask);
                    assert(received.Fresh(guestNow+budget)&&!received.Fresh(guestNow+budget+1));
                    for(uint8_t id=1;id<=count;++id){
                        OriginalHostAvatar observed{};
                        const bool visible=received.ReadRemote(id,checkedAt,observed);
                        assert(visible==(id!=self));
                        if(visible)assert(observed==captured->humans[id]);
                    }
                    auto& npcs=guestNpcs[self-2];
                    if(wireTick==1||finalRound){
                        const int32_t n[]={int32_t(ticket.scene_epoch),int32_t(npcTick),
                            1,9,100,200,300,health,0};
                        // NPC capture has its own receive time and budget.
                        const uint64_t npcReceipt=guestNow+1;
                        assert(npcs.IngestScoped(key,n,9,npcReceipt,100,
                            [checkedAt]()noexcept{return checkedAt;}));
                    }
                    auto& barrier=guestBarriers[self-2];
                    const bool qualified=barrier.Observe(key,guestScene,received,npcs,checkedAt);
                    assert(qualified==(wireTick>=3));
                    display(self,*guestSample,checkedAt,qualified,key,guestScene);
                    if(finalRound){
                        // The next independent host progress sample removes
                        // the synthetic NPC while human tick/receipt remain
                        // unchanged. No second pose acceptance or update.
                        const uint64_t progressAt=checkedAt+1;
                        const int32_t n[]={int32_t(ticket.scene_epoch),3,0};
                        assert(npcs.IngestScoped(key,n,3,progressAt,100));
                        assert(barrier.Observe(key,guestScene,received,npcs,progressAt));
                        const auto bodies=pollGuest(self,key,guestScene,progressAt,
                            guestNow,true,*completedProgress,3,0,3);
                        assert(bodies&&received.Tick()==wireTick&&
                            received.Fresh(guestNow+budget)&&!received.Fresh(guestNow+budget+1));
                        BodyDisplayChange unchanged{};
                        assert(displays[self].Poll(ticket,self,stage+1,bodies,unchanged));
                        assert(!unchanged.replaceAll&&!unchanged.addedMask&&
                            !unchanged.movedMask&&!unchanged.retiredMask&&
                            unchanged.current.sourceTick==wireTick&&
                            unchanged.current.receiptMs==guestNow&&
                            unchanged.current.visibleMask==uint8_t(mask&~(1u<<(self-1))));
                    }
                }
                previousReadback=captured;
            };
            for(uint8_t moving=2;moving<=count;++moving){
                now+=10;publish(moving,false);round(remote,moving);
            }
            now+=10;publish(2,true);round(remote,2);
            now+=21;round(uint8_t(remote&~2u),2);
            now+=10;publish(0,false);round(remote,0);
            assert(world.worldFrames==unsigned(count+2)&&!scheduler.Quarantined());
            for(uint8_t id=2;id<=count;++id)assert(world.updates[id]==world.worldFrames);
            // Independent observed teardown is a fixture premise; no
            // destructor or room transition implies native destruction.
            assert(lanes.ReleaseAfterEngineTeardown(true));now+=10;
        }
    }
    if(wireInputsPath){
        int32_t extra=0;
        assert(!(wireInputs>>extra)&&wireInputs.eof());
        assert(importedBatches==24&&importedRows==52);
        std::cout<<"ORIGINAL_COMMITTED_HOST_INPUT_JAVA_CODEC_CHAIN_PASS batches="
            <<importedBatches<<" rows="<<importedRows
            <<" actual Java codec input to native scoped pads and scheduler readback; fixture only\n";
    }
    if(wireFixturePath){wireFixture.close();assert(!wireFixture.fail());}
    std::cout<<"ORIGINAL_COMMITTED_HOST_SCHEDULED_PAD_ROUNDS_PASS existing scheduler consumes each current compact pad once per fixture frame, restores P1 between peers, independent expiry and neutral, two stages; synthetic IO only\n";
    std::cout<<"ORIGINAL_COMMITTED_HOST_POST_UPDATE_READBACK_PASS independent post-update fixture rows, full roster, separate wire tick, every guest excludes self, two stages; detached only\n";
    std::cout<<"ORIGINAL_COMMITTED_HOST_READBACK_PERSPECTIVES_PASS same detached post-update rows feed existing host-other and every guest canonical inbox, separate tick, exact scope and perspective, two stages; no transport\n";
    std::cout<<"ORIGINAL_COMMITTED_READBACK_BODY_DISPLAY_CHAIN_PASS scheduler readback through host and guest source inboxes, existing committed pose gates and body reconciliation, independent receiver clocks, three guest confirmations and stage retirement; fixture only\n";
    std::cout<<"ORIGINAL_COMMITTED_GUEST_POSE_INGRESS_PASS new scoped guest inbox acceptance supplies complete pose gate input, self stays hidden, receive clock and shortened budget unchanged; fixture only\n";
    std::cout<<"ORIGINAL_COMMITTED_HOST_POSE_INGRESS_PASS host remote pose input from newly accepted other-human source, P1 from same current post-update readback only, preserved read clock and 350ms budget, all perspectives across two stages; fixture only\n";
    std::cout<<"ORIGINAL_COMMITTED_HOST_ACTOR_POSE_READBACK_PASS original-layout feet and forward quantization, independent fixture actor bindings and five lifetime observations per row, exact canonical body display across all perspectives and two stages; no native IO provider\n";
    std::cout<<"ORIGINAL_COMMITTED_HOST_ACTOR_FRAME_READBACK_PASS complete distinct roster spans, two bounded whole-roster passes in opposite order, four independent frame checks, same exact detached pose values and full display chain across two stages; fixture only\n";
    std::cout<<"ORIGINAL_COMMITTED_READBACK_TEAM_PROGRESS_DISPLAY_PASS scheduler actor readback and accepted guest bodies join current ally/NPC/objective display, independent NPC-only progress preserves human tick and receive budget, two stages; fixture only\n";

    // Independent staged scheduling fixture: select the newest detached
    // pad values immediately before a single update of each human. A
    // retained earlier preview is historical data, not live authority.
    // Keep the existing Java input/output file handoff unchanged.
    unsigned latestCases=0,latestFrames=0,latestSeedRows=0,latestReports=0,
        latestPreviews=0,latestRows=0,latestVisits=0,latestHeld=0,latestNeutral=0;
    unsigned lateCases=0,lateFrames=0,lateSeeds=0,lateReports=0,latePreviews=0,
        latePadRows=0,lateVisits=0,lateCaptures=0,lateCaptureRows=0,lateHostRows=0,
        lateGuestViews=0,lateRemoteRows=0;
    unsigned gapCases=0,gapFrames=0,gapRows=0,gapVisits=0,gapAttempts=0,
        gapAccepted=0,gapDeclined=0,gapHostChecks=0,gapGuestChecks=0,gapRemoteRows=0;
    unsigned silentCases=0,silentFrames=0,silentRows=0,silentVisits=0,
        silentConnected=0,silentAbsent=0,silentAllAbsent=0,silentPartial=0,
        silentGuestViews=0,silentRemoteRows=0,silentHostRows=0;
    unsigned localCases=0,localFrames=0,localVisits=0,localRows=0,
        localOnly=0,localConcurrent=0,remoteOnly=0,localHostRows=0,
        localGuestViews=0,localRemoteRows=0;
    unsigned displayWarmFrames=0,displayWarmVisible=0,displayWarmHidden=0,
        displayCurrent=0,displayRows=0,displayRepeated=0,displayMovedBits=0,
        displaySelfSuppressed=0,displayUnchanged=0;
    unsigned aimCases=0,aimFrames=0,aimVisits=0,aimRows=0,aimReports=0,
        aimDisplay=0,aimDisplayRows=0,aimRepeated=0,aimMoved=0,
        aimSelfSuppressed=0,aimUnchanged=0;
    unsigned excursionCases=0,excursionFrames=0,excursionVisits=0,excursionRows=0,
        excursionDeclined=0,excursionAccepted=0,excursionHeld=0,excursionReturned=0,
        excursionCurrent=0,excursionDisplayRows=0,excursionMoved=0,excursionSelfSuppressed=0;
    unsigned recipientCases=0,recipientFrames=0,recipientVisits=0,recipientRows=0,
        recipientAccepted=0,recipientHeld=0,recipientCaught=0,recipientDelivered=0,
        recipientDisplayRows=0,recipientMoved=0,recipientNpcRefresh=0;
    unsigned lossCases=0,lossFrames=0,lossVisits=0,lossRows=0,lossRetired=0,
        lossHidden=0,lossHostRows=0,lossGuestViews=0,lossGuestRows=0,lossMoved=0;
    unsigned rebindCases=0,rebindFrames=0,rebindVisits=0,rebindRows=0,rebindAdded=0,
        rebindHostRows=0,rebindHostMoved=0,rebindQuietHost=0,rebindGuestViews=0,
        rebindGuestRows=0,rebindGuestMoved=0;
    unsigned historyCases=0,historyHostEndpoint=0,historyHostMidpoint=0,
        historyHostRows=0,historyGuestSeeds=0,historyGuestMidpoints=0,
        historyGuestRepeat=0,historyGuestRows=0,historyOldGateHidden=0;
    unsigned clipCases=0,clipFrames=0,clipVisits=0,clipRows=0,clipOldRetired=0,
        clipHostPolls=0,clipHostIdle=0,clipHostWalk=0,clipGuestPolls=0,
        clipGuestRows=0,clipGuestIdle=0,clipGuestWalk=0,clipGuestRepeat=0;
    unsigned stopCases=0,stopFrames=0,stopVisits=0,stopRows=0,
        stopHostPolls=0,stopHostIdle=0,stopHostWalk=0,stopGuestPolls=0,
        stopGuestRows=0,stopGuestIdle=0,stopGuestWalk=0,stopStationaryHost=0,
        stopStationaryFocus=0;
    unsigned progressCases=0,progressCaptures=0,progressGuestPolls=0,
        progressNpcFirst=0,progressObjectiveFirst=0,progressConverged=0,progressQuiet=0,
        progressAllyRows=0,progressBodyRows=0,progressNpcRows=0,progressObjectiveRows=0,
        progressHostQuiet=0;
    unsigned rosterCases=0,rosterPolls=0,rosterSeeds=0,rosterDead=0,rosterEmpty=0,
        rosterHeld=0,rosterReplacements=0,rosterQuiet=0,rosterNpcRows=0,
        rosterBodyRows=0,rosterObjectiveRows=0;
    unsigned resumeCases=0,resumeFrames=0,resumeVisits=0,resumeCaptures=0,
        resumeHostPolls=0,resumeHostRows=0,resumeGuestPolls=0,resumeBodyRows=0,
        resumeNpcRows=0,resumeObjectiveRows=0;
    unsigned patchCases=0,patchCaptures=0,patchPolls=0,patchInstalls=0,
        patchHeld=0,patchSkippedInstall=0,patchConverged=0,patchQuiet=0,
        patchRows=0,patchObjectiveRows=0,patchInstalledRows=0,patchBodyRows=0,patchNpcRows=0;
    unsigned npcTravelCases=0,npcTravelPolls=0,npcTravelAccepted=0,npcTravelHeld=0,
        npcTravelReturned=0,npcTravelSkipped=0,npcTravelQuiet=0,npcTravelChanged=0,
        npcTravelRows=0,npcTravelBodies=0,npcTravelObjectives=0;
    unsigned npcCadenceCases=0,npcCadenceCaptures=0,npcCadencePolls=0,npcCadenceAccepted=0,
        npcCadenceHeld=0,npcCadenceBoundary=0,npcCadencePatches=0,npcCadenceRows=0,
        npcCadenceBodies=0,npcCadenceObjectives=0,npcCadenceQuiet=0;
    unsigned stationaryCadenceCases=0,stationaryCadenceFrames=0,stationaryCadenceVisits=0,
        stationaryCadenceCaptures=0,stationaryCadenceHostPolls=0,stationaryCadenceHostRows=0,
        stationaryCadenceGuestPolls=0,stationaryCadenceAccepted=0,stationaryCadenceSkipped=0,
        stationaryCadenceWalking=0,stationaryCadenceIdle=0,stationaryCadenceBoundary=0,
        stationaryCadenceBodyRows=0,stationaryCadenceNpcRows=0,stationaryCadenceObjectiveRows=0;
    unsigned heldPoseCases=0,heldPoseFrames=0,heldPoseVisits=0,heldPoseCaptures=0,
        heldPoseBlocked=0,heldPoseResumed=0,heldPoseNpcRefresh=0,heldPoseHostPolls=0,
        heldPoseHostRows=0,heldPoseGuestPolls=0,heldPoseBodyRows=0,heldPoseNpcRows=0,
        heldPoseObjectiveRows=0;
    unsigned passivePoseCases=0,passivePoseFrames=0,passivePoseVisits=0,passivePoseCaptures=0,
        passivePoseFocus=0,passivePoseOther=0,passivePoseHostPolls=0,passivePoseHostRows=0,
        passivePoseGuestPolls=0,passivePoseBodyRows=0,passivePoseNpcRows=0,passivePoseObjectiveRows=0;
    unsigned excursionClipCases=0,excursionClipFrames=0,excursionClipVisits=0,excursionClipCaptures=0,
        excursionClipAccepted=0,excursionClipSkipped=0,excursionClipHostPolls=0,excursionClipHostRows=0,
        excursionClipGuestPolls=0,excursionClipBodyRows=0,excursionClipNpcRows=0,excursionClipObjectiveRows=0,
        excursionClipFastWalk=0,excursionClipSlowIdle=0;
    unsigned receiptClipCases=0,receiptClipFrames=0,receiptClipVisits=0,receiptClipCaptures=0,
        receiptClipHostPolls=0,receiptClipHostRows=0,receiptClipGuestPolls=0,receiptClipBodyRows=0,
        receiptClipNpcRows=0,receiptClipObjectiveRows=0,receiptClipFastWalk=0,receiptClipSlowIdle=0,
        receiptClipBoundary=0;
    unsigned swappedClipCases=0,swappedClipFrames=0,swappedClipVisits=0,swappedClipCaptures=0,
        swappedClipHostPolls=0,swappedClipHostRows=0,swappedClipGuestPolls=0,swappedClipBodyRows=0,
        swappedClipNpcRows=0,swappedClipObjectiveRows=0,swappedClipNpcRefresh=0,swappedClipBoundary=0,
        swappedClipHeldIdle=0,swappedClipHeldWalk=0,swappedClipNewIdle=0,swappedClipNewWalk=0;
    unsigned interruptedClipCases=0,interruptedClipFrames=0,interruptedClipVisits=0,interruptedClipCaptures=0,
        interruptedClipHostPolls=0,interruptedClipHostRows=0,interruptedClipGuestPolls=0,interruptedClipBodyRows=0,
        interruptedClipNpcRows=0,interruptedClipObjectiveRows=0,interruptedClipNpcRefresh=0,interruptedClipBoundary=0,
        interruptedClipHeldIdle=0,interruptedClipHeldWalk=0,interruptedClipAllWalk=0,interruptedClipAllIdle=0;
    unsigned mixedInstallCases=0,mixedInstallCaptures=0,mixedInstallPolls=0,mixedInstallAccepted=0,
        mixedInstallSkipped=0,mixedInstallInstalls=0,mixedInstallPatches=0,mixedInstallBodyRows=0,
        mixedInstallNpcRows=0,mixedInstallObjectiveRows=0,mixedInstallOldBoundary=0,mixedInstallNewBoundary=0;
    unsigned fullBattleCases=0,fullBattlePolls=0,fullBattleAccepted=0,
        fullBattleFull=0,fullBattleSparse=0,fullBattleBoundary=0,fullBattleHumanBoundary=0,
        fullBattleChanged=0,fullBattleInstalls=0,fullBattleBodyRows=0,
        fullBattleNpcRows=0,fullBattleObjectiveRows=0;
    unsigned emptyProgressCases=0,emptyProgressCaptures=0,emptyProgressPolls=0,
        emptyProgressAccepted=0,emptyProgressEmpty=0,emptyProgressRepopulated=0,
        emptyProgressBoundary=0,emptyProgressPatches=0,emptyProgressInstalls=0,
        emptyProgressBodyRows=0,emptyProgressNpcRows=0,emptyProgressObjectiveRows=0;
    unsigned triInstallCases=0,triInstallFrames=0,triInstallVisits=0,triInstallCaptures=0,
        triInstallObjectiveCaptures=0,triInstallHostPolls=0,triInstallHostRows=0,triInstallGuestPolls=0,
        triInstallBodyRows=0,triInstallNpcRows=0,triInstallObjectiveRows=0,triInstallNpcAccepted=0,
        triInstallOldBoundary=0,triInstallPatches=0,triInstallSkipped=0,triInstallInstalls=0,triInstallRecovered=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1),remote=uint8_t(mask&~1u);
        HostMissionBarrier host;
        MissionTicket ticket{401,1800,0,1,1810,mask},committed{};
        OriginalHostHumanInbox inbox;
        uint64_t now=42000;
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{401,1801,0,2,1811,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            FixtureWorld world{};
            world.x[1]=91;world.y[1]=-73;
            OriginalHostHumanLanes lanes;
            const OriginalHumanHostScene scene{201+stage,ticket.scene_epoch,
                0x300000,0x300030,0x400000,0x480000,0x490000,mask};
            assert(lanes.Bind(scene));
            OriginalSetupFrameScheduler scheduler;
            std::array<FixtureIO,3> engines{};
            std::array<FixtureIO*,3> io{};
            std::array<OriginalHumanProof,5> proofs{};
            for(uint8_t id=2;id<=count;++id){
                const uint32_t start=0x100000u+uint32_t(id)*0x40000u;
                auto& engine=engines[id-2];engine.world=&world;
                engine.scope={scene.originalScene,scene.signedEpoch,scene.world,
                    scene.p1Actor,scene.p1Owner,start,start+0x2000u,id};
                io[id-2]=&engine;assert(scheduler.Bind(engine,engine.scope,mask));
                auto& proof=proofs[id];proof.peer=id;
                proof.resources={start,start+0x2000,start+0x4000,start+0x6000,
                    start+0x8000,start+0xa000,start+0xc000,start+0xe000,
                    start+0x10000,start+0x12000};
                proof.nativeOwned=proof.setupDone=proof.proxyOwned=proof.aiBound=true;
                proof.animationOwned=proof.audioOwned=proof.weaponOwned=proof.bodyVisible=true;
                proof.engineTeardownProven=proof.hostWorldAuthoritative=true;
            }
            assert(scheduler.Tick(io,1)==OriginalSetupState::SetupFinished);
            for(unsigned phase=1;phase<=5;++phase){
                for(uint8_t id=2;id<=count;++id){
                    auto& p=proofs[id];p.phase=static_cast<OriginalHumanPhase>(phase);
                    p.frame=phase;assert(lanes.Advance(p));
                }
            }
            uint32_t frame=5,sequence=0;
            std::array<TrustedHumanCommand,5> expected{};
            auto advance=[&]{
                ++frame;++now;
                for(uint8_t id=2;id<=count;++id){
                    proofs[id].frame=frame;assert(lanes.Advance(proofs[id]));
                }
            };
            auto ingest=[&](uint8_t focus,unsigned phase){
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),phase==0?int32_t(count-1):1};
                size_t at=0;for(auto value:prefix)words[at++]=value;
                for(uint8_t id=2;id<=count;++id){
                    if(phase&&id!=focus)continue;
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        int16_t(phase==2?0:(phase==1?-150*id:100*id)),
                        int16_t(phase==2?0:(phase==1?125*id:-75*id)),
                        int16_t(phase==1?-900*id:900*id),
                        uint8_t(phase==2?0:(phase==1?2:1)),
                        int16_t(phase==2?0:(phase==1?-500*id:400*id)),
                        int16_t(phase==2?0:(phase==1?600*id:-300*id))};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto value:row)words[at++]=value;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    (phase==0?unsigned(count-1):1u));
                if(!phase)latestSeedRows+=count-1;else ++latestReports;
            };
            auto check=[&](const CommittedHostPadBatch& batch,
                    const std::array<TrustedHumanCommand,5>& values,uint32_t expectedFrame){
                assert(batch.ticket==ticket&&batch.originalFrame==expectedFrame&&
                    batch.lifecycleGeneration==stage+1&&batch.reservedPeerMask==remote&&
                    batch.freshPeerMask==remote);
                for(uint8_t id=2;id<=count;++id){
                    const auto& e=values[id];const auto& pad=batch.ports[id-2];
                    assert(pad.connected&&pad.port==id-1&&pad.epoch==ticket.scene_epoch&&
                        pad.sequence==e.sequence&&pad.lx==ExpandOriginalPadAxis(e.x)&&
                        pad.ly==ExpandOriginalPadAxis(e.y)&&pad.rx==e.lookX&&pad.ry==e.lookY&&
                        pad.yawCentiDegrees==e.yaw&&!pad.buttons&&
                        pad.analog[0]==(e.flags&2?255:0)&&pad.analog[7]==(e.flags&1?255:0));
                    for(unsigned i=1;i<7;++i)assert(!pad.analog[i]);
                }
                for(uint8_t id=count+1;id<=4;++id){
                    const auto& pad=batch.ports[id-2];
                    assert(!pad.connected&&!pad.port&&!pad.sequence&&!pad.epoch&&!pad.lx&&!pad.ly);
                }
            };
            auto preview=[&]{
                const auto value=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,Clock::time_point{milliseconds(now)});
                assert(value);check(*value,expected,frame);
                ++latestPreviews;latestRows+=count-1;
                return *value;
            };
            auto run=[&](const CommittedHostPadBatch& current){
                check(current,expected,frame);
                const auto x=world.x,y=world.y;
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&current;++world.worldFrames;
                assert(scheduler.TickHumans(io,frame)==OriginalHumanUpdateStatus::Updated);
                world.batch=nullptr;
                assert(world.active==1&&world.visits==unsigned(count-1)&&
                    world.x[1]==91&&world.y[1]==-73&&!world.updates[1]&&!world.connected[1]);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]-x[id]==ExpandOriginalPadAxis(expected[id].x)&&
                        world.y[id]-y[id]==ExpandOriginalPadAxis(expected[id].y));
                    ++latestVisits;
                }
                ++latestFrames;
            };
            for(uint8_t focus=2;focus<=count;++focus){
                advance();ingest(focus,0);
                const auto earlier=preview();
                const auto historical=expected;
                const auto before=world.updates;
                ingest(focus,1);
                const auto selected=preview();
                assert(selected.ports[focus-2].sequence>earlier.ports[focus-2].sequence&&
                    selected.ports[focus-2].lx<0&&earlier.ports[focus-2].lx>0&&
                    world.updates==before);
                run(selected);
                check(earlier,historical,frame);
                // A later complete original frame with no ingress still
                // consumes the same fresh held report exactly once.
                advance();
                const auto held=preview();
                for(uint8_t id=2;id<=count;++id)
                    assert(held.ports[id-2].sequence==selected.ports[id-2].sequence);
                run(held);++latestHeld;
                advance();ingest(focus,2);
                const auto neutral=preview();
                const auto& pad=neutral.ports[focus-2];
                assert(pad.connected&&!pad.lx&&!pad.ly&&!pad.rx&&!pad.ry&&
                    !pad.analog[0]&&!pad.analog[7]&&pad.sequence>held.ports[focus-2].sequence);
                run(neutral);++latestNeutral;
                ++latestCases;
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==3u*unsigned(count-1));
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==world.worldFrames&&world.connected[id]==world.worldFrames);

            // Continue the same scheduler and inbox in a separate phase.
            // New input after Update changes the detached input preview,
            // not the already updated fixture world or its post-update
            // readback. Only the next genuine fixture frame consumes it.
            CommittedHostReadbackOffer latePublisher;
            OriginalAllOtherHumansSource lateHost;
            std::array<OriginalGuestHostWorldInbox,3> lateGuests{};
            const std::array<uint64_t,5> lateGenerations{0,101,202,303,404};
            uint32_t acceptedLateTick=0;
            auto sendLate=[&](uint8_t focus,bool replacement){
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),replacement?1:int32_t(count-1)};
                size_t at=0;for(auto word:prefix)words[at++]=word;
                for(uint8_t id=2;id<=count;++id){
                    if(replacement&&id!=focus)continue;
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        int16_t(replacement?-125*id:75*id),
                        int16_t(replacement?100*id:-50*id),
                        int16_t(replacement?-1100*id:950*id),
                        uint8_t(replacement?2:1),
                        int16_t(replacement?-600*id:450*id),
                        int16_t(replacement?700*id:-350*id)};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto word:row)words[at++]=word;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    (replacement?1u:unsigned(count-1)));
                if(replacement)++lateReports;else lateSeeds+=count-1;
            };
            auto latePreview=[&]{
                const auto p=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,Clock::time_point{milliseconds(now)});
                assert(p);check(*p,expected,frame);
                ++latePreviews;latePadRows+=count-1;
                return *p;
            };
            auto lateUpdate=[&](const CommittedHostPadBatch& batch){
                check(batch,expected,frame);
                const auto x=world.x,y=world.y;
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&batch;++world.worldFrames;
                const auto updated=scheduler.TickHumans(io,frame);
                world.batch=nullptr;
                assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                    world.visits==unsigned(count-1)&&world.x[1]==91&&world.y[1]==-73&&
                    !world.updates[1]&&!world.connected[1]);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]-x[id]==ExpandOriginalPadAxis(expected[id].x)&&
                        world.y[id]-y[id]==ExpandOriginalPadAxis(expected[id].y));
                    ++lateVisits;
                }
                ++lateFrames;return updated;
            };
            auto captureLate=[&](OriginalHumanUpdateStatus updated,
                    const std::array<int32_t,5>& x,const std::array<int32_t,5>& y){
                assert(world.active==1&&!world.batch&&world.x==x&&world.y==y);
                // Independent post-update fixture rows; z, facing and
                // flags are source values, never taken from a pad report.
                std::array<HostWorldReadbackRow,4> rows{};
                for(uint8_t id=1;id<=count;++id)
                    rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                        {id,world.x[id],world.y[id],200*id,700*id,int32_t(id%4)}};
                const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,true,lateGenerations,
                    std::span<const HostWorldReadbackRow>(rows.data(),count));
                assert(captured&&captured->ticket==ticket&&captured->nativeScene==scene.originalScene&&
                    captured->originalFrame==frame&&captured->rosterRevision==42);
                for(uint8_t id=1;id<=count;++id){
                    const OriginalHostAvatar wanted{id,x[id],y[id],200*id,700*id,int32_t(id%4)};
                    assert(captured->humans[id]==wanted);++lateCaptureRows;
                }
                for(uint8_t id=count+1;id<=4;++id)assert(!captured->humans[id].id);
                const uint64_t capturedAt=now;
                unsigned offers=0;
                const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                            uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                            revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return capturedAt+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                            proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                            proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                    });
                assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                ++acceptedLateTick;++lateCaptures;
                assert(accepted->views.wireTick==acceptedLateTick&&
                    accepted->views.hostOthers.count==5u+6u*unsigned(count-1));
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                assert(hostSample&&hostSample->tick==acceptedLateTick&&hostSample->receiptMs==capturedAt&&
                    hostSample->self==1&&hostSample->rosterMask==mask);
                for(uint8_t id=1;id<=count;++id){
                    const auto& row=hostSample->humans[id];const auto& want=captured->humans[id];
                    assert(row.id==id&&row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                        row.yawCentiDeg==want.yaw&&row.flags==want.flags);++lateHostRows;
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& view=accepted->views.guests[self-2];
                    auto& guest=lateGuests[self-2];
                    const uint64_t receipt=capturedAt+1000u*self;
                    assert(view.count==4u+6u*unsigned(count)&&
                        guest.IngestScoped(key,view.words.data(),view.count,receipt,80));
                    assert(guest.Tick()==acceptedLateTick&&guest.PlayerMask(receipt+2)==mask&&
                        guest.MatchesSourceScope(key)&&guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81));
                    OriginalHostAvatar observed{};
                    assert(!guest.ReadRemote(self,receipt+2,observed));
                    for(uint8_t id=1;id<=count;++id)if(id!=self){
                        assert(guest.ReadRemote(id,receipt+2,observed)&&observed==captured->humans[id]);
                        ++lateRemoteRows;
                    }
                    ++lateGuestViews;
                }
                for(uint8_t id=count+1;id<=4;++id)assert(!accepted->views.guests[id-2].count);
                return *captured;
            };
            for(uint8_t focus=2;focus<=count;++focus){
                advance();sendLate(focus,false);
                const auto applied=latePreview();
                const auto oldCommands=expected;
                const auto updated=lateUpdate(applied);
                const auto postX=world.x,postY=world.y;
                const auto postUpdates=world.updates,postConnected=world.connected;
                const auto postFrames=world.worldFrames;
                sendLate(focus,true);
                const auto replacement=latePreview();
                assert(replacement.ports[focus-2].sequence>applied.ports[focus-2].sequence&&
                    replacement.ports[focus-2].lx<0&&applied.ports[focus-2].lx>0);
                check(applied,oldCommands,frame);
                assert(world.x==postX&&world.y==postY&&world.updates==postUpdates&&
                    world.connected==postConnected&&world.worldFrames==postFrames);
                const auto previous=captureLate(updated,postX,postY);
                // Reading and publication never call another update.
                assert(world.updates==postUpdates&&world.worldFrames==postFrames);
                advance();
                const auto next=latePreview();
                for(uint8_t id=2;id<=count;++id)
                    assert(next.ports[id-2].sequence==replacement.ports[id-2].sequence);
                const auto nextUpdated=lateUpdate(next);
                const auto current=captureLate(nextUpdated,world.x,world.y);
                for(uint8_t id=2;id<=count;++id){
                    assert(current.humans[id].x-previous.humans[id].x==ExpandOriginalPadAxis(expected[id].x)&&
                        current.humans[id].y-previous.humans[id].y==ExpandOriginalPadAxis(expected[id].y)&&
                        current.humans[id].z==previous.humans[id].z&&
                        current.humans[id].yaw==previous.humans[id].yaw&&
                        current.humans[id].flags==previous.humans[id].flags);
                }
                assert(current.humans[1]==previous.humans[1]);++lateCases;
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==5u*unsigned(count-1)&&
                acceptedLateTick==2u*unsigned(count-1));
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==world.worldFrames&&world.connected[id]==world.worldFrames);

            // Continue the existing scheduler, source readers and publisher.
            // Ordinary bounded sink backpressure is NOT a world-update
            // failure. Do not rerun a missed frame or renew old receipts.
            for(uint8_t focus=2;focus<=count;++focus){
                std::optional<CommittedHostWorldReadback> lastAccepted;
                uint64_t lastAcceptedAt=0;
                uint32_t lastAcceptedTick=0;
                std::array<int32_t,5> startX=world.x,startY=world.y;
                std::array<int32_t,5> sumX{},sumY{};
                for(unsigned round=0;round<3;++round){
                    advance();
                    if(round<2){
                        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                        const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                            42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                            int32_t(ticket.scene_epoch),round?1:int32_t(count-1)};
                        size_t at=0;for(auto word:prefix)words[at++]=word;
                        for(uint8_t id=2;id<=count;++id){
                            if(round&&id!=focus)continue;
                            auto& e=expected[id];
                            e={id,++sequence,ticket.scene_epoch,
                                int16_t(round?-175*id:85*id),int16_t(round?95*id:-65*id),
                                int16_t(round?-1000*id:1000*id),uint8_t(round?2:1),
                                int16_t(round?-550*id:350*id),int16_t(round?450*id:-250*id)};
                            const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                                e.flags,e.lookX,e.lookY,250};
                            for(auto word:row)words[at++]=word;
                        }
                        ++now;const auto time=Clock::time_point{milliseconds(now)};
                        assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                            (round?1u:unsigned(count-1)));
                    }
                    const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                        stage+1,frame,true,true,Clock::time_point{milliseconds(now)});
                    assert(batch);check(*batch,expected,frame);
                    const auto updates=world.updates,connected=world.connected;
                    assert(world.active==1&&!world.batch);
                    world.visits=0;world.batch=&*batch;++world.worldFrames;
                    const auto updated=scheduler.TickHumans(io,frame);
                    world.batch=nullptr;
                    assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                        world.visits==unsigned(count-1)&&world.x[1]==91&&world.y[1]==-73);
                    for(uint8_t id=2;id<=count;++id){
                        sumX[id]+=ExpandOriginalPadAxis(expected[id].x);
                        sumY[id]+=ExpandOriginalPadAxis(expected[id].y);
                        assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                            world.connected[id]==connected[id]+1&&
                            world.x[id]==startX[id]+sumX[id]&&world.y[id]==startY[id]+sumY[id]);
                        ++gapVisits;
                    }
                    ++gapFrames;
                    std::array<HostWorldReadbackRow,4> rows{};
                    for(uint8_t id=1;id<=count;++id)
                        rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                            {id,world.x[id],world.y[id],200*id,700*id,int32_t(id%4)}};
                    const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                        scene.originalScene,frame,42,updated,true,lateGenerations,
                        std::span<const HostWorldReadbackRow>(rows.data(),count));
                    assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                    for(uint8_t id=1;id<=count;++id){
                        const OriginalHostAvatar want{id,startX[id]+sumX[id],startY[id]+sumY[id],
                            200*id,700*id,int32_t(id%4)};
                        assert(captured->humans[id]==want);++gapRows;
                    }
                    const uint64_t capturedAt=now;
                    const auto afterUpdates=world.updates;
                    const auto afterFrames=world.worldFrames;
                    unsigned offers=0;
                    const auto offered=latePublisher.Offer(host,ticket,*captured,capturedAt,
                        [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                                uint32_t revision)noexcept{
                            return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                                revision==42&&world.active==1&&!world.batch;
                        },[&]()noexcept{return capturedAt+1;},
                        [&](const HostReadbackPublication& proposed)noexcept{
                            ++offers;
                            assert(proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                                proposed.views.wireTick==acceptedLateTick+1&&
                                proposed.capturedAtMs==capturedAt&&proposed.nativeScene==scene.originalScene&&
                                proposed.rosterRevision==42);
                            const auto projected=BuildHostReadbackPerspectives(*captured,acceptedLateTick+1);
                            assert(projected&&projected->hostOthers.words==proposed.views.hostOthers.words&&
                                projected->hostOthers.count==proposed.views.hostOthers.count);
                            for(uint8_t self=2;self<=count;++self)
                                assert(projected->guests[self-2].words==proposed.views.guests[self-2].words&&
                                    projected->guests[self-2].count==proposed.views.guests[self-2].count);
                            return round!=1;
                        });
                    assert(offers==1&&bool(offered)==(round!=1));++gapAttempts;
                    if(offered){
                        ++acceptedLateTick;++gapAccepted;
                        assert(latePublisher.AcceptedTick()==acceptedLateTick&&
                            offered->views.wireTick==acceptedLateTick);
                        const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                            scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                        assert(hostSample&&hostSample->tick==acceptedLateTick&&
                            hostSample->receiptMs==capturedAt&&hostSample->self==1&&hostSample->rosterMask==mask);
                        for(uint8_t self=2;self<=count;++self){
                            OriginalGuestLaunchMatchKey key{};
                            key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                            key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                            key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                            const auto& view=offered->views.guests[self-2];
                            const uint64_t receipt=capturedAt+1000u*self;
                            assert(lateGuests[self-2].IngestScoped(key,view.words.data(),view.count,receipt,80));
                        }
                        if(round==2){
                            assert(lastAccepted&&lastAcceptedTick+1==acceptedLateTick&&
                                lastAccepted->originalFrame+2==frame);
                        }
                        lastAccepted=*captured;lastAcceptedAt=capturedAt;lastAcceptedTick=acceptedLateTick;
                    }else{
                        ++gapDeclined;
                        assert(lastAccepted&&latePublisher.AcceptedTick()==lastAcceptedTick&&
                            acceptedLateTick==lastAcceptedTick&&lastAccepted->originalFrame+1==frame);
                        assert(captured->humans[focus]!=lastAccepted->humans[focus]);
                        // No retry, no acceptance and no receipt renewal.
                    }
                    assert(lastAccepted&&world.updates==afterUpdates&&world.worldFrames==afterFrames);
                    for(uint8_t id=2;id<=count;++id){
                        OriginalOtherHumanBody body{};
                        const auto& want=lastAccepted->humans[id];
                        assert(lateHost.Read(id,capturedAt+2,body)&&body.peer==id&&body.tick==lastAcceptedTick&&
                            body.x==want.x&&body.y==want.y&&body.z==want.z&&body.yaw==want.yaw&&body.flags==want.flags);
                        assert(lateHost.Read(id,lastAcceptedAt+350,body)&&
                            !lateHost.Read(id,lastAcceptedAt+351,body));
                        ++gapHostChecks;
                    }
                    for(uint8_t self=2;self<=count;++self){
                        auto& guest=lateGuests[self-2];
                        const uint64_t receipt=lastAcceptedAt+1000u*self;
                        const uint64_t checkedAt=capturedAt+1000u*self+2;
                        assert(guest.Tick()==lastAcceptedTick&&guest.PlayerMask(checkedAt)==mask&&
                            guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81));
                        OriginalHostAvatar observed{};
                        assert(!guest.ReadRemote(self,checkedAt,observed));
                        for(uint8_t id=1;id<=count;++id)if(id!=self){
                            assert(guest.ReadRemote(id,checkedAt,observed)&&observed==lastAccepted->humans[id]);
                            ++gapRemoteRows;
                        }
                        ++gapGuestChecks;
                    }
                }
                ++gapCases;
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==8u*unsigned(count-1)&&
                acceptedLateTick==4u*unsigned(count-1));
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==world.worldFrames&&world.connected[id]==world.worldFrames);


            // Extend the accepted source path to current detached display
            // reconciliation. Warm up on three existing, distinct final
            // silent-roster publications, NOT repeated polls or extra
            // engine updates. Each perspective has its own local identity.
            std::array<GuestMissionBarrier,3> motionMissions{};
            std::array<OriginalGuestHostNpcInbox,3> motionNpcs{};
            std::array<OriginalGuestCanonicalSourceBarrier,3> motionBarriers{};
            std::array<OriginalPuppetCanonicalPoseGate,5> motionGates{};
            std::array<OriginalBotLookPlan,5> motionPlans{};
            std::array<std::array<OriginalBotSlotSource,kOriginalBotPoolSlots>,5> motionPools{};
            std::array<std::array<uint64_t,5>,5> motionIdentities{};
            std::array<CommittedBodyDisplayConsumer,5> motionDisplays{};
            std::array<BodyDisplayState,5> motionPrevious{};
            for(uint8_t self=1;self<=count;++self){
                if(self!=1){
                    auto& guestMission=motionMissions[self-2];
                    assert(guestMission.AcceptPrepare(ticket,self,true)&&
                        guestMission.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch)&&
                        guestMission.AcceptCommit(committed,true));
                }
                auto& pool=motionPools[self];
                pool[7]={uint32_t(211+self),222,333,444,555};
                for(uint8_t i=0;i<3;++i)
                    pool[31-i]={0,0,uint32_t(10+i),uint32_t(20+i),uint32_t(30+i)};
                auto& ids=motionIdentities[self];
                for(uint8_t id=1;id<=count;++id)ids[id]=1000u*(stage+1)+100u*self+id;
                OriginalBotPuppetPlanner planner;
                assert(planner.Bind(ticket.scene_epoch,self,mask,true,true)&&
                    planner.Plan(pool,ids,motionPlans[self])&&
                    motionGates[self].Arm(ticket.scene_epoch,ticket.nonce,self,mask,true,true));
            }
            unsigned motionWarm=0;
            auto displayCurrentFrame=[&](uint8_t self,const CanonicalHumanFrame& sample,
                    const CommittedHostWorldReadback& captured,uint64_t checkedAt,
                    bool warm,uint8_t changed,const OriginalGuestLaunchMatchKey& key,bool stationary=false){
                assert(sample.self==self&&sample.tick==acceptedLateTick&&sample.rosterMask==mask&&
                    sample.sceneEpoch==ticket.scene_epoch);
                const uint64_t lifetime=3000u+100u*stage+self;
                const uint64_t guestScene=400u+4u*stage+self;
                const uint8_t visibleMask=uint8_t(mask&~(1u<<(self-1)));
                const auto& pool=motionPools[self];
                const auto& identities=motionIdentities[self];
                auto& gate=motionGates[self];
                auto& previous=motionPrevious[self];
                bool qualified=true;
                if(self!=1){
                    auto& npcs=motionNpcs[self-2];
                    if(warm&&motionWarm==1){
                        const int32_t n[]={int32_t(ticket.scene_epoch),1,1,9,100,200,300,900,0};
                        assert(npcs.IngestScoped(key,n,9,sample.receiptMs+1,100));
                    }
                    qualified=motionBarriers[self-2].Observe(key,guestScene,
                        lateGuests[self-2],npcs,checkedAt);
                    assert(qualified==(!warm||motionWarm==3));
                    OriginalNpcValue npc{};
                    assert(npcs.Tick()==1&&npcs.Read(9,checkedAt,npc)&&
                        npc==(OriginalNpcValue{9,0,100,200,300,900}));
                }
                if(qualified){
                    PuppetPoseBatch pinned{};
                    if(!previous.visibleMask)
                        assert(gate.Accept(motionPlans[self],pool,identities,sample,checkedAt,pinned));
                    else
                        assert(gate.AcceptContinuing(pool,identities,sample,checkedAt,pinned));
                }
                auto read=[&]{
                    if(self==1)return ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                        gate,pool,identities,true,true,true,checkedAt);
                    return ReadCommittedGuestPuppetValues(motionMissions[self-2],ticket,key,guestScene,
                        motionBarriers[self-2],lateGuests[self-2],motionNpcs[self-2],
                        gate,pool,identities,true,true,checkedAt);
                };
                const auto bodies=read();assert(bool(bodies)==qualified);
                BodyDisplayChange out{};
                assert(motionDisplays[self].Poll(ticket,self,lifetime,bodies,out));
                if(!qualified){
                    assert(warm&&!out.current.visibleMask&&!out.addedMask&&!out.movedMask&&!out.retiredMask);
                    ++displayWarmHidden;return;
                }
                assert(out.current.ticket==ticket&&out.current.self==self&&out.current.visibleMask==visibleMask&&
                    out.current.sourceTick==acceptedLateTick&&out.current.receiptMs==sample.receiptMs&&
                    out.current.localLifetime==lifetime&&!out.current.bodies[self].id);
                uint8_t expectedMoved=0;
                for(uint8_t id=1;id<=count;++id){
                    if(id==self)continue;
                    const auto& body=out.current.bodies[id];const auto& want=captured.humans[id];
                    assert(body.id==id&&body.sceneEpoch==ticket.scene_epoch&&
                        body.humanGeneration==identities[id]&&body.opaqueModel==uint32_t(211+self)&&
                        body.xCm==want.x&&body.yCm==want.y&&body.zCm==want.z&&
                        body.yawCentiDeg==want.yaw&&body.flags==want.flags);
                    if(previous.visibleMask){
                        assert(SameBodyDisplayAssignment(previous.bodies[id],body));
                        if(!SameBodyDisplayPose(previous.bodies[id],body))expectedMoved|=uint8_t(1u<<(id-1));
                    }
                    if(!warm){if(stationary)++aimDisplayRows;else ++displayRows;}
                }
                if(!previous.visibleMask){
                    assert(warm&&out.replaceAll&&out.addedMask==visibleMask&&!out.retiredMask&&!out.movedMask);
                }else{
                    assert(!out.replaceAll&&!out.addedMask&&!out.retiredMask&&out.movedMask==expectedMoved);
                }
                if(warm)++displayWarmVisible;
                else{
                    assert(previous.visibleMask==visibleMask&&out.movedMask==uint8_t(changed&visibleMask));
                    if(stationary){
                        ++aimDisplay;
                        if(!out.movedMask)++aimUnchanged;
                        if(changed&(1u<<(self-1)))++aimSelfSuppressed;
                        for(uint8_t id=1;id<=count;++id)
                            if(out.movedMask&(1u<<(id-1)))++aimMoved;
                    }else{
                        ++displayCurrent;
                        if(!out.movedMask)++displayUnchanged;
                        if(changed&(1u<<(self-1)))++displaySelfSuppressed;
                        for(uint8_t id=1;id<=count;++id)
                            if(out.movedMask&(1u<<(id-1)))++displayMovedBits;
                    }
                    // Same accepted tick, same read clock and no new
                    // source confirmation or appearance assignment.
                    const auto repeated=read();
                    BodyDisplayChange quiet{};
                    assert(repeated&&motionDisplays[self].Poll(ticket,self,lifetime,repeated,quiet)&&
                        !quiet.replaceAll&&!quiet.addedMask&&!quiet.retiredMask&&!quiet.movedMask&&
                        quiet.current.sourceTick==out.current.sourceTick&&
                        quiet.current.receiptMs==out.current.receiptMs&&quiet.current.visibleMask==visibleMask);
                    for(uint8_t id=1;id<=count;++id)if(id!=self)
                        assert(SameBodyDisplayAssignment(quiet.current.bodies[id],out.current.bodies[id])&&
                            SameBodyDisplayPose(quiet.current.bodies[id],out.current.bodies[id]));
                    if(stationary)++aimRepeated;else ++displayRepeated;
                }
                previous=out.current;
            };
            // Expired control is not a roster departure. Keep the same
            // committed scheduler, publisher, and independent source
            // readers; publish full stationary bodies even when no
            // remote pad report is fresh. Resume only from valid ingress.
            for(uint8_t focus=2;focus<=count;++focus){
                const uint8_t focusBit=uint8_t(1u<<(focus-1));
                const auto startConnected=world.connected;
                const auto startUpdates=world.updates;
                uint64_t seededAt=0;
                std::optional<CommittedHostWorldReadback> previous;
                for(unsigned round=0;round<5;++round){
                    advance();
                    if(round==1)now=seededAt+12;
                    if(round==2)assert(now==seededAt+13);
                    if(round==0||round>=3){
                        const bool partial=round==3;
                        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                        const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                            42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                            int32_t(ticket.scene_epoch),partial?1:int32_t(count-1)};
                        size_t at=0;for(auto word:prefix)words[at++]=word;
                        for(uint8_t id=2;id<=count;++id){
                            if(partial&&id!=focus)continue;
                            auto& e=expected[id];
                            e={id,++sequence,ticket.scene_epoch,
                                int16_t(partial?0:(round==4?-95*id:110*id)),
                                int16_t(partial?0:(round==4?145*id:-85*id)),
                                int16_t(round==4?-1200*id:1200*id),
                                uint8_t(partial?0:(round==4?2:3)),
                                int16_t(partial?0:(round==4?-450*id:650*id)),
                                int16_t(partial?0:(round==4?550*id:-350*id))};
                            const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                                e.flags,e.lookX,e.lookY,round==0?12:250};
                            for(auto word:row)words[at++]=word;
                        }
                        ++now;const auto time=Clock::time_point{milliseconds(now)};
                        assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                            (partial?1u:unsigned(count-1)));
                        if(!round)seededAt=now;
                    }
                    const uint8_t fresh=round==2?0:(round==3?focusBit:remote);
                    const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                        stage+1,frame,true,true,Clock::time_point{milliseconds(now)});
                    assert(batch&&batch->ticket==ticket&&batch->originalFrame==frame&&
                        batch->lifecycleGeneration==stage+1&&batch->reservedPeerMask==remote&&
                        batch->freshPeerMask==fresh);
                    for(uint8_t id=2;id<=4;++id){
                        const auto& pad=batch->ports[id-2];
                        if(fresh&(1u<<(id-1))){
                            const auto& e=expected[id];
                            assert(pad.connected&&pad.port==id-1&&pad.epoch==ticket.scene_epoch&&
                                pad.sequence==e.sequence&&pad.lx==ExpandOriginalPadAxis(e.x)&&
                                pad.ly==ExpandOriginalPadAxis(e.y)&&pad.rx==e.lookX&&pad.ry==e.lookY&&
                                pad.yawCentiDegrees==e.yaw&&!pad.buttons&&
                                pad.analog[0]==(e.flags&2?255:0)&&pad.analog[7]==(e.flags&1?255:0));
                            for(unsigned i=1;i<7;++i)assert(!pad.analog[i]);
                            ++silentConnected;
                        }else{
                            assert(!pad.connected&&!pad.port&&!pad.epoch&&!pad.sequence&&!pad.lx&&!pad.ly&&
                                !pad.rx&&!pad.ry&&!pad.yawCentiDegrees&&!pad.buttons);
                            for(auto value:pad.analog)assert(!value);
                            if(id<=count)++silentAbsent;
                        }
                    }
                    if(round==2)++silentAllAbsent;
                    if(round==3){
                        const auto& pad=batch->ports[focus-2];
                        assert(pad.connected&&!pad.lx&&!pad.ly&&!pad.rx&&!pad.ry&&
                            !pad.analog[0]&&!pad.analog[7]);
                        ++silentPartial;
                    }
                    const auto x=world.x,y=world.y;
                    const auto updates=world.updates,connected=world.connected;
                    assert(world.active==1&&!world.batch);
                    world.visits=0;world.batch=&*batch;++world.worldFrames;
                    const auto updated=scheduler.TickHumans(io,frame);
                    world.batch=nullptr;
                    assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                        world.visits==unsigned(count-1)&&world.x[1]==91&&world.y[1]==-73);
                    for(uint8_t id=2;id<=count;++id){
                        const bool live=(fresh&(1u<<(id-1)))!=0;
                        assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                            world.connected[id]==connected[id]+(live?1u:0u)&&
                            world.x[id]==x[id]+(live?ExpandOriginalPadAxis(expected[id].x):0)&&
                            world.y[id]==y[id]+(live?ExpandOriginalPadAxis(expected[id].y):0));
                        ++silentVisits;
                    }
                    ++silentFrames;
                    std::array<HostWorldReadbackRow,4> rows{};
                    for(uint8_t id=1;id<=count;++id)
                        rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                            {id,world.x[id],world.y[id],200*id,700*id,int32_t(id%4)}};
                    const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                        scene.originalScene,frame,42,updated,true,lateGenerations,
                        std::span<const HostWorldReadbackRow>(rows.data(),count));
                    assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                    for(uint8_t id=1;id<=count;++id){
                        const OriginalHostAvatar want{id,world.x[id],world.y[id],200*id,700*id,int32_t(id%4)};
                        assert(captured->humans[id]==want);
                        if(round==2||round==3)assert(previous&&previous->humans[id]==want);
                        ++silentRows;
                    }
                    const uint64_t capturedAt=now;
                    unsigned offers=0;
                    const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                        [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                                uint32_t revision)noexcept{
                            return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                                revision==42&&world.active==1&&!world.batch;
                        },[&]()noexcept{return capturedAt+1;},
                        [&](const HostReadbackPublication& proposed)noexcept{
                            ++offers;
                            return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                                proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt;
                        });
                    assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                    ++acceptedLateTick;
                    const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                        scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                    assert(hostSample&&hostSample->tick==acceptedLateTick&&hostSample->receiptMs==capturedAt&&
                        hostSample->self==1&&hostSample->rosterMask==mask);
                    for(uint8_t id=1;id<=count;++id){
                        const auto& row=hostSample->humans[id];const auto& want=captured->humans[id];
                        assert(row.id==id&&row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);++silentHostRows;
                    }
                    const bool warm=focus==count&&round>=2;
                    if(warm){
                        ++motionWarm;++displayWarmFrames;
                        displayCurrentFrame(1,*hostSample,*captured,capturedAt+2,true,0,{});
                    }
                    for(uint8_t self=2;self<=count;++self){
                        OriginalGuestLaunchMatchKey key{};
                        key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                        key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                        key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                        const auto& view=accepted->views.guests[self-2];
                        auto& guest=lateGuests[self-2];
                        const uint64_t receipt=capturedAt+1000u*self;
                        const auto guestSample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                            ticket,key,true,guest,
                            std::span<const int32_t>(view.words.data(),view.count),receipt,80,
                            [&]()noexcept{return receipt+2;});
                        assert(view.count==4u+6u*unsigned(count)&&guestSample&&
                            guestSample->receiptMs==receipt&&guestSample->tick==acceptedLateTick);
                        assert(guest.Tick()==acceptedLateTick&&guest.PlayerMask(receipt+2)==mask&&
                            guest.MatchesSourceScope(key)&&guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81));
                        OriginalHostAvatar observed{};
                        assert(!guest.ReadRemote(self,receipt+2,observed));
                        for(uint8_t id=1;id<=count;++id)if(id!=self){
                            assert(guest.ReadRemote(id,receipt+2,observed)&&observed==captured->humans[id]);
                            ++silentRemoteRows;
                        }
                        if(warm)displayCurrentFrame(self,*guestSample,*captured,receipt+2,true,0,key);
                        ++silentGuestViews;
                    }
                    previous=*captured;
                }
                for(uint8_t id=2;id<=count;++id)
                    assert(world.updates[id]==startUpdates[id]+5&&
                        world.connected[id]==startConnected[id]+3u+(id==focus?1u:0u));
                ++silentCases;
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==13u*unsigned(count-1)&&
                acceptedLateTick==9u*unsigned(count-1));
            for(uint8_t id=2;id<=count;++id)assert(world.updates[id]==world.worldFrames);

            // Independent P1 world motion is not an extra-human pad.
            // Supply synthetic post-world P1 coordinates before the
            // serial remote updates. Restoring P1 must preserve them;
            // publish that exact full roster, never the old P1 position.
            std::array<int32_t,5> localZ{},localYaw{},localFlags{};
            for(uint8_t id=1;id<=count;++id){
                localZ[id]=200*id;localYaw[id]=700*id;localFlags[id]=id%4;
            }
            for(uint8_t focus=2;focus<=count;++focus){
                std::optional<CommittedHostWorldReadback> previous;
                for(unsigned round=0;round<4;++round){
                    advance();
                    if(round==0||round==2){
                        const bool active=round==2;
                        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                        const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                            42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                            int32_t(ticket.scene_epoch),active?1:int32_t(count-1)};
                        size_t at=0;for(auto word:prefix)words[at++]=word;
                        for(uint8_t id=2;id<=count;++id){
                            if(active&&id!=focus)continue;
                            auto& e=expected[id];
                            e={id,++sequence,ticket.scene_epoch,
                                int16_t(active?135*id:0),int16_t(active?-115*id:0),
                                int16_t(active?-1700*id:1100*id),uint8_t(active?2:0),
                                int16_t(active?350*id:0),int16_t(active?-450*id:0)};
                            const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                                e.flags,e.lookX,e.lookY,250};
                            for(auto word:row)words[at++]=word;
                        }
                        ++now;const auto time=Clock::time_point{milliseconds(now)};
                        assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                            (active?1u:unsigned(count-1)));
                    }
                    const auto beforeX=world.x,beforeY=world.y;
                    // This is independently authored fixture world
                    // motion, not inferred from a remote control report.
                    const int32_t dx=round==1?13*focus:(round==2?-27*focus:0);
                    const int32_t dy=round==1?-17*focus:(round==2?11*focus:0);
                    world.x[1]+=dx;world.y[1]+=dy;
                    if(round==1){localZ[1]+=3;localYaw[1]=3100;localFlags[1]=2;}
                    if(round==2){localZ[1]-=2;localYaw[1]=-2400;localFlags[1]=1;}
                    // Synthetic independently sampled remote orientation
                    // differs from the pad yaw and is not a pad command.
                    if(round==2){localYaw[focus]=2300*focus;localFlags[focus]=1;}
                    if(round==3){localYaw[focus]=-2100*focus;localFlags[focus]=3;}
                    const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                        stage+1,frame,true,true,Clock::time_point{milliseconds(now)});
                    assert(batch);check(*batch,expected,frame);
                    const auto updates=world.updates,connected=world.connected;
                    assert(world.active==1&&!world.batch);
                    world.visits=0;world.batch=&*batch;++world.worldFrames;
                    const auto updated=scheduler.TickHumans(io,frame);
                    world.batch=nullptr;
                    assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                        world.visits==unsigned(count-1)&&world.x[1]==beforeX[1]+dx&&
                        world.y[1]==beforeY[1]+dy&&!world.updates[1]&&!world.connected[1]);
                    for(uint8_t id=2;id<=count;++id){
                        assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                            world.connected[id]==connected[id]+1&&
                            world.x[id]==beforeX[id]+ExpandOriginalPadAxis(expected[id].x)&&
                            world.y[id]==beforeY[id]+ExpandOriginalPadAxis(expected[id].y));
                        ++localVisits;
                    }
                    ++localFrames;
                    std::array<HostWorldReadbackRow,4> rows{};
                    for(uint8_t id=1;id<=count;++id)
                        rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                            {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                    const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                        scene.originalScene,frame,42,updated,true,lateGenerations,
                        std::span<const HostWorldReadbackRow>(rows.data(),count));
                    assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                    for(uint8_t id=1;id<=count;++id){
                        const OriginalHostAvatar want{id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]};
                        assert(captured->humans[id]==want);++localRows;
                        if(round){
                            assert(previous);
                            const bool changed=(id==1&&(round==1||round==2))||
                                (id==focus&&round>=2);
                            assert((previous->humans[id]!=want)==changed);
                        }
                    }
                    if(round==1)++localOnly;
                    if(round==2)++localConcurrent;
                    if(round==3)++remoteOnly;
                    const uint64_t capturedAt=now;
                    unsigned offers=0;
                    const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                        [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                                uint32_t revision)noexcept{
                            return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                                revision==42&&world.active==1&&!world.batch;
                        },[&]()noexcept{return capturedAt+1;},
                        [&](const HostReadbackPublication& proposed)noexcept{
                            ++offers;
                            return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                                proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                                proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                        });
                    assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                    ++acceptedLateTick;
                    const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                        scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                    assert(hostSample&&hostSample->tick==acceptedLateTick&&hostSample->receiptMs==capturedAt&&
                        hostSample->self==1&&hostSample->rosterMask==mask);
                    OriginalOtherHumanBody omitted{};
                    assert(!lateHost.Read(1,capturedAt+2,omitted));
                    for(uint8_t id=1;id<=count;++id){
                        const auto& row=hostSample->humans[id];const auto& want=captured->humans[id];
                        assert(row.id==id&&row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);++localHostRows;
                    }
                    assert(motionWarm==3);
                    const uint8_t changed=uint8_t((round==1||round==2?1u:0u)|
                        (round>=2?(1u<<(focus-1)):0u));
                    displayCurrentFrame(1,*hostSample,*captured,capturedAt+2,false,changed,{});
                    for(uint8_t self=2;self<=count;++self){
                        OriginalGuestLaunchMatchKey key{};
                        key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                        key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                        key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                        const auto& view=accepted->views.guests[self-2];
                        auto& guest=lateGuests[self-2];
                        const uint64_t receipt=capturedAt+1000u*self;
                        const auto guestSample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                            ticket,key,true,guest,
                            std::span<const int32_t>(view.words.data(),view.count),receipt,80,
                            [&]()noexcept{return receipt+2;});
                        assert(view.count==4u+6u*unsigned(count)&&guestSample&&
                            guestSample->receiptMs==receipt&&guestSample->tick==acceptedLateTick);
                        assert(guest.Tick()==acceptedLateTick&&guest.PlayerMask(receipt+2)==mask&&
                            guest.MatchesSourceScope(key)&&guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81));
                        OriginalHostAvatar observed{};
                        assert(!guest.ReadRemote(self,receipt+2,observed));
                        for(uint8_t id=1;id<=count;++id)if(id!=self){
                            assert(guest.ReadRemote(id,receipt+2,observed)&&observed==captured->humans[id]);
                            ++localRemoteRows;
                        }
                        displayCurrentFrame(self,*guestSample,*captured,receipt+2,false,changed,key);
                        ++localGuestViews;
                    }
                    previous=*captured;
                }
                ++localCases;
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==17u*unsigned(count-1)&&
                acceptedLateTick==13u*unsigned(count-1));
            for(uint8_t id=2;id<=count;++id)assert(world.updates[id]==world.worldFrames);

            // A distinct ordinary stationary-look/action phase: use fresh
            // valid reports, but never translate any human. Source facing
            // and flags are sampled independently of controller metadata.
            // Retain the same scheduler, sink, inboxes and display identities.
            for(uint8_t focus=2;focus<=count;++focus){
                const uint8_t focusBit=uint8_t(1u<<(focus-1));
                for(unsigned round=0;round<4;++round){
                    advance();
                    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                    const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                        42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                        int32_t(ticket.scene_epoch),round?1:int32_t(count-1)};
                    size_t at=0;for(auto word:prefix)words[at++]=word;
                    for(uint8_t id=2;id<=count;++id){
                        if(round&&id!=focus)continue;
                        auto& e=expected[id];
                        e={id,++sequence,ticket.scene_epoch,0,0,
                            int16_t(round?-1100*id:900*id),uint8_t(round==2?2:0),
                            int16_t(round==1?600*id:0),int16_t(round==1?-350*id:0)};
                        const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                            e.flags,e.lookX,e.lookY,250};
                        for(auto word:row)words[at++]=word;
                        ++aimReports;
                    }
                    ++now;const auto time=Clock::time_point{milliseconds(now)};
                    assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                        (round?1u:unsigned(count-1)));
                    const auto beforeX=world.x,beforeY=world.y;
                    const auto beforeYaw=localYaw,beforeFlags=localFlags;
                    const auto beforeZ=localZ;
                    uint8_t changed=0;
                    if(!round){
                        for(uint8_t id=1;id<=count;++id)localFlags[id]=0;
                        changed=focus==2?mask:0;
                    }else if(round==1){
                        localYaw[focus]=1500*focus;changed=focusBit;
                    }else if(round==2){
                        localYaw[1]=1000*focus;localFlags[focus]=2;
                        changed=uint8_t(1u|focusBit);
                    }else{
                        localFlags[focus]=0;changed=focusBit;
                    }
                    const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                        stage+1,frame,true,true,time);
                    assert(batch);check(*batch,expected,frame);
                    for(uint8_t id=2;id<=count;++id){
                        const auto& pad=batch->ports[id-2];
                        assert(pad.connected&&!pad.lx&&!pad.ly);
                        if(id!=focus||!round||round==3){
                            assert(!pad.rx&&!pad.ry&&!pad.analog[0]&&!pad.analog[7]);
                        }else if(round==1){
                            assert(pad.rx==600*id&&pad.ry==-350*id&&!pad.analog[0]&&!pad.analog[7]);
                        }else{
                            assert(!pad.rx&&!pad.ry&&pad.analog[0]==255&&!pad.analog[7]);
                        }
                    }
                    const auto updates=world.updates,connected=world.connected;
                    assert(world.active==1&&!world.batch);
                    world.visits=0;world.batch=&*batch;++world.worldFrames;
                    const auto updated=scheduler.TickHumans(io,frame);
                    world.batch=nullptr;
                    assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                        world.visits==unsigned(count-1)&&world.x==beforeX&&world.y==beforeY&&
                        !world.updates[1]&&!world.connected[1]&&localZ==beforeZ);
                    for(uint8_t id=2;id<=count;++id){
                        assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                            world.connected[id]==connected[id]+1);
                        ++aimVisits;
                    }
                    ++aimFrames;
                    std::array<HostWorldReadbackRow,4> rows{};
                    for(uint8_t id=1;id<=count;++id)
                        rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                            {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                    const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                        scene.originalScene,frame,42,updated,true,lateGenerations,
                        std::span<const HostWorldReadbackRow>(rows.data(),count));
                    assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                    for(uint8_t id=1;id<=count;++id){
                        const OriginalHostAvatar before{id,beforeX[id],beforeY[id],beforeZ[id],
                            beforeYaw[id],beforeFlags[id]};
                        const OriginalHostAvatar want{id,beforeX[id],beforeY[id],beforeZ[id],
                            localYaw[id],localFlags[id]};
                        assert(captured->humans[id]==want&&
                            (before!=want)==bool(changed&(1u<<(id-1))));
                        ++aimRows;
                    }
                    const uint64_t capturedAt=now;
                    unsigned offers=0;
                    const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                        [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                                uint32_t revision)noexcept{
                            return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                                revision==42&&world.active==1&&!world.batch;
                        },[&]()noexcept{return capturedAt+1;},
                        [&](const HostReadbackPublication& proposed)noexcept{
                            ++offers;
                            return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                                proposed.views.wireTick==acceptedLateTick+1&&
                                proposed.capturedAtMs==capturedAt&&proposed.nativeScene==scene.originalScene&&
                                proposed.rosterRevision==42;
                        });
                    assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                    ++acceptedLateTick;
                    const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                        scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                    assert(hostSample&&hostSample->receiptMs==capturedAt&&hostSample->tick==acceptedLateTick);
                    OriginalOtherHumanBody omitted{};
                    assert(!lateHost.Read(1,capturedAt+2,omitted));
                    for(uint8_t id=1;id<=count;++id){
                        const auto& row=hostSample->humans[id];const auto& want=captured->humans[id];
                        assert(row.id==id&&row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                    }
                    displayCurrentFrame(1,*hostSample,*captured,capturedAt+2,false,changed,{},true);
                    for(uint8_t self=2;self<=count;++self){
                        OriginalGuestLaunchMatchKey key{};
                        key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                        key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                        key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                        const auto& view=accepted->views.guests[self-2];
                        auto& guest=lateGuests[self-2];
                        const uint64_t receipt=capturedAt+1000u*self;
                        const auto sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                            ticket,key,true,guest,
                            std::span<const int32_t>(view.words.data(),view.count),receipt,80,
                            [&]()noexcept{return receipt+2;});
                        assert(view.count==4u+6u*unsigned(count)&&sample&&
                            sample->receiptMs==receipt&&sample->tick==acceptedLateTick&&
                            guest.Tick()==acceptedLateTick&&guest.PlayerMask(receipt+2)==mask&&
                            guest.MatchesSourceScope(key)&&guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81));
                        OriginalHostAvatar observed{};
                        assert(!guest.ReadRemote(self,receipt+2,observed));
                        for(uint8_t id=1;id<=count;++id)if(id!=self)
                            assert(guest.ReadRemote(id,receipt+2,observed)&&observed==captured->humans[id]);
                        displayCurrentFrame(self,*sample,*captured,receipt+2,false,changed,key,true);
                    }
                }
                ++aimCases;
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==21u*unsigned(count-1)&&
                acceptedLateTick==17u*unsigned(count-1));
            for(uint8_t id=2;id<=count;++id)assert(world.updates[id]==world.worldFrames);

            // A transient, valid world movement can be missed by the
            // bounded publication sink. A return to the previous absolute
            // pose is NOT another remote movement hint. Verify this with
            // already qualified host/guest displays, without advancing
            // their sources or accepting the declined tick.
            for(uint8_t focus=2;focus<=count;++focus){
                const uint8_t focusBit=uint8_t(1u<<(focus-1));
                const auto baseX=world.x,baseY=world.y,baseZ=localZ;
                const auto baseYaw=localYaw,baseFlags=localFlags;
                std::array<OriginalHostAvatar,5> baseline{};
                for(uint8_t id=1;id<=count;++id)
                    baseline[id]={id,baseX[id],baseY[id],baseZ[id],baseYaw[id],baseFlags[id]};
                for(unsigned round=0;round<3;++round){
                    advance();
                    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                    const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                        42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                        int32_t(ticket.scene_epoch),int32_t(count-1)};
                    size_t at=0;for(auto word:prefix)words[at++]=word;
                    const int16_t dx=int16_t((round==0?100:(round==1?-100:70))*focus);
                    const int16_t dy=int16_t((round==0?-80:(round==1?80:50))*focus);
                    for(uint8_t id=2;id<=count;++id){
                        auto& e=expected[id];
                        e={id,++sequence,ticket.scene_epoch,
                            int16_t(id==focus?dx:0),int16_t(id==focus?dy:0),
                            int16_t(900*id),uint8_t(id==focus&&round==0?1:0),0,0};
                        const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                            e.flags,e.lookX,e.lookY,250};
                        for(auto word:row)words[at++]=word;
                    }
                    ++now;const auto time=Clock::time_point{milliseconds(now)};
                    assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                        unsigned(count-1));
                    const auto beforeX=world.x,beforeY=world.y;
                    if(!round){
                        world.x[1]+=19*focus;world.y[1]-=11*focus;
                        localYaw[focus]=baseYaw[focus]==-2100*focus?1300*focus:-2100*focus;
                        localFlags[focus]=baseFlags[focus]^1;
                    }else if(round==1){
                        world.x[1]=baseX[1];world.y[1]=baseY[1];
                        localYaw=baseYaw;localFlags=baseFlags;
                    }
                    const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                        stage+1,frame,true,true,time);
                    assert(batch);check(*batch,expected,frame);
                    const auto updates=world.updates,connected=world.connected;
                    assert(world.active==1&&!world.batch);
                    world.visits=0;world.batch=&*batch;++world.worldFrames;
                    const auto updated=scheduler.TickHumans(io,frame);
                    world.batch=nullptr;
                    assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                        world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]);
                    for(uint8_t id=2;id<=count;++id){
                        assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                            world.connected[id]==connected[id]+1&&
                            world.x[id]==beforeX[id]+ExpandOriginalPadAxis(expected[id].x)&&
                            world.y[id]==beforeY[id]+ExpandOriginalPadAxis(expected[id].y));
                        ++excursionVisits;
                    }
                    ++excursionFrames;
                    std::array<HostWorldReadbackRow,4> rows{};
                    for(uint8_t id=1;id<=count;++id)
                        rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                            {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                    const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                        scene.originalScene,frame,42,updated,true,lateGenerations,
                        std::span<const HostWorldReadbackRow>(rows.data(),count));
                    assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                    for(uint8_t id=1;id<=count;++id){
                        const auto& value=captured->humans[id];
                        const OriginalHostAvatar want{id,world.x[id],world.y[id],
                            localZ[id],localYaw[id],localFlags[id]};
                        assert(value==want&&value.z==baseZ[id]);
                        const bool changed=(!round&&(id==1||id==focus))||(round==2&&id==focus);
                        assert((value!=baseline[id])==changed);
                        ++excursionRows;
                    }
                    if(round==1)assert(world.x==baseX&&world.y==baseY&&localYaw==baseYaw&&
                        localFlags==baseFlags);
                    const uint64_t capturedAt=now;
                    const uint32_t oldTick=acceptedLateTick;
                    unsigned offers=0;
                    const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                        [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                                uint32_t revision)noexcept{
                            return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                                revision==42&&world.active==1&&!world.batch;
                        },[&]()noexcept{return capturedAt+1;},
                        [&](const HostReadbackPublication& proposed)noexcept{
                            ++offers;
                            assert(proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                                proposed.views.wireTick==oldTick+1&&proposed.capturedAtMs==capturedAt&&
                                proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42);
                            return round!=0;
                        });
                    assert(bool(accepted)==(round!=0)&&offers==1);
                    if(accepted){++acceptedLateTick;++excursionAccepted;}
                    else ++excursionDeclined;
                    assert(latePublisher.AcceptedTick()==acceptedLateTick);
                    const uint8_t changedMask=round==2?focusBit:0;
                    for(uint8_t self=1;self<=count;++self){
                        const auto old=motionPrevious[self];
                        const uint8_t visibleMask=uint8_t(mask&~(1u<<(self-1)));
                        const uint64_t lifetime=3000u+100u*stage+self;
                        const uint64_t receipt=capturedAt+(self==1?0u:1000u*self);
                        const uint64_t checkedAt=receipt+2;
                        const uint64_t guestScene=400u+4u*stage+self;
                        assert(old.ticket==ticket&&old.self==self&&old.visibleMask==visibleMask&&
                            old.localLifetime==lifetime&&old.sourceTick==oldTick);
                        const uint64_t expectedReceipt=accepted?receipt:old.receiptMs;
                        const auto& visibleRows=accepted?captured->humans:baseline;
                        auto& gate=motionGates[self];
                        const auto& pool=motionPools[self];
                        const auto& identities=motionIdentities[self];
                        OriginalGuestLaunchMatchKey key{};
                        std::optional<CanonicalHumanFrame> sample;
                        if(self==1){
                            if(accepted)sample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                                scene.originalScene,frame,42,true,acceptedLateTick,lateHost,
                                receipt,checkedAt);
                            OriginalOtherHumanBody omitted{};
                            assert(!lateHost.Read(1,checkedAt,omitted));
                            for(uint8_t id=2;id<=count;++id){
                                OriginalOtherHumanBody row{};
                                const auto& want=visibleRows[id];
                                assert(lateHost.Read(id,checkedAt,row)&&row.tick==acceptedLateTick&&
                                    row.x==want.x&&row.y==want.y&&row.z==want.z&&
                                    row.yaw==want.yaw&&row.flags==want.flags);
                            }
                        }else{
                            key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                            key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                            key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                            auto& guest=lateGuests[self-2];
                            auto& barrier=motionBarriers[self-2];
                            auto& npcs=motionNpcs[self-2];
                            if(accepted){
                                const auto& view=accepted->views.guests[self-2];
                                sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                                    ticket,key,true,guest,
                                    std::span<const int32_t>(view.words.data(),view.count),receipt,80,
                                    [&]()noexcept{return checkedAt;});
                                assert(sample&&barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                            }
                            assert(barrier.MatchesForApplication(key,guestScene,guest,npcs,checkedAt)&&
                                guest.Tick()==acceptedLateTick&&guest.PlayerMask(checkedAt)==mask&&
                                guest.Fresh(expectedReceipt+80)&&!guest.Fresh(expectedReceipt+81));
                            OriginalHostAvatar observed{};
                            assert(!guest.ReadRemote(self,checkedAt,observed));
                            for(uint8_t id=1;id<=count;++id)if(id!=self)
                                assert(guest.ReadRemote(id,checkedAt,observed)&&observed==visibleRows[id]);
                        }
                        assert(bool(sample)==bool(accepted));
                        if(sample){
                            assert(sample->tick==acceptedLateTick&&sample->receiptMs==receipt&&
                                sample->self==self&&sample->rosterMask==mask);
                            for(uint8_t id=1;id<=count;++id){
                                const auto& row=sample->humans[id];const auto& want=visibleRows[id];
                                assert(row.id==id&&row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                    row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            }
                            PuppetPoseBatch pinned{};
                            assert(gate.AcceptContinuing(pool,identities,*sample,checkedAt,pinned));
                        }
                        // On decline this is only a current read of the
                        // previously accepted source. No pose acceptance,
                        // quorum observation or synthetic receipt renewal.
                        const auto bodies=self==1?
                            ReadCommittedHostPuppetValues(host,ticket,42,lateHost,gate,pool,identities,
                                true,true,true,checkedAt):
                            ReadCommittedGuestPuppetValues(motionMissions[self-2],ticket,key,guestScene,
                                motionBarriers[self-2],lateGuests[self-2],motionNpcs[self-2],
                                gate,pool,identities,true,true,checkedAt);
                        BodyDisplayChange out{};
                        assert(bodies&&motionDisplays[self].Poll(ticket,self,lifetime,bodies,out)&&
                            out.current.ticket==ticket&&out.current.self==self&&
                            out.current.visibleMask==visibleMask&&out.current.sourceTick==acceptedLateTick&&
                            out.current.receiptMs==expectedReceipt&&out.current.localLifetime==lifetime&&
                            !out.current.bodies[self].id&&!out.replaceAll&&!out.addedMask&&
                            !out.retiredMask&&out.movedMask==uint8_t(changedMask&visibleMask));
                        for(uint8_t id=1;id<=count;++id)if(id!=self){
                            const auto& row=out.current.bodies[id];const auto& want=visibleRows[id];
                            assert(SameBodyDisplayAssignment(old.bodies[id],row)&&
                                row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            assert((!SameBodyDisplayPose(old.bodies[id],row))==
                                bool(changedMask&(1u<<(id-1))));
                            if(out.movedMask&(1u<<(id-1)))++excursionMoved;
                            ++excursionDisplayRows;
                        }
                        if(!round)++excursionHeld;
                        else if(round==1)++excursionReturned;
                        else{
                            ++excursionCurrent;
                            if(self==focus)++excursionSelfSuppressed;
                        }
                        motionPrevious[self]=out.current;
                    }
                }
                ++excursionCases;
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==24u*unsigned(count-1)&&
                acceptedLateTick==19u*unsigned(count-1));
            for(uint8_t id=2;id<=count;++id)assert(world.updates[id]==world.worldFrames);

            // The previous phase omitted a publication for everyone.
            // Here BOTH valid frames are published. Only one guest
            // misses the first delivery, then receives the exact return
            // pose. Its display must remain quiet even while the host
            // and the other guests observe both genuine pose changes.
            // Refresh the independent NPC source once, with no new
            // human sample, so its original budget remains sufficient.
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                auto& guest=lateGuests[self-2];
                auto& npcs=motionNpcs[self-2];
                auto& barrier=motionBarriers[self-2];
                const auto old=motionPrevious[self];
                const uint64_t stamp=now+1000u*self+3;
                const uint64_t guestScene=400u+4u*stage+self;
                const int32_t n[]={int32_t(ticket.scene_epoch),2,1,9,100,200,300,900,0};
                assert(npcs.IngestScoped(key,n,9,stamp,100)&&
                    barrier.Observe(key,guestScene,guest,npcs,stamp));
                OriginalNpcValue npc{};
                assert(npcs.Tick()==2&&npcs.Read(9,stamp,npc)&&
                    npc==(OriginalNpcValue{9,0,100,200,300,900})&&
                    guest.Tick()==old.sourceTick&&guest.Fresh(old.receiptMs+80)&&
                    !guest.Fresh(old.receiptMs+81));
                const auto bodies=ReadCommittedGuestPuppetValues(motionMissions[self-2],ticket,
                    key,guestScene,barrier,guest,npcs,motionGates[self],motionPools[self],
                    motionIdentities[self],true,true,stamp);
                BodyDisplayChange quiet{};
                assert(bodies&&motionDisplays[self].Poll(ticket,self,old.localLifetime,bodies,quiet)&&
                    !quiet.replaceAll&&!quiet.addedMask&&!quiet.retiredMask&&!quiet.movedMask&&
                    quiet.current.sourceTick==old.sourceTick&&quiet.current.receiptMs==old.receiptMs&&
                    quiet.current.visibleMask==old.visibleMask);
                motionPrevious[self]=quiet.current;
                ++recipientNpcRefresh;
            }
            for(uint8_t focus=2;focus<=count;++focus){
                const uint8_t focusBit=uint8_t(1u<<(focus-1));
                const auto baseX=world.x,baseY=world.y,baseZ=localZ;
                const auto baseYaw=localYaw,baseFlags=localFlags;
                std::array<OriginalHostAvatar,5> baseline{};
                for(uint8_t id=1;id<=count;++id)
                    baseline[id]={id,baseX[id],baseY[id],baseZ[id],baseYaw[id],baseFlags[id]};
                const uint32_t baselineTick=acceptedLateTick;
                for(unsigned round=0;round<2;++round){
                    advance();
                    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                    const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                        42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                        int32_t(ticket.scene_epoch),int32_t(count-1)};
                    size_t at=0;for(auto word:prefix)words[at++]=word;
                    const int16_t dx=int16_t((round?-95:95)*focus);
                    const int16_t dy=int16_t((round?65:-65)*focus);
                    for(uint8_t id=2;id<=count;++id){
                        auto& e=expected[id];
                        e={id,++sequence,ticket.scene_epoch,
                            int16_t(id==focus?dx:0),int16_t(id==focus?dy:0),
                            int16_t(700*id),uint8_t(id==focus&&!round?1:0),0,0};
                        const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                            e.flags,e.lookX,e.lookY,250};
                        for(auto word:row)words[at++]=word;
                    }
                    ++now;const auto time=Clock::time_point{milliseconds(now)};
                    assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                        unsigned(count-1));
                    const auto beforeX=world.x,beforeY=world.y;
                    if(!round){
                        world.x[1]+=23*focus;world.y[1]-=17*focus;
                        localYaw[focus]=baseYaw[focus]==-1700*focus?1500*focus:-1700*focus;
                        localFlags[focus]=baseFlags[focus]^1;
                    }else{
                        world.x[1]=baseX[1];world.y[1]=baseY[1];
                        localYaw=baseYaw;localFlags=baseFlags;
                    }
                    const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                        stage+1,frame,true,true,time);
                    assert(batch);check(*batch,expected,frame);
                    const auto updates=world.updates,connected=world.connected;
                    assert(world.active==1&&!world.batch);
                    world.visits=0;world.batch=&*batch;++world.worldFrames;
                    const auto updated=scheduler.TickHumans(io,frame);
                    world.batch=nullptr;
                    assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                        world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]);
                    for(uint8_t id=2;id<=count;++id){
                        assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                            world.connected[id]==connected[id]+1&&
                            world.x[id]==beforeX[id]+ExpandOriginalPadAxis(expected[id].x)&&
                            world.y[id]==beforeY[id]+ExpandOriginalPadAxis(expected[id].y));
                        ++recipientVisits;
                    }
                    ++recipientFrames;
                    std::array<HostWorldReadbackRow,4> rows{};
                    for(uint8_t id=1;id<=count;++id)
                        rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                            {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                    const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                        scene.originalScene,frame,42,updated,true,lateGenerations,
                        std::span<const HostWorldReadbackRow>(rows.data(),count));
                    assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                    for(uint8_t id=1;id<=count;++id){
                        const auto& value=captured->humans[id];
                        const OriginalHostAvatar want{id,world.x[id],world.y[id],
                            localZ[id],localYaw[id],localFlags[id]};
                        assert(value==want&&value.z==baseZ[id]&&
                            (value!=baseline[id])==(!round&&(id==1||id==focus)));
                        ++recipientRows;
                    }
                    if(round)assert(world.x==baseX&&world.y==baseY&&localYaw==baseYaw&&
                        localFlags==baseFlags);
                    const uint64_t capturedAt=now;
                    unsigned offers=0;
                    const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                        [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                                uint32_t revision)noexcept{
                            return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                                revision==42&&world.active==1&&!world.batch;
                        },[&]()noexcept{return capturedAt+1;},
                        [&](const HostReadbackPublication& proposed)noexcept{
                            ++offers;
                            assert(proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                                proposed.views.wireTick==acceptedLateTick+1&&
                                proposed.capturedAtMs==capturedAt&&
                                proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42);
                            return true;
                        });
                    assert(accepted&&offers==1);
                    ++acceptedLateTick;++recipientAccepted;
                    assert(acceptedLateTick==baselineTick+round+1&&
                        latePublisher.AcceptedTick()==acceptedLateTick);
                    for(uint8_t self=1;self<=count;++self){
                        const bool skipped=!round&&self==focus;
                        const auto old=motionPrevious[self];
                        const uint8_t visibleMask=uint8_t(mask&~(1u<<(self-1)));
                        const uint8_t changedMask=self==focus?0:uint8_t(1u|focusBit);
                        const uint64_t lifetime=3000u+100u*stage+self;
                        const uint64_t receipt=capturedAt+(self==1?0u:1000u*self);
                        const uint64_t checkedAt=receipt+2;
                        const uint64_t guestScene=400u+4u*stage+self;
                        assert(old.ticket==ticket&&old.self==self&&old.visibleMask==visibleMask&&
                            old.localLifetime==lifetime&&
                            old.sourceTick==baselineTick+(round&&self!=focus?1u:0u));
                        const uint32_t expectedTick=skipped?baselineTick:acceptedLateTick;
                        const uint64_t expectedReceipt=skipped?old.receiptMs:receipt;
                        const auto& visibleRows=skipped?baseline:captured->humans;
                        auto& gate=motionGates[self];
                        const auto& pool=motionPools[self];
                        const auto& identities=motionIdentities[self];
                        OriginalGuestLaunchMatchKey key{};
                        std::optional<CanonicalHumanFrame> sample;
                        if(self==1){
                            sample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                                scene.originalScene,frame,42,true,acceptedLateTick,lateHost,
                                receipt,checkedAt);
                            OriginalOtherHumanBody omitted{};
                            assert(!lateHost.Read(1,checkedAt,omitted));
                            for(uint8_t id=2;id<=count;++id){
                                OriginalOtherHumanBody row{};
                                const auto& want=visibleRows[id];
                                assert(lateHost.Read(id,checkedAt,row)&&row.tick==expectedTick&&
                                    row.x==want.x&&row.y==want.y&&row.z==want.z&&
                                    row.yaw==want.yaw&&row.flags==want.flags);
                            }
                        }else{
                            key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                            key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                            key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                            auto& guest=lateGuests[self-2];
                            auto& barrier=motionBarriers[self-2];
                            auto& npcs=motionNpcs[self-2];
                            if(!skipped){
                                const auto& view=accepted->views.guests[self-2];
                                sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                                    ticket,key,true,guest,
                                    std::span<const int32_t>(view.words.data(),view.count),receipt,80,
                                    [&]()noexcept{return checkedAt;});
                                assert(sample&&barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                            }
                            assert(barrier.MatchesForApplication(key,guestScene,guest,npcs,checkedAt)&&
                                guest.Tick()==expectedTick&&guest.PlayerMask(checkedAt)==mask&&
                                guest.Fresh(expectedReceipt+80)&&!guest.Fresh(expectedReceipt+81));
                            OriginalNpcValue npc{};
                            assert(npcs.Tick()==2&&npcs.Read(9,checkedAt,npc)&&
                                npc==(OriginalNpcValue{9,0,100,200,300,900}));
                            OriginalHostAvatar observed{};
                            assert(!guest.ReadRemote(self,checkedAt,observed));
                            for(uint8_t id=1;id<=count;++id)if(id!=self)
                                assert(guest.ReadRemote(id,checkedAt,observed)&&observed==visibleRows[id]);
                        }
                        assert(bool(sample)==!skipped);
                        if(sample){
                            assert(sample->tick==expectedTick&&sample->receiptMs==receipt&&
                                sample->self==self&&sample->rosterMask==mask);
                            for(uint8_t id=1;id<=count;++id){
                                const auto& row=sample->humans[id];const auto& want=visibleRows[id];
                                assert(row.id==id&&row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                    row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            }
                            PuppetPoseBatch pinned{};
                            assert(gate.AcceptContinuing(pool,identities,*sample,checkedAt,pinned));
                            ++recipientDelivered;
                        }
                        // No injection of the omitted projection and no
                        // catch-up replay. This is a local source read.
                        const auto bodies=self==1?
                            ReadCommittedHostPuppetValues(host,ticket,42,lateHost,gate,pool,identities,
                                true,true,true,checkedAt):
                            ReadCommittedGuestPuppetValues(motionMissions[self-2],ticket,key,guestScene,
                                motionBarriers[self-2],lateGuests[self-2],motionNpcs[self-2],
                                gate,pool,identities,true,true,checkedAt);
                        BodyDisplayChange out{};
                        assert(bodies&&motionDisplays[self].Poll(ticket,self,lifetime,bodies,out)&&
                            out.current.ticket==ticket&&out.current.self==self&&
                            out.current.visibleMask==visibleMask&&out.current.sourceTick==expectedTick&&
                            out.current.receiptMs==expectedReceipt&&out.current.localLifetime==lifetime&&
                            !out.current.bodies[self].id&&!out.replaceAll&&!out.addedMask&&
                            !out.retiredMask&&out.movedMask==uint8_t(changedMask&visibleMask));
                        for(uint8_t id=1;id<=count;++id)if(id!=self){
                            const auto& row=out.current.bodies[id];const auto& want=visibleRows[id];
                            assert(SameBodyDisplayAssignment(old.bodies[id],row)&&
                                row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            assert((!SameBodyDisplayPose(old.bodies[id],row))==
                                bool(changedMask&(1u<<(id-1))));
                            if(out.movedMask&(1u<<(id-1)))++recipientMoved;
                            ++recipientDisplayRows;
                        }
                        if(skipped)++recipientHeld;
                        if(round&&self==focus){
                            assert(expectedTick==old.sourceTick+2&&!out.movedMask);
                            ++recipientCaught;
                        }
                        motionPrevious[self]=out.current;
                    }
                }
                ++recipientCases;
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==26u*unsigned(count-1)&&
                acceptedLateTick==21u*unsigned(count-1));
            for(uint8_t id=2;id<=count;++id)assert(world.updates[id]==world.worldFrames);

            // Host-local appearance is not the authoritative world or
            // guest input lane. Lose one locally pinned synthetic slot
            // after a valid current read; never silently revive that
            // poisoned assignment when the blank slot becomes free.
            // Both new genuine fixture frames still reach every guest.
            const uint8_t lossFocus=count;
            const uint8_t lossBit=uint8_t(1u<<(lossFocus-1));
            const auto hostBeforeLoss=motionPrevious[1];
            auto& localPool=motionPools[1];
            auto& localGate=motionGates[1];
            const auto blank=hostBeforeLoss.bodies[lossFocus].blankSlot;
            assert(hostBeforeLoss.visibleMask==remote&&blank<localPool.size()&&
                !localPool[blank].model&&!localPool[blank].controller);
            const auto savedBlank=localPool[blank];
            const uint64_t lossAt=now+3;
            const auto readLocal=[&](uint64_t stamp){
                return ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                    localGate,localPool,motionIdentities[1],true,true,true,stamp);
            };
            CommittedBodyMotionDisplay clipHost;
            std::array<CommittedBodyMotionDisplay,3> clipGuests{};
            const auto beforeLoss=readLocal(lossAt);
            assert(beforeLoss&&beforeLoss->sourceTick==acceptedLateTick&&
                beforeLoss->receiptMs==hostBeforeLoss.receiptMs);
            CommittedBodyMotionDisplayState oldClip{};
            assert(clipHost.Poll(ticket,1,hostBeforeLoss.localLifetime,42,beforeLoss,oldClip)&&
                oldClip.display.current.visibleMask==remote);
            for(uint8_t id=1;id<=4;++id)
                assert(oldClip.desiredClip[id]==(id>=2&&id<=count?1u:0u));
            localPool[blank].model=777; // fixture-local resource occupation only
            const auto lost=readLocal(lossAt);
            BodyDisplayChange retired{};
            assert(!lost&&localGate.Invalidated()&&
                motionDisplays[1].Poll(ticket,1,hostBeforeLoss.localLifetime,lost,retired)&&
                !retired.current.visibleMask&&retired.retiredMask==remote&&
                !retired.addedMask&&!retired.movedMask);
            for(uint8_t id=2;id<=count;++id)if(retired.retiredMask&(1u<<(id-1)))++lossRetired;
            CommittedBodyMotionDisplayState retiredClip{};
            assert(clipHost.Poll(ticket,1,hostBeforeLoss.localLifetime,42,lost,retiredClip)&&
                !retiredClip.display.current.visibleMask&&retiredClip.display.retiredMask==remote&&
                !retiredClip.display.addedMask&&!retiredClip.display.movedMask);
            for(uint8_t id=1;id<=4;++id){
                assert(!retiredClip.desiredClip[id]);
                if(retiredClip.display.retiredMask&(1u<<(id-1)))++clipOldRetired;
            }
            BodyDisplayChange duplicate{};
            assert(motionDisplays[1].Poll(ticket,1,hostBeforeLoss.localLifetime,
                readLocal(lossAt),duplicate)&&!duplicate.current.visibleMask&&
                !duplicate.retiredMask&&!duplicate.addedMask&&!duplicate.movedMask);
            // An independently observed NEW local appearance lifetime
            // is a fixture premise, not an inferred revival of localGate.
            // The first two loss rounds remain unchanged; only after
            // their checks may the new local lifetime begin.
            OriginalPuppetCanonicalPoseGate reboundGate;
            OriginalBotLookPlan reboundPlan{};
            auto reboundPool=localPool;
            auto reboundIds=motionIdentities[1];
            const uint64_t reboundLifetime=hostBeforeLoss.localLifetime+10000u;
            BodyDisplayState reboundPrevious{};
            std::array<GuestCommittedDisplaySampler,3> rebindSamplers{};
            std::array<PuppetDisplaySample,5> beforeRebindGuestSample{};
            // Independent literal midpoint oracle for this fixture's
            // two millisecond intervals and non-wrapping yaw values.
            auto checkHistory=[&](const PuppetDisplaySample& sampled,
                    const BodyDisplayState& earlier,const BodyDisplayState& later,
                    bool midpoint,unsigned& rows){
                assert(sampled.sceneEpoch==ticket.scene_epoch&&sampled.story==ticket.nonce&&
                    sampled.count==count-1&&later.ticket==ticket);
                if(midpoint){
                    assert(earlier.ticket==ticket&&earlier.self==later.self&&
                        earlier.localLifetime==later.localLifetime&&earlier.visibleMask==later.visibleMask&&
                        earlier.sourceTick+1==later.sourceTick&&earlier.receiptMs+2==later.receiptMs&&
                        sampled.fromTick==earlier.sourceTick&&sampled.toTick==later.sourceTick&&
                        sampled.fromReceiptMs==earlier.receiptMs&&sampled.toReceiptMs==later.receiptMs&&
                        sampled.sampleMs==earlier.receiptMs+1);
                }else{
                    assert(sampled.fromTick==later.sourceTick&&sampled.toTick==later.sourceTick&&
                        sampled.fromReceiptMs==later.receiptMs&&sampled.toReceiptMs==later.receiptMs&&
                        sampled.sampleMs==later.receiptMs);
                }
                uint8_t seen=0;
                for(uint8_t i=0;i<sampled.count;++i){
                    const auto& row=sampled.humans[i];
                    assert(row.id>=1&&row.id<=count&&row.id!=later.self);
                    const uint8_t bit=uint8_t(1u<<(row.id-1));
                    assert(!(seen&bit)&&(later.visibleMask&bit));
                    seen|=bit;
                    const auto& b=later.bodies[row.id];
                    assert(SameBodyDisplayAssignment(row,b));
                    if(midpoint){
                        const auto& a=earlier.bodies[row.id];
                        assert(SameBodyDisplayAssignment(a,b)&&
                            b.yawCentiDeg-a.yawCentiDeg>=-18000&&b.yawCentiDeg-a.yawCentiDeg<=18000);
                        assert(row.xCm==a.xCm+(b.xCm-a.xCm)/2&&
                            row.yCm==a.yCm+(b.yCm-a.yCm)/2&&
                            row.zCm==a.zCm+(b.zCm-a.zCm)/2&&
                            row.yawCentiDeg==a.yawCentiDeg+(b.yawCentiDeg-a.yawCentiDeg)/2&&
                            row.flags==a.flags);
                    }else assert(SameBodyDisplayPose(row,b));
                    ++rows;
                }
                assert(seen==later.visibleMask);
            };
            // Motion intent consumes fresh accepted absolute poses, not
            // cosmetic interpolation, pad values or duplicate UI polls.
            auto checkClip=[&](const CommittedBodyMotionDisplayState& value,
                    const BodyDisplayState& exact,uint8_t walking,bool hostLane,bool stopTest=false){
                const auto& rows=value.display.current;
                assert(rows.ticket==ticket&&rows.self==exact.self&&rows.visibleMask==exact.visibleMask&&
                    rows.localLifetime==exact.localLifetime&&rows.sourceTick==exact.sourceTick&&
                    rows.receiptMs==exact.receiptMs&&!(walking&~rows.visibleMask));
                for(uint8_t id=1;id<=4;++id){
                    const uint8_t bit=uint8_t(1u<<(id-1));
                    const unsigned expectedClip=!(rows.visibleMask&bit)?0u:((walking&bit)?2u:1u);
                    assert(value.desiredClip[id]==expectedClip);
                    if(!expectedClip){assert(!rows.bodies[id].id);continue;}
                    assert(SameBodyDisplayAssignment(rows.bodies[id],exact.bodies[id])&&
                        SameBodyDisplayPose(rows.bodies[id],exact.bodies[id]));
                    if(stopTest){
                        if(hostLane){
                            if(expectedClip==2)++stopHostWalk;else ++stopHostIdle;
                        }else{
                            ++stopGuestRows;
                            if(expectedClip==2)++stopGuestWalk;else ++stopGuestIdle;
                        }
                    }else if(hostLane){
                        if(expectedClip==2)++clipHostWalk;else ++clipHostIdle;
                    }else{
                        ++clipGuestRows;
                        if(expectedClip==2)++clipGuestWalk;else ++clipGuestIdle;
                    }
                }
                if(stopTest){
                    if(hostLane)++stopHostPolls;else ++stopGuestPolls;
                }else if(hostLane)++clipHostPolls;else ++clipGuestPolls;
            };
            auto pollRebound=[&](const CanonicalHumanFrame& sample,uint64_t checkedAt,bool initial,
                    bool clipOnly=false,unsigned stopPhase=0){
                assert(sample.tick==acceptedLateTick&&sample.self==1&&sample.rosterMask==mask);
                const auto bodies=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                    reboundGate,reboundPool,reboundIds,true,true,true,checkedAt);
                BodyDisplayChange out{};
                assert(bodies&&motionDisplays[1].Poll(ticket,1,reboundLifetime,bodies,out)&&
                    out.current.ticket==ticket&&out.current.self==1&&out.current.visibleMask==remote&&
                    out.current.sourceTick==sample.tick&&out.current.receiptMs==sample.receiptMs&&
                    out.current.localLifetime==reboundLifetime&&!out.current.bodies[1].id&&
                    !out.retiredMask&&out.replaceAll==initial&&
                    out.addedMask==(initial?remote:0)&&out.movedMask==(initial?0:lossBit));
                for(uint8_t id=2;id<=count;++id){
                    const auto& row=out.current.bodies[id];const auto& want=sample.humans[id];
                    assert(row.id==id&&row.sceneEpoch==ticket.scene_epoch&&
                        row.humanGeneration==reboundIds[id]&&row.opaqueModel==811u&&
                        row.xCm==want.xCm&&row.yCm==want.yCm&&row.zCm==want.zCm&&
                        row.yawCentiDeg==want.yawCentiDeg&&row.flags==want.flags);
                    if(initial){
                        assert(!SameBodyDisplayAssignment(hostBeforeLoss.bodies[id],row));
                        if(!clipOnly)++rebindAdded;
                    }else{
                        assert(SameBodyDisplayAssignment(reboundPrevious.bodies[id],row)&&
                            (!SameBodyDisplayPose(reboundPrevious.bodies[id],row))==(id==lossFocus));
                        if(!clipOnly&&(out.movedMask&(1u<<(id-1))))++rebindHostMoved;
                    }
                    if(!clipOnly)++rebindHostRows;
                }
                CommittedBodyMotionDisplayState clip{};
                assert(clipHost.Poll(ticket,1,reboundLifetime,42,bodies,clip));
                checkClip(clip,out.current,stopPhase?
                    (stopPhase<4?lossBit:0):(clipOnly?lossBit:0),true,stopPhase!=0);
                assert(clip.display.replaceAll==initial&&clip.display.addedMask==(initial?remote:0)&&
                    !clip.display.retiredMask&&clip.display.movedMask==(initial?0:lossBit));
                reboundPrevious=out.current;
                if(initial){
                    const auto same=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                        reboundGate,reboundPool,reboundIds,true,true,true,checkedAt);
                    BodyDisplayChange quiet{};
                    assert(same&&motionDisplays[1].Poll(ticket,1,reboundLifetime,same,quiet)&&
                        !quiet.replaceAll&&!quiet.addedMask&&!quiet.retiredMask&&!quiet.movedMask&&
                        quiet.current.sourceTick==sample.tick&&quiet.current.receiptMs==sample.receiptMs&&
                        quiet.current.visibleMask==remote&&quiet.current.localLifetime==reboundLifetime);
                    for(uint8_t id=2;id<=count;++id)
                        assert(SameBodyDisplayAssignment(out.current.bodies[id],quiet.current.bodies[id])&&
                            SameBodyDisplayPose(out.current.bodies[id],quiet.current.bodies[id]));
                    ++rebindQuietHost;
                }
            };
            for(unsigned round=0;round<8;++round){
                // After both restored motion histories are walking:
                // two frames with P1 feet stationary and focus moving,
                // then two with P1 moving and focus feet stationary.
                // Height changes in EVERY phase and is not walking.
                const bool stopTest=round>=4;
                const bool hostStationary=round==4||round==5;
                const bool focusStationary=round>=6;
                const int32_t p1Dx=hostStationary?0:(round?-29:31);
                const int32_t p1Dy=round?13:-23;
                advance();
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;for(auto word:prefix)words[at++]=word;
                for(uint8_t id=2;id<=count;++id){
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        int16_t(id==lossFocus&&!focusStationary?(round?-105:125)*id:0),
                        int16_t(id==lossFocus?(round?95:-85)*id:0),
                        int16_t(500*id),uint8_t(id==lossFocus&&!round?2:0),0,0};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto word:row)words[at++]=word;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    unsigned(count-1));
                const auto beforeX=world.x,beforeY=world.y,beforeZ=localZ;
                world.x[1]+=p1Dx;world.y[1]+=p1Dy;
                localYaw[lossFocus]=round?-2200*lossFocus:1200*lossFocus;
                localFlags[lossFocus]=round?0:2;
                if(round==1)localPool[blank]=savedBlank;
                const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,time);
                assert(batch);check(*batch,expected,frame);
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&*batch;++world.worldFrames;
                const auto updated=scheduler.TickHumans(io,frame);
                world.batch=nullptr;
                assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                    world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]&&
                    world.x[1]==beforeX[1]+p1Dx&&world.y[1]==beforeY[1]+p1Dy);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]==beforeX[id]+ExpandOriginalPadAxis(expected[id].x)&&
                        world.y[id]==beforeY[id]+ExpandOriginalPadAxis(expected[id].y));
                    if(round<2)++lossVisits;else if(round==2)++rebindVisits;else if(round==3)++clipVisits;else ++stopVisits;
                }
                if(round<2)++lossFrames;else if(round==2)++rebindFrames;else if(round==3)++clipFrames;else ++stopFrames;
                if(stopTest){
                    assert(localZ==beforeZ&&world.y[1]!=beforeY[1]&&
                        world.y[lossFocus]!=beforeY[lossFocus]&&
                        (world.x[1]==beforeX[1])==hostStationary&&
                        (world.x[lossFocus]==beforeX[lossFocus])==focusStationary);
                    if(hostStationary)++stopStationaryHost;
                    if(focusStationary)++stopStationaryFocus;
                }
                std::array<HostWorldReadbackRow,4> rows{};
                for(uint8_t id=1;id<=count;++id)
                    rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                        {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,true,lateGenerations,
                    std::span<const HostWorldReadbackRow>(rows.data(),count));
                assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                for(uint8_t id=1;id<=count;++id){
                    const OriginalHostAvatar want{id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]};
                    assert(captured->humans[id]==want);
                    if(round<2)++lossRows;else if(round==2)++rebindRows;else if(round==3)++clipRows;else ++stopRows;
                }
                const uint64_t capturedAt=now;
                unsigned offers=0;
                const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                            uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                            revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return capturedAt+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                            proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                            proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                    });
                assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                ++acceptedLateTick;
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                assert(hostSample&&hostSample->receiptMs==capturedAt&&hostSample->tick==acceptedLateTick);
                OriginalOtherHumanBody omitted{};
                assert(!lateHost.Read(1,capturedAt+2,omitted));
                for(uint8_t id=2;id<=count;++id){
                    OriginalOtherHumanBody row{};const auto& want=captured->humans[id];
                    assert(lateHost.Read(id,capturedAt+2,row)&&row.tick==acceptedLateTick&&
                        row.x==want.x&&row.y==want.y&&row.z==want.z&&
                        row.yaw==want.yaw&&row.flags==want.flags);
                    if(round<2)++lossHostRows;
                }
                PuppetPoseBatch refused{};
                assert(!localGate.AcceptContinuing(localPool,motionIdentities[1],
                    *hostSample,capturedAt+2,refused)&&localGate.Invalidated());
                const auto hidden=readLocal(capturedAt+2);
                assert(!hidden);
                if(round<2){
                    BodyDisplayChange quiet{};
                    assert(motionDisplays[1].Poll(ticket,1,hostBeforeLoss.localLifetime,hidden,quiet)&&
                        !quiet.current.visibleMask&&!quiet.retiredMask&&!quiet.addedMask&&!quiet.movedMask);
                    ++lossHidden;
                }else{
                    PuppetPoseBatch pinned{};
                    assert(reboundGate.AcceptContinuing(reboundPool,reboundIds,*hostSample,
                        capturedAt+2,pinned)&&!reboundGate.Invalidated());
                    const auto previous=reboundPrevious;
                    pollRebound(*hostSample,capturedAt+2,false,round>=3,stopTest?round-3:0);
                    if(round==2){
                        PuppetDisplaySample midpoint{};
                        assert(ReadPuppetDisplaySample(reboundGate,ticket.scene_epoch,ticket.nonce,
                            1,mask,true,true,reboundPool,reboundIds,previous.receiptMs+1,capturedAt+2,midpoint));
                        checkHistory(midpoint,previous,reboundPrevious,true,historyHostRows);
                        ++historyHostMidpoint;
                    }
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& view=accepted->views.guests[self-2];
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    const uint64_t receipt=capturedAt+1000u*self,checkedAt=receipt+2;
                    const uint64_t guestScene=400u+4u*stage+self;
                    const auto sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                        ticket,key,true,guest,std::span<const int32_t>(view.words.data(),view.count),
                        receipt,80,[&]()noexcept{return checkedAt;});
                    assert(sample&&sample->tick==acceptedLateTick&&sample->receiptMs==receipt&&
                        sample->self==self&&sample->rosterMask==mask&&
                        guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81)&&
                        barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                    OriginalNpcValue npc{};
                    assert(npcs.Tick()==2&&npcs.Read(9,checkedAt,npc)&&
                        npc==(OriginalNpcValue{9,0,100,200,300,900}));
                    auto& gate=motionGates[self];
                    const auto& pool=motionPools[self];
                    const auto& ids=motionIdentities[self];
                    PuppetPoseBatch pinned{};
                    assert(gate.AcceptContinuing(pool,ids,*sample,checkedAt,pinned)&&!gate.Invalidated());
                    const auto current=ReadCommittedGuestPuppetValues(motionMissions[self-2],ticket,
                        key,guestScene,barrier,guest,npcs,gate,pool,ids,true,true,checkedAt);
                    const auto old=motionPrevious[self];
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    const uint8_t moved=uint8_t((1u|lossBit)&visible);
                    BodyDisplayChange out{};
                    assert(current&&motionDisplays[self].Poll(ticket,self,old.localLifetime,current,out)&&
                        out.current.ticket==ticket&&out.current.self==self&&
                        out.current.visibleMask==visible&&out.current.sourceTick==acceptedLateTick&&
                        out.current.receiptMs==receipt&&out.current.localLifetime==old.localLifetime&&
                        !out.current.bodies[self].id&&!out.replaceAll&&!out.addedMask&&!out.retiredMask&&
                        out.movedMask==moved);
                    OriginalHostAvatar omittedSelf{};
                    assert(!guest.ReadRemote(self,checkedAt,omittedSelf));
                    for(uint8_t id=1;id<=count;++id)if(id!=self){
                        OriginalHostAvatar observed{};const auto& want=captured->humans[id];
                        const auto& row=out.current.bodies[id];
                        assert(guest.ReadRemote(id,checkedAt,observed)&&observed==want&&
                            SameBodyDisplayAssignment(old.bodies[id],row)&&
                            row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags&&
                            (!SameBodyDisplayPose(old.bodies[id],row))==bool(moved&(1u<<(id-1))));
                        if(round<2){
                            if(moved&(1u<<(id-1)))++lossMoved;
                            ++lossGuestRows;
                        }else if(round==2){
                            if(moved&(1u<<(id-1)))++rebindGuestMoved;
                            ++rebindGuestRows;
                        }
                    }
                    if(round<2)++lossGuestViews;else if(round==2)++rebindGuestViews;
                    CommittedBodyMotionDisplayState clip{};
                    assert(clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,current,clip));
                    // First guest sample seeds idle, next movement is
                    // observation one, and the second makes P1/focus walk.
                    // The host's new lifetime starts one frame later.
                    // Distinct accepted observations, not the still
                    // changing absolute height or retained pad axes,
                    // drive the independent two-sample hysteresis.
                    const uint8_t walk=round<2?0:
                        (round<=4?uint8_t(1u|lossBit):(round<=6?lossBit:uint8_t(1u)));
                    checkClip(clip,out.current,uint8_t(walk&visible),false,stopTest);
                    assert(clip.display.replaceAll==(round==0)&&
                        clip.display.addedMask==(round==0?visible:0)&&
                        !clip.display.retiredMask&&clip.display.movedMask==(round==0?0:moved));
                    // The guest retains its independently received source
                    // and its OWN shortened endpoint budget, not a host
                    // clock or a copied display sample.
                    if(round<3){
                        PuppetDisplaySample guestSample{};
                        const uint64_t target=round?receipt-1:receipt;
                        assert(rebindSamplers[self-2].Poll(motionMissions[self-2],ticket,key,
                            guestScene,old.localLifetime,barrier,guest,npcs,gate,pool,ids,
                            true,true,target,checkedAt,guestSample));
                        checkHistory(guestSample,old,out.current,round!=0,historyGuestRows);
                        if(!round)++historyGuestSeeds;
                        else ++historyGuestMidpoints;
                        if(round==1)beforeRebindGuestSample[self]=guestSample;
                    }
                    motionPrevious[self]=out.current;
                }
                if(round==1){
                    // Preserve the accepted source and all guest states.
                    // Model a separate new local pool/identity lifetime,
                    // not an engine allocation or reset of the old gate.
                    const auto savedFrames=world.worldFrames;
                    const auto savedUpdates=world.updates;
                    const auto savedTick=latePublisher.AcceptedTick();
                    reboundPool=localPool;
                    reboundPool[7].model=811;
                    for(uint8_t id=1;id<=count;++id)reboundIds[id]+=10000u;
                    OriginalBotPuppetPlanner reboundPlanner;
                    assert(localGate.Invalidated()&&
                        reboundPlanner.Bind(ticket.scene_epoch,1,mask,true,true)&&
                        reboundPlanner.Plan(reboundPool,reboundIds,reboundPlan)&&
                        reboundGate.Arm(ticket.scene_epoch,ticket.nonce,1,mask,true,true));
                    PuppetPoseBatch pinned{};
                    assert(reboundGate.Accept(reboundPlan,reboundPool,reboundIds,*hostSample,
                        capturedAt+3,pinned));
                    pollRebound(*hostSample,capturedAt+3,true);
                    PuppetDisplaySample oldSample{};
                    assert(!ReadPuppetDisplaySample(localGate,ticket.scene_epoch,ticket.nonce,
                        1,mask,true,true,localPool,motionIdentities[1],capturedAt-1,
                        capturedAt+3,oldSample));
                    ++historyOldGateHidden;
                    PuppetDisplaySample endpoint{};
                    assert(ReadPuppetDisplaySample(reboundGate,ticket.scene_epoch,ticket.nonce,
                        1,mask,true,true,reboundPool,reboundIds,capturedAt-1,capturedAt+3,endpoint));
                    checkHistory(endpoint,{},reboundPrevious,false,historyHostRows);
                    ++historyHostEndpoint;
                    // Guest presentation is not recreated, and the host
                    // has not published or supplied any new human source.
                    for(uint8_t self=2;self<=count;++self){
                        OriginalGuestLaunchMatchKey key{};
                        key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                        key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                        key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                        const auto old=motionPrevious[self];
                        const uint64_t checkedAt=capturedAt+1000u*self+3;
                        const uint64_t guestScene=400u+4u*stage+self;
                        auto& guest=lateGuests[self-2];
                        auto& npcs=motionNpcs[self-2];
                        auto& barrier=motionBarriers[self-2];
                        const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],ticket,
                            key,guestScene,barrier,guest,npcs,motionGates[self],motionPools[self],
                            motionIdentities[self],true,true,checkedAt);
                        BodyDisplayChange quiet{};
                        assert(body&&motionDisplays[self].Poll(ticket,self,old.localLifetime,body,quiet)&&
                            !quiet.replaceAll&&!quiet.addedMask&&!quiet.retiredMask&&!quiet.movedMask&&
                            quiet.current.ticket==ticket&&quiet.current.self==self&&
                            quiet.current.sourceTick==old.sourceTick&&quiet.current.receiptMs==old.receiptMs&&
                            quiet.current.visibleMask==old.visibleMask&&quiet.current.localLifetime==old.localLifetime&&
                            !quiet.current.bodies[self].id&&guest.Tick()==old.sourceTick&&
                            guest.Fresh(old.receiptMs+80)&&!guest.Fresh(old.receiptMs+81));
                        for(uint8_t id=1;id<=count;++id)if(id!=self){
                            assert(SameBodyDisplayAssignment(old.bodies[id],quiet.current.bodies[id])&&
                                SameBodyDisplayPose(old.bodies[id],quiet.current.bodies[id]));
                            ++rebindGuestRows;
                        }
                        ++rebindGuestViews;
                        CommittedBodyMotionDisplayState clip{};
                        assert(clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                            !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                            !clip.display.movedMask);
                        checkClip(clip,quiet.current,0,false);
                        ++clipGuestRepeat;
                        PuppetDisplaySample retained{};
                        const auto& expected=beforeRebindGuestSample[self];
                        assert(rebindSamplers[self-2].Poll(motionMissions[self-2],ticket,key,
                            guestScene,old.localLifetime,barrier,guest,npcs,motionGates[self],
                            motionPools[self],motionIdentities[self],true,true,
                            expected.sampleMs,checkedAt,retained)&&
                            retained.sceneEpoch==expected.sceneEpoch&&retained.story==expected.story&&
                            retained.fromTick==expected.fromTick&&retained.toTick==expected.toTick&&
                            retained.fromReceiptMs==expected.fromReceiptMs&&
                            retained.toReceiptMs==expected.toReceiptMs&&retained.sampleMs==expected.sampleMs&&
                            retained.count==expected.count&&retained.count==count-1);
                        for(uint8_t i=0;i<retained.count;++i){
                            assert(SameBodyDisplayAssignment(expected.humans[i],retained.humans[i])&&
                                SameBodyDisplayPose(expected.humans[i],retained.humans[i])&&
                                retained.humans[i].id!=self);
                            ++historyGuestRows;
                        }
                        ++historyGuestRepeat;
                        motionPrevious[self]=quiet.current;
                    }
                    assert(world.worldFrames==savedFrames&&world.updates==savedUpdates&&
                        latePublisher.AcceptedTick()==savedTick&&acceptedLateTick==savedTick&&
                        localGate.Invalidated());
                    ++rebindCases;++historyCases;++clipCases;
                }
            }
            assert(localGate.Invalidated()&&localPool[blank].model==savedBlank.model&&
                localPool[blank].controller==savedBlank.controller);
            ++lossCases;
            assert(!reboundGate.Invalidated()&&reboundPrevious.sourceTick==acceptedLateTick&&
                reboundPrevious.localLifetime==reboundLifetime);
            ++stopCases;
            assert(!scheduler.Quarantined()&&world.worldFrames==26u*unsigned(count-1)+8u&&
                acceptedLateTick==21u*unsigned(count-1)+8u);
            for(uint8_t id=2;id<=count;++id)assert(world.updates[id]==world.worldFrames);

            // Independently authored progress and NPC values, not a hit
            // inferred from pad input or the last moving body. Exercise
            // opposite arrival orders on the same qualified final human
            // frame; no additional human publication, acceptance or age.
            const auto frozenWorld=world.worldFrames;
            const auto frozenUpdates=world.updates;
            const auto frozenTick=acceptedLateTick;
            constexpr OriginalObjectiveDescriptorId progressId{8,2,6,3,9,1,4,7};
            constexpr OriginalObjectiveDescriptorId stableId{9,3,7,4,8,2,5,6};
            constexpr std::array<OriginalObjectiveDescriptorId,2> progressIds{progressId,stableId};
            OriginalObjectiveStoryScope progressScope{};
            progressScope.session[0]=145;progressScope.session[1]=1;
            progressScope.token=int64_t(ticket.nonce);progressScope.rosterRevision=42;
            progressScope.mission=int32_t(ticket.mission);progressScope.stage=int32_t(ticket.stage);
            progressScope.sceneEpoch=int32_t(ticket.scene_epoch);progressScope.participants=mask;
            const std::array<OriginalObjectiveValue,2> oldValues{{
                {progressId,uint32_t(10+stage),1},{stableId,41,1}}};
            auto newValues=oldValues;
            newValues[0].counter+=7;newValues[0].state=2;
            const auto oldProgress=CaptureCommittedHostObjectives(host,ticket,progressScope,oldValues);
            const auto newProgress=CaptureCommittedHostObjectives(host,ticket,progressScope,newValues);
            assert(oldProgress&&newProgress&&oldProgress->scope==progressScope&&
                newProgress->scope==progressScope&&oldProgress->records!=newProgress->records);
            progressCaptures+=2;
            std::array<GuestCommittedPresentation,3> progressPresentations{};
            for(unsigned step=0;step<4;++step){
                for(uint8_t self=2;self<=count;++self){
                    const bool npcFirst=self==count;
                    const bool newNpc=step>=2||(step==1&&npcFirst);
                    const bool newObjective=step>=2||(step==1&&!npcFirst);
                    const bool advanceNpc=(step==1&&npcFirst)||(step==2&&!npcFirst);
                    const auto old=motionPrevious[self];
                    const uint64_t checkedAt=old.receiptMs+3+step;
                    const uint64_t guestScene=400u+4u*stage+self;
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    if(advanceNpc){
                        const int32_t n[]={int32_t(ticket.scene_epoch),3,1,9,100,200,300,600,0};
                        assert(npcs.IngestScoped(key,n,9,checkedAt,100)&&
                            barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                    }
                    assert(guest.Tick()==frozenTick&&guest.Fresh(old.receiptMs+80)&&
                        !guest.Fresh(old.receiptMs+81)&&npcs.Tick()==(newNpc?3u:2u)&&
                        barrier.MatchesForApplication(key,guestScene,guest,npcs,checkedAt));
                    const auto& snapshot=newObjective?*newProgress:*oldProgress;
                    const auto& values=newObjective?newValues:oldValues;
                    const auto health=newNpc?600:900;
                    GuestCommittedPresentationState presented{};
                    unsigned clocks=0;
                    assert(progressPresentations[self-2].Poll(motionMissions[self-2],ticket,
                        &snapshot,progressScope,progressIds,key,guestScene,barrier,guest,npcs,
                        motionGates[self],motionPools[self],motionIdentities[self],true,true,
                        [&]()noexcept{++clocks;return checkedAt;},presented));
                    const auto& model=presented.scene;
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    assert(clocks&&model.visible&&presented.bodies&&model.scope==progressScope&&
                        SameOriginalGuestCanonicalScope(model.launch,key)&&model.humanTick==frozenTick&&
                        model.npcTick==(newNpc?3u:2u)&&model.allyMask==visible&&
                        model.npcMask==(uint32_t(1)<<9)&&
                        model.npcs[9]==(OriginalNpcValue{9,0,100,200,300,health})&&
                        !model.allies[self].id&&model.objectives.size()==values.size()&&
                        presented.bodies->sourceTick==frozenTick&&
                        presented.bodies->receiptMs==old.receiptMs&&
                        presented.bodies->count==count-1);
                    for(size_t i=0;i<values.size();++i){
                        assert(model.objectives[i]==values[i]);++progressObjectiveRows;
                    }
                    ++progressNpcRows;
                    for(uint8_t id=1;id<=count;++id)if(id!=self){
                        OriginalHostAvatar observed{};
                        const auto& want=old.bodies[id];
                        assert(guest.ReadRemote(id,checkedAt,observed)&&model.allies[id]==observed&&
                            observed.x==want.xCm&&observed.y==want.yCm&&observed.z==want.zCm&&
                            observed.yaw==want.yawCentiDeg&&observed.flags==want.flags);
                        ++progressAllyRows;
                    }
                    CommittedBodyMotionDisplayState quiet{};
                    assert(clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,presented.bodies,quiet)&&
                        !quiet.display.replaceAll&&!quiet.display.addedMask&&!quiet.display.retiredMask&&
                        !quiet.display.movedMask&&quiet.display.current.visibleMask==visible&&
                        quiet.display.current.ticket==ticket&&quiet.display.current.self==self&&
                        quiet.display.current.sourceTick==frozenTick&&
                        quiet.display.current.receiptMs==old.receiptMs&&
                        quiet.display.current.localLifetime==old.localLifetime);
                    for(uint8_t id=1;id<=4;++id){
                        const uint8_t bit=uint8_t(1u<<(id-1));
                        const bool has=bool(visible&bit);
                        assert(quiet.desiredClip[id]==(has?(id==1?2u:1u):0u));
                        if(!has){assert(!quiet.display.current.bodies[id].id);continue;}
                        const auto& row=quiet.display.current.bodies[id];
                        assert(SameBodyDisplayAssignment(row,old.bodies[id])&&
                            SameBodyDisplayPose(row,old.bodies[id]));
                        ++progressBodyRows;
                    }
                    ++progressGuestPolls;
                    if(step==1){
                        if(npcFirst)++progressNpcFirst;else ++progressObjectiveFirst;
                    }else if(step==2)++progressConverged;
                    else if(step==3)++progressQuiet;
                }
            }
            // The authoritative publisher and the rebound host body
            // consumer have not been advanced by any guest-only poll.
            const auto hostCurrent=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                reboundGate,reboundPool,reboundIds,true,true,true,reboundPrevious.receiptMs+6);
            CommittedBodyMotionDisplayState hostQuiet{};
            assert(hostCurrent&&clipHost.Poll(ticket,1,reboundLifetime,42,hostCurrent,hostQuiet)&&
                !hostQuiet.display.replaceAll&&!hostQuiet.display.addedMask&&
                !hostQuiet.display.retiredMask&&!hostQuiet.display.movedMask&&
                hostQuiet.display.current.sourceTick==frozenTick&&
                hostQuiet.display.current.receiptMs==reboundPrevious.receiptMs&&
                hostQuiet.display.current.localLifetime==reboundLifetime&&
                hostQuiet.display.current.visibleMask==remote);
            for(uint8_t id=1;id<=4;++id){
                assert(hostQuiet.desiredClip[id]==(id>=2&&id<=count?1u:0u));
                if(id>=2&&id<=count)
                    assert(SameBodyDisplayAssignment(hostQuiet.display.current.bodies[id],reboundPrevious.bodies[id])&&
                        SameBodyDisplayPose(hostQuiet.display.current.bodies[id],reboundPrevious.bodies[id]));
            }
            assert(world.worldFrames==frozenWorld&&world.updates==frozenUpdates&&
                latePublisher.AcceptedTick()==frozenTick&&acceptedLateTick==frozenTick&&
                localGate.Invalidated());
            ++progressHostQuiet;++progressCases;

            // Full NPC roster transitions independent of the already
            // accepted human frame and selected objective snapshot.
            // One guest skips the dead and empty publications; absolute
            // rows and change hints are relative to each local consumer.
            std::array<GuestCommittedDisplayLoop,3> rosterDisplays{};
            std::array<GuestSceneDisplayModel,3> rosterModels{};
            constexpr uint32_t oldNpcBit=uint32_t(1)<<9;
            constexpr uint32_t newNpcBits=(uint32_t(1)<<4)|(uint32_t(1)<<12);
            for(unsigned step=0;step<5;++step){
                for(uint8_t self=2;self<=count;++self){
                    const bool skips=self==count;
                    const auto& old=motionPrevious[self];
                    const uint64_t checkedAt=old.receiptMs+7+step;
                    const uint64_t guestScene=400u+4u*stage+self;
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    const int32_t dead[]={int32_t(ticket.scene_epoch),4,1,9,100,200,300,0,1};
                    const int32_t empty[]={int32_t(ticket.scene_epoch),5,0};
                    const int32_t replacement[]={int32_t(ticket.scene_epoch),6,2,
                        4,110,210,310,800,0,12,120,220,320,700,0};
                    if((step==1&&!skips)||(step==2&&!skips)||step==3){
                        const int32_t* frame=step==1?dead:(step==2?empty:replacement);
                        const size_t words=step==1?9u:(step==2?3u:15u);
                        assert(npcs.IngestScoped(key,frame,words,checkedAt,100)&&
                            barrier.Observe(key,guestScene,guest,npcs,checkedAt)&&
                            npcs.Fresh(checkedAt+100)&&!npcs.Fresh(checkedAt+101));
                    }
                    const uint32_t wantTick=step>=3?6u:((skips||!step)?3u:3u+step);
                    const uint32_t wantMask=step>=3?newNpcBits:
                        (step==2&&!skips?0u:oldNpcBit);
                    const uint32_t changed=step==0?oldNpcBit:
                        (step==3?(newNpcBits|(skips?oldNpcBit:0u)):
                         ((step==1||step==2)&&!skips?oldNpcBit:0u));
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    assert(guest.Tick()==frozenTick&&guest.Fresh(old.receiptMs+80)&&
                        !guest.Fresh(old.receiptMs+81)&&npcs.Tick()==wantTick&&
                        barrier.MatchesForApplication(key,guestScene,guest,npcs,checkedAt));
                    GuestSceneDisplayFrame frame{};
                    assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                        ticket,&*newProgress,progressScope,progressIds,key,guestScene,
                        barrier,guest,npcs,[&]()noexcept{return checkedAt;},frame));
                    assert(frame.battle.visible&&frame.battle.replaceAll==(step==0)&&
                        frame.battle.humanTick==frozenTick&&frame.battle.npcTick==wantTick&&
                        frame.battle.allyMask==visible&&
                        frame.battle.allyChangedMask==(step==0?visible:0)&&
                        frame.battle.npcMask==wantMask&&frame.battle.npcChangedMask==changed&&
                        frame.objectives.mode==(step==0?GuestObjectiveDisplayMode::Replace:
                            GuestObjectiveDisplayMode::Patch)&&
                        frame.objectives.update.replaceAll==(step==0)&&
                        frame.objectives.update.rows.size()==(step==0?2u:0u)&&
                        frame.objectiveRows.size()==newValues.size());
                    assert(rosterModels[self-2].Install(frame));
                    const auto installed=rosterModels[self-2].ReadInstalled();
                    assert(installed&&installed->visible&&installed->scope==progressScope&&
                        SameOriginalGuestCanonicalScope(installed->launch,key)&&
                        installed->humanTick==frozenTick&&installed->npcTick==wantTick&&
                        installed->allyMask==visible&&installed->npcMask==wantMask&&
                        installed->objectives.size()==newValues.size());
                    for(size_t i=0;i<newValues.size();++i){
                        assert(frame.objectiveRows[i]==newValues[i]&&
                            installed->objectives[i]==newValues[i]);
                        if(!step)assert(frame.objectives.update.rows[i].row==i&&
                            frame.objectives.update.rows[i].value==newValues[i]);
                        ++rosterObjectiveRows;
                    }
                    for(uint8_t slot=0;slot<32;++slot){
                        OriginalNpcValue want{};
                        if(slot==9&&(wantMask&oldNpcBit))
                            want=wantTick==4?(OriginalNpcValue{9,1,100,200,300,0}):
                                (OriginalNpcValue{9,0,100,200,300,600});
                        if(slot==4&&(wantMask&newNpcBits))want={4,0,110,210,310,800};
                        if(slot==12&&(wantMask&newNpcBits))want={12,0,120,220,320,700};
                        assert(installed->npcs[slot]==want&&frame.battle.npcs[slot]==want);
                        OriginalNpcValue received{};
                        const bool has=bool(wantMask&(uint32_t(1)<<slot));
                        assert(npcs.Read(slot,checkedAt,received)==has);
                        if(has){assert(received==want);++rosterNpcRows;}
                    }
                    const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                        ticket,key,guestScene,barrier,guest,npcs,motionGates[self],
                        motionPools[self],motionIdentities[self],true,true,checkedAt);
                    CommittedBodyMotionDisplayState quiet{};
                    assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,quiet)&&
                        !quiet.display.replaceAll&&!quiet.display.addedMask&&
                        !quiet.display.retiredMask&&!quiet.display.movedMask&&
                        quiet.display.current.ticket==ticket&&quiet.display.current.self==self&&
                        quiet.display.current.sourceTick==frozenTick&&
                        quiet.display.current.receiptMs==old.receiptMs&&
                        quiet.display.current.localLifetime==old.localLifetime&&
                        quiet.display.current.visibleMask==visible);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=bool(visible&(1u<<(id-1)));
                        assert(quiet.desiredClip[id]==(has?(id==1?2u:1u):0u));
                        if(!has){
                            assert(!installed->allies[id].id&&!quiet.display.current.bodies[id].id);
                            continue;
                        }
                        OriginalHostAvatar observed{};
                        const auto& row=old.bodies[id];
                        assert(guest.ReadRemote(id,checkedAt,observed)&&
                            installed->allies[id]==observed&&observed.x==row.xCm&&
                            observed.y==row.yCm&&observed.z==row.zCm&&
                            observed.yaw==row.yawCentiDeg&&observed.flags==row.flags&&
                            SameBodyDisplayAssignment(quiet.display.current.bodies[id],row)&&
                            SameBodyDisplayPose(quiet.display.current.bodies[id],row));
                        ++rosterBodyRows;
                    }
                    ++rosterPolls;
                    if(!step)++rosterSeeds;
                    else if(step==1&&!skips)++rosterDead;
                    else if(step==2&&!skips)++rosterEmpty;
                    else if(step<3)++rosterHeld;
                    else if(step==3)++rosterReplacements;
                    else ++rosterQuiet;
                }
            }
            assert(world.worldFrames==frozenWorld&&world.updates==frozenUpdates&&
                latePublisher.AcceptedTick()==frozenTick&&acceptedLateTick==frozenTick);
            ++rosterCases;

            // Reverse direction of the preceding independence proof:
            // two fresh accepted human frames after the NPC table and
            // objective selection have converged. Keep both battle
            // sources and their original receive budget unchanged.
            const auto npcBaseline=motionNpcs;
            const auto battleReceipts=motionPrevious;
            // The previous NPC acceptance was ten local milliseconds
            // after the final human receipt. Keep both clocks monotonic.
            now+=10;
            for(unsigned round=0;round<2;++round){
                advance();
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;for(auto word:prefix)words[at++]=word;
                for(uint8_t id=2;id<=count;++id){
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        int16_t(id==lossFocus?150*id:0),0,int16_t(500*id),0,0,0};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto word:row)words[at++]=word;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    unsigned(count-1));
                const auto beforeX=world.x,beforeY=world.y;
                world.x[1]+=37; // independently sampled original P1 motion
                const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,time);
                assert(batch);check(*batch,expected,frame);
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&*batch;++world.worldFrames;
                const auto updated=scheduler.TickHumans(io,frame);
                world.batch=nullptr;
                assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                    world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]&&
                    world.x[1]==beforeX[1]+37&&world.y[1]==beforeY[1]);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]==beforeX[id]+ExpandOriginalPadAxis(expected[id].x)&&
                        world.y[id]==beforeY[id]&&
                        (world.x[id]!=beforeX[id])==(id==lossFocus));
                    ++resumeVisits;
                }
                std::array<HostWorldReadbackRow,4> rows{};
                for(uint8_t id=1;id<=count;++id)
                    rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                        {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,true,lateGenerations,
                    std::span<const HostWorldReadbackRow>(rows.data(),count));
                assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                for(uint8_t id=1;id<=count;++id){
                    const OriginalHostAvatar want{id,world.x[id],world.y[id],localZ[id],
                        localYaw[id],localFlags[id]};
                    assert(captured->humans[id]==want);++resumeCaptures;
                }
                const uint64_t capturedAt=now;
                unsigned offers=0;
                const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                            uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                            revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return capturedAt+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                            proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                            proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                    });
                assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                ++acceptedLateTick;++resumeFrames;
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                assert(hostSample&&hostSample->receiptMs==capturedAt&&hostSample->tick==acceptedLateTick);
                PuppetPoseBatch hostPinned{};
                assert(reboundGate.AcceptContinuing(reboundPool,reboundIds,*hostSample,
                    capturedAt+2,hostPinned)&&!reboundGate.Invalidated()&&localGate.Invalidated());
                const auto hostOld=reboundPrevious;
                for(unsigned repeat=0;repeat<2;++repeat){
                    const auto body=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                        reboundGate,reboundPool,reboundIds,true,true,true,capturedAt+2+repeat);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipHost.Poll(ticket,1,reboundLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        clip.display.movedMask==(repeat?0:lossBit)&&
                        clip.display.current.ticket==ticket&&clip.display.current.self==1&&
                        clip.display.current.sourceTick==acceptedLateTick&&
                        clip.display.current.receiptMs==capturedAt&&
                        clip.display.current.localLifetime==reboundLifetime&&
                        clip.display.current.visibleMask==remote&&!clip.display.current.bodies[1].id);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=id>=2&&id<=count;
                        assert(clip.desiredClip[id]==(has?(round&&id==lossFocus?2u:1u):0u));
                        if(!has){assert(!clip.display.current.bodies[id].id);continue;}
                        const auto& row=clip.display.current.bodies[id];
                        const auto& want=captured->humans[id];
                        assert(SameBodyDisplayAssignment(row,hostOld.bodies[id])&&
                            (!SameBodyDisplayPose(row,hostOld.bodies[id]))==(id==lossFocus)&&
                            row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                        ++resumeHostRows;
                    }
                    reboundPrevious=clip.display.current;++resumeHostPolls;
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& view=accepted->views.guests[self-2];
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    auto& gate=motionGates[self];
                    const auto& pool=motionPools[self];const auto& ids=motionIdentities[self];
                    const auto old=motionPrevious[self];
                    const uint64_t receipt=capturedAt+1000u*self,checkedAt=receipt+2;
                    const uint64_t guestScene=400u+4u*stage+self;
                    const uint64_t npcDeadline=battleReceipts[self].receiptMs+110;
                    const auto sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                        ticket,key,true,guest,std::span<const int32_t>(view.words.data(),view.count),
                        receipt,80,[&]()noexcept{return checkedAt;});
                    assert(sample&&sample->tick==acceptedLateTick&&sample->receiptMs==receipt&&
                        guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81)&&
                        npcs.Tick()==6&&npcs.SameAcceptedFrame(npcBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                    PuppetPoseBatch pinned{};
                    assert(gate.AcceptContinuing(pool,ids,*sample,checkedAt,pinned)&&!gate.Invalidated());
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    const uint8_t moved=uint8_t((1u|lossBit)&visible);
                    for(unsigned repeat=0;repeat<2;++repeat){
                        const uint64_t pollAt=checkedAt+repeat;
                        GuestSceneDisplayFrame display{};
                        assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                            ticket,&*newProgress,progressScope,progressIds,key,guestScene,
                            barrier,guest,npcs,[&]()noexcept{return pollAt;},display)&&
                            display.battle.visible&&!display.battle.replaceAll&&
                            display.battle.humanTick==acceptedLateTick&&display.battle.npcTick==6&&
                            display.battle.allyMask==visible&&
                            display.battle.allyChangedMask==(repeat?0:moved)&&
                            display.battle.npcMask==newNpcBits&&!display.battle.npcChangedMask&&
                            display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                            !display.objectives.update.replaceAll&&display.objectives.update.rows.empty());
                        assert(rosterModels[self-2].Install(display));
                        const auto model=rosterModels[self-2].ReadInstalled();
                        assert(model&&model->visible&&model->scope==progressScope&&
                            SameOriginalGuestCanonicalScope(model->launch,key)&&
                            model->humanTick==acceptedLateTick&&model->npcTick==6&&
                            model->allyMask==visible&&model->npcMask==newNpcBits&&
                            model->objectives.size()==newValues.size()&&
                            display.objectiveRows.size()==newValues.size());
                        for(size_t i=0;i<newValues.size();++i){
                            assert(model->objectives[i]==newValues[i]&&display.objectiveRows[i]==newValues[i]);
                            ++resumeObjectiveRows;
                        }
                        for(uint8_t slot=0;slot<32;++slot){
                            OriginalNpcValue want{};
                            if(slot==4)want={4,0,110,210,310,800};
                            if(slot==12)want={12,0,120,220,320,700};
                            assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want);
                            OriginalNpcValue got{};
                            const bool has=bool(newNpcBits&(uint32_t(1)<<slot));
                            assert(npcs.Read(slot,pollAt,got)==has);
                            if(has){assert(got==want);++resumeNpcRows;}
                        }
                        const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                            ticket,key,guestScene,barrier,guest,npcs,gate,pool,ids,true,true,pollAt);
                        CommittedBodyMotionDisplayState clip{};
                        assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                            !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                            clip.display.movedMask==(repeat?0:moved)&&
                            clip.display.current.ticket==ticket&&clip.display.current.self==self&&
                            clip.display.current.sourceTick==acceptedLateTick&&
                            clip.display.current.receiptMs==receipt&&
                            clip.display.current.localLifetime==old.localLifetime&&
                            clip.display.current.visibleMask==visible&&
                            npcs.SameAcceptedFrame(npcBaseline[self-2],pollAt));
                        for(uint8_t id=1;id<=4;++id){
                            const uint8_t bit=uint8_t(1u<<(id-1));
                            const bool has=bool(visible&bit);
                            const unsigned wantClip=has?((id==1||(round&&id==lossFocus))?2u:1u):0u;
                            assert(clip.desiredClip[id]==wantClip);
                            if(!has){
                                assert(!model->allies[id].id&&!clip.display.current.bodies[id].id);
                                continue;
                            }
                            const auto& row=clip.display.current.bodies[id];
                            const auto& want=captured->humans[id];
                            OriginalHostAvatar got{};
                            assert(guest.ReadRemote(id,pollAt,got)&&got==want&&model->allies[id]==want&&
                                SameBodyDisplayAssignment(row,old.bodies[id])&&
                                (!SameBodyDisplayPose(row,old.bodies[id]))==bool(moved&bit)&&
                                row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            ++resumeBodyRows;
                        }
                        motionPrevious[self]=clip.display.current;++resumeGuestPolls;
                    }
                }
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==frozenWorld+2&&
                acceptedLateTick==frozenTick+2&&latePublisher.AcceptedTick()==acceptedLateTick);
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==frozenUpdates[id]+2);
            ++resumeCases;

            // Two independent, complete objective selections after
            // motion resumed. A recipient may miss a selection, while
            // another polls but does not install its first patch.
            // The next absolute model must converge even when that
            // consumer's patch baseline differs from its installed UI.
            const auto patchTick=acceptedLateTick;
            const auto patchWorld=world.worldFrames;
            const auto patchUpdates=world.updates;
            const auto humanBaseline=lateGuests;
            auto firstValues=newValues;
            firstValues[0].counter+=3;firstValues[0].state=3;
            auto secondValues=firstValues;
            secondValues[1].counter+=5;secondValues[1].state=2;
            const auto firstObjectives=CaptureCommittedHostObjectives(host,ticket,
                progressScope,firstValues);
            const auto secondObjectives=CaptureCommittedHostObjectives(host,ticket,
                progressScope,secondValues);
            assert(firstObjectives&&secondObjectives&&
                firstObjectives->scope==progressScope&&secondObjectives->scope==progressScope&&
                firstObjectives->records!=newProgress->records&&
                secondObjectives->records!=firstObjectives->records);
            patchCaptures+=2;
            for(unsigned step=0;step<3;++step){
                for(uint8_t self=2;self<=count;++self){
                    const bool slow=self==count;
                    const bool skipInstall=!step&&!slow;
                    const auto& old=motionPrevious[self];
                    const uint64_t checkedAt=old.receiptMs+4+step;
                    const uint64_t guestScene=400u+4u*stage+self;
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    const uint64_t npcDeadline=battleReceipts[self].receiptMs+110;
                    assert(guest.Tick()==patchTick&&guest.Fresh(old.receiptMs+80)&&
                        !guest.Fresh(old.receiptMs+81)&&
                        guest.SameAcceptedFrame(humanBaseline[self-2],checkedAt)&&
                        npcs.Tick()==6&&npcs.SameAcceptedFrame(npcBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.MatchesForApplication(key,guestScene,guest,npcs,checkedAt));
                    const auto& selected=step?*secondObjectives:(slow?*newProgress:*firstObjectives);
                    const auto& values=step?secondValues:(slow?newValues:firstValues);
                    const unsigned changes=step==2?0u:(step==1?(slow?2u:1u):(slow?0u:1u));
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    GuestSceneDisplayFrame display{};
                    assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                        ticket,&selected,progressScope,progressIds,key,guestScene,
                        barrier,guest,npcs,[&]()noexcept{return checkedAt;},display)&&
                        display.battle.visible&&!display.battle.replaceAll&&
                        display.battle.scope==progressScope&&
                        SameOriginalGuestCanonicalScope(display.battle.launch,key)&&
                        display.battle.humanTick==patchTick&&display.battle.npcTick==6&&
                        display.battle.allyMask==visible&&!display.battle.allyChangedMask&&
                        display.battle.npcMask==newNpcBits&&!display.battle.npcChangedMask&&
                        display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                        !display.objectives.update.replaceAll&&
                        display.objectives.update.scope==progressScope&&
                        display.objectives.update.humanTick==patchTick&&
                        display.objectives.update.npcTick==6&&
                        display.objectives.update.rows.size()==changes&&
                        display.objectiveRows.size()==values.size());
                    for(unsigned i=0;i<changes;++i){
                        // A fast consumer already polled row0, although its
                        // absolute model did not install that first output.
                        const size_t row=step==0?0u:(slow?i:1u);
                        assert(display.objectives.update.rows[i].row==row&&
                            display.objectives.update.rows[i].value==values[row]);
                        ++patchRows;
                    }
                    for(size_t i=0;i<values.size();++i){
                        assert(display.objectiveRows[i]==values[i]);++patchObjectiveRows;
                    }
                    if(skipInstall){
                        ++patchSkippedInstall;
                    }else{
                        assert(rosterModels[self-2].Install(display));++patchInstalls;
                    }
                    const auto model=rosterModels[self-2].ReadInstalled();
                    const auto& installedValues=skipInstall?newValues:values;
                    assert(model&&model->visible&&model->scope==progressScope&&
                        SameOriginalGuestCanonicalScope(model->launch,key)&&
                        model->humanTick==patchTick&&model->npcTick==6&&
                        model->allyMask==visible&&model->npcMask==newNpcBits&&
                        model->objectives.size()==installedValues.size());
                    for(size_t i=0;i<installedValues.size();++i){
                        assert(model->objectives[i]==installedValues[i]);++patchInstalledRows;
                    }
                    for(uint8_t slot=0;slot<32;++slot){
                        OriginalNpcValue want{};
                        if(slot==4)want={4,0,110,210,310,800};
                        if(slot==12)want={12,0,120,220,320,700};
                        assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want);
                        OriginalNpcValue got{};
                        const bool has=bool(newNpcBits&(uint32_t(1)<<slot));
                        assert(npcs.Read(slot,checkedAt,got)==has);
                        if(has){assert(got==want);++patchNpcRows;}
                    }
                    const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                        ticket,key,guestScene,barrier,guest,npcs,motionGates[self],
                        motionPools[self],motionIdentities[self],true,true,checkedAt);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        !clip.display.movedMask&&clip.display.current.ticket==ticket&&
                        clip.display.current.self==self&&clip.display.current.sourceTick==patchTick&&
                        clip.display.current.receiptMs==old.receiptMs&&
                        clip.display.current.localLifetime==old.localLifetime&&
                        clip.display.current.visibleMask==visible);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=bool(visible&(1u<<(id-1)));
                        assert(clip.desiredClip[id]==(has?((id==1||id==lossFocus)?2u:1u):0u));
                        if(!has){
                            assert(!model->allies[id].id&&!display.battle.allies[id].id&&
                                !clip.display.current.bodies[id].id);
                            continue;
                        }
                        const auto& row=old.bodies[id];
                        OriginalHostAvatar got{};
                        assert(guest.ReadRemote(id,checkedAt,got)&&
                            model->allies[id]==got&&display.battle.allies[id]==got&&
                            got.x==row.xCm&&got.y==row.yCm&&got.z==row.zCm&&
                            got.yaw==row.yawCentiDeg&&got.flags==row.flags&&
                            SameBodyDisplayAssignment(clip.display.current.bodies[id],row)&&
                            SameBodyDisplayPose(clip.display.current.bodies[id],row));
                        ++patchBodyRows;
                    }
                    ++patchPolls;
                    if(!step&&slow)++patchHeld;
                    else if(step==1)++patchConverged;
                    else if(step==2)++patchQuiet;
                }
            }
            assert(world.worldFrames==patchWorld&&world.updates==patchUpdates&&
                latePublisher.AcceptedTick()==patchTick&&acceptedLateTick==patchTick);
            ++patchCases;

            // NPC displacement and a different NPC's health are absolute
            // values, independent of human motion and objective progress.
            // Only observers of the intermediate displacement should see
            // a positional change on its return; a skipped full frame
            // must not manufacture movement in that consumer's history.
            auto npcTravelBaseline=motionNpcs;
            constexpr uint32_t travelBit=uint32_t(1)<<4;
            constexpr uint32_t healthBit=uint32_t(1)<<12;
            for(unsigned step=0;step<3;++step){
                for(uint8_t self=2;self<=count;++self){
                    const bool skips=self==count;
                    const auto& old=motionPrevious[self];
                    const uint64_t checkedAt=old.receiptMs+7+step;
                    const uint64_t guestScene=400u+4u*stage+self;
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    const int32_t excursion[]={int32_t(ticket.scene_epoch),7,2,
                        4,160,230,370,800,0,12,120,220,320,700,0};
                    const int32_t returned[]={int32_t(ticket.scene_epoch),8,2,
                        4,110,210,310,800,0,12,120,220,320,450,0};
                    if((!step&&!skips)||step==1){
                        const auto* words=step?returned:excursion;
                        assert(npcs.IngestScoped(key,words,15,checkedAt,100)&&
                            barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                        npcTravelBaseline[self-2]=npcs;++npcTravelAccepted;
                    }
                    const uint32_t wantTick=step?8u:(skips?6u:7u);
                    const uint64_t npcDeadline=step?old.receiptMs+108:
                        (skips?battleReceipts[self].receiptMs+110:old.receiptMs+107);
                    const uint32_t changed=step==2?0u:(step==1?
                        (healthBit|(skips?0u:travelBit)):(skips?0u:travelBit));
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    assert(guest.Tick()==patchTick&&guest.Fresh(old.receiptMs+80)&&
                        !guest.Fresh(old.receiptMs+81)&&
                        guest.SameAcceptedFrame(humanBaseline[self-2],checkedAt)&&
                        npcs.Tick()==wantTick&&
                        npcs.SameAcceptedFrame(npcTravelBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.MatchesForApplication(key,guestScene,guest,npcs,checkedAt));
                    GuestSceneDisplayFrame display{};
                    assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                        ticket,&*secondObjectives,progressScope,progressIds,key,guestScene,
                        barrier,guest,npcs,[&]()noexcept{return checkedAt;},display)&&
                        display.battle.visible&&!display.battle.replaceAll&&
                        display.battle.scope==progressScope&&
                        SameOriginalGuestCanonicalScope(display.battle.launch,key)&&
                        display.battle.humanTick==patchTick&&display.battle.npcTick==wantTick&&
                        display.battle.allyMask==visible&&!display.battle.allyChangedMask&&
                        display.battle.npcMask==newNpcBits&&display.battle.npcChangedMask==changed&&
                        display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                        !display.objectives.update.replaceAll&&display.objectives.update.rows.empty()&&
                        display.objectives.update.humanTick==patchTick&&
                        display.objectives.update.npcTick==wantTick&&
                        display.objectiveRows.size()==secondValues.size());
                    assert(rosterModels[self-2].Install(display));
                    const auto model=rosterModels[self-2].ReadInstalled();
                    assert(model&&model->visible&&model->scope==progressScope&&
                        SameOriginalGuestCanonicalScope(model->launch,key)&&
                        model->humanTick==patchTick&&model->npcTick==wantTick&&
                        model->allyMask==visible&&model->npcMask==newNpcBits&&
                        model->objectives.size()==secondValues.size());
                    for(size_t i=0;i<secondValues.size();++i){
                        assert(model->objectives[i]==secondValues[i]&&
                            display.objectiveRows[i]==secondValues[i]);
                        ++npcTravelObjectives;
                    }
                    for(uint8_t slot=0;slot<32;++slot){
                        OriginalNpcValue want{};
                        if(slot==4)want=wantTick==7?(OriginalNpcValue{4,0,160,230,370,800}):
                            (OriginalNpcValue{4,0,110,210,310,800});
                        if(slot==12)want={12,0,120,220,320,step?450:700};
                        assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want);
                        OriginalNpcValue got{};
                        const uint32_t bit=uint32_t(1)<<slot;
                        const bool has=bool(newNpcBits&bit);
                        assert(npcs.Read(slot,checkedAt,got)==has);
                        if(has){assert(got==want);++npcTravelRows;}
                        if(changed&bit)++npcTravelChanged;
                    }
                    const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                        ticket,key,guestScene,barrier,guest,npcs,motionGates[self],
                        motionPools[self],motionIdentities[self],true,true,checkedAt);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        !clip.display.movedMask&&clip.display.current.ticket==ticket&&
                        clip.display.current.self==self&&clip.display.current.sourceTick==patchTick&&
                        clip.display.current.receiptMs==old.receiptMs&&
                        clip.display.current.localLifetime==old.localLifetime&&
                        clip.display.current.visibleMask==visible);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=bool(visible&(1u<<(id-1)));
                        assert(clip.desiredClip[id]==(has?((id==1||id==lossFocus)?2u:1u):0u));
                        if(!has){
                            assert(!model->allies[id].id&&!display.battle.allies[id].id&&
                                !clip.display.current.bodies[id].id);
                            continue;
                        }
                        const auto& row=old.bodies[id];
                        OriginalHostAvatar got{};
                        assert(guest.ReadRemote(id,checkedAt,got)&&model->allies[id]==got&&
                            display.battle.allies[id]==got&&got.x==row.xCm&&got.y==row.yCm&&
                            got.z==row.zCm&&got.yaw==row.yawCentiDeg&&got.flags==row.flags&&
                            SameBodyDisplayAssignment(clip.display.current.bodies[id],row)&&
                            SameBodyDisplayPose(clip.display.current.bodies[id],row));
                        ++npcTravelBodies;
                    }
                    ++npcTravelPolls;
                    if(!step&&skips)++npcTravelHeld;
                    else if(step==1){
                        if(skips)++npcTravelSkipped;else ++npcTravelReturned;
                    }else if(step==2)++npcTravelQuiet;
                }
            }
            assert(world.worldFrames==patchWorld&&world.updates==patchUpdates&&
                latePublisher.AcceptedTick()==patchTick&&acceptedLateTick==patchTick);
            ++npcTravelCases;

            // Distinct, valid NPC ticks can carry exactly the same full
            // table. They refresh only their own receive budget, not
            // absolute display rows, the human source, or objective age.
            // Deliberately use a short remaining receive budget for the
            // new frames, including one handoff at its inclusive limit.
            auto cadenceBaseline=motionNpcs;
            auto cadenceValues=secondValues;
            cadenceValues[1].counter+=2;
            const auto cadenceProgress=CaptureCommittedHostObjectives(host,ticket,
                progressScope,cadenceValues);
            assert(cadenceProgress&&cadenceProgress->scope==progressScope&&
                cadenceProgress->records!=secondObjectives->records);
            ++npcCadenceCaptures;
            constexpr std::array<uint64_t,5> cadenceOffsets{10,16,22,24,25};
            for(unsigned step=0;step<cadenceOffsets.size();++step){
                for(uint8_t self=2;self<=count;++self){
                    const bool slow=self==count;
                    const bool advanceNpc=slow?(step==1||step==3):(step==0||step==2);
                    const auto& old=motionPrevious[self];
                    const uint64_t checkedAt=old.receiptMs+cadenceOffsets[step];
                    const uint64_t guestScene=400u+4u*stage+self;
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    const uint32_t wantTick=slow?(step==0?8u:(step<3?9u:10u)):
                        (step<2?9u:10u);
                    const uint64_t npcDeadline=old.receiptMs+
                        (slow?(step==0?108u:(step<3?28u:36u)):(step<2?22u:34u));
                    if(advanceNpc){
                        const auto previous=npcs;
                        assert(previous.Fresh(checkedAt)&&
                            previous.SameAcceptedFrame(cadenceBaseline[self-2],checkedAt));
                        if(!slow&&step==2){
                            assert(previous.Fresh(checkedAt)&&!previous.Fresh(checkedAt+1));
                            ++npcCadenceBoundary;
                        }
                        const int32_t identical[]={int32_t(ticket.scene_epoch),int32_t(wantTick),2,
                            4,110,210,310,800,0,12,120,220,320,450,0};
                        assert(npcs.IngestScoped(key,identical,15,checkedAt,12)&&
                            !npcs.SameAcceptedFrame(previous,checkedAt)&&
                            barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                        cadenceBaseline[self-2]=npcs;++npcCadenceAccepted;
                    }else ++npcCadenceHeld;
                    const bool newObjective=slow||step>=1;
                    const bool objectiveChanged=slow?step==0:step==1;
                    const auto& chosen=newObjective?*cadenceProgress:*secondObjectives;
                    const auto& values=newObjective?cadenceValues:secondValues;
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    assert(guest.Tick()==patchTick&&guest.Fresh(old.receiptMs+80)&&
                        !guest.Fresh(old.receiptMs+81)&&
                        guest.SameAcceptedFrame(humanBaseline[self-2],checkedAt)&&
                        npcs.Tick()==wantTick&&
                        npcs.SameAcceptedFrame(cadenceBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.MatchesForApplication(key,guestScene,guest,npcs,checkedAt));
                    GuestSceneDisplayFrame display{};
                    assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                        ticket,&chosen,progressScope,progressIds,key,guestScene,
                        barrier,guest,npcs,[&]()noexcept{return checkedAt;},display)&&
                        display.battle.visible&&!display.battle.replaceAll&&
                        display.battle.scope==progressScope&&
                        SameOriginalGuestCanonicalScope(display.battle.launch,key)&&
                        display.battle.humanTick==patchTick&&display.battle.npcTick==wantTick&&
                        display.battle.allyMask==visible&&!display.battle.allyChangedMask&&
                        display.battle.npcMask==newNpcBits&&!display.battle.npcChangedMask&&
                        display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                        !display.objectives.update.replaceAll&&
                        display.objectives.update.scope==progressScope&&
                        display.objectives.update.humanTick==patchTick&&
                        display.objectives.update.npcTick==wantTick&&
                        display.objectives.update.rows.size()==(objectiveChanged?1u:0u)&&
                        display.objectiveRows.size()==values.size());
                    if(objectiveChanged){
                        assert(display.objectives.update.rows[0].row==1&&
                            display.objectives.update.rows[0].value==values[1]);
                        ++npcCadencePatches;
                    }
                    assert(rosterModels[self-2].Install(display));
                    const auto model=rosterModels[self-2].ReadInstalled();
                    assert(model&&model->visible&&model->scope==progressScope&&
                        SameOriginalGuestCanonicalScope(model->launch,key)&&
                        model->humanTick==patchTick&&model->npcTick==wantTick&&
                        model->allyMask==visible&&model->npcMask==newNpcBits&&
                        model->objectives.size()==values.size());
                    for(size_t i=0;i<values.size();++i){
                        assert(model->objectives[i]==values[i]&&display.objectiveRows[i]==values[i]);
                        ++npcCadenceObjectives;
                    }
                    for(uint8_t slot=0;slot<32;++slot){
                        OriginalNpcValue want{};
                        if(slot==4)want={4,0,110,210,310,800};
                        if(slot==12)want={12,0,120,220,320,450};
                        assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want);
                        OriginalNpcValue got{};
                        const bool has=bool(newNpcBits&(uint32_t(1)<<slot));
                        assert(npcs.Read(slot,checkedAt,got)==has);
                        if(has){assert(got==want);++npcCadenceRows;}
                    }
                    const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                        ticket,key,guestScene,barrier,guest,npcs,motionGates[self],
                        motionPools[self],motionIdentities[self],true,true,checkedAt);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        !clip.display.movedMask&&clip.display.current.ticket==ticket&&
                        clip.display.current.self==self&&clip.display.current.sourceTick==patchTick&&
                        clip.display.current.receiptMs==old.receiptMs&&
                        clip.display.current.localLifetime==old.localLifetime&&
                        clip.display.current.visibleMask==visible);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=bool(visible&(1u<<(id-1)));
                        assert(clip.desiredClip[id]==(has?((id==1||id==lossFocus)?2u:1u):0u));
                        if(!has){
                            assert(!model->allies[id].id&&!display.battle.allies[id].id&&
                                !clip.display.current.bodies[id].id);
                            continue;
                        }
                        const auto& row=old.bodies[id];
                        OriginalHostAvatar got{};
                        assert(guest.ReadRemote(id,checkedAt,got)&&model->allies[id]==got&&
                            display.battle.allies[id]==got&&got.x==row.xCm&&got.y==row.yCm&&
                            got.z==row.zCm&&got.yaw==row.yawCentiDeg&&got.flags==row.flags&&
                            SameBodyDisplayAssignment(clip.display.current.bodies[id],row)&&
                            SameBodyDisplayPose(clip.display.current.bodies[id],row));
                        ++npcCadenceBodies;
                    }
                    ++npcCadencePolls;
                    if(step==4)++npcCadenceQuiet;
                }
            }
            assert(world.worldFrames==patchWorld&&world.updates==patchUpdates&&
                latePublisher.AcceptedTick()==patchTick&&acceptedLateTick==patchTick);
            ++npcCadenceCases;

            // New accepted human frames with identical full poses still
            // advance the per-recipient idle hysteresis. One recipient
            // skips the first stationary frame; repeated UI reads cannot
            // substitute for the missing observation. Keep the current
            // NPC table and progress selection unchanged.
            const auto stationaryStart=motionPrevious;
            now+=25;
            for(unsigned round=0;round<3;++round){
                advance();
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;for(auto word:prefix)words[at++]=word;
                for(uint8_t id=2;id<=count;++id){
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        0,0,int16_t(500*id),0,0,0};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto word:row)words[at++]=word;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    unsigned(count-1));
                const auto beforeX=world.x,beforeY=world.y;
                // P1 also remains stationary in the independently sampled world.
                const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,time);
                assert(batch);check(*batch,expected,frame);
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&*batch;++world.worldFrames;
                const auto updated=scheduler.TickHumans(io,frame);
                world.batch=nullptr;
                assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                    world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]&&
                    world.x[1]==beforeX[1]&&world.y[1]==beforeY[1]);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]==beforeX[id]&&world.y[id]==beforeY[id]);
                    ++stationaryCadenceVisits;
                }
                std::array<HostWorldReadbackRow,4> rows{};
                for(uint8_t id=1;id<=count;++id)
                    rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                        {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,true,lateGenerations,
                    std::span<const HostWorldReadbackRow>(rows.data(),count));
                assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                for(uint8_t id=1;id<=count;++id){
                    const OriginalHostAvatar want{id,world.x[id],world.y[id],localZ[id],
                        localYaw[id],localFlags[id]};
                    assert(captured->humans[id]==want);++stationaryCadenceCaptures;
                }
                const uint64_t capturedAt=now;
                unsigned offers=0;
                const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                            uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                            revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return capturedAt+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                            proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                            proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                    });
                assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                ++acceptedLateTick;++stationaryCadenceFrames;
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                assert(hostSample&&hostSample->receiptMs==capturedAt&&hostSample->tick==acceptedLateTick);
                PuppetPoseBatch hostPinned{};
                assert(reboundGate.AcceptContinuing(reboundPool,reboundIds,*hostSample,
                    capturedAt+2,hostPinned)&&!reboundGate.Invalidated()&&localGate.Invalidated());
                const auto hostOld=reboundPrevious;
                for(unsigned repeat=0;repeat<2;++repeat){
                    const auto body=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                        reboundGate,reboundPool,reboundIds,true,true,true,capturedAt+2+repeat);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipHost.Poll(ticket,1,reboundLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        !clip.display.movedMask&&
                        clip.display.current.ticket==ticket&&clip.display.current.self==1&&
                        clip.display.current.sourceTick==acceptedLateTick&&
                        clip.display.current.receiptMs==capturedAt&&
                        clip.display.current.localLifetime==reboundLifetime&&
                        clip.display.current.visibleMask==remote&&!clip.display.current.bodies[1].id);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=id>=2&&id<=count;
                        assert(clip.desiredClip[id]==(has?(!round&&id==lossFocus?2u:1u):0u));
                        if(!has){assert(!clip.display.current.bodies[id].id);continue;}
                        const auto& row=clip.display.current.bodies[id];
                        const auto& want=captured->humans[id];
                        assert(SameBodyDisplayAssignment(row,hostOld.bodies[id])&&
                            SameBodyDisplayPose(row,hostOld.bodies[id])&&
                            row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                        ++stationaryCadenceHostRows;
                    }
                    reboundPrevious=clip.display.current;++stationaryCadenceHostPolls;
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& view=accepted->views.guests[self-2];
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    auto& gate=motionGates[self];
                    const auto& pool=motionPools[self];const auto& ids=motionIdentities[self];
                    const auto old=motionPrevious[self];
                    const bool slow=self==count,skips=slow&&!round;
                    const uint64_t arrival=capturedAt+1000u*self,checkedAt=arrival+2;
                    const uint64_t receipt=skips?old.receiptMs:arrival;
                    const uint32_t wantTick=skips?patchTick:acceptedLateTick;
                    const uint64_t guestScene=400u+4u*stage+self;
                    const uint64_t npcDeadline=stationaryStart[self].receiptMs+(slow?36u:34u);
                    assert(checkedAt==stationaryStart[self].receiptMs+29+2*round);
                    if(skips){
                        assert(guest.SameAcceptedFrame(humanBaseline[self-2],checkedAt));
                        ++stationaryCadenceSkipped;
                    }else{
                        const auto sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                            ticket,key,true,guest,std::span<const int32_t>(view.words.data(),view.count),
                            receipt,80,[&]()noexcept{return checkedAt;});
                        assert(sample&&sample->tick==wantTick&&sample->receiptMs==receipt&&
                            barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                        PuppetPoseBatch pinned{};
                        assert(gate.AcceptContinuing(pool,ids,*sample,checkedAt,pinned)&&!gate.Invalidated());
                        ++stationaryCadenceAccepted;
                    }
                    assert(guest.Tick()==wantTick&&guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81)&&
                        npcs.Tick()==10&&npcs.SameAcceptedFrame(cadenceBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.MatchesForApplication(key,guestScene,guest,npcs,checkedAt));
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    const bool walking=slow?round<2:round==0;
                    for(unsigned repeat=0;repeat<2;++repeat){
                        const uint64_t pollAt=checkedAt+repeat;
                        GuestSceneDisplayFrame display{};
                        assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                            ticket,&*cadenceProgress,progressScope,progressIds,key,guestScene,
                            barrier,guest,npcs,[&]()noexcept{return pollAt;},display)&&
                            display.battle.visible&&!display.battle.replaceAll&&
                            display.battle.humanTick==wantTick&&display.battle.npcTick==10&&
                            display.battle.allyMask==visible&&
                            !display.battle.allyChangedMask&&
                            display.battle.npcMask==newNpcBits&&!display.battle.npcChangedMask&&
                            display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                            !display.objectives.update.replaceAll&&display.objectives.update.rows.empty());
                        assert(rosterModels[self-2].Install(display));
                        const auto model=rosterModels[self-2].ReadInstalled();
                        assert(model&&model->visible&&model->scope==progressScope&&
                            SameOriginalGuestCanonicalScope(model->launch,key)&&
                            model->humanTick==wantTick&&model->npcTick==10&&
                            model->allyMask==visible&&model->npcMask==newNpcBits&&
                            model->objectives.size()==cadenceValues.size()&&
                            display.objectiveRows.size()==cadenceValues.size());
                        for(size_t i=0;i<cadenceValues.size();++i){
                            assert(model->objectives[i]==cadenceValues[i]&&display.objectiveRows[i]==cadenceValues[i]);
                            ++stationaryCadenceObjectiveRows;
                        }
                        for(uint8_t slot=0;slot<32;++slot){
                            OriginalNpcValue want{};
                            if(slot==4)want={4,0,110,210,310,800};
                            if(slot==12)want={12,0,120,220,320,450};
                            assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want);
                            OriginalNpcValue got{};
                            const bool has=bool(newNpcBits&(uint32_t(1)<<slot));
                            assert(npcs.Read(slot,pollAt,got)==has);
                            if(has){assert(got==want);++stationaryCadenceNpcRows;}
                        }
                        const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                            ticket,key,guestScene,barrier,guest,npcs,gate,pool,ids,true,true,pollAt);
                        CommittedBodyMotionDisplayState clip{};
                        assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                            !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                            !clip.display.movedMask&&
                            clip.display.current.ticket==ticket&&clip.display.current.self==self&&
                            clip.display.current.sourceTick==wantTick&&
                            clip.display.current.receiptMs==receipt&&
                            clip.display.current.localLifetime==old.localLifetime&&
                            clip.display.current.visibleMask==visible&&
                            npcs.SameAcceptedFrame(cadenceBaseline[self-2],pollAt));
                        for(uint8_t id=1;id<=4;++id){
                            const uint8_t bit=uint8_t(1u<<(id-1));
                            const bool has=bool(visible&bit);
                            const unsigned wantClip=has?((walking&&(id==1||id==lossFocus))?2u:1u):0u;
                            assert(clip.desiredClip[id]==wantClip);
                            if(!has){
                                assert(!model->allies[id].id&&!clip.display.current.bodies[id].id);
                                continue;
                            }
                            const auto& row=clip.display.current.bodies[id];
                            const auto& want=captured->humans[id];
                            OriginalHostAvatar got{};
                            assert(guest.ReadRemote(id,pollAt,got)&&got==want&&model->allies[id]==want&&
                                SameBodyDisplayAssignment(row,old.bodies[id])&&
                                SameBodyDisplayPose(row,old.bodies[id])&&
                                row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            ++stationaryCadenceBodyRows;
                        }
                        if(walking)++stationaryCadenceWalking;else ++stationaryCadenceIdle;
                        if(pollAt==npcDeadline)++stationaryCadenceBoundary;
                        motionPrevious[self]=clip.display.current;++stationaryCadenceGuestPolls;
                    }
                }
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==patchWorld+3&&
                acceptedLateTick==patchTick+3&&latePublisher.AcceptedTick()==acceptedLateTick);
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==patchUpdates[id]+3);
            ++stationaryCadenceCases;

            // A connected non-neutral command can have no displacement
            // in the observed world. The fixture can suppress displacement
            // for one lane; this is not a BLACK collision implementation.
            // Keep the same command on both sides of that local premise.
            const auto heldStartWorld=world.worldFrames;
            const auto heldStartTick=acceptedLateTick;
            const auto heldStartUpdates=world.updates;
            const auto heldStartBodies=motionPrevious;
            for(uint8_t self=2;self<=count;++self){
                auto& guest=lateGuests[self-2];
                auto& npcs=motionNpcs[self-2];
                auto& barrier=motionBarriers[self-2];
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                const uint64_t guestScene=400u+4u*stage+self;
                const uint64_t refreshAt=heldStartBodies[self].receiptMs+3;
                const int32_t stable[]={int32_t(ticket.scene_epoch),11,2,
                    4,110,210,310,800,0,12,120,220,320,450,0};
                assert(npcs.SameAcceptedFrame(cadenceBaseline[self-2],refreshAt)&&
                    npcs.IngestScoped(key,stable,15,refreshAt,100)&&
                    barrier.Observe(key,guestScene,guest,npcs,refreshAt));
                ++heldPoseNpcRefresh;
            }
            const auto heldNpcBaseline=motionNpcs;
            for(unsigned round=0;round<4;++round){
                world.suppressedDisplacementMask=round<2?lossBit:0;
                advance();
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;for(auto word:prefix)words[at++]=word;
                for(uint8_t id=2;id<=count;++id){
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        int16_t(id==lossFocus?150*id:0),0,int16_t(500*id),0,0,0};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto word:row)words[at++]=word;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    unsigned(count-1));
                const auto beforeX=world.x,beforeY=world.y;
                world.x[1]+=37; // independently sampled original P1 motion, never suppressed
                const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,time);
                assert(batch);check(*batch,expected,frame);
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&*batch;++world.worldFrames;
                const auto updated=scheduler.TickHumans(io,frame);
                world.batch=nullptr;
                assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                    world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]&&
                    world.x[1]==beforeX[1]+37&&world.y[1]==beforeY[1]);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]==beforeX[id]+(round<2&&id==lossFocus?0:
                            ExpandOriginalPadAxis(expected[id].x))&&
                        world.y[id]==beforeY[id]&&
                        (world.x[id]!=beforeX[id])==(round>=2&&id==lossFocus));
                    if(id==lossFocus){
                        const auto& port=batch->ports[id-2];
                        assert(port.connected&&port.sequence==expected[id].sequence&&
                            port.lx==ExpandOriginalPadAxis(expected[id].x)&&port.lx!=0);
                        if(round<2)++heldPoseBlocked;else ++heldPoseResumed;
                    }
                    ++heldPoseVisits;
                }
                std::array<HostWorldReadbackRow,4> rows{};
                for(uint8_t id=1;id<=count;++id)
                    rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                        {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,true,lateGenerations,
                    std::span<const HostWorldReadbackRow>(rows.data(),count));
                assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                for(uint8_t id=1;id<=count;++id){
                    const OriginalHostAvatar want{id,world.x[id],world.y[id],localZ[id],
                        localYaw[id],localFlags[id]};
                    assert(captured->humans[id]==want);++heldPoseCaptures;
                }
                const uint64_t capturedAt=now;
                unsigned offers=0;
                const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                            uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                            revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return capturedAt+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                            proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                            proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                    });
                assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                ++acceptedLateTick;++heldPoseFrames;
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                assert(hostSample&&hostSample->receiptMs==capturedAt&&hostSample->tick==acceptedLateTick);
                PuppetPoseBatch hostPinned{};
                assert(reboundGate.AcceptContinuing(reboundPool,reboundIds,*hostSample,
                    capturedAt+2,hostPinned)&&!reboundGate.Invalidated()&&localGate.Invalidated());
                const auto hostOld=reboundPrevious;
                for(unsigned repeat=0;repeat<2;++repeat){
                    const auto body=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                        reboundGate,reboundPool,reboundIds,true,true,true,capturedAt+2+repeat);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipHost.Poll(ticket,1,reboundLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        clip.display.movedMask==(repeat||round<2?0:lossBit)&&
                        clip.display.current.ticket==ticket&&clip.display.current.self==1&&
                        clip.display.current.sourceTick==acceptedLateTick&&
                        clip.display.current.receiptMs==capturedAt&&
                        clip.display.current.localLifetime==reboundLifetime&&
                        clip.display.current.visibleMask==remote&&!clip.display.current.bodies[1].id);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=id>=2&&id<=count;
                        assert(clip.desiredClip[id]==(has?(round==3&&id==lossFocus?2u:1u):0u));
                        if(!has){assert(!clip.display.current.bodies[id].id);continue;}
                        const auto& row=clip.display.current.bodies[id];
                        const auto& want=captured->humans[id];
                        assert(SameBodyDisplayAssignment(row,hostOld.bodies[id])&&
                            (!SameBodyDisplayPose(row,hostOld.bodies[id]))==(round>=2&&id==lossFocus)&&
                            row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                        ++heldPoseHostRows;
                    }
                    reboundPrevious=clip.display.current;++heldPoseHostPolls;
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& view=accepted->views.guests[self-2];
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    auto& gate=motionGates[self];
                    const auto& pool=motionPools[self];const auto& ids=motionIdentities[self];
                    const auto old=motionPrevious[self];
                    const uint64_t receipt=capturedAt+1000u*self,checkedAt=receipt+2;
                    const uint64_t guestScene=400u+4u*stage+self;
                    const uint64_t npcDeadline=heldStartBodies[self].receiptMs+103;
                    const auto sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                        ticket,key,true,guest,std::span<const int32_t>(view.words.data(),view.count),
                        receipt,80,[&]()noexcept{return checkedAt;});
                    assert(sample&&sample->tick==acceptedLateTick&&sample->receiptMs==receipt&&
                        guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81)&&
                        npcs.Tick()==11&&npcs.SameAcceptedFrame(heldNpcBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                    PuppetPoseBatch pinned{};
                    assert(gate.AcceptContinuing(pool,ids,*sample,checkedAt,pinned)&&!gate.Invalidated());
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    const uint8_t moved=uint8_t((1u|(round>=2?lossBit:0u))&visible);
                    for(unsigned repeat=0;repeat<2;++repeat){
                        const uint64_t pollAt=checkedAt+repeat;
                        GuestSceneDisplayFrame display{};
                        assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                            ticket,&*cadenceProgress,progressScope,progressIds,key,guestScene,
                            barrier,guest,npcs,[&]()noexcept{return pollAt;},display)&&
                            display.battle.visible&&!display.battle.replaceAll&&
                            display.battle.humanTick==acceptedLateTick&&display.battle.npcTick==11&&
                            display.battle.allyMask==visible&&
                            display.battle.allyChangedMask==(repeat?0:moved)&&
                            display.battle.npcMask==newNpcBits&&!display.battle.npcChangedMask&&
                            display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                            !display.objectives.update.replaceAll&&display.objectives.update.rows.empty());
                        assert(rosterModels[self-2].Install(display));
                        const auto model=rosterModels[self-2].ReadInstalled();
                        assert(model&&model->visible&&model->scope==progressScope&&
                            SameOriginalGuestCanonicalScope(model->launch,key)&&
                            model->humanTick==acceptedLateTick&&model->npcTick==11&&
                            model->allyMask==visible&&model->npcMask==newNpcBits&&
                            model->objectives.size()==cadenceValues.size()&&
                            display.objectiveRows.size()==cadenceValues.size());
                        for(size_t i=0;i<cadenceValues.size();++i){
                            assert(model->objectives[i]==cadenceValues[i]&&display.objectiveRows[i]==cadenceValues[i]);
                            ++heldPoseObjectiveRows;
                        }
                        for(uint8_t slot=0;slot<32;++slot){
                            OriginalNpcValue want{};
                            if(slot==4)want={4,0,110,210,310,800};
                            if(slot==12)want={12,0,120,220,320,450};
                            assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want);
                            OriginalNpcValue got{};
                            const bool has=bool(newNpcBits&(uint32_t(1)<<slot));
                            assert(npcs.Read(slot,pollAt,got)==has);
                            if(has){assert(got==want);++heldPoseNpcRows;}
                        }
                        const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                            ticket,key,guestScene,barrier,guest,npcs,gate,pool,ids,true,true,pollAt);
                        CommittedBodyMotionDisplayState clip{};
                        assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                            !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                            clip.display.movedMask==(repeat?0:moved)&&
                            clip.display.current.ticket==ticket&&clip.display.current.self==self&&
                            clip.display.current.sourceTick==acceptedLateTick&&
                            clip.display.current.receiptMs==receipt&&
                            clip.display.current.localLifetime==old.localLifetime&&
                            clip.display.current.visibleMask==visible&&
                            npcs.SameAcceptedFrame(heldNpcBaseline[self-2],pollAt));
                        for(uint8_t id=1;id<=4;++id){
                            const uint8_t bit=uint8_t(1u<<(id-1));
                            const bool has=bool(visible&bit);
                            const unsigned wantClip=has?(((round>=1&&id==1)||(round==3&&id==lossFocus))?2u:1u):0u;
                            assert(clip.desiredClip[id]==wantClip);
                            if(!has){
                                assert(!model->allies[id].id&&!clip.display.current.bodies[id].id);
                                continue;
                            }
                            const auto& row=clip.display.current.bodies[id];
                            const auto& want=captured->humans[id];
                            OriginalHostAvatar got{};
                            assert(guest.ReadRemote(id,pollAt,got)&&got==want&&model->allies[id]==want&&
                                SameBodyDisplayAssignment(row,old.bodies[id])&&
                                (!SameBodyDisplayPose(row,old.bodies[id]))==bool(moved&bit)&&
                                row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            ++heldPoseBodyRows;
                        }
                        motionPrevious[self]=clip.display.current;++heldPoseGuestPolls;
                    }
                }
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==heldStartWorld+4&&
                acceptedLateTick==heldStartTick+4&&!world.suppressedDisplacementMask&&latePublisher.AcceptedTick()==acceptedLateTick);
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==heldStartUpdates[id]+4);
            ++heldPoseCases;

            // Independent world observations may differ from pad intent.
            // The preceding fixture suppressed displacement on a nonzero
            // command. Here all commands are explicitly connected neutral,
            // yet independently supplied post-update observations move one
            // guest in X and, where present, another guest in Z. This is a
            // fixture premise, not a collision, recoil or physics adapter.
            const auto passiveStartWorld=world.worldFrames;
            const auto passiveStartTick=acceptedLateTick;
            const auto passiveStartUpdates=world.updates;
            const uint8_t other=count>2?(lossFocus==2?3:2):0;
            const uint8_t otherBit=other?uint8_t(1u<<(other-1)):0;
            const uint8_t passiveMask=uint8_t(lossBit|otherBit);
            for(unsigned round=0;round<2;++round){
                advance();
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;for(auto word:prefix)words[at++]=word;
                for(uint8_t id=2;id<=count;++id){
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        0,0,int16_t(500*id),0,0,0};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto word:row)words[at++]=word;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    unsigned(count-1));
                const auto beforeX=world.x,beforeY=world.y,beforeZ=localZ;
                assert(!world.suppressedDisplacementMask);
                const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,time);
                assert(batch);check(*batch,expected,frame);
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&*batch;++world.worldFrames;
                const auto updated=scheduler.TickHumans(io,frame);
                world.batch=nullptr;
                assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                    world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]&&
                    world.x[1]==beforeX[1]&&world.y[1]==beforeY[1]);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]==beforeX[id]&&world.y[id]==beforeY[id]);
                    const auto& port=batch->ports[id-2];
                    assert(port.connected&&port.sequence==expected[id].sequence&&
                        !port.lx&&!port.ly&&!port.rx&&!port.ry&&
                        !port.analog[0]&&!port.analog[7]);
                    ++passivePoseVisits;
                }
                // Independent post-update sample, after the neutral pad
                // visits and restoration of P1, before host capture.
                assert(world.x==beforeX&&world.y==beforeY&&localZ==beforeZ);
                world.x[lossFocus]-=41;++passivePoseFocus;
                if(other){localZ[other]+=43;++passivePoseOther;}
                for(uint8_t id=1;id<=count;++id){
                    assert(world.x[id]==beforeX[id]-(id==lossFocus?41:0)&&
                        world.y[id]==beforeY[id]&&
                        localZ[id]==beforeZ[id]+(id==other?43:0));
                }
                std::array<HostWorldReadbackRow,4> rows{};
                for(uint8_t id=1;id<=count;++id)
                    rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                        {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,true,lateGenerations,
                    std::span<const HostWorldReadbackRow>(rows.data(),count));
                assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                for(uint8_t id=1;id<=count;++id){
                    const OriginalHostAvatar want{id,world.x[id],world.y[id],localZ[id],
                        localYaw[id],localFlags[id]};
                    assert(captured->humans[id]==want);++passivePoseCaptures;
                }
                const uint64_t capturedAt=now;
                unsigned offers=0;
                const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                            uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                            revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return capturedAt+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                            proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                            proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                    });
                assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                ++acceptedLateTick;++passivePoseFrames;
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                assert(hostSample&&hostSample->receiptMs==capturedAt&&hostSample->tick==acceptedLateTick);
                PuppetPoseBatch hostPinned{};
                assert(reboundGate.AcceptContinuing(reboundPool,reboundIds,*hostSample,
                    capturedAt+2,hostPinned)&&!reboundGate.Invalidated()&&localGate.Invalidated());
                const auto hostOld=reboundPrevious;
                for(unsigned repeat=0;repeat<2;++repeat){
                    const auto body=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                        reboundGate,reboundPool,reboundIds,true,true,true,capturedAt+2+repeat);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipHost.Poll(ticket,1,reboundLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        clip.display.movedMask==(repeat?0:passiveMask)&&
                        clip.display.current.ticket==ticket&&clip.display.current.self==1&&
                        clip.display.current.sourceTick==acceptedLateTick&&
                        clip.display.current.receiptMs==capturedAt&&
                        clip.display.current.localLifetime==reboundLifetime&&
                        clip.display.current.visibleMask==remote&&!clip.display.current.bodies[1].id);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=id>=2&&id<=count;
                        assert(clip.desiredClip[id]==(has?((id==lossFocus||(round&&id==other))?2u:1u):0u));
                        if(!has){assert(!clip.display.current.bodies[id].id);continue;}
                        const auto& row=clip.display.current.bodies[id];
                        const auto& want=captured->humans[id];
                        assert(SameBodyDisplayAssignment(row,hostOld.bodies[id])&&
                            (!SameBodyDisplayPose(row,hostOld.bodies[id]))==bool(passiveMask&(1u<<(id-1)))&&
                            row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                        ++passivePoseHostRows;
                    }
                    reboundPrevious=clip.display.current;++passivePoseHostPolls;
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& view=accepted->views.guests[self-2];
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    auto& gate=motionGates[self];
                    const auto& pool=motionPools[self];const auto& ids=motionIdentities[self];
                    const auto old=motionPrevious[self];
                    const uint64_t receipt=capturedAt+1000u*self,checkedAt=receipt+2;
                    const uint64_t guestScene=400u+4u*stage+self;
                    const uint64_t npcDeadline=heldStartBodies[self].receiptMs+103;
                    const auto sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                        ticket,key,true,guest,std::span<const int32_t>(view.words.data(),view.count),
                        receipt,80,[&]()noexcept{return checkedAt;});
                    assert(sample&&sample->tick==acceptedLateTick&&sample->receiptMs==receipt&&
                        guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81)&&
                        npcs.Tick()==11&&npcs.SameAcceptedFrame(heldNpcBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                    PuppetPoseBatch pinned{};
                    assert(gate.AcceptContinuing(pool,ids,*sample,checkedAt,pinned)&&!gate.Invalidated());
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    const uint8_t moved=uint8_t(passiveMask&visible);
                    for(unsigned repeat=0;repeat<2;++repeat){
                        const uint64_t pollAt=checkedAt+repeat;
                        GuestSceneDisplayFrame display{};
                        assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                            ticket,&*cadenceProgress,progressScope,progressIds,key,guestScene,
                            barrier,guest,npcs,[&]()noexcept{return pollAt;},display)&&
                            display.battle.visible&&!display.battle.replaceAll&&
                            display.battle.humanTick==acceptedLateTick&&display.battle.npcTick==11&&
                            display.battle.allyMask==visible&&
                            display.battle.allyChangedMask==(repeat?0:moved)&&
                            display.battle.npcMask==newNpcBits&&!display.battle.npcChangedMask&&
                            display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                            !display.objectives.update.replaceAll&&display.objectives.update.rows.empty());
                        assert(rosterModels[self-2].Install(display));
                        const auto model=rosterModels[self-2].ReadInstalled();
                        assert(model&&model->visible&&model->scope==progressScope&&
                            SameOriginalGuestCanonicalScope(model->launch,key)&&
                            model->humanTick==acceptedLateTick&&model->npcTick==11&&
                            model->allyMask==visible&&model->npcMask==newNpcBits&&
                            model->objectives.size()==cadenceValues.size()&&
                            display.objectiveRows.size()==cadenceValues.size());
                        for(size_t i=0;i<cadenceValues.size();++i){
                            assert(model->objectives[i]==cadenceValues[i]&&display.objectiveRows[i]==cadenceValues[i]);
                            ++passivePoseObjectiveRows;
                        }
                        for(uint8_t slot=0;slot<32;++slot){
                            OriginalNpcValue want{};
                            if(slot==4)want={4,0,110,210,310,800};
                            if(slot==12)want={12,0,120,220,320,450};
                            assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want);
                            OriginalNpcValue got{};
                            const bool has=bool(newNpcBits&(uint32_t(1)<<slot));
                            assert(npcs.Read(slot,pollAt,got)==has);
                            if(has){assert(got==want);++passivePoseNpcRows;}
                        }
                        const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                            ticket,key,guestScene,barrier,guest,npcs,gate,pool,ids,true,true,pollAt);
                        CommittedBodyMotionDisplayState clip{};
                        assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                            !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                            clip.display.movedMask==(repeat?0:moved)&&
                            clip.display.current.ticket==ticket&&clip.display.current.self==self&&
                            clip.display.current.sourceTick==acceptedLateTick&&
                            clip.display.current.receiptMs==receipt&&
                            clip.display.current.localLifetime==old.localLifetime&&
                            clip.display.current.visibleMask==visible&&
                            npcs.SameAcceptedFrame(heldNpcBaseline[self-2],pollAt));
                        for(uint8_t id=1;id<=4;++id){
                            const uint8_t bit=uint8_t(1u<<(id-1));
                            const bool has=bool(visible&bit);
                            const unsigned wantClip=has?((id==lossFocus||(!round&&id==1)||(round&&id==other))?2u:1u):0u;
                            assert(clip.desiredClip[id]==wantClip);
                            if(!has){
                                assert(!model->allies[id].id&&!clip.display.current.bodies[id].id);
                                continue;
                            }
                            const auto& row=clip.display.current.bodies[id];
                            const auto& want=captured->humans[id];
                            OriginalHostAvatar got{};
                            assert(guest.ReadRemote(id,pollAt,got)&&got==want&&model->allies[id]==want&&
                                SameBodyDisplayAssignment(row,old.bodies[id])&&
                                (!SameBodyDisplayPose(row,old.bodies[id]))==bool(moved&bit)&&
                                row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            ++passivePoseBodyRows;
                        }
                        motionPrevious[self]=clip.display.current;++passivePoseGuestPolls;
                    }
                }
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==passiveStartWorld+2&&
                acceptedLateTick==passiveStartTick+2&&!world.suppressedDisplacementMask&&latePublisher.AcceptedTick()==acceptedLateTick);
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==passiveStartUpdates[id]+2);
            ++passivePoseCases;

            // Same absolute endpoint, distinct accepted movement history.
            // The last guest locally skips the first published observation.
            // All connected commands stay neutral; P1 readback is synthetic.
            const auto excursionStartWorld=world.worldFrames;
            const auto excursionStartTick=acceptedLateTick;
            const auto excursionStartUpdates=world.updates;
            const auto excursionStartX=world.x;
            const auto excursionBaseline=lateGuests;
            for(unsigned round=0;round<2;++round){
                advance();
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;for(auto word:prefix)words[at++]=word;
                for(uint8_t id=2;id<=count;++id){
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        0,0,int16_t(500*id),0,0,0};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto word:row)words[at++]=word;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    unsigned(count-1));
                const auto beforeX=world.x,beforeY=world.y,beforeZ=localZ;
                assert(!world.suppressedDisplacementMask);
                const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,time);
                assert(batch);check(*batch,expected,frame);
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&*batch;++world.worldFrames;
                const auto updated=scheduler.TickHumans(io,frame);
                world.batch=nullptr;
                assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                    world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]&&
                    world.x[1]==beforeX[1]&&world.y[1]==beforeY[1]);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]==beforeX[id]&&world.y[id]==beforeY[id]);
                    const auto& port=batch->ports[id-2];
                    assert(port.connected&&port.sequence==expected[id].sequence&&
                        !port.lx&&!port.ly&&!port.rx&&!port.ry&&
                        !port.analog[0]&&!port.analog[7]);
                    ++excursionClipVisits;
                }
                // Independent post-update sample, after the neutral pad
                // visits and restoration of P1, before host capture.
                assert(world.x==beforeX&&world.y==beforeY&&localZ==beforeZ);
                world.x[1]+=(round?-47:47);
                for(uint8_t id=1;id<=count;++id){
                    assert(world.x[id]==excursionStartX[id]+(!round&&id==1?47:0)&&
                        world.y[id]==beforeY[id]&&localZ[id]==beforeZ[id]);
                }
                std::array<HostWorldReadbackRow,4> rows{};
                for(uint8_t id=1;id<=count;++id)
                    rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                        {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,true,lateGenerations,
                    std::span<const HostWorldReadbackRow>(rows.data(),count));
                assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                for(uint8_t id=1;id<=count;++id){
                    const OriginalHostAvatar want{id,world.x[id],world.y[id],localZ[id],
                        localYaw[id],localFlags[id]};
                    assert(captured->humans[id]==want);++excursionClipCaptures;
                }
                const uint64_t capturedAt=now;
                unsigned offers=0;
                const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                            uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                            revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return capturedAt+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                            proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                            proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                    });
                assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                ++acceptedLateTick;++excursionClipFrames;
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                assert(hostSample&&hostSample->receiptMs==capturedAt&&hostSample->tick==acceptedLateTick);
                PuppetPoseBatch hostPinned{};
                assert(reboundGate.AcceptContinuing(reboundPool,reboundIds,*hostSample,
                    capturedAt+2,hostPinned)&&!reboundGate.Invalidated()&&localGate.Invalidated());
                const auto hostOld=reboundPrevious;
                for(unsigned repeat=0;repeat<2;++repeat){
                    const auto body=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                        reboundGate,reboundPool,reboundIds,true,true,true,capturedAt+2+repeat);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipHost.Poll(ticket,1,reboundLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        !clip.display.movedMask&&
                        clip.display.current.ticket==ticket&&clip.display.current.self==1&&
                        clip.display.current.sourceTick==acceptedLateTick&&
                        clip.display.current.receiptMs==capturedAt&&
                        clip.display.current.localLifetime==reboundLifetime&&
                        clip.display.current.visibleMask==remote&&!clip.display.current.bodies[1].id);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=id>=2&&id<=count;
                        assert(clip.desiredClip[id]==(has?(!round&&(id==lossFocus||id==other)?2u:1u):0u));
                        if(!has){assert(!clip.display.current.bodies[id].id);continue;}
                        const auto& row=clip.display.current.bodies[id];
                        const auto& want=captured->humans[id];
                        assert(SameBodyDisplayAssignment(row,hostOld.bodies[id])&&
                            SameBodyDisplayPose(row,hostOld.bodies[id])&&
                            row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                        ++excursionClipHostRows;
                    }
                    reboundPrevious=clip.display.current;++excursionClipHostPolls;
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& view=accepted->views.guests[self-2];
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    auto& gate=motionGates[self];
                    const auto& pool=motionPools[self];const auto& ids=motionIdentities[self];
                    const auto old=motionPrevious[self];
                    const bool slow=self==count,skips=slow&&!round;
                    const uint64_t arrival=capturedAt+1000u*self,checkedAt=arrival+2;
                    const uint64_t receipt=skips?old.receiptMs:arrival;
                    const uint32_t wantTick=skips?excursionStartTick:acceptedLateTick;
                    const uint64_t guestScene=400u+4u*stage+self;
                    const uint64_t npcDeadline=heldStartBodies[self].receiptMs+103;
                    if(skips){
                        assert(guest.SameAcceptedFrame(excursionBaseline[self-2],checkedAt));
                        ++excursionClipSkipped;
                    }else{
                        const auto sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                            ticket,key,true,guest,std::span<const int32_t>(view.words.data(),view.count),
                            receipt,80,[&]()noexcept{return checkedAt;});
                        assert(sample&&sample->tick==wantTick&&sample->receiptMs==receipt&&
                            barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                        PuppetPoseBatch pinned{};
                        assert(gate.AcceptContinuing(pool,ids,*sample,checkedAt,pinned)&&!gate.Invalidated());
                        ++excursionClipAccepted;
                    }
                    assert(guest.Tick()==wantTick&&guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81)&&
                        npcs.Tick()==11&&npcs.SameAcceptedFrame(heldNpcBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.MatchesForApplication(key,guestScene,guest,npcs,checkedAt));
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    const uint8_t moved=slow?0:1u;
                    for(unsigned repeat=0;repeat<2;++repeat){
                        const uint64_t pollAt=checkedAt+repeat;
                        GuestSceneDisplayFrame display{};
                        assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                            ticket,&*cadenceProgress,progressScope,progressIds,key,guestScene,
                            barrier,guest,npcs,[&]()noexcept{return pollAt;},display)&&
                            display.battle.visible&&!display.battle.replaceAll&&
                            display.battle.humanTick==wantTick&&display.battle.npcTick==11&&
                            display.battle.allyMask==visible&&
                            display.battle.allyChangedMask==(repeat?0:moved)&&
                            display.battle.npcMask==newNpcBits&&!display.battle.npcChangedMask&&
                            display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                            !display.objectives.update.replaceAll&&display.objectives.update.rows.empty());
                        assert(rosterModels[self-2].Install(display));
                        const auto model=rosterModels[self-2].ReadInstalled();
                        assert(model&&model->visible&&model->scope==progressScope&&
                            SameOriginalGuestCanonicalScope(model->launch,key)&&
                            model->humanTick==wantTick&&model->npcTick==11&&
                            model->allyMask==visible&&model->npcMask==newNpcBits&&
                            model->objectives.size()==cadenceValues.size()&&
                            display.objectiveRows.size()==cadenceValues.size());
                        for(size_t i=0;i<cadenceValues.size();++i){
                            assert(model->objectives[i]==cadenceValues[i]&&display.objectiveRows[i]==cadenceValues[i]);
                            ++excursionClipObjectiveRows;
                        }
                        for(uint8_t slot=0;slot<32;++slot){
                            OriginalNpcValue want{};
                            if(slot==4)want={4,0,110,210,310,800};
                            if(slot==12)want={12,0,120,220,320,450};
                            assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want);
                            OriginalNpcValue got{};
                            const bool has=bool(newNpcBits&(uint32_t(1)<<slot));
                            assert(npcs.Read(slot,pollAt,got)==has);
                            if(has){assert(got==want);++excursionClipNpcRows;}
                        }
                        const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                            ticket,key,guestScene,barrier,guest,npcs,gate,pool,ids,true,true,pollAt);
                        CommittedBodyMotionDisplayState clip{};
                        assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                            !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                            clip.display.movedMask==(repeat?0:moved)&&
                            clip.display.current.ticket==ticket&&clip.display.current.self==self&&
                            clip.display.current.sourceTick==wantTick&&
                            clip.display.current.receiptMs==receipt&&
                            clip.display.current.localLifetime==old.localLifetime&&
                            clip.display.current.visibleMask==visible&&
                            npcs.SameAcceptedFrame(heldNpcBaseline[self-2],pollAt));
                        for(uint8_t id=1;id<=4;++id){
                            const uint8_t bit=uint8_t(1u<<(id-1));
                            const bool has=bool(visible&bit);
                            const bool walks=id==1?(!slow&&round):
                                ((id==lossFocus||id==other)&&(!round||slow));
                            const unsigned wantClip=has?(walks?2u:1u):0u;
                            assert(clip.desiredClip[id]==wantClip);
                            if(!has){
                                assert(!model->allies[id].id&&!clip.display.current.bodies[id].id);
                                continue;
                            }
                            const auto& row=clip.display.current.bodies[id];
                            auto want=captured->humans[id];
                            if(skips&&id==1)want.x=excursionStartX[1];
                            if(id==1&&slow){assert(!walks);++excursionClipSlowIdle;}
                            if(id==1&&!slow&&round){assert(walks);++excursionClipFastWalk;}
                            OriginalHostAvatar got{};
                            assert(guest.ReadRemote(id,pollAt,got)&&got==want&&model->allies[id]==want&&
                                SameBodyDisplayAssignment(row,old.bodies[id])&&
                                (!SameBodyDisplayPose(row,old.bodies[id]))==bool(moved&bit)&&
                                row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            ++excursionClipBodyRows;
                        }
                        motionPrevious[self]=clip.display.current;++excursionClipGuestPolls;
                    }
                }
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==excursionStartWorld+2&&
                acceptedLateTick==excursionStartTick+2&&world.x==excursionStartX&&
                !world.suppressedDisplacementMask&&latePublisher.AcceptedTick()==acceptedLateTick);
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==excursionStartUpdates[id]+2);
            ++excursionClipCases;

            // All recipients accept the same absolute poses. Two stationary
            // samples first settle the preceding divergent clip histories.
            // Then identical 4cm planar steps at independent local receipt
            // intervals are above the 2ms threshold but exactly on the
            // 40ms threshold. No source clock is renewed by a repeat poll.
            const auto receiptStartWorld=world.worldFrames;
            const auto receiptStartTick=acceptedLateTick;
            const auto receiptStartUpdates=world.updates;
            const auto receiptStartX=world.x;
            const auto receiptStartBodies=motionPrevious;
            for(unsigned round=0;round<4;++round){
                advance();
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;for(auto word:prefix)words[at++]=word;
                for(uint8_t id=2;id<=count;++id){
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        0,0,int16_t(500*id),0,0,0};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto word:row)words[at++]=word;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    unsigned(count-1));
                const auto beforeX=world.x,beforeY=world.y,beforeZ=localZ;
                assert(!world.suppressedDisplacementMask);
                const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,time);
                assert(batch);check(*batch,expected,frame);
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&*batch;++world.worldFrames;
                const auto updated=scheduler.TickHumans(io,frame);
                world.batch=nullptr;
                assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                    world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]&&
                    world.x[1]==beforeX[1]&&world.y[1]==beforeY[1]);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]==beforeX[id]&&world.y[id]==beforeY[id]);
                    const auto& port=batch->ports[id-2];
                    assert(port.connected&&port.sequence==expected[id].sequence&&
                        !port.lx&&!port.ly&&!port.rx&&!port.ry&&
                        !port.analog[0]&&!port.analog[7]);
                    ++receiptClipVisits;
                }
                // Independent post-update sample, after the neutral pad
                // visits and restoration of P1, before host capture.
                assert(world.x==beforeX&&world.y==beforeY&&localZ==beforeZ);
                if(round>=2)world.x[1]+=4;
                for(uint8_t id=1;id<=count;++id){
                    assert(world.x[id]==receiptStartX[id]+(id==1&&round>=2?4*int32_t(round-1):0)&&
                        world.y[id]==beforeY[id]&&localZ[id]==beforeZ[id]);
                }
                std::array<HostWorldReadbackRow,4> rows{};
                for(uint8_t id=1;id<=count;++id)
                    rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                        {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,true,lateGenerations,
                    std::span<const HostWorldReadbackRow>(rows.data(),count));
                assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                for(uint8_t id=1;id<=count;++id){
                    const OriginalHostAvatar want{id,world.x[id],world.y[id],localZ[id],
                        localYaw[id],localFlags[id]};
                    assert(captured->humans[id]==want);++receiptClipCaptures;
                }
                const uint64_t capturedAt=now;
                unsigned offers=0;
                const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                            uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                            revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return capturedAt+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                            proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                            proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                    });
                assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                ++acceptedLateTick;++receiptClipFrames;
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                assert(hostSample&&hostSample->receiptMs==capturedAt&&hostSample->tick==acceptedLateTick);
                PuppetPoseBatch hostPinned{};
                assert(reboundGate.AcceptContinuing(reboundPool,reboundIds,*hostSample,
                    capturedAt+2,hostPinned)&&!reboundGate.Invalidated()&&localGate.Invalidated());
                const auto hostOld=reboundPrevious;
                for(unsigned repeat=0;repeat<2;++repeat){
                    const auto body=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                        reboundGate,reboundPool,reboundIds,true,true,true,capturedAt+2+repeat);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipHost.Poll(ticket,1,reboundLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        !clip.display.movedMask&&
                        clip.display.current.ticket==ticket&&clip.display.current.self==1&&
                        clip.display.current.sourceTick==acceptedLateTick&&
                        clip.display.current.receiptMs==capturedAt&&
                        clip.display.current.localLifetime==reboundLifetime&&
                        clip.display.current.visibleMask==remote&&!clip.display.current.bodies[1].id);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=id>=2&&id<=count;
                        assert(clip.desiredClip[id]==(has?1u:0u));
                        if(!has){assert(!clip.display.current.bodies[id].id);continue;}
                        const auto& row=clip.display.current.bodies[id];
                        const auto& want=captured->humans[id];
                        assert(SameBodyDisplayAssignment(row,hostOld.bodies[id])&&
                            SameBodyDisplayPose(row,hostOld.bodies[id])&&
                            row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                        ++receiptClipHostRows;
                    }
                    reboundPrevious=clip.display.current;++receiptClipHostPolls;
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& view=accepted->views.guests[self-2];
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    auto& gate=motionGates[self];
                    const auto& pool=motionPools[self];const auto& ids=motionIdentities[self];
                    const auto old=motionPrevious[self];
                    const bool slow=self==count;
                    const uint64_t interval=slow&&round>=2?40u:2u;
                    const uint64_t receipt=old.receiptMs+interval,checkedAt=receipt+2;
                    assert(receipt==receiptStartBodies[self].receiptMs+
                        (round<2?2u*(round+1):(4u+(slow?40u:2u)*(round-1))));
                    const uint64_t guestScene=400u+4u*stage+self;
                    const uint64_t npcDeadline=heldStartBodies[self].receiptMs+103;
                    const auto sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                        ticket,key,true,guest,std::span<const int32_t>(view.words.data(),view.count),
                        receipt,80,[&]()noexcept{return checkedAt;});
                    assert(sample&&sample->tick==acceptedLateTick&&sample->receiptMs==receipt&&
                        guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81)&&
                        npcs.Tick()==11&&npcs.SameAcceptedFrame(heldNpcBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                    PuppetPoseBatch pinned{};
                    assert(gate.AcceptContinuing(pool,ids,*sample,checkedAt,pinned)&&!gate.Invalidated());
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    const uint8_t moved=round>=2?1u:0u;
                    for(unsigned repeat=0;repeat<2;++repeat){
                        const uint64_t pollAt=checkedAt+repeat;
                        GuestSceneDisplayFrame display{};
                        assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                            ticket,&*cadenceProgress,progressScope,progressIds,key,guestScene,
                            barrier,guest,npcs,[&]()noexcept{return pollAt;},display)&&
                            display.battle.visible&&!display.battle.replaceAll&&
                            display.battle.humanTick==acceptedLateTick&&display.battle.npcTick==11&&
                            display.battle.allyMask==visible&&
                            display.battle.allyChangedMask==(repeat?0:moved)&&
                            display.battle.npcMask==newNpcBits&&!display.battle.npcChangedMask&&
                            display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                            !display.objectives.update.replaceAll&&display.objectives.update.rows.empty());
                        assert(rosterModels[self-2].Install(display));
                        const auto model=rosterModels[self-2].ReadInstalled();
                        assert(model&&model->visible&&model->scope==progressScope&&
                            SameOriginalGuestCanonicalScope(model->launch,key)&&
                            model->humanTick==acceptedLateTick&&model->npcTick==11&&
                            model->allyMask==visible&&model->npcMask==newNpcBits&&
                            model->objectives.size()==cadenceValues.size()&&
                            display.objectiveRows.size()==cadenceValues.size());
                        for(size_t i=0;i<cadenceValues.size();++i){
                            assert(model->objectives[i]==cadenceValues[i]&&display.objectiveRows[i]==cadenceValues[i]);
                            ++receiptClipObjectiveRows;
                        }
                        for(uint8_t slot=0;slot<32;++slot){
                            OriginalNpcValue want{};
                            if(slot==4)want={4,0,110,210,310,800};
                            if(slot==12)want={12,0,120,220,320,450};
                            assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want);
                            OriginalNpcValue got{};
                            const bool has=bool(newNpcBits&(uint32_t(1)<<slot));
                            assert(npcs.Read(slot,pollAt,got)==has);
                            if(has){assert(got==want);++receiptClipNpcRows;}
                        }
                        const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                            ticket,key,guestScene,barrier,guest,npcs,gate,pool,ids,true,true,pollAt);
                        CommittedBodyMotionDisplayState clip{};
                        assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                            !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                            clip.display.movedMask==(repeat?0:moved)&&
                            clip.display.current.ticket==ticket&&clip.display.current.self==self&&
                            clip.display.current.sourceTick==acceptedLateTick&&
                            clip.display.current.receiptMs==receipt&&
                            clip.display.current.localLifetime==old.localLifetime&&
                            clip.display.current.visibleMask==visible&&
                            npcs.SameAcceptedFrame(heldNpcBaseline[self-2],pollAt));
                        for(uint8_t id=1;id<=4;++id){
                            const uint8_t bit=uint8_t(1u<<(id-1));
                            const bool has=bool(visible&bit);
                            const bool walks=id==1&&!slow&&(round==0||round==3);
                            const unsigned wantClip=has?(walks?2u:1u):0u;
                            assert(clip.desiredClip[id]==wantClip);
                            if(!has){
                                assert(!model->allies[id].id&&!clip.display.current.bodies[id].id);
                                continue;
                            }
                            const auto& row=clip.display.current.bodies[id];
                            const auto& want=captured->humans[id];
                            if(id==1&&slow){assert(clip.desiredClip[id]==1u);++receiptClipSlowIdle;}
                            if(id==1&&!slow&&round==3){assert(clip.desiredClip[id]==2u);++receiptClipFastWalk;}
                            OriginalHostAvatar got{};
                            assert(guest.ReadRemote(id,pollAt,got)&&got==want&&model->allies[id]==want&&
                                SameBodyDisplayAssignment(row,old.bodies[id])&&
                                (!SameBodyDisplayPose(row,old.bodies[id]))==bool(moved&bit)&&
                                row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            ++receiptClipBodyRows;
                        }
                        if(pollAt==npcDeadline){assert(slow&&round==3&&repeat==1);++receiptClipBoundary;}
                        motionPrevious[self]=clip.display.current;++receiptClipGuestPolls;
                    }
                }
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==receiptStartWorld+4&&
                acceptedLateTick==receiptStartTick+4&&world.x[1]==receiptStartX[1]+8&&
                !world.suppressedDisplacementMask&&latePublisher.AcceptedTick()==acceptedLateTick);
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==receiptStartUpdates[id]+4);
            ++receiptClipCases;

            // Continue the same accepted 4cm P1 steps without resetting
            // motion history. Exchange the per-recipient receipt cadences:
            // the former slow recipient now exceeds the threshold, while
            // the former fast recipients receive at the exact threshold.
            // Renew only the independent NPC source before these steps.
            const auto swappedStartWorld=world.worldFrames;
            const auto swappedStartTick=acceptedLateTick;
            const auto swappedStartUpdates=world.updates;
            const auto swappedStartX=world.x;
            const auto swappedStartBodies=motionPrevious;
            for(uint8_t self=2;self<=count;++self){
                auto& guest=lateGuests[self-2];
                auto& npcs=motionNpcs[self-2];
                auto& barrier=motionBarriers[self-2];
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                const uint64_t guestScene=400u+4u*stage+self;
                const uint64_t refreshAt=swappedStartBodies[self].receiptMs+3;
                const int32_t stable[]={int32_t(ticket.scene_epoch),12,2,
                    4,110,210,310,800,0,12,120,220,320,450,0};
                assert(npcs.SameAcceptedFrame(heldNpcBaseline[self-2],refreshAt)&&
                    npcs.IngestScoped(key,stable,15,refreshAt,80)&&
                    barrier.Observe(key,guestScene,guest,npcs,refreshAt)&&
                    guest.Tick()==swappedStartTick&&
                    guest.Fresh(swappedStartBodies[self].receiptMs+80)&&
                    !guest.Fresh(swappedStartBodies[self].receiptMs+81));
                ++swappedClipNpcRefresh;
            }
            const auto swappedNpcBaseline=motionNpcs;
            for(unsigned round=0;round<2;++round){
                advance();
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;for(auto word:prefix)words[at++]=word;
                for(uint8_t id=2;id<=count;++id){
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        0,0,int16_t(500*id),0,0,0};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto word:row)words[at++]=word;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    unsigned(count-1));
                const auto beforeX=world.x,beforeY=world.y,beforeZ=localZ;
                assert(!world.suppressedDisplacementMask);
                const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,time);
                assert(batch);check(*batch,expected,frame);
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&*batch;++world.worldFrames;
                const auto updated=scheduler.TickHumans(io,frame);
                world.batch=nullptr;
                assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                    world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]&&
                    world.x[1]==beforeX[1]&&world.y[1]==beforeY[1]);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]==beforeX[id]&&world.y[id]==beforeY[id]);
                    const auto& port=batch->ports[id-2];
                    assert(port.connected&&port.sequence==expected[id].sequence&&
                        !port.lx&&!port.ly&&!port.rx&&!port.ry&&
                        !port.analog[0]&&!port.analog[7]);
                    ++swappedClipVisits;
                }
                // Independent post-update sample, after the neutral pad
                // visits and restoration of P1, before host capture.
                assert(world.x==beforeX&&world.y==beforeY&&localZ==beforeZ);
                world.x[1]+=4;
                for(uint8_t id=1;id<=count;++id){
                    assert(world.x[id]==swappedStartX[id]+(id==1?4*int32_t(round+1):0)&&
                        world.y[id]==beforeY[id]&&localZ[id]==beforeZ[id]);
                }
                std::array<HostWorldReadbackRow,4> rows{};
                for(uint8_t id=1;id<=count;++id)
                    rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                        {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,true,lateGenerations,
                    std::span<const HostWorldReadbackRow>(rows.data(),count));
                assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                for(uint8_t id=1;id<=count;++id){
                    const OriginalHostAvatar want{id,world.x[id],world.y[id],localZ[id],
                        localYaw[id],localFlags[id]};
                    assert(captured->humans[id]==want);++swappedClipCaptures;
                }
                const uint64_t capturedAt=now;
                unsigned offers=0;
                const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                            uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                            revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return capturedAt+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                            proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                            proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                    });
                assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                ++acceptedLateTick;++swappedClipFrames;
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                assert(hostSample&&hostSample->receiptMs==capturedAt&&hostSample->tick==acceptedLateTick);
                PuppetPoseBatch hostPinned{};
                assert(reboundGate.AcceptContinuing(reboundPool,reboundIds,*hostSample,
                    capturedAt+2,hostPinned)&&!reboundGate.Invalidated()&&localGate.Invalidated());
                const auto hostOld=reboundPrevious;
                for(unsigned repeat=0;repeat<2;++repeat){
                    const auto body=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                        reboundGate,reboundPool,reboundIds,true,true,true,capturedAt+2+repeat);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipHost.Poll(ticket,1,reboundLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        !clip.display.movedMask&&
                        clip.display.current.ticket==ticket&&clip.display.current.self==1&&
                        clip.display.current.sourceTick==acceptedLateTick&&
                        clip.display.current.receiptMs==capturedAt&&
                        clip.display.current.localLifetime==reboundLifetime&&
                        clip.display.current.visibleMask==remote&&!clip.display.current.bodies[1].id);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=id>=2&&id<=count;
                        assert(clip.desiredClip[id]==(has?1u:0u));
                        if(!has){assert(!clip.display.current.bodies[id].id);continue;}
                        const auto& row=clip.display.current.bodies[id];
                        const auto& want=captured->humans[id];
                        assert(SameBodyDisplayAssignment(row,hostOld.bodies[id])&&
                            SameBodyDisplayPose(row,hostOld.bodies[id])&&
                            row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                        ++swappedClipHostRows;
                    }
                    reboundPrevious=clip.display.current;++swappedClipHostPolls;
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& view=accepted->views.guests[self-2];
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    auto& gate=motionGates[self];
                    const auto& pool=motionPools[self];const auto& ids=motionIdentities[self];
                    const auto old=motionPrevious[self];
                    const bool wasSlow=self==count;
                    const uint64_t interval=wasSlow?2u:40u;
                    const uint64_t receipt=old.receiptMs+interval,checkedAt=receipt+2;
                    assert(receipt==swappedStartBodies[self].receiptMs+interval*(round+1));
                    const uint64_t guestScene=400u+4u*stage+self;
                    const uint64_t npcDeadline=swappedStartBodies[self].receiptMs+83;
                    const auto sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                        ticket,key,true,guest,std::span<const int32_t>(view.words.data(),view.count),
                        receipt,80,[&]()noexcept{return checkedAt;});
                    assert(sample&&sample->tick==acceptedLateTick&&sample->receiptMs==receipt&&
                        guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81)&&
                        npcs.Tick()==12&&npcs.SameAcceptedFrame(swappedNpcBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                    PuppetPoseBatch pinned{};
                    assert(gate.AcceptContinuing(pool,ids,*sample,checkedAt,pinned)&&!gate.Invalidated());
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    const uint8_t moved=1u;
                    for(unsigned repeat=0;repeat<2;++repeat){
                        const uint64_t pollAt=checkedAt+repeat;
                        GuestSceneDisplayFrame display{};
                        assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                            ticket,&*cadenceProgress,progressScope,progressIds,key,guestScene,
                            barrier,guest,npcs,[&]()noexcept{return pollAt;},display)&&
                            display.battle.visible&&!display.battle.replaceAll&&
                            display.battle.humanTick==acceptedLateTick&&display.battle.npcTick==12&&
                            display.battle.allyMask==visible&&
                            display.battle.allyChangedMask==(repeat?0:moved)&&
                            display.battle.npcMask==newNpcBits&&!display.battle.npcChangedMask&&
                            display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                            !display.objectives.update.replaceAll&&display.objectives.update.rows.empty());
                        assert(rosterModels[self-2].Install(display));
                        const auto model=rosterModels[self-2].ReadInstalled();
                        assert(model&&model->visible&&model->scope==progressScope&&
                            SameOriginalGuestCanonicalScope(model->launch,key)&&
                            model->humanTick==acceptedLateTick&&model->npcTick==12&&
                            model->allyMask==visible&&model->npcMask==newNpcBits&&
                            model->objectives.size()==cadenceValues.size()&&
                            display.objectiveRows.size()==cadenceValues.size());
                        for(size_t i=0;i<cadenceValues.size();++i){
                            assert(model->objectives[i]==cadenceValues[i]&&display.objectiveRows[i]==cadenceValues[i]);
                            ++swappedClipObjectiveRows;
                        }
                        for(uint8_t slot=0;slot<32;++slot){
                            OriginalNpcValue want{};
                            if(slot==4)want={4,0,110,210,310,800};
                            if(slot==12)want={12,0,120,220,320,450};
                            assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want);
                            OriginalNpcValue got{};
                            const bool has=bool(newNpcBits&(uint32_t(1)<<slot));
                            assert(npcs.Read(slot,pollAt,got)==has);
                            if(has){assert(got==want);++swappedClipNpcRows;}
                        }
                        const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                            ticket,key,guestScene,barrier,guest,npcs,gate,pool,ids,true,true,pollAt);
                        CommittedBodyMotionDisplayState clip{};
                        assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                            !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                            clip.display.movedMask==(repeat?0:moved)&&
                            clip.display.current.ticket==ticket&&clip.display.current.self==self&&
                            clip.display.current.sourceTick==acceptedLateTick&&
                            clip.display.current.receiptMs==receipt&&
                            clip.display.current.localLifetime==old.localLifetime&&
                            clip.display.current.visibleMask==visible&&
                            npcs.SameAcceptedFrame(swappedNpcBaseline[self-2],pollAt));
                        for(uint8_t id=1;id<=4;++id){
                            const uint8_t bit=uint8_t(1u<<(id-1));
                            const bool has=bool(visible&bit);
                            const bool walks=id==1&&(round?wasSlow:!wasSlow);
                            const unsigned wantClip=has?(walks?2u:1u):0u;
                            assert(clip.desiredClip[id]==wantClip);
                            if(!has){
                                assert(!model->allies[id].id&&!clip.display.current.bodies[id].id);
                                continue;
                            }
                            const auto& row=clip.display.current.bodies[id];
                            const auto& want=captured->humans[id];
                            if(id==1&&wasSlow){
                                if(round){assert(clip.desiredClip[id]==2u);++swappedClipNewWalk;}
                                else{assert(clip.desiredClip[id]==1u);++swappedClipHeldIdle;}
                            }
                            if(id==1&&!wasSlow){
                                if(round){assert(clip.desiredClip[id]==1u);++swappedClipNewIdle;}
                                else{assert(clip.desiredClip[id]==2u);++swappedClipHeldWalk;}
                            }
                            OriginalHostAvatar got{};
                            assert(guest.ReadRemote(id,pollAt,got)&&got==want&&model->allies[id]==want&&
                                SameBodyDisplayAssignment(row,old.bodies[id])&&
                                (!SameBodyDisplayPose(row,old.bodies[id]))==bool(moved&bit)&&
                                row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            ++swappedClipBodyRows;
                        }
                        if(pollAt==npcDeadline){assert(!wasSlow&&round==1&&repeat==1);++swappedClipBoundary;}
                        motionPrevious[self]=clip.display.current;++swappedClipGuestPolls;
                    }
                }
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==swappedStartWorld+2&&
                acceptedLateTick==swappedStartTick+2&&world.x[1]==swappedStartX[1]+8&&
                !world.suppressedDisplacementMask&&latePublisher.AcceptedTick()==acceptedLateTick);
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==swappedStartUpdates[id]+2);
            ++swappedClipCases;

            // Pending motion/idle observations must be consecutive.
            // Continue the different clip histories from cadence reversal.
            // P1 takes a 4cm step, stops for one sample, takes two steps,
            // then remains stationary for two samples. The interrupted
            // pending transitions must not add up across a contrary sample.
            const auto interruptedStartWorld=world.worldFrames;
            const auto interruptedStartTick=acceptedLateTick;
            const auto interruptedStartUpdates=world.updates;
            const auto interruptedStartX=world.x;
            const auto interruptedStartBodies=motionPrevious;
            for(uint8_t self=2;self<=count;++self){
                auto& guest=lateGuests[self-2];
                auto& npcs=motionNpcs[self-2];
                auto& barrier=motionBarriers[self-2];
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                const uint64_t guestScene=400u+4u*stage+self;
                const uint64_t refreshAt=interruptedStartBodies[self].receiptMs+3;
                const int32_t stable[]={int32_t(ticket.scene_epoch),13,2,
                    4,110,210,310,800,0,12,120,220,320,450,0};
                assert(npcs.SameAcceptedFrame(swappedNpcBaseline[self-2],refreshAt)&&
                    npcs.IngestScoped(key,stable,15,refreshAt,60)&&
                    barrier.Observe(key,guestScene,guest,npcs,refreshAt)&&
                    guest.Tick()==interruptedStartTick&&
                    guest.Fresh(interruptedStartBodies[self].receiptMs+80)&&
                    !guest.Fresh(interruptedStartBodies[self].receiptMs+81));
                ++interruptedClipNpcRefresh;
            }
            const auto interruptedNpcBaseline=motionNpcs;
            for(unsigned round=0;round<6;++round){
                advance();
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;for(auto word:prefix)words[at++]=word;
                for(uint8_t id=2;id<=count;++id){
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        0,0,int16_t(500*id),0,0,0};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto word:row)words[at++]=word;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    unsigned(count-1));
                const auto beforeX=world.x,beforeY=world.y,beforeZ=localZ;
                assert(!world.suppressedDisplacementMask);
                const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,time);
                assert(batch);check(*batch,expected,frame);
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&*batch;++world.worldFrames;
                const auto updated=scheduler.TickHumans(io,frame);
                world.batch=nullptr;
                assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                    world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]&&
                    world.x[1]==beforeX[1]&&world.y[1]==beforeY[1]);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]==beforeX[id]&&world.y[id]==beforeY[id]);
                    const auto& port=batch->ports[id-2];
                    assert(port.connected&&port.sequence==expected[id].sequence&&
                        !port.lx&&!port.ly&&!port.rx&&!port.ry&&
                        !port.analog[0]&&!port.analog[7]);
                    ++interruptedClipVisits;
                }
                // Independent post-update sample, after the neutral pad
                // visits and restoration of P1, before host capture.
                assert(world.x==beforeX&&world.y==beforeY&&localZ==beforeZ);
                constexpr std::array<int32_t,6> stepX{4,0,4,4,0,0};
                constexpr std::array<int32_t,6> totalX{4,4,8,12,12,12};
                world.x[1]+=stepX[round];
                for(uint8_t id=1;id<=count;++id){
                    assert(world.x[id]==interruptedStartX[id]+(id==1?totalX[round]:0)&&
                        world.y[id]==beforeY[id]&&localZ[id]==beforeZ[id]);
                }
                std::array<HostWorldReadbackRow,4> rows{};
                for(uint8_t id=1;id<=count;++id)
                    rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                        {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,true,lateGenerations,
                    std::span<const HostWorldReadbackRow>(rows.data(),count));
                assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                for(uint8_t id=1;id<=count;++id){
                    const OriginalHostAvatar want{id,world.x[id],world.y[id],localZ[id],
                        localYaw[id],localFlags[id]};
                    assert(captured->humans[id]==want);++interruptedClipCaptures;
                }
                const uint64_t capturedAt=now;
                unsigned offers=0;
                const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                            uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                            revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return capturedAt+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                            proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                            proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                    });
                assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                ++acceptedLateTick;++interruptedClipFrames;
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                assert(hostSample&&hostSample->receiptMs==capturedAt&&hostSample->tick==acceptedLateTick);
                PuppetPoseBatch hostPinned{};
                assert(reboundGate.AcceptContinuing(reboundPool,reboundIds,*hostSample,
                    capturedAt+2,hostPinned)&&!reboundGate.Invalidated()&&localGate.Invalidated());
                const auto hostOld=reboundPrevious;
                for(unsigned repeat=0;repeat<2;++repeat){
                    const auto body=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                        reboundGate,reboundPool,reboundIds,true,true,true,capturedAt+2+repeat);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipHost.Poll(ticket,1,reboundLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        !clip.display.movedMask&&
                        clip.display.current.ticket==ticket&&clip.display.current.self==1&&
                        clip.display.current.sourceTick==acceptedLateTick&&
                        clip.display.current.receiptMs==capturedAt&&
                        clip.display.current.localLifetime==reboundLifetime&&
                        clip.display.current.visibleMask==remote&&!clip.display.current.bodies[1].id);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=id>=2&&id<=count;
                        assert(clip.desiredClip[id]==(has?1u:0u));
                        if(!has){assert(!clip.display.current.bodies[id].id);continue;}
                        const auto& row=clip.display.current.bodies[id];
                        const auto& want=captured->humans[id];
                        assert(SameBodyDisplayAssignment(row,hostOld.bodies[id])&&
                            SameBodyDisplayPose(row,hostOld.bodies[id])&&
                            row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                        ++interruptedClipHostRows;
                    }
                    reboundPrevious=clip.display.current;++interruptedClipHostPolls;
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& view=accepted->views.guests[self-2];
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    auto& gate=motionGates[self];
                    const auto& pool=motionPools[self];const auto& ids=motionIdentities[self];
                    const auto old=motionPrevious[self];
                    const bool initiallyWalking=self==count;
                    const uint64_t receipt=old.receiptMs+10u,checkedAt=receipt+2;
                    assert(receipt==interruptedStartBodies[self].receiptMs+10u*(round+1));
                    const uint64_t guestScene=400u+4u*stage+self;
                    const uint64_t npcDeadline=interruptedStartBodies[self].receiptMs+63;
                    const auto sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                        ticket,key,true,guest,std::span<const int32_t>(view.words.data(),view.count),
                        receipt,80,[&]()noexcept{return checkedAt;});
                    assert(sample&&sample->tick==acceptedLateTick&&sample->receiptMs==receipt&&
                        guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81)&&
                        npcs.Tick()==13&&npcs.SameAcceptedFrame(interruptedNpcBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                    PuppetPoseBatch pinned{};
                    assert(gate.AcceptContinuing(pool,ids,*sample,checkedAt,pinned)&&!gate.Invalidated());
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    const uint8_t moved=stepX[round]?1u:0u;
                    for(unsigned repeat=0;repeat<2;++repeat){
                        const uint64_t pollAt=checkedAt+repeat;
                        GuestSceneDisplayFrame display{};
                        assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                            ticket,&*cadenceProgress,progressScope,progressIds,key,guestScene,
                            barrier,guest,npcs,[&]()noexcept{return pollAt;},display)&&
                            display.battle.visible&&!display.battle.replaceAll&&
                            display.battle.humanTick==acceptedLateTick&&display.battle.npcTick==13&&
                            display.battle.allyMask==visible&&
                            display.battle.allyChangedMask==(repeat?0:moved)&&
                            display.battle.npcMask==newNpcBits&&!display.battle.npcChangedMask&&
                            display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                            !display.objectives.update.replaceAll&&display.objectives.update.rows.empty());
                        assert(rosterModels[self-2].Install(display));
                        const auto model=rosterModels[self-2].ReadInstalled();
                        assert(model&&model->visible&&model->scope==progressScope&&
                            SameOriginalGuestCanonicalScope(model->launch,key)&&
                            model->humanTick==acceptedLateTick&&model->npcTick==13&&
                            model->allyMask==visible&&model->npcMask==newNpcBits&&
                            model->objectives.size()==cadenceValues.size()&&
                            display.objectiveRows.size()==cadenceValues.size());
                        for(size_t i=0;i<cadenceValues.size();++i){
                            assert(model->objectives[i]==cadenceValues[i]&&display.objectiveRows[i]==cadenceValues[i]);
                            ++interruptedClipObjectiveRows;
                        }
                        for(uint8_t slot=0;slot<32;++slot){
                            OriginalNpcValue want{};
                            if(slot==4)want={4,0,110,210,310,800};
                            if(slot==12)want={12,0,120,220,320,450};
                            assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want);
                            OriginalNpcValue got{};
                            const bool has=bool(newNpcBits&(uint32_t(1)<<slot));
                            assert(npcs.Read(slot,pollAt,got)==has);
                            if(has){assert(got==want);++interruptedClipNpcRows;}
                        }
                        const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                            ticket,key,guestScene,barrier,guest,npcs,gate,pool,ids,true,true,pollAt);
                        CommittedBodyMotionDisplayState clip{};
                        assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                            !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                            clip.display.movedMask==(repeat?0:moved)&&
                            clip.display.current.ticket==ticket&&clip.display.current.self==self&&
                            clip.display.current.sourceTick==acceptedLateTick&&
                            clip.display.current.receiptMs==receipt&&
                            clip.display.current.localLifetime==old.localLifetime&&
                            clip.display.current.visibleMask==visible&&
                            npcs.SameAcceptedFrame(interruptedNpcBaseline[self-2],pollAt));
                        for(uint8_t id=1;id<=4;++id){
                            const uint8_t bit=uint8_t(1u<<(id-1));
                            const bool has=bool(visible&bit);
                            const bool walks=id==1&&(initiallyWalking?round<5:(round>=3&&round<5));
                            const unsigned wantClip=has?(walks?2u:1u):0u;
                            assert(clip.desiredClip[id]==wantClip);
                            if(!has){
                                assert(!model->allies[id].id&&!clip.display.current.bodies[id].id);
                                continue;
                            }
                            const auto& row=clip.display.current.bodies[id];
                            const auto& want=captured->humans[id];
                            if(id==1){
                                if(!initiallyWalking&&round<3){
                                    assert(clip.desiredClip[id]==1u);++interruptedClipHeldIdle;
                                }
                                if(initiallyWalking&&round<3){
                                    assert(clip.desiredClip[id]==2u);++interruptedClipHeldWalk;
                                }
                                if(round==3||round==4){
                                    assert(clip.desiredClip[id]==2u);++interruptedClipAllWalk;
                                }
                                if(round==5){
                                    assert(clip.desiredClip[id]==1u);++interruptedClipAllIdle;
                                }
                            }
                            OriginalHostAvatar got{};
                            assert(guest.ReadRemote(id,pollAt,got)&&got==want&&model->allies[id]==want&&
                                SameBodyDisplayAssignment(row,old.bodies[id])&&
                                (!SameBodyDisplayPose(row,old.bodies[id]))==bool(moved&bit)&&
                                row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            ++interruptedClipBodyRows;
                        }
                        if(pollAt==npcDeadline){assert(round==5&&repeat==1);++interruptedClipBoundary;}
                        motionPrevious[self]=clip.display.current;++interruptedClipGuestPolls;
                    }
                }
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==interruptedStartWorld+6&&
                acceptedLateTick==interruptedStartTick+6&&world.x[1]==interruptedStartX[1]+12&&
                !world.suppressedDisplacementMask&&latePublisher.AcceptedTick()==acceptedLateTick);
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==interruptedStartUpdates[id]+6);
            ++interruptedClipCases;

            // Complete battle and objective selections advance together.
            // Deliberately omit one local model install, NOT source ingest
            // or consumer polling. The next patch is relative to the last
            // poll; installation still owns the full absolute selection.
            const auto mixedTick=acceptedLateTick;
            const auto mixedWorld=world.worldFrames;
            const auto mixedUpdates=world.updates;
            const auto mixedHumans=lateGuests;
            const auto mixedBodies=motionPrevious;
            auto mixedNpcs=motionNpcs;
            auto mixedFirstValues=cadenceValues;
            mixedFirstValues[0].counter+=1;
            auto mixedSecondValues=mixedFirstValues;
            mixedSecondValues[1].counter+=3;
            const auto mixedFirst=CaptureCommittedHostObjectives(host,ticket,progressScope,mixedFirstValues);
            const auto mixedSecond=CaptureCommittedHostObjectives(host,ticket,progressScope,mixedSecondValues);
            assert(mixedFirst&&mixedSecond&&mixedFirst->scope==progressScope&&
                mixedSecond->scope==progressScope&&mixedFirst->records!=cadenceProgress->records&&
                mixedSecond->records!=mixedFirst->records);
            mixedInstallCaptures+=2;
            for(unsigned step=0;step<3;++step){
                for(uint8_t self=2;self<=count;++self){
                    const bool slow=self==count,skipInstall=step==0&&!slow;
                    const auto& old=mixedBodies[self];
                    constexpr std::array<uint64_t,3> offsets{3,10,25};
                    const uint64_t checkedAt=old.receiptMs+offsets[step];
                    const uint64_t guestScene=400u+4u*stage+self;
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    const uint32_t wantTick=step?15u:14u;
                    if(step<2){
                        if(!step){
                            assert(npcs.SameAcceptedFrame(interruptedNpcBaseline[self-2],checkedAt)&&
                                npcs.Fresh(checkedAt)&&!npcs.Fresh(checkedAt+1));
                            ++mixedInstallOldBoundary;
                        }else assert(npcs.SameAcceptedFrame(mixedNpcs[self-2],checkedAt));
                        // Both frames retain the zero-health row as an
                        // explicit member; health values are authored only.
                        const int32_t frame[]={int32_t(ticket.scene_epoch),int32_t(wantTick),2,
                            4,110,210,310,0,1,12,120,220,320,step?375:450,0};
                        assert(npcs.IngestScoped(key,frame,15,checkedAt,15)&&
                            barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                        mixedNpcs[self-2]=npcs;++mixedInstallAccepted;
                    }
                    const uint64_t deadline=old.receiptMs+(step?25u:18u);
                    assert(npcs.Tick()==wantTick&&npcs.SameAcceptedFrame(mixedNpcs[self-2],checkedAt)&&
                        npcs.Fresh(deadline)&&!npcs.Fresh(deadline+1)&&
                        guest.Tick()==mixedTick&&guest.SameAcceptedFrame(mixedHumans[self-2],checkedAt)&&
                        guest.Fresh(old.receiptMs+80)&&!guest.Fresh(old.receiptMs+81)&&
                        barrier.MatchesForApplication(key,guestScene,guest,npcs,checkedAt));
                    if(step==2){assert(checkedAt==deadline);++mixedInstallNewBoundary;}
                    const auto& selected=step?*mixedSecond:(slow?*cadenceProgress:*mixedFirst);
                    const auto& values=step?mixedSecondValues:(slow?cadenceValues:mixedFirstValues);
                    const auto& installedValues=skipInstall?cadenceValues:values;
                    const unsigned changes=step==2?0u:(step==1?(slow?2u:1u):(slow?0u:1u));
                    const uint32_t changed=step==0?(uint32_t(1)<<4):(step==1?(uint32_t(1)<<12):0u);
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    GuestSceneDisplayFrame display{};
                    assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                        ticket,&selected,progressScope,progressIds,key,guestScene,barrier,guest,npcs,
                        [&]()noexcept{return checkedAt;},display)&&display.battle.visible&&
                        !display.battle.replaceAll&&display.battle.humanTick==mixedTick&&
                        display.battle.npcTick==wantTick&&display.battle.allyMask==visible&&
                        !display.battle.allyChangedMask&&display.battle.npcMask==newNpcBits&&
                        display.battle.npcChangedMask==changed&&
                        display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                        !display.objectives.update.replaceAll&&display.objectives.update.scope==progressScope&&
                        display.objectives.update.humanTick==mixedTick&&display.objectives.update.npcTick==wantTick&&
                        display.objectives.update.rows.size()==changes&&display.objectiveRows.size()==values.size());
                    for(unsigned i=0;i<changes;++i){
                        const size_t row=step==0?0u:(slow?i:1u);
                        assert(display.objectives.update.rows[i].row==row&&
                            display.objectives.update.rows[i].value==values[row]);
                        ++mixedInstallPatches;
                    }
                    if(skipInstall)++mixedInstallSkipped;
                    else{assert(rosterModels[self-2].Install(display));++mixedInstallInstalls;}
                    const auto model=rosterModels[self-2].ReadInstalled();
                    assert(model&&model->visible&&model->scope==progressScope&&
                        SameOriginalGuestCanonicalScope(model->launch,key)&&
                        model->humanTick==mixedTick&&model->npcTick==(skipInstall?13u:wantTick)&&
                        model->allyMask==visible&&model->npcMask==newNpcBits&&
                        model->objectives.size()==installedValues.size());
                    for(size_t i=0;i<values.size();++i){
                        assert(display.objectiveRows[i]==values[i]&&model->objectives[i]==installedValues[i]);
                        ++mixedInstallObjectiveRows;
                    }
                    for(uint8_t slot=0;slot<32;++slot){
                        OriginalNpcValue want{},installed{};
                        if(slot==4){want={4,1,110,210,310,0};installed=skipInstall?OriginalNpcValue{4,0,110,210,310,800}:want;}
                        if(slot==12){want={12,0,120,220,320,step?375:450};installed=want;}
                        assert(display.battle.npcs[slot]==want&&model->npcs[slot]==installed);
                        OriginalNpcValue received{};
                        const bool has=bool(newNpcBits&(uint32_t(1)<<slot));
                        assert(npcs.Read(slot,checkedAt,received)==has);
                        if(has){assert(received==want);++mixedInstallNpcRows;}
                    }
                    const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],ticket,key,
                        guestScene,barrier,guest,npcs,motionGates[self],motionPools[self],
                        motionIdentities[self],true,true,checkedAt);
                    CommittedBodyMotionDisplayState quiet{};
                    assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,quiet)&&
                        !quiet.display.replaceAll&&!quiet.display.addedMask&&!quiet.display.retiredMask&&
                        !quiet.display.movedMask&&quiet.display.current.ticket==ticket&&
                        quiet.display.current.self==self&&quiet.display.current.sourceTick==mixedTick&&
                        quiet.display.current.receiptMs==old.receiptMs&&quiet.display.current.visibleMask==visible&&
                        quiet.display.current.localLifetime==old.localLifetime);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=bool(visible&(1u<<(id-1)));
                        assert(quiet.desiredClip[id]==(has?1u:0u));
                        if(!has){
                            assert(!model->allies[id].id&&!display.battle.allies[id].id&&
                                !quiet.display.current.bodies[id].id);
                            continue;
                        }
                        const auto& row=old.bodies[id];
                        OriginalHostAvatar got{};
                        assert(guest.ReadRemote(id,checkedAt,got)&&model->allies[id]==got&&
                            display.battle.allies[id]==got&&got.x==row.xCm&&got.y==row.yCm&&
                            got.z==row.zCm&&got.yaw==row.yawCentiDeg&&got.flags==row.flags&&
                            SameBodyDisplayAssignment(quiet.display.current.bodies[id],row)&&
                            SameBodyDisplayPose(quiet.display.current.bodies[id],row));
                        ++mixedInstallBodyRows;
                    }
                    ++mixedInstallPolls;
                }
            }
            assert(world.worldFrames==mixedWorld&&world.updates==mixedUpdates&&
                latePublisher.AcceptedTick()==mixedTick&&acceptedLateTick==mixedTick&&!scheduler.Quarantined());
            ++mixedInstallCases;

            // All three current sources advance together. A consumer
            // may poll without installing a model; the next absolute model
            // must recover the missed P1 pose, removed NPC and objective.
            const auto triStartWorld=world.worldFrames;
            const auto triStartTick=acceptedLateTick;
            const auto triStartUpdates=world.updates;
            const auto triStartX=world.x;
            const auto triStartBodies=motionPrevious;
            auto triNpcBaseline=motionNpcs;
            auto triFirstValues=mixedSecondValues;
            triFirstValues[0].counter+=2;
            auto triSecondValues=triFirstValues;
            triSecondValues[1].counter+=4;
            const auto triFirst=CaptureCommittedHostObjectives(host,ticket,progressScope,triFirstValues);
            const auto triSecond=CaptureCommittedHostObjectives(host,ticket,progressScope,triSecondValues);
            assert(triFirst&&triSecond&&triFirst->scope==progressScope&&triSecond->scope==progressScope&&
                triFirst->records!=mixedSecond->records&&triSecond->records!=triFirst->records);
            triInstallObjectiveCaptures+=2;
            constexpr uint32_t triKeepBit=uint32_t(1)<<12,triAddedBit=uint32_t(1)<<7;
            for(unsigned round=0;round<2;++round){
                advance();
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(101+stage),0,int32_t(ticket.stage),
                    42,0,int32_t(ticket.nonce),mask,401,22,33,44,
                    int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;for(auto word:prefix)words[at++]=word;
                for(uint8_t id=2;id<=count;++id){
                    auto& e=expected[id];
                    e={id,++sequence,ticket.scene_epoch,
                        0,0,int16_t(500*id),0,0,0};
                    const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                        e.flags,e.lookX,e.lookY,250};
                    for(auto word:row)words[at++]=word;
                }
                ++now;const auto time=Clock::time_point{milliseconds(now)};
                assert(inbox.IngestScoped(words.data(),at,time,time,[&]{return time;})==
                    unsigned(count-1));
                const auto beforeX=world.x,beforeY=world.y,beforeZ=localZ;
                assert(!world.suppressedDisplacementMask);
                const auto batch=PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,
                    stage+1,frame,true,true,time);
                assert(batch);check(*batch,expected,frame);
                const auto updates=world.updates,connected=world.connected;
                assert(world.active==1&&!world.batch);
                world.visits=0;world.batch=&*batch;++world.worldFrames;
                const auto updated=scheduler.TickHumans(io,frame);
                world.batch=nullptr;
                assert(updated==OriginalHumanUpdateStatus::Updated&&world.active==1&&
                    world.visits==unsigned(count-1)&&!world.updates[1]&&!world.connected[1]&&
                    world.x[1]==beforeX[1]&&world.y[1]==beforeY[1]);
                for(uint8_t id=2;id<=count;++id){
                    assert(world.order[id-2]==id&&world.updates[id]==updates[id]+1&&
                        world.connected[id]==connected[id]+1&&
                        world.x[id]==beforeX[id]&&world.y[id]==beforeY[id]);
                    const auto& port=batch->ports[id-2];
                    assert(port.connected&&port.sequence==expected[id].sequence&&
                        !port.lx&&!port.ly&&!port.rx&&!port.ry&&
                        !port.analog[0]&&!port.analog[7]);
                    ++triInstallVisits;
                }
                // Independent post-update sample, after the neutral pad
                // visits and restoration of P1, before host capture.
                assert(world.x==beforeX&&world.y==beforeY&&localZ==beforeZ);
                if(!round)world.x[1]+=31;
                else world.x[2]-=29;
                for(uint8_t id=1;id<=count;++id){
                    assert(world.x[id]==triStartX[id]+(id==1?31:(round&&id==2?-29:0))&&
                        world.y[id]==beforeY[id]&&localZ[id]==beforeZ[id]);
                }
                std::array<HostWorldReadbackRow,4> rows{};
                for(uint8_t id=1;id<=count;++id)
                    rows[count-id]={scene.originalScene,lateGenerations[id],frame,
                        {id,world.x[id],world.y[id],localZ[id],localYaw[id],localFlags[id]}};
                const auto captured=CaptureCommittedHostWorldReadback(host,ticket,lanes,
                    scene.originalScene,frame,42,updated,true,lateGenerations,
                    std::span<const HostWorldReadbackRow>(rows.data(),count));
                assert(captured&&captured->ticket==ticket&&captured->originalFrame==frame);
                for(uint8_t id=1;id<=count;++id){
                    const OriginalHostAvatar want{id,world.x[id],world.y[id],localZ[id],
                        localYaw[id],localFlags[id]};
                    assert(captured->humans[id]==want);++triInstallCaptures;
                }
                const uint64_t capturedAt=now;
                unsigned offers=0;
                const auto accepted=latePublisher.Offer(host,ticket,*captured,capturedAt,
                    [&](const MissionTicket& live,uint64_t native,uint32_t originalFrame,
                            uint32_t revision)noexcept{
                        return live==ticket&&native==scene.originalScene&&originalFrame==frame&&
                            revision==42&&world.active==1&&!world.batch;
                    },[&]()noexcept{return capturedAt+1;},
                    [&](const HostReadbackPublication& proposed)noexcept{
                        ++offers;
                        return proposed.views.ticket==ticket&&proposed.views.originalFrame==frame&&
                            proposed.views.wireTick==acceptedLateTick+1&&proposed.capturedAtMs==capturedAt&&
                            proposed.nativeScene==scene.originalScene&&proposed.rosterRevision==42;
                    });
                assert(accepted&&offers==1&&latePublisher.AcceptedTick()==acceptedLateTick+1);
                ++acceptedLateTick;++triInstallFrames;
                const auto hostSample=IngestCommittedHostPoseFrame(host,ticket,*captured,
                    scene.originalScene,frame,42,true,acceptedLateTick,lateHost,capturedAt,capturedAt+2);
                assert(hostSample&&hostSample->receiptMs==capturedAt&&hostSample->tick==acceptedLateTick);
                PuppetPoseBatch hostPinned{};
                assert(reboundGate.AcceptContinuing(reboundPool,reboundIds,*hostSample,
                    capturedAt+2,hostPinned)&&!reboundGate.Invalidated()&&localGate.Invalidated());
                const auto hostOld=reboundPrevious;
                for(unsigned repeat=0;repeat<2;++repeat){
                    const auto body=ReadCommittedHostPuppetValues(host,ticket,42,lateHost,
                        reboundGate,reboundPool,reboundIds,true,true,true,capturedAt+2+repeat);
                    CommittedBodyMotionDisplayState clip{};
                    assert(body&&clipHost.Poll(ticket,1,reboundLifetime,42,body,clip)&&
                        !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                        clip.display.movedMask==(!repeat&&round?2u:0u)&&
                        clip.display.current.ticket==ticket&&clip.display.current.self==1&&
                        clip.display.current.sourceTick==acceptedLateTick&&
                        clip.display.current.receiptMs==capturedAt&&
                        clip.display.current.localLifetime==reboundLifetime&&
                        clip.display.current.visibleMask==remote&&!clip.display.current.bodies[1].id);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=id>=2&&id<=count;
                        assert(clip.desiredClip[id]==(has?1u:0u));
                        if(!has){assert(!clip.display.current.bodies[id].id);continue;}
                        const auto& row=clip.display.current.bodies[id];
                        const auto& want=captured->humans[id];
                        assert(SameBodyDisplayAssignment(row,hostOld.bodies[id])&&
                            (!SameBodyDisplayPose(row,hostOld.bodies[id]))==bool(round&&id==2)&&
                            row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                            row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                        ++triInstallHostRows;
                    }
                    reboundPrevious=clip.display.current;++triInstallHostPolls;
                }
                for(uint8_t self=2;self<=count;++self){
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    const auto& view=accepted->views.guests[self-2];
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    auto& gate=motionGates[self];
                    const auto& pool=motionPools[self];const auto& ids=motionIdentities[self];
                    const auto old=motionPrevious[self];
                    const bool skipInstall=!round&&self!=count;
                    const uint64_t receipt=old.receiptMs+(round?10u:30u),checkedAt=receipt+2;
                    assert(receipt==triStartBodies[self].receiptMs+(round?40u:30u));
                    const uint64_t guestScene=400u+4u*stage+self;
                    const uint64_t npcAt=round?receipt:triStartBodies[self].receiptMs+25;
                    const uint64_t npcDeadline=npcAt+(round?15u:20u);
                    const uint32_t wantNpcTick=round?17u:16u;
                    const uint32_t wantNpcMask=triKeepBit|(round?triAddedBit:0u);
                    const int32_t firstNpc[]={int32_t(ticket.scene_epoch),16,1,
                        12,120,220,320,375,0};
                    const int32_t secondNpc[]={int32_t(ticket.scene_epoch),17,2,
                        7,170,270,370,650,0,12,120,220,320,375,0};
                    assert(npcs.SameAcceptedFrame(triNpcBaseline[self-2],npcAt));
                    if(!round){
                        assert(npcs.Fresh(npcAt)&&!npcs.Fresh(npcAt+1));
                        ++triInstallOldBoundary;
                    }
                    assert(npcs.IngestScoped(key,round?secondNpc:firstNpc,round?15u:9u,
                        npcAt,round?15u:20u));
                    triNpcBaseline[self-2]=npcs;++triInstallNpcAccepted;
                    const auto sample=IngestCommittedGuestPoseFrame(motionMissions[self-2],
                        ticket,key,true,guest,std::span<const int32_t>(view.words.data(),view.count),
                        receipt,80,[&]()noexcept{return checkedAt;});
                    assert(sample&&sample->tick==acceptedLateTick&&sample->receiptMs==receipt&&
                        guest.Fresh(receipt+80)&&!guest.Fresh(receipt+81)&&
                        npcs.Tick()==wantNpcTick&&npcs.SameAcceptedFrame(triNpcBaseline[self-2],checkedAt)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.Observe(key,guestScene,guest,npcs,checkedAt));
                    PuppetPoseBatch pinned{};
                    assert(gate.AcceptContinuing(pool,ids,*sample,checkedAt,pinned)&&!gate.Invalidated());
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    const uint8_t moved=uint8_t((round?2u:1u)&visible);
                    const auto& selected=round?*triSecond:*triFirst;
                    const auto& values=round?triSecondValues:triFirstValues;
                    const auto& installedValues=skipInstall?mixedSecondValues:values;
                    for(unsigned repeat=0;repeat<(round?2u:1u);++repeat){
                        const uint64_t pollAt=checkedAt+repeat;
                        GuestSceneDisplayFrame display{};
                        assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                            ticket,&selected,progressScope,progressIds,key,guestScene,
                            barrier,guest,npcs,[&]()noexcept{return pollAt;},display)&&
                            display.battle.visible&&!display.battle.replaceAll&&
                            display.battle.humanTick==acceptedLateTick&&display.battle.npcTick==wantNpcTick&&
                            display.battle.allyMask==visible&&
                            display.battle.allyChangedMask==(repeat?0:moved)&&
                            display.battle.npcMask==wantNpcMask&&
                            display.battle.npcChangedMask==(repeat?0u:(round?triAddedBit:(uint32_t(1)<<4)))&&
                            display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                            !display.objectives.update.replaceAll&&
                            display.objectives.update.scope==progressScope&&
                            display.objectives.update.humanTick==acceptedLateTick&&
                            display.objectives.update.npcTick==wantNpcTick&&
                            display.objectives.update.rows.size()==(repeat?0u:1u));
                        if(!repeat){
                            assert(display.objectives.update.rows[0].row==round&&
                                display.objectives.update.rows[0].value==values[round]);
                            ++triInstallPatches;
                        }
                        if(skipInstall)++triInstallSkipped;
                        else{assert(rosterModels[self-2].Install(display));++triInstallInstalls;}
                        const auto model=rosterModels[self-2].ReadInstalled();
                        assert(model&&model->visible&&model->scope==progressScope&&
                            SameOriginalGuestCanonicalScope(model->launch,key)&&
                            model->humanTick==(skipInstall?triStartTick:acceptedLateTick)&&
                            model->npcTick==(skipInstall?15u:wantNpcTick)&&
                            model->allyMask==visible&&model->npcMask==(skipInstall?newNpcBits:wantNpcMask)&&
                            model->objectives.size()==installedValues.size()&&
                            display.objectiveRows.size()==values.size());
                        for(size_t i=0;i<values.size();++i){
                            assert(model->objectives[i]==installedValues[i]&&display.objectiveRows[i]==values[i]);
                            ++triInstallObjectiveRows;
                        }
                        for(uint8_t slot=0;slot<32;++slot){
                            OriginalNpcValue want{};
                            if(slot==7&&round)want={7,0,170,270,370,650};
                            if(slot==12)want={12,0,120,220,320,375};
                            auto installed=want;
                            if(skipInstall&&slot==4)installed={4,1,110,210,310,0};
                            assert(model->npcs[slot]==installed&&display.battle.npcs[slot]==want);
                            OriginalNpcValue got{};
                            const bool has=bool(wantNpcMask&(uint32_t(1)<<slot));
                            assert(npcs.Read(slot,pollAt,got)==has);
                            if(has){assert(got==want);++triInstallNpcRows;}
                        }
                        const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                            ticket,key,guestScene,barrier,guest,npcs,gate,pool,ids,true,true,pollAt);
                        CommittedBodyMotionDisplayState clip{};
                        assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,clip)&&
                            !clip.display.replaceAll&&!clip.display.addedMask&&!clip.display.retiredMask&&
                            clip.display.movedMask==(repeat?0:moved)&&
                            clip.display.current.ticket==ticket&&clip.display.current.self==self&&
                            clip.display.current.sourceTick==acceptedLateTick&&
                            clip.display.current.receiptMs==receipt&&
                            clip.display.current.localLifetime==old.localLifetime&&
                            clip.display.current.visibleMask==visible&&
                            npcs.SameAcceptedFrame(triNpcBaseline[self-2],pollAt));
                        for(uint8_t id=1;id<=4;++id){
                            const uint8_t bit=uint8_t(1u<<(id-1));
                            const bool has=bool(visible&bit);
                            assert(clip.desiredClip[id]==(has?1u:0u));
                            if(!has){
                                assert(!model->allies[id].id&&!clip.display.current.bodies[id].id);
                                continue;
                            }
                            const auto& row=clip.display.current.bodies[id];
                            const auto& want=captured->humans[id];
                            auto installed=want;
                            if(skipInstall){
                                const auto& prior=triStartBodies[self].bodies[id];
                                installed={id,prior.xCm,prior.yCm,prior.zCm,prior.yawCentiDeg,prior.flags};
                            }
                            if(round&&id==1&&!repeat&&self!=count){
                                assert(want.x==triStartX[1]+31&&!(moved&bit)&&
                                    model->allies[id]==want&&model->npcs[4]==OriginalNpcValue{}&&
                                    !(model->npcMask&(uint32_t(1)<<4)));
                                ++triInstallRecovered;
                            }
                            OriginalHostAvatar got{};
                            assert(guest.ReadRemote(id,pollAt,got)&&got==want&&model->allies[id]==installed&&
                                display.battle.allies[id]==want&&
                                SameBodyDisplayAssignment(row,old.bodies[id])&&
                                (!SameBodyDisplayPose(row,old.bodies[id]))==bool(moved&bit)&&
                                row.xCm==want.x&&row.yCm==want.y&&row.zCm==want.z&&
                                row.yawCentiDeg==want.yaw&&row.flags==want.flags);
                            ++triInstallBodyRows;
                        }
                        motionPrevious[self]=clip.display.current;++triInstallGuestPolls;
                    }
                }
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==triStartWorld+2&&
                acceptedLateTick==triStartTick+2&&world.x[1]==triStartX[1]+31&&world.x[2]==triStartX[2]-29&&
                !world.suppressedDisplacementMask&&latePublisher.AcceptedTick()==acceptedLateTick);
            for(uint8_t id=2;id<=count;++id)
                assert(world.updates[id]==triStartUpdates[id]+2);
            ++triInstallCases;

            // A fresh EMPTY NPC table is a valid battle source, not a
            // hidden scene or absent source. Objectives can progress
            // independently during this interval and survive repopulation.
            // No human publication or controller sample is renewed.
            const auto emptyProgressWorld=world.worldFrames;
            const auto emptyProgressUpdates=world.updates;
            const auto emptyProgressTick=acceptedLateTick;
            const auto emptyProgressHumans=lateGuests;
            const auto emptyProgressBodies=motionPrevious;
            auto emptyProgressNpcs=motionNpcs;
            auto emptyFirstValues=triSecondValues;
            emptyFirstValues[0].counter+=1;
            auto emptySecondValues=emptyFirstValues;
            emptySecondValues[1].counter+=2;
            emptySecondValues[1].state=2; // opaque detached value, not native enum
            const auto emptyFirst=CaptureCommittedHostObjectives(host,ticket,progressScope,emptyFirstValues);
            const auto emptySecond=CaptureCommittedHostObjectives(host,ticket,progressScope,emptySecondValues);
            assert(emptyFirst&&emptySecond&&emptyFirst->scope==progressScope&&
                emptySecond->scope==progressScope&&emptyFirst->records!=triSecond->records&&
                emptySecond->records!=emptyFirst->records);
            emptyProgressCaptures+=2;
            for(unsigned step=0;step<4;++step){
                for(uint8_t self=2;self<=count;++self){
                    const auto& old=emptyProgressBodies[self];
                    constexpr std::array<uint64_t,4> offsets{15,20,40,50};
                    constexpr std::array<uint64_t,4> deadlines{20,40,50,50};
                    const uint64_t at=old.receiptMs+offsets[step];
                    const uint64_t deadline=old.receiptMs+deadlines[step];
                    const uint64_t guestScene=400u+4u*stage+self;
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    assert(npcs.SameAcceptedFrame(emptyProgressNpcs[self-2],at)&&
                        npcs.Fresh(at)&&!npcs.Fresh(at+1));
                    ++emptyProgressBoundary;
                    const uint32_t npcTick=18u+(step<3?step:2u);
                    const uint32_t npcMask=step<2?0u:triAddedBit;
                    const uint32_t npcChanged=step==0?(triAddedBit|triKeepBit):
                        (step==2?triAddedBit:0u);
                    if(step<3){
                        const int32_t empty[]={int32_t(ticket.scene_epoch),int32_t(npcTick),0};
                        const int32_t returned[]={int32_t(ticket.scene_epoch),int32_t(npcTick),1,
                            7,180,280,380,500,0};
                        assert(npcs.IngestScoped(key,step<2?empty:returned,step<2?3u:9u,
                            at,deadline-at)&&barrier.Observe(key,guestScene,guest,npcs,at));
                        emptyProgressNpcs[self-2]=npcs;++emptyProgressAccepted;
                    }
                    assert(npcs.Tick()==npcTick&&npcs.SameAcceptedFrame(emptyProgressNpcs[self-2],at)&&
                        npcs.Fresh(deadline)&&!npcs.Fresh(deadline+1)&&
                        guest.Tick()==emptyProgressTick&&guest.SameAcceptedFrame(emptyProgressHumans[self-2],at)&&
                        guest.Fresh(old.receiptMs+80)&&!guest.Fresh(old.receiptMs+81)&&
                        barrier.MatchesForApplication(key,guestScene,guest,npcs,at));
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    const auto& selected=step?*emptySecond:*emptyFirst;
                    const auto& values=step?emptySecondValues:emptyFirstValues;
                    GuestSceneDisplayFrame display{};
                    assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                        ticket,&selected,progressScope,progressIds,key,guestScene,
                        barrier,guest,npcs,[&]()noexcept{return at;},display)&&
                        display.battle.visible&&!display.battle.replaceAll&&
                        display.battle.scope==progressScope&&
                        SameOriginalGuestCanonicalScope(display.battle.launch,key)&&
                        display.battle.humanTick==emptyProgressTick&&display.battle.npcTick==npcTick&&
                        display.battle.allyMask==visible&&!display.battle.allyChangedMask&&
                        display.battle.npcMask==npcMask&&display.battle.npcChangedMask==npcChanged&&
                        display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                        !display.objectives.update.replaceAll&&display.objectives.update.scope==progressScope&&
                        display.objectives.update.humanTick==emptyProgressTick&&
                        display.objectives.update.npcTick==npcTick&&
                        display.objectives.update.rows.size()==(step<2?1u:0u)&&
                        display.objectiveRows.size()==values.size());
                    if(step<2){
                        assert(display.objectives.update.rows[0].row==step&&
                            display.objectives.update.rows[0].value==values[step]);
                        ++emptyProgressPatches;
                    }
                    assert(rosterModels[self-2].Install(display));++emptyProgressInstalls;
                    const auto model=rosterModels[self-2].ReadInstalled();
                    assert(model&&model->visible&&model->scope==progressScope&&
                        SameOriginalGuestCanonicalScope(model->launch,key)&&
                        model->humanTick==emptyProgressTick&&model->npcTick==npcTick&&
                        model->allyMask==visible&&model->npcMask==npcMask&&
                        model->objectives.size()==values.size());
                    for(size_t i=0;i<values.size();++i){
                        assert(model->objectives[i]==values[i]&&display.objectiveRows[i]==values[i]);
                        ++emptyProgressObjectiveRows;
                    }
                    for(uint8_t slot=0;slot<32;++slot){
                        const bool has=slot==7&&step>=2;
                        const OriginalNpcValue want=has?OriginalNpcValue{7,0,180,280,380,500}:OriginalNpcValue{};
                        OriginalNpcValue got{};
                        assert(model->npcs[slot]==want&&display.battle.npcs[slot]==want&&
                            npcs.Read(slot,at,got)==has);
                        if(has){assert(got==want);++emptyProgressNpcRows;}
                    }
                    const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                        ticket,key,guestScene,barrier,guest,npcs,motionGates[self],
                        motionPools[self],motionIdentities[self],true,true,at);
                    CommittedBodyMotionDisplayState quiet{};
                    assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,quiet)&&
                        !quiet.display.replaceAll&&!quiet.display.addedMask&&!quiet.display.retiredMask&&
                        !quiet.display.movedMask&&quiet.display.current.ticket==ticket&&
                        quiet.display.current.self==self&&quiet.display.current.sourceTick==emptyProgressTick&&
                        quiet.display.current.receiptMs==old.receiptMs&&
                        quiet.display.current.localLifetime==old.localLifetime&&
                        quiet.display.current.visibleMask==visible);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=bool(visible&(1u<<(id-1)));
                        assert(quiet.desiredClip[id]==(has?1u:0u));
                        if(!has){
                            assert(!model->allies[id].id&&!display.battle.allies[id].id&&
                                !quiet.display.current.bodies[id].id);continue;
                        }
                        const auto& row=old.bodies[id];
                        OriginalHostAvatar got{};
                        assert(guest.ReadRemote(id,at,got)&&model->allies[id]==got&&
                            display.battle.allies[id]==got&&got.x==row.xCm&&got.y==row.yCm&&
                            got.z==row.zCm&&got.yaw==row.yawCentiDeg&&got.flags==row.flags&&
                            SameBodyDisplayAssignment(quiet.display.current.bodies[id],row)&&
                            SameBodyDisplayPose(quiet.display.current.bodies[id],row));
                        ++emptyProgressBodyRows;
                    }
                    if(step<2)++emptyProgressEmpty;else ++emptyProgressRepopulated;
                    ++emptyProgressPolls;
                }
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==emptyProgressWorld&&
                world.updates==emptyProgressUpdates&&acceptedLateTick==emptyProgressTick&&
                latePublisher.AcceptedTick()==emptyProgressTick);
            ++emptyProgressCases;

            // Exercise the complete 32-slot NPC table independently of
            // the frozen human source and complete objective selection.
            // Removing the two edge slots must not shift any interior slot.
            // Their reappearance is a value membership change, NOT proof
            // that any particular original native actor was respawned.
            const auto fullBattleWorld=world.worldFrames;
            const auto fullBattleUpdates=world.updates;
            const auto fullBattleTick=acceptedLateTick;
            const auto fullBattleHumans=lateGuests;
            const auto fullBattleBodies=motionPrevious;
            auto fullBattleNpcs=motionNpcs;
            constexpr uint32_t allNpcBits=0xffffffffu;
            constexpr uint32_t edgeNpcBits=uint32_t(1)|(uint32_t(1)<<31);
            constexpr uint32_t healthNpcBit=uint32_t(1)<<15;
            for(unsigned step=0;step<4;++step){
                const uint32_t npcTick=21u+(step<3?step:2u);
                const uint32_t npcMask=step==1?(allNpcBits&~edgeNpcBits):allNpcBits;
                const uint32_t changed=step==0?(allNpcBits&~triAddedBit):
                    (step==1?(edgeNpcBits|healthNpcBit):(step==2?edgeNpcBits:0u));
                std::array<OriginalNpcValue,32> wanted{};
                for(uint8_t slot=0;slot<32;++slot){
                    if(!(npcMask&(uint32_t(1)<<slot)))continue;
                    if(slot==7){wanted[slot]={7,0,180,280,380,500};continue;}
                    const int32_t s=int32_t(slot);
                    const int32_t dx=step>=2&&(slot==0||slot==31)?25:0;
                    wanted[slot]={slot,0,-200+10*s+dx,300+11*s,-400+12*s,
                        slot==15&&step?450:600+10*s};
                }
                std::array<int32_t,195> words{};
                words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(npcTick);
                words[2]=step==1?30:32;
                size_t n=3;
                for(uint8_t slot=0;slot<32;++slot){
                    if(!(npcMask&(uint32_t(1)<<slot)))continue;
                    const auto& v=wanted[slot];
                    const int32_t row[]={int32_t(slot),v.x,v.y,v.z,v.healthCenti,int32_t(v.flags)};
                    for(auto value:row)words[n++]=value;
                }
                assert(n==(step==1?183u:195u));
                for(uint8_t self=2;self<=count;++self){
                    const auto& old=fullBattleBodies[self];
                    const uint64_t at=old.receiptMs+50u+10u*step;
                    const uint64_t deadline=old.receiptMs+(step==3?80u:60u+10u*step);
                    const uint64_t guestScene=400u+4u*stage+self;
                    OriginalGuestLaunchMatchKey key{};
                    key.originalEpisode=240+stage;key.sceneEpoch=ticket.scene_epoch;
                    key.rosterRevision=42;key.tokenLo=uint32_t(ticket.nonce);
                    key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                    auto& guest=lateGuests[self-2];
                    auto& npcs=motionNpcs[self-2];
                    auto& barrier=motionBarriers[self-2];
                    assert(npcs.SameAcceptedFrame(fullBattleNpcs[self-2],at)&&
                        npcs.Fresh(at)&&!npcs.Fresh(at+1));
                    ++fullBattleBoundary;
                    if(step<3){
                        assert(npcs.IngestScoped(key,words.data(),n,at,10)&&
                            barrier.Observe(key,guestScene,guest,npcs,at));
                        fullBattleNpcs[self-2]=npcs;++fullBattleAccepted;
                    }
                    assert(npcs.Tick()==npcTick&&npcs.SameAcceptedFrame(fullBattleNpcs[self-2],at)&&
                        npcs.Fresh(deadline)&&!npcs.Fresh(deadline+1)&&
                        guest.Tick()==fullBattleTick&&guest.SameAcceptedFrame(fullBattleHumans[self-2],at)&&
                        guest.Fresh(old.receiptMs+80)&&!guest.Fresh(old.receiptMs+81)&&
                        barrier.MatchesForApplication(key,guestScene,guest,npcs,at));
                    if(step==3){assert(at==old.receiptMs+80);++fullBattleHumanBoundary;}
                    const uint8_t visible=uint8_t(mask&~(1u<<(self-1)));
                    GuestSceneDisplayFrame display{};
                    assert(rosterDisplays[self-2].RefreshAndPoll(motionMissions[self-2],
                        ticket,&*emptySecond,progressScope,progressIds,key,guestScene,
                        barrier,guest,npcs,[&]()noexcept{return at;},display)&&
                        display.battle.visible&&!display.battle.replaceAll&&
                        display.battle.scope==progressScope&&
                        SameOriginalGuestCanonicalScope(display.battle.launch,key)&&
                        display.battle.humanTick==fullBattleTick&&display.battle.npcTick==npcTick&&
                        display.battle.allyMask==visible&&!display.battle.allyChangedMask&&
                        display.battle.npcMask==npcMask&&display.battle.npcChangedMask==changed&&
                        display.objectives.mode==GuestObjectiveDisplayMode::Patch&&
                        !display.objectives.update.replaceAll&&display.objectives.update.scope==progressScope&&
                        display.objectives.update.humanTick==fullBattleTick&&
                        display.objectives.update.npcTick==npcTick&&
                        display.objectives.update.rows.empty()&&
                        display.objectiveRows.size()==emptySecondValues.size());
                    assert(rosterModels[self-2].Install(display));++fullBattleInstalls;
                    const auto model=rosterModels[self-2].ReadInstalled();
                    assert(model&&model->visible&&model->scope==progressScope&&
                        SameOriginalGuestCanonicalScope(model->launch,key)&&
                        model->humanTick==fullBattleTick&&model->npcTick==npcTick&&
                        model->allyMask==visible&&model->npcMask==npcMask&&
                        model->objectives.size()==emptySecondValues.size());
                    for(size_t i=0;i<emptySecondValues.size();++i){
                        assert(model->objectives[i]==emptySecondValues[i]&&
                            display.objectiveRows[i]==emptySecondValues[i]);
                        ++fullBattleObjectiveRows;
                    }
                    for(uint8_t slot=0;slot<32;++slot){
                        const uint32_t bit=uint32_t(1)<<slot;
                        const bool has=bool(npcMask&bit);
                        OriginalNpcValue got{};
                        assert(model->npcs[slot]==wanted[slot]&&display.battle.npcs[slot]==wanted[slot]&&
                            npcs.Read(slot,at,got)==has);
                        if(has){assert(got==wanted[slot]&&got.slot==slot);++fullBattleNpcRows;}
                        else assert(model->npcs[slot]==OriginalNpcValue{});
                        if(changed&bit)++fullBattleChanged;
                    }
                    const auto body=ReadCommittedGuestPuppetValues(motionMissions[self-2],
                        ticket,key,guestScene,barrier,guest,npcs,motionGates[self],
                        motionPools[self],motionIdentities[self],true,true,at);
                    CommittedBodyMotionDisplayState quiet{};
                    assert(body&&clipGuests[self-2].Poll(ticket,self,old.localLifetime,42,body,quiet)&&
                        !quiet.display.replaceAll&&!quiet.display.addedMask&&!quiet.display.retiredMask&&
                        !quiet.display.movedMask&&quiet.display.current.ticket==ticket&&
                        quiet.display.current.self==self&&quiet.display.current.sourceTick==fullBattleTick&&
                        quiet.display.current.receiptMs==old.receiptMs&&
                        quiet.display.current.localLifetime==old.localLifetime&&
                        quiet.display.current.visibleMask==visible);
                    for(uint8_t id=1;id<=4;++id){
                        const bool has=bool(visible&(1u<<(id-1)));
                        assert(quiet.desiredClip[id]==(has?1u:0u));
                        if(!has){
                            assert(!model->allies[id].id&&!display.battle.allies[id].id&&
                                !quiet.display.current.bodies[id].id);continue;
                        }
                        const auto& row=old.bodies[id];
                        OriginalHostAvatar got{};
                        assert(guest.ReadRemote(id,at,got)&&model->allies[id]==got&&
                            display.battle.allies[id]==got&&got.x==row.xCm&&got.y==row.yCm&&
                            got.z==row.zCm&&got.yaw==row.yawCentiDeg&&got.flags==row.flags&&
                            SameBodyDisplayAssignment(quiet.display.current.bodies[id],row)&&
                            SameBodyDisplayPose(quiet.display.current.bodies[id],row));
                        ++fullBattleBodyRows;
                    }
                    if(step==1)++fullBattleSparse;else ++fullBattleFull;
                    ++fullBattlePolls;
                }
            }
            assert(!scheduler.Quarantined()&&world.worldFrames==fullBattleWorld&&
                world.updates==fullBattleUpdates&&acceptedLateTick==fullBattleTick&&
                latePublisher.AcceptedTick()==fullBattleTick);
            ++fullBattleCases;
            assert(lanes.ReleaseAfterEngineTeardown(true));now+=10;
        }
    }
    assert(latestCases==12&&latestFrames==36&&latestSeedRows==28&&latestReports==24&&
        latestPreviews==48&&latestRows==112&&latestVisits==84&&latestHeld==12&&latestNeutral==12);
    std::cout<<"ORIGINAL_COMMITTED_HOST_SCHEDULED_LATEST_PAD_PASS cases="<<latestCases
        <<" frames="<<latestFrames<<" seeds="<<latestSeedRows<<" reports="<<latestReports
        <<" previews="<<latestPreviews<<" rows="<<latestRows<<" visits="<<latestVisits
        <<" held="<<latestHeld<<" neutral="<<latestNeutral<<" fixture only\n";
    assert(lateCases==12&&lateFrames==24&&lateSeeds==28&&lateReports==12&&
        latePreviews==36&&latePadRows==84&&lateVisits==56&&lateCaptures==24&&
        lateCaptureRows==80&&lateHostRows==80&&lateGuestViews==56&&lateRemoteRows==144);
    std::cout<<"ORIGINAL_COMMITTED_HOST_POST_UPDATE_INPUT_ISOLATION_PASS cases="<<lateCases
        <<" frames="<<lateFrames<<" seeds="<<lateSeeds<<" reports="<<lateReports
        <<" previews="<<latePreviews<<" padRows="<<latePadRows<<" visits="<<lateVisits
        <<" captures="<<lateCaptures<<" captureRows="<<lateCaptureRows<<" hostRows="<<lateHostRows
        <<" guestViews="<<lateGuestViews<<" remoteRows="<<lateRemoteRows<<" fixture only\n";
    assert(gapCases==12&&gapFrames==36&&gapRows==120&&gapVisits==84&&gapAttempts==36&&
        gapAccepted==24&&gapDeclined==12&&gapHostChecks==84&&gapGuestChecks==84&&gapRemoteRows==216);
    std::cout<<"ORIGINAL_COMMITTED_HOST_SCHEDULER_PUBLICATION_BACKPRESSURE_PASS cases="<<gapCases
        <<" frames="<<gapFrames<<" rows="<<gapRows<<" visits="<<gapVisits
        <<" attempts="<<gapAttempts<<" accepted="<<gapAccepted<<" declined="<<gapDeclined
        <<" hostChecks="<<gapHostChecks<<" guestChecks="<<gapGuestChecks
        <<" remoteRows="<<gapRemoteRows<<" fixture only\n";
    assert(silentCases==12&&silentFrames==60&&silentRows==200&&silentVisits==140&&
        silentConnected==96&&silentAbsent==44&&silentAllAbsent==12&&silentPartial==12&&
        silentGuestViews==140&&silentRemoteRows==360&&silentHostRows==200);
    std::cout<<"ORIGINAL_COMMITTED_HOST_SCHEDULER_SILENT_ROSTER_CONTINUITY_PASS cases="<<silentCases
        <<" frames="<<silentFrames<<" rows="<<silentRows<<" visits="<<silentVisits
        <<" connected="<<silentConnected<<" absent="<<silentAbsent<<" allAbsent="<<silentAllAbsent
        <<" partial="<<silentPartial<<" guestViews="<<silentGuestViews<<" remoteRows="<<silentRemoteRows
        <<" hostRows="<<silentHostRows<<" fixture only\n";
    assert(localCases==12&&localFrames==48&&localVisits==112&&localRows==160&&
        localOnly==12&&localConcurrent==12&&remoteOnly==12&&localHostRows==160&&
        localGuestViews==112&&localRemoteRows==288);
    std::cout<<"ORIGINAL_COMMITTED_HOST_SCHEDULER_LOCAL_MOTION_INDEPENDENCE_PASS cases="<<localCases
        <<" frames="<<localFrames<<" visits="<<localVisits<<" rows="<<localRows
        <<" localOnly="<<localOnly<<" concurrent="<<localConcurrent<<" remoteOnly="<<remoteOnly
        <<" hostRows="<<localHostRows<<" guestViews="<<localGuestViews
        <<" remoteRows="<<localRemoteRows<<" fixture only\n";
    assert(displayWarmFrames==18&&displayWarmVisible==30&&displayWarmHidden==24&&
        displayCurrent==160&&displayRows==400&&displayRepeated==160&&displayMovedBits==112&&
        displaySelfSuppressed==48&&displayUnchanged==64);
    std::cout<<"ORIGINAL_COMMITTED_HOST_LOCAL_MOTION_DISPLAY_PERSPECTIVES_PASS warmFrames="<<displayWarmFrames
        <<" warmVisible="<<displayWarmVisible<<" warmHidden="<<displayWarmHidden
        <<" current="<<displayCurrent<<" rows="<<displayRows<<" repeated="<<displayRepeated
        <<" movedBits="<<displayMovedBits<<" selfSuppressed="<<displaySelfSuppressed
        <<" unchanged="<<displayUnchanged<<" fixture only\n";

    assert(aimCases==12&&aimFrames==48&&aimVisits==112&&aimRows==160&&aimReports==64&&
        aimDisplay==160&&aimDisplayRows==400&&aimRepeated==160&&aimMoved==152&&
        aimSelfSuppressed==66&&aimUnchanged==46);
    std::cout<<"ORIGINAL_COMMITTED_HOST_STATIONARY_LOOK_ACTION_DISPLAY_PASS cases="<<aimCases
        <<" frames="<<aimFrames<<" visits="<<aimVisits<<" rows="<<aimRows<<" reports="<<aimReports
        <<" current="<<aimDisplay<<" displayRows="<<aimDisplayRows<<" repeated="<<aimRepeated
        <<" movedBits="<<aimMoved<<" selfSuppressed="<<aimSelfSuppressed
        <<" unchanged="<<aimUnchanged<<" fixture only\n";

    assert(excursionCases==12&&excursionFrames==36&&excursionVisits==84&&excursionRows==120&&
        excursionDeclined==12&&excursionAccepted==24&&excursionHeld==40&&excursionReturned==40&&
        excursionCurrent==40&&excursionDisplayRows==300&&excursionMoved==28&&excursionSelfSuppressed==12);
    std::cout<<"ORIGINAL_COMMITTED_HOST_UNPUBLISHED_EXCURSION_DISPLAY_PASS cases="<<excursionCases
        <<" frames="<<excursionFrames<<" visits="<<excursionVisits<<" rows="<<excursionRows
        <<" declined="<<excursionDeclined<<" accepted="<<excursionAccepted
        <<" held="<<excursionHeld<<" returned="<<excursionReturned<<" current="<<excursionCurrent
        <<" displayRows="<<excursionDisplayRows<<" movedBits="<<excursionMoved
        <<" selfSuppressed="<<excursionSelfSuppressed<<" fixture only\n";

    assert(recipientCases==12&&recipientFrames==24&&recipientVisits==56&&recipientRows==80&&
        recipientAccepted==24&&recipientHeld==12&&recipientCaught==12&&recipientDelivered==68&&
        recipientDisplayRows==200&&recipientMoved==88&&recipientNpcRefresh==12);
    std::cout<<"ORIGINAL_COMMITTED_HOST_RECIPIENT_EXCURSION_DIVERGENCE_PASS cases="<<recipientCases
        <<" frames="<<recipientFrames<<" visits="<<recipientVisits<<" rows="<<recipientRows
        <<" accepted="<<recipientAccepted<<" held="<<recipientHeld<<" caught="<<recipientCaught
        <<" delivered="<<recipientDelivered<<" displayRows="<<recipientDisplayRows
        <<" movedBits="<<recipientMoved<<" npcRefresh="<<recipientNpcRefresh<<" fixture only\n";

    assert(lossCases==6&&lossFrames==12&&lossVisits==24&&lossRows==36&&lossRetired==12&&
        lossHidden==12&&lossHostRows==24&&lossGuestViews==24&&lossGuestRows==56&&lossMoved==36);
    std::cout<<"ORIGINAL_COMMITTED_HOST_LOCAL_APPEARANCE_LOSS_CONTINUITY_PASS cases="<<lossCases
        <<" frames="<<lossFrames<<" visits="<<lossVisits<<" rows="<<lossRows
        <<" retired="<<lossRetired<<" hidden="<<lossHidden<<" hostRows="<<lossHostRows
        <<" guestViews="<<lossGuestViews<<" guestRows="<<lossGuestRows
        <<" movedBits="<<lossMoved<<" fixture only\n";

    assert(rebindCases==6&&rebindFrames==6&&rebindVisits==12&&rebindRows==18&&
        rebindAdded==12&&rebindHostRows==24&&rebindHostMoved==6&&rebindQuietHost==6&&
        rebindGuestViews==24&&rebindGuestRows==56&&rebindGuestMoved==18);
    std::cout<<"ORIGINAL_COMMITTED_HOST_LOCAL_APPEARANCE_REBIND_PASS cases="<<rebindCases
        <<" frames="<<rebindFrames<<" visits="<<rebindVisits<<" rows="<<rebindRows
        <<" added="<<rebindAdded<<" hostRows="<<rebindHostRows<<" hostMoved="<<rebindHostMoved
        <<" quietHost="<<rebindQuietHost<<" guestViews="<<rebindGuestViews
        <<" guestRows="<<rebindGuestRows<<" guestMoved="<<rebindGuestMoved<<" fixture only\n";

    assert(historyCases==6&&historyHostEndpoint==6&&historyHostMidpoint==6&&historyHostRows==24&&
        historyGuestSeeds==12&&historyGuestMidpoints==24&&historyGuestRepeat==12&&
        historyGuestRows==112&&historyOldGateHidden==6);
    std::cout<<"ORIGINAL_COMMITTED_HOST_REBIND_INTERPOLATION_HISTORY_PASS cases="<<historyCases
        <<" hostEndpoint="<<historyHostEndpoint<<" hostMidpoint="<<historyHostMidpoint
        <<" hostRows="<<historyHostRows<<" guestSeeds="<<historyGuestSeeds
        <<" guestMidpoints="<<historyGuestMidpoints<<" guestRepeat="<<historyGuestRepeat
        <<" guestRows="<<historyGuestRows<<" oldGateHidden="<<historyOldGateHidden<<" fixture only\n";

    assert(clipCases==6&&clipFrames==6&&clipVisits==12&&clipRows==18&&clipOldRetired==12&&
        clipHostPolls==18&&clipHostIdle==30&&clipHostWalk==6&&clipGuestPolls==60&&
        clipGuestRows==140&&clipGuestIdle==104&&clipGuestWalk==36&&clipGuestRepeat==12);
    std::cout<<"ORIGINAL_COMMITTED_HOST_REBIND_CLIP_HISTORY_PASS cases="<<clipCases
        <<" frames="<<clipFrames<<" visits="<<clipVisits<<" rows="<<clipRows
        <<" oldRetired="<<clipOldRetired<<" hostPolls="<<clipHostPolls
        <<" hostIdle="<<clipHostIdle<<" hostWalk="<<clipHostWalk<<" guestPolls="<<clipGuestPolls
        <<" guestRows="<<clipGuestRows<<" guestIdle="<<clipGuestIdle<<" guestWalk="<<clipGuestWalk
        <<" guestRepeat="<<clipGuestRepeat<<" fixture only\n";

    assert(stopCases==6&&stopFrames==24&&stopVisits==48&&stopRows==72&&
        stopHostPolls==24&&stopHostIdle==30&&stopHostWalk==18&&stopGuestPolls==48&&
        stopGuestRows==112&&stopGuestIdle==70&&stopGuestWalk==42&&
        stopStationaryHost==12&&stopStationaryFocus==12);
    std::cout<<"ORIGINAL_COMMITTED_HOST_STAGGERED_CLIP_STOP_RESUME_PASS cases="<<stopCases
        <<" frames="<<stopFrames<<" visits="<<stopVisits<<" rows="<<stopRows
        <<" hostPolls="<<stopHostPolls<<" hostIdle="<<stopHostIdle<<" hostWalk="<<stopHostWalk
        <<" guestPolls="<<stopGuestPolls<<" guestRows="<<stopGuestRows
        <<" guestIdle="<<stopGuestIdle<<" guestWalk="<<stopGuestWalk
        <<" stationaryHost="<<stopStationaryHost<<" stationaryFocus="<<stopStationaryFocus<<" fixture only\n";

    assert(progressCases==6&&progressCaptures==12&&progressGuestPolls==48&&
        progressNpcFirst==6&&progressObjectiveFirst==6&&progressConverged==12&&
        progressQuiet==12&&progressAllyRows==112&&progressBodyRows==112&&
        progressNpcRows==48&&progressObjectiveRows==96&&progressHostQuiet==6);
    std::cout<<"ORIGINAL_COMMITTED_HOST_STAGGERED_BATTLE_PROGRESS_SELECTION_PASS cases="<<progressCases
        <<" captures="<<progressCaptures<<" guestPolls="<<progressGuestPolls
        <<" npcFirst="<<progressNpcFirst<<" objectiveFirst="<<progressObjectiveFirst
        <<" converged="<<progressConverged<<" quiet="<<progressQuiet
        <<" allyRows="<<progressAllyRows<<" bodyRows="<<progressBodyRows
        <<" npcRows="<<progressNpcRows<<" objectiveRows="<<progressObjectiveRows
        <<" hostQuiet="<<progressHostQuiet<<" fixture only\n";

    assert(rosterCases==6&&rosterPolls==60&&rosterSeeds==12&&rosterDead==6&&
        rosterEmpty==6&&rosterHeld==12&&rosterReplacements==12&&rosterQuiet==12&&
        rosterNpcRows==78&&rosterBodyRows==140&&rosterObjectiveRows==120);
    std::cout<<"ORIGINAL_COMMITTED_HOST_NPC_ROSTER_REPLACEMENT_PASS cases="<<rosterCases
        <<" polls="<<rosterPolls<<" seeds="<<rosterSeeds<<" dead="<<rosterDead
        <<" empty="<<rosterEmpty<<" held="<<rosterHeld<<" replacements="<<rosterReplacements
        <<" quiet="<<rosterQuiet<<" npcRows="<<rosterNpcRows<<" bodyRows="<<rosterBodyRows
        <<" objectiveRows="<<rosterObjectiveRows<<" fixture only\n";

    assert(resumeCases==6&&resumeFrames==12&&resumeVisits==24&&resumeCaptures==36&&
        resumeHostPolls==24&&resumeHostRows==48&&resumeGuestPolls==48&&resumeBodyRows==112&&
        resumeNpcRows==96&&resumeObjectiveRows==96);
    std::cout<<"ORIGINAL_COMMITTED_HOST_MOTION_AFTER_NPC_REPLACEMENT_PASS cases="<<resumeCases
        <<" frames="<<resumeFrames<<" visits="<<resumeVisits<<" captures="<<resumeCaptures
        <<" hostPolls="<<resumeHostPolls<<" hostRows="<<resumeHostRows
        <<" guestPolls="<<resumeGuestPolls<<" bodyRows="<<resumeBodyRows
        <<" npcRows="<<resumeNpcRows<<" objectiveRows="<<resumeObjectiveRows<<" fixture only\n";

    assert(patchCases==6&&patchCaptures==12&&patchPolls==36&&patchInstalls==30&&
        patchHeld==6&&patchSkippedInstall==6&&patchConverged==12&&patchQuiet==12&&
        patchRows==24&&patchObjectiveRows==72&&patchInstalledRows==72&&
        patchBodyRows==84&&patchNpcRows==72);
    std::cout<<"ORIGINAL_COMMITTED_HOST_OBJECTIVE_PATCH_SKIP_RECOVERY_PASS cases="<<patchCases
        <<" captures="<<patchCaptures<<" polls="<<patchPolls<<" installs="<<patchInstalls
        <<" held="<<patchHeld<<" skippedInstall="<<patchSkippedInstall
        <<" converged="<<patchConverged<<" quiet="<<patchQuiet<<" patchRows="<<patchRows
        <<" objectiveRows="<<patchObjectiveRows<<" installedRows="<<patchInstalledRows
        <<" bodyRows="<<patchBodyRows<<" npcRows="<<patchNpcRows<<" fixture only\n";

    assert(npcTravelCases==6&&npcTravelPolls==36&&npcTravelAccepted==18&&
        npcTravelHeld==6&&npcTravelReturned==6&&npcTravelSkipped==6&&npcTravelQuiet==12&&
        npcTravelChanged==24&&npcTravelRows==72&&npcTravelBodies==84&&npcTravelObjectives==72);
    std::cout<<"ORIGINAL_COMMITTED_HOST_NPC_EXCURSION_DIVERGENCE_PASS cases="<<npcTravelCases
        <<" polls="<<npcTravelPolls<<" accepted="<<npcTravelAccepted<<" held="<<npcTravelHeld
        <<" returned="<<npcTravelReturned<<" skipped="<<npcTravelSkipped<<" quiet="<<npcTravelQuiet
        <<" changedRows="<<npcTravelChanged<<" npcRows="<<npcTravelRows
        <<" bodyRows="<<npcTravelBodies<<" objectiveRows="<<npcTravelObjectives<<" fixture only\n";

    assert(npcCadenceCases==6&&npcCadenceCaptures==6&&npcCadencePolls==60&&
        npcCadenceAccepted==24&&npcCadenceHeld==36&&npcCadenceBoundary==6&&
        npcCadencePatches==12&&npcCadenceRows==120&&npcCadenceBodies==140&&
        npcCadenceObjectives==120&&npcCadenceQuiet==12);
    std::cout<<"ORIGINAL_COMMITTED_HOST_NPC_UNCHANGED_TICK_CADENCE_PASS cases="<<npcCadenceCases
        <<" captures="<<npcCadenceCaptures<<" polls="<<npcCadencePolls
        <<" accepted="<<npcCadenceAccepted<<" held="<<npcCadenceHeld
        <<" boundary="<<npcCadenceBoundary<<" objectivePatches="<<npcCadencePatches
        <<" npcRows="<<npcCadenceRows<<" bodyRows="<<npcCadenceBodies
        <<" objectiveRows="<<npcCadenceObjectives<<" quiet="<<npcCadenceQuiet<<" fixture only\n";

    assert(stationaryCadenceCases==6&&stationaryCadenceFrames==18&&stationaryCadenceVisits==36&&
        stationaryCadenceCaptures==54&&stationaryCadenceHostPolls==36&&stationaryCadenceHostRows==72&&
        stationaryCadenceGuestPolls==72&&stationaryCadenceAccepted==30&&stationaryCadenceSkipped==6&&
        stationaryCadenceWalking==36&&stationaryCadenceIdle==36&&stationaryCadenceBoundary==6&&
        stationaryCadenceBodyRows==168&&stationaryCadenceNpcRows==144&&stationaryCadenceObjectiveRows==144);
    std::cout<<"ORIGINAL_COMMITTED_HOST_STATIONARY_RECIPIENT_CADENCE_PASS cases="<<stationaryCadenceCases
        <<" frames="<<stationaryCadenceFrames<<" visits="<<stationaryCadenceVisits
        <<" captures="<<stationaryCadenceCaptures<<" hostPolls="<<stationaryCadenceHostPolls
        <<" hostRows="<<stationaryCadenceHostRows<<" guestPolls="<<stationaryCadenceGuestPolls
        <<" accepted="<<stationaryCadenceAccepted<<" skipped="<<stationaryCadenceSkipped
        <<" walkingPolls="<<stationaryCadenceWalking<<" idlePolls="<<stationaryCadenceIdle
        <<" boundary="<<stationaryCadenceBoundary<<" bodyRows="<<stationaryCadenceBodyRows
        <<" npcRows="<<stationaryCadenceNpcRows<<" objectiveRows="<<stationaryCadenceObjectiveRows<<" fixture only\n";

    assert(heldPoseCases==6&&heldPoseFrames==24&&heldPoseVisits==48&&heldPoseCaptures==72&&
        heldPoseBlocked==12&&heldPoseResumed==12&&heldPoseNpcRefresh==12&&
        heldPoseHostPolls==48&&heldPoseHostRows==96&&heldPoseGuestPolls==96&&
        heldPoseBodyRows==224&&heldPoseNpcRows==192&&heldPoseObjectiveRows==192);
    std::cout<<"ORIGINAL_COMMITTED_HOST_HELD_INPUT_POSE_INDEPENDENCE_PASS cases="<<heldPoseCases
        <<" frames="<<heldPoseFrames<<" visits="<<heldPoseVisits<<" captures="<<heldPoseCaptures
        <<" blocked="<<heldPoseBlocked<<" resumed="<<heldPoseResumed<<" npcRefresh="<<heldPoseNpcRefresh
        <<" hostPolls="<<heldPoseHostPolls<<" hostRows="<<heldPoseHostRows
        <<" guestPolls="<<heldPoseGuestPolls<<" bodyRows="<<heldPoseBodyRows
        <<" npcRows="<<heldPoseNpcRows<<" objectiveRows="<<heldPoseObjectiveRows<<" fixture only\n";

    assert(passivePoseCases==6&&passivePoseFrames==12&&passivePoseVisits==24&&passivePoseCaptures==36&&
        passivePoseFocus==12&&passivePoseOther==8&&passivePoseHostPolls==24&&passivePoseHostRows==48&&
        passivePoseGuestPolls==48&&passivePoseBodyRows==112&&passivePoseNpcRows==96&&passivePoseObjectiveRows==96);
    std::cout<<"ORIGINAL_COMMITTED_HOST_NEUTRAL_INPUT_READBACK_MOTION_PASS cases="<<passivePoseCases
        <<" frames="<<passivePoseFrames<<" visits="<<passivePoseVisits<<" captures="<<passivePoseCaptures
        <<" focusDisplacements="<<passivePoseFocus<<" otherDisplacements="<<passivePoseOther
        <<" hostPolls="<<passivePoseHostPolls<<" hostRows="<<passivePoseHostRows
        <<" guestPolls="<<passivePoseGuestPolls<<" bodyRows="<<passivePoseBodyRows
        <<" npcRows="<<passivePoseNpcRows<<" objectiveRows="<<passivePoseObjectiveRows<<" fixture only\n";

    assert(excursionClipCases==6&&excursionClipFrames==12&&excursionClipVisits==24&&excursionClipCaptures==36&&
        excursionClipAccepted==18&&excursionClipSkipped==6&&excursionClipHostPolls==24&&excursionClipHostRows==48&&
        excursionClipGuestPolls==48&&excursionClipBodyRows==112&&excursionClipNpcRows==96&&excursionClipObjectiveRows==96&&
        excursionClipFastWalk==12&&excursionClipSlowIdle==24);
    std::cout<<"ORIGINAL_COMMITTED_HOST_RECIPIENT_EXCURSION_CLIP_HISTORY_PASS cases="<<excursionClipCases
        <<" frames="<<excursionClipFrames<<" visits="<<excursionClipVisits<<" captures="<<excursionClipCaptures
        <<" accepted="<<excursionClipAccepted<<" skipped="<<excursionClipSkipped
        <<" hostPolls="<<excursionClipHostPolls<<" hostRows="<<excursionClipHostRows
        <<" guestPolls="<<excursionClipGuestPolls<<" bodyRows="<<excursionClipBodyRows
        <<" npcRows="<<excursionClipNpcRows<<" objectiveRows="<<excursionClipObjectiveRows
        <<" fastWalk="<<excursionClipFastWalk<<" slowIdle="<<excursionClipSlowIdle<<" fixture only\n";

    assert(receiptClipCases==6&&receiptClipFrames==24&&receiptClipVisits==48&&receiptClipCaptures==72&&
        receiptClipHostPolls==48&&receiptClipHostRows==96&&receiptClipGuestPolls==96&&receiptClipBodyRows==224&&
        receiptClipNpcRows==192&&receiptClipObjectiveRows==192&&receiptClipFastWalk==12&&
        receiptClipSlowIdle==48&&receiptClipBoundary==6);
    std::cout<<"ORIGINAL_COMMITTED_HOST_RECEIPT_CADENCE_CLIP_THRESHOLD_PASS cases="<<receiptClipCases
        <<" frames="<<receiptClipFrames<<" visits="<<receiptClipVisits<<" captures="<<receiptClipCaptures
        <<" hostPolls="<<receiptClipHostPolls<<" hostRows="<<receiptClipHostRows
        <<" guestPolls="<<receiptClipGuestPolls<<" bodyRows="<<receiptClipBodyRows
        <<" npcRows="<<receiptClipNpcRows<<" objectiveRows="<<receiptClipObjectiveRows
        <<" fastWalk="<<receiptClipFastWalk<<" slowIdle="<<receiptClipSlowIdle
        <<" boundary="<<receiptClipBoundary<<" fixture only\n";

    assert(swappedClipCases==6&&swappedClipFrames==12&&swappedClipVisits==24&&swappedClipCaptures==36&&
        swappedClipHostPolls==24&&swappedClipHostRows==48&&swappedClipGuestPolls==48&&swappedClipBodyRows==112&&
        swappedClipNpcRows==96&&swappedClipObjectiveRows==96&&swappedClipNpcRefresh==12&&swappedClipBoundary==6&&
        swappedClipHeldIdle==12&&swappedClipHeldWalk==12&&swappedClipNewIdle==12&&swappedClipNewWalk==12);
    std::cout<<"ORIGINAL_COMMITTED_HOST_RECEIPT_CADENCE_CLIP_REVERSAL_PASS cases="<<swappedClipCases
        <<" frames="<<swappedClipFrames<<" visits="<<swappedClipVisits<<" captures="<<swappedClipCaptures
        <<" hostPolls="<<swappedClipHostPolls<<" hostRows="<<swappedClipHostRows
        <<" guestPolls="<<swappedClipGuestPolls<<" bodyRows="<<swappedClipBodyRows
        <<" npcRows="<<swappedClipNpcRows<<" objectiveRows="<<swappedClipObjectiveRows
        <<" npcRefresh="<<swappedClipNpcRefresh<<" boundary="<<swappedClipBoundary
        <<" heldIdle="<<swappedClipHeldIdle<<" heldWalk="<<swappedClipHeldWalk
        <<" newIdle="<<swappedClipNewIdle<<" newWalk="<<swappedClipNewWalk<<" fixture only\n";

    assert(interruptedClipCases==6&&interruptedClipFrames==36&&interruptedClipVisits==72&&interruptedClipCaptures==108&&
        interruptedClipHostPolls==72&&interruptedClipHostRows==144&&interruptedClipGuestPolls==144&&interruptedClipBodyRows==336&&
        interruptedClipNpcRows==288&&interruptedClipObjectiveRows==288&&interruptedClipNpcRefresh==12&&interruptedClipBoundary==12&&
        interruptedClipHeldIdle==36&&interruptedClipHeldWalk==36&&interruptedClipAllWalk==48&&interruptedClipAllIdle==24);
    std::cout<<"ORIGINAL_COMMITTED_HOST_INTERRUPTED_CLIP_STREAK_PASS cases="<<interruptedClipCases
        <<" frames="<<interruptedClipFrames<<" visits="<<interruptedClipVisits<<" captures="<<interruptedClipCaptures
        <<" hostPolls="<<interruptedClipHostPolls<<" hostRows="<<interruptedClipHostRows
        <<" guestPolls="<<interruptedClipGuestPolls<<" bodyRows="<<interruptedClipBodyRows
        <<" npcRows="<<interruptedClipNpcRows<<" objectiveRows="<<interruptedClipObjectiveRows
        <<" npcRefresh="<<interruptedClipNpcRefresh<<" boundary="<<interruptedClipBoundary
        <<" heldIdle="<<interruptedClipHeldIdle<<" heldWalk="<<interruptedClipHeldWalk
        <<" allWalk="<<interruptedClipAllWalk<<" allIdle="<<interruptedClipAllIdle<<" fixture only\n";

    assert(mixedInstallCases==6&&mixedInstallCaptures==12&&mixedInstallPolls==36&&mixedInstallAccepted==24&&
        mixedInstallSkipped==6&&mixedInstallInstalls==30&&mixedInstallPatches==24&&mixedInstallBodyRows==84&&
        mixedInstallNpcRows==72&&mixedInstallObjectiveRows==72&&mixedInstallOldBoundary==12&&mixedInstallNewBoundary==12);
    std::cout<<"ORIGINAL_COMMITTED_HOST_MIXED_BATTLE_OBJECTIVE_INSTALL_PASS cases="<<mixedInstallCases
        <<" captures="<<mixedInstallCaptures<<" polls="<<mixedInstallPolls<<" npcAccepted="<<mixedInstallAccepted
        <<" skippedInstalls="<<mixedInstallSkipped<<" installs="<<mixedInstallInstalls<<" patches="<<mixedInstallPatches
        <<" bodyRows="<<mixedInstallBodyRows<<" npcRows="<<mixedInstallNpcRows<<" objectiveRows="<<mixedInstallObjectiveRows
        <<" oldBoundary="<<mixedInstallOldBoundary<<" newBoundary="<<mixedInstallNewBoundary<<" fixture only\n";

    assert(triInstallCases==6&&triInstallFrames==12&&triInstallVisits==24&&triInstallCaptures==36&&
        triInstallObjectiveCaptures==12&&triInstallHostPolls==24&&triInstallHostRows==48&&triInstallGuestPolls==36&&
        triInstallBodyRows==84&&triInstallNpcRows==60&&triInstallObjectiveRows==72&&triInstallNpcAccepted==24&&
        triInstallOldBoundary==12&&triInstallPatches==24&&triInstallSkipped==6&&triInstallInstalls==30&&triInstallRecovered==6);
    std::cout<<"ORIGINAL_COMMITTED_HOST_THREE_SOURCE_INSTALL_RECOVERY_PASS cases="<<triInstallCases
        <<" frames="<<triInstallFrames<<" visits="<<triInstallVisits<<" captures="<<triInstallCaptures
        <<" objectiveCaptures="<<triInstallObjectiveCaptures<<" hostPolls="<<triInstallHostPolls<<" hostRows="<<triInstallHostRows
        <<" guestPolls="<<triInstallGuestPolls<<" bodyRows="<<triInstallBodyRows<<" npcRows="<<triInstallNpcRows
        <<" objectiveRows="<<triInstallObjectiveRows<<" npcAccepted="<<triInstallNpcAccepted<<" oldBoundary="<<triInstallOldBoundary
        <<" patches="<<triInstallPatches<<" skipped="<<triInstallSkipped<<" installs="<<triInstallInstalls
        <<" recovered="<<triInstallRecovered<<" fixture only\n";

    assert(emptyProgressCases==6&&emptyProgressCaptures==12&&emptyProgressPolls==48&&
        emptyProgressAccepted==36&&emptyProgressEmpty==24&&emptyProgressRepopulated==24&&
        emptyProgressBoundary==48&&emptyProgressPatches==24&&emptyProgressInstalls==48&&
        emptyProgressBodyRows==112&&emptyProgressNpcRows==24&&emptyProgressObjectiveRows==96);
    std::cout<<"ORIGINAL_COMMITTED_HOST_EMPTY_BATTLE_OBJECTIVE_CONTINUITY_PASS cases="<<emptyProgressCases
        <<" captures="<<emptyProgressCaptures<<" polls="<<emptyProgressPolls
        <<" npcAccepted="<<emptyProgressAccepted<<" empty="<<emptyProgressEmpty
        <<" repopulated="<<emptyProgressRepopulated<<" boundary="<<emptyProgressBoundary
        <<" patches="<<emptyProgressPatches<<" installs="<<emptyProgressInstalls
        <<" bodyRows="<<emptyProgressBodyRows<<" npcRows="<<emptyProgressNpcRows
        <<" objectiveRows="<<emptyProgressObjectiveRows<<" fixture only\n";

    assert(fullBattleCases==6&&fullBattlePolls==48&&fullBattleAccepted==36&&
        fullBattleFull==36&&fullBattleSparse==12&&fullBattleBoundary==48&&
        fullBattleHumanBoundary==12&&fullBattleChanged==432&&fullBattleInstalls==48&&
        fullBattleBodyRows==112&&fullBattleNpcRows==1512&&fullBattleObjectiveRows==96);
    std::cout<<"ORIGINAL_COMMITTED_HOST_FULL_NPC_TABLE_EDGE_SLOT_PASS cases="<<fullBattleCases
        <<" polls="<<fullBattlePolls<<" npcAccepted="<<fullBattleAccepted
        <<" full="<<fullBattleFull<<" sparse="<<fullBattleSparse<<" boundary="<<fullBattleBoundary
        <<" humanBoundary="<<fullBattleHumanBoundary<<" changed="<<fullBattleChanged
        <<" installs="<<fullBattleInstalls<<" bodyRows="<<fullBattleBodyRows
        <<" npcRows="<<fullBattleNpcRows<<" objectiveRows="<<fullBattleObjectiveRows<<" fixture only\n";

    // Independent positive apply-path fixture. All handles, object keys,
    // values and clocks are synthetic; no original engine call or native
    // writer is enabled. A human-only tick must not spend an NPC tick twice.
    struct IndependentApplyIO {
        uint64_t scene=0;
        std::array<OriginalNpcValue,32> rows{};
        std::array<unsigned,32> npcWrites{};
        std::array<uint8_t,2> objectStates{};
        std::array<char,8> order{};
        unsigned used=0,objects=0;
        uint64_t OriginalScene()const{return scene;}
        uint32_t NpcActor(uint8_t slot)const{return 0x100000u+uint32_t(slot)*0x100u;}
        uint32_t ObjectActor(unsigned i)const{return 0x200000u+i*0x100u;}
        bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
            if(slot!=3&&slot!=18)return false;
            actor=NpcActor(slot);generation=uint64_t(slot)+1;return true;
        }
        bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const{
            return (slot==3||slot==18)&&actor==NpcActor(slot)&&generation==uint64_t(slot)+1;
        }
        bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if((value.slot!=3&&value.slot!=18)||actor!=NpcActor(value.slot)||used>=order.size())return false;
            rows[value.slot]=value;++npcWrites[value.slot];order[used++]='N';return true;
        }
        bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)const{
            return (value.slot==3||value.slot==18)&&actor==NpcActor(value.slot)&&rows[value.slot]==value;
        }
        bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation){
            if(kind!=3||(key!=101&&key!=202))return false;
            actor=ObjectActor(key==101?0u:1u);generation=7;return true;
        }
        bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const{
            return kind==3&&(key==101||key==202)&&actor==ObjectActor(key==101?0u:1u)&&generation==7;
        }
        bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(kind!=3||value<1||value>2||used>=order.size())return false;
            if(actor!=ObjectActor(0)&&actor!=ObjectActor(1))return false;
            objectStates[actor==ObjectActor(0)?0:1]=value;
            ++objects;order[used++]='O';return true;
        }
        bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value)const{
            return kind==3&&(actor==ObjectActor(0)||actor==ObjectActor(1))&&
                objectStates[actor==ObjectActor(0)?0:1]==value;
        }
    };
    unsigned independentCases=0,independentGuests=0,independentPolls=0,
        independentHumanAccepted=0,independentNpcAccepted=0,independentHumanOnly=0,
        independentNpcOnly=0,independentNpcWrites=0,independentObjectWrites=0,
        independentQuiet=0,independentBoundary=0,independentRemoteRows=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{501,1900,0,1,1910,mask},committed{};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{501,1901,0,2,1911,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=300+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=43;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                OriginalGuestHostWorldInbox players;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestHostObjectInbox objects;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestCanonicalApplyFrame apply;
                IndependentApplyIO engine{};
                engine.scene=900u+10u*stage+self;
                const uint64_t start=10000u+1000u*stage+100u*self;
                uint32_t humanTick=99,npcTick=0;
                auto acceptHuman=[&](uint64_t at){
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(++humanTick);
                    words[2]=self;words[3]=count;
                    size_t n=4;
                    for(uint8_t id=1;id<=count;++id){
                        const int32_t row[]={id,100*id+int32_t(humanTick-100)*(id==1?7:0),
                            -200*id+int32_t(humanTick-100)*(id==2?9:0),300*id,500*id,0};
                        for(auto value:row)words[n++]=value;
                    }
                    assert(players.IngestScoped(key,words.data(),n,at,30));
                    ++independentHumanAccepted;
                };
                auto acceptNpc=[&](uint64_t at,uint32_t budget){
                    ++npcTick;
                    const int32_t words[]={int32_t(ticket.scene_epoch),int32_t(npcTick),2,
                        3,100,200,300,npcTick==1?800:650,0,
                        18,npcTick==1?-400:-375,500,600,900,0};
                    assert(npcs.IngestScoped(key,words,15,at,budget));
                    ++independentNpcAccepted;
                };
                acceptNpc(start,40);
                for(unsigned warm=0;warm<3;++warm){
                    const uint64_t at=start+10u*warm;
                    acceptHuman(at);
                    assert(barrier.Observe(key,engine.scene,players,npcs,at)==(warm==2));
                }
                auto humanBaseline=players;
                auto npcBaseline=npcs;
                uint64_t humanAt=start+20,npcDeadline=start+40;
                constexpr std::array<unsigned,5> callCounts{3,4,7,8,8};
                constexpr std::array<char,8> exactOrder{'N','N','O','O','N','N','O','O'};
                for(unsigned step=0;step<5;++step){
                    const uint64_t at=start+20u+10u*step;
                    if(step==1||step==3){
                        assert(npcs.SameAcceptedFrame(npcBaseline,at));
                        acceptHuman(at);humanAt=at;humanBaseline=players;
                        assert(barrier.Observe(key,engine.scene,players,npcs,at)&&
                            npcs.SameAcceptedFrame(npcBaseline,at));
                        ++independentHumanOnly;
                    }else if(step==2){
                        assert(at==npcDeadline&&npcs.Fresh(at)&&!npcs.Fresh(at+1)&&
                            players.SameAcceptedFrame(humanBaseline,at));
                        ++independentBoundary;
                        acceptNpc(at,20);npcDeadline=at+20;npcBaseline=npcs;
                        assert(barrier.Observe(key,engine.scene,players,npcs,at)&&
                            players.SameAcceptedFrame(humanBaseline,at));
                        ++independentNpcOnly;
                    }
                    assert(players.Tick()==humanTick&&players.SameAcceptedFrame(humanBaseline,at)&&
                        players.Fresh(humanAt+30)&&!players.Fresh(humanAt+31)&&
                        npcs.Tick()==npcTick&&npcs.SameAcceptedFrame(npcBaseline,at)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.MatchesForApplication(key,engine.scene,players,npcs,at));
                    if(step<4){
                        const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
                            int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(step+1),
                            int32_t(9000u+step),0,step%2?202:101,3,step<2?1:2};
                        assert(objects.Ingest(event,10,key)&&objects.Pending()==1);
                    }
                    const auto before=engine.npcWrites;
                    const auto beforeObjects=engine.objects;
                    assert(apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at)==
                        OriginalCanonicalApplyStatus::Applied&&
                        !objects.Poisoned()&&!objects.Pending()&&
                        engine.used==callCounts[step]);
                    for(uint8_t slot=0;slot<32;++slot){
                        const bool has=slot==3||slot==18;
                        const unsigned delta=has&&(step==0||step==2)?1u:0u;
                        assert(engine.npcWrites[slot]==before[slot]+delta);
                        OriginalNpcValue want{};
                        if(slot==3)want={3,0,100,200,300,step<2?800:650};
                        if(slot==18)want={18,0,step<2?-400:-375,500,600,900};
                        assert(engine.rows[slot]==want);
                        OriginalNpcValue received{};
                        assert(npcs.Read(slot,at,received)==has);
                        if(has)assert(received==want);
                        independentNpcWrites+=delta;
                    }
                    assert(engine.objects==beforeObjects+(step<4?1u:0u)&&
                        engine.objectStates[0]==(step<2?1u:2u)&&
                        engine.objectStates[1]==(step==0?0u:step<3?1u:2u));
                    if(step<4)++independentObjectWrites;
                    for(unsigned i=0;i<engine.used;++i)assert(engine.order[i]==exactOrder[i]);
                    for(uint8_t id=1;id<=count;++id){
                        OriginalHostAvatar row{};
                        assert(players.ReadRemote(id,at,row)==(id!=self));
                        if(id!=self){
                            const OriginalHostAvatar want{id,
                                100*id+int32_t(humanTick-100)*(id==1?7:0),
                                -200*id+int32_t(humanTick-100)*(id==2?9:0),300*id,500*id,0};
                            assert(row==want);++independentRemoteRows;
                        }
                    }
                    const auto retainedRows=engine.rows;
                    const auto retainedWrites=engine.npcWrites;
                    const auto retainedStates=engine.objectStates;
                    const auto retainedOrder=engine.order;
                    const unsigned retainedObjects=engine.objects;
                    assert(apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at)==
                        OriginalCanonicalApplyStatus::Applied&&engine.rows==retainedRows&&
                        engine.npcWrites==retainedWrites&&engine.objectStates==retainedStates&&
                        engine.order==retainedOrder&&engine.objects==retainedObjects&&
                        engine.used==callCounts[step]&&!objects.Pending());
                    ++independentQuiet;
                    if(step==4){assert(at==npcDeadline);++independentBoundary;}
                    independentPolls+=2;
                }
                assert(engine.npcWrites[3]==2&&engine.npcWrites[18]==2&&
                    engine.objects==4&&engine.order==exactOrder&&
                    !barrier.OriginalGuestEngineApplied());
                ++independentGuests;
            }
            ++independentCases;
        }
    }
    assert(independentCases==6&&independentGuests==12&&independentPolls==120&&
        independentHumanAccepted==60&&independentNpcAccepted==24&&independentHumanOnly==24&&
        independentNpcOnly==12&&independentNpcWrites==48&&independentObjectWrites==48&&
        independentQuiet==60&&independentBoundary==24&&independentRemoteRows==140);
    std::cout<<"ORIGINAL_CANONICAL_APPLY_INDEPENDENT_SOURCE_TICKS_PASS cases="<<independentCases
        <<" guests="<<independentGuests<<" polls="<<independentPolls
        <<" humanAccepted="<<independentHumanAccepted<<" npcAccepted="<<independentNpcAccepted
        <<" humanOnly="<<independentHumanOnly<<" npcOnly="<<independentNpcOnly
        <<" npcWrites="<<independentNpcWrites<<" objectWrites="<<independentObjectWrites
        <<" quiet="<<independentQuiet<<" boundary="<<independentBoundary
        <<" remoteRows="<<independentRemoteRows<<" synthetic callbacks only\n";

    // Positive FIFO reuse under the existing four-event application
    // budget. The queue reaches, but never exceeds, its existing capacity.
    // Keys, handles, state values and clocks below are synthetic only.
    struct RingApplyIO {
        uint64_t scene=0;
        OriginalNpcValue npc{};
        unsigned npcWrites=0,objectWrites=0;
        std::array<uint8_t,43> states{};
        std::array<unsigned,43> perObject{};
        uint64_t OriginalScene()const{return scene;}
        uint32_t ObjectActor(unsigned i)const{return 0x210000u+0x100u*i;}
        bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
            if(slot!=3)return false;
            actor=0x110000u;generation=4;return true;
        }
        bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const{
            return slot==3&&actor==0x110000u&&generation==4;
        }
        bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(actor!=0x110000u||value.slot!=3||npcWrites)return false;
            npc=value;++npcWrites;return true;
        }
        bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)const{
            return actor==0x110000u&&npc==value;
        }
        bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation){
            if(kind!=3||key<1000u||key>=1043u)return false;
            actor=ObjectActor(unsigned(key-1000u));generation=9;return true;
        }
        bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const{
            return kind==3&&key>=1000u&&key<1043u&&generation==9&&
                actor==ObjectActor(unsigned(key-1000u));
        }
        bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(kind!=3||npcWrites!=1||objectWrites>=128)return false;
            const unsigned i=objectWrites%43u;
            const unsigned want=1u+objectWrites/43u;
            if(actor!=ObjectActor(i)||value!=want||states[i]+1u!=want||
                perObject[i]+1u!=want)return false;
            states[i]=value;++perObject[i];++objectWrites;return true;
        }
        bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value)const{
            if(kind!=3||actor<ObjectActor(0)||actor>ObjectActor(42)||
                (actor-ObjectActor(0))%0x100u)return false;
            const unsigned i=(actor-ObjectActor(0))/0x100u;
            return states[i]==value&&perObject[i]==value;
        }
    };
    unsigned ringCases=0,ringGuests=0,ringHumanAccepted=0,ringEnqueued=0,
        ringFull=0,ringRefills=0,ringPolls=0,ringWaiting=0,ringComplete=0,
        ringNpcWrites=0,ringObjectWrites=0,ringQuiet=0,ringBoundary=0,ringRows=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{601,2000,0,1,2010,mask},committed{};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{601,2001,0,2,2011,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=310+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=44;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                OriginalGuestHostWorldInbox players;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestHostObjectInbox objects;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestCanonicalApplyFrame apply;
                RingApplyIO engine{};
                engine.scene=1000u+10u*stage+self;
                const uint64_t start=20000u+1000u*stage+100u*self;
                const uint64_t deadline=start+73u;
                const int32_t npcWords[]={int32_t(ticket.scene_epoch),21,1,3,100,200,300,800,0};
                assert(npcs.IngestScoped(key,npcWords,9,start,73));
                for(unsigned warm=0;warm<3;++warm){
                    const uint64_t at=start+5u*warm;
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(100u+warm);
                    words[2]=self;words[3]=count;
                    size_t n=4;
                    for(uint8_t id=1;id<=count;++id){
                        const int32_t row[]={id,100*id,-200*id,300*id,500*id,0};
                        for(auto value:row)words[n++]=value;
                    }
                    assert(players.IngestScoped(key,words.data(),n,at,63));
                    assert(barrier.Observe(key,engine.scene,players,npcs,at)==(warm==2));
                    ++ringHumanAccepted;
                }
                const auto pinnedPlayers=players;
                const auto pinnedNpcs=npcs;
                unsigned enqueued=0;
                auto enqueue=[&](unsigned countToAdd){
                    for(unsigned i=0;i<countToAdd;++i){
                        assert(objects.CanAcceptPolledEvent()&&enqueued<128);
                        const unsigned seq=++enqueued;
                        const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
                            int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(seq),
                            int32_t(9000u+seq/4u),0,int32_t(1000u+(seq-1u)%43u),
                            3,int32_t(1u+(seq-1u)/43u)};
                        assert(objects.Ingest(event,10,key)&&!objects.Poisoned()&&
                            objects.Pending()==enqueued-engine.objectWrites);
                        ++ringEnqueued;
                    }
                };
                enqueue(64);
                assert(objects.Pending()==64&&!objects.CanAcceptPolledEvent());
                ++ringFull;
                for(unsigned step=0;step<32;++step){
                    const uint64_t at=start+10u+2u*step;
                    assert(players.SameAcceptedFrame(pinnedPlayers,at)&&
                        npcs.SameAcceptedFrame(pinnedNpcs,at)&&players.Tick()==102&&npcs.Tick()==21&&
                        players.Fresh(deadline)&&!players.Fresh(deadline+1)&&
                        npcs.Fresh(deadline)&&!npcs.Fresh(deadline+1)&&
                        barrier.MatchesForApplication(key,engine.scene,players,npcs,at));
                    const unsigned before=engine.objectWrites;
                    assert(before==4u*step&&objects.Pending()==enqueued-before&&objects.Pending()>=4);
                    const bool last=step==31;
                    assert(apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at)==
                        (last?OriginalCanonicalApplyStatus::Applied:OriginalCanonicalApplyStatus::Waiting));
                    assert(engine.objectWrites==before+4&&engine.npcWrites==1&&
                        objects.Pending()==enqueued-engine.objectWrites&&!objects.Poisoned()&&
                        objects.CanAcceptPolledEvent());
                    assert((engine.npc==OriginalNpcValue{3,0,100,200,300,800}));
                    ringObjectWrites+=4;++ringPolls;
                    if(last)++ringComplete;else ++ringWaiting;
                    // Refill only after consumption. This crosses both
                    // ring indices without overflowing or resetting scope.
                    if(step<16){
                        enqueue(4);++ringRefills;
                        assert(objects.Pending()==64&&!objects.CanAcceptPolledEvent());
                        ++ringFull;
                    }
                }
                assert(enqueued==128&&engine.objectWrites==128&&engine.npcWrites==1&&
                    objects.Pending()==0&&!objects.Poisoned());
                for(unsigned i=0;i<43;++i){
                    const unsigned want=i<42?3u:2u;
                    assert(engine.states[i]==want&&engine.perObject[i]==want);
                    ++ringRows;
                }
                const auto finalStates=engine.states;
                const auto finalWrites=engine.perObject;
                assert(players.SameAcceptedFrame(pinnedPlayers,deadline)&&
                    npcs.SameAcceptedFrame(pinnedNpcs,deadline)&&
                    !players.Fresh(deadline+1)&&!npcs.Fresh(deadline+1)&&
                    barrier.MatchesForApplication(key,engine.scene,players,npcs,deadline));
                assert(apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,deadline)==
                    OriginalCanonicalApplyStatus::Applied&&engine.objectWrites==128&&engine.npcWrites==1&&
                    engine.states==finalStates&&engine.perObject==finalWrites&&!objects.Pending()&&
                    !objects.Poisoned()&&!barrier.OriginalGuestEngineApplied());
                ++ringPolls;++ringQuiet;++ringBoundary;++ringGuests;
                ringNpcWrites+=engine.npcWrites;
            }
            ++ringCases;
        }
    }
    assert(ringCases==6&&ringGuests==12&&ringHumanAccepted==36&&ringEnqueued==1536&&
        ringFull==204&&ringRefills==192&&ringPolls==396&&ringWaiting==372&&ringComplete==12&&
        ringNpcWrites==12&&ringObjectWrites==1536&&ringQuiet==12&&ringBoundary==12&&ringRows==516);
    std::cout<<"ORIGINAL_CANONICAL_APPLY_OBJECT_FIFO_WRAP_PASS cases="<<ringCases
        <<" guests="<<ringGuests<<" humanAccepted="<<ringHumanAccepted<<" enqueued="<<ringEnqueued
        <<" full="<<ringFull<<" refills="<<ringRefills<<" polls="<<ringPolls
        <<" waiting="<<ringWaiting<<" complete="<<ringComplete<<" npcWrites="<<ringNpcWrites
        <<" objectWrites="<<ringObjectWrites<<" quiet="<<ringQuiet<<" boundary="<<ringBoundary
        <<" rows="<<ringRows<<" synthetic callbacks only\n";

    // A valid empty NPC frame still permits ordered object events. An
    // omitted slot produces no NPC writer/resolver call, NOT a deletion.
    // Explicit fixture-local bindings below distinguish the reintroduced
    // slot from its previous synthetic actor/generation. No native lifetime,
    // respawn, original actor identity or engine operation is inferred.
    struct EmptyNpcApplyIO {
        uint64_t scene=0;
        std::array<int,32> binding{};
        std::array<OriginalNpcValue,3> values{};
        std::array<unsigned,3> writes{};
        std::array<uint8_t,2> states{};
        std::array<char,9> order{};
        unsigned resolves=0,verifies=0,objects=0,used=0;
        EmptyNpcApplyIO(){binding.fill(-1);}
        uint64_t OriginalScene()const{return scene;}
        uint32_t NpcActor(unsigned i)const{return 0x310000u+i*0x100u;}
        uint64_t Generation(unsigned i)const{return 11u+i;}
        uint32_t ObjectActor(unsigned i)const{return 0x410000u+i*0x100u;}
        bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
            if(slot>=binding.size()||binding[slot]<0)return false;
            const unsigned i=unsigned(binding[slot]);
            if(i>=values.size())return false;
            ++resolves;actor=NpcActor(i);generation=Generation(i);return true;
        }
        bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const{
            if(slot>=binding.size()||binding[slot]<0)return false;
            const unsigned i=unsigned(binding[slot]);
            return i<values.size()&&actor==NpcActor(i)&&generation==Generation(i);
        }
        bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(value.slot>=binding.size()||binding[value.slot]<0||used>=order.size())return false;
            const unsigned i=unsigned(binding[value.slot]);
            if(i>=values.size()||actor!=NpcActor(i))return false;
            values[i]=value;++writes[i];order[used++]='N';return true;
        }
        bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(value.slot>=binding.size()||binding[value.slot]<0)return false;
            const unsigned i=unsigned(binding[value.slot]);
            if(i>=values.size()||actor!=NpcActor(i)||values[i]!=value)return false;
            ++verifies;return true;
        }
        bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation){
            if(kind!=3||(key!=101&&key!=202))return false;
            actor=ObjectActor(key==101?0u:1u);generation=19;return true;
        }
        bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const{
            return kind==3&&(key==101||key==202)&&actor==ObjectActor(key==101?0u:1u)&&generation==19;
        }
        bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(kind!=3||objects>=5||used>=order.size())return false;
            const unsigned i=objects%2;
            const unsigned want=1u+objects/2;
            if(actor!=ObjectActor(i)||value!=want||states[i]+1u!=want)return false;
            states[i]=value;++objects;order[used++]='O';return true;
        }
        bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value)const{
            return kind==3&&(actor==ObjectActor(0)||actor==ObjectActor(1))&&
                states[actor==ObjectActor(0)?0:1]==value;
        }
    };
    unsigned emptyApplyCases=0,emptyApplyGuests=0,emptyApplyHumans=0,emptyApplyNpcAccepted=0,
        emptyApplyPolls=0,emptyApplyEmpty=0,emptyApplyNonempty=0,emptyApplyNpcWrites=0,
        emptyApplyObjectWrites=0,emptyApplyResolves=0,emptyApplyVerified=0,emptyApplyQuiet=0,
        emptyApplyBoundary=0,emptyApplyRemoteRows=0,emptyApplyRebound=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{701,2100,0,1,2110,mask},committed{};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{701,2101,0,2,2111,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=320+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=45;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                OriginalGuestHostWorldInbox players;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestHostObjectInbox objects;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestCanonicalApplyFrame apply;
                EmptyNpcApplyIO engine{};
                engine.scene=1100u+10u*stage+self;
                const uint64_t start=30000u+1000u*stage+100u*self;
                const uint64_t humanDeadline=start+60u;
                const int32_t initial[]={int32_t(ticket.scene_epoch),21,0};
                assert(npcs.IngestScoped(key,initial,3,start,20));
                ++emptyApplyNpcAccepted;
                for(unsigned warm=0;warm<3;++warm){
                    const uint64_t at=start+5u*warm;
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(100u+warm);
                    words[2]=self;words[3]=count;
                    size_t n=4;
                    for(uint8_t id=1;id<=count;++id){
                        const int32_t row[]={id,100*id,-200*id,300*id,500*id,0};
                        for(auto value:row)words[n++]=value;
                    }
                    assert(players.IngestScoped(key,words.data(),n,at,50));
                    assert(barrier.Observe(key,engine.scene,players,npcs,at)==(warm==2));
                    ++emptyApplyHumans;
                }
                const auto pinnedPlayers=players;
                auto pinnedNpcs=npcs;
                uint64_t npcDeadline=start+20;
                constexpr std::array<unsigned,6> expectedNpcWrites{0,2,3,3,4,4};
                constexpr std::array<unsigned,6> expectedUsed{1,4,6,7,9,9};
                constexpr std::array<char,9> expectedOrder{'O','N','N','O','N','O','O','N','O'};
                const OriginalNpcValue initial3{3,0,100,200,300,800};
                const OriginalNpcValue initial18{18,0,-400,500,600,900};
                const OriginalNpcValue moved18{18,0,-375,500,600,700};
                const OriginalNpcValue returned3{3,0,150,250,350,650};
                for(unsigned step=0;step<6;++step){
                    const uint64_t at=start+10u+10u*step;
                    if(step){
                        assert(at==npcDeadline&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
                            npcs.Fresh(at)&&!npcs.Fresh(at+1));
                        ++emptyApplyBoundary;
                    }
                    if(step>=1&&step<=4){
                        // Binding is independently supplied by the local
                        // fixture, never derived from the signed slot alone.
                        engine.binding.fill(-1);
                        std::array<int32_t,15> words{};
                        words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(21u+step);
                        words[2]=step==1?2:step==3?0:1;
                        size_t n=3;
                        auto append=[&](const OriginalNpcValue& v){
                            const int32_t row[]={int32_t(v.slot),v.x,v.y,v.z,v.healthCenti,int32_t(v.flags)};
                            for(auto value:row)words[n++]=value;
                        };
                        if(step==1){
                            engine.binding[3]=0;engine.binding[18]=1;
                            append(initial3);append(initial18);
                        }else if(step==2){
                            engine.binding[18]=1;append(moved18);
                        }else if(step==4){
                            engine.binding[3]=2;append(returned3);
                            assert(engine.NpcActor(0)!=engine.NpcActor(2)&&engine.Generation(0)!=engine.Generation(2));
                            ++emptyApplyRebound;
                        }
                        assert(n==3u+size_t(words[2])*6u&&
                            npcs.IngestScoped(key,words.data(),n,at,10)&&
                            barrier.Observe(key,engine.scene,players,npcs,at));
                        pinnedNpcs=npcs;npcDeadline=at+10;
                        ++emptyApplyNpcAccepted;
                    }
                    assert(players.Tick()==102&&players.SameAcceptedFrame(pinnedPlayers,at)&&
                        players.Fresh(humanDeadline)&&!players.Fresh(humanDeadline+1)&&
                        npcs.Tick()==21u+(step<5?step:4u)&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.MatchesForApplication(key,engine.scene,players,npcs,at));
                    const bool empty=step==0||step==3;
                    if(empty)++emptyApplyEmpty;else ++emptyApplyNonempty;
                    for(uint8_t slot=0;slot<32;++slot){
                        OriginalNpcValue received{};
                        const bool has=engine.binding[slot]>=0;
                        assert(npcs.Read(slot,at,received)==has);
                        if(has){
                            const auto want=slot==3?(step==1?initial3:returned3):
                                (step==1?initial18:moved18);
                            assert(received==want);
                        }
                    }
                    if(step<5){
                        const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
                            int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(step+1),
                            int32_t(9000u+step),0,step%2?202:101,3,int32_t(1u+step/2)};
                        assert(objects.Ingest(event,10,key)&&objects.Pending()==1);
                    }
                    const auto before=engine.writes;
                    const unsigned beforeResolves=engine.resolves,beforeVerified=engine.verifies,
                        beforeObjects=engine.objects;
                    assert(apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at)==
                        OriginalCanonicalApplyStatus::Applied&&!objects.Poisoned()&&!objects.Pending()&&
                        engine.resolves==expectedNpcWrites[step]&&engine.verifies==expectedNpcWrites[step]&&
                        engine.used==expectedUsed[step]);
                    const std::array<unsigned,3> wantWrites{step>=1?1u:0u,
                        step>=2?2u:step>=1?1u:0u,step>=4?1u:0u};
                    assert(engine.writes==wantWrites&&
                        engine.values[0]==(step>=1?initial3:OriginalNpcValue{})&&
                        engine.values[1]==(step>=2?moved18:step>=1?initial18:OriginalNpcValue{})&&
                        engine.values[2]==(step>=4?returned3:OriginalNpcValue{}));
                    unsigned delta=0;
                    for(unsigned i=0;i<3;++i)delta+=engine.writes[i]-before[i];
                    assert(delta==(step==1?2u:step==2||step==4?1u:0u)&&
                        engine.resolves-beforeResolves==delta&&engine.verifies-beforeVerified==delta);
                    emptyApplyNpcWrites+=delta;emptyApplyResolves+=delta;emptyApplyVerified+=delta;
                    assert(engine.objects==beforeObjects+(step<5?1u:0u)&&
                        engine.states[0]==(step>=4?3u:step>=2?2u:1u)&&
                        engine.states[1]==(step>=3?2u:step>=1?1u:0u));
                    if(step<5)++emptyApplyObjectWrites;
                    for(unsigned i=0;i<engine.used;++i)assert(engine.order[i]==expectedOrder[i]);
                    for(uint8_t id=1;id<=count;++id){
                        OriginalHostAvatar row{};
                        assert(players.ReadRemote(id,at,row)==(id!=self));
                        if(id!=self){
                            const OriginalHostAvatar want{id,100*id,-200*id,300*id,500*id,0};
                            assert(row==want);++emptyApplyRemoteRows;
                        }
                    }
                    const auto retained=engine;
                    assert(apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at)==
                        OriginalCanonicalApplyStatus::Applied&&engine.values==retained.values&&
                        engine.writes==retained.writes&&engine.states==retained.states&&engine.order==retained.order&&
                        engine.resolves==retained.resolves&&engine.verifies==retained.verifies&&
                        engine.objects==retained.objects&&engine.used==retained.used&&!objects.Pending());
                    ++emptyApplyQuiet;emptyApplyPolls+=2;
                }
                assert(engine.order==expectedOrder&&engine.resolves==4&&engine.verifies==4&&
                    engine.objects==5&&!barrier.OriginalGuestEngineApplied());
                ++emptyApplyGuests;
            }
            ++emptyApplyCases;
        }
    }
    assert(emptyApplyCases==6&&emptyApplyGuests==12&&emptyApplyHumans==36&&emptyApplyNpcAccepted==60&&
        emptyApplyPolls==144&&emptyApplyEmpty==24&&emptyApplyNonempty==48&&emptyApplyNpcWrites==48&&
        emptyApplyObjectWrites==60&&emptyApplyResolves==48&&emptyApplyVerified==48&&emptyApplyQuiet==72&&
        emptyApplyBoundary==60&&emptyApplyRemoteRows==168&&emptyApplyRebound==12);
    std::cout<<"ORIGINAL_CANONICAL_APPLY_EMPTY_NPC_REBIND_PASS cases="<<emptyApplyCases
        <<" guests="<<emptyApplyGuests<<" humanAccepted="<<emptyApplyHumans<<" npcAccepted="<<emptyApplyNpcAccepted
        <<" polls="<<emptyApplyPolls<<" empty="<<emptyApplyEmpty<<" nonempty="<<emptyApplyNonempty
        <<" npcWrites="<<emptyApplyNpcWrites<<" objectWrites="<<emptyApplyObjectWrites
        <<" resolves="<<emptyApplyResolves<<" verified="<<emptyApplyVerified<<" quiet="<<emptyApplyQuiet
        <<" boundary="<<emptyApplyBoundary<<" remoteRows="<<emptyApplyRemoteRows<<" rebound="<<emptyApplyRebound
        <<" synthetic callbacks only\n";

    // Positive full-capacity NPC apply fixture. The death bit and health
    // are opaque transported values; no engine damage, death callback,
    // combat semantics or original actor identity is established here.
    struct FullNpcCombatIO {
        uint64_t scene=0;
        std::array<OriginalNpcValue,32> values{},expected{};
        std::array<unsigned,32> writes{};
        unsigned resolved=0,applied=0,verified=0,objects=0;
        uint8_t state=0;
        uint64_t OriginalScene()const{return scene;}
        uint32_t Actor(uint8_t slot)const{return 0x510000u+uint32_t(slot)*0x100u;}
        uint64_t Generation(uint8_t slot)const{return 101u+slot;}
        bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
            if(slot>=values.size()||resolved>=96||slot!=resolved%32u||
                applied!=objects*32u||verified!=applied)return false;
            ++resolved;actor=Actor(slot);generation=Generation(slot);return true;
        }
        bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const{
            return slot<values.size()&&actor==Actor(slot)&&generation==Generation(slot);
        }
        bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(value.slot>=values.size()||applied>=96||value.slot!=applied%32u||
                actor!=Actor(value.slot)||value!=expected[value.slot]||
                resolved!=(objects+1u)*32u||verified!=applied||
                writes[value.slot]!=objects)return false;
            values[value.slot]=value;++writes[value.slot];++applied;return true;
        }
        bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(value.slot>=values.size()||actor!=Actor(value.slot)||value.slot!=verified%32u||
                applied!=verified+1||values[value.slot]!=value||value!=expected[value.slot])return false;
            ++verified;return true;
        }
        bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation){
            if(key!=301||kind!=3)return false;
            actor=0x610000u;generation=33;return true;
        }
        bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const{
            return key==301&&kind==3&&actor==0x610000u&&generation==33;
        }
        bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(actor!=0x610000u||kind!=3||objects>=3||value!=objects+1||
                applied!=(objects+1u)*32u||verified!=applied||resolved!=applied||
                values!=expected||state!=objects)return false;
            ++objects;state=value;return true;
        }
        bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value)const{
            return actor==0x610000u&&kind==3&&state==value;
        }
    };
    unsigned combatCases=0,combatGuests=0,combatHumanAccepted=0,combatNpcAccepted=0,
        combatPolls=0,combatResolved=0,combatWrites=0,combatVerified=0,combatObjects=0,
        combatQuiet=0,combatBoundary=0,combatRows=0,combatDeadRows=0,
        combatRemoteRows=0,combatDeathTransitions=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{801,2200,0,1,2210,mask},committed{};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{801,2201,0,2,2211,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=330+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=46;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                OriginalGuestHostWorldInbox players;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestHostObjectInbox objects;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestCanonicalApplyFrame apply;
                FullNpcCombatIO engine{};
                engine.scene=1200u+10u*stage+self;
                const uint64_t start=40000u+1000u*stage+100u*self;
                const uint64_t humanDeadline=start+40u;
                auto acceptNpc=[&](unsigned round,uint64_t at,uint32_t budget){
                    std::array<int32_t,195> words{};
                    words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(31u+round);words[2]=32;
                    size_t n=3;
                    for(uint8_t slot=0;slot<32;++slot){
                        const int32_t s=int32_t(slot);
                        const bool dead=(slot==0&&round>=1)||(slot==31&&round>=2);
                        const int32_t health=dead?0:
                            (slot==15&&round>=1?650:slot==16&&round>=2?550:1000+10*s);
                        const OriginalNpcValue want{slot,uint8_t(dead),100+10*s,-200+11*s,
                            300+12*s,health};
                        engine.expected[slot]=want;
                        const int32_t row[]={s,want.x,want.y,want.z,want.healthCenti,int32_t(want.flags)};
                        for(auto value:row)words[n++]=value;
                    }
                    assert(n==words.size()&&npcs.IngestScoped(key,words.data(),n,at,budget));
                    ++combatNpcAccepted;
                };
                acceptNpc(0,start,20);
                for(unsigned warm=0;warm<3;++warm){
                    const uint64_t at=start+5u*warm;
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(100u+warm);
                    words[2]=self;words[3]=count;
                    size_t n=4;
                    for(uint8_t id=1;id<=count;++id){
                        const int32_t row[]={id,100*id,-200*id,300*id,500*id,0};
                        for(auto value:row)words[n++]=value;
                    }
                    assert(players.IngestScoped(key,words.data(),n,at,30));
                    assert(barrier.Observe(key,engine.scene,players,npcs,at)==(warm==2));
                    ++combatHumanAccepted;
                }
                const auto pinnedPlayers=players;
                auto pinnedNpcs=npcs;
                uint64_t npcDeadline=start+20u;
                for(unsigned step=0;step<4;++step){
                    const uint64_t at=start+10u+10u*step;
                    const unsigned round=step<3?step:2u;
                    const auto previous=engine.values;
                    if(step){
                        assert(at==npcDeadline&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
                            npcs.Fresh(at)&&!npcs.Fresh(at+1));
                        ++combatBoundary;
                    }
                    if(step==1||step==2){
                        acceptNpc(step,at,10);
                        pinnedNpcs=npcs;npcDeadline=at+10u;
                        assert(barrier.Observe(key,engine.scene,players,npcs,at));
                    }
                    assert(players.Tick()==102&&players.SameAcceptedFrame(pinnedPlayers,at)&&
                        players.Fresh(humanDeadline)&&!players.Fresh(humanDeadline+1)&&
                        npcs.Tick()==31u+round&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.MatchesForApplication(key,engine.scene,players,npcs,at));
                    if(step<3){
                        const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
                            int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(step+1),
                            int32_t(9000u+step),0,301,3,int32_t(step+1)};
                        assert(objects.Ingest(event,10,key)&&objects.Pending()==1);
                    }
                    const unsigned before=engine.applied;
                    assert(apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at)==
                        OriginalCanonicalApplyStatus::Applied&&!objects.Poisoned()&&!objects.Pending()&&
                        engine.applied==32u*(round+1u)&&engine.resolved==engine.applied&&
                        engine.verified==engine.applied&&engine.objects==round+1u&&
                        engine.state==round+1u&&engine.applied-before==(step<3?32u:0u));
                    for(uint8_t slot=0;slot<32;++slot){
                        const auto& want=engine.expected[slot];
                        OriginalNpcValue row{};
                        assert(npcs.Read(slot,at,row)&&row==want&&engine.values[slot]==want&&
                            engine.writes[slot]==round+1u);
                        if(step){
                            const bool changed=(step==1&&(slot==0||slot==15))||
                                (step==2&&(slot==31||slot==16));
                            assert((engine.values[slot]!=previous[slot])==changed);
                            if(previous[slot].flags!=want.flags){
                                assert(want.flags==1&&previous[slot].flags==0&&
                                    want.healthCenti==0&&previous[slot].healthCenti>0);
                                ++combatDeathTransitions;
                            }
                        }
                        if(want.flags){assert(want.healthCenti==0);++combatDeadRows;}
                        else assert(want.healthCenti>0);
                        ++combatRows;
                    }
                    for(uint8_t id=1;id<=count;++id){
                        OriginalHostAvatar row{};
                        assert(players.ReadRemote(id,at,row)==(id!=self));
                        if(id!=self){
                            const OriginalHostAvatar want{id,100*id,-200*id,300*id,500*id,0};
                            assert(row==want);++combatRemoteRows;
                        }
                    }
                    const auto retained=engine;
                    assert(apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at)==
                        OriginalCanonicalApplyStatus::Applied&&!objects.Pending()&&
                        engine.values==retained.values&&engine.writes==retained.writes&&
                        engine.resolved==retained.resolved&&engine.applied==retained.applied&&
                        engine.verified==retained.verified&&engine.objects==retained.objects&&
                        engine.state==retained.state);
                    ++combatQuiet;combatPolls+=2;
                }
                assert(engine.applied==96&&engine.resolved==96&&engine.verified==96&&engine.objects==3&&
                    engine.values[0].flags==1&&engine.values[31].flags==1&&
                    !barrier.OriginalGuestEngineApplied());
                combatWrites+=engine.applied;combatResolved+=engine.resolved;
                combatVerified+=engine.verified;combatObjects+=engine.objects;++combatGuests;
            }
            ++combatCases;
        }
    }
    assert(combatCases==6&&combatGuests==12&&combatHumanAccepted==36&&combatNpcAccepted==36&&
        combatPolls==96&&combatResolved==1152&&combatWrites==1152&&combatVerified==1152&&
        combatObjects==36&&combatQuiet==48&&combatBoundary==36&&combatRows==1536&&
        combatDeadRows==60&&combatRemoteRows==112&&combatDeathTransitions==24);
    std::cout<<"ORIGINAL_CANONICAL_APPLY_FULL_NPC_HEALTH_FLAG_PASS cases="<<combatCases
        <<" guests="<<combatGuests<<" humanAccepted="<<combatHumanAccepted<<" npcAccepted="<<combatNpcAccepted
        <<" polls="<<combatPolls<<" resolved="<<combatResolved<<" npcWrites="<<combatWrites
        <<" verified="<<combatVerified<<" objectWrites="<<combatObjects<<" quiet="<<combatQuiet
        <<" boundary="<<combatBoundary<<" rows="<<combatRows<<" deadRows="<<combatDeadRows
        <<" remoteRows="<<combatRemoteRows<<" deathTransitions="<<combatDeathTransitions
        <<" synthetic callbacks only\n";

    // Positive mixed ordinary object events: do not conflate the low
    // 32 bits, the high 32 bits, the kind or the numeric state of a row.
    // Keys and local actor handles are synthetic, not original identities.
    struct MixedObjectApplyIO {
        uint64_t scene=0;
        const std::array<uint64_t,5> keys{0x00000001ffffffffull,0x00000002ffffffffull,
            0x00000001fffffffeull,0x0000000200000042ull,0x0000000100000042ull};
        const std::array<uint8_t,5> kinds{1,2,3,2,3};
        const std::array<unsigned,10> destinations{0,1,2,3,4,2,1,4,3,2};
        const std::array<uint8_t,10> eventStates{1,1,1,1,1,2,0,3,2,3};
        std::array<uint8_t,5> states{};
        std::array<unsigned,5> writes{};
        OriginalNpcValue npc{};
        unsigned npcWrites=0,resolved=0,applied=0,verified=0;
        uint64_t OriginalScene()const{return scene;}
        uint32_t ObjectActor(unsigned i)const{return 0x710000u+i*0x100u;}
        bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
            if(slot!=7)return false;
            actor=0x610000u;generation=71;return true;
        }
        bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const{
            return slot==7&&actor==0x610000u&&generation==71;
        }
        bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(actor!=0x610000u||value.slot!=7||npcWrites)return false;
            npc=value;++npcWrites;return true;
        }
        bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)const{
            return actor==0x610000u&&npc==value;
        }
        bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation){
            if(resolved>=destinations.size()||resolved!=applied||verified!=applied||npcWrites!=1)return false;
            const unsigned i=destinations[resolved];
            if(key!=keys[i]||kind!=kinds[i])return false;
            actor=ObjectActor(i);generation=101u+i;++resolved;return true;
        }
        bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const{
            for(unsigned i=0;i<keys.size();++i)
                if(key==keys[i]&&kind==kinds[i]&&actor==ObjectActor(i)&&generation==101u+i)return true;
            return false;
        }
        bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(applied>=destinations.size()||resolved!=applied+1||verified!=applied)return false;
            const unsigned i=destinations[applied];
            if(actor!=ObjectActor(i)||kind!=kinds[i]||value!=eventStates[applied])return false;
            states[i]=value;++writes[i];++applied;return true;
        }
        bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(verified>=destinations.size()||applied!=verified+1)return false;
            const unsigned i=destinations[verified];
            if(actor!=ObjectActor(i)||kind!=kinds[i]||value!=eventStates[verified]||states[i]!=value)return false;
            ++verified;return true;
        }
    };
    unsigned mixedObjectCases=0,mixedObjectGuests=0,mixedObjectHumanAccepted=0,
        mixedObjectAccepted=0,mixedObjectPolls=0,mixedObjectWaiting=0,mixedObjectCompleted=0,
        mixedObjectNpcWrites=0,mixedObjectResolved=0,mixedObjectWrites=0,mixedObjectVerified=0,
        mixedObjectKind1=0,mixedObjectKind2=0,mixedObjectKind3=0,mixedObjectQuiet=0,
        mixedObjectBoundary=0,mixedObjectRows=0,mixedObjectRemoteRows=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{901,2300,0,1,2310,mask},committed{};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{901,2301,0,2,2311,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=340+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=47;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                OriginalGuestHostWorldInbox players;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestHostObjectInbox objects;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestCanonicalApplyFrame apply;
                MixedObjectApplyIO engine{};
                engine.scene=1300u+10u*stage+self;
                const uint64_t start=50000u+1000u*stage+100u*self,deadline=start+40u;
                const int32_t npcWords[]={int32_t(ticket.scene_epoch),41,1,7,100,200,300,800,0};
                assert(npcs.IngestScoped(key,npcWords,9,start,40));
                for(unsigned warm=0;warm<3;++warm){
                    const uint64_t at=start+5u*warm;
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(100u+warm);
                    words[2]=self;words[3]=count;
                    size_t n=4;
                    for(uint8_t id=1;id<=count;++id){
                        const int32_t row[]={id,100*id,-200*id,300*id,500*id,0};
                        for(auto value:row)words[n++]=value;
                    }
                    assert(players.IngestScoped(key,words.data(),n,at,30));
                    assert(barrier.Observe(key,engine.scene,players,npcs,at)==(warm==2));
                    ++mixedObjectHumanAccepted;
                }
                const auto pinnedPlayers=players;
                const auto pinnedNpcs=npcs;
                assert(uint32_t(engine.keys[0])==uint32_t(engine.keys[1])&&
                    uint32_t(engine.keys[3])==uint32_t(engine.keys[4])&&
                    engine.keys[0]!=engine.keys[1]&&engine.keys[3]!=engine.keys[4]&&
                    (engine.keys[0]>>32)==(engine.keys[2]>>32)&&engine.keys[0]!=engine.keys[2]);
                for(unsigned seq=0;seq<engine.destinations.size();++seq){
                    const unsigned i=engine.destinations[seq];
                    const uint64_t objectKey=engine.keys[i];
                    const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
                        int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(seq+1u),
                        int32_t(9000u+seq/4u),int32_t(objectKey>>32),int32_t(uint32_t(objectKey)),
                        int32_t(engine.kinds[i]),int32_t(engine.eventStates[seq])};
                    assert(objects.CanAcceptPolledEvent()&&objects.Ingest(event,10,key)&&
                        !objects.Poisoned()&&objects.Pending()==seq+1u);
                    ++mixedObjectAccepted;
                    if(engine.kinds[i]==1)++mixedObjectKind1;
                    else if(engine.kinds[i]==2)++mixedObjectKind2;
                    else ++mixedObjectKind3;
                }
                constexpr std::array<unsigned,4> done{4,8,10,10};
                constexpr std::array<std::array<uint8_t,5>,4> wantStates{{
                    {1,1,1,1,0},{1,0,2,1,3},{1,0,3,2,3},{1,0,3,2,3}}};
                constexpr std::array<std::array<unsigned,5>,4> wantWrites{{
                    {1,1,1,1,0},{1,2,2,1,2},{1,2,3,2,2},{1,2,3,2,2}}};
                for(unsigned step=0;step<4;++step){
                    const uint64_t at=start+10u+10u*step;
                    assert(players.Tick()==102&&npcs.Tick()==41&&
                        players.SameAcceptedFrame(pinnedPlayers,at)&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
                        players.Fresh(deadline)&&!players.Fresh(deadline+1)&&
                        npcs.Fresh(deadline)&&!npcs.Fresh(deadline+1)&&
                        barrier.MatchesForApplication(key,engine.scene,players,npcs,at));
                    const unsigned before=engine.applied;
                    const auto status=apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at);
                    assert(status==(step<2?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
                        !objects.Poisoned()&&objects.Pending()==10u-done[step]&&
                        engine.applied==done[step]&&engine.resolved==done[step]&&engine.verified==done[step]&&
                        engine.applied-before==(step<2?4u:step==2?2u:0u)&&
                        engine.npcWrites==1&&engine.states==wantStates[step]&&engine.writes==wantWrites[step]);
                    assert((engine.npc==OriginalNpcValue{7,0,100,200,300,800}));
                    for(uint8_t id=1;id<=count;++id){
                        OriginalHostAvatar row{};
                        assert(players.ReadRemote(id,at,row)==(id!=self));
                        if(id!=self){
                            const OriginalHostAvatar want{id,100*id,-200*id,300*id,500*id,0};
                            assert(row==want);++mixedObjectRemoteRows;
                        }
                    }
                    mixedObjectRows+=unsigned(engine.states.size());++mixedObjectPolls;
                    if(step<2)++mixedObjectWaiting;
                    else if(step==2)++mixedObjectCompleted;
                    else{
                        assert(at==deadline&&!objects.Pending());
                        ++mixedObjectQuiet;++mixedObjectBoundary;
                    }
                }
                assert(engine.applied==10&&engine.resolved==10&&engine.verified==10&&
                    !barrier.OriginalGuestEngineApplied());
                mixedObjectResolved+=engine.resolved;mixedObjectWrites+=engine.applied;
                mixedObjectVerified+=engine.verified;mixedObjectNpcWrites+=engine.npcWrites;
                ++mixedObjectGuests;
            }
            ++mixedObjectCases;
        }
    }
    assert(mixedObjectCases==6&&mixedObjectGuests==12&&mixedObjectHumanAccepted==36&&
        mixedObjectAccepted==120&&mixedObjectPolls==48&&mixedObjectWaiting==24&&mixedObjectCompleted==12&&
        mixedObjectNpcWrites==12&&mixedObjectResolved==120&&mixedObjectWrites==120&&mixedObjectVerified==120&&
        mixedObjectKind1==12&&mixedObjectKind2==48&&mixedObjectKind3==60&&mixedObjectQuiet==12&&
        mixedObjectBoundary==12&&mixedObjectRows==240&&mixedObjectRemoteRows==112);
    std::cout<<"ORIGINAL_CANONICAL_APPLY_MIXED_OBJECT_KEY_KIND_PASS cases="<<mixedObjectCases
        <<" guests="<<mixedObjectGuests<<" humanAccepted="<<mixedObjectHumanAccepted<<" accepted="<<mixedObjectAccepted
        <<" polls="<<mixedObjectPolls<<" waiting="<<mixedObjectWaiting<<" completed="<<mixedObjectCompleted
        <<" npcWrites="<<mixedObjectNpcWrites<<" resolved="<<mixedObjectResolved<<" objectWrites="<<mixedObjectWrites
        <<" verified="<<mixedObjectVerified<<" kind1="<<mixedObjectKind1<<" kind2="<<mixedObjectKind2
        <<" kind3="<<mixedObjectKind3<<" quiet="<<mixedObjectQuiet<<" boundary="<<mixedObjectBoundary
        <<" rows="<<mixedObjectRows<<" remoteRows="<<mixedObjectRemoteRows<<" synthetic callbacks only\n";

    // Ordinary canonical backlog across valid source refreshes, not a
    // restart, transport test or native game adapter. Synthetic handles only.
    struct BacklogSourceApplyIO {
        uint64_t scene=0;
        std::array<OriginalNpcValue,32> rows{};
        std::array<unsigned,32> npcWrites{};
        std::array<uint8_t,2> states{};
        std::array<unsigned,2> objectWrites{};
        const std::array<uint8_t,10> values{1,2,2,3,3,1,1,2,2,3};
        std::array<char,14> order{};
        unsigned used=0,npcResolved=0,npcApplied=0,npcVerified=0,
            objectResolved=0,objectApplied=0,objectVerified=0;
        uint64_t OriginalScene()const{return scene;}
        uint32_t NpcActor(uint8_t slot)const{return 0x810000u+uint32_t(slot)*0x100u;}
        uint32_t ObjectActor(unsigned i)const{return 0x820000u+i*0x100u;}
        bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
            if(npcResolved>=4||npcResolved<npcApplied||npcResolved-npcApplied>=2||
                npcVerified!=npcApplied||slot!=(npcResolved%2?18:3)||
                objectApplied!=(npcResolved<2?0u:4u))return false;
            actor=NpcActor(slot);generation=uint64_t(slot)+81u;++npcResolved;return true;
        }
        bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const{
            return (slot==3||slot==18)&&actor==NpcActor(slot)&&generation==uint64_t(slot)+81u;
        }
        bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(npcApplied>=4||npcResolved!=(npcApplied/2u+1u)*2u||
                npcVerified!=npcApplied||value.slot!=(npcApplied%2?18:3)||
                actor!=NpcActor(value.slot)||used>=order.size())return false;
            rows[value.slot]=value;++npcWrites[value.slot];++npcApplied;order[used++]='N';return true;
        }
        bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(npcVerified>=4||npcApplied!=npcVerified+1||
                value.slot!=(npcVerified%2?18:3)||actor!=NpcActor(value.slot)||
                rows[value.slot]!=value)return false;
            ++npcVerified;return true;
        }
        bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation){
            if(objectResolved>=values.size()||objectResolved!=objectApplied||
                objectVerified!=objectApplied||npcVerified!=(objectApplied<4?2u:4u)||
                kind!=3||key!=3101u+objectResolved%2u)return false;
            const unsigned i=objectResolved%2u;
            actor=ObjectActor(i);generation=91u+i;++objectResolved;return true;
        }
        bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const{
            return kind==3&&(key==3101u||key==3102u)&&
                actor==ObjectActor(unsigned(key-3101u))&&generation==91u+key-3101u;
        }
        bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(objectApplied>=values.size()||objectResolved!=objectApplied+1||
                objectVerified!=objectApplied||kind!=3||value!=values[objectApplied]||
                actor!=ObjectActor(objectApplied%2u)||used>=order.size())return false;
            const unsigned i=objectApplied%2u;
            states[i]=value;++objectWrites[i];++objectApplied;order[used++]='O';return true;
        }
        bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(objectVerified>=values.size()||objectApplied!=objectVerified+1||
                kind!=3||actor!=ObjectActor(objectVerified%2u)||
                value!=values[objectVerified]||states[objectVerified%2u]!=value)return false;
            ++objectVerified;return true;
        }
    };
    unsigned backlogCases=0,backlogGuests=0,backlogHumanAccepted=0,backlogNpcAccepted=0,
        backlogAccepted=0,backlogPolls=0,backlogWaiting=0,backlogCompleted=0,
        backlogNpcRefresh=0,backlogHumanRefresh=0,backlogNpcResolved=0,
        backlogNpcWrites=0,backlogNpcVerified=0,backlogObjectResolved=0,
        backlogObjectWrites=0,backlogObjectVerified=0,backlogQuiet=0,
        backlogBoundary=0,backlogNpcRows=0,backlogRemoteRows=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{1001,2400,0,1,2410,mask},committed{};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{1001,2401,0,2,2411,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=350+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=49;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                OriginalGuestHostWorldInbox players;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestHostObjectInbox objects;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestCanonicalApplyFrame apply;
                BacklogSourceApplyIO engine{};
                engine.scene=1400u+10u*stage+self;
                const uint64_t start=60000u+1000u*stage+100u*self;
                uint32_t humanTick=99,npcTick=0;
                uint64_t humanDeadline=0,npcDeadline=0;
                auto acceptHuman=[&](uint64_t at,uint32_t budget){
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(++humanTick);
                    words[2]=self;words[3]=count;
                    size_t n=4;
                    for(uint8_t id=1;id<=count;++id){
                        const int32_t row[]={id,100*id+int32_t(humanTick-100)*(id==1?7:0),
                            -200*id+int32_t(humanTick-100)*(id==2?9:0),300*id,500*id,0};
                        for(auto value:row)words[n++]=value;
                    }
                    assert(players.IngestScoped(key,words.data(),n,at,budget));
                    humanDeadline=at+budget;++backlogHumanAccepted;
                };
                auto acceptNpc=[&](uint64_t at,uint32_t budget){
                    ++npcTick;
                    const int32_t words[]={int32_t(ticket.scene_epoch),int32_t(npcTick),2,
                        3,100,200,300,npcTick==1?800:650,0,
                        18,npcTick==1?-400:-375,500,600,900,0};
                    assert(npcs.IngestScoped(key,words,15,at,budget));
                    npcDeadline=at+budget;++backlogNpcAccepted;
                };
                acceptNpc(start,20);
                for(unsigned warm=0;warm<3;++warm){
                    const uint64_t at=start+5u*warm;
                    acceptHuman(at,30);
                    assert(barrier.Observe(key,engine.scene,players,npcs,at)==(warm==2));
                }
                auto pinnedPlayers=players;
                auto pinnedNpcs=npcs;
                for(unsigned seq=0;seq<engine.values.size();++seq){
                    const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
                        int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(seq+1u),
                        int32_t(9100u+seq/2u),0,int32_t(3101u+seq%2u),3,int32_t(engine.values[seq])};
                    assert(objects.CanAcceptPolledEvent()&&objects.Ingest(event,10,key)&&
                        !objects.Poisoned()&&objects.Pending()==seq+1u);
                    ++backlogAccepted;
                }
                constexpr std::array<unsigned,4> offsets{10,20,40,60},done{4,8,10,10},
                    npcDone{2,4,4,4},calls{6,12,14,14};
                constexpr std::array<std::array<uint8_t,2>,4> wantStates{{{2,3},{1,2},{2,3},{2,3}}};
                constexpr std::array<char,14> wantOrder{'N','N','O','O','O','O','N','N',
                    'O','O','O','O','O','O'};
                for(unsigned step=0;step<4;++step){
                    const uint64_t at=start+offsets[step];
                    if(step==1){
                        assert(objects.Pending()==6&&engine.objectApplied==4&&
                            at==npcDeadline&&npcs.Fresh(at)&&!npcs.Fresh(at+1)&&
                            players.SameAcceptedFrame(pinnedPlayers,at));
                        acceptNpc(at,40);pinnedNpcs=npcs;
                        assert(barrier.Observe(key,engine.scene,players,npcs,at)&&
                            players.SameAcceptedFrame(pinnedPlayers,at)&&objects.Pending()==6);
                        ++backlogNpcRefresh;++backlogBoundary;
                    }else if(step==2){
                        assert(objects.Pending()==2&&engine.objectApplied==8&&
                            at==humanDeadline&&players.Fresh(at)&&!players.Fresh(at+1)&&
                            npcs.SameAcceptedFrame(pinnedNpcs,at));
                        acceptHuman(at,20);pinnedPlayers=players;
                        assert(barrier.Observe(key,engine.scene,players,npcs,at)&&
                            npcs.SameAcceptedFrame(pinnedNpcs,at)&&objects.Pending()==2);
                        ++backlogHumanRefresh;++backlogBoundary;
                    }
                    assert(players.Tick()==humanTick&&npcs.Tick()==npcTick&&
                        players.SameAcceptedFrame(pinnedPlayers,at)&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
                        players.Fresh(humanDeadline)&&!players.Fresh(humanDeadline+1)&&
                        npcs.Fresh(npcDeadline)&&!npcs.Fresh(npcDeadline+1)&&
                        barrier.MatchesForApplication(key,engine.scene,players,npcs,at));
                    const unsigned beforeNpc=engine.npcApplied,beforeObject=engine.objectApplied;
                    const auto status=apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at);
                    assert(status==(step<2?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
                        !objects.Poisoned()&&objects.Pending()==10u-done[step]&&
                        engine.npcResolved==npcDone[step]&&engine.npcApplied==npcDone[step]&&
                        engine.npcVerified==npcDone[step]&&engine.npcApplied-beforeNpc==(step<2?2u:0u)&&
                        engine.objectResolved==done[step]&&engine.objectApplied==done[step]&&
                        engine.objectVerified==done[step]&&engine.objectApplied-beforeObject==(step<2?4u:step==2?2u:0u)&&
                        engine.used==calls[step]&&engine.states==wantStates[step]&&
                        engine.objectWrites[0]==done[step]/2u&&engine.objectWrites[1]==done[step]/2u);
                    for(unsigned i=0;i<engine.used;++i)assert(engine.order[i]==wantOrder[i]);
                    for(uint8_t slot=0;slot<32;++slot){
                        const bool has=slot==3||slot==18;
                        OriginalNpcValue want{};
                        if(slot==3)want={3,0,100,200,300,step==0?800:650};
                        if(slot==18)want={18,0,step==0?-400:-375,500,600,900};
                        OriginalNpcValue received{};
                        assert(engine.rows[slot]==want&&engine.npcWrites[slot]==(has?npcDone[step]/2u:0u)&&
                            npcs.Read(slot,at,received)==has);
                        if(has){assert(received==want);++backlogNpcRows;}
                    }
                    for(uint8_t id=1;id<=count;++id){
                        OriginalHostAvatar row{};
                        assert(players.ReadRemote(id,at,row)==(id!=self));
                        if(id!=self){
                            const OriginalHostAvatar want{id,
                                100*id+int32_t(humanTick-100)*(id==1?7:0),
                                -200*id+int32_t(humanTick-100)*(id==2?9:0),300*id,500*id,0};
                            assert(row==want);++backlogRemoteRows;
                        }
                    }
                    ++backlogPolls;
                    if(step<2)++backlogWaiting;
                    else if(step==2)++backlogCompleted;
                    else{
                        assert(at==humanDeadline&&at==npcDeadline&&!objects.Pending());
                        ++backlogQuiet;++backlogBoundary;
                    }
                }
                assert(engine.order==wantOrder&&!barrier.OriginalGuestEngineApplied());
                backlogNpcResolved+=engine.npcResolved;backlogNpcWrites+=engine.npcApplied;
                backlogNpcVerified+=engine.npcVerified;backlogObjectResolved+=engine.objectResolved;
                backlogObjectWrites+=engine.objectApplied;backlogObjectVerified+=engine.objectVerified;
                ++backlogGuests;
            }
            ++backlogCases;
        }
    }
    assert(backlogCases==6&&backlogGuests==12&&backlogHumanAccepted==48&&backlogNpcAccepted==24&&
        backlogAccepted==120&&backlogPolls==48&&backlogWaiting==24&&backlogCompleted==12&&
        backlogNpcRefresh==12&&backlogHumanRefresh==12&&backlogNpcResolved==48&&backlogNpcWrites==48&&
        backlogNpcVerified==48&&backlogObjectResolved==120&&backlogObjectWrites==120&&backlogObjectVerified==120&&
        backlogQuiet==12&&backlogBoundary==36&&backlogNpcRows==96&&backlogRemoteRows==112);
    std::cout<<"ORIGINAL_CANONICAL_APPLY_BACKLOG_SOURCE_REFRESH_PASS cases="<<backlogCases
        <<" guests="<<backlogGuests<<" humanAccepted="<<backlogHumanAccepted<<" npcAccepted="<<backlogNpcAccepted
        <<" accepted="<<backlogAccepted<<" polls="<<backlogPolls<<" waiting="<<backlogWaiting<<" completed="<<backlogCompleted
        <<" npcRefresh="<<backlogNpcRefresh<<" humanRefresh="<<backlogHumanRefresh<<" npcResolved="<<backlogNpcResolved
        <<" npcWrites="<<backlogNpcWrites<<" npcVerified="<<backlogNpcVerified<<" objectResolved="<<backlogObjectResolved
        <<" objectWrites="<<backlogObjectWrites<<" objectVerified="<<backlogObjectVerified<<" quiet="<<backlogQuiet
        <<" boundary="<<backlogBoundary<<" npcRows="<<backlogNpcRows<<" remoteRows="<<backlogRemoteRows
        <<" synthetic callbacks only\n";

    {
    // Positive ordinary state/event distinction: a newer absolute NPC
    // table may replace a valid unconsumed table; FIFO events may not.
    // No real NPC identities, original writes or transport are exercised.
    struct LatestNpcEventIO {
        uint64_t scene=0;
        std::array<OriginalNpcValue,32> rows{};
        std::array<unsigned,32> writes{};
        std::array<uint8_t,2> states{};
        std::array<unsigned,2> objectWrites{};
        const std::array<OriginalNpcValue,4> targets{{
            {3,0,100,200,300,800},{18,0,-400,500,600,900},
            {18,0,-360,500,600,600},{31,0,310,320,330,710}}};
        const std::array<uint8_t,6> events{1,2,3,1,2,3};
        std::array<char,10> order{};
        unsigned used=0,npcResolved=0,npcApplied=0,npcVerified=0,
            objectResolved=0,objectApplied=0,objectVerified=0;
        uint64_t OriginalScene()const{return scene;}
        uint32_t NpcActor(uint8_t slot)const{return 0x830000u+uint32_t(slot)*0x100u;}
        uint32_t ObjectActor(unsigned i)const{return 0x840000u+i*0x100u;}
        bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
            if(npcResolved>=targets.size()||npcResolved<npcApplied||npcResolved-npcApplied>=2||
                npcVerified!=npcApplied||slot!=targets[npcResolved].slot||
                objectApplied!=(npcResolved<2?0u:1u))return false;
            actor=NpcActor(slot);generation=uint64_t(slot)+101u;++npcResolved;return true;
        }
        bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const{
            return (slot==3||slot==18||slot==31)&&actor==NpcActor(slot)&&generation==uint64_t(slot)+101u;
        }
        bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(npcApplied>=targets.size()||npcResolved!=(npcApplied/2u+1u)*2u||
                npcVerified!=npcApplied||value!=targets[npcApplied]||
                actor!=NpcActor(value.slot)||used>=order.size())return false;
            rows[value.slot]=value;++writes[value.slot];++npcApplied;order[used++]='N';return true;
        }
        bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(npcVerified>=targets.size()||npcApplied!=npcVerified+1||
                value!=targets[npcVerified]||actor!=NpcActor(value.slot)||rows[value.slot]!=value)return false;
            ++npcVerified;return true;
        }
        bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation){
            if(objectResolved>=events.size()||objectResolved!=objectApplied||
                objectVerified!=objectApplied||npcVerified!=(objectApplied?4u:2u)||
                kind!=3||key!=4101u+objectResolved%2u)return false;
            const unsigned i=objectResolved%2u;
            actor=ObjectActor(i);generation=111u+i;++objectResolved;return true;
        }
        bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const{
            return kind==3&&(key==4101u||key==4102u)&&actor==ObjectActor(unsigned(key-4101u))&&
                generation==111u+key-4101u;
        }
        bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(objectApplied>=events.size()||objectResolved!=objectApplied+1||
                objectVerified!=objectApplied||kind!=3||value!=events[objectApplied]||
                actor!=ObjectActor(objectApplied%2u)||used>=order.size())return false;
            const unsigned i=objectApplied%2u;
            states[i]=value;++objectWrites[i];++objectApplied;order[used++]='O';return true;
        }
        bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(objectVerified>=events.size()||objectApplied!=objectVerified+1||
                kind!=3||actor!=ObjectActor(objectVerified%2u)||
                value!=events[objectVerified]||states[objectVerified%2u]!=value)return false;
            ++objectVerified;return true;
        }
    };
    unsigned latestNpcEventCases=0,latestGuests=0,latestHumanAccepted=0,latestNpcAccepted=0,
        latestSkipped=0,latestIntermediateRows=0,latestAccepted=0,latestPolls=0,
        latestWaiting=0,latestCompleted=0,latestNpcResolved=0,latestNpcWrites=0,
        latestNpcVerified=0,latestObjectResolved=0,latestObjectWrites=0,
        latestObjectVerified=0,latestQuiet=0,latestBoundary=0,latestNpcRows=0,latestRemoteRows=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{1101,2500,0,1,2510,mask},committed{};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{1101,2501,0,2,2511,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=360+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=51;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                OriginalGuestHostWorldInbox players;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestHostObjectInbox objects;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestCanonicalApplyFrame apply;
                LatestNpcEventIO engine{};
                engine.scene=1500u+10u*stage+self;
                const uint64_t start=70000u+1000u*stage+100u*self,deadline=start+40u;
                const int32_t initial[]={int32_t(ticket.scene_epoch),61,2,
                    3,100,200,300,800,0,18,-400,500,600,900,0};
                assert(npcs.IngestScoped(key,initial,15,start,40));++latestNpcAccepted;
                for(unsigned warm=0;warm<3;++warm){
                    const uint64_t at=start+5u*warm;
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(200u+warm);
                    words[2]=self;words[3]=count;
                    size_t n=4;
                    for(uint8_t id=1;id<=count;++id){
                        const int32_t row[]={id,100*id,-200*id,300*id,500*id,0};
                        for(auto value:row)words[n++]=value;
                    }
                    assert(players.IngestScoped(key,words.data(),n,at,30));
                    assert(barrier.Observe(key,engine.scene,players,npcs,at)==(warm==2));
                    ++latestHumanAccepted;
                }
                const auto pinnedPlayers=players;
                auto pinnedNpcs=npcs;
                uint32_t seq=0;
                auto enqueue=[&](){
                    assert(seq<engine.events.size());
                    const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
                        int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(seq+1u),
                        int32_t(9200u+seq),0,int32_t(4101u+seq%2u),3,int32_t(engine.events[seq])};
                    const auto pending=objects.Pending();
                    assert(objects.CanAcceptPolledEvent()&&objects.Ingest(event,10,key)&&
                        !objects.Poisoned()&&objects.Pending()==pending+1u);
                    ++seq;++latestAccepted;
                };
                enqueue();
                constexpr std::array<unsigned,4> offsets{10,20,30,40},done{1,5,6,6},
                    npcDone{2,4,4,4},calls{3,9,10,10};
                constexpr std::array<std::array<uint8_t,2>,4> wantStates{{{1,0},{2,1},{2,3},{2,3}}};
                constexpr std::array<char,10> wantOrder{'N','N','O','N','N','O','O','O','O','O'};
                for(unsigned step=0;step<4;++step){
                    const uint64_t at=start+offsets[step];
                    if(step==1){
                        const uint64_t between=start+15u;
                        const int32_t intermediate[]={int32_t(ticket.scene_epoch),62,3,
                            3,140,200,300,700,0,7,700,800,900,500,0,18,-400,500,600,900,0};
                        assert(npcs.IngestScoped(key,intermediate,21,between,25));++latestNpcAccepted;
                        assert(barrier.Observe(key,engine.scene,players,npcs,between)&&
                            barrier.MatchesForApplication(key,engine.scene,players,npcs,between)&&
                            npcs.Tick()==62&&players.SameAcceptedFrame(pinnedPlayers,between));
                        const std::array<OriginalNpcValue,3> middle{{
                            {3,0,140,200,300,700},{7,0,700,800,900,500},{18,0,-400,500,600,900}}};
                        for(uint8_t slot=0;slot<32;++slot){
                            OriginalNpcValue row{};
                            assert(npcs.Read(slot,between,row)==(slot==3||slot==7||slot==18));
                            if(slot==3||slot==7||slot==18){
                                assert(row==middle[slot==3?0u:slot==7?1u:2u]);++latestIntermediateRows;
                            }
                        }
                        enqueue();enqueue();
                        assert(engine.npcResolved==2&&engine.npcApplied==2&&engine.npcVerified==2&&
                            engine.objectApplied==1&&objects.Pending()==2&&
                            engine.rows[3]==engine.targets[0]&&engine.rows[7]==OriginalNpcValue{});
                        const int32_t newest[]={int32_t(ticket.scene_epoch),63,2,
                            18,-360,500,600,600,0,31,310,320,330,710,0};
                        assert(npcs.IngestScoped(key,newest,15,at,20));++latestNpcAccepted;
                        pinnedNpcs=npcs;
                        assert(barrier.Observe(key,engine.scene,players,npcs,at)&&
                            players.SameAcceptedFrame(pinnedPlayers,at)&&objects.Pending()==2);
                        enqueue();enqueue();enqueue();
                        assert(objects.Pending()==5&&seq==6);++latestSkipped;
                    }
                    assert(players.Tick()==202&&npcs.Tick()==(step?63u:61u)&&
                        players.SameAcceptedFrame(pinnedPlayers,at)&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
                        players.Fresh(deadline)&&!players.Fresh(deadline+1)&&
                        npcs.Fresh(deadline)&&!npcs.Fresh(deadline+1)&&
                        barrier.MatchesForApplication(key,engine.scene,players,npcs,at));
                    const unsigned beforeNpc=engine.npcApplied,beforeObject=engine.objectApplied;
                    const auto status=apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at);
                    assert(status==(step==1?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
                        !objects.Poisoned()&&objects.Pending()==seq-done[step]&&
                        engine.npcResolved==npcDone[step]&&engine.npcApplied==npcDone[step]&&
                        engine.npcVerified==npcDone[step]&&engine.npcApplied-beforeNpc==(step<2?2u:0u)&&
                        engine.objectResolved==done[step]&&engine.objectApplied==done[step]&&
                        engine.objectVerified==done[step]&&engine.objectApplied-beforeObject==(step==1?4u:step==3?0u:1u)&&
                        engine.used==calls[step]&&engine.states==wantStates[step]&&
                        engine.objectWrites[0]==(done[step]+1u)/2u&&engine.objectWrites[1]==done[step]/2u);
                    for(unsigned i=0;i<engine.used;++i)assert(engine.order[i]==wantOrder[i]);
                    for(uint8_t slot=0;slot<32;++slot){
                        const bool present=step?slot==18||slot==31:slot==3||slot==18;
                        OriginalNpcValue wantLocal{};
                        unsigned wantWrites=0;
                        if(slot==3){wantLocal=engine.targets[0];wantWrites=1;}
                        if(slot==18){wantLocal=engine.targets[step?2:1];wantWrites=step?2u:1u;}
                        if(slot==31&&step){wantLocal=engine.targets[3];wantWrites=1;}
                        OriginalNpcValue received{};
                        assert(engine.rows[slot]==wantLocal&&engine.writes[slot]==wantWrites&&
                            npcs.Read(slot,at,received)==present);
                        if(present){assert(received==wantLocal);++latestNpcRows;}
                    }
                    for(uint8_t id=1;id<=count;++id){
                        OriginalHostAvatar row{};
                        assert(players.ReadRemote(id,at,row)==(id!=self));
                        if(id!=self){
                            const OriginalHostAvatar want{id,100*id,-200*id,300*id,500*id,0};
                            assert(row==want);++latestRemoteRows;
                        }
                    }
                    ++latestPolls;
                    if(step==1)++latestWaiting;
                    else if(step==3){
                        assert(at==deadline&&!objects.Pending());++latestQuiet;++latestBoundary;
                    }else ++latestCompleted;
                }
                assert(seq==6&&engine.order==wantOrder&&!barrier.OriginalGuestEngineApplied());
                latestNpcResolved+=engine.npcResolved;latestNpcWrites+=engine.npcApplied;
                latestNpcVerified+=engine.npcVerified;latestObjectResolved+=engine.objectResolved;
                latestObjectWrites+=engine.objectApplied;latestObjectVerified+=engine.objectVerified;
                ++latestGuests;
            }
            ++latestNpcEventCases;
        }
    }
    assert(latestNpcEventCases==6&&latestGuests==12&&latestHumanAccepted==36&&latestNpcAccepted==36&&
        latestSkipped==12&&latestIntermediateRows==36&&latestAccepted==72&&latestPolls==48&&
        latestWaiting==12&&latestCompleted==24&&latestNpcResolved==48&&latestNpcWrites==48&&
        latestNpcVerified==48&&latestObjectResolved==72&&latestObjectWrites==72&&latestObjectVerified==72&&
        latestQuiet==12&&latestBoundary==12&&latestNpcRows==96&&latestRemoteRows==112);
    std::cout<<"ORIGINAL_CANONICAL_APPLY_LATEST_NPC_ORDERED_EVENTS_PASS cases="<<latestNpcEventCases
        <<" guests="<<latestGuests<<" humanAccepted="<<latestHumanAccepted<<" npcAccepted="<<latestNpcAccepted
        <<" skipped="<<latestSkipped<<" intermediateRows="<<latestIntermediateRows<<" accepted="<<latestAccepted
        <<" polls="<<latestPolls<<" waiting="<<latestWaiting<<" completed="<<latestCompleted
        <<" npcResolved="<<latestNpcResolved<<" npcWrites="<<latestNpcWrites<<" npcVerified="<<latestNpcVerified
        <<" objectResolved="<<latestObjectResolved<<" objectWrites="<<latestObjectWrites<<" objectVerified="<<latestObjectVerified
        <<" quiet="<<latestQuiet<<" boundary="<<latestBoundary<<" npcRows="<<latestNpcRows<<" remoteRows="<<latestRemoteRows
        <<" synthetic callbacks only\n";
    }

    {
    // Positive ordinary qualification can advance on independent NPC
    // publications while the same valid human source remains current.
    // All rows, actor handles, clocks and callbacks are synthetic.
    struct NpcOnlyQualificationIO {
        uint64_t scene=0;
        std::array<OriginalNpcValue,32> rows{};
        std::array<unsigned,32> writes{};
        std::array<uint8_t,2> states{};
        std::array<unsigned,2> objectWrites{};
        const std::array<OriginalNpcValue,2> targets{{
            {7,0,710,800,900,600},{18,0,-400,500,600,900}}};
        const std::array<uint8_t,5> events{1,1,2,3,3};
        std::array<char,7> order{};
        unsigned used=0,npcResolved=0,npcApplied=0,npcVerified=0,
            objectResolved=0,objectApplied=0,objectVerified=0;
        uint64_t OriginalScene()const{return scene;}
        uint32_t NpcActor(uint8_t slot)const{return 0x850000u+uint32_t(slot)*0x100u;}
        uint32_t ObjectActor(unsigned i)const{return 0x860000u+i*0x100u;}
        bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
            if(npcResolved>=targets.size()||npcApplied||npcVerified||
                objectApplied||slot!=targets[npcResolved].slot)return false;
            actor=NpcActor(slot);generation=uint64_t(slot)+121u;++npcResolved;return true;
        }
        bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const{
            return (slot==7||slot==18)&&actor==NpcActor(slot)&&generation==uint64_t(slot)+121u;
        }
        bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(npcApplied>=targets.size()||npcResolved!=targets.size()||
                npcVerified!=npcApplied||value!=targets[npcApplied]||
                actor!=NpcActor(value.slot)||used>=order.size())return false;
            rows[value.slot]=value;++writes[value.slot];++npcApplied;order[used++]='N';return true;
        }
        bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(npcVerified>=targets.size()||npcApplied!=npcVerified+1||
                value!=targets[npcVerified]||actor!=NpcActor(value.slot)||rows[value.slot]!=value)return false;
            ++npcVerified;return true;
        }
        bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation){
            if(objectResolved>=events.size()||objectResolved!=objectApplied||
                objectVerified!=objectApplied||npcVerified!=targets.size()||
                kind!=3||key!=5101u+objectResolved%2u)return false;
            const unsigned i=objectResolved%2u;
            actor=ObjectActor(i);generation=131u+i;++objectResolved;return true;
        }
        bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const{
            return kind==3&&(key==5101u||key==5102u)&&actor==ObjectActor(unsigned(key-5101u))&&
                generation==131u+key-5101u;
        }
        bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(objectApplied>=events.size()||objectResolved!=objectApplied+1||
                objectVerified!=objectApplied||kind!=3||value!=events[objectApplied]||
                actor!=ObjectActor(objectApplied%2u)||used>=order.size())return false;
            const unsigned i=objectApplied%2u;
            states[i]=value;++objectWrites[i];++objectApplied;order[used++]='O';return true;
        }
        bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(objectVerified>=events.size()||objectApplied!=objectVerified+1||
                kind!=3||actor!=ObjectActor(objectVerified%2u)||
                value!=events[objectVerified]||states[objectVerified%2u]!=value)return false;
            ++objectVerified;return true;
        }
    };
    unsigned qualifyNpcCases=0,qualifyNpcGuests=0,qualifyNpcHumanAccepted=0,qualifyNpcAccepted=0,
        qualifyNpcObserved=0,qualifyNpcEventAccepted=0,qualifyNpcPolls=0,qualifyNpcPrequalified=0,
        qualifyNpcWaiting=0,qualifyNpcCompleted=0,qualifyNpcResolved=0,qualifyNpcWrites=0,
        qualifyNpcVerified=0,qualifyNpcObjectResolved=0,qualifyNpcObjectWrites=0,
        qualifyNpcObjectVerified=0,qualifyNpcQuiet=0,qualifyNpcBoundary=0,qualifyNpcRows=0,
        qualifyNpcRemoteRows=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{1201,2600,0,1,2610,mask},committed{};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{1201,2601,0,2,2611,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=370+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=53;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                OriginalGuestHostWorldInbox players;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestHostObjectInbox objects;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestCanonicalApplyFrame apply;
                NpcOnlyQualificationIO engine{};
                engine.scene=1600u+10u*stage+self;
                const uint64_t start=80000u+1000u*stage+100u*self,deadline=start+40u;
                std::array<int32_t,28> words{};
                words[0]=int32_t(ticket.scene_epoch);words[1]=301;
                words[2]=self;words[3]=count;
                size_t n=4;
                for(uint8_t id=1;id<=count;++id){
                    const int32_t row[]={id,100*id,-200*id,300*id,500*id,0};
                    for(auto value:row)words[n++]=value;
                }
                assert(players.IngestScoped(key,words.data(),n,start,40));++qualifyNpcHumanAccepted;
                const auto pinnedPlayers=players;
                OriginalGuestHostNpcInbox pinnedNpcs;
                uint32_t seq=0;
                auto enqueue=[&](){
                    assert(seq<engine.events.size());
                    const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
                        int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(seq+1u),
                        int32_t(9300u+seq),0,int32_t(5101u+seq%2u),3,int32_t(engine.events[seq])};
                    const auto pending=objects.Pending();
                    assert(objects.CanAcceptPolledEvent()&&objects.Ingest(event,10,key)&&
                        !objects.Poisoned()&&objects.Pending()==pending+1u);
                    ++seq;++qualifyNpcEventAccepted;
                };
                constexpr std::array<unsigned,7> offsets{0,5,10,15,20,30,40},
                    done{0,0,0,0,4,5,5},npcDone{0,0,0,0,2,2,2},calls{0,0,0,0,6,7,7};
                constexpr std::array<std::array<uint8_t,2>,7> wantStates{{
                    {0,0},{0,0},{0,0},{0,0},{2,3},{3,3},{3,3}}};
                constexpr std::array<char,7> wantOrder{'N','N','O','O','O','O','O'};
                for(unsigned step=0;step<7;++step){
                    const uint64_t at=start+offsets[step];
                    if(step==0){
                        const int32_t empty[]={int32_t(ticket.scene_epoch),71,0};
                        assert(npcs.IngestScoped(key,empty,3,at,40));++qualifyNpcAccepted;
                        pinnedNpcs=npcs;enqueue();enqueue();
                    }else if(step==2){
                        const int32_t single[]={int32_t(ticket.scene_epoch),72,1,7,700,800,900,800,0};
                        assert(npcs.IngestScoped(key,single,9,at,30));++qualifyNpcAccepted;
                        pinnedNpcs=npcs;enqueue();enqueue();
                    }else if(step==4){
                        const int32_t full[]={int32_t(ticket.scene_epoch),73,2,
                            7,710,800,900,600,0,18,-400,500,600,900,0};
                        assert(npcs.IngestScoped(key,full,15,at,20));++qualifyNpcAccepted;
                        pinnedNpcs=npcs;enqueue();
                    }
                    assert(players.Tick()==301&&npcs.Tick()==(step<2?71u:step<4?72u:73u)&&
                        players.SameAcceptedFrame(pinnedPlayers,at)&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
                        players.Fresh(deadline)&&!players.Fresh(deadline+1)&&
                        npcs.Fresh(deadline)&&!npcs.Fresh(deadline+1));
                    if(step<=4){
                        assert(barrier.Observe(key,engine.scene,players,npcs,at)==(step==4));
                        ++qualifyNpcObserved;
                    }
                    assert(barrier.MatchesForApplication(key,engine.scene,players,npcs,at)==(step>=4));
                    const unsigned beforeNpc=engine.npcApplied,beforeObject=engine.objectApplied;
                    const auto status=apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at);
                    assert(status==(step<4?OriginalCanonicalApplyStatus::Rejected:
                        step==4?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
                        !objects.Poisoned()&&objects.Pending()==seq-done[step]&&
                        engine.npcResolved==npcDone[step]&&engine.npcApplied==npcDone[step]&&
                        engine.npcVerified==npcDone[step]&&engine.npcApplied-beforeNpc==(step==4?2u:0u)&&
                        engine.objectResolved==done[step]&&engine.objectApplied==done[step]&&
                        engine.objectVerified==done[step]&&engine.objectApplied-beforeObject==(step==4?4u:step==5?1u:0u)&&
                        engine.used==calls[step]&&engine.states==wantStates[step]&&
                        engine.objectWrites[0]==(done[step]+1u)/2u&&engine.objectWrites[1]==done[step]/2u);
                    for(unsigned i=0;i<engine.used;++i)assert(engine.order[i]==wantOrder[i]);
                    for(uint8_t slot=0;slot<32;++slot){
                        const bool present=(slot==7&&step>=2)||(slot==18&&step>=4);
                        OriginalNpcValue wantSource{},wantLocal{};
                        if(present&&slot==7)wantSource=step<4?OriginalNpcValue{7,0,700,800,900,800}:engine.targets[0];
                        if(present&&slot==18)wantSource=engine.targets[1];
                        if(present&&step>=4)wantLocal=wantSource;
                        OriginalNpcValue received{};
                        assert(engine.rows[slot]==wantLocal&&engine.writes[slot]==(present&&step>=4?1u:0u)&&
                            npcs.Read(slot,at,received)==present);
                        if(present){assert(received==wantSource);++qualifyNpcRows;}
                    }
                    for(uint8_t id=1;id<=count;++id){
                        OriginalHostAvatar row{};
                        assert(players.ReadRemote(id,at,row)==(id!=self));
                        if(id!=self){
                            const OriginalHostAvatar want{id,100*id,-200*id,300*id,500*id,0};
                            assert(row==want);++qualifyNpcRemoteRows;
                        }
                    }
                    ++qualifyNpcPolls;
                    if(step<4)++qualifyNpcPrequalified;
                    else if(step==4)++qualifyNpcWaiting;
                    else if(step==5)++qualifyNpcCompleted;
                    else{
                        assert(at==deadline&&!objects.Pending());++qualifyNpcQuiet;++qualifyNpcBoundary;
                    }
                }
                assert(seq==5&&engine.order==wantOrder&&!barrier.OriginalGuestEngineApplied());
                qualifyNpcResolved+=engine.npcResolved;qualifyNpcWrites+=engine.npcApplied;
                qualifyNpcVerified+=engine.npcVerified;qualifyNpcObjectResolved+=engine.objectResolved;
                qualifyNpcObjectWrites+=engine.objectApplied;qualifyNpcObjectVerified+=engine.objectVerified;
                ++qualifyNpcGuests;
            }
            ++qualifyNpcCases;
        }
    }
    assert(qualifyNpcCases==6&&qualifyNpcGuests==12&&qualifyNpcHumanAccepted==12&&qualifyNpcAccepted==36&&
        qualifyNpcObserved==60&&qualifyNpcEventAccepted==60&&qualifyNpcPolls==84&&qualifyNpcPrequalified==48&&
        qualifyNpcWaiting==12&&qualifyNpcCompleted==12&&qualifyNpcResolved==24&&qualifyNpcWrites==24&&
        qualifyNpcVerified==24&&qualifyNpcObjectResolved==60&&qualifyNpcObjectWrites==60&&qualifyNpcObjectVerified==60&&
        qualifyNpcQuiet==12&&qualifyNpcBoundary==12&&qualifyNpcRows==96&&qualifyNpcRemoteRows==196);
    std::cout<<"ORIGINAL_CANONICAL_APPLY_NPC_ONLY_QUALIFICATION_PASS cases="<<qualifyNpcCases
        <<" guests="<<qualifyNpcGuests<<" humanAccepted="<<qualifyNpcHumanAccepted<<" npcAccepted="<<qualifyNpcAccepted
        <<" observed="<<qualifyNpcObserved<<" accepted="<<qualifyNpcEventAccepted<<" polls="<<qualifyNpcPolls
        <<" prequalified="<<qualifyNpcPrequalified<<" waiting="<<qualifyNpcWaiting<<" completed="<<qualifyNpcCompleted
        <<" npcResolved="<<qualifyNpcResolved<<" npcWrites="<<qualifyNpcWrites<<" npcVerified="<<qualifyNpcVerified
        <<" objectResolved="<<qualifyNpcObjectResolved<<" objectWrites="<<qualifyNpcObjectWrites
        <<" objectVerified="<<qualifyNpcObjectVerified<<" quiet="<<qualifyNpcQuiet<<" boundary="<<qualifyNpcBoundary
        <<" npcRows="<<qualifyNpcRows<<" remoteRows="<<qualifyNpcRemoteRows<<" synthetic callbacks only\n";

    // A separate positive fixture: only the human publication advances
    // qualification. The fixed valid NPC table keeps its original deadline.
    // Reuse the detached callback oracle, never a real engine actor.
    {
    unsigned humanQualCases=0,humanQualGuests=0,humanQualHumans=0,humanQualNpcs=0,
        humanQualObserved=0,humanQualAccepted=0,humanQualPolls=0,humanQualPre=0,
        humanQualWaiting=0,humanQualCompleted=0,humanQualNpcResolved=0,humanQualNpcWrites=0,
        humanQualNpcVerified=0,humanQualObjectResolved=0,humanQualObjectWrites=0,
        humanQualObjectVerified=0,humanQualQuiet=0,humanQualBoundary=0,humanQualNpcRows=0,
        humanQualRemoteRows=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{1301,2700,0,1,2710,mask},committed{};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{1301,2701,0,2,2711,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=380+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=54;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                OriginalGuestHostWorldInbox players,pinnedPlayers;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestHostObjectInbox objects;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestCanonicalApplyFrame apply;
                NpcOnlyQualificationIO engine{};
                engine.scene=1700u+10u*stage+self;
                const uint64_t start=85000u+1000u*stage+100u*self,deadline=start+40u;
                const int32_t full[]={int32_t(ticket.scene_epoch),81,2,
                    7,710,800,900,600,0,18,-400,500,600,900,0};
                assert(npcs.IngestScoped(key,full,15,start,40));++humanQualNpcs;
                const auto pinnedNpcs=npcs;
                uint32_t seq=0;
                auto enqueue=[&](){
                    assert(seq<engine.events.size());
                    const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
                        int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(seq+1u),
                        int32_t(9400u+seq),0,int32_t(5101u+seq%2u),3,int32_t(engine.events[seq])};
                    const auto pending=objects.Pending();
                    assert(objects.CanAcceptPolledEvent()&&objects.Ingest(event,10,key)&&
                        !objects.Poisoned()&&objects.Pending()==pending+1u);
                    ++seq;++humanQualAccepted;
                };
                constexpr std::array<unsigned,7> offsets{0,5,10,15,20,30,40},
                    done{0,0,0,0,4,5,5},npcDone{0,0,0,0,2,2,2},calls{0,0,0,0,6,7,7};
                constexpr std::array<std::array<uint8_t,2>,7> wantStates{{
                    {0,0},{0,0},{0,0},{0,0},{2,3},{3,3},{3,3}}};
                constexpr std::array<char,7> wantOrder{'N','N','O','O','O','O','O'};
                for(unsigned step=0;step<7;++step){
                    const uint64_t at=start+offsets[step];
                    const unsigned publication=step<2?0u:step<4?1u:2u;
                    const int32_t shift=int32_t(10u*publication);
                    if(step==0||step==2||step==4){
                        std::array<int32_t,28> words{};
                        words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(401u+publication);
                        words[2]=self;words[3]=count;
                        size_t n=4;
                        for(uint8_t id=1;id<=count;++id){
                            const int32_t row[]={id,100*id+shift,-200*id-shift,300*id,500*id+shift,0};
                            for(auto value:row)words[n++]=value;
                        }
                        assert(players.IngestScoped(key,words.data(),n,at,50));++humanQualHumans;
                        pinnedPlayers=players;
                        enqueue();if(step!=0)enqueue();
                    }
                    const uint64_t humanDeadline=start+offsets[publication*2u]+50u;
                    assert(players.Tick()==401u+publication&&npcs.Tick()==81&&
                        players.SameAcceptedFrame(pinnedPlayers,at)&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
                        players.Fresh(humanDeadline)&&!players.Fresh(humanDeadline+1)&&
                        players.Fresh(deadline+1)&&npcs.Fresh(deadline)&&!npcs.Fresh(deadline+1));
                    if(step<=4){
                        assert(barrier.Observe(key,engine.scene,players,npcs,at)==(step==4));
                        ++humanQualObserved;
                    }
                    assert(barrier.MatchesForApplication(key,engine.scene,players,npcs,at)==(step>=4));
                    const unsigned beforeNpc=engine.npcApplied,beforeObject=engine.objectApplied;
                    const auto status=apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at);
                    assert(status==(step<4?OriginalCanonicalApplyStatus::Rejected:
                        step==4?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
                        !objects.Poisoned()&&objects.Pending()==seq-done[step]&&
                        engine.npcResolved==npcDone[step]&&engine.npcApplied==npcDone[step]&&
                        engine.npcVerified==npcDone[step]&&engine.npcApplied-beforeNpc==(step==4?2u:0u)&&
                        engine.objectResolved==done[step]&&engine.objectApplied==done[step]&&
                        engine.objectVerified==done[step]&&engine.objectApplied-beforeObject==(step==4?4u:step==5?1u:0u)&&
                        engine.used==calls[step]&&engine.states==wantStates[step]&&
                        engine.objectWrites[0]==(done[step]+1u)/2u&&engine.objectWrites[1]==done[step]/2u);
                    for(unsigned i=0;i<engine.used;++i)assert(engine.order[i]==wantOrder[i]);
                    for(uint8_t slot=0;slot<32;++slot){
                        const bool present=slot==7||slot==18;
                        OriginalNpcValue wantSource{},wantLocal{},received{};
                        if(present)wantSource=engine.targets[slot==7?0u:1u];
                        if(present&&step>=4)wantLocal=wantSource;
                        assert(engine.rows[slot]==wantLocal&&engine.writes[slot]==(present&&step>=4?1u:0u)&&
                            npcs.Read(slot,at,received)==present);
                        if(present){assert(received==wantSource);++humanQualNpcRows;}
                    }
                    for(uint8_t id=1;id<=count;++id){
                        OriginalHostAvatar row{};
                        assert(players.ReadRemote(id,at,row)==(id!=self));
                        if(id!=self){
                            const OriginalHostAvatar want{id,100*id+shift,-200*id-shift,300*id,500*id+shift,0};
                            assert(row==want);++humanQualRemoteRows;
                        }
                    }
                    ++humanQualPolls;
                    if(step<4)++humanQualPre;
                    else if(step==4)++humanQualWaiting;
                    else if(step==5)++humanQualCompleted;
                    else{
                        assert(at==deadline&&!objects.Pending());++humanQualQuiet;++humanQualBoundary;
                    }
                }
                assert(seq==5&&engine.order==wantOrder&&!barrier.OriginalGuestEngineApplied());
                humanQualNpcResolved+=engine.npcResolved;humanQualNpcWrites+=engine.npcApplied;
                humanQualNpcVerified+=engine.npcVerified;humanQualObjectResolved+=engine.objectResolved;
                humanQualObjectWrites+=engine.objectApplied;humanQualObjectVerified+=engine.objectVerified;
                ++humanQualGuests;
            }
            ++humanQualCases;
        }
    }
    assert(humanQualCases==6&&humanQualGuests==12&&humanQualHumans==36&&humanQualNpcs==12&&
        humanQualObserved==60&&humanQualAccepted==60&&humanQualPolls==84&&humanQualPre==48&&
        humanQualWaiting==12&&humanQualCompleted==12&&humanQualNpcResolved==24&&humanQualNpcWrites==24&&
        humanQualNpcVerified==24&&humanQualObjectResolved==60&&humanQualObjectWrites==60&&
        humanQualObjectVerified==60&&humanQualQuiet==12&&humanQualBoundary==12&&humanQualNpcRows==168&&
        humanQualRemoteRows==196);
    std::cout<<"ORIGINAL_CANONICAL_APPLY_HUMAN_ONLY_QUALIFICATION_PASS cases="<<humanQualCases
        <<" guests="<<humanQualGuests<<" humanAccepted="<<humanQualHumans<<" npcAccepted="<<humanQualNpcs
        <<" observed="<<humanQualObserved<<" accepted="<<humanQualAccepted<<" polls="<<humanQualPolls
        <<" prequalified="<<humanQualPre<<" waiting="<<humanQualWaiting<<" completed="<<humanQualCompleted
        <<" npcResolved="<<humanQualNpcResolved<<" npcWrites="<<humanQualNpcWrites<<" npcVerified="<<humanQualNpcVerified
        <<" objectResolved="<<humanQualObjectResolved<<" objectWrites="<<humanQualObjectWrites
        <<" objectVerified="<<humanQualObjectVerified<<" quiet="<<humanQualQuiet<<" boundary="<<humanQualBoundary
        <<" npcRows="<<humanQualNpcRows<<" remoteRows="<<humanQualRemoteRows<<" synthetic callbacks only\n";
    }
    }

    {
    // A normal object can be not yet materialized in the local fixture.
    // Valid later events must wait behind it, including new arrivals
    // while the human source advances. No real engine identity is inferred.
    struct DeferredObjectIdentityIO {
        uint64_t scene=0;
        bool thirdReady=false;
        std::array<OriginalNpcValue,32> rows{};
        std::array<unsigned,32> npcWrites{};
        const std::array<OriginalNpcValue,2> targets{{
            {7,0,110,220,330,800},{18,0,-440,550,660,700}}};
        const std::array<unsigned,9> keys{{0,1,2,0,1,2,0,2,1}};
        const std::array<uint8_t,9> values{{1,2,3,2,0,1,3,2,3}};
        std::array<uint8_t,3> states{};
        std::array<unsigned,3> writes{};
        std::array<char,11> order{};
        unsigned used=0,npcResolved=0,npcApplied=0,npcVerified=0,
            objectAttempts=0,deferred=0,objectResolved=0,objectApplied=0,objectVerified=0;
        uint64_t OriginalScene()const{return scene;}
        uint32_t NpcActor(uint8_t slot)const{return 0x870000u+uint32_t(slot)*0x100u;}
        uint32_t ObjectActor(unsigned i)const{return 0x880000u+i*0x100u;}
        bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
            if(npcResolved>=targets.size()||npcApplied||npcVerified||
                objectApplied||slot!=targets[npcResolved].slot)return false;
            actor=NpcActor(slot);generation=uint64_t(slot)+141u;++npcResolved;return true;
        }
        bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const{
            return (slot==7||slot==18)&&actor==NpcActor(slot)&&generation==uint64_t(slot)+141u;
        }
        bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(npcApplied>=targets.size()||npcResolved!=targets.size()||npcVerified!=npcApplied||
                value!=targets[npcApplied]||actor!=NpcActor(value.slot)||used>=order.size())return false;
            rows[value.slot]=value;++npcWrites[value.slot];++npcApplied;order[used++]='N';return true;
        }
        bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(npcVerified>=targets.size()||npcApplied!=npcVerified+1||
                value!=targets[npcVerified]||actor!=NpcActor(value.slot)||rows[value.slot]!=value)return false;
            ++npcVerified;return true;
        }
        bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation){
            assert(objectResolved<keys.size()&&objectResolved==objectApplied&&
                objectVerified==objectApplied&&npcVerified==targets.size()&&
                kind==3&&key==5201u+keys[objectResolved]);
            const unsigned i=keys[objectResolved];
            ++objectAttempts;
            if(i==2&&!thirdReady){++deferred;return false;}
            actor=ObjectActor(i);generation=151u+i;++objectResolved;return true;
        }
        bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const{
            if(kind!=3||key<5201u||key>5203u)return false;
            const unsigned i=unsigned(key-5201u);
            return (i!=2||thirdReady)&&actor==ObjectActor(i)&&generation==151u+i;
        }
        bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(objectApplied>=values.size()||objectResolved!=objectApplied+1||
                objectVerified!=objectApplied||kind!=3||value!=values[objectApplied]||
                actor!=ObjectActor(keys[objectApplied])||used>=order.size())return false;
            const unsigned i=keys[objectApplied];
            states[i]=value;++writes[i];++objectApplied;order[used++]='O';return true;
        }
        bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(objectVerified>=values.size()||objectApplied!=objectVerified+1||
                kind!=3||actor!=ObjectActor(keys[objectVerified])||
                value!=values[objectVerified]||states[keys[objectVerified]]!=value)return false;
            ++objectVerified;return true;
        }
    };
    unsigned deferCases=0,deferGuests=0,deferHumans=0,deferNpcs=0,deferAccepted=0,
        deferPolls=0,deferWaiting=0,deferCompleted=0,deferNpcResolved=0,deferNpcWrites=0,
        deferNpcVerified=0,deferAttempts=0,deferBlocked=0,deferResolved=0,deferWrites=0,
        deferVerified=0,deferQuiet=0,deferBoundary=0,deferNpcRows=0,deferRemoteRows=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{1401,2800,0,1,2810,mask},committed{};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{1401,2801,0,2,2811,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=390+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=55;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                OriginalGuestHostWorldInbox players,pinnedPlayers;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestHostObjectInbox objects;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestCanonicalApplyFrame apply;
                DeferredObjectIdentityIO engine{};
                engine.scene=1800u+10u*stage+self;
                const uint64_t start=90000u+1000u*stage+100u*self,deadline=start+50u;
                const int32_t full[]={int32_t(ticket.scene_epoch),91,2,
                    7,110,220,330,800,0,18,-440,550,660,700,0};
                assert(npcs.IngestScoped(key,full,15,start,50));++deferNpcs;
                const auto pinnedNpcs=npcs;
                auto publish=[&](unsigned i,uint64_t at){
                    const int32_t shift=int32_t(i*10u);
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(501u+i);
                    words[2]=self;words[3]=count;
                    size_t n=4;
                    for(uint8_t id=1;id<=count;++id){
                        const int32_t row[]={id,100*id+shift,-200*id,300*id,500*id+shift,0};
                        for(auto value:row)words[n++]=value;
                    }
                    assert(players.IngestScoped(key,words.data(),n,at,50));++deferHumans;
                    pinnedPlayers=players;
                    assert(barrier.Observe(key,engine.scene,players,npcs,at)==(i>=2));
                };
                publish(0,start);publish(1,start+5);publish(2,start+10);
                uint32_t seq=0;
                auto enqueue=[&](unsigned countToAdd){
                    for(unsigned i=0;i<countToAdd;++i){
                        assert(seq<engine.keys.size());
                        const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
                            int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(seq+1u),
                            int32_t(9500u+seq),0,int32_t(5201u+engine.keys[seq]),3,int32_t(engine.values[seq])};
                        const auto pending=objects.Pending();
                        assert(objects.CanAcceptPolledEvent()&&objects.Ingest(event,10,key)&&
                            !objects.Poisoned()&&objects.Pending()==pending+1u);
                        ++seq;++deferAccepted;
                    }
                };
                constexpr std::array<unsigned,5> offsets{10,20,25,30,50},
                    done{2,2,6,9,9},attempts{3,4,8,11,11},blocked{1,2,2,2,2};
                constexpr std::array<std::array<uint8_t,3>,5> wantStates{{
                    {1,2,0},{1,2,0},{2,0,1},{3,3,2},{3,3,2}}};
                constexpr std::array<std::array<unsigned,3>,5> wantWrites{{
                    {1,1,0},{1,1,0},{2,2,2},{3,3,3},{3,3,3}}};
                constexpr std::array<char,11> wantOrder{'N','N','O','O','O','O','O','O','O','O','O'};
                for(unsigned step=0;step<5;++step){
                    const uint64_t at=start+offsets[step];
                    if(step==0)enqueue(6);
                    if(step==1){publish(3,at);enqueue(3);}
                    if(step==2)engine.thirdReady=true;
                    assert(players.Tick()==(step?504u:503u)&&npcs.Tick()==91&&
                        players.SameAcceptedFrame(pinnedPlayers,at)&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
                        players.Fresh(deadline+1)&&npcs.Fresh(deadline)&&!npcs.Fresh(deadline+1)&&
                        barrier.MatchesForApplication(key,engine.scene,players,npcs,at));
                    const unsigned beforeNpc=engine.npcApplied,beforeObject=engine.objectApplied;
                    const auto status=apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at);
                    assert(status==(step<3?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
                        !objects.Poisoned()&&objects.Pending()==seq-done[step]&&
                        engine.npcResolved==2&&engine.npcApplied==2&&engine.npcVerified==2&&
                        engine.npcApplied-beforeNpc==(step?0u:2u)&&
                        engine.objectAttempts==attempts[step]&&engine.deferred==blocked[step]&&
                        engine.objectResolved==done[step]&&engine.objectApplied==done[step]&&
                        engine.objectVerified==done[step]&&
                        engine.objectApplied-beforeObject==(step==0?2u:step==2?4u:step==3?3u:0u)&&
                        engine.used==2+done[step]&&engine.states==wantStates[step]&&engine.writes==wantWrites[step]);
                    for(unsigned i=0;i<engine.used;++i)assert(engine.order[i]==wantOrder[i]);
                    for(uint8_t slot=0;slot<32;++slot){
                        const bool present=slot==7||slot==18;
                        OriginalNpcValue want{},received{};
                        if(present)want=engine.targets[slot==7?0u:1u];
                        assert(engine.rows[slot]==want&&engine.npcWrites[slot]==(present?1u:0u)&&
                            npcs.Read(slot,at,received)==present);
                        if(present){assert(received==want);++deferNpcRows;}
                    }
                    for(uint8_t id=1;id<=count;++id){
                        OriginalHostAvatar row{};
                        assert(players.ReadRemote(id,at,row)==(id!=self));
                        if(id!=self){
                            const int32_t shift=step?30:20;
                            const OriginalHostAvatar want{id,100*id+shift,-200*id,300*id,500*id+shift,0};
                            assert(row==want);++deferRemoteRows;
                        }
                    }
                    ++deferPolls;
                    if(step<3)++deferWaiting;
                    else if(step==3)++deferCompleted;
                    else{assert(at==deadline&&!objects.Pending());++deferQuiet;++deferBoundary;}
                }
                assert(seq==9&&engine.order==wantOrder&&!barrier.OriginalGuestEngineApplied());
                deferNpcResolved+=engine.npcResolved;deferNpcWrites+=engine.npcApplied;
                deferNpcVerified+=engine.npcVerified;deferAttempts+=engine.objectAttempts;
                deferBlocked+=engine.deferred;deferResolved+=engine.objectResolved;
                deferWrites+=engine.objectApplied;deferVerified+=engine.objectVerified;
                ++deferGuests;
            }
            ++deferCases;
        }
    }
    assert(deferCases==6&&deferGuests==12&&deferHumans==48&&deferNpcs==12&&deferAccepted==108&&
        deferPolls==60&&deferWaiting==36&&deferCompleted==12&&deferNpcResolved==24&&deferNpcWrites==24&&
        deferNpcVerified==24&&deferAttempts==132&&deferBlocked==24&&deferResolved==108&&deferWrites==108&&
        deferVerified==108&&deferQuiet==12&&deferBoundary==12&&deferNpcRows==120&&deferRemoteRows==140);
    std::cout<<"ORIGINAL_CANONICAL_APPLY_DEFERRED_OBJECT_IDENTITY_PASS cases="<<deferCases
        <<" guests="<<deferGuests<<" humanAccepted="<<deferHumans<<" npcAccepted="<<deferNpcs
        <<" accepted="<<deferAccepted<<" polls="<<deferPolls<<" waiting="<<deferWaiting
        <<" completed="<<deferCompleted<<" npcResolved="<<deferNpcResolved<<" npcWrites="<<deferNpcWrites
        <<" npcVerified="<<deferNpcVerified<<" objectAttempts="<<deferAttempts<<" deferred="<<deferBlocked
        <<" objectResolved="<<deferResolved<<" objectWrites="<<deferWrites<<" objectVerified="<<deferVerified
        <<" quiet="<<deferQuiet<<" boundary="<<deferBoundary<<" npcRows="<<deferNpcRows
        <<" remoteRows="<<deferRemoteRows<<" synthetic callbacks only\n";
    }

    {
    // Positive ordinary materialization delay: a newer complete NPC table
    // supersedes the unresolved table. Do not partially apply either table
    // or let queued objects overtake it. All identities are synthetic.
    struct DeferredNpcLatestTableIO {
        uint64_t scene=0;
        bool latest=false,ready=false;
        std::array<OriginalNpcValue,32> rows{};
        std::array<unsigned,32> writes{};
        const std::array<OriginalNpcValue,3> targets{{
            {7,0,710,820,930,700},{18,0,-450,560,670,500},{31,0,310,320,330,900}}};
        const std::array<uint8_t,6> events{{1,2,3,0,2,3}};
        std::array<uint8_t,2> states{};
        std::array<unsigned,2> objectWrites{};
        std::array<char,9> order{};
        std::array<uint8_t,8> attemptedSlots{};
        unsigned used=0,npcAttempts=0,npcDeferred=0,npcResolved=0,npcApplied=0,npcVerified=0,
            objectResolved=0,objectApplied=0,objectVerified=0;
        uint64_t OriginalScene()const{return scene;}
        uint32_t NpcActor(uint8_t slot)const{return 0x890000u+uint32_t(slot)*0x100u;}
        uint32_t ObjectActor(unsigned i)const{return 0x8A0000u+i*0x100u;}
        bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation){
            assert(npcAttempts<attemptedSlots.size()&&!npcApplied&&!npcVerified&&!objectApplied);
            attemptedSlots[npcAttempts++]=slot;
            if(slot==18&&!ready){++npcDeferred;return false;}
            if(latest)assert(slot==7||slot==18||slot==31);
            else assert(slot==3||slot==7);
            actor=NpcActor(slot);generation=uint64_t(slot)+161u;++npcResolved;return true;
        }
        bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const{
            const bool present=latest?(slot==7||slot==18||slot==31):(slot==3||slot==7||slot==18);
            return present&&(slot!=18||ready)&&actor==NpcActor(slot)&&generation==uint64_t(slot)+161u;
        }
        bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(!latest||!ready||npcResolved!=6||npcApplied>=targets.size()||
                npcVerified!=npcApplied||value!=targets[npcApplied]||
                actor!=NpcActor(value.slot)||used>=order.size())return false;
            rows[value.slot]=value;++writes[value.slot];++npcApplied;order[used++]='N';return true;
        }
        bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value){
            if(npcVerified>=targets.size()||npcApplied!=npcVerified+1||
                value!=targets[npcVerified]||actor!=NpcActor(value.slot)||rows[value.slot]!=value)return false;
            ++npcVerified;return true;
        }
        bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation){
            if(objectResolved>=events.size()||objectResolved!=objectApplied||
                objectVerified!=objectApplied||npcVerified!=targets.size()||
                kind!=3||key!=5301u+objectResolved%2u)return false;
            const unsigned i=objectResolved%2u;
            actor=ObjectActor(i);generation=171u+i;++objectResolved;return true;
        }
        bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const{
            return kind==3&&(key==5301u||key==5302u)&&actor==ObjectActor(unsigned(key-5301u))&&
                generation==171u+key-5301u;
        }
        bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(objectApplied>=events.size()||objectResolved!=objectApplied+1||
                objectVerified!=objectApplied||kind!=3||value!=events[objectApplied]||
                actor!=ObjectActor(objectApplied%2u)||used>=order.size())return false;
            const unsigned i=objectApplied%2u;
            states[i]=value;++objectWrites[i];++objectApplied;order[used++]='O';return true;
        }
        bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t value){
            if(objectVerified>=events.size()||objectApplied!=objectVerified+1||
                kind!=3||actor!=ObjectActor(objectVerified%2u)||
                value!=events[objectVerified]||states[objectVerified%2u]!=value)return false;
            ++objectVerified;return true;
        }
    };
    unsigned npcWaitCases=0,npcWaitGuests=0,npcWaitHumans=0,npcWaitNpcs=0,npcWaitAccepted=0,
        npcWaitPolls=0,npcWaitWaiting=0,npcWaitCompleted=0,npcWaitAttempts=0,npcWaitDeferred=0,
        npcWaitResolved=0,npcWaitWrites=0,npcWaitVerified=0,npcWaitObjectResolved=0,
        npcWaitObjectWrites=0,npcWaitObjectVerified=0,npcWaitQuiet=0,npcWaitBoundary=0,
        npcWaitRows=0,npcWaitRemoteRows=0;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{1501,2900,0,1,2910,mask},committed{};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{1501,2901,0,2,2911,mask};
                assert(host.PrepareNext(ticket,next,true,true));ticket=next;
            }
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t self=2;self<=count;++self){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=400+stage;key.sceneEpoch=ticket.scene_epoch;
                key.rosterRevision=56;key.tokenLo=uint32_t(ticket.nonce);
                key.stage=uint8_t(ticket.stage);key.selfSlot=self;key.participants=mask;
                OriginalGuestHostWorldInbox players;
                OriginalGuestHostNpcInbox npcs;
                OriginalGuestHostObjectInbox objects;
                OriginalGuestCanonicalSourceBarrier barrier;
                OriginalGuestCanonicalApplyFrame apply;
                DeferredNpcLatestTableIO engine{};
                engine.scene=1900u+10u*stage+self;
                const uint64_t start=95000u+1000u*stage+100u*self,deadline=start+50u;
                const int32_t first[]={int32_t(ticket.scene_epoch),101,3,
                    3,310,420,530,900,0,7,700,800,900,800,0,18,-400,500,600,600,0};
                assert(npcs.IngestScoped(key,first,21,start,50));++npcWaitNpcs;
                auto pinnedNpcs=npcs;
                for(unsigned i=0;i<3;++i){
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(601u+i);
                    words[2]=self;words[3]=count;
                    size_t n=4;
                    for(uint8_t id=1;id<=count;++id){
                        const int32_t row[]={id,100*id,-200*id,300*id,500*id,0};
                        for(auto value:row)words[n++]=value;
                    }
                    const auto at=start+5u*i;
                    assert(players.IngestScoped(key,words.data(),n,at,50));++npcWaitHumans;
                    assert(barrier.Observe(key,engine.scene,players,npcs,at)==(i==2));
                }
                const auto pinnedPlayers=players;
                uint32_t seq=0;
                auto enqueue=[&](){
                    for(unsigned i=0;i<3;++i){
                        assert(seq<engine.events.size());
                        const int32_t event[]={int32_t(key.sceneEpoch),int32_t(key.rosterRevision),
                            int32_t(key.tokenHi),int32_t(key.tokenLo),int32_t(seq+1u),
                            int32_t(9600u+seq),0,int32_t(5301u+seq%2u),3,int32_t(engine.events[seq])};
                        const auto pending=objects.Pending();
                        assert(objects.CanAcceptPolledEvent()&&objects.Ingest(event,10,key)&&
                            !objects.Poisoned()&&objects.Pending()==pending+1u);
                        ++seq;++npcWaitAccepted;
                    }
                };
                constexpr std::array<unsigned,5> offsets{10,20,25,30,50},
                    done{0,0,4,6,6},attempts{3,5,8,8,8},deferred{1,2,2,2,2},
                    resolved{2,3,6,6,6};
                constexpr std::array<std::array<uint8_t,2>,5> wantStates{{
                    {0,0},{0,0},{3,0},{2,3},{2,3}}};
                constexpr std::array<char,9> wantOrder{'N','N','N','O','O','O','O','O','O'};
                constexpr std::array<uint8_t,8> wantSlots{3,7,18,7,18,7,18,31};
                for(unsigned step=0;step<5;++step){
                    const uint64_t at=start+offsets[step];
                    if(step==0)enqueue();
                    if(step==1){
                        const int32_t last[]={int32_t(ticket.scene_epoch),102,3,
                            7,710,820,930,700,0,18,-450,560,670,500,0,31,310,320,330,900,0};
                        assert(npcs.IngestScoped(key,last,21,at,30));++npcWaitNpcs;
                        pinnedNpcs=npcs;engine.latest=true;enqueue();
                        assert(barrier.Observe(key,engine.scene,players,npcs,at));
                    }
                    if(step==2)engine.ready=true;
                    assert(players.Tick()==603&&npcs.Tick()==(step?102u:101u)&&
                        players.SameAcceptedFrame(pinnedPlayers,at)&&npcs.SameAcceptedFrame(pinnedNpcs,at)&&
                        players.Fresh(start+60)&&!players.Fresh(start+61)&&
                        npcs.Fresh(deadline)&&!npcs.Fresh(deadline+1)&&
                        barrier.MatchesForApplication(key,engine.scene,players,npcs,at));
                    const unsigned beforeNpc=engine.npcApplied,beforeObject=engine.objectApplied;
                    const auto status=apply.Tick(engine,barrier,key,engine.scene,players,npcs,objects,at);
                    assert(status==(step<3?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
                        !objects.Poisoned()&&objects.Pending()==seq-done[step]&&
                        engine.npcAttempts==attempts[step]&&engine.npcDeferred==deferred[step]&&
                        engine.npcResolved==resolved[step]&&engine.npcApplied==(step<2?0u:3u)&&
                        engine.npcVerified==engine.npcApplied&&engine.npcApplied-beforeNpc==(step==2?3u:0u)&&
                        engine.objectResolved==done[step]&&engine.objectApplied==done[step]&&
                        engine.objectVerified==done[step]&&engine.objectApplied-beforeObject==(step==2?4u:step==3?2u:0u)&&
                        engine.used==engine.npcApplied+done[step]&&engine.states==wantStates[step]&&
                        engine.objectWrites[0]==(done[step]+1u)/2u&&engine.objectWrites[1]==done[step]/2u);
                    for(unsigned i=0;i<engine.used;++i)assert(engine.order[i]==wantOrder[i]);
                    for(unsigned i=0;i<engine.npcAttempts;++i)assert(engine.attemptedSlots[i]==wantSlots[i]);
                    for(uint8_t slot=0;slot<32;++slot){
                        const bool present=step?(slot==7||slot==18||slot==31):(slot==3||slot==7||slot==18);
                        OriginalNpcValue source{},local{},received{};
                        if(present){
                            if(step)source=engine.targets[slot==7?0u:slot==18?1u:2u];
                            else if(slot==3)source={3,0,310,420,530,900};
                            else if(slot==7)source={7,0,700,800,900,800};
                            else source={18,0,-400,500,600,600};
                        }
                        if(step>=2&&present)local=source;
                        assert(engine.rows[slot]==local&&engine.writes[slot]==(step>=2&&present?1u:0u)&&
                            npcs.Read(slot,at,received)==present);
                        if(present){assert(received==source);++npcWaitRows;}
                    }
                    for(uint8_t id=1;id<=count;++id){
                        OriginalHostAvatar row{};
                        assert(players.ReadRemote(id,at,row)==(id!=self));
                        if(id!=self){
                            const OriginalHostAvatar want{id,100*id,-200*id,300*id,500*id,0};
                            assert(row==want);++npcWaitRemoteRows;
                        }
                    }
                    ++npcWaitPolls;
                    if(step<3)++npcWaitWaiting;
                    else if(step==3)++npcWaitCompleted;
                    else{assert(at==deadline&&!objects.Pending());++npcWaitQuiet;++npcWaitBoundary;}
                }
                assert(seq==6&&engine.order==wantOrder&&engine.attemptedSlots==wantSlots&&!barrier.OriginalGuestEngineApplied());
                npcWaitAttempts+=engine.npcAttempts;npcWaitDeferred+=engine.npcDeferred;
                npcWaitResolved+=engine.npcResolved;npcWaitWrites+=engine.npcApplied;npcWaitVerified+=engine.npcVerified;
                npcWaitObjectResolved+=engine.objectResolved;npcWaitObjectWrites+=engine.objectApplied;
                npcWaitObjectVerified+=engine.objectVerified;++npcWaitGuests;
            }
            ++npcWaitCases;
        }
    }
    assert(npcWaitCases==6&&npcWaitGuests==12&&npcWaitHumans==36&&npcWaitNpcs==24&&npcWaitAccepted==72&&
        npcWaitPolls==60&&npcWaitWaiting==36&&npcWaitCompleted==12&&npcWaitAttempts==96&&npcWaitDeferred==24&&
        npcWaitResolved==72&&npcWaitWrites==36&&npcWaitVerified==36&&npcWaitObjectResolved==72&&
        npcWaitObjectWrites==72&&npcWaitObjectVerified==72&&npcWaitQuiet==12&&npcWaitBoundary==12&&
        npcWaitRows==180&&npcWaitRemoteRows==140);
    std::cout<<"ORIGINAL_CANONICAL_APPLY_DEFERRED_NPC_LATEST_TABLE_PASS cases="<<npcWaitCases
        <<" guests="<<npcWaitGuests<<" humanAccepted="<<npcWaitHumans<<" npcAccepted="<<npcWaitNpcs
        <<" accepted="<<npcWaitAccepted<<" polls="<<npcWaitPolls<<" waiting="<<npcWaitWaiting
        <<" completed="<<npcWaitCompleted<<" npcAttempts="<<npcWaitAttempts<<" npcDeferred="<<npcWaitDeferred
        <<" npcResolved="<<npcWaitResolved<<" npcWrites="<<npcWaitWrites<<" npcVerified="<<npcWaitVerified
        <<" objectResolved="<<npcWaitObjectResolved<<" objectWrites="<<npcWaitObjectWrites
        <<" objectVerified="<<npcWaitObjectVerified<<" quiet="<<npcWaitQuiet<<" boundary="<<npcWaitBoundary
        <<" npcRows="<<npcWaitRows<<" remoteRows="<<npcWaitRemoteRows<<" synthetic callbacks only\n";
    }

    // Independent ordinary sink backpressure fixture: a new valid frame
    // after a declined offer owns the next contiguous accepted tick.
    // These are detached synthetic rows, not another engine scheduler.
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        const MissionTicket ticket{301,1700,0,1,1710,mask};
        MissionTicket committed{};
        assert(host.Prepare(ticket,true));
        for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
        assert(host.Commit(committed)&&committed==ticket);
        CommittedHostReadbackOffer publisher;
        CommittedHostWorldReadback sample{};
        sample.ticket=ticket;sample.nativeScene=901;sample.rosterRevision=43;
        unsigned attempts=0;
        for(uint32_t frame=1;frame<=3;++frame){
            sample.originalFrame=frame;
            for(uint8_t id=1;id<=count;++id)
                sample.humans[id]={id,int32_t(100*id+frame),0,100*id,0,0};
            const uint64_t at=30000+10u*frame;
            const auto offered=publisher.Offer(host,ticket,sample,at,
                [&](const MissionTicket& live,uint64_t scene,uint32_t currentFrame,
                    uint32_t revision)noexcept{
                    return live==ticket&&scene==901&&currentFrame==frame&&revision==43;
                },[&]()noexcept{return at+1;},
                [&](const HostReadbackPublication& p)noexcept{
                    ++attempts;
                    assert(p.capturedAtMs==at&&p.views.originalFrame==frame&&
                        p.views.wireTick==(frame==1?1u:2u));
                    return frame!=2; // ordinary bounded sink backpressure
                });
            assert(bool(offered)==(frame!=2)&&attempts==frame&&
                publisher.AcceptedTick()==(frame==3?2u:1u));
            if(offered)assert(offered->views.wireTick==publisher.AcceptedTick());
        }
    }
    std::cout<<"ORIGINAL_COMMITTED_HOST_READBACK_OFFER_PASS staged sink accepts exact detached frame with original capture stamp, declined valid offer leaves contiguous accepted ticks, full scheduler display consumes accepted projections; no live TLS\n";
}
} // namespace bo_story
