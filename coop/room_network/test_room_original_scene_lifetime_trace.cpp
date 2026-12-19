// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "room_original_scene_lifetime_trace.hpp"
#include <cassert>
#include <iostream>
#include <thread>
using namespace blackcoop;
struct FakeIO {
    uint32_t size=0x6000u;
    uint64_t sys=9,physical=0;
    bool drift=false;
    mutable unsigned sysReads=0;
    uint32_t Size(uint32_t a)const noexcept{return a==0x100000u?size:0u;}
    uint64_t System(uint32_t a,uint32_t n)const noexcept{
        if(a!=0x100000u||n!=size)return 0;
        return sys+(drift&&++sysReads>1u?1u:0u);
    }
    uint64_t Contiguous(uint32_t a,uint32_t n)const noexcept{return a==0x100000u&&n==size?physical:0u;}
};
int main(){
    const OriginalFrameSceneScope scene{1,0x100000u,0,1};
    // Nested and foreign-thread overlapping boundaries, including a full
    // interval with no active calls at either end: revision still changes.
    OriginalObservedBoundary b;
    const auto initial=b.Snapshot();assert(OriginalObservedBoundary::UnchangedIdle(initial,initial));
    b.Begin();const auto during=b.Snapshot();assert(!OriginalObservedBoundary::UnchangedIdle(during,during));
    std::thread other([&]{b.Begin();b.End();});other.join();
    assert(!OriginalObservedBoundary::UnchangedIdle(during,b.Snapshot()));
    b.End();const auto after=b.Snapshot();assert(!OriginalObservedBoundary::UnchangedIdle(initial,after));
    assert(OriginalObservedBoundary::UnchangedIdle(after,after));
    b.End();assert(b.Snapshot()==UINT64_MAX);b.Begin();assert(b.Snapshot()==UINT64_MAX);
    assert(!OriginalObservedBoundary::UnchangedIdle(UINT64_MAX,UINT64_MAX));
    // A lifecycle boundary on another thread is visible to the eye thread.
    const auto before=ObserveOriginalBoundarySnapshot();
    std::thread loader([]{OriginalObservedBoundaryScope s(OriginalBoundaryKind::Stream);});loader.join();
    assert(OriginalObservedBoundaryFaults(before,ObserveOriginalBoundarySnapshot())==2u);
    { OriginalObservedBoundaryScope l(OriginalBoundaryKind::Launch);
      OriginalObservedBoundaryScope u(OriginalBoundaryKind::Unload);
      const auto active=ObserveOriginalBoundarySnapshot();
      assert(OriginalObservedBoundaryFaults(active,active)==5u); }
    assert(OriginalObservedBoundaryFaults(before,ObserveOriginalBoundarySnapshot())==7u);
    FakeIO io;
    const auto exact=ObserveOriginalExactBacking(io,scene);assert(exact.Valid()&&exact.kind==1u&&exact.size==0x6000u);
    io.sys=0;assert(!ObserveOriginalExactBacking(io,scene).Valid()); // unknown arena
    io.physical=9;assert(ObserveOriginalExactBacking(io,scene).kind==2u);
    io.sys=9;assert(!ObserveOriginalExactBacking(io,scene).Valid()); // ambiguous
    io.physical=0;io.size=0x5CBFu;assert(!ObserveOriginalExactBacking(io,scene).Valid());
    io.size=UINT32_MAX;assert(!ObserveOriginalExactBacking(io,scene).Valid());
    io.size=0x6000;io.drift=true;assert(!ObserveOriginalExactBacking(io,scene).Valid());
    io.drift=false;
    auto interior=scene;interior.world+=0x100;assert(!ObserveOriginalExactBacking(io,interior).Valid());
    OriginalLifetimeGapTrace trace;
    const auto snapshot=ObserveOriginalBoundarySnapshot();
    assert(trace.Eye(scene,snapshot,exact).backingCategory==0u);
    assert(trace.Eye(scene,snapshot,exact).backingCategory==1u);
    io.sys=10;auto replacement=ObserveOriginalExactBacking(io,scene);
    assert(replacement.Valid());assert(trace.Eye(scene,snapshot,replacement).backingCategory==2u);
    { OriginalObservedBoundaryScope u(OriginalBoundaryKind::Unload);
      auto r=trace.Eye(scene,ObserveOriginalBoundarySnapshot(),replacement);
      assert(r.boundaryMask==4u&&r.backingCategory==1u); }
    auto r=trace.Eye(scene,ObserveOriginalBoundarySnapshot(),{});
    assert(r.boundaryMask==4u&&r.backingCategory==0u);
    auto changed=scene;changed.stage=2;
    assert(trace.Eye(changed,ObserveOriginalBoundarySnapshot(),replacement).backingCategory==3u);
    assert(trace.Eye({},ObserveOriginalBoundarySnapshot(),{}).backingCategory==3u);
    assert(trace.Eye(scene,ObserveOriginalBoundarySnapshot(),exact).backingCategory==0u);
    OriginalStageDispatch frames;
    auto finish=[&](unsigned id){frames.Complete(scene,id,5);};
    auto first=[&]{
        frames.Publish(scene,5,true,OriginalStageTransitions().Snapshot());
        frames.Begin(scene,41,5);
        assert(!frames.Eye(scene,41,5));finish(41);
    };
    const auto obsolete=OriginalStageTransitions().Snapshot();
    RevokeOriginalStagePublication();
    frames.Publish(scene,5,true,obsolete);
    frames.Begin(scene,41,5);finish(41);
    frames.Begin(scene,42,5);assert(!frames.Eye(scene,42,5));
    first();
    for(unsigned i=42;i<185;++i){
        frames.Begin(scene,i,5);
        assert(frames.Eye(scene,i,5));
        assert(!frames.Eye(scene,i,5));
        finish(i);
    }
    for(unsigned invalid:{0u,40u,41u,43u}){
        first();frames.Begin(scene,invalid,5);assert(!frames.Eye(scene,invalid,5));
    }
    first();frames.Begin(scene,42,5);frames.Begin(scene,42,5);
    assert(!frames.Eye(scene,42,5));
    first();frames.Begin(scene,42,5);finish(43);
    frames.Begin(scene,43,5);assert(!frames.Eye(scene,43,5));
    first();frames.Begin(scene,42,5);assert(!frames.Eye(changed,42,5));
    first();frames.Begin(scene,42,5);assert(!frames.Eye(scene,42,6));
    first();frames.Begin(scene,42,5);
    std::thread reset([]{RevokeOriginalStagePublication();});reset.join();
    assert(!frames.Eye(scene,42,5));
    for(auto kind:{OriginalBoundaryKind::Launch,OriginalBoundaryKind::Stream,OriginalBoundaryKind::Unload}){
        first();{OriginalObservedBoundaryScope change(kind);}
        frames.Begin(scene,42,5);assert(!frames.Eye(scene,42,5));
    }
    frames.Publish(scene,5,false,OriginalStageTransitions().Snapshot());frames.Begin(scene,41,5);finish(41);
    frames.Begin(scene,42,5);assert(!frames.Eye(scene,42,5));
    std::cout<<"STAGE_DISPATCH_CONTINUITY_PASS 143 consecutive frames, duplicate/skip/reset/reuse and expired publication rejected; synthetic only\n";
    std::cout<<"ORIGINAL_SCENE_LIFETIME_TRACE_PASS SYNTHETIC_ALLOCATOR_AND_CROSS_THREAD_BOUNDARIES NO_READY_OR_ENGINE_PROOF\n";
}
