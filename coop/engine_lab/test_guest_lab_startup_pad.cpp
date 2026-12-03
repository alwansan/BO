// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "guest_lab_startup_pad.hpp"
#include <cassert>
#include <cstdio>
int main(){
    blackcoop::GuestLabStartupPad plan;
    unsigned starts=0,a=0,pressEdges=0;bool was=false;
    for(unsigned i=0;i<2000;++i){
        const auto p=plan.Next(false);
        assert(!(p.a&&p.start));
        if(i<96||i>=672)assert(!p.a&&!p.start);
        a+=p.a;starts+=p.start;
        if((p.a||p.start)&&!was)++pressEdges;
        was=p.a||p.start;
    }
    assert(a==45&&starts==15&&pressEdges==12);
    blackcoop::GuestLabStartupPad gated;
    for(unsigned i=0;i<5000;++i){
        const auto p=gated.Next(false,false);assert(!p.a&&!p.start);
    }
    for(unsigned i=0;i<96;++i){
        const auto p=gated.Next(false,true);assert(!p.a&&!p.start);
    }
    assert(gated.Next(false,true).a);
    blackcoop::GuestLabStartupPad stopped;
    for(unsigned i=0;i<100;++i)(void)stopped.Next(false);
    const auto neutral=stopped.Next(true);assert(!neutral.a&&!neutral.start);
    for(unsigned i=0;i<1000;++i){
        const auto p=stopped.Next(false);assert(!p.a&&!p.start);
    }
    std::puts("GUEST_LAB_SOURCE_POLLED_STARTUP_PASS");
}
