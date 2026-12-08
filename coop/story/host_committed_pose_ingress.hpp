// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Staged host-side bridge from current post-update readback to a newly
// accepted host-other-human source and detached canonical pose gate input.
#pragma once
#include "host_readback_perspectives.hpp"
#include "../bridge/original_bot_puppet_pose_contract.hpp"
#include "../room_network/original_all_other_humans_contract.hpp"

namespace bo_story {
// The caller independently selects the current native frame, full committed
// room lifetime and verified actor readback. The existing host-other source
// does not carry the room session or nonce. Neither a cached readback nor
// matching numeric epochs can prove that lifetime. The publisher supplies
// its own tick; the reader supplies its original local start/end times.
// No native capture hook, transport, actor setup, READY or draw permission.
inline std::optional<bo_bridge::CanonicalHumanFrame> IngestCommittedHostPoseFrame(
    const HostMissionBarrier& mission,const MissionTicket& selected,
    const CommittedHostWorldReadback& readback,
    uint64_t verifiedNativeScene,uint32_t verifiedOriginalFrame,
    uint32_t verifiedRosterRevision,bool independentlyVerifiedLifetime,
    uint32_t wireTick,blackcoop::OriginalAllOtherHumansSource& source,
    uint64_t started,uint64_t completed)noexcept{
    using namespace blackcoop;
    if(!independentlyVerifiedLifetime||!mission.MatchesCommitted(selected)||
       readback.ticket!=selected||!verifiedNativeScene||!verifiedOriginalFrame||
       !verifiedRosterRevision||readback.nativeScene!=verifiedNativeScene||
       readback.originalFrame!=verifiedOriginalFrame||
       readback.rosterRevision!=verifiedRosterRevision)
        return std::nullopt;
    const auto views=BuildHostReadbackPerspectives(readback,wireTick);
    if(!views)return std::nullopt;
    const auto& words=views->hostOthers;
    // Exactly the same acceptance, monotonic tick and 350ms age checks
    // as the existing native reader. No new age budget is allocated.
    if(!source.IngestAfterRead(words.words.data(),words.count,started,completed)||
       source.Self()!=1)return std::nullopt;
    bo_bridge::CanonicalHumanFrame next{};
    next.sceneEpoch=selected.scene_epoch;next.tick=wireTick;
    next.self=1;next.rosterMask=selected.participants;next.receiptMs=started;
    // The host-other inbox deliberately omits P1. Fill only that local
    // row from the same independently qualified full post-update readback,
    // never from a guessed camera position, pad or second frame.
    const auto& local=readback.humans[1];
    next.humans[1]={local.id,local.x,local.y,local.z,local.yaw,local.flags};
    for(uint8_t id=2;id<=4;++id){
        const bool member=(selected.participants&(1u<<(id-1)))!=0;
        OriginalOtherHumanBody observed{};
        const bool visible=source.Read(id,completed,observed);
        if(visible!=member)return std::nullopt;
        if(!member)continue;
        const auto& expected=readback.humans[id];
        if(observed.self!=1||observed.peer!=id||observed.epoch!=selected.scene_epoch||
           observed.revision!=verifiedRosterRevision||observed.tick!=wireTick||
           observed.x!=expected.x||observed.y!=expected.y||observed.z!=expected.z||
           observed.yaw!=expected.yaw||observed.flags!=expected.flags)
            return std::nullopt;
        // Every remote row is read back from the accepted source itself.
        next.humans[id]={id,observed.x,observed.y,observed.z,observed.yaw,observed.flags};
    }
    return next;
}
} // namespace bo_story
