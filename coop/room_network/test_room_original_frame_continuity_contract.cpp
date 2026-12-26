// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "room_original_frame_continuity_contract.hpp"
#include <cassert>
#include <iostream>
#include <thread>
using namespace blackcoop;
static OriginalLocalFramePoint P(uint64_t frame,uint64_t life=9,uint64_t pair=3){
    return {{1,0x100000u,0,1},frame,life,pair,true};
}
static bool Step(OriginalLocalFrameContinuity& c,OriginalLocalFramePoint p,bool fresh){
    return c.ObserveCompletedFrame(p,p,fresh);
}
int main(){
    for(bool timeline:{false,true})for(unsigned mask=0;mask<4;++mask){
        OriginalPresentReplay r{9,100,120,120};
        for(unsigned i=0;i<5;++i)r.vk.Mark(i,120);
        r.vk.ProbeMark(timeline,0,120);
        r.vk.ProbeMark(timeline,1,470+(mask&1));
        if(!timeline)r.vk.ProbeMark(false,2,820+(mask&1)+(mask>>1));
        r.returned=900;
        r.vk.ResetMark(0,900);r.vk.ResetMark(1,900);r.vk.Mark(5,900);
        const unsigned bits=timeline?((mask&1)*4):mask;
        assert(r.VulkanOverlap(9,120,900)==(131360u|(bits<<18)));
        assert(r.VulkanOverlap(9,121,900)==(131360u|((bits&2u)<<18)));
        auto bad=r;bad.vk.probeCount--;assert(bad.VulkanOverlap(9,120,900)==131360u);
        bad=r;bad.vk.probe[1]=119;assert(bad.VulkanOverlap(9,120,900)==131360u);
        bad=r;bad.vk.probe[1]=901;assert(bad.VulkanOverlap(9,120,900)==131360u);
    }
    for(unsigned kind:{1u,2u})for(unsigned mask=0;mask<8;++mask){
        OriginalPresentReplay r{9,100,120,120};
        for(unsigned i=0;i<5;++i)r.vk.Mark(i,120);
        for(unsigned i=0;i<3;++i){
            r.returned+=350u+((mask>>i)&1u);
            if(i<2)r.vk.WaitMark(kind,i==1,r.returned);
        }
        r.vk.ResetMark(0,r.returned);r.vk.ResetMark(1,r.returned);r.vk.Mark(5,r.returned);
        const unsigned api=mask?(mask&1u)|((mask&2u)?1u<<kind:0u)|((mask&4u)<<1):16u;
        assert(r.VulkanOverlap(9,120,r.returned)==(288u|(api<<12)));
        const unsigned clipped=api&~1u;
        assert(r.VulkanOverlap(9,r.vk.waitBegin,r.returned)==(288u|((clipped?clipped:16u)<<12)));
        auto bad=r;bad.vk.waitMarks=1;assert(bad.VulkanOverlap(9,120,r.returned)==288u);
        bad=r;bad.vk.waitEnd=119;assert(bad.VulkanOverlap(9,120,r.returned)==288u);
    }
    for(unsigned mask=0;mask<8;++mask){
        OriginalPresentReplay r{9,100,120,120};
        for(unsigned i=0;i<5;++i)r.vk.Mark(i,120);
        for(unsigned i=0;i<3;++i){
            r.returned+=350u+((mask>>i)&1u);
            if(i<2)r.vk.ResetMark(i,r.returned);
        }
        r.vk.Mark(5,r.returned);
        assert(r.VulkanOverlap(9,120,r.returned)==(32u|((mask?mask:8u)<<8)|((mask&1u)?32u<<12:0u)));
        assert(r.VulkanOverlap(9,r.vk.waitReturned,r.returned)==(32u|((mask&6u?mask&6u:8u)<<8)));
        auto bad=r;bad.vk.resetCount=1;assert(bad.VulkanOverlap(9,120,r.returned)==32u);
        bad=r;bad.vk.queriesDone=119;assert(bad.VulkanOverlap(9,120,r.returned)==32u);
        bad=r;bad.vk.ResetMark(1,120);assert(bad.VulkanOverlap(9,120,r.returned)==32u);
    }
    for(unsigned mask=0;mask<128;++mask){
        OriginalPresentReplay r{9,100,120,120};
        for(unsigned i=0;i<7;++i){
            r.returned+=350u+((mask>>i)&1u);
            if(i<6)r.vk.Mark(i,r.returned);
        }
        assert(r.VulkanOverlap(9,120,r.returned)==(mask?mask:128u));
        assert(!r.VulkanOverlap(8,120,r.returned));
        assert(!r.VulkanOverlap(9,r.returned-350,r.returned));
        assert(r.VulkanOverlap(9,r.vk.at[4],r.returned)==((mask&96u)?mask&96u:128u));
        auto bad=r;bad.vk.Mark(0,121);assert(!bad.VulkanOverlap(9,120,r.returned));
        bad=r;bad.vk.at[3]=bad.vk.at[2]-1;assert(!bad.VulkanOverlap(9,120,r.returned));
        bad=r;bad.vk.at[5]=r.returned+1;assert(!bad.VulkanOverlap(9,120,r.returned));
        bad=r;bad.vk.count=5;assert(!bad.VulkanOverlap(9,120,r.returned));
    }
    for(unsigned mask=0;mask<16;++mask){
        const auto a=450u+(mask&1u?1u:0u);
        const auto b=a+350u+(mask&2u?1u:0u);
        const auto c=b+350u+(mask&4u?1u:0u);
        const auto end=c+350u+(mask&8u?1u:0u);
        OriginalPresentReplay r{7,a,b,c};
        assert(r.Overlap(7,100,end)==(mask?mask:16u));
        assert(!r.Overlap(8,100,end)&&!r.Overlap(7,100,c-1));
        assert(!r.Overlap(7,end,100)&&!r.Overlap(7,c,c+350));
        assert(r.Overlap(7,c,c+351)==8u);
        assert(r.Overlap(7,b,c+350)==(mask&4u?4u:16u));
        r.present=c+1;assert(!r.Overlap(7,100,end));
        r.present=a-1;assert(!r.Overlap(7,100,end));
    }
    for(unsigned api=0;api<=512;++api)for(unsigned reset=0;reset<10;++reset){
        const unsigned v=(api<<12)|(reset<<8)|32u;
        const bool valid=(!api&&reset<=8)||
            ((reset==1||reset==3||reset==5||reset==7)&&
             ((api<16&&api!=6&&api!=7&&api!=14&&api!=15)||api==16||api==32||
              api==96||api==160||api==224||api==288));
        OriginalFrameGapTrace t;
        const auto scene=P(1).scene;
        t.Eye(scene,100);t.Returned(110);t.Post(scene);t.Finished(120);
        t.GridBegin(130);t.GridReturned(140);t.BodyDeferred();t.ModFinished(150);
        t.PresentBegin(160);t.PresentQueue(170,180,190,541,true,4,v);
        t.PresentReturned(551);t.Enter(561);
        assert(t.Eye(scene,571).vulkanSegments==(valid?v:0u));
    }
    for(unsigned mask=0;mask<32;++mask)for(unsigned fault=0;fault<9;++fault){
        OriginalFrameGapTrace t;
        const auto scene=P(1).scene;
        t.Eye(scene,100);t.Returned(110);t.Post(scene);t.Finished(120);
        t.GridBegin(130);t.GridReturned(140);t.BodyDeferred();t.ModFinished(150);
        t.PresentBegin(160);
        const auto start=510u+(mask&1u?1u:0u);
        const auto submitted=start+350u+(mask&2u?1u:0u);
        const auto wait=submitted+350u+(mask&4u?1u:0u);
        const auto waited=wait+350u+(mask&8u?1u:0u);
        const auto end=waited+350u+(mask&16u?1u:0u);
        if(fault!=1)t.PresentQueue(fault==2?159:start,fault==3?start-1:submitted,
            fault==4?submitted-1:wait,fault==5?wait-1:fault==6?end+1:waited,fault!=7,4,16);
        if(fault==8)t.PresentQueue(start,submitted,wait,waited,true);
        t.PresentReturned(end);t.Enter(end+10);
        const auto gap=t.Eye(scene,end+20);
        assert(gap.presentSegments==2 && gap.bodySegments==32);
        assert(gap.queueSegments==(fault?0u:mask?mask:32u));
        assert(gap.replaySegments==(!fault&&(mask&8u)?4u:0u));
        assert(gap.vulkanSegments==(!fault&&(mask&8u)?16u:0u));
    }
    for(unsigned mask=0;mask<8;++mask)for(unsigned fault=0;fault<7;++fault){
        OriginalFrameGapTrace t;
        const auto scene=P(1).scene;
        t.Eye(scene,100);t.Returned(110);t.Post(scene);t.Finished(120);
        t.GridBegin(130);t.GridReturned(140);t.BodyDeferred();t.ModFinished(150);
        const auto start=500u+(mask&1u?1u:0u);
        const auto end=start+350u+(mask&2u?1u:0u);
        const auto entry=end+350u+(mask&4u?1u:0u);
        if(fault!=1)t.PresentBegin(fault==2?149:start);
        if(fault==3)t.PresentBegin(start);
        if(fault!=4)t.PresentReturned(fault==5?start-1:fault==6?entry+1:end);
        t.Enter(entry);
        const auto gap=t.Eye(scene,entry+10);
        assert(gap.gridSegments==8 && gap.bodySegments==32);
        assert(gap.presentSegments==(fault?0u:mask?mask:8u));
    }
    for(unsigned fault=0;fault<4;++fault){
        OriginalFrameGapTrace t;
        const auto scene=P(1).scene;
        t.Eye(scene,100);t.Returned(110);t.Post(scene);t.Finished(120);
        t.GridBegin(130);t.GridReturned(140);
        if(fault==1)t.BodyWait(141,142);
        t.BodyDeferred();
        if(fault==2)t.BodyDeferred();
        if(fault==3)t.BodyWait(142,143);
        t.ModFinished(150);t.Enter(600);
        auto gap=t.Eye(scene,610);
        assert(gap.gridSegments==8 && gap.bodySegments==(fault?0u:32u));
    }
    for(unsigned mask=0;mask<8;++mask){
        OriginalFrameGapTrace t;
        const auto scene=P(1).scene;
        for(unsigned fault=0;fault<6;++fault){
            uint64_t at=100+fault*2000;
            t.Eye(scene,at);t.Returned(at+1);t.Post(scene);t.Finished(at+2);
            t.GridBegin(at+3);t.GridReturned(at+4);
            auto start=at+354+(mask&1), end=start+350+((mask>>1)&1);
            if(fault!=1)t.BodyWait(fault==2?at:start,fault==3?start-1:end);
            if(fault==4)t.BodyWait(start,end);
            auto finish=fault==5?end-1:end+350+((mask>>2)&1);
            t.ModFinished(finish);t.Enter(finish+1);
            auto gap=t.Eye(scene,finish+2);
            assert(gap.gridSegments==4);
            assert(gap.bodySegments==(fault?0u:mask?mask:8u));
        }
    }
    for(unsigned mask=0;mask<16;++mask){
        OriginalFrameGapTrace t;
        const auto scene=P(1).scene;
        t.Eye(scene,100);t.Returned(110);t.Post(scene);t.Finished(120);
        uint64_t at=120;
        t.GridBegin(at+=350+(mask&1));
        t.GridReturned(at+=350+((mask>>1)&1));
        t.ModFinished(at+=350+((mask>>2)&1));
        t.Enter(at+=350+((mask>>3)&1));
        auto gap=t.Eye(scene,at+10);
        assert(gap.slowSegments==4 && gap.gridSegments==(mask?mask:16));
        t.Returned(at+20);t.Post(scene);t.Finished(at+30);t.Enter(at+500);
        assert(!t.Eye(scene,at+510).gridSegments);
    }
    for(unsigned fault=0;fault<6;++fault){
        OriginalFrameGapTrace t;
        const auto scene=P(1).scene;
        t.Eye(scene,100);t.Returned(110);t.Post(scene);t.Finished(120);
        t.GridBegin(fault==0?119:130);
        if(fault==1)t.GridBegin(131);
        t.GridReturned(fault==2?129:500);
        if(fault!=3)t.ModFinished(fault==4?499:510);
        if(fault==5)t.LifecycleBoundary();
        t.Enter(600);
        auto gap=t.Eye(scene,610);
        assert(!gap.gridSegments && gap.slowSegments==(fault==5?0u:4u));
    }
    // Frames can remain consecutive across arbitrarily slow host scheduling;
    // wall-clock freshness is not supplied to this local-only contract.
    {
        OriginalLocalFrameContinuity c;
        assert(Step(c,P(1),true));assert(c.TakeForCurrentFrame(P(1)));
        assert(!c.TakeForCurrentFrame(P(1)));
        // A hypothetical 1.2s pause before the next fully witnessed frame.
        assert(Step(c,P(2),false));assert(!c.TakeForCurrentFrame(P(1)));
        assert(c.TakeForCurrentFrame(P(2)));
    }
    // Unknown original lifetime cannot seed or retain, even at same address.
    {
        OriginalLocalFrameContinuity c;
        assert(!Step(c,P(1,0),true));assert(Step(c,P(2),true));
        assert(!Step(c,P(3,0),false));assert(!c.TakeForCurrentFrame(P(2)));
        assert(!Step(c,P(4),true));assert(Step(c,P(5,10,4),true));
    }
    // Teardown/reuse within a frame: equal address, different lifetime.
    {
        OriginalLocalFrameContinuity c;
        assert(Step(c,P(1),true));
        assert(!c.ObserveCompletedFrame(P(2),P(2,10),false));
        assert(!c.TakeForCurrentFrame(P(1)));assert(!Step(c,P(3,10),true));
        assert(Step(c,P(4,10,4),true));
    }
    // New lifetime across frames, explicit invalidation, and expired pair.
    {
        OriginalLocalFrameContinuity c;
        assert(Step(c,P(1),true));assert(!Step(c,P(2,10),false));
        assert(!Step(c,P(3,10,4),false));assert(Step(c,P(4,10,4),true));
        c.Invalidate();assert(!c.TakeForCurrentFrame(P(4,10,4)));
        assert(!Step(c,P(5,10,4),true));assert(Step(c,P(6,11,5),true));
    }
    // A skipped original frame cannot be inferred from two equal endpoints.
    {
        OriginalLocalFrameContinuity c;
        assert(Step(c,P(1),true));assert(!Step(c,P(3),false));
        assert(!Step(c,P(4),true));assert(Step(c,P(5,10,4),true));
    }
    // Duplicate, rollback and invalid end identity all fail closed.
    {
        OriginalLocalFrameContinuity c;
        assert(Step(c,P(2),true));assert(!Step(c,P(2),true));
        assert(!Step(c,P(1,10,4),true));assert(Step(c,P(3,10,4),true));
        auto end=P(4,10,4);end.scene.stage=2;
        assert(!c.ObserveCompletedFrame(P(4,10,4),end,true));
        assert(!c.TakeForCurrentFrame(P(3,10,4)));
    }
    // Resource changes cannot preserve an old seed. New seeds require fresh.
    {
        OriginalLocalFrameContinuity c;
        assert(!Step(c,P(1),false));assert(Step(c,P(2),true));
        assert(!Step(c,P(3,9,4),true));assert(!Step(c,P(4,9,4),false));
        assert(Step(c,P(5,9,4),true));
        auto bad=P(6,9,4);bad.sourceExact=false;
        assert(!Step(c,bad,false));assert(!c.TakeForCurrentFrame(P(5,9,4)));
    }
    // A stale/foreign consumer cannot read or mutate the owner chain.
    {
        OriginalLocalFrameContinuity c;
        assert(Step(c,P(1),true));
        bool observed=true,taken=true;
        std::thread worker([&]{observed=Step(c,P(2),false);taken=c.TakeForCurrentFrame(P(1));c.Invalidate();});
        worker.join();assert(!observed&&!taken);
        assert(c.TakeForCurrentFrame(P(1)));assert(Step(c,P(2),false));
    }
    // Frame wrap/exhaustion fails closed. Invalid exact scope never seeds.
    {
        OriginalLocalFrameContinuity c;
        assert(Step(c,P(UINT64_MAX),true));assert(!Step(c,P(1,10,4),true));
        assert(!c.TakeForCurrentFrame(P(UINT64_MAX)));
        OriginalLocalFrameContinuity d;
        auto bad=P(1);bad.scene.world=0xFFFFFFF0u;assert(!Step(d,bad,true));
        bad=P(2);bad.scene.episode=0;assert(!Step(d,bad,true));
        bad=P(3);bad.scene.level=8;assert(!Step(d,bad,true));
    }
    // Diagnostics distinguish no observed post callback, normal callbacks,
    // bad/changed endpoints, rollback, and saturate without exposing values.
    {
        OriginalFrameGapTrace trace;const auto scope=P(1).scene;
        assert(!trace.Eye(scope,100).report);
        auto a=trace.Eye(scope,1301);assert(a.report&&a.gapBucket==4&&a.entryBucket==0&&a.postBucket==0&&!a.faults);
        for(unsigned i=0;i<40;i++){trace.Enter();trace.Post(scope);}
        a=trace.Eye(scope,2602);assert(a.report&&a.gapBucket==4&&a.entryBucket==3&&a.postBucket==3&&!a.faults);
        trace.Enter();trace.LifecycleBoundary();trace.Post({});
        auto changed=scope;changed.stage=2;trace.Post(changed);
        a=trace.Eye(changed,3100);assert(a.report&&a.gapBucket==3&&a.entryBucket==1&&a.postBucket==2&&a.faults==23);
        trace.Post(changed);a=trace.Eye(changed,3450);assert(!a.report&&a.gapBucket==2&&a.postBucket==1);
        a=trace.Eye(changed,3449);assert(a.report&&a.gapBucket==0&&a.faults==8);
        a=trace.Eye({},4700);assert(a.report&&a.faults==4);
        trace.Post(changed);assert(!trace.Eye(changed,6000).report);
        trace.Enter();a=trace.Eye(changed,7300);
        assert(a.report&&a.entryBucket==1&&a.postBucket==0&&!a.faults);
        trace.LifecycleBoundary();a=trace.Eye(changed,8600);
        assert(a.report&&a.entryBucket==0&&a.postBucket==0&&a.faults==16);
    }
    {
        OriginalFrameGapTrace trace;const auto scope=P(1).scene;
        uint64_t at=100;
        trace.Eye(scope,at);
        for(unsigned mask=0;mask<16;++mask){
            at+=350+(mask&1);trace.Returned(at);trace.Post(scope);
            at+=350+!!(mask&2);trace.Finished(at);
            at+=350+!!(mask&4);trace.Enter(at);
            at+=350+!!(mask&8);
            assert(trace.Eye(scope,at).slowSegments==(mask?mask:16u));
        }
        for(int fault=0;fault<6;++fault){
            trace.Returned(at+1);trace.Post(scope);
            if(fault!=0)trace.Finished(at+2);
            if(fault==1)trace.Enter(at+3);
            if(fault==2)trace.LifecycleBoundary();
            if(fault==3)trace.EyeSkipped(OriginalEyeSkip::Throttle);
            trace.Enter(fault==4?at+1:at+400);
            auto next=scope;if(fault==5)++next.episode;
            at+=500;assert(!trace.Eye(next,at).slowSegments);
        }
        assert(!trace.SampleSlow(0,100)&&trace.SampleSlow(4,100));
        assert(!trace.SampleSlow(4,99)&&!trace.SampleSlow(4,2099));
        for(unsigned i=1;i<360;++i)assert(trace.SampleSlow(4,100+2000*i));
        assert(!trace.SampleSlow(4,720100));
    }
    // Every early eye exit is classified only within an existing exact
    // observation interval; successful/invalid endpoints reset the bits.
    {
        OriginalFrameGapTrace trace;const auto scope=P(1).scene;
        trace.EyeSkipped(OriginalEyeSkip::NoPlayer); // no seed
        assert(!trace.Eye(scope,100).report);
        trace.EyeSkipped(OriginalEyeSkip::Throttle);
        trace.EyeSkipped(OriginalEyeSkip::Contended);
        trace.EyeSkipped(OriginalEyeSkip::Eye);
        trace.EyeSkipped(OriginalEyeSkip::Body);
        trace.EyeSkipped(OriginalEyeSkip::ForwardSpan);
        trace.EyeSkipped(OriginalEyeSkip::Yaw);
        trace.Post(scope);
        auto a=trace.Eye(scope,1301);
        assert(a.report&&a.gapBucket==4&&a.skips==126u&&a.postBucket==1);
        trace.EyeSkipped(OriginalEyeSkip::NoPlayer);
        a=trace.Eye(scope,1401);assert(!a.report&&a.skips==1u);
        a=trace.Eye(scope,2602);assert(a.report&&a.skips==0u);
        trace.EyeSkipped(OriginalEyeSkip::Eye);
        a=trace.Eye({},3803);assert(a.report&&a.skips==8u&&(a.faults&4u));
        trace.EyeSkipped(OriginalEyeSkip::Yaw);
        assert(!trace.Eye(scope,5000).report);
        a=trace.Eye(scope,6201);assert(a.report&&a.skips==0u);
    }
    std::cout<<"ORIGINAL_FRAME_CONTINUITY_CONTRACT_PASS scenarios=11 SYNTHETIC_LIFETIME_AND_FRAME_INPUTS SHADOW_ONLY_NO_READY\n";
}
