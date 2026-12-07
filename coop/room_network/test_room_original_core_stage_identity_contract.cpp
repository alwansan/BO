// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "room_original_core_stage_identity_contract.hpp"
#include <cassert>
#include <cstdio>
using blackcoop::OriginalCoreStageIdentityWitness;
static void TestFinalStageHint(){
    using namespace blackcoop;
    OriginalCoreStageIdentityWitness w;
    const OriginalStageHintSource expected{4,0x10000,0x20000,0x30000,3,2};
    uint64_t before=1000,after=1000;
    unsigned reads=0,calls=0;
    auto live=expected;
    const auto clock=[&](){return calls++%2==0?before:after;};
    const auto read=[&](){++reads;return live;};
    const auto check=[&](){calls=reads=0;return ConfirmOriginalStageHintPublication(w,expected,1000,clock,read);};
    for(int i=0;i<29;++i)w.Observe(4,0x20000,true,3,2,true,3,2);
    assert(!check()&&reads==0);
    w.Observe(4,0x20000,true,3,2,true,3,2);
    assert(check()&&reads==1&&calls==2); // no additional READY gate
    for(unsigned mode=0;mode<7;++mode){
        live=expected;
        switch(mode){
        case 0:++live.episode;break;
        case 1:live.game+=4;break;
        case 2:live.world+=4;break;
        case 3:live.state+=4;break;
        case 4:++live.level;break;
        case 5:++live.stage;break;
        case 6:live={};break; // unavailable, retired, phase or stream mismatch
        }
        assert(!check()&&reads==1);
    }
    live=expected;
    before=1349;after=1350;assert(check());
    after=1351;assert(!check());
    after=1348;assert(!check());
    before=999;after=1000;assert(!check()&&reads==0);
    before=1351;after=1351;assert(!check()&&reads==0);
    before=after=1000;
    for(int i=0;i<30;++i)w.Observe(4,0x20000,true,3,3,true,3,3);
    assert(!check()&&reads==0); // same world/episode but different matched stage
    for(int i=0;i<30;++i)w.Observe(4,0x20000,true,3,2,true,3,2);
    assert(check());
    w.Reset();assert(!check()&&reads==0);
    std::puts("ORIGINAL_CORE_STAGE_HINT_FINAL_SOURCE_PASS exact early stage, roots and source age rechecked before JNI; synthetic only");
}
int main(){
    TestFinalStageHint();
    OriginalCoreStageIdentityWitness w;
    for(int i=0;i<29;i++)assert(w.Observe(4,0x123400,true,0,1,true,0,1)==0);
    assert(w.Observe(4,0x123400,true,0,1,true,0,1)==67);
    assert(w.Observe(4,0x123400,true,0,1,true,0,1)==0);
    // Fail closed after original launch transition, even with the same world.
    for(int i=0;i<29;i++)assert(w.Observe(5,0x123400,true,0,1,true,1,1)==0);
    assert(w.Observe(5,0x123400,true,0,1,true,1,1)==68);
    assert(w.Observe(5,0x123400,false,0,1,true,1,1)==0);
    for(int i=0;i<30;i++)
        assert(w.Observe(5,0x123400,true,0,1,false,-1,-1)==(i==29?69:0));
    // Unstable core byte must reset the consecutive-sample streak.
    w.Reset();
    for(int i=0;i<20;i++)assert(w.Observe(8,0x20000,true,3,1,true,3,1)==0);
    assert(w.Observe(8,0x20000,true,3,1,true,3,2)==0);
    for(int i=0;i<29;i++)assert(w.Observe(8,0x20000,true,3,1,true,3,1)==0);
    assert(w.Observe(8,0x20000,true,3,1,true,3,1)==67);
    // No source stream claim or invalid level should ever be a MATCH.
    w.Reset();
    for(int i=0;i<30;i++)
        assert(w.Observe(9,0x20000,true,-1,1,true,0,1)==(i==29?69:0));
    w.Reset();
    for(int i=0;i<30;i++)
        assert(w.Observe(9,0x20000,true,0,1,true,255,1)==(i==29?69:0));
    // UNKNOWN at startup must not hide the later matching source state.
    w.Reset();
    for(int i=0;i<30;i++)
        assert(w.Observe(11,0x30000,true,0,0,false,-1,-1)==(i==29?69:0));
    for(int i=0;i<30;i++)
        assert(w.Observe(11,0x30000,true,0,0,true,0,0)==(i==29?67:0));
    assert(w.Observe(11,0x30000,true,0,0,true,0,0)==0);
    std::puts("ORIGINAL_CORE_STAGE_IDENTITY_SOURCE_ONLY_PASS");
}
