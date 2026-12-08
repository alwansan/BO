// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Value-only bridge from a newly accepted scoped guest source to the
// staged pose gate's complete canonical frame. No native/JNI installation.
#pragma once
#include "mission_barrier.hpp"
#include "../bridge/original_bot_puppet_pose_contract.hpp"
#include "../room_network/room_original_guest_host_world_contract.hpp"
#include <array>
#include <optional>
#include <span>

namespace bo_story {
// The owner-thread caller independently proves the current full signed
// session/launch and native lifetime, and supplies the ORIGINAL receiver
// time and remaining budget. The native scope itself lacks session128.
// This consumes one NEW scoped human sample through the existing inbox
// acceptance path. Missing JNI data and tombstones remain the responsibility
// of that existing path. No READY, quorum, draw, or application permission.
// A later consumer MUST still check current inbox age/scope and NPC quorum.
template<class Clock>
inline std::optional<bo_bridge::CanonicalHumanFrame> IngestCommittedGuestPoseFrame(
    const GuestMissionBarrier& mission,const MissionTicket& selected,
    const blackcoop::OriginalGuestLaunchMatchKey& launch,
    bool independentlyVerifiedLifetime,
    blackcoop::OriginalGuestHostWorldInbox& inbox,
    std::span<const int32_t> raw,uint64_t receipt,uint32_t remainingMs,
    Clock&& clock)noexcept{
    using namespace blackcoop;
    const auto ticket=selected;
    const auto scope=launch;
    if(!independentlyVerifiedLifetime||!ValidOriginalGuestCanonicalScope(scope)||
       !mission.MatchesCommitted(ticket,scope.selfSlot)||
       ticket.nonce!=((uint64_t(scope.tokenHi)<<32)|scope.tokenLo)||
       ticket.mission!=scope.level||ticket.stage!=scope.stage||
       ticket.scene_epoch!=scope.sceneEpoch||ticket.participants!=scope.participants)
        return std::nullopt;
    if(raw.size()<4||raw.size()>28){inbox.InvalidateValues();return std::nullopt;}
    // Own the exact source vector BEFORE the clock/acceptance step. The
    // self row comes only from this successfully accepted packet, not
    // local predicted movement or a second unrelated network read.
    std::array<int32_t,28> words{};
    for(std::size_t i=0;i<raw.size();++i)words[i]=raw[i];
    uint64_t checkedAt=0;
    const bool accepted=inbox.IngestScoped(scope,words.data(),raw.size(),receipt,
        remainingMs,[&]()noexcept{checkedAt=clock();return checkedAt;});
    if(!accepted||ticket!=selected||!mission.MatchesCommitted(ticket,scope.selfSlot)||
       !SameOriginalGuestCanonicalScope(scope,launch)||
       !inbox.MatchesSourceScope(scope)||inbox.PlayerMask(checkedAt)!=scope.participants||
       inbox.Tick()!=uint32_t(words[1]))return std::nullopt;
    bo_bridge::CanonicalHumanFrame next{};
    next.sceneEpoch=scope.sceneEpoch;next.tick=inbox.Tick();
    next.self=scope.selfSlot;next.rosterMask=scope.participants;
    next.receiptMs=receipt; // NOT the later verification clock
    // IngestScoped has already validated the exact complete ordered roster
    // and field ranges. Keep self only in the pose gate's input roster;
    // ReadRemote continues to exclude self and the gate never displays it.
    for(int32_t i=0;i<words[3];++i){
        const auto* p=words.data()+4+6*i;
        const auto id=uint8_t(p[0]);
        if(id!=scope.selfSlot){
            OriginalHostAvatar observed{};
            if(!inbox.ReadRemote(id,checkedAt,observed)||
               observed!=OriginalHostAvatar{id,p[1],p[2],p[3],p[4],p[5]})
                return std::nullopt;
        }
        next.humans[id]={id,p[1],p[2],p[3],p[4],p[5]};
    }
    return next;
}
} // namespace bo_story
