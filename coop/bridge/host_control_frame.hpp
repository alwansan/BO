// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached host control values, NOT actor ownership or input injection.
#pragma once
#include "../room_network/room_original_trusted_input_contract.hpp"
#include <array>
#include <chrono>
#include <cstdint>

namespace bo_bridge {
struct HostControlFrame {
    uint32_t epoch=0;
    uint8_t participants=0,freshMask=0;
    // Index 0..2 corresponds to remote player 2..4, never the host.
    // An unavailable or unreserved row remains zero, not a release event.
    std::array<blackcoop::TrustedHumanCommand,3> remote{};
};

// Same-clock read of each independently fresh input. The participant mask
// and epoch must be independently selected by the current host lifecycle;
// this helper cannot prove the private scoped ticket of the native inbox.
// Use only immediately on its owner thread; retained frames do not renew
// freshness and cannot authorize a real actor, port or engine write.
inline bool ReadHostControlFrame(
    const blackcoop::OriginalHostHumanInbox& inbox,uint32_t epoch,
    uint8_t participants,std::chrono::steady_clock::time_point now,
    HostControlFrame& out)noexcept{
    out={};
    if(!epoch||inbox.Epoch()!=epoch||
       (participants!=3&&participants!=7&&participants!=15))return false;
    HostControlFrame next{};
    next.epoch=epoch;next.participants=participants;
    for(uint8_t id=2;id<=4;++id){
        const auto bit=uint8_t(1u<<(id-1));
        if(!(participants&bit))continue;
        blackcoop::TrustedHumanCommand value{};
        if(!inbox.Fresh(id,value,now))continue;
        if(value.peer!=id||value.sceneEpoch!=epoch||!value.sequence)return false;
        next.remote[id-2]=value;next.freshMask|=bit;
    }
    out=next;return true;
}
} // namespace bo_bridge
