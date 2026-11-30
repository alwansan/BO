// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <unordered_map>
struct X86Context {
    uint32_t esp=0,eax=0,ebx=0,ecx=0,edx=0,esi=0,edi=0,ebp=0,flags=0;
};
static std::unordered_map<uint32_t,uint32_t> memory;
static bool black_pc_ram_span(uint32_t at,uint32_t bytes) {
    return at>=0x1000 && at<=0x300000 && bytes<=0x300004-at;
}
static uint8_t ReadGuest8(uint32_t at) {
    return uint8_t(memory[at&~3u]>>((at&3u)*8));
}
#define GUEST32(at) memory[at]
#define GUEST8(at) ReadGuest8(at)
#include "typed_sound_vector_observer.inc"
int main() {
    constexpr uint32_t root=0x10000,manager=root+0xB308,slot=manager+0x1200;
    constexpr uint32_t owner=0x50000,record=owner+0x84,pool=0x80000;
    memory[0x2D0D60]=root; memory[pool+0x344]=4;
    for(unsigned i=0;i<37;++i) {
        memory[slot+i*0x54+0x30]=0;
        for(unsigned role=0;role<3;++role)
            memory[slot+i*0x54+0x38+role*4]=0x90000+role*0x1000+i*4;
    }
    setenv("BO_HEADLESS_TYPED_SOUND_VECTORS","1",1);
    natural_sound_init::Report report;
    report.completed=true; report.helpers=37; report.rootSame=true;
    report.uniqueVoice=report.uniqueParams=report.uniqueMap=37;
    PrivateTypedSoundInitialization(0,1,root,manager,nullptr);
    PrivateTypedSoundInitialization(1,1,root,manager,&report);
    auto call=[&](unsigned site,unsigned phase,X86Context& ctx) {
        const auto before=ctx;
        PrivateTypedSoundSite(site,phase,ctx);
        assert(std::memcmp(&before,&ctx,sizeof(ctx))==0);
    };
    X86Context helper{};
    helper.esp=0x9000; helper.ebx=manager; helper.esi=0; helper.edi=slot;
    helper.flags=0x246; helper.eax=1;
    memory[0x9000]=record; memory[0x9004]=owner; memory[0x9008]=0x14D101;
    call(0xBA6DC,0,helper); memory[slot+0x30]=1; call(0xBA6DC,1,helper);
    X86Context publish{}; publish.esi=owner; publish.edi=record; publish.eax=slot;
    call(0x14D101,0,publish); memory[record]=slot; call(0x14D101,1,publish);
    X86Context clear{}; clear.ebp=owner; clear.edi=record; clear.esi=slot;
    call(0x1531CF,0,clear); memory[slot+0x30]=0; call(0x1531CF,1,clear);
    call(0x1531D6,0,clear); memory[record]=0; call(0x1531D6,1,clear);
    X86Context reserve{}; reserve.ebp=pool; reserve.edi=pool+0x284;
    reserve.eax=manager; reserve.esi=0;
    call(0x1525A3,0,reserve); memory[slot+0x30]=1; call(0x1525A3,1,reserve);
    const auto s=TypedSoundAudit().Snapshot();
    assert(s.retired[1]==1 && s.acquired[4]==1 && s.crossKindReuse==1 && !s.rejected);
    const uint32_t other=slot+0x54, third=slot+2*0x54, fourth=slot+3*0x54;
    helper.esi=0x54; memory[0x9008]=0x1000; // unclassified caller; no invented owner.
    call(0xBA6DC,0,helper); memory[other+0x30]=1; call(0xBA6DC,1,helper);
    X86Context generic{}; generic.esi=other;
    call(0xBA65D,0,generic); memory[other+0x30]=0; call(0xBA65D,1,generic);
    generic.esi=slot;
    call(0xB9C4E,0,generic); memory[slot+0x30]=0; call(0xB9C4E,1,generic);
    generic.esi=third; memory[third+0x30]=1;
    call(0xBBBCD,0,generic); memory[third+0x30]=0; call(0xBBBCD,1,generic);
    const auto q=TypedSoundAudit().Snapshot();
    assert(q.unknownWordCleared==1 && q.typedWordClearWithoutOwner==1 &&
           q.untrackedWordCleared==1 && q.quarantinedSlots==3 && !q.rejected);
    assert(q.retired==s.retired && q.modelFree+2==s.modelFree);
    // No private census is present in this fixture: the readable unknown
    // return belongs to group1, and the clear keeps its provenance group.
    assert(q.unknownByCaller[1]==1 && q.heldByCaller[1]==0 && q.quarantinedByCaller[1]==1);
    generic.esi=fourth; // no reservation bit: no evidence of retirement or quarantine.
    call(0xBBBCD,0,generic); call(0xBBBCD,1,generic);
    assert(TypedSoundAudit().Snapshot().quarantinedSlots==3);
    std::puts("TYPED_SOUND_VECTOR_WRAPPER_PASS");
}
