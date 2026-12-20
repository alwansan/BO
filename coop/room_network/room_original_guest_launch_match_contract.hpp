// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Genuine original frontend launch + original stream-selected stage + stable
// ORIGINAL player/world may be correlated with the authenticated HOST PREPARE.
// Evidence only. No original engine writes, loader, scene READY or fake world.
#pragma once
#include "room_original_guest_prepared_story_contract.hpp"
#include <cstdint>
#include <cstddef>
#include <mutex>

namespace blackcoop {
struct OriginalGuestLaunchMatchKey {
    uint32_t originalEpisode=0,sceneEpoch=0,rosterRevision=0;
    uint32_t tokenHi=0,tokenLo=0;
    uint8_t level=0,stage=0,selfSlot=0,participants=0;
};
// Native-only canonical frame envelope. Java independently verifies the
// full TLS ticket (including room session); this matches every field that
// the existing original launch witness actually carries.
inline bool SameOriginalGuestCanonicalScope(const OriginalGuestLaunchMatchKey& a,
                                            const OriginalGuestLaunchMatchKey& b)noexcept{
    return a.originalEpisode==b.originalEpisode&&a.sceneEpoch==b.sceneEpoch&&
      a.rosterRevision==b.rosterRevision&&a.tokenHi==b.tokenHi&&a.tokenLo==b.tokenLo&&
      a.level==b.level&&a.stage==b.stage&&a.selfSlot==b.selfSlot&&
      a.participants==b.participants;
}
inline bool ValidOriginalGuestCanonicalScope(const OriginalGuestLaunchMatchKey& k)noexcept{
    return k.originalEpisode&&k.sceneEpoch&&k.rosterRevision&&
      (k.tokenHi||k.tokenLo)&&!(k.tokenHi&0x80000000u)&&
      k.level<=7&&k.stage<=15&&k.selfSlot>=2&&k.selfSlot<=4&&
      (k.participants==3||k.participants==7||k.participants==15)&&
      (k.participants&(1u<<(k.selfSlot-1)));
}
// Report each local control hint at most once per matched guest launch.
// No hint grants READY or changes the original controller.
class GuestControlTrace {
    OriginalGuestLaunchMatchKey key_{};
    uint32_t world_=0;
    uint8_t seen_=0;
public:
    template<class Current,class Read>
    uint8_t Sample(const OriginalGuestLaunchMatchKey& key,uint32_t world,
                   Current&& current,Read&& read) noexcept {
        if(!world||!ValidOriginalGuestCanonicalScope(key)||!current())return 0;
        const uint8_t hints=read();
        if(!hints||hints>31u||!current())return 0;
        if(world_!=world||!SameOriginalGuestCanonicalScope(key_,key)){
            key_=key;world_=world;seen_=0;
        }
        const auto fresh=static_cast<uint8_t>(hints&~seen_);
        seen_|=hints;
        return fresh;
    }
};
inline constexpr unsigned kOriginalCanonicalScopeWords=8u;
// [localEpisode,revision,tokenHi,tokenLo,level,stage,self,participants]
// followed by the existing raw human or NPC frame, beginning with epoch.
inline bool DecodeOriginalGuestCanonicalScope(const int32_t* data,size_t n,
                                              OriginalGuestLaunchMatchKey& key)noexcept{
    if(!data||n<=kOriginalCanonicalScopeWords||data[0]<=0||data[8]<=0||
       data[4]<0||data[4]>7||data[5]<0||data[5]>15||
       data[6]<2||data[6]>4||data[7]<3||data[7]>15)return false;
    OriginalGuestLaunchMatchKey next{};
    next.originalEpisode=static_cast<uint32_t>(data[0]);
    next.sceneEpoch=static_cast<uint32_t>(data[8]);
    next.rosterRevision=static_cast<uint32_t>(data[1]);
    next.tokenHi=static_cast<uint32_t>(data[2]);next.tokenLo=static_cast<uint32_t>(data[3]);
    next.level=static_cast<uint8_t>(data[4]);next.stage=static_cast<uint8_t>(data[5]);
    next.selfSlot=static_cast<uint8_t>(data[6]);next.participants=static_cast<uint8_t>(data[7]);
    if(!ValidOriginalGuestCanonicalScope(next))return false;
    key=next;return true;
}
class OriginalGuestLaunchMatchGate final {
    mutable std::mutex mutex_;
    OriginalGuestLaunchMatchKey evidence_{};
    uint32_t sourceEpisode_=0,world_=0;
    uint32_t samples_=0;
    bool hasSample_=false,matched_=false,signaled_=false;
    void resetLocked()noexcept {
        evidence_={};sourceEpisode_=world_=samples_=0;
        hasSample_=matched_=signaled_=false;
    }
public:
    void Reset()noexcept{
        std::lock_guard<std::mutex> guard(mutex_);resetLocked();
    }
    // The genuine frontend launch-attempt observer already retires the
    // previous resource episode. Retire its local correlation at that
    // boundary too, even if no PREPARE, streaming or player callback follows.
    // This does NOT attest that the original launch succeeded.
    void ObserveOriginalLaunchAttempt(uint32_t episode)noexcept{
        std::lock_guard<std::mutex> guard(mutex_);
        if(episode>sourceEpisode_){
            resetLocked();sourceEpisode_=episode;
        }
    }
    // A positively observed original unload consumes this local episode.
    // Do not let another streaming or stable-player sample rebind it.
    void RetireOriginalUnload(uint32_t episode)noexcept{
        std::lock_guard<std::mutex> guard(mutex_);
        if(!episode||episode<sourceEpisode_)return;
        resetLocked();sourceEpisode_=episode;hasSample_=true;
    }
    // Exact first original streaming entry of one original frontend
    // launch; NO fabricated launch from host network packets.
    // 78 = original selected stage MATCHES host plan,
    // 79 = original selected stage DISAGREES with host plan.
    int ObserveOriginalStreamingEntry(uint32_t episode,int chosenLevel,
                                      int chosenStage,
                                      const OriginalGuestPreparedStory* host)noexcept{
        std::lock_guard<std::mutex> guard(mutex_);
        if(episode>sourceEpisode_){
            // A new actual native launch MUST invalidate an older host
            // stage plan, even if no TLS PREPARE remains at this entry.
            resetLocked();sourceEpisode_=episode;
        }
        if(!episode||chosenLevel<0||chosenLevel>8||
           chosenStage<0||chosenStage>15||!host||
           host->sceneEpoch==0||host->revision==0||
           host->mission>7||host->stage>15||
           host->selfSlot<2||host->selfSlot>4||
           (host->participants!=3&&host->participants!=7&&
            host->participants!=15)||
           !(host->participants&(1u<<(host->selfSlot-1)))||
           (host->tokenHi==0&&host->tokenLo==0))
            return 0;
        if(sourceEpisode_>episode)return 0; // reject old native launch
        if(hasSample_)return 0; // first original entry is authoritative
        hasSample_=true;
        evidence_.originalEpisode=episode;
        evidence_.sceneEpoch=host->sceneEpoch;
        evidence_.rosterRevision=host->revision;
        evidence_.tokenHi=host->tokenHi;
        evidence_.tokenLo=host->tokenLo;
        evidence_.level=host->mission;
        evidence_.stage=host->stage;
        evidence_.selfSlot=host->selfSlot;
        evidence_.participants=host->participants;
        matched_=chosenLevel==host->mission&&chosenStage==host->stage;
        return matched_?78:79;
    }
    // The original core+stream stage sources must remain matched and the
    // real first-person character+world must remain STABLE for another
    // 30 consecutive 10Hz original game-thread source observations.
    // 81 = local original world stable on SAME authentic host stage.
    // Still NOT proof of a shared world or safe STORY_READY/COMMIT.
    int ObserveOriginalRunningWorld(uint32_t episode,uint32_t world,
                                    int coreLevel,int coreStage,
                                    bool originalSourcesMatched)noexcept{
        std::lock_guard<std::mutex> guard(mutex_);
        if(episode>sourceEpisode_){
            resetLocked();sourceEpisode_=episode;
            return 0;
        }
        if(!matched_||!sourceEpisode_||episode!=sourceEpisode_||
           !world||!originalSourcesMatched||
           coreLevel!=evidence_.level||coreStage!=evidence_.stage){
            samples_=0;world_=0;signaled_=false;return 0;
        }
        if(world_!=world){
            world_=world;samples_=0;signaled_=false;
        }
        if(samples_<30)++samples_;
        if(samples_>=30&&!signaled_){signaled_=true;return 81;}
        return 0;
    }
    bool ReadMatchedKey(OriginalGuestLaunchMatchKey& out,uint32_t expectedWorld=0)const noexcept{
        std::lock_guard<std::mutex> guard(mutex_);
        if(!matched_||!hasSample_||!signaled_||(expectedWorld&&world_!=expectedWorld))return false;
        out=evidence_;return true;
    }
};

/** Local final READY source only. Java still owns role and exact TLS ticket.
 * A guest witness that changed during JNI preparation cannot fall back
 * to a host-shaped attestation. No new readiness or actor authority. */
template<class NativeCurrent>
inline bool ConfirmOriginalRunningReadySource(const OriginalGuestLaunchMatchGate& launch,
    bool guestLaunch,const OriginalGuestLaunchMatchKey& expected,
    uint32_t episode,uint32_t world,int level,int stage,
    NativeCurrent&& nativeCurrent)noexcept {
    if(!episode||!world||level<0||level>7||stage<0||stage>15)return false;
    OriginalGuestLaunchMatchKey live{};
    if(guestLaunch){
        if(!ValidOriginalGuestCanonicalScope(expected)||
           expected.originalEpisode!=episode||expected.level!=level||expected.stage!=stage||
           !launch.ReadMatchedKey(live,world)||
           !SameOriginalGuestCanonicalScope(expected,live))return false;
    }else if(launch.ReadMatchedKey(live))return false;
    return nativeCurrent();
}
} // namespace blackcoop
