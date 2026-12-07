// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached composition of staged host mission and control contracts.
// No original input injection, actor setup, engine or TLS integration.
#pragma once
#include "mission_barrier.hpp"
#include "../bridge/host_control_frame.hpp"
#include <optional>

namespace bo_story {
class HostCommittedControlConsumer final {
    const std::thread::id owner_=std::this_thread::get_id();
    const HostMissionBarrier* mission_=nullptr;
    MissionTicket ticket_{};
    std::optional<bo_bridge::HostControlFrameConsumer> controls_;
public:
    // The caller independently verifies the current native inbox scope
    // and selects its lifecycle generation. The staged 64-bit room
    // identity is NOT TLS session128; epoch and mask alone do not prove
    // the native private ticket. Never use the output for native writes.
    bool Poll(const HostMissionBarrier& mission,const MissionTicket& selected,
        const blackcoop::OriginalHostHumanInbox& inbox,uint64_t generation,
        std::chrono::steady_clock::time_point now,
        bo_bridge::HostControlTransitionFrame& out)noexcept{
        if(owner_!=std::this_thread::get_id())return false;
        if(!generation||!mission.MatchesCommitted(selected)){
            controls_.reset();mission_=nullptr;ticket_={};
            out={};out.replaceAll=true;return true;
        }
        // Retire the old cache on a different committed ticket/barrier,
        // including when a consumer skips the intervening loading polls.
        if(!controls_||mission_!=&mission||ticket_!=selected){
            controls_.emplace();mission_=&mission;ticket_=selected;
        }
        return controls_->Poll(inbox,generation,selected.scene_epoch,
            selected.participants,now,out);
    }
};
} // namespace bo_story
