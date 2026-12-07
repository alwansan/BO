// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once

#include "room_original_running_scene_source_gate.hpp"
#include "room_original_guest_launch_match_contract.hpp"
#include <algorithm>
#include <cstdint>
#include <span>
#include <vector>

namespace blackcoop {

// Match RoomTls.Server.ObjectivePublication's existing sender budget.
constexpr uint64_t kOriginalHostObjectiveQueueMs=15000u;
inline bool OriginalHostObjectiveSourceAgeMs(uint64_t started,uint64_t now,
                                             uint32_t& ageMs)noexcept {
    if(!started||now<started||now-started>kOriginalHostObjectiveQueueMs)return false;
    ageMs=static_cast<uint32_t>(now-started);
    return true;
}

// Original eye samples already run at a bounded cadence. Objective
// publication attempts must not wait for the separate periodic READY
// attestation after a host COMMIT first becomes visible.
// This is a scheduler, not scene authority: Java still verifies the full
// current attested ticket. Normally keep the one-second periodic interval.
// A verified natural local checkpoint advance, NPC defeat or accepted
// host part-depletion event can request one earlier capture, sharing the
// hard 250ms minimum between attempts in the same scope. These observations
// do not assert that a quest changed.
class OriginalHostObjectivePublishCadence final {
    uint32_t episode_=0,world_=0,epoch_=0;
    int level_=-1,stage_=-1;
    uint64_t lastAttempt_=0,refreshAt_=0,retryableHint_=0;
    bool refreshIsRetry_=false;
    bool MatchesLocal(uint32_t episode,uint32_t world,int level,int stage)const noexcept{
        return episode==episode_&&world==world_&&level==level_&&stage==stage_;
    }
    // All verified original observations share one pending request.
    // No previously attempted committed scope means no early refresh.
    void NoteRefresh(uint32_t episode,uint32_t world,int level,int stage,
                     uint64_t now) noexcept {
        if(!lastAttempt_||!MatchesLocal(episode,world,level,stage)||
           !now||now>INT64_MAX||now<lastAttempt_||
           (refreshAt_&&now<refreshAt_))return;
        refreshAt_=now;refreshIsRetry_=false;
    }
public:
    // Call only after the independent original checkpoint observation.
    void NoteCheckpointAdvance(uint32_t episode,uint32_t world,int level,int stage,
                               uint64_t now) noexcept {
        NoteRefresh(episode,world,level,stage,now);
    }
    // Call only after the verified local NPC defeat survives post-frame
    // scope/boundary checks. No damage amount or objective ID is supplied.
    void NoteNpcDefeat(uint32_t episode,uint32_t world,int level,int stage,
                       uint64_t now) noexcept {
        NoteRefresh(episode,world,level,stage,now);
    }
    // Only a successfully accepted host part-depletion event with a
    // still-current local source can request this refresh. Unlike the
    // independent local hints, this event already carries a signed epoch.
    // Never lend its scheduling hint to another epoch's read budget.
    void NotePropDepletion(uint32_t episode,uint32_t world,int level,int stage,
                           int signedEpoch,uint64_t now) noexcept {
        if(signedEpoch<=0||static_cast<uint32_t>(signedEpoch)!=epoch_)return;
        NoteRefresh(episode,world,level,stage,now);
    }
    bool Take(uint32_t episode,uint32_t world,int level,int stage,
              int signedEpoch,uint64_t now) noexcept {
        retryableHint_=0;
        if(!episode||!world||level<0||level>7||stage<0||stage>15||
           signedEpoch<=0||!now||now>INT64_MAX){
            refreshAt_=0;return false;
        }
        const uint32_t epoch=static_cast<uint32_t>(signedEpoch);
        if(MatchesLocal(episode,world,level,stage)&&epoch==epoch_&&lastAttempt_){
            if(now<lastAttempt_){refreshAt_=0;return false;}
            if(refreshAt_&&(now<refreshAt_||now-refreshAt_>1000u))
                refreshAt_=0;
            const uint64_t elapsed=now-lastAttempt_;
            if(elapsed<1000u&&(!refreshAt_||elapsed<250u))return false;
            if(elapsed<1000u&&!refreshIsRetry_)retryableHint_=refreshAt_;
        }
        // Consume on attempt. The ONLY exception is one fresh read after
        // a detected final native state mismatch before any publish call.
        // This cannot retry a Java/TLS offer or an ordinary periodic read.
        refreshAt_=0;refreshIsRetry_=false;
        episode_=episode;world_=world;epoch_=epoch;level_=level;stage_=stage;
        lastAttempt_=now;
        return true;
    }
    bool ResampleAfterUnstableRead(uint32_t episode,uint32_t world,int level,int stage,
                      int signedEpoch,uint64_t attemptAt,uint64_t now)noexcept{
        if(!retryableHint_||!MatchesLocal(episode,world,level,stage)||
           signedEpoch<=0||static_cast<uint32_t>(signedEpoch)!=epoch_||
           attemptAt!=lastAttempt_)return false;
        const auto hint=retryableHint_;retryableHint_=0;
        // Retain the original observation age. A distinct newer verified
        // hint already owns the next early opportunity; never replace it.
        if(refreshAt_||!now||now>INT64_MAX||now<lastAttempt_||
           now<hint||now-hint>1000u)return false;
        refreshAt_=hint;refreshIsRetry_=true;return true;
    }
};

// The existing witnesses run on the original game thread. A thread-local
// scheduler cannot transfer a refresh hint to another engine thread.
inline OriginalHostObjectivePublishCadence& OriginalHostObjectiveCadence() noexcept {
    static thread_local OriginalHostObjectivePublishCadence cadence;
    return cadence;
}

// Completion replay protection remains separate from scene/Java authority.
// Preserve the previous episode/epoch/token namespace: a change only to
// the other signed fields or native world is an ambiguous reuse, not a
// fresh sequence namespace. Never erase this watermark on rejection.
// Independently attested different episode/epoch/token may restart the
// sequence as before; the caller still needs all current authority checks.
class OriginalGuestObjectiveCompletionWatermark final {
    OriginalGuestLaunchMatchKey completed_{};
    uint32_t world_=0;
    uint64_t sequence_=0;
public:
    bool Allows(const OriginalGuestLaunchMatchKey& key,uint32_t world,
                uint64_t sequence)const noexcept {
        if(!ValidOriginalGuestCanonicalScope(key)||!world||(world&3u)||
           !sequence||sequence>INT64_MAX)return false;
        if(!sequence_)return true;
        const bool sameNamespace=key.originalEpisode==completed_.originalEpisode&&
            key.sceneEpoch==completed_.sceneEpoch&&key.tokenHi==completed_.tokenHi&&
            key.tokenLo==completed_.tokenLo;
        if(!sameNamespace)return true;
        return world==world_&&SameOriginalGuestCanonicalScope(key,completed_)&&
               sequence>sequence_;
    }
    bool Complete(const OriginalGuestLaunchMatchKey& key,uint32_t world,
                  uint64_t sequence)noexcept {
        if(!Allows(key,world,sequence))return false;
        completed_=key;world_=world;sequence_=sequence;
        return true;
    }
};

// Final independent read-only authority checks, AFTER local preparation.
// Java rechecks the exact completion; native must be sampled afterwards
// because the JNI check can itself consume the remaining freshness budget.
// This is a last observation, not an atomic lease through the engine call.
template<class JavaCurrent,class NativeCurrent>
inline bool ConfirmOriginalObjectiveFinalAuthority(
    JavaCurrent&& javaCurrent,NativeCurrent&& nativeCurrent) noexcept {
    return javaCurrent()&&nativeCurrent();
}

// After an attempted original writer, confirm the same local scene around
// the readback. No successful sequence consumption on a changed scene.
// The caller retains quarantine on failure; this is not rollback.
template<class LocalCurrent,class Readback>
inline bool ConfirmOriginalObjectiveReadback(LocalCurrent&& localCurrent,
                                             Readback&& readback) {
    return localCurrent()&&readback()&&localCurrent();
}

namespace objective_source {

constexpr uint32_t kMaxRecords = 4096;
constexpr uint32_t kDescriptorSize = 0x18;
constexpr uint32_t kLiveRowSize = 0xC;
constexpr uint32_t kWireRecordSize = 16;

struct Table {
    uint32_t levelData, descriptors, rows, count;
    bool operator==(const Table&) const = default;
};

// 001EDC90 keeps LevelDat at world+0x5B2C. 000B70E0 relocates
// file+8 and 001C2420 retains each authored descriptor in a live row.
template<class Memory>
bool ReadTable(const Memory& memory, uint32_t world, uint8_t level, uint8_t stage,
               Table& out) {
    if ((world & 3u) || !memory.Contains(0x2D45D4u, 4) ||
        !memory.Contains(world, 0x5C00u) || memory.Read32(0x2D45D4u) != world ||
        !IsOriginalWorldRunning(memory.Read32(world + 0x5AE0u),
                                memory.Read32(world + 0x5AE4u)) ||
        memory.Read8(world + 0x5AECu) != level || memory.Read8(world + 0x5AEDu) != stage)
        return false;
    const uint32_t levelData = memory.Read32(world + 0x5B2Cu);
    const uint32_t rows = memory.Read32(world + 0x930u);
    const uint32_t count = memory.Read32(world + 0x934u);
    if ((levelData & 3u) || !memory.Contains(levelData, 0x3A0u) ||
        memory.Read32(levelData) != 17u || memory.Read32(levelData + 4u) != count ||
        count > kMaxRecords) return false;
    const uint32_t descriptors = memory.Read32(levelData + 8u);
    if (!count) {
        out = {levelData, descriptors, rows, 0};
        return true;
    }
    if ((descriptors & 3u) || (rows & 3u) ||
        uint64_t(descriptors) < uint64_t(levelData) + 0x3A0u ||
        !memory.Contains(descriptors, count * kDescriptorSize) ||
        !memory.Contains(rows, count * kLiveRowSize) ||
        (uint64_t(rows) + count * kLiveRowSize > levelData &&
         rows < uint64_t(descriptors) + count * kDescriptorSize)) return false;
    out = {levelData, descriptors, rows, count};
    return true;
}

inline void Write32(std::vector<uint8_t>& bytes, uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) {
        bytes.push_back(static_cast<uint8_t>(value));
        value >>= 8;
    }
}

// Revalidate the independent guest binding without reading any live
// objective counters or states. Both table identity and the ordered
// authored IDs must survive JNI preparation; this is not a writer lease.
template<class Memory>
bool BindingIdsStillCurrent(const Memory& memory,uint32_t world,uint8_t level,
                            uint8_t stage,const Table& table,
                            std::span<const uint8_t> ids) {
    if(table.count>kMaxRecords||ids.size()!=uint64_t(table.count)*8u)return false;
    Table current{};
    if(!ReadTable(memory,world,level,stage,current)||current!=table)return false;
    for(uint32_t i=0;i<table.count;++i){
        const uint32_t row=table.rows+i*kLiveRowSize;
        const uint32_t descriptor=table.descriptors+i*kDescriptorSize;
        if(memory.Read32(row)!=descriptor)return false;
        const uint32_t observed[]={memory.Read32(descriptor),memory.Read32(descriptor+4u)};
        const auto* first=ids.data()+i*8u;
        for(unsigned field=0;field<2u;++field)
            for(unsigned byte=0;byte<4u;++byte)
                if(first[field*4u+byte]!=static_cast<uint8_t>(observed[field]>>(byte*8u)))return false;
    }
    return ReadTable(memory,world,level,stage,current)&&current==table;
}

// Allocation-free exact readback of a previously validated detached state.
// Used both during capture and after JNI array preparation. The original
// table identity and every authored binding/value must still agree.
// This is a last observation, not an atomic lease through publication.
template<class Memory>
bool RecordsStillCurrent(const Memory& memory,uint32_t world,uint8_t level,
                         uint8_t stage,const Table& table,
                         std::span<const uint8_t> snapshot) {
    if(table.count>kMaxRecords||snapshot.size()!=uint64_t(table.count)*kWireRecordSize)return false;
    Table current{};
    if (!ReadTable(memory, world, level, stage, current) || current != table) return false;
    // Stable table addresses alone do not establish stable row values.
    // Re-observe all bindings and detached fields before publishing. This
    // rejects an observed in-place change, not an atomic lifetime proof.
    for (uint32_t i = 0; i < table.count; ++i) {
        const uint32_t row = table.rows + i * kLiveRowSize;
        const uint32_t descriptor = table.descriptors + i * kDescriptorSize;
        if (memory.Read32(row) != descriptor) return false;
        const uint32_t observed[] = {
            memory.Read32(descriptor), memory.Read32(descriptor + 4u),
            memory.Read32(row + 4u), memory.Read32(row + 8u)
        };
        const auto* first = snapshot.data() + i * kWireRecordSize;
        for (unsigned field = 0; field < 4u; ++field)
            for (unsigned byte = 0; byte < 4u; ++byte)
                if (first[field * 4u + byte] !=
                    static_cast<uint8_t>(observed[field] >> (byte * 8u))) return false;
    }
    if (!ReadTable(memory, world, level, stage, current) || current != table) return false;
    return true;
}

}  // namespace objective_source

