// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached per-human cosmetic clip selection from currently gated poses.
// No actual animation resource, renderer, engine ownership or movement.
#pragma once
#include "committed_body_display_consumer.hpp"
#include "../room_network/room_original_remote_human_motion_contract.hpp"

namespace bo_story {
struct CommittedBodyMotionDisplayState {
    BodyDisplayChange display{};
    // Indexed by human ID. 0 absent, 1 idle intent, 2 move intent.
    std::array<unsigned,5> desiredClip{};
};
class CommittedBodyMotionDisplay final {
    const std::thread::id owner_=std::this_thread::get_id();
    CommittedBodyDisplayConsumer display_;
    std::array<blackcoop::OriginalRemoteHumanMotionPlan,5> motion_{};
    uint32_t revision_=0;
public:
    // selected is the immediate result of the existing current host/guest
    // body read on its owner thread, never a cached earlier result. The
    // caller independently verifies the complete source scope and revision
    // and preserves its receive budget. The pinned batch's receipt is not
    // a sender clock. This helper neither accepts nor renews any source.
    bool Poll(const MissionTicket& ticket,uint8_t self,uint64_t localLifetime,
        uint32_t verifiedRosterRevision,
        const std::optional<bo_bridge::PuppetPoseBatch>& selected,
        CommittedBodyMotionDisplayState& out)noexcept{
        if(owner_!=std::this_thread::get_id())return false;
        CommittedBodyMotionDisplayState next{};
        const auto& source=verifiedRosterRevision?selected:std::nullopt;
        if(!display_.Poll(ticket,self,localLifetime,source,next.display))return false;
        const auto& current=next.display.current;
        const bool revisionChanged=revision_!=verifiedRosterRevision;
        for(uint8_t id=1;id<=4;++id){
            const uint8_t bit=uint8_t(1u<<(id-1));
            auto& motion=motion_[id];
            if(revisionChanged||next.display.replaceAll||
               ((next.display.retiredMask|next.display.addedMask)&bit)||
               !(current.visibleMask&bit))motion.Reset();
            if(!(current.visibleMask&bit))continue;
            const auto& pose=current.bodies[id];
            // Use the existing original feet X/Z policy, not Y height,
            // yaw, input flags or the time at which the UI polls again.
            // Stationary new ticks still count toward its idle hysteresis.
            motion.Observe(current.ticket.scene_epoch,verifiedRosterRevision,
                current.sourceTick,pose.xCm,pose.zCm,current.receiptMs);
            next.desiredClip[id]=motion.DesiredClip();
        }
        revision_=current.visibleMask?verifiedRosterRevision:0;
        out=next;return true;
    }
};
} // namespace bo_story
