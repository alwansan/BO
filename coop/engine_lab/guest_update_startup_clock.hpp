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
public:
    bool Begin(bool eligible,bool running){
        std::lock_guard<std::mutex> lock(mutex_);
        const auto thread=std::this_thread::get_id();
        if(owner_==std::thread::id{})owner_=thread;
        if(poisoned_||owner_!=thread||active_){
            poisoned_=true;bits_=0;return false;
        }
        active_=true;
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
        if(owner_!=std::this_thread::get_id()){
            poisoned_=true;bits_=0;return 0;
        }
        return active_&&!poisoned_?bits_:0;
    }
};
}