// Independently bind the authored IDs before guest READY. This compact
// eight-byte-per-ID local payload deliberately contains NO counters or
// states. They may legitimately change while identity is stable; such a
// change must not permanently disable the optional objective channel.
// Preserve the same table, row bindings, unique nonzero IDs and reread
// checks as the full state capture. Never use network IDs for binding.
template<class Memory>
bool CaptureOriginalObjectiveBindingIds(const Memory& memory,uint32_t world,
                                        uint8_t level,uint8_t stage,
                                        std::vector<uint8_t>& idsOut,
                                        objective_source::Table* capturedTable=nullptr) {
    using namespace objective_source;
    Table table{};
    if(!ReadTable(memory,world,level,stage,table))return false;
    std::vector<uint64_t> ordered,unique;
    std::vector<uint8_t> bytes;
    ordered.reserve(table.count);
    bytes.reserve(table.count*8u);
    for(uint32_t i=0;i<table.count;++i){
        const uint32_t row=table.rows+i*kLiveRowSize;
        const uint32_t descriptor=table.descriptors+i*kDescriptorSize;
        if(memory.Read32(row)!=descriptor)return false;
        const uint32_t low=memory.Read32(descriptor),high=memory.Read32(descriptor+4u);
        if(!(low||high))return false;
        ordered.push_back(uint64_t(high)<<32u|low);
        Write32(bytes,low);Write32(bytes,high);
    }
    unique=ordered;
    std::sort(unique.begin(),unique.end());
    if(std::adjacent_find(unique.begin(),unique.end())!=unique.end())return false;
    if(!BindingIdsStillCurrent(memory,world,level,stage,table,bytes))return false;
    idsOut.swap(bytes);
    if(capturedTable)*capturedTable=table;
    return true;
}

