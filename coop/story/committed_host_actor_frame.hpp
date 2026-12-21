// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Complete detached original-layout host pose observation, staged only.
#pragma once
#include "host_actor_pose_readback.hpp"

namespace bo_story {
// FrameCurrent and ActorCurrent independently attest the current signed
// room lifetime, original owner thread, post-update boundary, and the
// layout/lifetime of every bound actor. MemoryFor selects a bounded reader
// for that actor, not an arbitrary address provider. No native IO is
// implemented here; even matching complete observations are NOT atomic
// engine memory or ownership proof. No retry, publication, or mutation.
template<class MemoryFor,class FrameCurrent,class ActorCurrent>
inline std::optional<CommittedHostWorldReadback> ReadCommittedHostActorFrame(
    const HostMissionBarrier& mission,const MissionTicket& selected,
    const blackcoop::OriginalHostHumanLanes& lanes,
    uint64_t nativeScene,uint32_t frame,uint32_t revision,
    blackcoop::OriginalHumanUpdateStatus updated,
    const std::array<uint64_t,5>& generations,
    std::span<const HostActorPoseBinding> bindings,
    MemoryFor&& memoryFor,FrameCurrent&& frameCurrent,
    ActorCurrent&& actorCurrent)noexcept{
    using namespace blackcoop;
    const auto ticket=selected;
    const auto expectedGenerations=generations;
    const auto identityCurrent=[&]()noexcept{
        return ticket==selected&&generations==expectedGenerations&&
            mission.MatchesCommitted(ticket)&&
            lanes.MatchesFrame(nativeScene,ticket.scene_epoch,ticket.participants,frame);
    };
    const auto scopeCurrent=[&]()noexcept{
        return identityCurrent()&&frameCurrent(ticket,nativeScene,frame,revision)&&identityCurrent();
    };
    if(!nativeScene||!frame||!revision||updated!=OriginalHumanUpdateStatus::Updated||
       (ticket.participants!=3&&ticket.participants!=7&&ticket.participants!=15)||
       bindings.size()<2||bindings.size()>4||!identityCurrent())
        return std::nullopt;
    // Copy the exact frame's bindings before sampling. Keep the caller's
    // order for pass one, reverse it for pass two. Distinct full actor
    // spans (0x900, the existing owned player storage size) are mandatory.
    std::array<HostActorPoseBinding,4> pinned{};
    uint8_t seen=0;
    for(std::size_t i=0;i<bindings.size();++i){
        const auto b=bindings[i];
        if(b.peer<1||b.peer>4||b.nativeScene!=nativeScene||b.originalFrame!=frame||
           !b.actorGeneration||b.actorGeneration!=expectedGenerations[b.peer]||
           b.actor<0x10000u||(b.actor&3u)||uint64_t(b.actor)+0x900u>0x100000000ull)
            return std::nullopt;
        const uint8_t bit=uint8_t(1u<<(b.peer-1));
        if((seen&bit)||!(ticket.participants&bit))return std::nullopt;
        for(std::size_t j=0;j<i;++j)
            if(uint64_t(b.actor)<uint64_t(pinned[j].actor)+0x900u&&
               uint64_t(pinned[j].actor)<uint64_t(b.actor)+0x900u)
                return std::nullopt;
        pinned[i]=b;seen|=bit;
    }
    // Pin all caller-owned rows before invoking any external provider.
    if(seen!=ticket.participants||!scopeCurrent())return std::nullopt;
    // A callback may replace a lane after the first read. Check every
    // binding before touching memory and again after the final callback.
    const auto actorsCurrent=[&]()noexcept{
        if(!identityCurrent())return false;
        for(std::size_t i=0;i<bindings.size();++i){
            const auto& b=pinned[i];
            if(!lanes.MatchesActorAtFrame(nativeScene,ticket.scene_epoch,
                    ticket.participants,frame,b.peer,b.actor))return false;
        }
        return true;
    };
    const auto currentActor=[&](const HostActorPoseBinding& b)noexcept{
        // Either the reader factory or the actor witness can retire a
        // generation. Do not consult the next provider after revocation.
        return actorsCurrent()&&actorCurrent(b)&&actorsCurrent();
    };
    std::array<HostWorldReadbackRow,4> rows{};
    for(std::size_t i=0;i<bindings.size();++i){
        const auto& b=pinned[i];
        if(!actorsCurrent())return std::nullopt;
        const auto row=ReadHostActorPoseRow(b,memoryFor(b),currentActor,actorsCurrent);
        if(!row)return std::nullopt;
        rows[i]=*row;
    }
    if(!scopeCurrent())return std::nullopt;
    // Confirm the whole roster, not just two adjacent reads of each actor.
    // Compare the published quantized values and exact frame/generation.
    for(std::size_t i=bindings.size();i>0;--i){
        const auto& b=pinned[i-1];
        if(!actorsCurrent())return std::nullopt;
        const auto row=ReadHostActorPoseRow(b,memoryFor(b),currentActor,actorsCurrent);
        const auto& first=rows[i-1];
        if(!row||row->nativeScene!=first.nativeScene||
           row->originalFrame!=first.originalFrame||
           row->actorGeneration!=first.actorGeneration||row->pose!=first.pose)
            return std::nullopt;
    }
    if(!scopeCurrent())return std::nullopt;
    const auto captured=CaptureCommittedHostWorldReadback(mission,ticket,lanes,
        nativeScene,frame,revision,updated,true,expectedGenerations,
        std::span<const HostWorldReadbackRow>(rows.data(),bindings.size()));
    if(!captured||!scopeCurrent()||!actorsCurrent())return std::nullopt;
    return captured;
}
} // namespace bo_story
