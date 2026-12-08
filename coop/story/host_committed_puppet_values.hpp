// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached HOST body values only. No allocation, engine mutation or drawing.
#pragma once
#include "mission_barrier.hpp"
#include "../bridge/original_bot_puppet_pose_contract.hpp"
#include "../room_network/original_all_other_humans_contract.hpp"
#include <optional>

namespace bo_story {
// The caller independently verifies the host's original loaded scene,
// authenticated committed ticket and the FULL source/gate lifetime.
// The existing all-other-human source has epoch/revision/tick, NOT the
// full room session/nonce; matching those fields cannot prove that binding.
// Preserve both existing receive clocks. Never infer one source's receipt
// from the other, recreate pins, or convert this value to a draw permit.
inline std::optional<bo_bridge::PuppetPoseBatch> ReadCommittedHostPuppetValues(
    const HostMissionBarrier& mission,const MissionTicket& selected,
    uint32_t verifiedRosterRevision,
    const blackcoop::OriginalAllOtherHumansSource& source,
    bo_bridge::OriginalPuppetCanonicalPoseGate& gate,
    const std::array<bo_bridge::OriginalBotSlotSource,bo_bridge::kOriginalBotPoolSlots>& pool,
    const std::array<uint64_t,5>& generations,bool originalSceneLoaded,
    bool authenticatedStoryCommitted,bool sourceLifetimeVerified,uint64_t now)noexcept{
    if(!originalSceneLoaded||!authenticatedStoryCommitted||!sourceLifetimeVerified||
       !verifiedRosterRevision||!mission.MatchesCommitted(selected)||source.Self()!=1)
        return std::nullopt;
    bo_bridge::PuppetPoseBatch batch{};
    if(!gate.ReadPinnedPose(selected.scene_epoch,selected.nonce,1,selected.participants,
           originalSceneLoaded,authenticatedStoryCommitted,pool,generations,now,batch)||
       batch.originalDrawCalled||batch.originalEngineMemoryWritten||
       batch.count>batch.humans.size())return std::nullopt;
    uint8_t seen=0;
    for(uint8_t i=0;i<batch.count;++i){
        const auto& pose=batch.humans[i];
        if(pose.id<2||pose.id>4)return std::nullopt;
        const uint8_t bit=uint8_t(1u<<(pose.id-1));
        blackcoop::OriginalOtherHumanBody expected{};
        if((seen&bit)||!(selected.participants&bit)||
           !source.Read(pose.id,now,expected)||
           expected.self!=1||expected.peer!=pose.id||
           expected.epoch!=selected.scene_epoch||expected.revision!=verifiedRosterRevision||
           expected.tick!=batch.sourceTick||
           expected.x!=pose.xCm||expected.y!=pose.yCm||expected.z!=pose.zCm||
           expected.yaw!=pose.yawCentiDeg||expected.flags!=pose.flags)
            return std::nullopt;
        seen=uint8_t(seen|bit);
    }
    if(seen!=uint8_t(selected.participants&~1u))return std::nullopt;
    // Do not ignore any additional current row in the independently selected
    // source. This is a read-only composition check, not network admission.
    for(uint8_t id=2;id<=4;++id){
        if(seen&(1u<<(id-1)))continue;
        blackcoop::OriginalOtherHumanBody extra{};
        if(source.Read(id,now,extra))return std::nullopt;
    }
    return batch;
}
} // namespace bo_story
