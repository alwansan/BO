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
sound_transition::Audit& LegacyTransitionShadow() {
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
void PrintTransitionCounts(const char* prefix,const sound_transition::Counts& r) {
    std::printf("%s %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u 0 0 0\n",prefix,
        r.initialized,r.capacitySamples,r.requestedMax,r.unreservedHintMax,
        r.helperReserved,r.helperUnowned,r.ownedReserved,r.published,r.detached,
        r.released,r.recordCleared,r.chainComplete,r.rejected,r.ambiguous,
        r.readFailed,r.resourceChanged,r.fullWordClears,r.helperReservationClears,
        r.ownedUnattributedClears,r.timedClears,r.timedHelperClears,
        r.timedOwnedUnattributedClears);
    std::fflush(stdout);
}
void PrintNaturalTransitions() {
    PrintTransitionCounts("BO_ANDROID_PRIVATE_SOUND_TRANSITIONS",NaturalTransitions().Snapshot());
    PrintTransitionCounts("BO_ANDROID_PRIVATE_SOUND_LEGACY_SHADOW",LegacyTransitionShadow().Snapshot());
}
void PrivateSoundTransitionInitialization(unsigned phase,unsigned epoch,uint32_t root,
          uint32_t manager,const natural_sound_init::Report* report) noexcept {
    if(!std::getenv("BO_HEADLESS_SOUND_TRANSITIONS")) return;
    try {
        if(!phase) {
            NaturalTransitions().Begin(epoch,root,manager);
            LegacyTransitionShadow().Begin(epoch,root,manager);
        }
        else {
            TransitionRead io;
            const bool valid=report && report->completed && report->helpers==37 &&
                report->uniqueVoice==37 && report->uniqueParams==37 && report->uniqueMap==37 &&
                !report->nullResources && !report->duplicateResources &&
                !report->duplicateSlots && !report->invalid && report->rootSame;
            NaturalTransitions().Initialized(valid,io);
            LegacyTransitionShadow().Initialized(valid,io);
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
        case sound_transition::ResetDetach: slot=ctx.esi; row=ctx.ebp; break;
        case sound_transition::FullClear:
        case sound_transition::OtherFullClear:
        case sound_transition::TimedClear: slot=ctx.esi; break;
        case sound_transition::Release:
        case sound_transition::Clear: pool=ctx.esi; slot=ctx.edi; record=ctx.ebp; break;
        case sound_transition::Scan: pool=ctx.ebp; break;
        default: return;
        }
        const auto before=NaturalTransitions().Snapshot();
        NaturalTransitions().Observe(site,phase,root,pool,slot,record,row,io);
        const auto after=NaturalTransitions().Snapshot();
        if(after.rejected!=before.rejected) {
            static std::atomic<unsigned> rejectionReports{0};
            if(rejectionReports.fetch_add(1)<1024)
                std::printf("BO_ANDROID_PRIVATE_SOUND_REJECTION %u %u %u\n",
                    after.rejected,after.lastRejectedSite,after.lastRejectedReason);
        }
        // Counterfactual coverage model, NOT a second original call: omit the
        // newly covered writes to reproduce and classify the old ledger gap
        // against the SAME original execution and resource observations.
        if(site!=sound_transition::FullClear && site!=sound_transition::OtherFullClear &&
           site!=sound_transition::ResetDetach && site!=sound_transition::TimedClear) {
            const auto oldBefore=LegacyTransitionShadow().Snapshot();
            LegacyTransitionShadow().Observe(site,phase,root,pool,slot,record,row,io);
            const auto oldAfter=LegacyTransitionShadow().Snapshot();
            if(oldAfter.rejected!=oldBefore.rejected) {
                static std::atomic<unsigned> oldReports{0};
                if(oldReports.fetch_add(1)<1024)
                    std::printf("BO_ANDROID_PRIVATE_SOUND_LEGACY_REJECTION %u %u %u\n",
                        oldAfter.rejected,oldAfter.lastRejectedSite,oldAfter.lastRejectedReason);
            }
        }
        if(phase && site!=sound_transition::Scan) {
            static std::atomic<unsigned> reports{0};
            if(reports.fetch_add(1)<256) PrintNaturalTransitions();
        }
    } catch(...) { /* No original CPU context or guest memory writes. */ }
}
