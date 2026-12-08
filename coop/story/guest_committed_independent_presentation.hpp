// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Separate detached display lanes. Never grants engine/draw/application
// authority, or changes the existing all-or-nothing unified presentation.
#pragma once
#include "guest_team_battle_view.hpp"
#include "guest_team_progress_view.hpp"
#include "guest_committed_puppet_values.hpp"

namespace bo_story {
struct GuestCommittedIndependentPresentationState {
    std::optional<GuestTeamBattleView> battle;
    std::optional<GuestTeamProgressView> progress;
    std::optional<bo_bridge::PuppetPoseBatch> bodies;
};

// Owner-thread synchronous composition. The caller independently selects
// the exact current objective snapshot (or null), full scope, descriptors,
// local loaded scene and authenticated COMMIT. No objective freshness or
// completion is inferred from battle ticks. Do not retain an earlier
// objective output if this poll has no eligible current snapshot.
// A present progress with zero rows differs from an absent progress.
template<class Clock>
bool PrepareGuestCommittedIndependentPresentation(
    const GuestMissionBarrier& mission,const MissionTicket& selected,
    const blackcoop::OriginalObjectiveStorySnapshot* snapshot,
    const blackcoop::OriginalObjectiveStoryScope& scope,
    std::span<const blackcoop::OriginalObjectiveDescriptorId> ids,
    const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
    const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
    const blackcoop::OriginalGuestHostWorldInbox& players,
    const blackcoop::OriginalGuestHostNpcInbox& npcs,
    bo_bridge::OriginalPuppetCanonicalPoseGate& gate,
    const std::array<bo_bridge::OriginalBotSlotSource,bo_bridge::kOriginalBotPoolSlots>& pool,
    const std::array<uint64_t,5>& generations,bool loaded,bool committed,
    Clock&& clock,GuestCommittedIndependentPresentationState& out){
    using namespace blackcoop;
    out={};
    const auto ticket=selected;
    const auto key=launch;
    const auto selectedScope=scope;
    if(!loaded||!committed||!mission.MatchesCommitted(ticket,key.selfSlot))
        return true;
    // Capture and recheck the exact canonical pair around BOTH lanes.
    const auto capturedPlayers=players;
    const auto capturedNpcs=npcs;
    const uint64_t started=clock();
    GuestTeamBattleView battle{};
    if(!PrepareGuestTeamBattleView(key,nativeScene,barrier,players,npcs,clock,battle))
        return true;
    GuestCommittedIndependentPresentationState next{};
    if(snapshot){
        GuestTeamProgressView progress{};
        if(PrepareGuestTeamProgressView(*snapshot,selectedScope,ids,key,nativeScene,
                barrier,players,npcs,clock,progress))
            next.progress=std::move(progress);
    }
    const uint64_t now=clock();
    if(now<started||ticket!=selected||
       !SameOriginalGuestCanonicalScope(key,launch)||
       !mission.MatchesCommitted(ticket,key.selfSlot)||
       !barrier.MatchesForApplication(key,nativeScene,players,npcs,now)||
       !players.SameAcceptedFrame(capturedPlayers,now)||
       !npcs.SameAcceptedFrame(capturedNpcs,now)||
       battle.humanTick!=players.Tick()||battle.npcTick!=npcs.Tick())
        return true;
    if(next.progress&&(scope!=selectedScope||
       next.progress->humanTick!=battle.humanTick||
       next.progress->npcTick!=battle.npcTick))
        next.progress.reset();
    next.battle=battle;
    next.bodies=ReadCommittedGuestPuppetValues(mission,ticket,key,nativeScene,
        barrier,players,npcs,gate,pool,generations,loaded,committed,now);
    std::swap(out,next);return true;
}
} // namespace bo_story