// The caller supplies an independently matched original level and stage.
// Return only RoomObjectiveChunks values: authored ID bytes, counter, state.
// No native pointer or allocation index crosses the room boundary.
template<class Memory>
bool CaptureOriginalObjectiveRecords(const Memory& memory, uint32_t world,
                                     uint8_t level, uint8_t stage,
                                     std::vector<uint8_t>& records,
                                     objective_source::Table* capturedTable=nullptr) {
    using namespace objective_source;
    Table table{};
    if (!ReadTable(memory, world, level, stage, table)) return false;

    std::vector<uint8_t> snapshot;
    std::vector<uint64_t> ids;
    snapshot.reserve(table.count * kWireRecordSize);
    ids.reserve(table.count);
    for (uint32_t i = 0; i < table.count; ++i) {
        const uint32_t row = table.rows + i * kLiveRowSize;
        const uint32_t descriptor = table.descriptors + i * kDescriptorSize;
        if (memory.Read32(row) != descriptor) return false;
        const uint32_t low = memory.Read32(descriptor), high = memory.Read32(descriptor + 4u);
        const uint32_t counter = memory.Read32(row + 4u), state = memory.Read32(row + 8u);
        if (!(low || high) || counter > 65535u || state > 3u) return false;
        ids.push_back(uint64_t(high) << 32u | low);
        Write32(snapshot, low);
        Write32(snapshot, high);
        Write32(snapshot, counter);
        Write32(snapshot, state);
    }
    std::sort(ids.begin(), ids.end());
    if (std::adjacent_find(ids.begin(), ids.end()) != ids.end()) return false;

    if (!RecordsStillCurrent(memory,world,level,stage,table,snapshot)) return false;
    records.swap(snapshot);
    if(capturedTable)*capturedTable=table;
    return true;
}

