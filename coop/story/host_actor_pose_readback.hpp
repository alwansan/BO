// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Read-only detached pose observation using the existing original player
// feet and forward vector layout. No original engine IO provider installed.
#pragma once
#include "committed_host_world_readback.hpp"
#include "../room_network/room_original_eye_contract.hpp"
#include <bit>

namespace bo_story {
struct HostActorPoseBinding {
    uint64_t nativeScene=0,actorGeneration=0;
    uint32_t originalFrame=0,actor=0;
    uint8_t peer=0;
    int32_t flags=0; // independently observed current source flags
};
// Current must independently confirm this exact original kind-2 actor,
// ownership/generation, post-update frame, scene and source flags, and
// guarantee the readable spans remain live on the owner game thread.
// Numeric addresses or successful reads cannot establish that lifetime.
// Uses the pinned P1 layout only when the provider has independently proven
// it applies to this actor. No allocation, calls, mutation or source age.
template<class Memory,class Current,class RosterCurrent>
inline std::optional<HostWorldReadbackRow> ReadHostActorPoseRow(
    const HostActorPoseBinding& binding,const Memory& memory,
    Current&& current,RosterCurrent&& rosterCurrent)noexcept{
    using namespace blackcoop;
    const auto b=binding;
    if(!b.nativeScene||!b.actorGeneration||!b.originalFrame||
       b.peer<1||b.peer>4||b.actor<0x10000u||(b.actor&3u)||
       b.flags<0||b.flags>3||uint64_t(b.actor)+0xFcu>0x100000000ull)
        return std::nullopt;
    constexpr std::array<uint32_t,5> offsets{0xA0u,0xA4u,0xA8u,0xF0u,0xF8u};
    // A successful provider call can still revoke the frame's ownership.
    // Check the local roster without calling an external witness per word.
    const auto contains=[&](uint32_t address,uint32_t n)noexcept{
        return memory.Contains(address,n)&&rosterCurrent();
    };
    const auto word=[&](uint32_t address,uint32_t& value)noexcept{
        return memory.Read32(address,value)&&rosterCurrent();
    };
    auto read=[&](std::array<uint32_t,5>& raw)noexcept{
        if(!current(b)||!contains(b.actor,4u)||!contains(b.actor+0xC4u,4u)||
           !OriginalPlayerVectorReadable(b.actor,0xA0u,contains)||
           !OriginalPlayerVectorReadable(b.actor,0xF0u,contains))
            return false;
        uint32_t table=0,kind=0;
        if(!word(b.actor,table)||table!=0x28CFE0u||
           !word(b.actor+0xC4u,kind)||kind!=2u)return false;
        for(std::size_t i=0;i<raw.size();++i)
            if(!word(b.actor+offsets[i],raw[i]))return false;
        return current(b);
    };
    // A second bounded observation of the exact raw bits. No claim of
    // atomic memory or actor ownership is inferred from two equal reads.
    std::array<uint32_t,5> raw{},again{};
    if(!read(raw)||!read(again)||raw!=again)return std::nullopt;
    OriginalBodyFeetCm feet{};
    int32_t yaw=0;
    if(!QuantizeOriginalBodyFeet(std::bit_cast<float>(raw[0]),
        std::bit_cast<float>(raw[1]),std::bit_cast<float>(raw[2]),feet)||
       !QuantizeOriginalForwardYaw(std::bit_cast<float>(raw[3]),
        std::bit_cast<float>(raw[4]),yaw)||!current(b))
        return std::nullopt;
    return HostWorldReadbackRow{b.nativeScene,b.actorGeneration,b.originalFrame,
        {b.peer,feet.x,feet.y,feet.z,yaw,b.flags}};
}
} // namespace bo_story
