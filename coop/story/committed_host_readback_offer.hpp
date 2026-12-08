// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Staged publication handoff, NOT RoomTls or the production world sequencer.
#pragma once
#include "host_readback_perspectives.hpp"

namespace bo_story {
struct HostReadbackPublication {
    HostReadbackPerspectives views{};
    uint64_t nativeScene=0,capturedAtMs=0;
    uint32_t rosterRevision=0;
};
// One instance belongs to one independently verified native/committed
// source lifetime and one staged publication stream. Do not install it
// beside an existing live sequencer. No implicit reset or native teardown.
// Sink must synchronously copy the detached offer, check its exact live
// scope and original capture age at acceptance, and report true only if
// it actually accepts that sequence. No delivery or guest receipt implied.
class CommittedHostReadbackOffer final {
    const std::thread::id owner_=std::this_thread::get_id();
    const HostMissionBarrier* mission_=nullptr;
    MissionTicket ticket_{};
    uint64_t scene_=0,lastCapture_=0;
    uint32_t revision_=0,lastAttempt_=0,tick_=0;
    bool offering_=false;
public:
    uint32_t AcceptedTick()const noexcept{
        return owner_==std::this_thread::get_id()?tick_:0;
    }
    template<class Current,class Clock,class Sink>
    std::optional<HostReadbackPublication> Offer(
        const HostMissionBarrier& mission,const MissionTicket& selected,
        const CommittedHostWorldReadback& captured,uint64_t capturedAtMs,
        Current&& current,Clock&& clock,Sink&& sink)noexcept{
        if(owner_!=std::this_thread::get_id()||offering_)return std::nullopt;
        offering_=true;
        struct Guard {bool& active;~Guard(){active=false;}} guard{offering_};
        const auto ticket=selected;
        const auto readback=captured;
        auto scopeCurrent=[&]()noexcept{
            return ticket==selected&&mission.MatchesCommitted(ticket)&&
                current(ticket,readback.nativeScene,readback.originalFrame,
                        readback.rosterRevision);
        };
        if(!capturedAtMs||readback.ticket!=ticket||!readback.nativeScene||
           !readback.originalFrame||!readback.rosterRevision||!scopeCurrent()||
           tick_>=uint32_t(std::numeric_limits<int32_t>::max()))
            return std::nullopt;
        if(mission_&&(mission_!=&mission||ticket_!=ticket||
           scene_!=readback.nativeScene||revision_!=readback.rosterRevision||
           readback.originalFrame<=lastAttempt_||capturedAtMs<lastCapture_))
            return std::nullopt;
        const auto projected=BuildHostReadbackPerspectives(readback,tick_+1);
        if(!projected)return std::nullopt;
        const HostReadbackPublication offer{*projected,readback.nativeScene,
            capturedAtMs,readback.rosterRevision};
        if(!scopeCurrent())return std::nullopt;
        const uint64_t checkedAt=clock();
        // Same 350ms original host world age as the existing queue
        // contract. This does not replace the sink's final clock check.
        if(checkedAt<capturedAtMs||checkedAt-capturedAtMs>350u||
           ticket!=selected||!mission.MatchesCommitted(ticket))
            return std::nullopt;
        mission_=&mission;ticket_=ticket;scene_=readback.nativeScene;
        revision_=readback.rosterRevision;lastAttempt_=readback.originalFrame;
        lastCapture_=capturedAtMs;
        if(!sink(offer))return std::nullopt; // no tick owned; no same-frame retry
        tick_=offer.views.wireTick;
        // An accepted offer owns its sequence even if the local scope
        // retires before returning. Never expose it as current in that case.
        if(!scopeCurrent())return std::nullopt;
        return offer;
    }
};
} // namespace bo_story
