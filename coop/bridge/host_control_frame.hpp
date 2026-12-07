// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached host control values, NOT actor ownership or input injection.
#pragma once
#include "../room_network/room_original_trusted_input_contract.hpp"
#include <array>
#include <chrono>
#include <cstdint>
#include <thread>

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

// Reconcile a detached cache of currently fresh remote controls. A missing
// row clears the cache; it is NOT a synthetic input release, a sequence,
// a pad write or authority to control an actor. The entire current frame
// is returned even when a consumer misses one of the change hints.
struct HostControlTransitionFrame {
    bool available=false,replaceAll=false;
    uint64_t lifecycleGeneration=0;
    HostControlFrame current{};
    uint8_t changedMask=0,clearedMask=0;
};

inline bool SameHostControlCommand(const blackcoop::TrustedHumanCommand& a,
    const blackcoop::TrustedHumanCommand& b)noexcept{
    return a.peer==b.peer&&a.sequence==b.sequence&&a.sceneEpoch==b.sceneEpoch&&
        a.x==b.x&&a.y==b.y&&a.yaw==b.yaw&&a.flags==b.flags&&
        a.lookX==b.lookX&&a.lookY==b.lookY;
}

class HostControlFrameConsumer final {
    const std::thread::id owner_=std::this_thread::get_id();
    const blackcoop::OriginalHostHumanInbox* inbox_=nullptr;
    uint64_t generation_=0;
    HostControlFrame previous_{};
public:
    // Generation is an independently selected host-lifecycle identity,
    // which must change on a room/stage/roster rebind even when a numeric
    // epoch is reused. It is a cache identity, not an authenticated ticket.
    // Use the same monotonic clock as the native inbox, on its owner thread.
    bool Poll(const blackcoop::OriginalHostHumanInbox& inbox,
        uint64_t generation,uint32_t epoch,uint8_t participants,
        std::chrono::steady_clock::time_point now,
        HostControlTransitionFrame& out)noexcept{
        if(owner_!=std::this_thread::get_id())return false;
        HostControlTransitionFrame next{};
        if(!generation||!ReadHostControlFrame(inbox,epoch,participants,now,next.current)){
            // Hide and clear the whole cache, not a valid idle game frame.
            next.replaceAll=true;
            inbox_=nullptr;generation_=0;previous_={};
            out=next;return true;
        }
        next.available=true;next.lifecycleGeneration=generation;
        next.replaceAll=inbox_!=&inbox||generation_!=generation||
            previous_.epoch!=epoch||previous_.participants!=participants;
        if(next.replaceAll){
            next.changedMask=next.current.freshMask;
        }else{
            next.clearedMask=uint8_t(previous_.freshMask&~next.current.freshMask);
            for(uint8_t id=2;id<=4;++id){
                const auto bit=uint8_t(1u<<(id-1));
                if((next.current.freshMask&bit)&&
                   (!(previous_.freshMask&bit)||
                    !SameHostControlCommand(previous_.remote[id-2],next.current.remote[id-2])))
                    next.changedMask|=bit;
            }
        }
        // Replace means clear all old rows first; masks are hints only
        // within a single lifecycle. Never use previous_ as freshness evidence.
        inbox_=&inbox;generation_=generation;previous_=next.current;
        out=next;return true;
    }
};
} // namespace bo_bridge
