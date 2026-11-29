// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <cstdint>
#include <mutex>
#include <thread>

namespace natural_sound_init {
// Event ordinals below are NOT allocation generations or lifetime proofs.
struct Report {
    unsigned helpers=0, uniqueVoice=0, uniqueParams=0, uniqueMap=0;
    unsigned nullResources=0, duplicateSlots=0, duplicateResources=0;
    unsigned priorEpochMatches=0, invalid=0;
    bool completed=false, rootSame=false, ledgerPresent=false, ledgerSame=false;
    bool rootLifetimeProven=false; // Deliberately never promoted.
};
struct Call {
    unsigned epoch=0, index=37;
    std::array<uint32_t,3> outputs{};
};
class Audit {
    struct Epoch {
        uint32_t root=0, manager=0;
        uint64_t ledger=0;
        std::thread::id thread{};
        std::array<std::array<uint32_t,3>,37> resources{};
        std::array<bool,37> seen{}, pending{};
        Report report{};
    };
    std::mutex mutex_;
    std::array<Epoch,4> epochs_{};
    unsigned used_=0, active_=0;
public:
    unsigned Begin(uint32_t root, uint32_t manager, uint64_t ledger) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (active_) { ++epochs_[active_-1].report.invalid; return 0; }
        if (used_==epochs_.size()) return 0;
        Epoch& e=epochs_[used_++];
        e.root=root; e.manager=manager; e.ledger=ledger;
        e.thread=std::this_thread::get_id();
        e.report.ledgerPresent=ledger!=0;
        if (!root || root>UINT32_MAX-0xD3F8u || manager!=root+0xB308u)
            ++e.report.invalid;
        active_=used_;
        return active_;
    }
    Call Before(const std::array<uint32_t,3>& outputs, uint32_t map) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!active_) return {};
        Epoch& e=epochs_[active_-1];
        if (e.thread!=std::this_thread::get_id()) {
            ++e.report.invalid; return {};
        }
        const uint32_t first=e.manager+0x1238u;
        if (outputs[0]<first || (outputs[0]-first)%0x54u) {
            ++e.report.invalid; return {};
        }
        const unsigned index=(outputs[0]-first)/0x54u;
        if (index>=37 || outputs[1]!=outputs[0]+4 ||
            outputs[2]!=outputs[0]+8 || map!=outputs[0]+12) {
            ++e.report.invalid; return {};
        }
        if (e.seen[index] || e.pending[index]) {
            ++e.report.duplicateSlots; ++e.report.invalid; return {};
        }
        e.pending[index]=true;
        return {active_,index,outputs};
    }
    template<class IO> void After(Call call, IO& io) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!call.epoch) return;
        if (call.epoch!=active_ || call.index>=37) return;
        Epoch& e=epochs_[active_-1];
        if (e.thread!=std::this_thread::get_id() || !e.pending[call.index]) {
            ++e.report.invalid; return;
        }
        e.pending[call.index]=false;
        std::array<uint32_t,3> values{};
        for (unsigned role=0;role<3;++role)
            if (!io.Read32(call.outputs[role],values[role])) {
                ++e.report.invalid; return; // No partial result retained.
            }
        for (unsigned role=0;role<3;++role) {
            if (!values[role]) { ++e.report.nullResources; continue; }
            bool duplicate=false;
            for (unsigned i=0;i<37;++i)
                if (e.seen[i] && e.resources[i][role]==values[role]) duplicate=true;
            if (duplicate) ++e.report.duplicateResources;
            else {
                if (role==0) ++e.report.uniqueVoice;
                if (role==1) ++e.report.uniqueParams;
                if (role==2) ++e.report.uniqueMap;
            }
            // Compare only same-role handles: namespaces may legitimately overlap.
            // Prior event equality is NOT proof of simultaneous ownership/alias.
            for (unsigned epoch=0;epoch+1<active_;++epoch)
                for (unsigned i=0;i<37;++i)
                    if (epochs_[epoch].seen[i] &&
                        epochs_[epoch].resources[i][role]==values[role])
                        ++e.report.priorEpochMatches;
        }
        e.resources[call.index]=values; e.seen[call.index]=true;
        ++e.report.helpers;
    }
    Report End(unsigned ticket, uint32_t root, uint64_t ledger, bool returned) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!ticket || ticket!=active_) return {};
        Epoch& e=epochs_[active_-1];
        if (e.thread!=std::this_thread::get_id()) {
            ++e.report.invalid; return {}; // Do not let foreign thread end it.
        }
        e.report.completed=returned;
        e.report.rootSame=e.root==root && root!=0;
        e.report.ledgerSame=e.ledger!=0 && e.ledger==ledger;
        for (bool pending:e.pending) if (pending) ++e.report.invalid;
        if (!returned || !e.report.rootSame) ++e.report.invalid;
        active_=0;
        return e.report;
    }
};
}
