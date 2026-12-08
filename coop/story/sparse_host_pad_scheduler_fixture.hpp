// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Sparse input scheduler fixture only. All ownership, scene and movement
// evidence below belongs to the synthetic test world, never BLACK memory.
#pragma once
#include "committed_host_pad_batch.hpp"
#include "host_readback_perspectives.hpp"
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
        std::array<int32_t,5> x{},y{},z{},yaw{},updates{},connected{};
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
public:
    struct Result {
        PadBatch batch{};
        std::array<int32_t,5> x{},y{},updates{},connected{};
        HostReadbackPerspectives views{};
    };
    void Initialize(const MissionTicket& ticket,uint8_t count){
        using namespace blackcoop;
        assert(!count_&&count>=2&&count<=4&&ticket.participants==(1u<<count)-1u);
        ticket_=ticket;count_=count;
        // Independently modeled test-world resource ownership, not inferred
        // from the input envelope or numeric signed epoch.
        const OriginalHumanHostScene scene{901+uint64_t(count),ticket.scene_epoch,
            0x300000,0x300030,0x400000,0x480000,0x490000,ticket.participants};
        assert(lanes_.Bind(scene));
        world_.x[1]=77;world_.y[1]=-88;
        // Independent fixture pose coordinates and heading, not pad intent.
        for(uint8_t id=1;id<=count;++id){
            world_.z[id]=100*id;world_.yaw[id]=900*id;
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
        assert(count_&&ticket==ticket_&&frame==6u+world_.frames&&world_.active==1);
        auto preview=[&]{
            return PreviewCommittedHostPadBatch(mission,ticket,lanes_,inbox,
                1,frame,true,true,now);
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
        // Read stored synthetic world rows AFTER all serial visits.
        // Missing fresh control does not remove a participant. These are
        // not original actor, combat or source-attestation values.
        const uint64_t scene=901+uint64_t(count_);
        const std::array<uint64_t,5> generations{0,11,22,33,44};
        std::array<HostWorldReadbackRow,4> rows{};
        for(uint8_t id=1;id<=count_;++id){
            rows[count_-id]={scene,generations[id],frame,
                {id,world_.x[id],world_.y[id],world_.z[id],world_.yaw[id],0}};
        }
        const auto readback=CaptureCommittedHostWorldReadback(mission,ticket,lanes_,
            scene,frame,43,updated,world_.active==1&&!world_.batch,
            generations,std::span<const HostWorldReadbackRow>(rows.data(),count_));
        assert(readback);
        const auto views=BuildHostReadbackPerspectives(*readback,world_.frames);
        assert(views&&views->originalFrame==frame&&views->wireTick==world_.frames);
        return {*batch,world_.x,world_.y,world_.updates,world_.connected,*views};
    }
};
} // namespace bo_story
