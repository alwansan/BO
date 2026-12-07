// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Staged guest pad capture composition only: no native input injection,
// sequence allocation, TLS transport, actor or engine integration.
#pragma once
#include "mission_barrier.hpp"
#include "../room_network/room_original_local_pad_tap.hpp"
#include <optional>

namespace bo_story {
class GuestCommittedPadReader final {
    const std::thread::id owner_=std::this_thread::get_id();
    const GuestMissionBarrier* mission_=nullptr;
    const blackcoop::OriginalLocalPadTap* tap_=nullptr;
    MissionTicket ticket_{};
    blackcoop::OriginalGuestScopedPadReportGate gate_;
    void Reset()noexcept{
        gate_.Reset();mission_=nullptr;tap_=nullptr;ticket_={};
    }
public:
    // The caller independently verifies the original local running scene
    // and full authenticated ticket. The staged room64 is not TLS session128.
    // A missing report is NOT a release or permission to allocate a sequence.
    // Preserve the original report's capture age and scope qualification.
    std::optional<blackcoop::OriginalLocalPadFrame> Read(
        const GuestMissionBarrier& mission,const MissionTicket& selected,
        const blackcoop::OriginalLocalPadTap& tap,bool originalSceneVerified,
        const blackcoop::OriginalGuestLaunchMatchKey& launch,
        uint32_t world,uint64_t nowMs)noexcept{
        if(owner_!=std::this_thread::get_id())return std::nullopt;
        using namespace blackcoop;
        if(!originalSceneVerified||!world||!nowMs||
           !ValidOriginalGuestCanonicalScope(launch)||
           !mission.MatchesCommitted(selected,launch.selfSlot)||
           selected.nonce!=((uint64_t(launch.tokenHi)<<32)|launch.tokenLo)||
           selected.mission!=launch.level||selected.stage!=launch.stage||
           selected.scene_epoch!=launch.sceneEpoch||
           selected.participants!=launch.participants){
            Reset();return std::nullopt;
        }
        if(mission_!=&mission||tap_!=&tap||ticket_!=selected){
            // The first observation of each newly committed lifetime
            // qualifies the source, even if loading polls were skipped.
            Reset();mission_=&mission;tap_=&tap;ticket_=selected;
        }
        auto report=gate_.Observe(tap,true,launch,world,nowMs);
        if(!report.connected)return std::nullopt;
        return report;
    }
};
} // namespace bo_story
