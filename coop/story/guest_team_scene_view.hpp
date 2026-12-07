// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached scene display composition; NOT a HUD, actor or engine adapter.
#pragma once
#include "guest_team_battle_view.hpp"
#include "mission_barrier.hpp"
#include "guest_team_progress_view.hpp"
#include <utility>
#include <optional>
#include <thread>
#include <limits>

namespace bo_story {
struct GuestTeamSceneView {
    GuestTeamBattleView battle{};
    GuestTeamProgressView progress{};
    // Assigned only by a successful owner-thread presentation refresh.
    // Pure prepared views keep zero; this is not a source or actor token.
    uint64_t displayContinuity=0;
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
    uint64_t nativeScene_=0,preparedAt_=0,continuity_=0;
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
        const bool continuing=visible_&&nativeScene_==nativeScene&&
            scope==view_.progress.objectives.scope&&
            blackcoop::SameOriginalGuestCanonicalScope(launch,view_.battle.launch);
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
        // Advance only after a successful preparation of a new visible
        // lifetime. A failed refresh or observed hide leaves visible_ false.
        // Saturation conservatively forces a full replacement, never wrap.
        if(!continuing&&continuity_!=std::numeric_limits<uint64_t>::max())
            ++continuity_;
        candidate.displayContinuity=continuity_;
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
inline bool SameGuestDisplayContinuity(uint64_t previous,uint64_t current)noexcept{
    return previous==current&&current!=0&&current!=std::numeric_limits<uint64_t>::max();
}
enum class GuestObjectiveDisplayMode:uint8_t { Hidden, Replace, Patch };
struct GuestObjectiveDisplayChange {
    GuestObjectiveDisplayMode mode=GuestObjectiveDisplayMode::Hidden;
    GuestTeamProgressUpdate update{};
};
class GuestTeamObjectiveDisplayConsumer final {
    const std::thread::id owner_=std::this_thread::get_id();
    std::optional<GuestTeamProgressView> previous_;
    const GuestTeamScenePresentation* presentation_=nullptr;
    uint64_t continuity_=0;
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
            previous_.reset();presentation_=nullptr;continuity_=0;
            std::swap(out,next);return true;
        }
        // The cached baseline is only a display reconciliation aid. Never
        // use it as freshness evidence for the next visible objective view.
        const auto* baseline=previous_&&presentation_==&presentation&&
            SameGuestDisplayContinuity(continuity_,visible->displayContinuity)?
            &*previous_:nullptr;
        next.update=BuildGuestTeamProgressUpdate(baseline,visible->progress);
        next.mode=next.update.replaceAll?GuestObjectiveDisplayMode::Replace:
            GuestObjectiveDisplayMode::Patch;
        previous_=std::move(visible->progress);presentation_=&presentation;
        continuity_=visible->displayContinuity;
        std::swap(out,next);return true;
    }
    // A consumer can explicitly lose its local display (e.g. UI recreation).
    // The next successful Poll must then publish a complete replacement.
    bool ForgetDisplay()noexcept{
        if(owner_!=std::this_thread::get_id())return false;
        previous_.reset();presentation_=nullptr;continuity_=0;return true;
    }
};
// Full detached table for a presentation consumer. Change masks are
// optional reconciliation hints against its preceding successful Poll;
// the complete table is always available, even if a display skips a poll.
// A slot is only a key for a value row, not a native NPC lifetime or actor.
struct GuestBattleDisplayTable {
    bool visible=false,replaceAll=false;
    blackcoop::OriginalObjectiveStoryScope scope{};
    blackcoop::OriginalGuestLaunchMatchKey launch{};
    uint32_t humanTick=0,npcTick=0;
    uint8_t allyMask=0,allyChangedMask=0;
    uint32_t npcMask=0,npcChangedMask=0;
    std::array<blackcoop::OriginalHostAvatar,5> allies{};
    std::array<blackcoop::OriginalNpcValue,32> npcs{};
};
// Internal reconciliation of already prepared value views. Callers must
// obtain visible through the existing live presentation gate, not treat
// this pure table builder as authentication or native identity evidence.
inline bool BuildGuestBattleDisplayTable(const GuestBattleDisplayTable* previous,
    const GuestTeamSceneView& visible,GuestBattleDisplayTable& out)noexcept{
    GuestBattleDisplayTable next{};
    const auto& battle=visible.battle;
    const auto& launch=battle.launch;
    next.visible=true;next.scope=visible.progress.objectives.scope;
    next.launch=battle.launch;next.humanTick=battle.humanTick;
    next.npcTick=battle.npcTick;
    if(battle.allyCount>battle.allies.size()||battle.npcCount>battle.npcs.size())
        return false;
    for(uint8_t i=0;i<battle.allyCount;++i){
        const auto& value=battle.allies[i];
        if(value.id<1||value.id>4||value.id==launch.selfSlot)return false;
        const uint8_t bit=uint8_t(1u<<(value.id-1));
        if(next.allyMask&bit)return false;
        next.allyMask|=bit;next.allies[value.id]=value;
    }
    if(next.allyMask!=uint8_t(launch.participants&~(1u<<(launch.selfSlot-1))))
        return false;
    for(uint8_t i=0;i<battle.npcCount;++i){
        const auto& value=battle.npcs[i];
        if(value.slot>=32)return false;
        const uint32_t bit=uint32_t(1)<<value.slot;
        if(next.npcMask&bit)return false;
        next.npcMask|=bit;next.npcs[value.slot]=value;
    }
    next.replaceAll=!previous||!previous->visible||previous->scope!=next.scope||
        !blackcoop::SameOriginalGuestCanonicalScope(previous->launch,next.launch);
    if(next.replaceAll){
        next.allyChangedMask=next.allyMask;next.npcChangedMask=next.npcMask;
    }else{
        // Compare absolute row values, including disappearance into a
        // zero/default row. A new tick alone is not a row change.
        for(uint8_t id=1;id<=4;++id)
            if(next.allies[id]!=previous->allies[id])
                next.allyChangedMask|=uint8_t(1u<<(id-1));
        for(uint8_t slot=0;slot<32;++slot)
            if(next.npcs[slot]!=previous->npcs[slot])
                next.npcChangedMask|=uint32_t(1)<<slot;
    }
    out=next;return true;
}
class GuestTeamBattleDisplayConsumer final {
    const std::thread::id owner_=std::this_thread::get_id();
    GuestBattleDisplayTable previous_{};
    const GuestTeamScenePresentation* presentation_=nullptr;
    uint64_t nativeScene_=0,continuity_=0;
public:
    bool Poll(GuestTeamScenePresentation& presentation,
        const blackcoop::OriginalObjectiveStoryScope& scope,
        const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
        const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
        const blackcoop::OriginalGuestHostWorldInbox& players,
        const blackcoop::OriginalGuestHostNpcInbox& npcs,uint64_t now,
        GuestBattleDisplayTable& out){
        if(owner_!=std::this_thread::get_id())return false;
        const auto visible=presentation.ReadVisible(scope,launch,nativeScene,
            barrier,players,npcs,now);
        GuestBattleDisplayTable next{};
        if(!visible){
            previous_={};presentation_=nullptr;nativeScene_=0;continuity_=0;
            out=next;return true; // clear both tables, not an empty live NPC lane
        }
        const auto* baseline=presentation_==&presentation&&nativeScene_==nativeScene&&
            SameGuestDisplayContinuity(continuity_,visible->displayContinuity)?
            &previous_:nullptr;
        if(!BuildGuestBattleDisplayTable(baseline,*visible,next))return false;
        previous_=next;presentation_=&presentation;nativeScene_=nativeScene;
        continuity_=visible->displayContinuity;
        out=next;return true;
    }
    bool ForgetDisplay()noexcept{
        if(owner_!=std::this_thread::get_id())return false;
        previous_={};presentation_=nullptr;nativeScene_=0;continuity_=0;return true;
    }
};
// One read of the live presentation produces both absolute display
// tables and their independent change hints. Neither lane is published
// if construction fails. A skipped patch is recoverable from the full
// owned objective values, just as from the full battle table.
// Not a native HUD, actor binding, objective receive-age or write permit.
struct GuestSceneDisplayFrame {
    GuestBattleDisplayTable battle{};
    GuestObjectiveDisplayChange objectives{};
    std::vector<blackcoop::OriginalObjectiveValue> objectiveRows;
};
class GuestTeamSceneDisplayConsumer final {
    const std::thread::id owner_=std::this_thread::get_id();
    GuestBattleDisplayTable previousBattle_{};
    std::optional<GuestTeamProgressView> previousProgress_;
    const GuestTeamScenePresentation* presentation_=nullptr;
    uint64_t nativeScene_=0,continuity_=0;
public:
    bool Poll(GuestTeamScenePresentation& presentation,
        const blackcoop::OriginalObjectiveStoryScope& scope,
        const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
        const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
        const blackcoop::OriginalGuestHostWorldInbox& players,
        const blackcoop::OriginalGuestHostNpcInbox& npcs,uint64_t now,
        GuestSceneDisplayFrame& out){
        if(owner_!=std::this_thread::get_id())return false;
        auto visible=presentation.ReadVisible(scope,launch,nativeScene,
            barrier,players,npcs,now);
        GuestSceneDisplayFrame next{};
        if(!visible){
            ForgetDisplay();
            std::swap(out,next);return true;
        }
        const bool same=presentation_==&presentation&&nativeScene_==nativeScene&&
            SameGuestDisplayContinuity(continuity_,visible->displayContinuity);
        if(!BuildGuestBattleDisplayTable(same?&previousBattle_:nullptr,
                *visible,next.battle))return false;
        // A changed battle scope invalidates the objective baseline too.
        const auto* baseline=same&&!next.battle.replaceAll&&previousProgress_?
            &*previousProgress_:nullptr;
        next.objectives.update=BuildGuestTeamProgressUpdate(baseline,visible->progress);
        next.objectives.mode=next.objectives.update.replaceAll?
            GuestObjectiveDisplayMode::Replace:GuestObjectiveDisplayMode::Patch;
        next.objectiveRows=visible->progress.objectives.values;
        if(next.battle.scope!=next.objectives.update.scope||
           !blackcoop::SameOriginalGuestCanonicalScope(next.battle.launch,
                next.objectives.update.launch)||
           next.battle.humanTick!=next.objectives.update.humanTick||
           next.battle.npcTick!=next.objectives.update.npcTick)return false;
        // Allocate/copy the complete result before advancing either baseline.
        previousProgress_=std::move(visible->progress);
        previousBattle_=next.battle;
        presentation_=&presentation;nativeScene_=nativeScene;
        continuity_=visible->displayContinuity;
        std::swap(out,next);return true;
    }
    bool ForgetDisplay()noexcept{
        if(owner_!=std::this_thread::get_id())return false;
        previousBattle_={};previousProgress_.reset();
        presentation_=nullptr;nativeScene_=0;continuity_=0;return true;
    }
};
// Composition of the staged mission and detached display contracts only.
// The caller independently selects the current MissionTicket, full TLS
// objective scope and original launch/native scene. In particular the
// synthetic 64-bit MissionTicket::session is NOT the TLS session128;
// no session mapping or authentication is inferred from matching fields.
// Never authorize a native scene start, actor, input or objective write.
class GuestCommittedSceneDisplayConsumer final {
    const std::thread::id owner_=std::this_thread::get_id();
    GuestTeamSceneDisplayConsumer display_;
public:
    bool Poll(const GuestMissionBarrier& mission,const MissionTicket& selected,
        GuestTeamScenePresentation& presentation,
        const blackcoop::OriginalObjectiveStoryScope& scope,
        const blackcoop::OriginalGuestLaunchMatchKey& launch,uint64_t nativeScene,
        const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
        const blackcoop::OriginalGuestHostWorldInbox& players,
        const blackcoop::OriginalGuestHostNpcInbox& npcs,uint64_t now,
        GuestSceneDisplayFrame& out){
        if(owner_!=std::this_thread::get_id())return false;
        using namespace blackcoop;
        if(!mission.MatchesCommitted(selected,launch.selfSlot)||
           !ValidOriginalObjectiveStoryScope(scope)||
           !ValidOriginalGuestCanonicalScope(launch)||
           selected.nonce!=uint64_t(scope.token)||
           selected.mission!=uint32_t(scope.mission)||
           selected.stage!=uint32_t(scope.stage)||
           selected.scene_epoch!=uint32_t(scope.sceneEpoch)||
           selected.participants!=uint8_t(scope.participants)||
           selected.nonce!=((uint64_t(launch.tokenHi)<<32)|launch.tokenLo)||
           selected.mission!=launch.level||selected.stage!=launch.stage||
           selected.scene_epoch!=launch.sceneEpoch||
           selected.participants!=launch.participants||
           uint64_t(scope.rosterRevision)!=launch.rosterRevision){
            // An uncommitted mission hides both tables even if the old
            // canonical inbox pair and prepared view remain locally fresh.
            display_.ForgetDisplay();
            GuestSceneDisplayFrame empty{};std::swap(out,empty);return true;
        }
        return display_.Poll(presentation,scope,launch,nativeScene,barrier,
            players,npcs,now,out);
    }
};
} // namespace bo_story
