// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Original Xbox kernel NtCreateFile/NtOpenFile **successful resource-open**
// classifier. No original resource data/paths exported; NO scene-load proof.
#pragma once
#include <chrono>
#include <mutex>
#include <cstdint>
#include <string>
#include <string_view>

namespace blackcoop {
struct OriginalStageResource {
    int folder=-1;
    int resource=-1; // 0 = LevelDat.bin, 1 = Unit_01.bin
};
struct OriginalStageResourcePair {
    uint64_t generation=0;
    bool fresh=false;
};
// Fixed numeric diagnostics only. Routes: 1 disc, 2 create, 3 open,
// 4 frontend launch, 5 streaming entry. Classification: 0 other/lifecycle,
// 1 exact, 2 relative candidate basename, 3 other candidate basename.
// Only for reason 6: 4 late level, 5 late unit; add 2 when the other
// resource alone was accepted from that same folder in this episode.
// Reasons: 0 lifecycle/other, 1 accepted, 2 unclassified, 3 no armed episode,
// 4 clock rollback, 5 episode timeout, 6 open-gap timeout, 7 duplicate.
// Elapsed buckets: 0 absent/rollback, 1 <=1s, 2 <=15s, 3 <=45s, 4 >45s.
struct OriginalStageOpenDiagnostic {
    bool emit=false,episodePresent=false;
    unsigned route=0,classification=0,reason=0,elapsedBucket=0;
    unsigned overrunBucket=0; // reason 6 only: <=1, <=3, <=5, <=10, >10 seconds late
};
inline unsigned OriginalStageOpenClassification(std::string_view path,
                                                OriginalStageResource sample){
    if(sample.folder>=0)return 1;
    if(path.empty()||path.size()>180)return 0;
    std::string normalized;
    for(unsigned char c:path){
        if(c<32||c>126)return 0;
        if(c=='/')c='\\';
        if(c>='a'&&c<='z')c=static_cast<unsigned char>(c-'a'+'A');
        normalized.push_back(static_cast<char>(c));
    }
    const auto slash=normalized.find_last_of('\\');
    const auto basename=std::string_view(normalized).substr(
        slash==std::string::npos?0:slash+1);
    if(basename!="LEVELDAT.BIN"&&basename!="UNIT_01.BIN")return 0;
    return normalized.front()!='\\'&&normalized.find(':')==std::string::npos?2:3;
}
struct OriginalStageResourceScene {
    uint32_t episode=0,world=0;
    int level=-1,stage=-1;
    bool operator==(const OriginalStageResourceScene&)const noexcept=default;
};
// Fixed numeric diagnostics only; no source identity or raw timestamp escapes.
// Reasons: 0 accepted, 1 observation gap, 2 clock rollback, 3 changed scene,
// 4 changed/missing generation, 5 invalid live identity, 6 unseeded expired pair.
// Delta from the last accepted sample: 0 absent/rollback, 1 <=100ms,
// 2 <=350ms, 3 <=1000ms, 4 >1000ms. Diagnostic output never changes admission.
struct OriginalStageSceneContinuityDiagnostic {
    unsigned reason=0,deltaBucket=0;
};

// Seed only while the pair is fresh AND the caller samples exact live
// core/stream identity. This is continuity, not stability/scene qualification.
// No late identity can bootstrap an expired pair.
class OriginalStageResourceSceneEvidence final {
    OriginalStageResourceScene scene_{};
    uint64_t generation_=0,lastAt_=0;
public:
    bool Observe(OriginalStageResourcePair pair,OriginalStageResourceScene scene,
                 uint64_t at,OriginalStageSceneContinuityDiagnostic* diagnostic=nullptr)noexcept{
        unsigned deltaBucket=0;
        if(generation_&&at>=lastAt_){
            const uint64_t delta=at-lastAt_;
            deltaBucket=delta<=100u?1u:delta<=350u?2u:delta<=1000u?3u:4u;
        }
        auto observed=[&](unsigned reason){
            if(diagnostic)*diagnostic={reason,deltaBucket};
        };
        const bool exact=scene.episode&&scene.world&&scene.level>=0&&
            scene.level<8&&scene.stage>=0&&scene.stage<16&&at;
        if(!exact||(generation_&&(generation_!=pair.generation||scene_!=scene||
            at<lastAt_||at-lastAt_>350u))){
            // Preserve the admission predicate and its precedence. Concurrent
            // failures report identity, then generation, scene, clock, gap.
            observed(!exact?5u:generation_!=pair.generation?4u:scene_!=scene?3u:
                at<lastAt_?2u:1u);
            generation_=0;
            return false; // reset downstream witnesses before starting again
        }
        if(!pair.generation||(!generation_&&!pair.fresh)){
            observed(!pair.generation?4u:6u);
            return false;
        }
        if(!generation_){
            generation_=pair.generation;
            scene_=scene;
            lastAt_=at;
        }
        lastAt_=at;
        observed(0);
        return true;
    }
};
inline OriginalStageResource ClassifyOriginalStageResource(std::string_view raw) {
    if(raw.empty()||raw.size()>180)return {};
    std::string path;
    path.reserve(raw.size());
    for(unsigned char c:raw){
        if(c==0||c>127||c<32)return {};
        if(c=='/')c='\\';
        if(c>='a'&&c<='z')c=static_cast<unsigned char>(c-'a'+'A');
        path.push_back(static_cast<char>(c));
    }
    static constexpr std::string_view prefixes[]={
       "D:\\","\\??\\D:\\","\\DEVICE\\CDROM0\\"};
    std::string_view tail;
    for(auto prefix:prefixes)
        if(path.compare(0,prefix.size(),prefix)==0){
            tail=std::string_view(path).substr(prefix.size());break;
        }
    // Require EXACT relative path; don't accept another drive, user-save
    // path, traversal, extra suffix, or unrelated substring containing level.
    if(tail.size()<std::string_view("LEVELS\\LEVEL_00\\UNIT_01.BIN").size()||
       tail.compare(0,13,"LEVELS\\LEVEL_")!=0)return {};
    auto digit=[&](size_t i)->int{
        if(i>=tail.size()||tail[i]<'0'||tail[i]>'9')return -1;
        return tail[i]-'0';
    };
    const int a=digit(13),b=digit(14);
    if(a<0||b<0||tail.size()<17||tail[15]!='\\')return {};
    const int folder=10*a+b;
    // Owner-pinned extracted BLACK level directory list:
    // 00, 01, 03, 04, 05, 06, 07, 08. The missing 02 is NOT guessed.
    if(folder!=0&&folder!=1&&(folder<3||folder>8))return {};
    const auto suffix=tail.substr(16);
    int resource=-1;
    if(suffix=="LEVELDAT.BIN")resource=0;
    else if(suffix=="UNIT_01.BIN")resource=1;
    if(resource<0)return {};
    return {folder,resource};
}
/**
 * Correlation of exact successful resource opens with a SINGLE original
 * mission-launch attempt. No successful game loader or scene proof.
 *
 * Previously a process-lifetime bitmask retained LevelDat and Unit_01 across
 * launches and could falsely attribute a stale file to a new game. This
 * episode-scoped detector fails CLOSED across launch attempts, changing
 * folders and delayed loading, using monotonic wall-clock timestamps.
 */
class OriginalStageFileOpenOnce final {
    mutable std::mutex lock_;
    uint32_t episode_=0,reportedEpisode_=0;
    int folder_=-1;
    uint8_t resources_=0;
    uint64_t folderGeneration_=0;
    uint64_t startedAtMs_=0,lastFileAtMs_=0;
    uint64_t launchedAtMs_=0;
    bool collectionArmed_=false;
    unsigned diagnosticCount_=0,genericRoutes_=0;
    unsigned discOutcomes_=0;
    uint32_t diagnosticEpisode_=0;
    uint32_t diagnosticKeys_[32]{};
    unsigned diagnosticKeyCount_=0;
    OriginalStageOpenDiagnostic diagnostic(unsigned route,unsigned classification,
                                            unsigned reason,uint64_t atMs)noexcept{
        OriginalStageOpenDiagnostic d{false,episode_!=0,route,classification,reason,0};
        if(episode_&&atMs>=startedAtMs_){
            const auto elapsed=atMs-startedAtMs_;
            d.elapsedBucket=elapsed<=1000?1:elapsed<=15000?2:elapsed<=45000?3:4;
        }
        if(route<1||route>5||diagnosticCount_>=32)return d;
        // Generic traffic gets only one event per route for the whole process.
        if(classification==0&&route<=3){
            const unsigned bit=1u<<route;
            if(genericRoutes_&bit)return d;
            genericRoutes_|=bit;
        }else{
            if(diagnosticEpisode_!=episode_){
                diagnosticEpisode_=episode_;diagnosticKeyCount_=0;
            }
            // C5 (late unit) needs all three classification bits. Its high
            // bit must not overlap the low bit of W7 (duplicate exact open).
            const uint32_t key=route|(classification<<3)|(reason<<6)|
                (d.elapsedBucket<<9)|(static_cast<unsigned>(d.episodePresent)<<12);
            for(unsigned i=0;i<diagnosticKeyCount_;++i)
                if(diagnosticKeys_[i]==key)return d;
            diagnosticKeys_[diagnosticKeyCount_++]=key;
        }
        ++diagnosticCount_;d.emit=true;return d;
    }
    static constexpr uint64_t kEpisodeLimitMs=45000;
    static constexpr uint64_t kOpenGapLimitMs=15000;
    bool fresh(uint64_t atMs)const noexcept{
        return episode_!=0&&collectionArmed_&&atMs>=startedAtMs_&&
               atMs-startedAtMs_<=kEpisodeLimitMs&&
               atMs>=lastFileAtMs_&&atMs-lastFileAtMs_<=kOpenGapLimitMs;
    }
public:
    static uint64_t NowMs()noexcept{
        using namespace std::chrono;
        return static_cast<uint64_t>(duration_cast<milliseconds>(
            steady_clock::now().time_since_epoch()).count());
    }
    uint32_t BeginOriginalLaunchAttempt(uint64_t atMs=NowMs())noexcept{
        std::lock_guard<std::mutex> guard(lock_);
        if(++episode_==0)episode_=1;
        discOutcomes_=0;
        launchedAtMs_=atMs;startedAtMs_=atMs;lastFileAtMs_=atMs;
        collectionArmed_=false;
        folder_=-1;resources_=0; // Do not carry a previous level's opens
        return episode_;
    }
    // Independent of successful-open acceptance. Report each exact resource
    // and outcome at most once per launch, even after the collection cutoff.
    int DiscOutcome(std::string_view path,unsigned outcome){
        if(outcome>3)return -1;
        const int type=ClassifyOriginalStageResource(path).resource;
        if(type<0)return -1;
        std::lock_guard<std::mutex> guard(lock_);
        const unsigned bit=1u<<(4u*unsigned(type)+outcome);
        if(!episode_||(discOutcomes_&bit))return -1;
        discOutcomes_|=bit;
        return type;
    }
    // Frontend launch precedes the story film. Start the unchanged bounded
    // collection window at original streaming entry, before its loader call;
    // repeated entries (including later units) must not renew this episode.
    bool ArmOriginalResourceCollection(uint32_t episode,uint64_t atMs=NowMs())noexcept{
        std::lock_guard<std::mutex> guard(lock_);
        if(!episode||episode!=episode_||collectionArmed_||atMs<launchedAtMs_)return false;
        collectionArmed_=true;
        startedAtMs_=atMs;lastFileAtMs_=atMs;
        return true;
    }
    // Read-only current original launch episode for another source-proven
    // original stage-stream entry. NOT a scene-loaded notification.
    uint32_t ActiveEpisode()const noexcept{
        std::lock_guard<std::mutex> guard(lock_);
        return episode_;
    }
    OriginalStageOpenDiagnostic ObserveDiagnosticLifecycle(unsigned route,
                                            uint64_t atMs=NowMs())noexcept{
        std::lock_guard<std::mutex> guard(lock_);
        return diagnostic(route,0,0,atMs);
    }
    bool ObserveSuccessfulOpen(std::string_view path,OriginalStageResource& report,
                                uint64_t atMs=NowMs(),
                                OriginalStageOpenDiagnostic* observation=nullptr,
                                unsigned route=0){
        OriginalStageResource sample=ClassifyOriginalStageResource(path);
        const unsigned classification=observation?
            OriginalStageOpenClassification(path,sample):0;
        std::lock_guard<std::mutex> guard(lock_);
        auto observed=[&](unsigned reason){
            if(!observation)return;
            unsigned category=classification;
            if(reason==6&&classification==1){
                const bool complements=folder_==sample.folder&&
                    resources_==(1u<<(1-sample.resource));
                category=4u+unsigned(sample.resource)+(complements?2u:0u);
            }
            *observation=diagnostic(route,category,reason,atMs);
            if(reason==6){
                // fresh() already rejected this open, after rollback and
                // episode checks. Measure from the last accepted open or arm.
                const auto late=atMs-lastFileAtMs_-kOpenGapLimitMs;
                observation->overrunBucket=late<=1000?1:late<=3000?2:late<=5000?3:late<=10000?4:5;
            }
        };
        if(sample.folder<0){observed(classification?2:0);return false;}
        if(!fresh(atMs)){
            observed(!episode_||!collectionArmed_?3:atMs<startedAtMs_||atMs<lastFileAtMs_?4:
                atMs-startedAtMs_>kEpisodeLimitMs?5:6);
            return false;
        }
        if(folder_!=sample.folder){
            folder_=sample.folder;resources_=0; // no mixed-folder pair
            if(folderGeneration_!=UINT64_MAX)++folderGeneration_;
        }
        const uint8_t bit=static_cast<uint8_t>(1u<<sample.resource);
        if(resources_&bit){observed(7);return false;}
        resources_=static_cast<uint8_t>(resources_|bit);
        lastFileAtMs_=atMs;
        report=sample;
        observed(1);
        return true;
    }
    int LastResourceFolderHint()const noexcept{
        std::lock_guard<std::mutex> guard(lock_);
        return folder_;
    }
    uint32_t SeenMask()const noexcept{
        std::lock_guard<std::mutex> guard(lock_);
        return folder_<0?0:static_cast<uint32_t>(resources_)<<(folder_*2);
    }
    bool BothEssentialFilesOpenedForCandidate(uint64_t atMs=NowMs())const noexcept{
        std::lock_guard<std::mutex> guard(lock_);
        return fresh(atMs)&&resources_==3&&folder_>=0;
    }
    // An uninterrupted exact live core/stream chain may retain its own pair
    // through qualification. A new chain still needs a fresh pair.
    OriginalStageResourcePair ResourcePairForEpisode(uint32_t episode,
                                                     uint64_t atMs=NowMs())const noexcept{
        std::lock_guard<std::mutex> guard(lock_);
        if(!episode||episode!=episode_||resources_!=3||folderGeneration_==UINT64_MAX)return {};
        return {folderGeneration_,fresh(atMs)};
    }
    bool TakeCandidateFromOriginalPlayer(int& outFolder,uint32_t& outEpisode,
                                         uint64_t atMs=NowMs())noexcept{
        std::lock_guard<std::mutex> guard(lock_);
        if(!fresh(atMs)||resources_!=3||folder_<0||
           reportedEpisode_==episode_)return false;
        reportedEpisode_=episode_;outFolder=folder_;outEpisode=episode_;
        return true;
    }
};
// One source of truth shared between original Xbox kernel file-open hooks
// and original first-person-player sample; READ-ONLY observability only.
inline OriginalStageFileOpenOnce g_originalStageFileOpen;
} // namespace blackcoop
