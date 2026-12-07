// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Authenticated ORIGINAL HUMAN INPUT: bounded native game-thread inbox.
// This is a transport -> game-thread bridge, NOT gameplay/actor integration.
// Never turn a network command into a bot AI command or original guest write.
#pragma once
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <thread>

namespace blackcoop {
struct TrustedHumanCommand {
    uint8_t peer=0;
    uint32_t sequence=0,sceneEpoch=0;
    int16_t x=0,y=0,yaw=0;
    uint8_t flags=0;
    int16_t lookX=0,lookY=0;
};
class OriginalHostHumanInbox final {
    using Clock=std::chrono::steady_clock;
    static constexpr size_t kMaxPeers=3;
    static constexpr uint32_t kExpiryPolls=3;
    static constexpr auto kExpiryTime=std::chrono::milliseconds(75);
    static constexpr int32_t kMaxReceiveBudgetMs=250;
    std::array<TrustedHumanCommand,5> commands_{};
    std::array<uint32_t,5> lastSequence_{};
    std::array<uint32_t,5> lastPoll_{};
    std::array<Clock::time_point,5> acceptedAt_{},receiveDeadline_{};
    uint32_t epoch_=0,polls_=0;
    std::thread::id owner_{};
    bool owned_=false;
    bool onOwner()const noexcept{
        return !owned_||owner_==std::this_thread::get_id();
    }
public:
    static constexpr size_t kFieldsPerPeer=9,kMaxFrame=2+kMaxPeers*kFieldsPerPeer;
    // Java supplies [committed sceneEpoch, count, 9 fields/peer].
    // Each row = [authenticated story player slot, sequence, moveX, moveY, yaw,
    //            fire|jump bits, right stick X, right stick Y, remaining receive ms].
    // -1 = expired latest input. No positive deadline is assigned to it.
    // [0,0] proves "not in committed game" and purges stale commands.
    // [epoch,0] retains prior state only for bounded poll and clock freshness.
    // NEVER assume Java has proved BLACK game scene loaded: the producing
    // network/story bridge is only valid after its own real COMMIT.
    unsigned Ingest(const int32_t* data,size_t length,
                    Clock::time_point now=Clock::now())noexcept{
        return Ingest(data,length,now,now);
    }
    // JNI began at queryStarted. Starting the Java duration there rather
    // than after JNI returns conservatively includes the bridge delay.
    unsigned Ingest(const int32_t* data,size_t length,Clock::time_point now,
                    Clock::time_point queryStarted)noexcept{
        return Ingest(data,length,now,queryStarted,[now]()noexcept{return now;});
    }
    // Use the final clock after decoding, without renewing either the
    // Java receive deadline or the independent 75ms local hold duration.
    template<class FinalClock>
    unsigned Ingest(const int32_t* data,size_t length,Clock::time_point now,
                    Clock::time_point queryStarted,FinalClock&& finalClock)noexcept{
        if(!onOwner())return 0;
        // A malformed bridge reply is not a valid idle poll. Neutralize
        // previously held commands but keep the accepted epoch/watermarks.
        const auto invalid=[this]()noexcept->unsigned{ClearCommands();return 0;};
        if(!data||length<2||length>kMaxFrame)return invalid();
        if(now<queryStarted)return invalid();
        const int32_t rawEpoch=data[0],count=data[1];
        if(rawEpoch==0&&count==0&&length==2){
            Reset();
            return 0;
        }
        if(rawEpoch<=0||count<0||count>static_cast<int32_t>(kMaxPeers)||
           length!=2u+static_cast<size_t>(count)*kFieldsPerPeer)return invalid();
        std::array<TrustedHumanCommand,kMaxPeers> pending{};
        std::array<int32_t,kMaxPeers> budgets{};
        uint8_t prev=1;
        for(int i=0;i<count;++i){
            const int32_t* row=data+2+i*kFieldsPerPeer;
            const int32_t id=row[0],sequence=row[1],x=row[2],y=row[3],yaw=row[4],flags=row[5];
            if(id<=prev||id>4||sequence<=0||
               x< -1000||x>1000||y< -1000||y>1000||
               yaw< -18000||yaw>18000||flags<0||flags>3||
               row[6]<-32768||row[6]>32767||row[7]<-32768||row[7]>32767||
               row[8]<-1||row[8]>kMaxReceiveBudgetMs)return invalid();
            budgets[static_cast<size_t>(i)]=row[8];
            prev=static_cast<uint8_t>(id);
            pending[static_cast<size_t>(i)]={
                static_cast<uint8_t>(id),static_cast<uint32_t>(sequence),
                static_cast<uint32_t>(rawEpoch),static_cast<int16_t>(x),
                static_cast<int16_t>(y),static_cast<int16_t>(yaw),
                static_cast<uint8_t>(flags),static_cast<int16_t>(row[6]),
                static_cast<int16_t>(row[7])};
        }
        const auto checkedAt=finalClock();
        if(checkedAt<now)return invalid();
        if(!owned_){owner_=std::this_thread::get_id();owned_=true;}
        const uint32_t epoch=static_cast<uint32_t>(rawEpoch);
        // Delayed authenticated packets from an older room story must never
        // resurrect an old player or FIRE input in the active game epoch.
        // A deliberate room Reset() is required before accepting a new lower
        // epoch in a fresh authenticated session.
        if(epoch_&&epoch<epoch_)return 0;
        if(epoch_!=epoch){
            ClearCommands();
            epoch_=epoch;lastSequence_={};polls_=0;
        }
        // Integer overflow cannot revalidate expired inputs.
        if(++polls_==0){
            polls_=1;ClearCommands();
        }
        unsigned accepted=0;
        for(int i=0;i<count;++i){
            const auto& cmd=pending[static_cast<size_t>(i)];
            if(cmd.sequence<=lastSequence_[cmd.peer])continue;
            lastSequence_[cmd.peer]=cmd.sequence;
            const int32_t remaining=budgets[static_cast<size_t>(i)];
            // A newer expired observation replaces the prior command with
            // absence, never resurrects it or resets the sequence watermark.
            if(remaining<0||checkedAt-queryStarted>std::chrono::milliseconds(remaining)||
               checkedAt-now>kExpiryTime){
                commands_[cmd.peer]={};lastPoll_[cmd.peer]=0;
                acceptedAt_[cmd.peer]={};receiveDeadline_[cmd.peer]={};
                continue;
            }
            commands_[cmd.peer]=cmd;
            lastPoll_[cmd.peer]=polls_;
            acceptedAt_[cmd.peer]=now;
            receiveDeadline_[cmd.peer]=queryStarted+std::chrono::milliseconds(remaining);
            ++accepted;
        }
        return accepted;
    }
    bool Fresh(uint8_t peer,TrustedHumanCommand& out,
               Clock::time_point now=Clock::now())const noexcept{
        if(!owned_||!onOwner()||peer<2||peer>4||!epoch_||
           !commands_[peer].sequence||!lastPoll_[peer]||
           polls_<lastPoll_[peer]||polls_-lastPoll_[peer]>kExpiryPolls||
           now<acceptedAt_[peer]||now-acceptedAt_[peer]>kExpiryTime||
           now>receiveDeadline_[peer])return false;
        out=commands_[peer];
        return true;
    }
    bool Reset()noexcept{
        if(!onOwner())return false;
        ClearCommands();
        epoch_=polls_=0;lastSequence_={};
        return true;
    }
    // Neutralize on a bridge failure without authorizing replay or epoch rollback.
    void ClearCommands()noexcept{
        if(!onOwner())return;
        commands_={};lastPoll_={};acceptedAt_={};receiveDeadline_={};
    }
    uint32_t Epoch()const noexcept{return onOwner()?epoch_:0;}
};
} // namespace blackcoop
