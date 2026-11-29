// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <unordered_map>
struct Context { uint32_t esp=0,ecx=0,eax=0,edx=0,flags=0; };
static std::unordered_map<uint32_t,uint32_t> memory;
static bool black_pc_ram_span(uint32_t at,uint32_t bytes) {
    return at>=0x1000 && at<=0x300000 && bytes<=0x300004-at;
}
static uint64_t PrivateRootAllocationGeneration(uint32_t,uint32_t) { return 0; }
#define GUEST32(at) memory[at]
#define X86_EXTERN_FUNC(name) void name(Context&,uint8_t*)
#define X86_FUNC(name) void name(Context& ctx,uint8_t* base)
#include "natural_sound_init_observer.inc"
static unsigned initializerCalls=0,helperCalls=0;
static bool throwOriginal=false;
X86_FUNC(__imp__sub_000B7F70) {
    (void)base;
    ++helperCalls;
    assert(ctx.eax==0xAABBCCDD && ctx.edx==0xABCD && ctx.flags==0x246);
    for(unsigned role=0;role<3;++role) {
        const uint32_t out=GUEST32(ctx.esp+4+4*role);
        GUEST32(out)=0x40000+role*0x1000+helperCalls*4;
    }
    ctx.eax=0x89; ctx.ecx=0x90; ctx.flags=0x202;
}
X86_FUNC(__imp__sub_000BDD60) {
    ++initializerCalls;
    assert(ctx.eax==0x12345678 && ctx.flags==0x246);
    if(throwOriginal) throw std::runtime_error("synthetic guest throw");
    const uint32_t manager=GUEST32(ctx.esp+4);
    for(unsigned index=0;index<37;++index) {
        const uint32_t out=manager+0x1238+index*0x54;
        Context helper{0x8000,out+12,0xAABBCCDD,0xABCD,0x246};
        for(unsigned role=0;role<3;++role) GUEST32(helper.esp+4+4*role)=out+4*role;
        sub_000B7F70(helper,base);
        assert(helper.eax==0x89 && helper.ecx==0x90 && helper.flags==0x202);
    }
    ctx.eax=0xFEED; ctx.ecx=0xBABE; ctx.esp+=8; ctx.flags=0x202;
}
int main() {
    constexpr uint32_t root=0x10000;
    GUEST32(0x2D0D60)=root;
    GUEST32(0x7004)=root+0xB308;
    setenv("BO_HEADLESS_NATURAL_SOUND_INIT","1",1);
    Context ctx{0x7000,0x4321,0x12345678,0xABCD,0x246};
    sub_000BDD60(ctx,nullptr);
    assert(initializerCalls==1 && helperCalls==37);
    assert(ctx.eax==0xFEED && ctx.ecx==0xBABE && ctx.esp==0x7008 && ctx.flags==0x202);
    unsetenv("BO_HEADLESS_NATURAL_SOUND_INIT");
    ctx={0x7000,0x4321,0x12345678,0xABCD,0x246};
    sub_000BDD60(ctx,nullptr);
    assert(initializerCalls==2 && helperCalls==74);
    setenv("BO_HEADLESS_NATURAL_SOUND_INIT","1",1);
    throwOriginal=true;
    ctx={0x7000,0x4321,0x12345678,0xABCD,0x246};
    bool caught=false;
    try { sub_000BDD60(ctx,nullptr); } catch(const std::runtime_error&) { caught=true; }
    assert(caught && initializerCalls==3 && helperCalls==74);
    std::puts("NATURAL_SOUND_INIT_WRAPPER_PASS");
}
