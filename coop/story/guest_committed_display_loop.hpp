// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Staged guest display loop only. No engine, HUD, actor, input or TLS writes.
#pragma once
#include "guest_team_scene_view.hpp"
#include <optional>

namespace bo_story {
class GuestCommittedDisplayLoop final {
    const std::thread::id owner_=std::this_thread::get_id();
    std::optional<GuestTeamScenePresentation> presentation_;
    std::optional<GuestCommittedSceneDisplayConsumer> consumer_;
    const GuestMissionBarrier* mission_=nullptr;
    MissionTicket ticket_{};
    bool refreshing_=false;

    void Hide(GuestSceneDisplayFrame& out){
        // Recreating both objects clears every patch baseline, including
        // when the caller misses application of the hidden frame.
        consumer_.reset();presentation_.reset();
        mission_=nullptr;ticket_={};
        GuestSceneDisplayFrame empty{};std::swap(out,empty);
    }
public:
    // The caller supplies independently selected current scope, launch,
    // scene and objective snapshot. Null means unavailable; it is NOT
    // a valid empty objective layout. No objective age or order is
    // inferred from the world ticks. The clock is the existing local
    // receive clock, never a renewed budget or a remote timestamp.
    template<class Clock>
    bool RefreshAndPoll(const GuestMissionBarrier& mission,
        const MissionTicket& selected,
        const blackcoop::OriginalObjectiveStorySnapshot* snapshot,
        const blackcoop::OriginalObjectiveStoryScope& scope,
        std::span<const blackcoop::OriginalObjectiveDescriptorId> ids,
        const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
        const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
        const blackcoop::OriginalGuestHostWorldInbox& players,
        const blackcoop::OriginalGuestHostNpcInbox& npcs,Clock&& clock,
        GuestSceneDisplayFrame& out){
        if(owner_!=std::this_thread::get_id()||refreshing_)return false;
        refreshing_=true;
        struct RefreshScope {bool& flag;~RefreshScope(){flag=false;}} guard{refreshing_};
        const auto ticket=selected;
        if(!snapshot||!mission.MatchesCommitted(ticket,launch.selfSlot)){
            Hide(out);return true;
        }
        // Reset display identity on a new staged ticket even if the
        // intervening uncommitted interval was not polled.
        if(!presentation_||!consumer_||mission_!=&mission||ticket_!=ticket){
            consumer_.reset();presentation_.reset();
            presentation_.emplace();consumer_.emplace();
            mission_=&mission;ticket_=ticket;
        }
        uint64_t checkedAt=0;
        auto measured=[&]{checkedAt=clock();return checkedAt;};
        try{
            if(!presentation_->Refresh(*snapshot,scope,ids,launch,nativeScene,
                   barrier,players,npcs,measured)||
               ticket!=selected||!mission.MatchesCommitted(ticket,launch.selfSlot)){
                Hide(out);return true;
            }
            // Existing consumer rechecks the shared ticket fields and
            // exact prepared source pair at the final measured time.
            GuestSceneDisplayFrame next{};
            if(!consumer_->Poll(mission,ticket,*presentation_,scope,launch,nativeScene,
                    barrier,players,npcs,checkedAt,next)||!next.battle.visible){
                Hide(out);return true;
            }
            std::swap(out,next);return true;
        }catch(...){
            Hide(out);throw;
        }
    }
};
} // namespace bo_story
