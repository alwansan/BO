// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached projections for the EXISTING native value inbox layouts.
// Neither this adapter nor its result sends a packet or authorizes rendering.
#pragma once
#include "committed_host_world_readback.hpp"
#include <limits>

namespace bo_story {
template<std::size_t N>struct HostReadbackWords {
    std::array<int32_t,N> words{};
    std::size_t count=0;
};
struct HostReadbackPerspectives {
    MissionTicket ticket{};
    uint32_t originalFrame=0,wireTick=0;
    HostReadbackWords<23> hostOthers{};
    // Index id-2 for each committed guest. Unused entries stay empty.
    std::array<HostReadbackWords<28>,3> guests{};
};
// The caller must select the immediate successful readback from the current
// independently verified original frame and ticket. This is a pure layout
// projection, not independent proof that a cached readback is still current.
// The publisher independently supplies its current signed wire tick; no
// sequencing, receive clock, age renewal, TLS or engine hook is performed.
inline std::optional<HostReadbackPerspectives> BuildHostReadbackPerspectives(
    const CommittedHostWorldReadback& selected,uint32_t wireTick)noexcept{
    constexpr auto maxWord=uint32_t(std::numeric_limits<int32_t>::max());
    const auto& ticket=selected.ticket;
    if(!ticket.session||!ticket.nonce||!selected.nativeScene||
       !selected.originalFrame||!ticket.scene_epoch||ticket.scene_epoch>maxWord||
       !selected.rosterRevision||selected.rosterRevision>maxWord||
       !wireTick||wireTick>maxWord||
       (ticket.participants!=3&&ticket.participants!=7&&ticket.participants!=15))
        return std::nullopt;
    uint8_t count=0;
    for(uint8_t id=1;id<=4;++id){
        const auto& row=selected.humans[id];
        if(!(ticket.participants&(1u<<(id-1)))){
            if(row!=blackcoop::OriginalHostAvatar{})return std::nullopt;
            continue;
        }
        if(row.id!=id||row.x< -20000000||row.x>20000000||
           row.y< -20000000||row.y>20000000||
           row.z< -20000000||row.z>20000000||
           row.yaw< -18000||row.yaw>18000||row.flags<0||row.flags>3)
            return std::nullopt;
        ++count;
    }
    HostReadbackPerspectives next{};
    next.ticket=ticket;next.originalFrame=selected.originalFrame;next.wireTick=wireTick;
    auto append=[](auto& frame,const blackcoop::OriginalHostAvatar& row){
        const int32_t words[]={row.id,row.x,row.y,row.z,row.yaw,row.flags};
        for(auto word:words)frame.words[frame.count++]=word;
    };
    // Local host consumer: [epoch, revision, tick, self, otherCount].
    auto& host=next.hostOthers;
    host.words[0]=int32_t(ticket.scene_epoch);host.words[1]=int32_t(selected.rosterRevision);
    host.words[2]=int32_t(wireTick);host.words[3]=1;host.words[4]=count-1;
    host.count=5;
    for(uint8_t id=2;id<=count;++id)append(host,selected.humans[id]);
    // Guest canonical inbox: [epoch, tick, self, totalCount]. Include
    // self in the source roster; the existing consumer hides its own body.
    for(uint8_t self=2;self<=count;++self){
        auto& guest=next.guests[self-2];
        guest.words[0]=int32_t(ticket.scene_epoch);guest.words[1]=int32_t(wireTick);
        guest.words[2]=self;guest.words[3]=count;guest.count=4;
        for(uint8_t id=1;id<=count;++id)append(guest,selected.humans[id]);
    }
    return next;
}
} // namespace bo_story
