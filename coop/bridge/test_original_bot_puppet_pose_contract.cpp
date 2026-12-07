#include "original_bot_puppet_pose_contract.hpp"
#include <array>
#include <cassert>
#include <iostream>
#include <thread>
using namespace bo_bridge;
// Ordinary motion with unrelated NPC occupancy changes: the first-fit
// plan would change even though all pinned sources remain usable.
static void OrdinaryPinnedPoseContinuation(){
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        for(uint8_t self=1;self<=count;++self){
            std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
            pool[6]={0xA155,0x9999,0x1000,0x2000,0x3000};
            for(uint8_t i=0;i<3;++i)
                pool[28-i]={0,0,uint32_t(101+i),uint32_t(201+i),uint32_t(301+i)};
            const std::array<uint64_t,5> generations{{0,11,22,33,44}};
            OriginalBotPuppetPlanner planner;
            OriginalBotLookPlan initial{};
            const uint32_t scene=40+count;
            assert(planner.Bind(scene,self,mask,true,true));
            assert(planner.Plan(pool,generations,initial));
            OriginalPuppetCanonicalPoseGate gate;
            assert(gate.Arm(scene,901,self,mask,true,true));
            CanonicalHumanFrame frame{};
            frame.sceneEpoch=scene;frame.self=self;frame.rosterMask=mask;
            PuppetPoseBatch batch{};
            uint64_t receiptBase=1000;
            auto advance=[&](uint32_t tick){
                frame.tick=tick;frame.receiptMs=receiptBase+50*tick;
                for(uint8_t id=1;id<=count;++id)
                    frame.humans[id]={id,int32_t(100*id+tick*id),
                        -int32_t(50*id+tick),int32_t(20*id),
                        int32_t(1000*id),int32_t((tick+id)%4)};
            };
            auto check=[&]{
                assert(batch.count==count-1&&!batch.originalDrawCalled&&
                    !batch.originalEngineMemoryWritten);
                uint8_t at=0;
                for(uint8_t id=1;id<=count;++id){
                    if(id==self)continue;
                    const auto& value=batch.humans[at];
                    const auto& pinned=initial.remotes[at++];
                    const auto& pose=frame.humans[id];
                    assert(value.id==id&&value.sceneEpoch==scene&&
                        value.humanGeneration==generations[id]&&
                        value.blankSlot==pinned.emptyOriginalCharacterSlot&&
                        value.lookSlot==pinned.sourceBotSlot&&
                        value.opaqueModel==pinned.localOpaqueModel&&
                        value.xCm==pose.xCm&&value.yCm==pose.yCm&&
                        value.zCm==pose.zCm&&value.yawCentiDeg==pose.yawCentiDeg&&
                        value.flags==pose.flags);
                }
            };
            advance(1);
            assert(!gate.AcceptContinuing(pool,generations,frame,frame.receiptMs,batch));
            assert(gate.Accept(initial,pool,generations,frame,frame.receiptMs,batch));
            check();
            // A new renderable source and a higher free slot appear during
            // ordinary play; both are valid, neither invalidates old pins.
            pool[2]={0xB166,0x8888,0x1100,0x2100,0x3100};
            pool[31]={0,0,500,600,700};
            OriginalBotLookPlan fresh{};
            assert(planner.Plan(pool,generations,fresh));
            assert(fresh.remotes[0].sourceBotSlot!=initial.remotes[0].sourceBotSlot&&
                fresh.remotes[0].emptyOriginalCharacterSlot!=initial.remotes[0].emptyOriginalCharacterSlot);
            for(uint32_t tick=2;tick<=8;++tick){
                if(tick==5){pool[2]={};pool[31]={};}
                advance(tick);
                assert(gate.AcceptContinuing(pool,generations,frame,frame.receiptMs+5,batch));
                check();
            }
            // If the engine actually reclaims a pinned slot, a different
            // valid spare does not authorize silent replacement. Existing
            // Accept poison policy is preserved.
            pool[31]={0,0,500,600,700};
            const uint8_t used=initial.remotes[0].emptyOriginalCharacterSlot;
            pool[used].controller=777;
            assert(planner.Plan(pool,generations,fresh));
            advance(9);
            const auto prior=batch;
            assert(!gate.AcceptContinuing(pool,generations,frame,frame.receiptMs+5,batch));
            assert(gate.Invalidated()&&batch.count==prior.count&&
                batch.humans[0].xCm==prior.humans[0].xCm);
            // A newly admitted story can explicitly initialize a new plan.
            assert(gate.Reset()&&gate.Arm(scene+1,902,self,mask,true,true));
            assert(planner.Bind(scene+1,self,mask,true,true)&&planner.Plan(pool,generations,fresh));
            frame.sceneEpoch=scene+1;receiptBase+=500;advance(1);
            assert(gate.Accept(fresh,pool,generations,frame,frame.receiptMs+5,batch));
            assert(batch.count==count-1&&batch.humans[0].sceneEpoch==scene+1);
        }
    }
    std::cout<<"ORIGINAL_PINNED_PUPPET_POSE_CONTINUATION_PASS two to four participants, each perspective, stable pinned poses through unrelated NPC pool changes, original reclaim guard and new stage; staged values only\n";
}
int main(){
    OrdinaryPinnedPoseContinuation();
    std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> slots{};
    slots[6]={0xA155,0x9999,0x1000,0x2000,0x3000};
    slots[31]={0,0,101,201,301};
    slots[30]={0,0,102,202,302};
    slots[29]={0,0,103,203,303};
    std::array<uint64_t,5> generations{{0,11,22,33,44}};
    OriginalBotPuppetPlanner p;
    OriginalBotLookPlan plan{};
    assert(p.Bind(17,1,15,true,true)&&p.Plan(slots,generations,plan));
    CanonicalHumanFrame frame{};
    frame.sceneEpoch=17;frame.tick=1;frame.self=1;
    frame.rosterMask=15;frame.receiptMs=1000;
    for(uint8_t id=1;id<=4;++id)
        frame.humans[id]={id,100*id,25,35,0,0};
    OriginalPuppetCanonicalPoseGate g;
    PuppetPoseBatch result{};
    assert(!g.Arm(17,123,1,15,false,true));
    assert(!g.Arm(17,123,1,15,true,false));
    assert(g.Arm(17,123,1,15,true,true));
    assert(g.Accept(plan,slots,generations,frame,1020,result));
    assert(result.count==3&&!result.originalDrawCalled&&
           !result.originalEngineMemoryWritten);
    for(unsigned i=0;i<3;++i){
        assert(result.humans[i].id==i+2);
        assert(result.humans[i].blankSlot==31-i);
        assert(result.humans[i].xCm==100*static_cast<int>(i+2));
    }
    frame.tick=2;
    assert(!g.Accept(plan,slots,generations,frame,1400,result));
    assert(!g.Invalidated()); // expired frame may recover with NEW tick/receipt
    frame.receiptMs=1400;
    assert(g.Accept(plan,slots,generations,frame,1410,result));
    assert(!g.Accept(plan,slots,generations,frame,1420,result)); // replay
    assert(!g.Arm(17,124,1,15,true,true)); // stale ticket relabel poisons
    assert(g.Invalidated());
    assert(g.Reset()&&g.Arm(17,123,1,15,true,true));
    frame.tick=3;
    assert(g.Accept(plan,slots,generations,frame,1421,result));
    slots[30].controller=400;frame.tick=4;
    assert(!g.Accept(plan,slots,generations,frame,1422,result));
    assert(g.Invalidated()); // original enemy took candidate slot
    slots[30].controller=0;
    assert(!g.Accept(plan,slots,generations,frame,1423,result));
    assert(g.Reset()&&g.Arm(17,123,1,15,true,true));
    frame.tick=5;
    assert(g.Accept(plan,slots,generations,frame,1424,result));
    generations[3]=333;
    frame.tick=6;
    assert(!g.Accept(plan,slots,generations,frame,1425,result));
    assert(g.Invalidated()); // rejoin cannot reuse old body
    // Guest second phone sees HOST body, keeping own FPS view.
    OriginalBotPuppetPlanner guest;
    generations[3]=33;
    assert(guest.Bind(18,2,3,true,true));
    OriginalBotLookPlan gp{};
    assert(guest.Plan(slots,generations,gp));
    assert(gp.count==1&&gp.remotes[0].human==1);
    OriginalPuppetCanonicalPoseGate gg;
    CanonicalHumanFrame gf{};
    gf.sceneEpoch=18;gf.tick=1;gf.self=2;gf.rosterMask=3;
    gf.receiptMs=2000;
    gf.humans[1]={1,120,0,0,0,0};
    gf.humans[2]={2,240,0,0,0,0};
    assert(gg.Arm(18,555,2,3,true,true));
    assert(gg.Accept(gp,slots,generations,gf,2010,result));
    assert(result.count==1&&result.humans[0].id==1);
    gf.tick=2;gf.humans[1].xCm=20000001;
    assert(!gg.Accept(gp,slots,generations,gf,2011,result));
    assert(gg.Invalidated());
    bool foreign=false;
    std::thread other([&]{foreign=g.Reset();});other.join();
    assert(!foreign&&g.Invalidated());
    std::cout<<"ORIGINAL_BOT_HOST_POSE_VALUES_PASS; NOT AN ACTOR OR DRAW\n";
}
