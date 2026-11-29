// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Authored disposable lab ONLY. Original contexts forwarded unchanged, once.
#include "natural_sound_init_audit.hpp"
namespace {
natural_sound_init::Audit g_naturalSoundInit;
struct NaturalSoundInitRead {
    bool Read32(uint32_t at,uint32_t& value) {
        if (!black_pc_ram_span(at,4u)) return false;
        value=GUEST32(at); return true;
    }
};
uint32_t NaturalSoundInitRoot() {
    NaturalSoundInitRead io; uint32_t root=0;
    io.Read32(0x2D0D60u,root); return root;
}
void NaturalSoundInitPrint(const natural_sound_init::Report& r) {
    std::printf("BO_ANDROID_PRIVATE_NATURAL_SOUND_INIT %u %u %u %u %u %u %u %u %u %u %u %u %u 0\n",
        unsigned(r.completed),r.helpers,r.uniqueVoice,r.uniqueParams,r.uniqueMap,
        r.nullResources,r.duplicateSlots,r.duplicateResources,r.priorEpochMatches,
        r.invalid,unsigned(r.rootSame),unsigned(r.ledgerPresent),unsigned(r.ledgerSame));
    std::fflush(stdout);
}
}
X86_EXTERN_FUNC(__imp__sub_000BDD60);
X86_FUNC(sub_000BDD60) {
    const bool enabled=std::getenv("BO_HEADLESS_NATURAL_SOUND_INIT")!=nullptr;
    const uint32_t root=enabled?NaturalSoundInitRoot():0;
    const uint32_t manager=enabled&&black_pc_ram_span(ctx.esp,8u)?GUEST32(ctx.esp+4u):0;
    // Existing root ledger witness is recorded, never invented or promoted.
    const auto ledger=root?PrivateRootAllocationGeneration(root,0xD3F8u):0;
    const unsigned ticket=enabled?g_naturalSoundInit.Begin(root,manager,ledger):0;
    try {
        __imp__sub_000BDD60(ctx,base);
    } catch (...) {
        if(ticket) NaturalSoundInitPrint(g_naturalSoundInit.End(ticket,0,0,false));
        throw;
    }
    if(ticket) {
        const uint32_t after=NaturalSoundInitRoot();
        const auto witness=after?PrivateRootAllocationGeneration(after,0xD3F8u):0;
        NaturalSoundInitPrint(g_naturalSoundInit.End(ticket,after,witness,true));
    }
}
X86_EXTERN_FUNC(__imp__sub_000B7F70);
X86_FUNC(sub_000B7F70) {
    natural_sound_init::Call call{};
    if(std::getenv("BO_HEADLESS_NATURAL_SOUND_INIT")) {
        NaturalSoundInitRead io; std::array<uint32_t,3> outputs{};
        // True entry ESP: three out-addresses, then original backend context.
        if(black_pc_ram_span(ctx.esp,16u)) {
            io.Read32(ctx.esp+4u,outputs[0]); io.Read32(ctx.esp+8u,outputs[1]);
            io.Read32(ctx.esp+12u,outputs[2]);
        }
        call=g_naturalSoundInit.Before(outputs,ctx.ecx);
    }
    __imp__sub_000B7F70(ctx,base);
    NaturalSoundInitRead io;
    g_naturalSoundInit.After(call,io);
}
