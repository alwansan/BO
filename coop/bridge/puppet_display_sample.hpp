// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Cosmetic interpolation of two already accepted detached pose samples.
// Never establishes original actor lifetime, collision, hitbox, AI, draw
// permission or movement authority. No extrapolation or renewed source age.
#pragma once
#include "original_bot_puppet_pose_contract.hpp"
#include <cstdint>

namespace bo_bridge {
struct PuppetDisplaySample {
    std::array<PuppetPoseValue,3> humans{};
    uint8_t count=0;
    uint32_t sceneEpoch=0,fromTick=0,toTick=0;
    uint64_t story=0,fromReceiptMs=0,toReceiptMs=0,sampleMs=0;
};

// Inputs MUST be two successful Accept outputs from the same live gate,
// independently verified still-current appearance assignment and scope.
// A caller chooses a presentation time within the received interval,
// never an untrusted sender clock. Discrete flags stay on the earlier
// sample until the later endpoint; coordinates and yaw are cosmetic.
inline bool SamplePuppetDisplayPoses(const PuppetPoseBatch& previous,
    const PuppetPoseBatch& current,uint64_t sampleMs,uint64_t now,
    PuppetDisplaySample& out)noexcept{
    if(!previous.sourceTick||current.sourceTick<=previous.sourceTick||
       !previous.receiptMs||current.receiptMs<=previous.receiptMs||
       !current.sceneEpoch||current.sceneEpoch!=previous.sceneEpoch||
       !current.story||current.story!=previous.story||
       current.self<1||current.self>4||current.self!=previous.self||
       current.rosterMask!=previous.rosterMask||
       (current.rosterMask!=3&&current.rosterMask!=7&&current.rosterMask!=15)||
       !(current.rosterMask&(1u<<(current.self-1)))||
       !current.count||current.count>3||current.count!=previous.count||
       previous.originalEngineMemoryWritten||previous.originalDrawCalled||
       current.originalEngineMemoryWritten||current.originalDrawCalled||
       now<current.receiptMs||now-previous.receiptMs>350||
       sampleMs<previous.receiptMs||sampleMs>current.receiptMs)return false;
    const int64_t span=int64_t(current.receiptMs-previous.receiptMs);
    const int64_t elapsed=int64_t(sampleMs-previous.receiptMs);
    auto mix=[&](int32_t a,int32_t b)noexcept{
        return int32_t(int64_t(a)+(int64_t(b)-a)*elapsed/span);
    };
    auto valid=[](const PuppetPoseValue& p)noexcept{
        constexpr int32_t k=20000000;
        return p.xCm>=-k&&p.xCm<=k&&p.yCm>=-k&&p.yCm<=k&&
            p.zCm>=-k&&p.zCm<=k&&p.yawCentiDeg>=-18000&&
            p.yawCentiDeg<=18000&&p.flags>=0&&p.flags<=3;
    };
    PuppetDisplaySample next{};
    next.sceneEpoch=current.sceneEpoch;next.story=current.story;
    next.fromTick=previous.sourceTick;next.toTick=current.sourceTick;
    next.fromReceiptMs=previous.receiptMs;next.toReceiptMs=current.receiptMs;
    next.sampleMs=sampleMs;
    uint8_t expected=0;
    for(uint8_t id=1;id<=4;++id){
        if(id==current.self||!(current.rosterMask&(1u<<(id-1))))continue;
        ++expected;
        // Match by authenticated human identity, not input row position.
        const PuppetPoseValue *a=nullptr,*b=nullptr;
        for(uint8_t i=0;i<current.count;++i){
            if(previous.humans[i].id==id){if(a)return false;a=&previous.humans[i];}
            if(current.humans[i].id==id){if(b)return false;b=&current.humans[i];}
        }
        if(!a||!b||!valid(*a)||!valid(*b)||
           a->sceneEpoch!=current.sceneEpoch||b->sceneEpoch!=current.sceneEpoch||
           !a->humanGeneration||a->humanGeneration!=b->humanGeneration||
           a->blankSlot!=b->blankSlot||a->lookSlot!=b->lookSlot||
           !a->opaqueModel||a->opaqueModel!=b->opaqueModel)return false;
        auto value=*a;
        value.xCm=mix(a->xCm,b->xCm);
        value.yCm=mix(a->yCm,b->yCm);
        value.zCm=mix(a->zCm,b->zCm);
        int32_t delta=b->yawCentiDeg-a->yawCentiDeg;
        if(delta>18000)delta-=36000;
        if(delta< -18000)delta+=36000;
        int32_t yaw=a->yawCentiDeg+int32_t(int64_t(delta)*elapsed/span);
        if(yaw>18000)yaw-=36000;
        if(yaw< -18000)yaw+=36000;
        value.yawCentiDeg=yaw;
        if(elapsed==span)value=*b; // exact endpoint and discrete flags
        if(next.count>=next.humans.size())return false;
        next.humans[next.count++]=value;
    }
    if(expected!=current.count)return false;
    out=next;return true;
}
// Owner-thread consumer: the gate revalidates its current pinned pool and
// supplies its own accepted history. A requested presentation time is
// clamped to the available receive interval; never predict a future pose.
// A single live endpoint is held exactly, including flags. On failure
// the consumer must hide the old values; no engine render permission.
inline bool ReadPuppetDisplaySample(OriginalPuppetCanonicalPoseGate& gate,
    uint32_t scene,uint64_t story,uint8_t self,uint8_t mask,
    bool loaded,bool committed,
    const std::array<OriginalBotSlotSource,kOriginalBotPoolSlots>& slots,
    const std::array<uint64_t,5>& generations,uint64_t targetMs,uint64_t now,
    PuppetDisplaySample& out)noexcept{
    if(targetMs>now)return false;
    PuppetPoseWindow window{};
    if(!gate.ReadPinnedPoseWindow(scene,story,self,mask,loaded,committed,
        slots,generations,now,window))return false;
    const auto& current=window.current;
    if(window.hasPrevious){
        uint64_t sample=targetMs;
        if(sample<window.previous.receiptMs)sample=window.previous.receiptMs;
        if(sample>current.receiptMs)sample=current.receiptMs;
        return SamplePuppetDisplayPoses(window.previous,current,sample,now,out);
    }
    PuppetDisplaySample next{};
    next.humans=current.humans;next.count=current.count;
    next.sceneEpoch=current.sceneEpoch;next.story=current.story;
    next.fromTick=next.toTick=current.sourceTick;
    next.fromReceiptMs=next.toReceiptMs=next.sampleMs=current.receiptMs;
    out=next;return true;
}
} // namespace bo_bridge
