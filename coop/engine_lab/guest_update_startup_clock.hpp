// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "guest_lab_startup_pad.hpp"
#include <mutex>
#include <thread>
namespace blackcoop {
// Input coherence only, never frame ordinal, lifetime, readiness or authority.
class GuestUpdateStartupClock final {
    std::mutex mutex_;
    std::thread::id owner_{};
    GuestLabStartupPad plan_;
    bool active_=false,poisoned_=false;
    unsigned bits_=0;
    unsigned intervals_=0,eligibleIntervals_=0,insideReads_=0,outsideReads_=0;
    void (*report_)(const char*,unsigned);
    void Observe(const char* category,unsigned& count){
        if(count<1024u){
            ++count;
            if(report_&&(count&(count-1u))==0u)report_(category,count);
        }
    }
public:
    explicit GuestUpdateStartupClock(void (*report)(const char*,unsigned)=nullptr)
        : report_(report) {}
    template <typename Sample>
    bool Begin(Sample sample){
        std::lock_guard<std::mutex> lock(mutex_);
        const auto thread=std::this_thread::get_id();
        if(owner_==std::thread::id{})owner_=thread;
        if(poisoned_||owner_!=thread||active_){
            poisoned_=true;bits_=0;return false;
        }
        const auto [eligible,running]=sample();
        active_=true;
        Observe("interval",intervals_);
        if(eligible&&!running)Observe("eligible",eligibleIntervals_);
        const auto pulse=plan_.Next(running,eligible);
        bits_=unsigned(pulse.a)|(unsigned(pulse.start)<<1);
        return true;
    }
    void End(){
        std::lock_guard<std::mutex> lock(mutex_);
        if(owner_!=std::this_thread::get_id()||!active_)poisoned_=true;
        active_=false;bits_=0;
    }
    unsigned Read(int port){
        std::lock_guard<std::mutex> lock(mutex_);
        if(port!=0)return 0;
        if(!active_){
            Observe("pollOutside",outsideReads_);
            return 0;
        }
        if(owner_!=std::this_thread::get_id()){
            poisoned_=true;bits_=0;return 0;
        }
        Observe("pollInside",insideReads_);
        return !poisoned_?bits_:0;
    }
};
}