// A naturally matching guest table needs no engine callback. Consume a
// host completion only after its exact Java sequence remains current and
// the complete independently captured local table still matches. No new
// transition is authorized and a failed check must not advance sequence.
template<class Memory,class JavaCurrent,class NativeCurrent>
bool ConfirmOriginalObjectiveConvergence(const Memory& memory,uint32_t world,
        uint8_t level,uint8_t stage,const objective_source::Table& expected,
        std::span<const uint8_t> remote,JavaCurrent&& javaCurrent,
        NativeCurrent&& nativeCurrent) noexcept {
    try {
        if(remote.size()!=uint64_t(expected.count)*objective_source::kWireRecordSize||
           !javaCurrent()||!nativeCurrent())return false;
        objective_source::Table before{},after{};
        std::vector<uint8_t> local;
        return objective_source::ReadTable(memory,world,level,stage,before)&&before==expected&&
               CaptureOriginalObjectiveRecords(memory,world,level,stage,local)&&
               std::equal(local.begin(),local.end(),remote.begin(),remote.end())&&
               objective_source::ReadTable(memory,world,level,stage,after)&&after==expected&&
               nativeCurrent();
    }catch(...){return false;}
}

struct OriginalObjectiveActivation {
    uint32_t ordinal = 0;
    uint32_t selectorLow = 0;
    uint32_t selectorHigh = 0;
};

