// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached scene display composition; NOT a HUD, actor or engine adapter.
#pragma once
#include "guest_team_battle_view.hpp"
#include "guest_team_progress_view.hpp"
#include <utility>
#include <optional>
#include <thread>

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
// Owner-thread detached display lifecycle. ReadVisible returning nullopt
// means hide BOTH display lanes; do not keep an earlier visible copy.
// This is not a renderer or an independent objective freshness authority.
class GuestTeamScenePresentation final {
    const std::thread::id owner_=std::this_thread::get_id();
    GuestTeamSceneView view_{};
    blackcoop::OriginalGuestHostWorldInbox capturedPlayers_{};
    blackcoop::OriginalGuestHostNpcInbox capturedNpcs_{};
    uint64_t nativeScene_=0,preparedAt_=0;
    bool visible_=false,refreshing_=false;
    bool owner()const noexcept{return owner_==std::this_thread::get_id();}
public:
    template<class Clock>
    bool Refresh(const blackcoop::OriginalObjectiveStorySnapshot& selected,
        const blackcoop::OriginalObjectiveStoryScope& scope,
        std::span<const blackcoop::OriginalObjectiveDescriptorId> ids,
        const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
        const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
        const blackcoop::OriginalGuestHostWorldInbox& players,
        const blackcoop::OriginalGuestHostNpcInbox& npcs,Clock&& clock){
        if(!owner()||refreshing_)return false;
        visible_=false;refreshing_=true;
        struct RefreshScope {bool& flag;~RefreshScope(){flag=false;}} guard{refreshing_};
        GuestTeamSceneView candidate{};
        uint64_t checkedAt=0;
        auto measured=[&]{checkedAt=clock();return checkedAt;};
        if(!PrepareGuestTeamSceneView(selected,scope,ids,launch,nativeScene,
                barrier,players,npcs,measured,candidate))return false;
        // No intervening callback after the combined builder's exact
        // final source check. Copies retain original receipt timestamps.
        capturedPlayers_=players;capturedNpcs_=npcs;
        nativeScene_=nativeScene;preparedAt_=checkedAt;
        std::swap(view_,candidate);visible_=true;return true;
    }
    std::optional<GuestTeamSceneView> ReadVisible(
        const blackcoop::OriginalObjectiveStoryScope& scope,
        const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
        const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
        const blackcoop::OriginalGuestHostWorldInbox& players,
        const blackcoop::OriginalGuestHostNpcInbox& npcs,uint64_t now){
        using namespace blackcoop;
        if(!owner()||!visible_||refreshing_)return std::nullopt;
        if(now<preparedAt_||nativeScene!=nativeScene_||
           scope!=view_.progress.objectives.scope||
           !SameOriginalGuestCanonicalScope(launch,view_.battle.launch)||
           !barrier.MatchesForApplication(launch,nativeScene,players,npcs,now)||
           !players.SameAcceptedFrame(capturedPlayers_,now)||
           !npcs.SameAcceptedFrame(capturedNpcs_,now)){
            // An observed interruption latches hidden until a successful
            // new preparation. No previous frame can be revived by Read.
            visible_=false;return std::nullopt;
        }
        return view_; // detached copy, never an alias to live source storage
    }
};
// Detached objective row consumer for a single scene presentation on its
// owner thread. A hide is distinct from a visible, valid empty objective
// table. The caller applies the returned row patch to its display exactly
// once, in order; this consumer does not install or drive a native HUD.
enum class GuestObjectiveDisplayMode:uint8_t { Hidden, Replace, Patch };
struct GuestObjectiveDisplayChange {
    GuestObjectiveDisplayMode mode=GuestObjectiveDisplayMode::Hidden;
    GuestTeamProgressUpdate update{};
};
class GuestTeamObjectiveDisplayConsumer final {
    const std::thread::id owner_=std::this_thread::get_id();
    std::optional<GuestTeamProgressView> previous_;
    const GuestTeamScenePresentation* presentation_=nullptr;
public:
    bool Poll(GuestTeamScenePresentation& presentation,
        const blackcoop::OriginalObjectiveStoryScope& scope,
        const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
        const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
        const blackcoop::OriginalGuestHostWorldInbox& players,
        const blackcoop::OriginalGuestHostNpcInbox& npcs,uint64_t now,
        GuestObjectiveDisplayChange& out){
        if(owner_!=std::this_thread::get_id())return false;
        auto visible=presentation.ReadVisible(scope,launch,nativeScene,
            barrier,players,npcs,now);
        GuestObjectiveDisplayChange next{};
        if(!visible){
            previous_.reset();presentation_=nullptr;
            std::swap(out,next);return true;
        }
        // The cached baseline is only a display reconciliation aid. Never
        // use it as freshness evidence for the next visible objective view.
        const auto* baseline=previous_&&presentation_==&presentation?
            &*previous_:nullptr;
        next.update=BuildGuestTeamProgressUpdate(baseline,visible->progress);
        next.mode=next.update.replaceAll?GuestObjectiveDisplayMode::Replace:
            GuestObjectiveDisplayMode::Patch;
        previous_=std::move(visible->progress);presentation_=&presentation;
        std::swap(out,next);return true;
    }
    // A consumer can explicitly lose its local display (e.g. UI recreation).
    // The next successful Poll must then publish a complete replacement.
    bool ForgetDisplay()noexcept{
        if(owner_!=std::this_thread::get_id())return false;
        previous_.reset();presentation_=nullptr;return true;
    }
};
} // namespace bo_story
