// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Staged, detached team objective display only. No engine calls, write
// permission, checkpoint load, actual HUD installation or network protocol.
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include "../room_network/room_original_objective_story_scope.hpp"
#include <utility>

namespace bo_story {
struct GuestTeamProgressView {
    blackcoop::PreparedOriginalObjectiveStory objectives{};
    blackcoop::OriginalGuestLaunchMatchKey launch{};
    uint32_t humanTick=0,npcTick=0;
};

// The full objective scope and descriptor IDs MUST be supplied by
// independent verified local/TLS sources. The native launch key does not
// contain session128; the existing objective preparation compares that
// field against the caller's independently selected full scope.
// This preview does not establish the objective snapshot's receive age
// or sequence (the detached record type has neither). The caller must
// select the current objective snapshot independently. Never use this
// value to authorize an original native mutation.
template<class Clock>
bool PrepareGuestTeamProgressView(
    const blackcoop::OriginalObjectiveStorySnapshot& selected,
    const blackcoop::OriginalObjectiveStoryScope& currentScope,
    std::span<const blackcoop::OriginalObjectiveDescriptorId> localIds,
    const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t scene,
    const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
    const blackcoop::OriginalGuestHostWorldInbox& players,
    const blackcoop::OriginalGuestHostNpcInbox& npcs,
    Clock&& clock,GuestTeamProgressView& out){
    using namespace blackcoop;
    const auto key=launch;
    const auto scope=currentScope;
    const uint64_t token=(uint64_t(key.tokenHi)<<32)|key.tokenLo;
    if(!ValidOriginalGuestCanonicalScope(key)||
       !ValidOriginalObjectiveStoryScope(scope)||
       uint64_t(scope.token)!=token||
       scope.rosterRevision!=key.rosterRevision||
       scope.mission!=key.level||scope.stage!=key.stage||
       uint32_t(scope.sceneEpoch)!=key.sceneEpoch||
       scope.participants!=key.participants)return false;
    const uint64_t started=clock();
    if(!barrier.MatchesForApplication(key,scene,players,npcs,started))return false;
    const auto capturedPlayers=players;
    const auto capturedNpcs=npcs;
    GuestTeamProgressView candidate{};
    if(!PrepareOriginalObjectiveStorySnapshot(selected,scope,localIds,candidate.objectives))
        return false;
    candidate.launch=key;
    candidate.humanTick=capturedPlayers.Tick();
    candidate.npcTick=capturedNpcs.Tick();
    const uint64_t finished=clock();
    // Retain the existing source budgets. Preparing detached records
    // cannot renew the canonical pair or borrow a newer accepted pair.
    if(finished<started||currentScope!=scope||
       !SameOriginalGuestCanonicalScope(key,launch)||
       !barrier.MatchesForApplication(key,scene,players,npcs,finished)||
       !players.SameAcceptedFrame(capturedPlayers,finished)||
       !npcs.SameAcceptedFrame(capturedNpcs,finished))return false;
    std::swap(out,candidate);return true;
}
// A detached consumer update, not a transport delta or a new validation
// policy. The caller supplies two independently prepared display views
// (previous visible view, current independently selected view). No
// objective sequence, freshness, completion or native write is inferred.
struct GuestTeamObjectiveRowUpdate {
    size_t row=0;
    blackcoop::OriginalObjectiveValue value{};
};
struct GuestTeamProgressUpdate {
    blackcoop::OriginalObjectiveStoryScope scope{};
    blackcoop::OriginalGuestLaunchMatchKey launch{};
    uint32_t humanTick=0,npcTick=0;
    bool replaceAll=false;
    std::vector<GuestTeamObjectiveRowUpdate> rows;
};

// Same scope and descriptor layout: update only changed counter/state
// values, in original row order. New scope, first frame or changed local
// layout: replace the complete display, including a valid empty layout.
// Every update owns its values; no alias to a mutable host/guest snapshot.
inline GuestTeamProgressUpdate BuildGuestTeamProgressUpdate(
    const GuestTeamProgressView* previous,const GuestTeamProgressView& current){
    using blackcoop::SameOriginalGuestCanonicalScope;
    GuestTeamProgressUpdate update{};
    update.scope=current.objectives.scope;
    update.launch=current.launch;
    update.humanTick=current.humanTick;
    update.npcTick=current.npcTick;
    const auto& values=current.objectives.values;
    bool same=previous&&previous->objectives.scope==current.objectives.scope&&
        SameOriginalGuestCanonicalScope(previous->launch,current.launch)&&
        previous->objectives.values.size()==values.size();
    if(same){
        for(size_t i=0;i<values.size();++i){
            if(previous->objectives.values[i].descriptorId!=values[i].descriptorId){
                same=false;break;
            }
        }
    }
    update.replaceAll=!same;
    for(size_t i=0;i<values.size();++i){
        if(!same||previous->objectives.values[i]!=values[i])
            update.rows.push_back({i,values[i]});
    }
    return update;
}
} // namespace bo_story
