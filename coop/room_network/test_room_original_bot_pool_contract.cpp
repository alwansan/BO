#include "room_original_bot_pool_contract.hpp"
#include "room_original_soldier_copy.hpp"
#include <map>
#include <array>
#include <cassert>
#include <iostream>
using namespace blackcoop;
static void freeMembershipSurvey(){
    constexpr uint32_t root=0x10000u,container=root+0x79A0u,table=0x20000u;
    constexpr auto actor=[](uint32_t i){return root+0xA0u+i*0x3C0u;};
    std::map<uint32_t,uint32_t> mem{{container,0},{container+4,32},
      {container+8,0},{container+12,table}};
    for(uint32_t i=0;i<32;++i)mem[table+i*4u]=0;
    auto read=[&](uint32_t p,uint32_t& v){
        auto it=mem.find(p);if(it==mem.end())return false;
        v=it->second;return true;
    };
    uint32_t mask=0xffffffffu;
    assert(ReadOriginalFreeSoldierMask(read,root,mask)&&mask==0);
    std::array<OriginalBotPoolSlotEvidence,32> slots{};
    slots[5]={true,true,true,true,true};
    for(uint32_t i:{28u,29u,30u,31u})slots[i]={false,false,true,true,true,false,true};
    assert(CountOriginalBotLookSlots(slots).emptyVisualSlots==0);
    mem[table]=actor(29);mem[table+12]=actor(30);mem[table+124]=actor(31);
    mem[container+8]=3;
    for(uint32_t i:{29u,30u,31u})mem[actor(i)+0x250u]=container;
    const auto before=mem;
    assert(ReadOriginalFreeSoldierMask(read,root,mask)&&mask==0xe0000000u);
    MarkOriginalBotFreeSlots(slots,mask);
    assert(CountOriginalBotLookSlots(slots).emptyVisualSlots==3);
    assert(!OriginalLookEmpty(slots[28])&&OriginalLookEmpty(slots[29]));
    OriginalHumanLookPlanner planner;
    assert(planner.Observe(1,root,14,slots)==OriginalHumanLookPlanState::Proposed);
    assert(planner.Candidate().blankSlots[2]==31&&
           planner.Candidate().blankSlots[3]==30&&planner.Candidate().blankSlots[4]==29);
    assert(mem==before);
    // Remove one member without modifying its model/controller/buffers.
    mem[table+12]=0;mem[container+8]=2;
    assert(ReadOriginalFreeSoldierMask(read,root,mask));
    MarkOriginalBotFreeSlots(slots,mask);
    assert(CountOriginalBotLookSlots(slots).emptyVisualSlots==2);
    assert(planner.Observe(1,root,14,slots)==OriginalHumanLookPlanState::Invalidated);
    // Malformed or unreadable container cannot produce an accepted mask.
    mem=before;mem[table+12]=actor(29);mask=123;
    assert(!ReadOriginalFreeSoldierMask(read,root,mask)&&mask==123);
    mem=before;mem[actor(30)+0x250u]=container+16;
    assert(!ReadOriginalFreeSoldierMask(read,root,mask));
    mem=before;mem[container+8]=4;
    assert(!ReadOriginalFreeSoldierMask(read,root,mask));
    mem=before;mem.erase(table+124);
    assert(!ReadOriginalFreeSoldierMask(read,root,mask));
    mem=before;
    auto drift=[&](uint32_t p,uint32_t& v){
        if(!read(p,v))return false;
        if(p==table+124)mem[container+8]=2;
        return true;
    };
    assert(!ReadOriginalFreeSoldierMask(drift,root,mask));
    mem=before;assert(ReadOriginalFreeSoldierMask(read,root,mask));
    MarkOriginalBotFreeSlots(slots,mask);
    assert(planner.Observe(2,root,14,slots)==OriginalHumanLookPlanState::Proposed);
    planner.InvalidateUnavailable();
    assert(planner.Observe(2,root,14,slots)==OriginalHumanLookPlanState::Invalidated);
    assert(planner.Observe(3,root,14,slots)==OriginalHumanLookPlanState::Proposed);
    std::cout<<"ORIGINAL_VISUAL_FREE_MEMBERSHIP_PASS: sparse list and back-reference; capacity and proposals only; SYNTHETIC SOURCE ONLY\n";
}
static void distinctVisualRanges(){
    std::array<OriginalBotPoolSlotEvidence,32> slots{};
    std::array<OriginalBotVisualRanges,32> ranges{};
    slots[5]={true,true,true,true,true};
    ranges[5]={0x20000u,0x20240u,0x202B0u};
    for(uint32_t i:{29u,30u,31u}){
        slots[i]={false,false,true,true,true,true};
        const uint32_t base=0x30000u+(i-29u)*0x670u;
        ranges[i]={base,base+0x240u,base+0x2B0u};
    }
    const auto clean=ranges;
    auto count=[&](){
        MarkOriginalBotDistinctVisualRanges(slots,ranges);
        return CountOriginalBotLookSlots(slots).emptyVisualSlots;
    };
    // Adjacent end/start boundaries are not an overlap.
    assert(count()==3);
    OriginalHumanLookPlanner planner;
    assert(planner.Observe(1,0x12000u,14,slots)==OriginalHumanLookPlanState::Proposed);
    // Exact alias between two otherwise eligible blank instances.
    ranges[30].instance=ranges[29].instance;
    assert(count()==1&&!OriginalLookEmpty(slots[29])&&
           !OriginalLookEmpty(slots[30])&&OriginalLookEmpty(slots[31]));
    assert(planner.Observe(1,0x12000u,14,slots)==OriginalHumanLookPlanState::Invalidated);
    // Partial overlap with a live soldier's mutable part buffer.
    ranges=clean;ranges[31].partA=ranges[5].partB+4u;
    assert(count()==2&&!OriginalLookEmpty(slots[31]));
    assert(CountOriginalBotLookSlots(slots).sourceLooks==1);
    // A slot's own instance must not overlap its own part buffer.
    ranges=clean;ranges[29].partB=ranges[29].instance+4u;
    assert(count()==2&&!OriginalLookEmpty(slots[29]));
    // A partially readable/ineligible neighboring slot still contributes
    // its nonzero observed range; never infer that its storage is free.
    ranges=clean;ranges[10].partA=ranges[30].partB+4u;
    assert(count()==2&&!OriginalLookEmpty(slots[30]));
    ranges=clean;ranges[31].partB=0xFFFFFF00u;
    assert(count()==2&&!OriginalLookEmpty(slots[31]));
    ranges=clean;assert(count()==3);
    assert(planner.Observe(1,0x12000u,14,slots)==OriginalHumanLookPlanState::Invalidated);
    assert(planner.Observe(2,0x12000u,14,slots)==OriginalHumanLookPlanState::Proposed);
    std::cout<<"ORIGINAL_VISUAL_MUTABLE_RANGES_DISTINCT_PASS: disjoint observed instance and part ranges; no allocation or renderer proof; SYNTHETIC SOURCE ONLY\n";
}
int main(){
    freeMembershipSurvey();
    distinctVisualRanges();
    std::array<OriginalBotPoolSlotEvidence,32> slots{};
    OriginalBotPoolAvailability summary=CountOriginalBotLookSlots(slots);
    assert(summary.coarseCode()==60&&!summary.potentialOneToThreeHumans());
    // Existing hostile original bot can donate APPEARANCE. Its AI remains.
    slots[5]={true,true,true,true,true};
    summary=CountOriginalBotLookSlots(slots);
    assert(summary.sourceLooks==1&&summary.coarseCode()==61);
    // Three unused original character slots have allocated visual buffers,
    // no model and no live controller. They are NOT yet reserved.
    slots[31]={false,false,true,true,true,true,true};
    slots[30]={false,false,true,true,true,true,true};
    slots[29]={false,false,true,true,true,true,true};
    summary=CountOriginalBotLookSlots(slots);
    assert(summary.sourceLooks==1&&summary.emptyVisualSlots==3);
    assert(summary.potentialOneToThreeHumans()&&summary.coarseCode()==64);
    // A live controller wins: never take original NPC-owned slot.
    slots[29].controller=true;
    summary=CountOriginalBotLookSlots(slots);
    assert(summary.emptyVisualSlots==2&&summary.coarseCode()==63);
    slots[30].partBBufferValid=false;
    summary=CountOriginalBotLookSlots(slots);
    assert(summary.emptyVisualSlots==1&&summary.coarseCode()==62);
    slots[31].instanceValid=false;
    assert(CountOriginalBotLookSlots(slots).coarseCode()==61);
    slots[5].model=false;
    assert(CountOriginalBotLookSlots(slots).coarseCode()==60);
    // Any original friendly/hostile model is allowed; appearance-only
    // readiness is not a game actor, collision, AI or stage READY.
    slots[6]={true,false,true,true,true};
    slots[30]={false,false,true,true,true,true,true};
    slots[29].controller=false;
    slots[31].instanceValid=true;
    summary=CountOriginalBotLookSlots(slots);
    assert(summary.sourceLooks==1&&summary.emptyVisualSlots==3);
    assert(summary.coarseCode()==64);
    // Authenticated HOST TLS roster uses ordinal mask 0b0010/0110/1110.
    // Appearance from any live enemy/ally but never copy NPC controller.
    OriginalHumanLookPlanner planner;
    std::array<OriginalBotPoolSlotEvidence,32> proposalSlots{};
    assert(planner.Observe(1,0x12000,0,proposalSlots)==
           OriginalHumanLookPlanState::Inactive);
    assert(planner.Observe(1,0x12000,0x02,proposalSlots)==
           OriginalHumanLookPlanState::NoAppearanceSource);
    proposalSlots[5]={true,true,true,true,true};
    assert(planner.Observe(1,0x12000,0x02,proposalSlots)==
           OriginalHumanLookPlanState::InsufficientBlankSlots);
    proposalSlots[31]={false,false,true,true,true,true,true};
    proposalSlots[30]={false,false,true,true,true,true,true};
    proposalSlots[29]={false,false,true,true,true,true,true};
    assert(planner.Observe(1,0x12000,0x02,proposalSlots)==
           OriginalHumanLookPlanState::Proposed);
    assert(planner.Candidate().appearanceSlot==5);
    assert(planner.Candidate().blankSlots[2]==31);
    assert(planner.Candidate().blankSlots[3]==0xFFu);
    assert(planner.Observe(1,0x12000,0x06,proposalSlots)==
           OriginalHumanLookPlanState::Invalidated); // roster changed
    assert(planner.Observe(1,0x12000,0x02,proposalSlots)==
           OriginalHumanLookPlanState::Invalidated); // never silently recover
    assert(planner.Observe(2,0x12000,0x0E,proposalSlots)==
           OriginalHumanLookPlanState::Proposed); // new original launch only
    assert(planner.Candidate().blankSlots[2]==31);
    assert(planner.Candidate().blankSlots[3]==30);
    assert(planner.Candidate().blankSlots[4]==29);
    proposalSlots[30].controller=true; // original NPC reclaimed slot
    assert(planner.Observe(2,0x12000,0x0E,proposalSlots)==
           OriginalHumanLookPlanState::Invalidated);
    proposalSlots[30].controller=false;
    assert(planner.Observe(2,0x12000,0x0E,proposalSlots)==
           OriginalHumanLookPlanState::Invalidated);
    assert(planner.Observe(3,0x12000,0x0E,proposalSlots)==
           OriginalHumanLookPlanState::Proposed);
    proposalSlots[5].instanceValid=false; // source soldier removed
    assert(planner.Observe(3,0x12000,0x0E,proposalSlots)==
           OriginalHumanLookPlanState::Invalidated);
    assert(planner.Observe(4,0x12000,0x01,proposalSlots)==
           OriginalHumanLookPlanState::Inactive); // forged host-only mask
    std::cout<<"ORIGINAL_BOT_POOL_APPEARANCE_COUNTS_PASS: original enemy/ally looks, three independent free rigs, NO actor write / AI / READY\n";
}
