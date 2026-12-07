// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached guest battle display from existing signed source contracts.
// No actor identity, draw permission, engine mutation or network transport.
#pragma once
#include "../room_network/room_original_guest_canonical_source_barrier.hpp"
#include <array>
#include <cstdint>

namespace bo_story {
struct GuestTeamBattleView {
    blackcoop::OriginalGuestLaunchMatchKey launch{};
    uint32_t humanTick=0,npcTick=0;
    // Local first-person stays local. Only other humans are enumerated.
    std::array<blackcoop::OriginalHostAvatar,3> allies{};
    std::array<blackcoop::OriginalNpcValue,32> npcs{};
    uint8_t allyCount=0,npcCount=0;
};

// Caller independently supplies current signed launch and verified native
// scene. Keep the human and NPC ticks separate; a host slot is NOT an actor
// identity or faction proof. The result owns values only, not source age or
// a reusable permission to draw/apply. Failed reads leave output untouched.
template<class Clock>
bool PrepareGuestTeamBattleView(
    const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
    const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
    const blackcoop::OriginalGuestHostWorldInbox& players,
    const blackcoop::OriginalGuestHostNpcInbox& npcs,
    Clock&& clock,GuestTeamBattleView& out){
    using namespace blackcoop;
    const auto key=launch;
    if(!ValidOriginalGuestCanonicalScope(key))return false;
    const uint64_t started=clock();
    if(!barrier.MatchesForApplication(key,nativeScene,players,npcs,started))
        return false;
    const auto capturedPlayers=players;
    const auto capturedNpcs=npcs;
    GuestTeamBattleView next{};
    next.launch=key;
    next.humanTick=capturedPlayers.Tick();
    next.npcTick=capturedNpcs.Tick();
    for(uint8_t id=1;id<=4;++id){
        if(id==key.selfSlot||!(key.participants&(1u<<(id-1))))continue;
        if(next.allyCount>=next.allies.size()||
           !capturedPlayers.ReadRemote(id,started,next.allies[next.allyCount]))
            return false;
        ++next.allyCount;
    }
    // The full accepted NPC frame may legitimately contain no records.
    // Enumerate by original host slot, never by human ID or display index.
    for(uint8_t slot=0;slot<32;++slot){
        OriginalNpcValue value{};
        if(capturedNpcs.Read(slot,started,value))
            next.npcs[next.npcCount++]=value;
    }
    const uint64_t finished=clock();
    if(finished<started||!SameOriginalGuestCanonicalScope(key,launch)||
       !barrier.MatchesForApplication(key,nativeScene,players,npcs,finished)||
       !players.SameAcceptedFrame(capturedPlayers,finished)||
       !npcs.SameAcceptedFrame(capturedNpcs,finished))return false;
    out=next;return true;
}
} // namespace bo_story