// Match one state difference with unchanged authored identity and counter.
// Local comes from CaptureOriginalObjectiveRecords on the original thread.
// Remote is a complete current host snapshot, never an identity source.
namespace objective_source {
inline bool SelectOneStateTransition(std::span<const uint8_t> local,
                                     std::span<const uint8_t> remote,
                                     uint8_t from, uint8_t to,
                                     OriginalObjectiveActivation& out) noexcept {
    constexpr auto stride = objective_source::kWireRecordSize;
    if (local.size() != remote.size() || local.size() % stride ||
        local.size() / stride > objective_source::kMaxRecords) return false;
    OriginalObjectiveActivation selected{};
    bool found = false;
    for (size_t offset = 0; offset < local.size(); offset += stride) {
        const auto current = local.subspan(offset, stride);
        const auto host = remote.subspan(offset, stride);
        if (std::equal(current.begin(), current.end(), host.begin())) continue;
        if (found || current[12] != from || host[12] != to ||
            !std::equal(current.begin(), current.begin() + 12, host.begin()) ||
            !std::equal(current.begin() + 13, current.end(), host.begin() + 13)) return false;
        selected.ordinal = static_cast<uint32_t>(offset / stride);
        for (unsigned i = 0; i < 4; ++i) {
            selected.selectorLow |= uint32_t(current[i]) << (8 * i);
            selected.selectorHigh |= uint32_t(current[4 + i]) << (8 * i);
        }
        found = true;
    }
    if (!found) return false;
    out = selected;
    return true;
}
}  // namespace objective_source

