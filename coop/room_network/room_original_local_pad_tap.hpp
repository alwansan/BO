// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Captures the ALREADY POLLED port-0 Xbox report AFTER Android touch::Apply.
// Source: RanggaCasper/Black-Android@f3754d6 native/input.cpp::Poll.
// Never poll input::Poll twice; no guest memory writes and no original NPC AI.
#pragma once
#include <cstdint>
#include <mutex>
#include "room_original_guest_pad_contract.hpp"
#include "room_original_guest_launch_match_contract.hpp"
namespace blackcoop {
struct OriginalLocalPadFrame {
    bool connected=false;
    bool fromTouch=false; // touch controls changed the original composite pad
    int16_t lx=0,ly=0;
    uint8_t a=0,rightTrigger=0;
    int16_t rx=0,ry=0;
    // Derived only by a qualified read of the same locked capture.
    uint32_t ageMs=0;
};
class OriginalLocalPadTap final {
    mutable std::mutex lock_;
    OriginalLocalPadFrame frame_{};
    uint64_t timestamp_=0,serial_=0,captureFloor_=0;
    static constexpr uint64_t kFreshMs=250;
public:
    // Keep all axes, buttons and the timestamp in the same report.
    void Capture(OriginalLocalPadFrame sample,uint64_t nowMs)noexcept {
        std::lock_guard guard(lock_);
        // A delayed capture must not replace a newer release (or renew
        // held controls). Zero/rollback invalidates the visible report,
        // not the high-water timestamp. After invalidation require a
        // strictly later capture before restoring controls. Ordinary
        // same-millisecond captures remain ordered by this lock/serial.
        if(!nowMs||nowMs<captureFloor_||
           (!timestamp_&&nowMs==captureFloor_)||serial_==UINT64_MAX){
            frame_={};timestamp_=0;return;
        }
        ++serial_;
        sample.ageMs=0;
        frame_=sample;
        timestamp_=captureFloor_=nowMs;
    }
    OriginalLocalPadFrame Read(uint64_t nowMs)const noexcept {
        return ReadAfter(nowMs,0,0);
    }
    uint64_t CaptureSerial()const noexcept {
        std::lock_guard guard(lock_);
        return serial_;
    }
    OriginalLocalPadFrame ReadAfter(uint64_t nowMs,uint64_t afterMs,
                                    uint64_t afterSerial)const noexcept {
        std::lock_guard guard(lock_);
        if(!timestamp_||serial_<=afterSerial||timestamp_<=afterMs||nowMs<timestamp_||
           nowMs-timestamp_>kFreshMs)return {};
        auto sample=frame_;
        sample.ageMs=static_cast<uint32_t>(nowMs-timestamp_);
        return sample;
    }
    void Reset()noexcept{
        std::lock_guard guard(lock_);
        frame_={};
        // Explicit value reset does not authorize an older capture.
        timestamp_=0;
    }
};
// Game-thread-only value gate. A new qualified original scene must see
// a port-0 report strictly after its qualification, never a cached report
// from a preceding scene. These bits describe button intent, not shots,
// jumping physics, hits or an original remote actor.
class OriginalScenePadReportGate final {
    uint32_t episode_=0,world_=0;
    int32_t level_=-1,stage_=-1;
    uint64_t floor_=0,last_=0,serialFloor_=0;
public:
    OriginalLocalPadFrame Observe(const OriginalLocalPadTap& tap,bool qualified,
                    uint32_t episode,uint32_t world,int32_t level,
                    int32_t stage,uint64_t nowMs)noexcept {
        if(!qualified||!episode||!world||level<0||level>7||
           stage<0||stage>15||!nowMs){
            *this={};return {};
        }
        if(episode_!=episode||world_!=world||level_!=level||stage_!=stage||
           nowMs<last_){
            episode_=episode;world_=world;level_=level;stage_=stage;
            floor_=last_=nowMs;
            serialFloor_=tap.CaptureSerial();return {};
        }
        last_=nowMs;
        return tap.ReadAfter(nowMs,floor_,serialFloor_);
    }
};
// Guest publication needs the exact signed launch in addition to the
// local scene. A cached report from a previously qualified ticket must
// not acquire a new transport sequence in a replacement ticket.
// Host's local-only visual intent keeps its separate existing gate.
class OriginalGuestScopedPadReportGate final {
    OriginalGuestLaunchMatchKey key_{};
    OriginalScenePadReportGate reports_;
public:
    void Reset()noexcept{key_={};reports_={};}
    OriginalLocalPadFrame Observe(const OriginalLocalPadTap& tap,bool qualified,
            const OriginalGuestLaunchMatchKey& key,uint32_t world,uint64_t nowMs)noexcept{
        if(!qualified||!ValidOriginalGuestCanonicalScope(key)||!world||!nowMs){
            Reset();return {};
        }
        if(!SameOriginalGuestCanonicalScope(key_,key)){
            Reset();key_=key;
        }
        return reports_.Observe(tap,true,key.originalEpisode,world,
                                key.level,key.stage,nowMs);
    }
};
inline OriginalGuestScopedPadReportGate& OriginalGuestPadReports()noexcept{
    static thread_local OriginalGuestScopedPadReportGate reports;
    return reports;
}
class OriginalScenePadIntent final {
    OriginalScenePadReportGate reports_;
public:
    int32_t Observe(const OriginalLocalPadTap& tap,bool qualified,
                    uint32_t episode,uint32_t world,int32_t level,
                    int32_t stage,uint64_t nowMs)noexcept {
        const auto report=reports_.Observe(tap,qualified,episode,world,level,stage,nowMs);
        const auto command=QuantizeOriginalGuestPad(report.connected,report.lx,
            report.ly,report.a,report.rightTrigger);
        return (command.fire?1:0)|(command.jump?2:0);
    }
};
inline OriginalLocalPadTap& LocalPadTap()noexcept{
    static OriginalLocalPadTap tap;
    return tap;
}
} // namespace blackcoop
