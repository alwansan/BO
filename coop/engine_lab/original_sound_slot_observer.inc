// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Include only in the authored private original-engine lab translation unit.
// Transparent observation: no speculative call, reservation, reset or readiness.
#include "original_sound_slot_audit.hpp"

namespace {
struct PrivateSoundSlotReadIO {
    bool Readable(uint32_t at, uint32_t bytes) { return black_pc_ram_span(at, bytes); }
    bool Read32(uint32_t at, uint32_t& value) {
        if (!Readable(at, 4)) return false;
        value = GUEST32(at);
        return true;
    }
    bool Read8(uint32_t at, uint8_t& value) {
        if (!Readable(at, 1)) return false;
        value = GUEST8(at);
        return true;
    }
};

original_sound_slot_audit::Aggregate PrivateObserveSoundSlots(uint32_t pool) {
    namespace audit = original_sound_slot_audit;
    PrivateSoundSlotReadIO io;
    uint32_t root = 0, count = 0;
    if (!io.Read32(audit::kGameRoot, root) ||
        !audit::Span(root, audit::kManagerOffset + audit::kManagerExtent) ||
        !audit::Span(pool, audit::kCountOffset + 4) ||
        !io.Read32(pool + audit::kCountOffset, count)) return {};
    return audit::Snapshot(pool + audit::kCollectionOffset, count,
                           root + audit::kManagerOffset, io);
}

void PrivatePrintSoundSlotCounts(unsigned phase,
                                const original_sound_slot_audit::Aggregate& value) {
    std::printf("BO_ANDROID_PRIVATE_SOUND_SLOT_SNAPSHOT %u %u %u %u %u %u %u %u %u %u %u %u\n",
        phase, unsigned(value.status), value.records, value.unique, value.duplicate,
        value.missing, value.nullRecords, value.rejectedOutside, value.rejectedInterior,
        value.reservationBitSet, value.builderMarkerOne, value.voiceNonzero);
    std::fflush(stdout);
}

void PrivatePrintSoundManagerScope(unsigned phase) {
    PrivateSoundSlotReadIO io;
    uint32_t root = 0, after = 0;
    const bool readable = io.Read32(original_sound_slot_audit::kGameRoot, root);
    const auto generation = readable ? PrivateRootAllocationGeneration(root, 0xD3F8u) : 0;
    const bool same = readable && io.Read32(original_sound_slot_audit::kGameRoot, after) && after == root;
    std::printf("BO_ANDROID_PRIVATE_SOUND_MANAGER_ROOT_SCOPE %u %u %u\n",
                phase, unsigned(generation != 0), unsigned(same));
    std::fflush(stdout);
}
}

X86_EXTERN_FUNC(__imp__sub_00152180);
X86_FUNC(sub_00152180) {
    static std::atomic<unsigned> samples{0};
    const bool audit = std::getenv("BO_HEADLESS_P2_SOUND_SLOT_AUDIT") &&
        black_pc_ram_span(ctx.esp, 8) && samples.fetch_add(1) < 12;
    const uint32_t pool = audit ? GUEST32(ctx.esp + 4) : 0;
    if (audit) {
        PrivatePrintSoundManagerScope(0);
        PrivatePrintSoundSlotCounts(0, PrivateObserveSoundSlots(pool));
    }
    __imp__sub_00152180(ctx, base);
    if (audit) {
        PrivatePrintSoundManagerScope(1);
        PrivatePrintSoundSlotCounts(1, PrivateObserveSoundSlots(pool));
    }
}
