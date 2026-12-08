// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Sparse input scheduler fixture only. All ownership, scene and movement
// evidence below belongs to the synthetic test world, never BLACK memory.
#pragma once
#include "committed_host_pad_batch.hpp"
#include "committed_host_readback_offer.hpp"
#include "committed_host_actor_frame.hpp"
#include "host_committed_pose_ingress.hpp"
#include "host_committed_puppet_values.hpp"
#include "committed_body_motion_display.hpp"
#include "../bridge/puppet_display_sample.hpp"
#include <bit>
#include "../room_network/room_original_host_setup_tick.hpp"
#include <cassert>

namespace bo_story {
class SparseHostPadSchedulerFixture final {
    using Clock=std::chrono::steady_clock;
    using PadBatch=CommittedHostPadBatch;
    using Setup=blackcoop::OriginalSetupScene;
    struct World {
        uint8_t active=1;
        unsigned visits=0,frames=0;
        std::array<uint8_t,3> order{};
        std::array<int32_t,5> x{},y{},z{},flags{},updates{},connected{};
        std::array<float,5> forwardX{},forwardZ{};
        const PadBatch* batch=nullptr;
    } world_;
    struct IO {
        World* world=nullptr;
        Setup scope{};
        uint64_t OriginalScene()const{return scope.nativeScene;}
        uint32_t CorePhase(uint32_t root)const{return root==scope.world?0x1Cu:0u;}
        bool OwnsMaterializedActor(uint32_t value,uint32_t size)const{
            return value==scope.ownedActor&&size==0x900u;
        }
        bool OwnsOriginalCamera(uint32_t value,uint32_t size)const{
            return value==scope.ownedOwner&&size==0x16C0u;
        }
        bool Read32(uint32_t address,uint32_t& value)const{
            if(address==0x2D45D4u)value=scope.world;
            else if(address==0x2D12B8u)value=scope.p1Owner;
            else if(address==scope.p1Actor)value=0x28CFE0u;
            else if(address==scope.p1Actor+0xC4u)value=2u;
            else return false;
            return true;
        }
        bool EnterOwnedOriginalContext(const Setup& s){
            assert(world->active==1&&s.peer==scope.peer);
            world->active=s.peer;return true;
        }
        bool GuestSetup1E0E40(uint32_t root,uint32_t arg,uint32_t& result){
            assert(world->active==scope.peer&&root==scope.world&&!arg);
            result=1;return true;
        }
        bool RestoreOriginalP1(const Setup& s){
            assert(world->active==s.peer&&s.peer==scope.peer);
            world->active=1;return true;
        }
        bool FullP1Restored(const Setup&)const{return world->active==1;}
        bool ReadyForOriginalHumanUpdate(const Setup& s,uint32_t frame)const{
            const auto* batch=world->batch;
            return world->active==1&&s.peer==scope.peer&&batch&&
                batch->originalFrame==frame&&batch->ticket.scene_epoch==s.signedEpoch&&
                (batch->reservedPeerMask&(1u<<(s.peer-1)));
        }
        bool EnterOwnedOriginalHumanContext(const Setup& s){return EnterOwnedOriginalContext(s);}
        bool CallOriginalHumanUpdate(const Setup& s,uint32_t frame){
            assert(world->active==s.peer&&world->batch&&world->batch->originalFrame==frame&&
                world->visits<world->order.size());
            world->order[world->visits++]=s.peer;
            ++world->updates[s.peer];
            const auto& pad=world->batch->ports[s.peer-2];
            if(pad.connected){
                assert(pad.port==s.peer-1&&pad.epoch==s.signedEpoch&&pad.sequence);
                ++world->connected[s.peer];
                // Independent fixture accumulators, not physics or actor writes.
                world->x[s.peer]+=pad.lx;world->y[s.peer]+=pad.ly;
            }else{
                assert(!pad.port&&!pad.sequence&&!pad.lx&&!pad.ly&&!pad.rx&&!pad.ry&&
                    !pad.yawCentiDegrees&&!pad.epoch&&!pad.buttons);
                for(auto value:pad.analog)assert(!value);
            }
            return true;
        }
    };
    blackcoop::OriginalHostHumanLanes lanes_;
    blackcoop::OriginalSetupFrameScheduler scheduler_;
    std::array<blackcoop::OriginalHumanProof,5> proofs_{};
    std::array<IO,3> engines_{};
    std::array<IO*,3> io_{};
    MissionTicket ticket_{};
    uint8_t count_=0;
    uint64_t nativeScene_=0,lifecycle_=0;
    // Independently retained host-local detached appearance state.
    blackcoop::OriginalAllOtherHumansSource hostSource_;
    bo_bridge::OriginalPuppetCanonicalPoseGate hostGate_;
    std::array<bo_bridge::OriginalBotSlotSource,bo_bridge::kOriginalBotPoolSlots> hostPool_{};
    std::array<uint64_t,5> hostGenerations_{0,101,202,303,404};
    CommittedBodyMotionDisplay hostDisplay_;
    // The detached UI consumer survives the synthetic scene transition.
    // The pose gate, source, and resource bindings do not.
    CommittedBodyMotionDisplay* displayConsumer_=&hostDisplay_;
    bool appearanceRetired_=false;
    CommittedHostReadbackOffer publicationOffer_;
    // Detached fixture mailbox, NOT a live socket or Java queue ack.
    std::optional<HostReadbackPublication> pendingPublication_;
    uint32_t acceptedPublicationTick_=0;
public:
    struct Result {
        PadBatch batch{};
        std::array<int32_t,5> x{},y{},updates{},connected{};
        HostReadbackPerspectives views{};
        std::array<unsigned,4> actorEvidence{}; // rows, reads, actor checks, frame checks
        BodyDisplayChange hostDisplay{};
        std::array<unsigned,5> hostClips{};
        bo_bridge::PuppetDisplaySample hostSample{};
        HostReadbackPublication publication{};
        uint32_t acceptedPublicationTick=0;
    };
    unsigned CheckCurrentHostAppearance(const HostMissionBarrier& mission,uint64_t at){
        assert(count_&&((lifecycle_==1&&world_.frames==11)||(lifecycle_==2&&world_.frames==4))&&!appearanceRetired_);
        const auto selected=ReadCommittedHostPuppetValues(mission,ticket_,43,hostSource_,
            hostGate_,hostPool_,hostGenerations_,true,mission.MatchesCommitted(ticket_),true,at);
        assert(selected&&selected->count==count_-1&&selected->sourceTick==world_.frames&&
            selected->receiptMs==7000000u+1000u*count_+10u*world_.frames+100000u*(lifecycle_-1u));
        return unsigned(selected->rosterMask&~1u);
    }
    std::array<unsigned,5> RetireHostAppearance(const HostMissionBarrier& mission,uint64_t at){
        assert(count_&&((lifecycle_==1&&world_.frames==11)||(lifecycle_==2&&world_.frames==4))&&
            !appearanceRetired_&&!mission.MatchesCommitted(ticket_));
        // Old detached source values remain independently fresh. Mission
        // retirement, not expiry or fabricated teardown, revokes the read.
        const uint64_t localLifetime=4000u+count_+1000u*(lifecycle_-1u);
        unsigned fresh=0;
        for(uint8_t id=2;id<=count_;++id){
            blackcoop::OriginalOtherHumanBody row{};
            assert(hostSource_.Read(id,at,row)&&row.epoch==ticket_.scene_epoch&&row.tick==world_.frames);
            ++fresh;
        }
        const auto selected=ReadCommittedHostPuppetValues(mission,ticket_,43,hostSource_,
            hostGate_,hostPool_,hostGenerations_,true,mission.MatchesCommitted(ticket_),true,at);
        assert(!selected);
        CommittedBodyMotionDisplayState hidden{},again{};
        assert(displayConsumer_->Poll(ticket_,1,localLifetime,43,selected,hidden)&&
            !hidden.display.current.visibleMask&&!hidden.display.current.sourceTick&&
            !hidden.display.current.receiptMs&&!hidden.display.addedMask&&
            hidden.display.retiredMask==uint8_t(ticket_.participants&~1u));
        assert(displayConsumer_->Poll(ticket_,1,localLifetime,43,selected,again)&&
            !again.display.retiredMask&&!again.display.addedMask&&!again.display.current.visibleMask);
        unsigned clips=0;
        for(uint8_t id=1;id<=4;++id){
            assert(!hidden.desiredClip[id]&&!again.desiredClip[id]);
            clips+=hidden.desiredClip[id];
        }
        appearanceRetired_=true;
        return {hidden.display.retiredMask,again.display.retiredMask,clips,fresh,world_.frames};
    }
    void Initialize(const MissionTicket& ticket,uint8_t count,
                    uint64_t nativeScene=0,uint64_t lifecycle=1,
                    SparseHostPadSchedulerFixture* prior=nullptr){
        using namespace blackcoop;
        assert(!count_&&count>=2&&count<=4&&ticket.participants==(1u<<count)-1u);
        assert(lifecycle);
        ticket_=ticket;count_=count;
        nativeScene_=nativeScene?nativeScene:901+uint64_t(count);
        lifecycle_=lifecycle;
        if(prior){
            assert(lifecycle==prior->lifecycle_+1u&&prior->appearanceRetired_&&prior->count_==count&&
                prior->nativeScene_!=nativeScene_&&prior->ticket_!=ticket);
            displayConsumer_=prior->displayConsumer_;
            for(uint8_t id=1;id<=count;++id)hostGenerations_[id]+=1000u*(lifecycle-1u);
        }
        // Independently modeled test-world resource ownership, not inferred
        // from the input envelope or numeric signed epoch.
        const OriginalHumanHostScene scene{nativeScene_,ticket.scene_epoch,
            0x300000,0x300030,0x400000,0x480000,0x490000,ticket.participants};
        assert(lanes_.Bind(scene));
        world_.x[1]=77;world_.y[1]=-88;
        // Independent fixture pose coordinates and forward vectors,
        // not pad intent. Java expects the corresponding 9/18/27/36 deg.
        constexpr std::array<float,5> fx{0.f,.156434465f,.309016994f,.453990500f,.587785252f};
        constexpr std::array<float,5> fz{0.f,.987688341f,.951056516f,.891006524f,.809016994f};
        for(uint8_t id=1;id<=count;++id){
            world_.z[id]=100*id;world_.forwardX[id]=fx[id];world_.forwardZ[id]=fz[id];
        }
        for(uint8_t id=2;id<=count;++id){
            const uint32_t start=0x100000u+uint32_t(id)*0x40000u;
            auto& engine=engines_[id-2];engine.world=&world_;
            engine.scope={scene.originalScene,scene.signedEpoch,scene.world,
                scene.p1Actor,scene.p1Owner,start,start+0x2000u,id};
            io_[id-2]=&engine;
            assert(scheduler_.Bind(engine,engine.scope,ticket.participants));
            auto& proof=proofs_[id];proof.peer=id;
            proof.resources={start,start+0x2000u,start+0x4000u,start+0x6000u,
                start+0x8000u,start+0xa000u,start+0xc000u,start+0xe000u,
                start+0x10000u,start+0x12000u};
            proof.nativeOwned=proof.setupDone=proof.proxyOwned=proof.aiBound=true;
            proof.animationOwned=proof.audioOwned=proof.weaponOwned=proof.bodyVisible=true;
            proof.engineTeardownProven=proof.hostWorldAuthoritative=true;
        }
        assert(scheduler_.Tick(io_,1)==OriginalSetupState::SetupFinished);
        assert(world_.active==1&&!world_.visits);
        for(unsigned phase=1;phase<=5;++phase)
            for(uint8_t id=2;id<=count;++id){
                auto& proof=proofs_[id];proof.phase=static_cast<OriginalHumanPhase>(phase);
                proof.frame=phase;assert(lanes_.Advance(proof));
            }
    }
    Result Advance(const HostMissionBarrier& mission,const MissionTicket& ticket,
        const blackcoop::OriginalHostHumanInbox& inbox,uint32_t frame,Clock::time_point now){
        using namespace blackcoop;
        assert(count_&&ticket==ticket_&&frame==6u+world_.frames&&world_.active==1&&!appearanceRetired_);
        auto preview=[&]{
            return PreviewCommittedHostPadBatch(mission,ticket,lanes_,inbox,
                lifecycle_,frame,true,true,now);
        };
        // Do not use the previous frame's ownership observation.
        assert(!preview());
        for(uint8_t id=2;id<=count_;++id){
            proofs_[id].frame=frame;assert(lanes_.Advance(proofs_[id]));
        }
        const auto batch=preview();
        assert(batch&&batch->originalFrame==frame&&batch->ticket==ticket&&
            batch->reservedPeerMask==uint8_t(ticket.participants&~1u));
        ++world_.frames;world_.visits=0;world_.batch=&*batch;
        const auto updated=scheduler_.TickHumans(io_,frame);
        assert(updated==OriginalHumanUpdateStatus::Updated);
        world_.batch=nullptr;
        assert(world_.active==1&&world_.visits==unsigned(count_-1)&&
            world_.x[1]==77&&world_.y[1]==-88&&!world_.updates[1]&&!world_.connected[1]&&
            !scheduler_.Quarantined());
        for(uint8_t id=2;id<=count_;++id)
            assert(world_.order[id-2]==id&&world_.updates[id]==int32_t(world_.frames));
        // Independent synthetic source changes, not inferred from a
        // pad sequence, stick, fire/jump intent or controller freshness.
        // Independent post-update observations can occur even on idle
        // polls; the first-stage fixture includes a fully idle poll.
        if(world_.frames==4||world_.frames==10){
            const bool later=world_.frames==10;
            constexpr std::array<float,5> fxA{0.f,-1.f,0.f,1.f,0.f};
            constexpr std::array<float,5> fzA{0.f,0.f,1.f,0.f,-1.f};
            constexpr std::array<float,5> fxB{0.f,0.f,-1.f,0.f,1.f};
            constexpr std::array<float,5> fzB{0.f,1.f,0.f,-1.f,0.f};
            for(uint8_t id=1;id<=count_;++id){
                world_.z[id]=100*id+(later?-125:17);
                world_.flags[id]=(id+(later?1:0))%4;
                world_.forwardX[id]=(later?fxB:fxA)[id];
                world_.forwardZ[id]=(later?fzB:fzA)[id];
            }
            if(later)assert(!batch->freshPeerMask);
        }
        // Exercise the existing complete actor-frame reader AFTER all
        // serial visits. Numeric actor keys refer only to these bounded
        // synthetic fields; never dereference or map engine memory.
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
        const uint64_t scene=nativeScene_;
        const std::array<uint64_t,5> generations{0,11,22,33,44};
        auto actorFor=[&](uint8_t id)noexcept{
            return id==1?0x300030u:proofs_[id].resources.actor;
        };
        std::array<HostActorPoseBinding,4> bindings{};
        std::array<PoseMemory,5> memories{};
        for(uint8_t id=1;id<=count_;++id){
            const uint32_t actor=actorFor(id);
            bindings[count_-id]={scene,generations[id],frame,actor,id,world_.flags[id]};
            memories[id]={actor,{float(world_.x[id])/100.f,float(world_.y[id])/100.f,
                float(world_.z[id])/100.f,world_.forwardX[id],world_.forwardZ[id]}};
        }
        unsigned frameChecks=0,reads=0,actorChecks=0;
        std::array<unsigned,5> witnessed{};
        std::array<uint8_t,8> order{};
        const auto currentFrame=[&]()noexcept{
            return world_.active==1&&!world_.batch&&frame==5u+world_.frames&&
                updated==OriginalHumanUpdateStatus::Updated;
        };
        // Independent fixture host read clock, sampled before the
        // observation. Neither guest receipt nor input age renews it.
        const uint64_t hostStarted=7000000u+1000u*count_+10u*world_.frames+
            100000u*(lifecycle_-1u);
        const uint64_t hostCompleted=hostStarted+2;
        const auto readback=ReadCommittedHostActorFrame(mission,ticket,lanes_,
            scene,frame,43,updated,generations,
            std::span<const HostActorPoseBinding>(bindings.data(),count_),
            [&](const HostActorPoseBinding& b)noexcept -> const PoseMemory&{
                assert(reads<order.size());
                order[reads++]=b.peer;
                return memories[b.peer];
            },
            [&](const MissionTicket& selected,uint64_t native,uint32_t observedFrame,
                uint32_t revision)noexcept{
                ++frameChecks;
                return selected==ticket_&&native==scene&&observedFrame==frame&&
                    revision==43&&currentFrame();
            },
            [&](const HostActorPoseBinding& b)noexcept{
                const uint8_t id=b.peer;
                if(id<1||id>count_)return false;
                ++witnessed[id];++actorChecks;
                return currentFrame()&&b.nativeScene==scene&&b.originalFrame==frame&&
                    b.actorGeneration==generations[id]&&b.actor==actorFor(id)&&
                    (id==1||lanes_.PadReady(id,ticket.scene_epoch))&&b.flags==world_.flags[id];
            });
        assert(readback&&frameChecks==4&&reads==2u*count_&&actorChecks==10u*count_);
        for(uint8_t id=1;id<=count_;++id){
            assert(witnessed[id]==10&&order[count_-id]==id&&order[count_+id-1]==id);
            const auto& pose=readback->humans[id];
            constexpr std::array<int32_t,5> yawA{0,-9000,0,9000,18000};
            constexpr std::array<int32_t,5> yawB{0,0,-9000,18000,9000};
            const auto expectedYaw=world_.frames<4?900*id:
                world_.frames<10?yawA[id]:yawB[id];
            assert(pose.id==id&&pose.x==world_.x[id]&&pose.y==world_.y[id]&&
                pose.z==world_.z[id]&&pose.yaw==expectedYaw&&pose.flags==world_.flags[id]);
        }
        // The real staged offer allocates a sequence only after the
        // fixture sink accepts its detached value. Do not use the
        // scheduler's frame counter as the publisher's chosen tick.
        assert(!pendingPublication_);
        const auto scopeCurrent=[&](const MissionTicket& selected,uint64_t native,
            uint32_t observedFrame,uint32_t revision)noexcept{
            return selected==ticket_&&native==scene&&observedFrame==frame&&
                revision==43&&currentFrame()&&
                lanes_.AllPadsReadyAtFrame(ticket.scene_epoch,frame);
        };
        const auto offered=publicationOffer_.Offer(mission,ticket,*readback,hostStarted,
            scopeCurrent,[hostCompleted]()noexcept{return hostCompleted;},
            [&](const HostReadbackPublication& value)noexcept{
                // Independent fixture acceptance boundary. No duplicate
                // pending mailbox, no scope substitution or refreshed age.
                if(pendingPublication_||!mission.MatchesCommitted(ticket_)||
                   !scopeCurrent(value.views.ticket,value.nativeScene,
                       value.views.originalFrame,value.rosterRevision)||
                   hostCompleted<value.capturedAtMs||
                   hostCompleted-value.capturedAtMs>350||
                   value.views.wireTick!=acceptedPublicationTick_+1u)
                    return false;
                pendingPublication_=value;
                acceptedPublicationTick_=value.views.wireTick;
                return true;
            });
        assert(offered&&pendingPublication_&&
            publicationOffer_.AcceptedTick()==acceptedPublicationTick_);
        const auto publication=*pendingPublication_;
        pendingPublication_.reset(); // transfer exactly one owned mailbox value
        assert(publication.views.ticket==ticket&&publication.nativeScene==scene&&
            publication.rosterRevision==43&&publication.capturedAtMs==hostStarted&&
            publication.views.originalFrame==frame&&publication.views.wireTick==world_.frames&&
            offered->capturedAtMs==publication.capturedAtMs&&
            offered->views.wireTick==publication.views.wireTick);
        const auto* views=&publication.views;
        // Consume exactly the same complete captured actor frame locally.
        // The guest Java/JNI projections below still use this readback.
        // These host-local appearance resources are synthetic and separate
        // from the guests' pools, and do not establish native renderability.
        using namespace bo_bridge;
        if(world_.frames==1){
            hostPool_[6]={731u+count_,41,42,43,44};
            for(uint8_t i=0;i<3;++i)
                hostPool_[31-i]={0,0,uint32_t(51+i),uint32_t(61+i),uint32_t(71+i)};
            assert(hostGate_.Arm(ticket.scene_epoch,ticket.nonce,1,ticket.participants,true,true));
        }
        const auto hostPose=IngestCommittedHostPoseFrame(mission,ticket,*readback,
            scene,frame,43,currentFrame(),views->wireTick,hostSource_,hostStarted,hostCompleted);
        assert(hostPose&&hostPose->self==1&&hostPose->tick==views->wireTick&&
            hostPose->receiptMs==hostStarted);
        PuppetPoseBatch accepted{};
        if(world_.frames==1){
            OriginalBotPuppetPlanner planner;
            OriginalBotLookPlan plan{};
            assert(planner.Bind(ticket.scene_epoch,1,ticket.participants,true,true)&&
                planner.Plan(hostPool_,hostGenerations_,plan));
            assert(hostGate_.Accept(plan,hostPool_,hostGenerations_,*hostPose,hostCompleted,accepted));
        }else{
            assert(hostGate_.AcceptContinuing(hostPool_,hostGenerations_,*hostPose,hostCompleted,accepted));
        }
        const auto bodies=ReadCommittedHostPuppetValues(mission,ticket,43,hostSource_,
            hostGate_,hostPool_,hostGenerations_,true,true,currentFrame(),hostCompleted);
        assert(bodies&&bodies->count==count_-1&&bodies->receiptMs==hostStarted&&
            bodies->sourceTick==views->wireTick);
        CommittedBodyMotionDisplayState motion{};
        const uint64_t localLifetime=4000u+count_+1000u*(lifecycle_-1u);
        assert(displayConsumer_->Poll(ticket,1,localLifetime,43,bodies,motion));
        const auto& display=motion.display;
        assert(!motion.desiredClip[0]&&!motion.desiredClip[1]);
        assert(display.current.self==1&&display.current.visibleMask==batch->reservedPeerMask&&
            display.current.receiptMs==hostStarted&&display.current.sourceTick==views->wireTick&&
            !display.retiredMask&&display.addedMask==(world_.frames==1?batch->reservedPeerMask:0));
        // Only after the current host source and pinned appearance
        // have passed their existing gates. Read the history owned by
        // that very gate; no separately supplied pose endpoint.
        PuppetDisplaySample sample{};
        const uint64_t target=world_.frames==1?hostStarted:
            world_.frames==11?hostStarted+1:hostStarted-5;
        assert(ReadPuppetDisplaySample(hostGate_,ticket.scene_epoch,ticket.nonce,
            1,ticket.participants,true,true,hostPool_,hostGenerations_,
            target,hostCompleted,sample));
        assert(sample.toTick==display.current.sourceTick&&
            sample.toReceiptMs==display.current.receiptMs&&
            sample.count==count_-1);
        return {*batch,world_.x,world_.y,world_.updates,world_.connected,*views,
            {count_,reads,actorChecks,frameChecks},display,motion.desiredClip,sample,
            publication,acceptedPublicationTick_};
    }
};
} // namespace bo_story
