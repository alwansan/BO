// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Detached guest display composition only; not an engine draw permit.
// Keep the original shortened JNI budget of EACH accepted source endpoint.
// No changes to inbox, barrier, gate, or transport admission.
#pragma once
#include "guest_committed_puppet_values.hpp"
#include "../bridge/puppet_display_sample.hpp"

namespace bo_story {
class GuestCommittedDisplaySampler final {
    const std::thread::id owner_=std::this_thread::get_id();
    MissionTicket ticket_{};
    blackcoop::OriginalGuestLaunchMatchKey key_{};
    uint64_t scene_=0,lifetime_=0,latestReceipt_=0,previousReceipt_=0;
    blackcoop::OriginalGuestHostWorldInbox latest_{},previous_{};
    void Forget()noexcept{
        ticket_={};key_={};scene_=lifetime_=latestReceipt_=previousReceipt_=0;
        latest_={};previous_={};
    }
public:
    // Poll on the owner thread; null current source clears continuity.
    // localLifetime is independently selected, not inferred from a packet.
    // Retained inbox copies cannot renew their original receive budgets.
    bool Poll(const GuestMissionBarrier& mission,const MissionTicket& ticket,
        const blackcoop::OriginalGuestLaunchMatchKey& key,uint64_t scene,uint64_t localLifetime,
        const blackcoop::OriginalGuestCanonicalSourceBarrier& barrier,
        const blackcoop::OriginalGuestHostWorldInbox& players,
        const blackcoop::OriginalGuestHostNpcInbox& npcs,
        bo_bridge::OriginalPuppetCanonicalPoseGate& gate,
        const std::array<bo_bridge::OriginalBotSlotSource,bo_bridge::kOriginalBotPoolSlots>& pool,
        const std::array<uint64_t,5>& generations,bool loaded,bool committed,
        uint64_t target,uint64_t now,bo_bridge::PuppetDisplaySample& out)noexcept{
        using namespace blackcoop;
        using namespace bo_bridge;
        if(owner_!=std::this_thread::get_id()||target>now)return false;
        out={};
        const auto current=ReadCommittedGuestPuppetValues(mission,ticket,key,scene,
            barrier,players,npcs,gate,pool,generations,loaded,committed,now);
        if(!current||!localLifetime){Forget();return true;}
        if(ticket_!=ticket||!SameOriginalGuestCanonicalScope(key_,key)||
           scene_!=scene||lifetime_!=localLifetime){
            Forget();ticket_=ticket;key_=key;scene_=scene;lifetime_=localLifetime;
        }
        if(!latest_.SameAcceptedFrame(players,now)||latestReceipt_!=current->receiptMs){
            if(latest_.Fresh(now)&&latest_.MatchesSourceScope(key)&&
               latest_.Tick()<players.Tick()){
                previous_=latest_;previousReceipt_=latestReceipt_;
            }else{previous_={};previousReceipt_=0;}
            latest_=players;latestReceipt_=current->receiptMs;
        }
        PuppetPoseWindow window{};
        if(!gate.ReadPinnedPoseWindow(ticket.scene_epoch,ticket.nonce,key.selfSlot,
            ticket.participants,loaded,committed,pool,generations,now,window)||
            window.current.sourceTick!=current->sourceTick||
            window.current.receiptMs!=current->receiptMs){Forget();return true;}
        // The gate's 350ms history is not permission to reuse an expired
        // JNI source, or to bridge an intervening hidden presentation.
        bool previousCurrent=window.hasPrevious&&previous_.Fresh(now)&&
            previous_.MatchesSourceScope(key)&&
            previous_.Tick()==window.previous.sourceTick&&
            previousReceipt_==window.previous.receiptMs;
        if(previousCurrent){
            for(uint8_t i=0;i<window.previous.count;++i){
                const auto& row=window.previous.humans[i];
                OriginalHostAvatar observed{};
                if(!previous_.ReadRemote(row.id,now,observed)||
                   observed.x!=row.xCm||observed.y!=row.yCm||observed.z!=row.zCm||
                   observed.yaw!=row.yawCentiDeg||observed.flags!=row.flags){
                    previousCurrent=false;break;
                }
            }
        }
        if(previousCurrent){
            uint64_t chosen=target;
            if(chosen<window.previous.receiptMs)chosen=window.previous.receiptMs;
            if(chosen>current->receiptMs)chosen=current->receiptMs;
            if(SamplePuppetDisplayPoses(window.previous,*current,chosen,now,out))return true;
        }
        // An eligible current endpoint remains useful without history.
        // Report only its own provenance; never relabel an expired endpoint.
        out.humans=current->humans;out.count=current->count;
        out.sceneEpoch=current->sceneEpoch;out.story=current->story;
        out.fromTick=out.toTick=current->sourceTick;
        out.fromReceiptMs=out.toReceiptMs=out.sampleMs=current->receiptMs;
        return true;
    }
};
} // namespace bo_story
