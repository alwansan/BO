// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "typed_sound_vector_audit.hpp"
#include "natural_sound_init_audit.hpp"
#include <string>
#if __has_include("typed_sound_caller_map.hpp")
#include "typed_sound_caller_map.hpp" // optional private, never checked in
#else
inline unsigned PrivateTypedCallerGroup(uint32_t caller) noexcept { return caller?1u:0u; }
#endif
namespace {
typed_sound_vector::Audit& TypedSoundAudit() {
    static auto* audit=new typed_sound_vector::Audit;
    return *audit; // Bounded process lifetime; no shutdown mutex destructor.
}
struct TypedSoundRead {
    bool Read32(uint32_t at,uint32_t& value) {
        if(!black_pc_ram_span(at,4u)) return false;
        value=GUEST32(at); return true;
    }
    bool Read8(uint32_t at,uint8_t& value) {
        if(!black_pc_ram_span(at,1u)) return false;
        value=GUEST8(at); return true;
    }
};
void PrintTypedSound() {
    const auto r=TypedSoundAudit().Snapshot();
    // One line, only bounded anonymous group counts; no caller return addresses.
    std::string row="BO_ANDROID_PRIVATE_TYPED_SOUND_V4";
    const auto add=[&](unsigned n) { row+=" "+std::to_string(n); };
    add(r.initialized); add(r.unknownAcquired);
    for(unsigned k=1;k<=4;++k) add(r.acquired[k]);
    for(unsigned k=1;k<=4;++k) add(r.published[k]);
    for(unsigned k=1;k<=4;++k) add(r.wordCleared[k]);
    for(unsigned k=1;k<=4;++k) add(r.retired[k]);
    add(r.releaseThenDifferentOwnerAddress); add(r.crossKindReuse); add(r.rejected);
    add(r.ambiguous); add(r.readFailures); add(r.resourceChanges); add(r.modelFree);
    add(r.unknownHeld); add(r.unknownWordCleared); add(r.typedWordClearWithoutOwner);
    add(r.untrackedWordCleared); add(r.quarantinedSlots);
    for(auto n:r.unknownByCaller) add(n);
    for(auto n:r.heldByCaller) add(n);
    for(auto n:r.quarantinedByCaller) add(n);
    add(0); add(0); add(0);
    std::printf("%s\n",row.c_str());
    std::fflush(stdout);
}
void PrivateTypedSoundInitialization(unsigned phase,unsigned epoch,uint32_t root,
        uint32_t manager,const natural_sound_init::Report* report) noexcept {
    if(!std::getenv("BO_HEADLESS_TYPED_SOUND_VECTORS")) return;
    try {
        if(!phase) TypedSoundAudit().Begin(epoch,root,manager);
        else {
            const bool valid=report && report->completed && report->helpers==37 &&
                report->uniqueVoice==37 && report->uniqueParams==37 && report->uniqueMap==37 &&
                !report->nullResources && !report->duplicateSlots &&
                !report->duplicateResources && !report->invalid && report->rootSame;
            TypedSoundRead io; TypedSoundAudit().Initialized(valid,io);
            PrintTypedSound();
        }
    } catch(...) {}
}
}
void PrivateTypedSoundSite(unsigned site,unsigned phase,const X86Context& ctx) noexcept {
    if(!std::getenv("BO_HEADLESS_TYPED_SOUND_VECTORS")) return;
    try {
        using namespace typed_sound_vector;
        Event e{}; e.site=site;
        TypedSoundRead io; io.Read32(0x2D0D60u,e.root);
        switch(site) {
        case 0xBA6DC: {
            e.op=Op::Acquire; e.slot=ctx.esi+ctx.ebx+0x1200u;
            uint32_t caller=0,owner=0,record=0;
            // BA6B0 has saved original ESI, then original EDI. No guessed
            // caller owner: only the three reviewed return sites are typed.
            if(black_pc_ram_span(ctx.esp,12u) && io.Read32(ctx.esp+8u,caller) &&
               io.Read32(ctx.esp+4u,owner) && io.Read32(ctx.esp,record)) {
                if(caller==0x14D101) e.kind=Kind::Vector84;
                if(caller==0x14D162) e.kind=Kind::Vector144;
                if(caller==0x14D1F5) e.kind=Kind::Vector14C;
                if(e.kind!=Kind::Unknown) { e.owner=owner; e.record=record; }
            }
            if(e.kind==Kind::Unknown) {
                e.callerReturn=caller;
                e.callerGroup=PrivateTypedCallerGroup(caller);
            }
            break;
        }
        case 0x14D101: case 0x14D162: case 0x14D1F5:
            e.op=Op::Publish; e.owner=ctx.esi; e.record=ctx.edi; e.slot=ctx.eax;
            e.kind=site==0x14D101?Kind::Vector84:
                   site==0x14D162?Kind::Vector144:Kind::Vector14C;
            break;
        case 0x153114: case 0x15316C: case 0x1531CF:
        case 0x15311A: case 0x153172: case 0x1531D6:
            e.owner=ctx.ebp; e.record=ctx.edi; e.slot=ctx.esi;
            e.kind=(site==0x153114 || site==0x15311A)?Kind::Vector14C:
                   (site==0x15316C || site==0x153172)?Kind::Vector144:Kind::Vector84;
            e.op=(site==0x153114 || site==0x15316C || site==0x1531CF)?
                 Op::WordClear:Op::RecordClear;
            break;
        case 0x1525A3:
            e.op=Op::Acquire; e.kind=Kind::Pool12; e.owner=ctx.ebp;
            e.record=ctx.edi; e.slot=ctx.esi+ctx.eax+0x1200u;
            break;
        case 0x1523C2:
            e.op=Op::Publish; e.kind=Kind::Pool12; e.owner=ctx.ebp;
            e.record=ctx.edi; e.slot=ctx.eax;
            break;
        case 0xBA65D: case 0xBBBCD:
            e.op=Op::FullWordClear; e.slot=ctx.esi; break;
        case 0xB9C4E:
            e.op=Op::TimedWordClear; e.slot=ctx.esi; break;
        case 0x148197: case 0x14819E:
            e.op=site==0x148197?Op::WordClear:Op::RecordClear; e.kind=Kind::Pool12;
            e.owner=ctx.esi; e.record=ctx.ebp; e.slot=ctx.edi;
            break;
        default: return;
        }
        const auto before=TypedSoundAudit().Snapshot();
        TypedSoundAudit().Observe(e,phase,io);
        const auto after=TypedSoundAudit().Snapshot();
        if(after.rejected!=before.rejected && after.rejected<=2048)
            std::printf("BO_ANDROID_PRIVATE_TYPED_SOUND_REJECTION %u %u %u\n",
                after.rejected,after.lastSite,after.lastReason);
        if(phase) {
            static std::atomic<unsigned> reports{0};
            if(reports.fetch_add(1)<512) PrintTypedSound();
        }
    } catch(...) {}
}
