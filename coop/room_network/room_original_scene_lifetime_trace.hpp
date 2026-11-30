// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Negative-evidence telemetry only. Observed boundaries and exact SDK backing
// allocations do not prove coverage of original object teardown or frame IDs.
#pragma once
#include "room_original_frame_continuity_contract.hpp"
#include <array>
#include <atomic>

namespace blackcoop {
class OriginalObservedBoundary final {
    // Upper 48 bits: observed transitions; lower 16: calls in flight.
    // All ones permanently poisons the stamp on saturation or unbalanced End.
    std::atomic<uint64_t> state_{0};
    static constexpr uint64_t kActiveMask=0xffffu;
    void Change(bool enter) noexcept {
        auto old=state_.load();
        for(;;){
            if(old==UINT64_MAX)return;
            const auto active=old&kActiveMask;
            const auto revision=old>>16;
            const auto next=(revision>=(UINT64_MAX>>16)-1u||
                (enter?active==kActiveMask:active==0))?UINT64_MAX:
                ((revision+1u)<<16)|(enter?active+1u:active-1u);
            if(state_.compare_exchange_weak(old,next))return;
        }
    }
public:
    void Begin() noexcept { Change(true); }
    void End() noexcept { Change(false); }
    uint64_t Snapshot() const noexcept { return state_.load(); }
    static bool UnchangedIdle(uint64_t a,uint64_t b) noexcept {
        return a!=UINT64_MAX && a==b && !(a&kActiveMask);
    }
};
enum class OriginalBoundaryKind : unsigned { Launch, Stream, Unload };
using OriginalBoundarySnapshot=std::array<uint64_t,3>;
inline std::array<OriginalObservedBoundary,3>& OriginalObservedBoundaries() noexcept {
    static std::array<OriginalObservedBoundary,3> states{};
    return states;
}
class OriginalObservedBoundaryScope final {
    OriginalObservedBoundary& state_;
public:
    explicit OriginalObservedBoundaryScope(OriginalBoundaryKind kind) noexcept
      :state_(OriginalObservedBoundaries()[static_cast<unsigned>(kind)]){state_.Begin();}
    ~OriginalObservedBoundaryScope(){state_.End();}
    OriginalObservedBoundaryScope(const OriginalObservedBoundaryScope&)=delete;
    OriginalObservedBoundaryScope& operator=(const OriginalObservedBoundaryScope&)=delete;
};
inline OriginalBoundarySnapshot ObserveOriginalBoundarySnapshot() noexcept {
    auto& states=OriginalObservedBoundaries();
    return {states[0].Snapshot(),states[1].Snapshot(),states[2].Snapshot()};
}
inline unsigned OriginalObservedBoundaryFaults(const OriginalBoundarySnapshot& a,
                                               const OriginalBoundarySnapshot& b) noexcept {
    unsigned bits=0;
    for(unsigned i=0;i<a.size();++i)
        if(!OriginalObservedBoundary::UnchangedIdle(a[i],b[i]))bits|=1u<<i;
    return bits;
}
struct OriginalExactBacking {
    uint32_t size=0;
    uint64_t generation=0;
    unsigned kind=0; // 1 system, 2 canonical contiguous; zero unavailable
    bool Valid()const noexcept{return size && generation && (kind==1u||kind==2u);}
    bool operator==(const OriginalExactBacking&)const noexcept=default;
};
// Size is queried from the SDK, not assumed from a scene field span. Exact
// allocator generation must independently accept that base AND exact size.
// Never upgrade an arena/backing allocation to an original object lifetime.
template<class IO>
OriginalExactBacking ObserveOriginalExactBacking(const IO& io,
                                          const OriginalFrameSceneScope& scope) noexcept {
    if(!scope.Exact())return {};
    const auto at=scope.world;
    const uint32_t n=io.Size(at);
    if(n<0x5CC0u||uint64_t(at)+n>0x100000000ull)return {};
    const auto s=io.System(at,n),p=io.Contiguous(at,n);
    if((!s&&!p)||(s&&p))return {};
    if(io.Size(at)!=n||io.System(at,n)!=s||io.Contiguous(at,n)!=p)return {};
    return {n,s?s:p,s?1u:2u};
}
struct OriginalLifetimeGapDiagnostic {
    unsigned boundaryMask=0, backingCategory=0;
};
// This trace is consumed only for existing long-gap diagnostics. Equality
// says the two observed endpoints agree, NOT that the interval was covered.
class OriginalLifetimeGapTrace final {
    OriginalFrameSceneScope prior_{};
    OriginalBoundarySnapshot boundaries_{};
    OriginalExactBacking backing_{};
public:
    OriginalLifetimeGapDiagnostic Eye(const OriginalFrameSceneScope& scope,
            const OriginalBoundarySnapshot& boundaries,const OriginalExactBacking& backing) noexcept {
        OriginalLifetimeGapDiagnostic result{};
        if(prior_.Exact()){
            result.boundaryMask=OriginalObservedBoundaryFaults(boundaries_,boundaries);
            if(!scope.Exact()||scope!=prior_)result.backingCategory=3u;
            else if(backing_.Valid()&&backing.Valid())result.backingCategory=backing_==backing?1u:2u;
        }
        prior_=scope;boundaries_=boundaries;backing_=backing;
        return result;
    }
};
} // namespace blackcoop
