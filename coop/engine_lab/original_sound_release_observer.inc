// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Authored read-only observer; no generated original function bodies.
namespace {
struct PrivateReleaseSlot {
    uint32_t playback=0, voice=0;
    uint16_t word=0;
    uint8_t marker=0;
};
struct PrivateReleaseImage {
    uint32_t root=0, pool=0, state=0, count=0, unique=0;
    uint64_t rootGeneration=0, poolGeneration=0;
    uint32_t records[16][2]{};
    bool referenced[37]{};
    PrivateReleaseSlot slots[37]{};
    bool valid=false;
};
struct PrivateReleaseOrder {
    unsigned sequence=0, started=0, completed=0, empty=0, retained=0, invalid=0;
    bool active=false;
};
thread_local PrivateReleaseOrder privateReleaseOrder;
unsigned PrivateSoundReleaseRowBefore(uint32_t row) {
    auto& o=privateReleaseOrder;
    if(!o.active) return 0;
    const unsigned ticket=++o.sequence;
    ++o.started;
    if(!original_sound_slot_audit::Span(row,0x6Cu) || !black_pc_ram_span(row,0x6Cu)) ++o.invalid;
    else {
        const uint32_t count=GUEST32(row+0x68u), table=GUEST32(row+0x64u);
        if(count>1024u || (count && (!original_sound_slot_audit::Span(table,count*12u) ||
            !black_pc_ram_span(table,count*12u)))) ++o.invalid;
        else if(count==0) ++o.empty;
        else ++o.retained;
    }
    return ticket;
}
void PrivateSoundReleaseRowAfter(unsigned ticket) {
    auto& o=privateReleaseOrder;
    if(!ticket || !o.active) return;
    if(ticket!=o.sequence) ++o.invalid;
    ++o.sequence;
    ++o.completed;
}
PrivateReleaseImage PrivateCaptureRelease(uint32_t pool) {
    namespace a=original_sound_slot_audit;
    PrivateReleaseImage s;
    PrivateSoundSlotReadIO io;
    s.pool=pool;
    if(!io.Read32(a::kGameRoot,s.root) || !a::Span(s.root,0xD3F8u) ||
       !a::Span(pool,0x1330u)) return s;
    s.rootGeneration=PrivateRootAllocationGeneration(s.root,0xD3F8u);
    s.poolGeneration=PrivateRootAllocationGeneration(pool,0x1330u);
    if(!s.rootGeneration || !s.poolGeneration || !io.Readable(s.root,0xD3F8u) ||
       !io.Readable(pool,0x1330u) || !io.Read32(pool+0x130Cu,s.state) ||
       !io.Read32(pool+0x344u,s.count) || s.count>16u) return s;
    const uint32_t first=s.root+0xB308u+0x1200u;
    for(unsigned i=0;i<s.count;++i) {
        const uint32_t record=pool+0x284u+i*12u;
        if(!io.Read32(record,s.records[i][0]) || !io.Read32(record+8u,s.records[i][1])) return s;
        const uint32_t p=s.records[i][0];
        if(!p) continue;
        if(p<first || p-first>=37u*0x54u || (p-first)%0x54u) return s;
        const unsigned n=(p-first)/0x54u;
        if(!s.referenced[n]) ++s.unique;
        s.referenced[n]=true;
    }
    for(unsigned i=0;i<37u;++i) {
        const uint32_t p=first+i*0x54u;
        uint8_t low=0,high=0;
        auto& v=s.slots[i];
        if(!io.Read32(p+0x2Cu,v.playback) || !io.Read8(p+0x30u,low) ||
           !io.Read8(p+0x31u,high) || !io.Read8(p+0x34u,v.marker) ||
           !io.Read32(p+0x38u,v.voice)) return s;
        v.word=uint16_t(low)|(uint16_t(high)<<8);
    }
    uint32_t root=0;
    s.valid=io.Read32(a::kGameRoot,root) && root==s.root &&
        PrivateRootAllocationGeneration(root,0xD3F8u)==s.rootGeneration &&
        PrivateRootAllocationGeneration(pool,0x1330u)==s.poolGeneration;
    return s;
}
}
X86_EXTERN_FUNC(__imp__sub_001480F0);
X86_FUNC(sub_001480F0) {
    static std::atomic<unsigned> samples{0};
    const bool observe=std::getenv("BO_HEADLESS_P2_SOUND_RELEASE_AUDIT") &&
        samples.fetch_add(1)<32u && !privateReleaseOrder.active;
    const uint32_t pool=ctx.esi;
    PrivateReleaseImage before;
    if(observe) {
        before=PrivateCaptureRelease(pool);
        privateReleaseOrder={};
        privateReleaseOrder.active=true;
    }
    __imp__sub_001480F0(ctx,base);
    if(!observe) return;
    privateReleaseOrder.active=false;
    const auto after=PrivateCaptureRelease(pool);
    const bool valid=before.valid && after.valid && before.root==after.root &&
        before.rootGeneration==after.rootGeneration && before.poolGeneration==after.poolGeneration;
    unsigned cleared=0, bit=0, marker=0, unrelated=0, records=0;
    if(valid) {
        for(unsigned i=0;i<37u;++i) {
            const auto& b=before.slots[i]; const auto& a=after.slots[i];
            if(before.referenced[i]) {
                cleared+=a.playback==0 && a.word==0;
                bit+=(a.word&1u)!=0;
                marker+=a.marker==b.marker;
            } else unrelated+=a.playback!=b.playback || a.word!=b.word ||
                a.marker!=b.marker || a.voice!=b.voice;
        }
        // Retained collection count/marker is not ownership or availability.
        for(unsigned i=0;i<before.count;++i)
            records+=after.records[i][0]==0 && after.records[i][1]==0 && i<after.count;
    }
    const auto& o=privateReleaseOrder;
    // Fixed 22 integers, in order:
    // valid,stateBefore,stateAfter,countBefore,countAfter,uniqueBefore,
    // clearedPlaybackAndFullWord,reservationBitRemaining,markerUnchanged,
    // changedUnrelated,clearedRecords,rowStarted,rowCompleted,rowEmpty,
    // rowNonempty,rowInvalid,sixRowsOrdered,alZero,alOne,alOther,ready,lifetimeProven.
    // Final ready/lifetimeProven are always zero. Ordering is hook completion
    // order only; snapshots cannot establish timing of individual slot writes.
    std::printf("BO_ANDROID_PRIVATE_SOUND_OWNER_RELEASE %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u 0 0\n",
        unsigned(valid),valid?before.state:0u,valid?after.state:0u,
        valid?before.count:0u,valid?after.count:0u,valid?before.unique:0u,
        cleared,bit,marker,unrelated,records,o.started,o.completed,o.empty,o.retained,o.invalid,
        unsigned(o.started==6 && o.completed==6 && !o.invalid),
        unsigned((ctx.eax&255u)==0),unsigned((ctx.eax&255u)==1),unsigned((ctx.eax&255u)>1));
    std::fflush(stdout);
}
