// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached current guest presentation composition. No renderer or engine writes.
#pragma once
#include "guest_committed_display_loop.hpp"
#include "guest_scene_display_model.hpp"
#include "guest_committed_puppet_values.hpp"

namespace bo_story {
struct GuestCommittedPresentationState {
    GuestSceneModelState scene{};
    // Missing bodies are NOT an empty team. The valid scene/objective
    // values may still be presented independently of local appearance.
    std::optional<bo_bridge::PuppetPoseBatch> bodies;
};
class GuestCommittedPresentation final {
    const std::thread::id owner_=std::this_thread::get_id();
    GuestCommittedDisplayLoop display_;
    bool polling_=false;
public:
    // Caller selects the full authenticated lifetime, original scene,
    // objective snapshot and independently accepted appearance gate.
    // Pool/generations and all selected inputs must be stable on the
    // owner thread during this call. Clock is the existing receive clock.
    // Absolute outputs only: no retained body on failure, no patch hints,
    // no inferred objective age or native actor/draw permission.
    template<class Clock>
    bool Poll(const GuestMissionBarrier& mission,const MissionTicket& selected,
        const blackcoop::OriginalObjectiveStorySnapshot* snapshot,
        const blackcoop::OriginalObjectiveStoryScope& scope,
        std::span<const blackcoop::OriginalObjectiveDescriptorId> ids,
        const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
        const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
        const blackcoop::OriginalGuestHostWorldInbox& players,
        const blackcoop::OriginalGuestHostNpcInbox& npcs,
        bo_bridge::OriginalPuppetCanonicalPoseGate& gate,
        const std::array<bo_bridge::OriginalBotSlotSource,bo_bridge::kOriginalBotPoolSlots>& pool,
        const std::array<uint64_t,5>& generations,
        bool originalSceneLoaded,bool authenticatedStoryCommitted,
        Clock&& clock,GuestCommittedPresentationState& out){
        using namespace blackcoop;
        if(owner_!=std::this_thread::get_id()||polling_)return false;
        polling_=true;
        struct PollScope {bool& flag;~PollScope(){flag=false;}} guard{polling_};
        auto hide=[&]{out={};return true;};
        if(!originalSceneLoaded||!authenticatedStoryCommitted||
           !mission.MatchesCommitted(selected,launch.selfSlot))return hide();
        const auto ticket=selected;
        const auto key=launch;
        const auto expectedScope=scope;
        const auto capturedPlayers=players;
        const auto capturedNpcs=npcs;
        uint64_t preparedAt=0;
        auto measured=[&]{preparedAt=clock();return preparedAt;};
        try{
            GuestSceneDisplayFrame frame{};
            if(!display_.RefreshAndPoll(mission,ticket,snapshot,scope,ids,launch,
                   nativeScene,barrier,players,npcs,measured,frame)||!frame.battle.visible)
                return hide();
            GuestSceneDisplayModel model;
            if(!model.Install(frame))return hide();
            auto scene=model.ReadInstalled();
            if(!scene||!scene->visible)return hide();
            GuestCommittedPresentationState next{};
            next.scene=std::move(*scene);
            // Spend the same source budget through absolute installation.
            // A newer pair cannot lend its freshness to the prepared scene.
            const uint64_t now=clock();
            if(now<preparedAt||ticket!=selected||scope!=expectedScope||
               !SameOriginalGuestCanonicalScope(key,launch)||
               !mission.MatchesCommitted(ticket,key.selfSlot)||
               !barrier.MatchesForApplication(key,nativeScene,players,npcs,now)||
               !players.SameAcceptedFrame(capturedPlayers,now)||
               !npcs.SameAcceptedFrame(capturedNpcs,now)||
               next.scene.humanTick!=players.Tick()||
               next.scene.npcTick!=npcs.Tick())return hide();
            // No callback between the final source check and this read.
            // Keep the stricter current-pose gate, not an earlier body copy.
            next.bodies=ReadCommittedGuestPuppetValues(mission,ticket,key,nativeScene,
                barrier,players,npcs,gate,pool,generations,originalSceneLoaded,
                authenticatedStoryCommitted,now);
            std::swap(out,next);return true;
        }catch(...){
            out={};throw;
        }
    }
};
} // namespace bo_story
