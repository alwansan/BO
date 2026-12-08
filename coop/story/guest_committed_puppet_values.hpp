// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached current guest body values: no allocation, native writes or draw permit.
#pragma once
#include "mission_barrier.hpp"
#include "../bridge/original_bot_puppet_pose_contract.hpp"
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include <optional>

namespace bo_story {
// The caller independently binds the gate and local pool/generations to the
// full authenticated lifetime and verifies original scene loading and COMMIT.
// The staged room64 is not TLS session128. The gate's previously accepted
// receipt provenance is NOT inferred from a guest inbox or refreshed here.
// Compare the exact current human tick AND every other human pose with the
// canonical inbox, while retaining both existing freshness gates (including
// any shortened JNI receive budget). No interpolation across source lanes.
inline std::optional<bo_bridge::PuppetPoseBatch> ReadCommittedGuestPuppetValues(
    const GuestMissionBarrier& mission,const MissionTicket& selected,
    const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
    const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
    const blackcoop::OriginalGuestHostWorldInbox& players,
    const blackcoop::OriginalGuestHostNpcInbox& npcs,
    bo_bridge::OriginalPuppetCanonicalPoseGate& gate,
    const std::array<bo_bridge::OriginalBotSlotSource,bo_bridge::kOriginalBotPoolSlots>& pool,
    const std::array<uint64_t,5>& generations,bool originalSceneLoaded,
    bool authenticatedStoryCommitted,uint64_t now)noexcept{
    using namespace blackcoop;
    if(!originalSceneLoaded||!authenticatedStoryCommitted||
       !ValidOriginalGuestCanonicalScope(launch)||
       !mission.MatchesCommitted(selected,launch.selfSlot)||
       selected.nonce!=((uint64_t(launch.tokenHi)<<32)|launch.tokenLo)||
       selected.mission!=launch.level||selected.stage!=launch.stage||
       selected.scene_epoch!=launch.sceneEpoch||
       selected.participants!=launch.participants||
       !barrier.MatchesForApplication(launch,nativeScene,players,npcs,now))
        return std::nullopt;
    bo_bridge::PuppetPoseBatch batch{};
    if(!gate.ReadPinnedPose(launch.sceneEpoch,selected.nonce,launch.selfSlot,
           launch.participants,originalSceneLoaded,authenticatedStoryCommitted,
           pool,generations,now,batch)||
       batch.sourceTick!=players.Tick()||batch.originalDrawCalled||
       batch.originalEngineMemoryWritten||batch.count>batch.humans.size())
        return std::nullopt;
    uint8_t seen=0;
    for(uint8_t i=0;i<batch.count;++i){
        const auto& pose=batch.humans[i];
        if(pose.id<1||pose.id>4||pose.id==launch.selfSlot)return std::nullopt;
        const auto bit=uint8_t(1u<<(pose.id-1));
        OriginalHostAvatar expected{};
        if((seen&bit)||!(launch.participants&bit)||
           !players.ReadRemote(pose.id,now,expected)||
           pose.xCm!=expected.x||pose.yCm!=expected.y||pose.zCm!=expected.z||
           pose.yawCentiDeg!=expected.yaw||pose.flags!=expected.flags)
            return std::nullopt;
        seen=uint8_t(seen|bit);
    }
    if(seen!=uint8_t(launch.participants&~(1u<<(launch.selfSlot-1)))||
       !barrier.MatchesForApplication(launch,nativeScene,players,npcs,now))
        return std::nullopt;
    return batch;
}
} // namespace bo_story
