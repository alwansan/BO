// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached appearance row reconciliation, NOT actor lifetime or draw authority.
#pragma once
#include "mission_barrier.hpp"
#include "../bridge/original_bot_puppet_pose_contract.hpp"
#include <optional>

namespace bo_story {
struct BodyDisplayState {
    MissionTicket ticket{};
    uint64_t localLifetime=0; // independently selected local appearance lifetime
    uint32_t sourceTick=0;
    uint64_t receiptMs=0;
    uint8_t self=0,visibleMask=0;
    std::array<bo_bridge::PuppetPoseValue,5> bodies{};
};
struct BodyDisplayChange {
    BodyDisplayState current{};
    // Hints against the immediately preceding Poll, not the consumer's
    // last installed frame. Retire before adding; masks may overlap.
    uint8_t retiredMask=0,addedMask=0,movedMask=0;
    bool replaceAll=true;
};
inline bool SameBodyDisplayAssignment(const bo_bridge::PuppetPoseValue& a,
    const bo_bridge::PuppetPoseValue& b)noexcept{
    return a.id==b.id&&a.sceneEpoch==b.sceneEpoch&&a.humanGeneration==b.humanGeneration&&
        a.blankSlot==b.blankSlot&&a.lookSlot==b.lookSlot&&a.opaqueModel==b.opaqueModel;
}
inline bool SameBodyDisplayPose(const bo_bridge::PuppetPoseValue& a,
    const bo_bridge::PuppetPoseValue& b)noexcept{
    return a.xCm==b.xCm&&a.yCm==b.yCm&&a.zCm==b.zCm&&
        a.yawCentiDeg==b.yawCentiDeg&&a.flags==b.flags;
}
class CommittedBodyDisplayConsumer final {
    const std::thread::id owner_=std::this_thread::get_id();
    BodyDisplayState previous_{};
public:
    // selected must be the immediately current successful owner-thread
    // ReadCommittedHostPuppetValues / ReadCommittedGuestPuppetValues
    // output (or current presentation bodies), not a cached earlier read.
    // Nullopt means hide. localLifetime is independently selected and
    // changes on a local appearance rebind, even if numeric slot IDs recur.
    // This reconciles VALUES ONLY, never accepts a source, refreshes age,
    // allocates a slot, establishes an actor identity or calls a renderer.
    bool Poll(const MissionTicket& ticket,uint8_t self,uint64_t localLifetime,
        const std::optional<bo_bridge::PuppetPoseBatch>& selected,
        BodyDisplayChange& out)noexcept{
        if(owner_!=std::this_thread::get_id())return false;
        auto hide=[&]{
            BodyDisplayChange next{};next.retiredMask=previous_.visibleMask;
            previous_={};out=next;return true;
        };
        if(!selected||!ticket.session||!ticket.nonce||!ticket.scene_epoch||
           !localLifetime||self<1||self>4||
           (ticket.participants!=3&&ticket.participants!=7&&ticket.participants!=15)||
           !(ticket.participants&(1u<<(self-1))))return hide();
        const auto& batch=*selected;
        if(batch.story!=ticket.nonce||batch.sceneEpoch!=ticket.scene_epoch||
           batch.self!=self||batch.rosterMask!=ticket.participants||
           !batch.sourceTick||!batch.receiptMs||batch.count>batch.humans.size()||
           batch.originalDrawCalled||batch.originalEngineMemoryWritten)return hide();
        BodyDisplayChange next{};
        auto& current=next.current;
        current.ticket=ticket;current.localLifetime=localLifetime;current.self=self;
        current.sourceTick=batch.sourceTick;current.receiptMs=batch.receiptMs;
        for(uint8_t i=0;i<batch.count;++i){
            const auto& row=batch.humans[i];
            if(row.id<1||row.id>4||row.id==self||
               row.sceneEpoch!=ticket.scene_epoch||!row.humanGeneration||!row.opaqueModel)
                return hide();
            const uint8_t bit=uint8_t(1u<<(row.id-1));
            if((current.visibleMask&bit)||!(ticket.participants&bit))return hide();
            current.visibleMask|=bit;current.bodies[row.id]=row;
        }
        if(current.visibleMask!=uint8_t(ticket.participants&~(1u<<(self-1))))return hide();
        next.replaceAll=!previous_.visibleMask||previous_.ticket!=ticket||
            previous_.self!=self||previous_.localLifetime!=localLifetime;
        for(uint8_t id=1;id<=4;++id){
            const uint8_t bit=uint8_t(1u<<(id-1));
            const bool was=(previous_.visibleMask&bit)!=0,has=(current.visibleMask&bit)!=0;
            const bool retain=!next.replaceAll&&was&&has&&
                SameBodyDisplayAssignment(previous_.bodies[id],current.bodies[id]);
            if(was&&!retain)next.retiredMask|=bit;
            if(has&&!retain)next.addedMask|=bit;
            if(retain&&!SameBodyDisplayPose(previous_.bodies[id],current.bodies[id]))
                next.movedMask|=bit;
        }
        // Consumers may skip any hint: all absolute current values remain
        // available. No pointer into the selected pose batch is retained.
        previous_=current;out=next;return true;
    }
};
} // namespace bo_story
