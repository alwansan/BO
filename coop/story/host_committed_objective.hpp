// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached host objective publication for the staged story barrier.
// No engine capture, network transmission, READY, or objective writes.
#pragma once
#include "mission_barrier.hpp"
#include "../room_network/room_original_objective_story_scope.hpp"
#include <optional>

namespace bo_story {
// The caller independently selects the current full TLS objective scope
// and stable original source values. The staged 64-bit room session is
// NOT TLS session128; their relationship must be independently verified.
// A successful result owns its records; it has no receive age or sequence
// and is not a permission to publish/apply a later native mutation.
inline std::optional<blackcoop::OriginalObjectiveStorySnapshot>
CaptureCommittedHostObjectives(const HostMissionBarrier& host,
    const MissionTicket& selected,
    const blackcoop::OriginalObjectiveStoryScope& scope,
    std::span<const blackcoop::OriginalObjectiveValue> values){
    using namespace blackcoop;
    if(!host.MatchesCommitted(selected)||!ValidOriginalObjectiveStoryScope(scope)||
       selected.nonce!=uint64_t(scope.token)||
       selected.mission!=uint32_t(scope.mission)||
       selected.stage!=uint32_t(scope.stage)||
       selected.scene_epoch!=uint32_t(scope.sceneEpoch)||
       selected.participants!=uint8_t(scope.participants))
        return std::nullopt;
    OriginalObjectiveStorySnapshot next{};
    if(!CaptureOriginalObjectiveStorySnapshot(scope,values,next))
        return std::nullopt;
    return next;
}
} // namespace bo_story
