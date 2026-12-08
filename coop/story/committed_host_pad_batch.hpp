// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Single-clock detached native pad value preview. No input::Poll override.
#pragma once
#include "host_committed_gameplay_input_observation.hpp"
#include "../room_network/room_original_host_remote_pad_plan.hpp"

namespace bo_story {
struct CommittedHostPadBatch {
    MissionTicket ticket{};
    uint32_t originalFrame=0;
    uint64_t lifecycleGeneration=0;
    // Masks use player IDs (bit id-1). Array index 0..2 = native port 1..3.
    // Reserved without fresh input is distinct from connected neutral.
    uint8_t reservedPeerMask=0,freshPeerMask=0;
    std::array<blackcoop::OriginalHostRemotePadValue,3> ports{};
};
// Read all remote values once at the SAME caller-owned receive clock
// through the existing observation gates. No retained observation,
// additional input reads, altered age policy, or synthetic release events.
// Caller must independently prove the two complete current scope bindings.
// These detached values never authorize a live pad/actor/engine write.
inline std::optional<CommittedHostPadBatch> PreviewCommittedHostPadBatch(
    const HostMissionBarrier& mission,const MissionTicket& selected,
    const blackcoop::OriginalHostHumanLanes& lanes,
    const blackcoop::OriginalHostHumanInbox& inbox,uint64_t lifecycleGeneration,
    uint32_t originalFrame,bool currentLaneScopeVerified,bool currentInputScopeVerified,
    std::chrono::steady_clock::time_point now)noexcept{
    using namespace blackcoop;
    const auto observation=ObserveCommittedHostGameplayInputs(mission,selected,lanes,inbox,
        lifecycleGeneration,originalFrame,currentLaneScopeVerified,currentInputScopeVerified,now);
    if(!observation)return std::nullopt;
    const auto& commands=observation->commands;
    CommittedHostPadBatch next{};
    next.ticket=observation->ticket;next.originalFrame=observation->originalFrame;
    next.lifecycleGeneration=observation->lifecycleGeneration;
    next.reservedPeerMask=uint8_t(commands.participants&~1u);
    next.freshPeerMask=commands.freshMask;
    if(next.freshPeerMask&~next.reservedPeerMask)return std::nullopt;
    for(uint8_t peer=2;peer<=4;++peer){
        const uint8_t bit=uint8_t(1u<<(peer-1));
        if(!(next.freshPeerMask&bit))continue;
        const auto& source=commands.remote[peer-2];
        if(source.peer!=peer||source.sceneEpoch!=selected.scene_epoch||!source.sequence||
           source.x< -1000||source.x>1000||source.y< -1000||source.y>1000||
           source.yaw< -18000||source.yaw>18000||source.flags>3)return std::nullopt;
        // Same source-backed mapping as OriginalHostRemotePadPlan. Use
        // the shared axis inverse and leave yaw as metadata only.
        auto& pad=next.ports[peer-2];
        pad.port=uint8_t(peer-1);pad.connected=true;
        pad.lx=ExpandOriginalPadAxis(source.x);pad.ly=ExpandOriginalPadAxis(source.y);
        pad.rx=source.lookX;pad.ry=source.lookY;
        pad.analog[0]=source.flags&2u?255u:0u;
        pad.analog[7]=source.flags&1u?255u:0u;
        pad.yawCentiDegrees=source.yaw;pad.epoch=source.sceneEpoch;pad.sequence=source.sequence;
    }
    return next;
}
} // namespace bo_story
