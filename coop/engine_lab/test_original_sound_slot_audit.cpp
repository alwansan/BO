// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "original_sound_slot_audit.hpp"

#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace audit = original_sound_slot_audit;

// Intentionally no write API. Fixture initialization accesses its own storage.
struct Memory {
    std::vector<std::uint8_t> bytes = std::vector<std::uint8_t>(0x10000);
    std::uint32_t deny = 0;
    std::uint32_t fail = 0;
    bool throws = false;
    bool Readable(std::uint32_t p, std::uint32_t n) const {
        return p != deny && p <= bytes.size() && n <= bytes.size() - p;
    }
    bool Read8(std::uint32_t p, std::uint8_t& v) const {
        if (throws) throw std::runtime_error("fixture");
        if (p == fail || !Readable(p, 1)) return false;
        v = bytes[p];
        return true;
    }
    bool Read32(std::uint32_t p, std::uint32_t& v) const {
        if (throws) throw std::runtime_error("fixture");
        if (p == fail || !Readable(p, 4)) return false;
        v = 0;
        for (unsigned i = 0; i < 4; ++i)
            v |= static_cast<std::uint32_t>(bytes[p + i]) << (8 * i);
        return true;
    }
};

int main() {
    constexpr std::uint32_t manager = 0x1000;
    constexpr std::uint32_t table = 0x8000;
    constexpr std::uint32_t first = manager + audit::kSlotsOffset;
    Memory memory;
    const auto put = [&](std::uint32_t p, std::uint32_t value) {
        for (unsigned i = 0; i < 4; ++i)
            memory.bytes[p + i] = static_cast<std::uint8_t>(value >> (8 * i));
    };
    const auto record = [&](unsigned index, std::uint32_t pointer) {
        put(table + index * 12, pointer);
        put(table + index * 12 + 4, first + 2 * 0x54);
        put(table + index * 12 + 8, 0xFFFFFFFF);
    };
    record(0, first);
    record(1, first + 36 * 0x54);
    record(2, first);
    record(3, first - 1);
    record(4, first + 37 * 0x54);
    record(5, first + 1);
    record(6, 0);
    memory.bytes[first + 0x30] = 1;
    memory.bytes[first + 0x34] = 1;
    put(first + 0x38, 123);
    memory.bytes[first + 36 * 0x54 + 0x30] = 2;
    memory.bytes[first + 36 * 0x54 + 0x34] = 2;
    const auto before = memory.bytes;
    const auto snapshot = [&](std::uint32_t t, std::uint32_t n,
                              std::uint32_t m) {
        const auto r = audit::Snapshot(t, n, m, memory);
        assert(!r.lifetimeProven);
        assert(memory.bytes == before);
        return r;
    };
    auto r = snapshot(table, 7, manager);
    assert(r.status == audit::Status::Complete);
    assert(r.records == 7 && r.unique == 2 && r.duplicate == 1);
    assert(r.missing == 35 && r.nullRecords == 1);
    assert(r.rejectedOutside == 2 && r.rejectedInterior == 1);
    assert(r.reservationBitSet == 1 && r.builderMarkerOne == 1);
    assert(r.voiceNonzero == 1);
    assert(snapshot(table, 1, manager).reservationBitSet == 1);
    assert(snapshot(table + 12, 1, manager).reservationBitSet == 0);
    r = snapshot(0, 0, manager);
    assert(r.status == audit::Status::Complete && r.missing == 37);
    r = snapshot(table, 16, manager);
    assert(r.status == audit::Status::Complete && r.records == 16);
    for (const auto count : {17U, 0xFFFFFFFFU})
        assert(snapshot(table, count, manager).status == audit::Status::InvalidInput);
    assert(snapshot(0, 1, manager).status == audit::Status::InvalidInput);
    assert(snapshot(table, 1, 0).status == audit::Status::InvalidInput);
    assert(snapshot(0xFFFFFFFC, 1, manager).status == audit::Status::InvalidInput);
    assert(snapshot(table, 1, 0xFFFFF000).status == audit::Status::InvalidInput);
    assert(snapshot(table, 1, 0xFFFFFFFF).status == audit::Status::InvalidInput);
    memory.deny = manager;
    assert(snapshot(table, 7, manager).status == audit::Status::ReadFailure);
    memory.deny = table;
    assert(snapshot(table, 7, manager).status == audit::Status::ReadFailure);
    memory.deny = first;
    assert(snapshot(table, 7, manager).status == audit::Status::ReadFailure);
    memory.deny = 0;
    for (const auto address : {table + 12, first + 0x30, first + 0x34,
                               first + 0x38}) {
        memory.fail = address;
        r = snapshot(table, 7, manager);
        assert(r.status == audit::Status::ReadFailure);
        assert(r.records == 0 && r.unique == 0 && r.missing == 0);
    }
    memory.fail = 0;
    memory.throws = true;
    assert(snapshot(table, 7, manager).status == audit::Status::ReadFailure);
    assert(audit::Span(0xFFFFFFFF, 1));
    assert(!audit::Span(0xFFFFFFFF, 2));
}
