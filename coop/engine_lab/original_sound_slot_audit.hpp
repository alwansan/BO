// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#ifndef BO_ORIGINAL_SOUND_SLOT_AUDIT_HPP
#define BO_ORIGINAL_SOUND_SLOT_AUDIT_HPP

#include <array>
#include <cstdint>
#include <limits>

namespace original_sound_slot_audit {

// Source metadata only: R32(0x2D0D60) + 0xB308 is the embedded
// manager. 00141560 obtains table/count, called by 00147FD0;
// 00152180's first stack argument is the pool. No guest calls here.
inline constexpr std::uint32_t kGameRoot = 0x2D0D60;
inline constexpr std::uint32_t kManagerOffset = 0xB308;
inline constexpr std::uint32_t kSlotsOffset = 0x1200;
inline constexpr std::uint32_t kSlotStride = 0x54;
inline constexpr std::uint32_t kSlotCount = 37;
inline constexpr std::uint32_t kManagerExtent = 0x1E24;
inline constexpr std::uint32_t kCollectionOffset = 0x284;
inline constexpr std::uint32_t kCountOffset = 0x344;
inline constexpr std::uint32_t kMaxPoolCount = 16;
inline constexpr std::uint32_t kRecordStride = 12;

enum class Status : std::uint8_t { InvalidInput, ReadFailure, Complete };

// Counts describe unique referenced slots, not ownership or availability.
// Categories overlap (reservation/marker/voice); duplicates count extra records.
// A failed snapshot returns no partial counts. No addresses leave this type.
struct Aggregate {
    Status status = Status::InvalidInput;
    bool lifetimeProven = false; // Embedded manager/per-slot release unresolved.
    std::uint32_t records = 0;
    std::uint32_t unique = 0;
    std::uint32_t duplicate = 0;
    std::uint32_t missing = 0; // Of the 37 slots, absent from this pool table.
    std::uint32_t nullRecords = 0;
    std::uint32_t rejectedOutside = 0;
    std::uint32_t rejectedInterior = 0;
    std::uint32_t reservationBitSet = 0; // +0x30 & 1; not a free/owned proof.
    std::uint32_t builderMarkerOne = 0; // +0x34 == 1; builder-owned marker only.
    std::uint32_t voiceNonzero = 0; // +0x38 != 0; not a live voice proof.
};

inline bool Span(std::uint32_t address, std::uint32_t size) {
    return address != 0 && size != 0 &&
        size - 1 <= std::numeric_limits<std::uint32_t>::max() - address;
}

// IO has only Readable(address,size), bool Read32(address,out),
// bool Read8(address,out). Caller must supply a serialized/stable read window;
// readability is not lifetime or concurrent-snapshot consistency evidence.
// +4 and +8 record metadata are deliberately never interpreted as pointers.
template<class IO>
Aggregate Snapshot(std::uint32_t table, std::uint32_t count,
                   std::uint32_t manager, IO& io) {
    Aggregate result;
    if (count > kMaxPoolCount || !Span(manager, kManagerExtent) ||
        (count != 0 && !Span(table, count * kRecordStride))) {
        return result;
    }
    try {
        if (!io.Readable(manager, kManagerExtent) ||
            (count != 0 && !io.Readable(table, count * kRecordStride))) {
            result.status = Status::ReadFailure;
            return result;
        }
        const auto first = manager + kSlotsOffset;
        std::array<bool, kSlotCount> seen{};
        for (std::uint32_t i = 0; i < count; ++i) {
            std::uint32_t pointer = 0;
            if (!io.Read32(table + i * kRecordStride, pointer)) {
                return Aggregate{Status::ReadFailure};
            }
            if (pointer == 0) {
                ++result.nullRecords;
                continue;
            }
            if (pointer < first || pointer - first >= kSlotCount * kSlotStride) {
                ++result.rejectedOutside;
                continue;
            }
            const auto offset = pointer - first;
            if (offset % kSlotStride != 0) {
                ++result.rejectedInterior;
                continue;
            }
            const auto index = offset / kSlotStride;
            if (seen[index]) {
                ++result.duplicate;
                continue;
            }
            std::uint8_t flags = 0;
            std::uint8_t marker = 0;
            std::uint32_t voice = 0;
            if (!io.Readable(pointer, kSlotStride) ||
                !io.Read8(pointer + 0x30, flags) ||
                !io.Read8(pointer + 0x34, marker) ||
                !io.Read32(pointer + 0x38, voice)) {
                return Aggregate{Status::ReadFailure};
            }
            seen[index] = true;
            ++result.unique;
            result.reservationBitSet += (flags & 1) != 0;
            result.builderMarkerOne += marker == 1;
            result.voiceNonzero += voice != 0;
        }
        result.records = count;
        result.missing = kSlotCount - result.unique;
        result.status = Status::Complete;
        return result;
    } catch (...) {
        return Aggregate{Status::ReadFailure};
    }
}

} // namespace original_sound_slot_audit
#endif
