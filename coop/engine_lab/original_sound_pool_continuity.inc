// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Read-only endpoint equality, never an ownership/lifetime/readiness proof.
#include <array>
#include <cstdint>
#include <mutex>
#include <thread>

namespace sound_pool_continuity {
inline bool Span(uint32_t at, uint32_t bytes) {
    return at && bytes && uint64_t(at) + bytes <= 0x100000000ULL;
}
struct Snapshot {
    uint32_t root=0, pool=0, count=0;
    uint64_t rootGeneration=0, poolGeneration=0;
    std::array<uint32_t,16> slots{};
    bool valid=false;
};
template<class IO> Snapshot Read(IO& io) {
    Snapshot s;
    uint32_t selector=0, after=0, selectorAfter=0, poolAfter=0, countAfter=0;
    if (!io.Read32(0x2D0D60u,s.root) || !Span(s.root,0xD3F8u) ||
        !io.Readable(s.root,0xD3F8u)) return s;
    s.rootGeneration=io.Generation(s.root,0xD3F8u);
    if (!s.rootGeneration || !io.Read32(s.root+0xD3C8u,selector) ||
        !Span(selector,16u) || !io.Readable(selector,16u) ||
        !io.Read32(selector+12u,s.pool) || !Span(s.pool,0x1330u) ||
        !io.Readable(s.pool,0x1330u)) return s;
    s.poolGeneration=io.Generation(s.pool,0x1330u);
    if (!s.poolGeneration || !io.Read32(s.pool+0x344u,s.count) || s.count>16u)
        return s;
    const uint32_t first=s.root+0xB308u+0x1200u;
    for (uint32_t i=0;i<s.count;++i) {
        auto& slot=s.slots[i];
        if (!io.Read32(s.pool+0x284u+12u*i,slot) || slot<first ||
            (slot-first)%0x54u || (slot-first)/0x54u>=37u ||
            !io.Readable(slot,0x54u)) return s;
    }
    s.valid=io.Read32(0x2D0D60u,after) && after==s.root &&
        io.Read32(s.root+0xD3C8u,selectorAfter) && selectorAfter==selector &&
        io.Read32(selector+12u,poolAfter) && poolAfter==s.pool &&
        io.Read32(s.pool+0x344u,countAfter) && countAfter==s.count &&
        io.Generation(s.root,0xD3F8u)==s.rootGeneration &&
        io.Generation(s.pool,0x1330u)==s.poolGeneration;
    return s;
}
struct Result {
    unsigned category=0, equal=0, changed=0, invalid=0;
    bool generationSame=false, rootSame=false, poolSame=false, slotsSame=false;
};
class Observer {
    Snapshot baseline{};
    bool attempted=false;
    std::thread::id owner{};
public:
    template<class IO> Result Observe(unsigned phase, IO& io) {
        Result r;
        if (owner==std::thread::id{}) owner=std::this_thread::get_id();
        if (owner!=std::this_thread::get_id()) {
            r.category=2; r.invalid=1; return r;
        }
        const auto s=Read(io);
        if (!attempted && phase==2131u) { baseline=s; attempted=true; }
        if (!attempted || !baseline.valid || !s.valid) {
            r.category=1; r.invalid=1; return r;
        }
        r.rootSame=s.root==baseline.root;
        r.poolSame=s.pool==baseline.pool;
        r.generationSame=s.rootGeneration==baseline.rootGeneration &&
            s.poolGeneration==baseline.poolGeneration;
        r.slotsSame=s.count==baseline.count && s.slots==baseline.slots;
        r.equal=unsigned(r.rootSame&&r.poolSame&&r.generationSame&&r.slotsSame);
        r.changed=1u-r.equal;
        return r;
    }
};
}

#ifndef BO_SOUND_POOL_CONTINUITY_TEST
namespace {
struct PrivateSoundContinuityIO : PrivateSoundSlotReadIO {
    uint64_t Generation(uint32_t at,uint32_t bytes) {
        return PrivateRootAllocationGeneration(at,bytes);
    }
};
}
// Marker arity 12: phase category equal changed invalid generationSame
// rootSame poolSame slotsSame lifetimeProven ready reserved(0).
// Category 0=valid endpoint comparison, 1=invalid, 2=foreign thread.
void PrivateSoundPoolContinuityEvent(int phase) {
    if (!std::getenv("BO_HEADLESS_P2_SOUND_POOL_CONTINUITY") ||
        (phase!=2131&&phase!=2132&&phase!=2133)) return;
    static std::mutex mutex;
    std::lock_guard<std::mutex> guard(mutex);
    static unsigned reports=0;
    static sound_pool_continuity::Observer observer;
    if (reports>=16u) return;
    ++reports;
    PrivateSoundContinuityIO io;
    const auto r=observer.Observe(unsigned(phase),io);
    std::printf("BO_ANDROID_PRIVATE_SOUND_POOL_CONTINUITY %u %u %u %u %u %u %u %u %u 0 0 0\n",
        unsigned(phase),r.category,r.equal,r.changed,r.invalid,
        unsigned(r.generationSame),unsigned(r.rootSame),unsigned(r.poolSame),
        unsigned(r.slotsSame));
    std::fflush(stdout);
}
#endif
