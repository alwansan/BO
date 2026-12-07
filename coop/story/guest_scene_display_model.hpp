// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Local detached display model. No engine renderer or source authority.
#pragma once
#include "guest_team_scene_view.hpp"

namespace bo_story {
// Own only the absolute rows of the latest selected display output.
// The caller must select the current successful owner-thread output;
// this class neither queues frames nor proves their freshness/order.
// Patch hints refer to a producer's previous Poll, not to a model that
// may have skipped that Poll. Always install the full absolute tables.
struct GuestSceneModelState {
    bool visible=false;
    blackcoop::OriginalObjectiveStoryScope scope{};
    blackcoop::OriginalGuestLaunchMatchKey launch{};
    uint32_t humanTick=0,npcTick=0;
    uint8_t allyMask=0;
    uint32_t npcMask=0;
    std::array<blackcoop::OriginalHostAvatar,5> allies{};
    std::array<blackcoop::OriginalNpcValue,32> npcs{};
    std::vector<blackcoop::OriginalObjectiveValue> objectives;
};
class GuestSceneDisplayModel final {
    const std::thread::id owner_=std::this_thread::get_id();
    GuestSceneModelState state_{};
public:
    bool Install(const GuestSceneDisplayFrame& selected){
        if(owner_!=std::this_thread::get_id())return false;
        GuestSceneModelState next{};
        const auto& battle=selected.battle;
        const auto& objectives=selected.objectives;
        if(battle.visible&&objectives.mode!=GuestObjectiveDisplayMode::Hidden){
            // Consistency of the two already prepared display lanes only.
            // No new wire acceptance or source checks replace upstream.
            if(battle.scope!=objectives.update.scope||
               !blackcoop::SameOriginalGuestCanonicalScope(battle.launch,
                   objectives.update.launch)||
               battle.humanTick!=objectives.update.humanTick||
               battle.npcTick!=objectives.update.npcTick)return false;
            next.visible=true;next.scope=battle.scope;next.launch=battle.launch;
            next.humanTick=battle.humanTick;next.npcTick=battle.npcTick;
            next.allyMask=battle.allyMask;next.npcMask=battle.npcMask;
            next.allies=battle.allies;next.npcs=battle.npcs;
            next.objectives=selected.objectiveRows;
        }else if(battle.visible||objectives.mode!=GuestObjectiveDisplayMode::Hidden){
            return false;
        }
        // One owned swap after construction, including the hidden/empty
        // state. No partial objective or NPC installation.
        std::swap(state_,next);return true;
    }
    // Detached copy of last installed UI values, not current live source
    // evidence. Caller must keep polling and install hidden outputs.
    std::optional<GuestSceneModelState> ReadInstalled()const{
        if(owner_!=std::this_thread::get_id())return std::nullopt;
        return state_;
    }
    bool Clear()noexcept{
        if(owner_!=std::this_thread::get_id())return false;
        state_={};return true;
    }
};
} // namespace bo_story
