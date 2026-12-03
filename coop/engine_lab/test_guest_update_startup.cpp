// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "guest_update_startup_clock.hpp"
#include <cassert>
#include <cstdio>
#include <stdexcept>
struct X86Context {unsigned eax=0,esp=100,flags=9;};
#define X86_FUNC(name) void name(X86Context& ctx,unsigned char* base)
static bool enabled=false,throwOriginal=false,reenter=false;
static unsigned calls=0,presses=0,samples=0;
struct PrivateStartupState {bool eligible=true,running=false;};
static bool PrivateUpdateStartupEnabled(){return enabled;}
static PrivateStartupState PrivateReadStartupState(){++samples;return {};}
#include "guest_update_startup_observer.inc"
X86_FUNC(__imp__sub_0020F6A0){
    (void)base;++calls;
    if(enabled){
        const auto first=PrivateGuestUpdatePadBits(0);
        assert(first==PrivateGuestUpdatePadBits(0));
        assert(PrivateGuestUpdatePadBits(1)==0);
        assert(first==PrivateGuestUpdatePadBits(0));
        if(first)++presses;
    }
    ctx.eax+=3;ctx.esp+=4;ctx.flags^=1;
    if(throwOriginal)throw std::runtime_error("original test");
    if(reenter){reenter=false;sub_0020F6A0(ctx,base);}
}
int main(){
    X86Context ctx;
    sub_0020F6A0(ctx,nullptr);
    assert(calls==1&&ctx.eax==3&&ctx.esp==104&&ctx.flags==8);
    enabled=true;
    assert(PrivateGuestUpdatePadBits(0)==0);
    throwOriginal=true;
    try{sub_0020F6A0(ctx,nullptr);assert(false);}catch(const std::runtime_error&){}
    assert(calls==2&&ctx.eax==6&&PrivateGuestUpdatePadBits(0)==0);
    throwOriginal=false;
    for(unsigned i=0;i<800;++i){
        sub_0020F6A0(ctx,nullptr);assert(PrivateGuestUpdatePadBits(0)==0);
    }
    assert(presses==60);
    const unsigned beforeReentry=samples;
    reenter=true;sub_0020F6A0(ctx,nullptr);
    assert(samples==beforeReentry+1);
    assert(PrivateGuestUpdatePadBits(0)==0);
    blackcoop::GuestUpdateStartupClock foreign;
    unsigned foreignSamples=0;
    auto sample=[&]{++foreignSamples;return PrivateStartupState{};};
    assert(foreign.Begin(sample));
    std::thread t([&]{assert(!foreign.Begin(sample));assert(foreign.Read(0)==0);});
    t.join();foreign.End();assert(!foreign.Begin(sample));
    assert(foreignSamples==1);
    std::puts("GUEST_UPDATE_STARTUP_WRAPPER_PASS");
}
