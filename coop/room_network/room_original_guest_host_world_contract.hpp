// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Guest-source verified HOST-only value snapshot, consumed on ORIGINAL game
// thread. NEVER an actor pointer, NPC brain, render command, READY or COMMIT.
#pragma once
#include "room_original_guest_launch_match_contract.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <thread>
namespace blackcoop {
struct OriginalHostAvatar{
    uint8_t id=0;
    int32_t x=0,y=0,z=0,yaw=0,flags=0;
    bool operator==(const OriginalHostAvatar&)const noexcept=default;
};
class OriginalGuestHostWorldInbox final {
    static constexpr uint64_t kFreshMs=350;
    static constexpr int32_t kMaxCm=20000000;
    std::array<OriginalHostAvatar,5> actors_{};
    std::thread::id owner_{};
    bool bound_=false;
    uint32_t scene_=0,tick_=0,self_=0;
    uint64_t lastAt_=0;
    // Scoped acceptance time is a watermark, separate from availability.
    // An unavailable read can hide values without forgetting clock order.
    uint64_t scopedAcceptedAt_=0;
    uint32_t freshBudget_=static_cast<uint32_t>(kFreshMs);
    OriginalGuestLaunchMatchKey sourceScope_{};
    bool onOwner()const noexcept{
        return !bound_||std::this_thread::get_id()==owner_;
    }
public:
    // Layout [sceneEpoch,tick,localGuestId,count, (id,xCm,yCm,zCm,yaw,flags)*count]
    // [0,0,0,0] means the real story/host snapshot is no longer available.
    bool Ingest(const int32_t* data,size_t n,uint64_t nowMs)noexcept{
        if(!onOwner()||!data||n<4||n>28)return false;
        if(n==4&&data[0]==0&&data[1]==0&&data[2]==0&&data[3]==0){
            Clear();return false;
        }
        const int32_t epoch=data[0],tick=data[1],self=data[2],count=data[3];
        if(epoch<=0||tick<=0||self<2||self>4||count<2||count>4||
           n!=4u+static_cast<size_t>(count)*6u||!nowMs)return false;
        if(scene_&&static_cast<uint32_t>(epoch)<scene_)return false;
        std::array<OriginalHostAvatar,5> incoming{};
        int prev=0;
        bool hasSelf=false;
        for(int i=0;i<count;i++){
            const int32_t* p=data+4+i*6;
            if(p[0]<=prev||p[0]>4||p[1]< -kMaxCm||p[1]>kMaxCm||
               p[2]< -kMaxCm||p[2]>kMaxCm||p[3]< -kMaxCm||p[3]>kMaxCm||
               p[4]< -18000||p[4]>18000||p[5]<0||p[5]>3)
                return false;
            prev=p[0];
            if(p[0]==self)hasSelf=true;
            incoming[static_cast<size_t>(p[0])]={
                static_cast<uint8_t>(p[0]),p[1],p[2],p[3],p[4],p[5]};
        }
        if(!hasSelf||incoming[1].id!=1)return false;
        if(!bound_){owner_=std::this_thread::get_id();bound_=true;}
        if(scene_!=0&&(scene_!=static_cast<uint32_t>(epoch)||
                       self_!=static_cast<uint32_t>(self))){
            actors_={};tick_=0;lastAt_=0;
        }
        if(scene_==static_cast<uint32_t>(epoch)&&
           self_==static_cast<uint32_t>(self)&&
           (static_cast<uint32_t>(tick)<=tick_||nowMs<lastAt_))
            return false;
        scene_=static_cast<uint32_t>(epoch);
        self_=static_cast<uint32_t>(self);
        tick_=static_cast<uint32_t>(tick);
        lastAt_=nowMs;freshBudget_=static_cast<uint32_t>(kFreshMs);
        actors_=incoming;
        scopedAcceptedAt_=0;
        sourceScope_={}; // raw test/transport input cannot prove a local scope
        return true;
    }
    template<class Clock>
    bool IngestScoped(const OriginalGuestLaunchMatchKey& scope,
                      const int32_t* data,size_t n,uint64_t now,
                      uint32_t remainingMs,Clock&& clock)noexcept{
        if(!onOwner())return false;
        // Parse the complete scoped JNI sample in detached storage. Only
        // an exact duplicate may retain live values. Preserve the previous
        // signed scope/tick/time as watermarks on invalid evidence; a subsequent
        // duplicate cannot make the revoked values available again.
        const auto reject=[&]()noexcept{lastAt_=0;return false;};
        if(remainingMs>kFreshMs||!ValidOriginalGuestCanonicalScope(scope)||!data||n<4||
           data[0]<=0||static_cast<uint32_t>(data[0])!=scope.sceneEpoch||
           data[2]!=scope.selfSlot)return reject();
        OriginalGuestHostWorldInbox candidate;
        if(!candidate.Ingest(data,n,now))return reject();
        // No incomplete or extra roster may enter the scoped inbox or
        // consume a tick. The later application barrier remains independent.
        if(candidate.PlayerMask(now)!=scope.participants)return reject();
        // JNI and detached decoding spend the original receive budget.
        // Reject expiry/rollback before committing a tick or live values.
        const uint64_t checkedAt=clock();
        if(checkedAt<now||checkedAt-now>remainingMs)return reject();
        if(SameOriginalGuestCanonicalScope(scope,sourceScope_)){
            if(candidate.tick_<tick_||now<scopedAcceptedAt_)return reject();
            if(candidate.tick_==tick_){
                if(candidate.actors_!=actors_)return reject();
                return false; // exact duplicate never renews or revives values
            }
        }
        candidate.sourceScope_=scope;candidate.freshBudget_=remainingMs;
        candidate.scopedAcceptedAt_=now;
        *this=candidate;return true;
    }
    // Fixed-time adapter for source fixtures; live JNI supplies a fresh clock.
    bool IngestScoped(const OriginalGuestLaunchMatchKey& scope,
                      const int32_t* data,size_t n,uint64_t now,
                      uint32_t remainingMs=static_cast<uint32_t>(kFreshMs))noexcept{
        return IngestScoped(scope,data,n,now,remainingMs,[now]()noexcept{return now;});
    }
    bool MatchesSourceScope(const OriginalGuestLaunchMatchKey& scope)const noexcept{
        return onOwner()&&lastAt_&&ValidOriginalGuestCanonicalScope(scope)&&
               SameOriginalGuestCanonicalScope(sourceScope_,scope);
    }
    // Exact accepted frame, including its original receive budget. A
    // detached copy must not borrow another frame's renewed quorum.
    bool SameAcceptedFrame(const OriginalGuestHostWorldInbox& captured,uint64_t now)const noexcept{
        return Fresh(now)&&captured.Fresh(now)&&scene_==captured.scene_&&
            tick_==captured.tick_&&self_==captured.self_&&lastAt_==captured.lastAt_&&
            freshBudget_==captured.freshBudget_&&
            SameOriginalGuestCanonicalScope(sourceScope_,captured.sourceScope_)&&
            actors_==captured.actors_;
    }
    bool ReadRemote(uint8_t id,uint64_t nowMs,OriginalHostAvatar& out)const noexcept{
        if(!bound_||!onOwner()||!scene_||!tick_||!lastAt_||
           id<1||id>4||id==self_||actors_[id].id!=id||
           nowMs<lastAt_||nowMs-lastAt_>freshBudget_)
            return false;
        out=actors_[id];return true;
    }
    // An unavailable JNI read is not evidence of a new signed ticket.
    // Hide values but retain exact scope, last accepted tick and time.
    void InvalidateValues()noexcept{
        if(onOwner())lastAt_=0;
    }
    bool Clear()noexcept{
        if(!onOwner())return false;
        actors_={};scene_=tick_=self_=0;lastAt_=scopedAcceptedAt_=0;
        freshBudget_=static_cast<uint32_t>(kFreshMs);sourceScope_={};return true;
    }
    uint32_t Scene()const noexcept{return onOwner()?scene_:0;}
    uint32_t Self()const noexcept{return onOwner()?self_:0;}
    uint32_t Tick()const noexcept{return onOwner()?tick_:0;}
    bool Fresh(uint64_t now)const noexcept{
        return onOwner()&&bound_&&scene_&&tick_&&lastAt_&&
          now>=lastAt_&&now-lastAt_<=freshBudget_;
    }
    bool HasPlayer(uint8_t id,uint64_t now)const noexcept{
        return Fresh(now)&&id>=1&&id<=4&&actors_[id].id==id;
    }
    // Exact set of host-authenticated humans from the latest original
    // scene snapshot. An extra, unrostered avatar cannot be drawn as a
    // valid participant; a missing member cannot silently be ignored.
    uint8_t PlayerMask(uint64_t now)const noexcept{
        if(!Fresh(now))return 0u;
        uint8_t mask=0;
        for(uint8_t id=1;id<=4;id++)
            if(actors_[id].id==id)
                mask=static_cast<uint8_t>(mask|(1u<<(id-1u)));
        return mask;
    }
};
} // namespace blackcoop