inline bool SelectOriginalObjectiveActivation(std::span<const uint8_t> local,
                                              std::span<const uint8_t> remote,
                                              OriginalObjectiveActivation& out) noexcept {
    return objective_source::SelectOneStateTransition(local, remote, 0, 1, out);
}

template<class Memory>
bool SelectOriginalSimpleObjectiveCompletion(const Memory& memory, const objective_source::Table& table,
                                             std::span<const uint8_t> local,
                                             std::span<const uint8_t> remote,
                                             OriginalObjectiveActivation& out) noexcept {
    OriginalObjectiveActivation selected{};
    if (local.size() != uint64_t(table.count) * objective_source::kWireRecordSize ||
        !objective_source::SelectOneStateTransition(local, remote, 1, 3, selected)) return false;
    const uint32_t descriptor = table.descriptors + selected.ordinal * objective_source::kDescriptorSize;
    // 001BA430 completes threshold 1 without incrementing the row counter.
    // Other flags can request statistics and original scene/menu transitions.
    if (!memory.Contains(descriptor, objective_source::kDescriptorSize) ||
        memory.Read32(descriptor) != selected.selectorLow ||
        memory.Read32(descriptor + 4u) != selected.selectorHigh ||
        memory.Read8(descriptor + 0x14u) != 1u ||
        memory.Read8(descriptor + 0x15u) != 0u) return false;
    out = selected;
    return true;
}

// Revalidate the already prepared transition AFTER the final Java query.
// No new target selection is authorized: the exact table, selector, writer
// eligibility and completion parameter/context must still be current.
// Read-only, bounded by the existing table limit; not an atomic lifetime lease.
template<class Memory>
bool ConfirmOriginalObjectivePreparedState(const Memory& memory,uint32_t world,
        uint8_t level,uint8_t stage,const objective_source::Table& expected,
        std::span<const uint8_t> remote,const OriginalObjectiveActivation& selected,
        bool activation,uint32_t parameter,uint32_t preparedMenu) noexcept {
    try {
        objective_source::Table table{};
        std::vector<uint8_t> local;
        if(!objective_source::ReadTable(memory,world,level,stage,table)||table!=expected||
           !CaptureOriginalObjectiveRecords(memory,world,level,stage,local))return false;
        OriginalObjectiveActivation current{};
        if(!(activation?SelectOriginalObjectiveActivation(local,remote,current):
             SelectOriginalSimpleObjectiveCompletion(memory,table,local,remote,current))||
           current.ordinal!=selected.ordinal||current.selectorLow!=selected.selectorLow||
           current.selectorHigh!=selected.selectorHigh)return false;
        const uint32_t descriptor=table.descriptors+current.ordinal*objective_source::kDescriptorSize;
        if(activation){
            if(parameter!=1u||preparedMenu||(memory.Read8(descriptor+0x15u)&0x3Eu))
                return false;
        }else{
            constexpr uint32_t menuRoot=0x2D45F0u;
            if(!preparedMenu||!memory.Contains(menuRoot,4u)||
               memory.Read32(menuRoot)!=preparedMenu||
               !memory.Contains(preparedMenu,0x21074u)||
               memory.Read32(preparedMenu+0x21070u)!=preparedMenu+0x20F78u||
               memory.Read32(descriptor+0x10u)!=parameter)return false;
        }
        objective_source::Table finalTable{};
        return objective_source::ReadTable(memory,world,level,stage,finalTable)&&
               finalTable==expected;
    }catch(...){return false;}
}

}  // namespace blackcoop
