// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached scene display composition; NOT a HUD, actor or engine adapter.
#pragma once
#include "guest_team_battle_view.hpp"
#include "guest_team_progress_view.hpp"
#include <utility>

namespace bo_story {
struct GuestTeamSceneView {
    GuestTeamBattleView battle{};
    GuestTeamProgressView progress{};
};

// Compose both value views from the SAME accepted human/NPC pair.
// The objective snapshot and descriptor layout are independently selected,
// stable caller-owned inputs as required by the existing progress builder;
// no objective receive time, order, completion or network atomicity is
// inferred from the human/NPC ticks. All values remain display-only.
template<class Clock>
bool PrepareGuestTeamSceneView(
    const blackcoop::OriginalObjectiveStorySnapshot& selected,
    const blackcoop::OriginalObjectiveStoryScope& currentScope,
    std::span<const blackcoop::OriginalObjectiveDescriptorId> localIds,
    const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
    const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
    const blackcoop::OriginalGuestHostWorldInbox& players,
    const blackcoop::OriginalGuestHostNpcInbox& npcs,
    Clock&& clock,GuestTeamSceneView& out){
    using namespace blackcoop;
    const auto key=launch;
    const auto scope=currentScope;
    const uint64_t started=clock();
    if(!ValidOriginalGuestCanonicalScope(key)||
       !barrier.MatchesForApplication(key,nativeScene,players,npcs,started))
        return false;
    const auto capturedPlayers=players;
    const auto capturedNpcs=npcs;
    GuestTeamSceneView candidate{};
    // No external callback between these preparations. Each builder
    // keeps its existing checks; the outer fresh clock below accounts for
    // the entire combined preparation, not a renewed receipt budget.
    const auto sameStart=[started]()noexcept{return started;};
    if(!PrepareGuestTeamBattleView(key,nativeScene,barrier,players,npcs,
            sameStart,candidate.battle)||
       !PrepareGuestTeamProgressView(selected,scope,localIds,key,nativeScene,
            barrier,players,npcs,sameStart,candidate.progress))return false;
    const uint64_t finished=clock();
    if(finished<started||currentScope!=scope||
       !SameOriginalGuestCanonicalScope(key,launch)||
       !barrier.MatchesForApplication(key,nativeScene,players,npcs,finished)||
       !players.SameAcceptedFrame(capturedPlayers,finished)||
       !npcs.SameAcceptedFrame(capturedNpcs,finished)||
       candidate.battle.humanTick!=capturedPlayers.Tick()||
       candidate.progress.humanTick!=capturedPlayers.Tick()||
       candidate.battle.npcTick!=capturedNpcs.Tick()||
       candidate.progress.npcTick!=capturedNpcs.Tick())return false;
    std::swap(out,candidate);return true;
}
} // namespace bo_story
