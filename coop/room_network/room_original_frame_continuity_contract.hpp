// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#include <thread>

namespace blackcoop {
struct OriginalFrameSceneScope {
    uint32_t episode=0, world=0;
    int level=-1, stage=-1;
    bool operator==(const OriginalFrameSceneScope&) const noexcept=default;
    bool Exact() const noexcept {
        return episode && world>=0x10000u && uint64_t(world)+0x5CC0u<=0x100000000ull &&
            level>=0 && level<8 && stage>=0 && stage<16;
    }
};

// Detached local proof contract. The future source adapter MUST independently
// prove an original full-frame ordinal and an allocation/teardown lifetime
// serial, including same-address reuse. An observed pointer, file-open
// generation, callback count, launch episode or elapsed time is NOT that
// lifetime proof. Missing proof is represented by zero, never synthesized.
struct OriginalLocalFramePoint {
    OriginalFrameSceneScope scene{};
    uint64_t frame=0, lifetime=0, pairGeneration=0;
    bool sourceExact=false;
    bool operator==(const OriginalLocalFramePoint&) const noexcept=default;
    bool Valid() const noexcept {
        return sourceExact && scene.Exact() && frame && lifetime && pairGeneration;
    }
};

// No wall-clock or network state: evidence can be consumed only at the
// independently witnessed, completed original frame. Never a READY/COMMIT
// decision. The existing 350ms wall-clock guards remain separate and unchanged.
class OriginalLocalFrameContinuity final {
    const std::thread::id owner_=std::this_thread::get_id();
    OriginalLocalFramePoint current_{};
    uint64_t lastSeen_=0, retiredPair_=0;
    bool consumed_=false;
    bool OnOwner() const noexcept { return owner_==std::this_thread::get_id(); }
    void Retire() noexcept {
        if(current_.pairGeneration>retiredPair_) retiredPair_=current_.pairGeneration;
        current_={};consumed_=false;
    }
public:
    OriginalLocalFrameContinuity()=default;
    OriginalLocalFrameContinuity(const OriginalLocalFrameContinuity&)=delete;
    OriginalLocalFrameContinuity& operator=(const OriginalLocalFrameContinuity&)=delete;
    // Explicit original lifecycle invalidation, even if pointers are reused.
    void Invalidate() noexcept { if(OnOwner()) Retire(); }
    bool ObserveCompletedFrame(const OriginalLocalFramePoint& begin,
                              const OriginalLocalFramePoint& end,
                              bool freshResourcePair) noexcept {
        if(!OnOwner()) return false;
        const bool ordered=begin.frame && begin.frame>lastSeen_;
        const bool contiguous=lastSeen_ && lastSeen_!=UINT64_MAX && begin.frame==lastSeen_+1;
        if(begin.frame>lastSeen_) lastSeen_=begin.frame;
        if(end.frame>lastSeen_) lastSeen_=end.frame;
        if(!ordered || !begin.Valid() || !end.Valid() || begin!=end){
            Retire();return false;
        }
        if(current_.frame && (!contiguous || current_.scene!=end.scene ||
              current_.lifetime!=end.lifetime || current_.pairGeneration!=end.pairGeneration)){
            Retire();return false;
        }
        // A broken chain cannot bootstrap from the old pair, even if still
        // wall-clock fresh. A new seed needs a newly correlated fresh pair.
        if(!current_.frame && (!freshResourcePair || end.pairGeneration<=retiredPair_))
            return false;
        current_=end;consumed_=false;return true;
    }
    // Caller supplies the current independently observed frame point, not
    // a retained copy from an older callback. One consumption per frame.
    bool TakeForCurrentFrame(const OriginalLocalFramePoint& now) noexcept {
        if(!OnOwner() || consumed_ || !now.Valid() || current_!=now) return false;
        consumed_=true;return true;
    }
};

// Collected only on the worker that executes the final Present command.
struct OriginalVulkanMarks {
    uint64_t at[6]{};
    unsigned count=0;
    uint64_t waitReturned=0,queriesDone=0;
    unsigned resetCount=0;
    uint64_t waitBegin=0,waitEnd=0;
    unsigned waitKind=0,waitMarks=0;
    uint64_t probe[3]{};
    unsigned probeCount=0;
    bool counter=false;
    void ProbeMark(bool timeline,unsigned i,uint64_t time) noexcept {
        if(count!=5||resetCount)return;
        if(i!=probeCount||i>2||(i&&timeline!=counter)){probeCount=4;return;}
        counter=timeline;probe[probeCount++]=time;
    }
    unsigned ProbeOverlap(uint64_t start)const noexcept {
        if(probeCount!=(counter?2u:3u)||probe[0]<at[4]||probe[1]<probe[0]||
           (!counter&&probe[2]<probe[1])||probe[probeCount-1]>waitReturned)return 0;
        auto slow=[&](unsigned i){
            auto from=probe[i]<start?start:probe[i];
            return probe[i+1]>from&&probe[i+1]-from>350u;
        };
        if(counter)return slow(0)?4u:0u;
        return (slow(0)?1u:0u)|(slow(1)?2u:0u);
    }
    void WaitMark(unsigned kind,bool returned,uint64_t time) noexcept {
        if(count!=5 || resetCount)return; // Other WaitValue callers.
        if(waitMarks!=unsigned(returned)||kind<1||kind>2||(returned&&kind!=waitKind)){
            waitMarks=3;return;
        }
        waitKind=kind;
        (returned?waitEnd:waitBegin)=time;
        ++waitMarks;
    }
    unsigned WaitOverlap(uint64_t start)const noexcept {
        // No blocking API reached: includes the Completed() fast path.
        if(!waitMarks)return 32u|(ProbeOverlap(start)<<6);
        if(waitMarks!=2||waitBegin<at[4]||waitEnd<waitBegin||waitEnd>waitReturned)return 0;
        auto from=at[4]<start?start:at[4];
        unsigned bits=0;
        const uint64_t ends[]={waitBegin,waitEnd,waitReturned};
        const unsigned labels[]={1u,1u<<waitKind,8u};
        for(unsigned i=0;i<3;++i){
            if(ends[i]>from && ends[i]-from>350u)bits|=labels[i];
            if(ends[i]>from)from=ends[i];
        }
        return bits?bits:16u;
    }
    void ResetMark(unsigned index,uint64_t time) noexcept {
        if(count!=5 || index!=resetCount || index>=2){resetCount=3;return;}
        (index?queriesDone:waitReturned)=time;
        ++resetCount;
    }
    void Mark(unsigned index,uint64_t time) noexcept {
        if(index!=count || index>=6){count=7;return;}
        at[count++]=time;
    }
};
inline OriginalVulkanMarks& LocalVulkanMarks() noexcept {
    static thread_local OriginalVulkanMarks marks;
    return marks;
}

// Per backend, under its existing batch lock. The current Present can
// finish before the waiting thread resumes, so retain its predecessor.
struct OriginalPresentReplay {
    uint64_t id=0,begin=0,present=0,returned=0;
    OriginalVulkanMarks vk{};
    unsigned Overlap(uint64_t target,uint64_t start,uint64_t end) const noexcept {
        if(!target || id!=target || end<start || end-start<=350u ||
           !begin || begin>present || present>returned || returned>end)return 0;
        const auto a=begin<start?start:begin;
        const auto b=present<start?start:present;
        const auto c=returned<start?start:returned;
        const unsigned bits=(a-start>350u?1u:0u)|(b-a>350u?2u:0u)|
                            (c-b>350u?4u:0u)|(end-c>350u?8u:0u);
        return bits?bits:16u;
    }
    unsigned VulkanOverlap(uint64_t target,uint64_t start,uint64_t end) const noexcept {
        if(!(Overlap(target,start,end)&4u)||vk.count!=6)return 0;
        unsigned bits=0;
        auto previous=present;
        for(unsigned i=0;i<=6;++i){
            const auto next=i==6?returned:vk.at[i];
            if(next<previous||next>returned)return 0;
            const auto from=previous<start?start:previous;
            if(next>from && next-from>350u)bits|=1u<<i;
            previous=next;
        }
        // Keep the original phase mask even if the inner marks are incomplete.
        if(bits&32u){
            if(vk.resetCount!=2 || vk.waitReturned<vk.at[4] ||
               vk.queriesDone<vk.waitReturned || vk.queriesDone>vk.at[5])return bits;
            unsigned detail=0;
            auto from=vk.at[4]<start?start:vk.at[4];
            const uint64_t ends[]={vk.waitReturned,vk.queriesDone,vk.at[5]};
            for(unsigned i=0;i<3;++i){
                if(ends[i]>from && ends[i]-from>350u)detail|=1u<<i;
                if(ends[i]>from)from=ends[i];
            }
            bits|=(detail?detail:8u)<<8;
            if(detail&1u)bits|=vk.WaitOverlap(start)<<12;
        }
        return bits?bits:128u;
    }
};

// Shadow telemetry for the actual eye/world callbacks. Counts observed
// entry/post callbacks only, NOT complete lifetime coverage, original frame IDs,
// elapsed game time, or authorization. Thread-local scope avoids cross-thread
// correlation; if callbacks migrate, zero means no callbacks on THIS thread.
struct OriginalFrameGapDiagnostic {
    bool report=false;
    unsigned gapBucket=0, entryBucket=0, postBucket=0, faults=0, skips=0;
    unsigned slowSegments=0, gridSegments=0, bodySegments=0, presentSegments=0;
    unsigned queueSegments=0,replaySegments=0,vulkanSegments=0;
};
// Missing eye-path sample reasons observed on this same thread. A bit is
// negative diagnostic evidence only, never a lifetime or readiness token.
enum class OriginalEyeSkip : unsigned {
    NoPlayer=1u, Throttle=2u, Contended=4u, Eye=8u,
    Body=16u, ForwardSpan=32u, Yaw=64u
};
class OriginalFrameGapTrace final {
    OriginalFrameSceneScope prior_{};
    uint64_t eyeAt_=0;
    uint64_t returned_=0, finished_=0, entered_=0, lastReport_=0;
    uint64_t gridStart_=0, gridEnd_=0, modEnd_=0;
    unsigned gridStep_=0;
    uint64_t waitStart_=0,waitEnd_=0;
    bool waitSeen_=false,waitValid_=false;
    bool deferred_=false;
    uint64_t presentStart_=0,presentEnd_=0;
    unsigned presentStep_=0;
    uint64_t submitStart_=0,submitEnd_=0,frameWaitStart_=0,frameWaitEnd_=0;
    bool queueSeen_=false,queueValid_=false;
    unsigned replay_=0,vulkan_=0;
    unsigned reports_=0;
    unsigned entries_=0, posts_=0, faults_=0, skips_=0;
    static unsigned Bucket(unsigned n) noexcept { return n==0?0u:n==1?1u:n<30?2u:3u; }
public:
    void Enter(uint64_t at=0) noexcept {
        if(eyeAt_ && entries_<30u) ++entries_;
        entered_=at;
    }
    void Returned(uint64_t at) noexcept { returned_=at; }
    void Finished(uint64_t at) noexcept { finished_=at; }
    // Require exactly one complete grid callback on this thread. A second
    // or nested draw invalidates only the finer breakdown.
    void GridBegin(uint64_t at) noexcept {
        gridStep_=gridStep_==0 && finished_ && !entered_ && at>=finished_ ? 1u : 4u;
        gridStart_=at;
    }
    void GridReturned(uint64_t at) noexcept {
        gridStep_=gridStep_==1 && at>=gridStart_ ? 2u : 4u;
        gridEnd_=at;
    }
    // Only partition a callback containing one ordered body fence wait.
    // Time on either side includes unrelated work, including JNI and names.
    void BodyWait(uint64_t start,uint64_t end) noexcept {
        deferred_=false;
        waitValid_=!waitSeen_ && gridStep_==2 && gridEnd_<=start && start<=end;
        waitSeen_=true;waitStart_=start;waitEnd_=end;
    }
    void BodyDeferred() noexcept {
        deferred_=!waitSeen_ && gridStep_==2;
        waitSeen_=true;waitValid_=false;
    }
    void ModFinished(uint64_t at) noexcept {
        gridStep_=gridStep_==2 && at>=gridEnd_ && !entered_ ? 3u : 4u;
        modEnd_=at;
    }
    // Only one complete backend call after the mod on this game thread.
    void PresentBegin(uint64_t at) noexcept {
        presentStep_=!presentStep_ && gridStep_==3 && !entered_ && at>=modEnd_ ? 1u : 3u;
        presentStart_=at;
    }
    void PresentQueue(uint64_t start,uint64_t submitted,uint64_t wait,uint64_t waited,
                      bool priorBatch,unsigned replay=0,unsigned vulkan=0) noexcept {
        replay_=replay<=16u?replay:0u;
        const unsigned phases=vulkan&255u;
        const unsigned reset=(vulkan>>8)&15u,api=(vulkan>>12)&63u,probe=vulkan>>18;
        const bool validApi=(!probe||(api==32u&&probe<=4u))&&
            (!api||((reset&1u)&&(api==32u||api==16u||(api<16u&&(api&6u)!=6u))));
        vulkan_=(vulkan<=128u || (validApi&&reset&&reset<=8u&&phases<128u&&(phases&32u)))?vulkan:0u;
        queueValid_=!queueSeen_ && priorBatch && presentStep_==1 && !entered_ &&
            presentStart_<=start && start<=submitted && submitted<=wait && wait<=waited;
        queueSeen_=true;
        submitStart_=start;submitEnd_=submitted;frameWaitStart_=wait;frameWaitEnd_=waited;
    }
    void PresentReturned(uint64_t at) noexcept {
        presentStep_=presentStep_==1 && !entered_ && at>=presentStart_ ? 2u : 3u;
        presentEnd_=at;
    }
    bool SampleSlow(unsigned mask,uint64_t at) noexcept {
        if(!mask || !at || reports_>=360u ||
           (lastReport_ && (at<lastReport_ || at-lastReport_<2000u))) return false;
        lastReport_=at;++reports_;return true;
    }
    void EyeSkipped(OriginalEyeSkip reason) noexcept {
        if(eyeAt_) skips_|=static_cast<unsigned>(reason);
    }
    // A witnessed launch/stream boundary is evidence AGAINST uninterrupted
    // lifetime. Absence of such a marker is not proof of complete coverage.
    void LifecycleBoundary() noexcept { if(eyeAt_) faults_|=16u; }
    void Post(const OriginalFrameSceneScope& scope) noexcept {
        if(!eyeAt_) return;
        if(posts_<30u) ++posts_;
        if(!scope.Exact()) faults_|=1u;
        else if(scope!=prior_) faults_|=2u;
    }
    OriginalFrameGapDiagnostic Eye(const OriginalFrameSceneScope& scope,uint64_t at) noexcept {
        OriginalFrameGapDiagnostic out{};
        if(eyeAt_){
            out.entryBucket=Bucket(entries_);out.postBucket=Bucket(posts_);
            out.faults=faults_;out.skips=skips_;
            if(!scope.Exact() || scope!=prior_) out.faults|=4u;
            if(at<eyeAt_ || !at){out.report=true;out.faults|=8u;}
            else {
                const auto delta=at-eyeAt_;
                out.gapBucket=delta<=100u?1u:delta<=350u?2u:delta<=1000u?3u:4u;
                out.report=delta>350u;
                // Only partition an uninterrupted eye -> return -> post work
                // complete -> next world entry -> eye sequence on this thread.
                if(out.report && !out.faults && !skips_ && entries_==1 && posts_==1 &&
                   eyeAt_<=returned_ && returned_<=finished_ && finished_<=entered_ && entered_<=at){
                    out.slowSegments=(returned_-eyeAt_>350u?1u:0u) |
                        (finished_-returned_>350u?2u:0u) |
                        (entered_-finished_>350u?4u:0u) |
                        (at-entered_>350u?8u:0u);
                    if(!out.slowSegments) out.slowSegments=16u;
                    if((out.slowSegments&4u) && gridStep_==3 && finished_<=gridStart_ &&
                       modEnd_<=entered_){
                        out.gridSegments=(gridStart_-finished_>350u?1u:0u) |
                            (gridEnd_-gridStart_>350u?2u:0u) |
                            (modEnd_-gridEnd_>350u?4u:0u) |
                            (entered_-modEnd_>350u?8u:0u);
                        if(!out.gridSegments) out.gridSegments=16u;
                        if((out.gridSegments&8u) && presentStep_==2 && presentEnd_<=entered_){
                            out.presentSegments=(presentStart_-modEnd_>350u?1u:0u) |
                                (presentEnd_-presentStart_>350u?2u:0u) |
                                (entered_-presentEnd_>350u?4u:0u);
                            if(!out.presentSegments) out.presentSegments=8u;
                            if((out.presentSegments&2u) && queueValid_ && frameWaitEnd_<=presentEnd_){
                                out.queueSegments=(submitStart_-presentStart_>350u?1u:0u) |
                                    (submitEnd_-submitStart_>350u?2u:0u) |
                                    (frameWaitStart_-submitEnd_>350u?4u:0u) |
                                    (frameWaitEnd_-frameWaitStart_>350u?8u:0u) |
                                    (presentEnd_-frameWaitEnd_>350u?16u:0u);
                                if(!out.queueSegments) out.queueSegments=32u;
                                if(out.queueSegments&8u)out.replaySegments=replay_;
                                if(out.replaySegments&4u)out.vulkanSegments=vulkan_;
                            }
                        }
                        if(deferred_)out.bodySegments=32u; // queued, no wait or completion claim
                        if((out.gridSegments&4u) && waitValid_ && waitEnd_<=modEnd_){
                            out.bodySegments=(waitStart_-gridEnd_>350u?1u:0u) |
                                (waitEnd_-waitStart_>350u?2u:0u) |
                                (modEnd_-waitEnd_>350u?4u:0u);
                            if(!out.bodySegments) out.bodySegments=8u;
                        }
                    }
                }
            }
        }
        returned_=finished_=entered_=0;
        presentStep_=gridStep_=0;waitSeen_=waitValid_=deferred_=false;
        queueSeen_=queueValid_=false;
        prior_=scope;eyeAt_=scope.Exact()?at:0;entries_=posts_=faults_=skips_=0;
        return out;
    }
};
inline OriginalFrameGapTrace& OriginalLocalFrameGapTrace() noexcept {
    static thread_local OriginalFrameGapTrace trace;
    return trace;
}
} // namespace blackcoop
