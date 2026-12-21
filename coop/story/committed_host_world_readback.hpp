// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached post-update host world readback. No capture hook or publication.
#pragma once
#include "mission_barrier.hpp"
#include "../room_network/room_original_host_multi_actor_lanes.hpp"
#include "../room_network/room_original_host_setup_tick.hpp"
#include "../room_network/room_original_guest_host_world_contract.hpp"
#include <optional>
#include <span>

namespace bo_story {
struct HostWorldReadbackRow {
    uint64_t nativeScene=0,actorGeneration=0;
    uint32_t originalFrame=0;
    blackcoop::OriginalHostAvatar pose{};
};
struct CommittedHostWorldReadback {
    MissionTicket ticket{};
    uint64_t nativeScene=0;
    uint32_t originalFrame=0,rosterRevision=0;
    std::array<blackcoop::OriginalHostAvatar,5> humans{};
};
// Input rows must be independently observed AFTER the actual scheduler
// has returned Updated for this frame, with stable original actor lifetime
// and independently verified full host scene/roster scope. Caller attests
// those prerequisites and selects each current generation, including P1.
// The status alone and a lane proof cannot establish that native readback.
// No coordinates/flags inferred from a pad, no wire tick or receive stamp
// allocated, no transport publication or guest apply permission.
inline std::optional<CommittedHostWorldReadback> CaptureCommittedHostWorldReadback(
    const HostMissionBarrier& mission,const MissionTicket& selected,
    const blackcoop::OriginalHostHumanLanes& lanes,
    uint64_t nativeScene,uint32_t originalFrame,uint32_t rosterRevision,
    blackcoop::OriginalHumanUpdateStatus completedUpdate,
    bool scopeAndReadbackIndependentlyVerified,
    const std::array<uint64_t,5>& currentGenerations,
    std::span<const HostWorldReadbackRow> rows)noexcept{
    using namespace blackcoop;
    if(!nativeScene||!originalFrame||!rosterRevision||
       !scopeAndReadbackIndependentlyVerified||
       completedUpdate!=OriginalHumanUpdateStatus::Updated||
       !mission.MatchesCommitted(selected)||
       (selected.participants!=3&&selected.participants!=7&&selected.participants!=15)||
       !lanes.MatchesFrame(nativeScene,selected.scene_epoch,selected.participants,originalFrame)||
       rows.size()<2||rows.size()>4)return std::nullopt;
    CommittedHostWorldReadback next{};
    next.ticket=selected;next.nativeScene=nativeScene;
    next.originalFrame=originalFrame;next.rosterRevision=rosterRevision;
    uint8_t seen=0;
    for(const auto& row:rows){
        const auto& pose=row.pose;
        if(pose.id<1||pose.id>4||row.nativeScene!=nativeScene||
           row.originalFrame!=originalFrame||!row.actorGeneration||
           row.actorGeneration!=currentGenerations[pose.id]||
           pose.x< -20000000||pose.x>20000000||
           pose.y< -20000000||pose.y>20000000||
           pose.z< -20000000||pose.z>20000000||
           pose.yaw< -18000||pose.yaw>18000||pose.flags<0||pose.flags>3)
            return std::nullopt;
        const uint8_t bit=uint8_t(1u<<(pose.id-1));
        if((seen&bit)||!(selected.participants&bit)||
           (pose.id!=1&&!lanes.PadReady(pose.id,selected.scene_epoch)))return std::nullopt;
        seen|=bit;next.humans[pose.id]=pose;
    }
    if(seen!=selected.participants)return std::nullopt;
    return next;
}
} // namespace bo_story
