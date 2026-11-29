// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "sound_transition_audit.hpp"
#include "natural_sound_init_audit.hpp"
namespace {
// Intentional bounded process-lifetime allocation: observer mutex is never
// destroyed during forced JVM/native teardown. No original resource retained.
sound_transition::Audit& NaturalTransitions() {
    static auto* audit=new sound_transition::Audit;
    return *audit;
}
struct TransitionRead {
    bool Read32(uint32_t at,uint32_t& value) {
        if(!black_pc_ram_span(at,4u)) return false;
        value=GUEST32(at); return true;
    }
    bool Read8(uint32_t at,uint8_t& value) {
        if(!black_pc_ram_span(at,1u)) return false;
        value=GUEST8(at); return true;
    }
};
void PrintNaturalTransitions() {
    const auto r=NaturalTransitions().Snapshot();
    std::printf("BO_ANDROID_PRIVATE_SOUND_TRANSITIONS %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u 0 0 0\n",
        r.initialized,r.capacitySamples,r.requestedMax,r.unreservedHintMax,
        r.helperReserved,r.helperUnowned,r.ownedReserved,r.published,r.detached,
        r.released,r.recordCleared,r.chainComplete,r.rejected,r.ambiguous,
        r.readFailed,r.resourceChanged);
    std::fflush(stdout);
}
void PrivateSoundTransitionInitialization(unsigned phase,unsigned epoch,uint32_t root,
          uint32_t manager,const natural_sound_init::Report* report) noexcept {
    if(!std::getenv("BO_HEADLESS_SOUND_TRANSITIONS")) return;
    try {
        if(!phase) NaturalTransitions().Begin(epoch,root,manager);
        else {
            TransitionRead io;
            const bool valid=report && report->completed && report->helpers==37 &&
                report->uniqueVoice==37 && report->uniqueParams==37 && report->uniqueMap==37 &&
                !report->nullResources && !report->duplicateResources &&
                !report->duplicateSlots && !report->invalid && report->rootSame;
            NaturalTransitions().Initialized(valid,io);
            PrintNaturalTransitions();
        }
    } catch(...) { /* Instrumentation cannot alter original exception behavior. */ }
}
}
void PrivateSoundTransitionSite(unsigned site,unsigned phase,const X86Context& ctx) noexcept {
    if(!std::getenv("BO_HEADLESS_SOUND_TRANSITIONS")) return;
    try {
        TransitionRead io; uint32_t root=0,pool=0,slot=0,record=0,row=0;
        io.Read32(0x2D0D60u,root);
        switch(site) {
        case sound_transition::Helper: slot=ctx.esi+ctx.ebx+0x1200u; break;
        case sound_transition::Reserve:
            pool=ctx.ebp; record=ctx.edi; slot=ctx.esi+ctx.eax+0x1200u; break;
        case sound_transition::Publish:
            pool=ctx.ebp; record=ctx.edi; slot=ctx.eax; break;
        case sound_transition::Detach: slot=ctx.esi; row=ctx.edi; break;
        case sound_transition::Release:
        case sound_transition::Clear: pool=ctx.esi; slot=ctx.edi; record=ctx.ebp; break;
        case sound_transition::Scan: pool=ctx.ebp; break;
        default: return;
        }
        NaturalTransitions().Observe(site,phase,root,pool,slot,record,row,io);
        if(phase && site!=sound_transition::Scan) {
            static std::atomic<unsigned> reports{0};
            if(reports.fetch_add(1)<128) PrintNaturalTransitions();
        }
    } catch(...) { /* No original CPU context or guest memory writes. */ }
}
