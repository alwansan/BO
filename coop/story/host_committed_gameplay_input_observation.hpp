// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached current host input/independent lane observation. No dispatch.
#pragma once
#include "host_committed_control.hpp"
#include "../room_network/room_original_host_multi_actor_lanes.hpp"

namespace bo_story {
struct HostCommittedGameplayInputObservation {
    MissionTicket ticket{};
    uint32_t originalFrame=0;
    bo_bridge::HostControlFrame commands{};
    uint64_t lifecycleGeneration=0;
};
// Caller independently verifies the FULL native scene/roster and input
// inbox scope against the currently authenticated committed ticket; neither
// the lane object nor the input inbox exposes that full identity. These
// attestations are not derived from the numeric epoch or from each other.
// Report detached values only when ALL participating native lanes have
// current frame evidence. A fresh command is not an actor update permit.
// A missing row remains absent, not a pad release or synthesized action.
inline std::optional<HostCommittedGameplayInputObservation>
ObserveCommittedHostGameplayInputs(const HostMissionBarrier& mission,
    const MissionTicket& selected,const blackcoop::OriginalHostHumanLanes& lanes,
    const blackcoop::OriginalHostHumanInbox& inbox,uint64_t lifecycleGeneration,
    uint32_t originalFrame,bool currentLaneScopeVerified,bool currentInputScopeVerified,
    std::chrono::steady_clock::time_point now)noexcept{
    if(!lifecycleGeneration||!originalFrame||!currentLaneScopeVerified||
        !currentInputScopeVerified||!mission.MatchesCommitted(selected)||
        !inbox.MatchesRoster(selected.scene_epoch,selected.participants)||
        !lanes.AllPadsReadyAtFrame(selected.scene_epoch,originalFrame))
        return std::nullopt;
    // All bound lanes are current above. Match membership in both
    // directions so an extra ready lane cannot cross a roster change.
    for(uint8_t id=2;id<=4;++id)
        if(bool(selected.participants&(1u<<(id-1)))!=lanes.PadReady(id,selected.scene_epoch))
            return std::nullopt;
    HostCommittedGameplayInputObservation next{};
    if(!bo_bridge::ReadHostControlFrame(inbox,selected.scene_epoch,
            selected.participants,now,next.commands))return std::nullopt;
    next.ticket=selected;next.originalFrame=originalFrame;
    next.lifecycleGeneration=lifecycleGeneration;
    return next;
}
} // namespace bo_story
