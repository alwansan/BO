#include "original_bot_puppet_pose_contract.hpp"
#include "puppet_display_sample.hpp"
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
// Valid ordinary accepted endpoints at distinct receive times; visual
// smoothing never changes pinned assignments, tick or receipt provenance.
static void OrdinaryPuppetDisplaySampling(){
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        for(uint8_t self=1;self<=count;++self){
            std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
            pool[6]={0xA155,0x9999,0x1000,0x2000,0x3000};
            for(uint8_t i=0;i<3;++i)
                pool[31-i]={0,0,uint32_t(101+i),uint32_t(201+i),uint32_t(301+i)};
            const std::array<uint64_t,5> generations{{0,11,22,33,44}};
            OriginalBotPuppetPlanner planner;
            OriginalBotLookPlan plan{};
            OriginalPuppetCanonicalPoseGate gate;
            const uint32_t scene=61+count;
            assert(planner.Bind(scene,self,mask,true,true)&&planner.Plan(pool,generations,plan));
            assert(gate.Arm(scene,901,self,mask,true,true));
            CanonicalHumanFrame frame{};
            frame.sceneEpoch=scene;frame.self=self;frame.rosterMask=mask;
            frame.tick=1;frame.receiptMs=1000;
            for(uint8_t id=1;id<=count;++id)
                frame.humans[id]={id,100*id,-200*id,300*id,
                    id%2?17000:-17000,1};
            PuppetPoseBatch previous{},current{};
            assert(gate.Accept(plan,pool,generations,frame,1005,previous));
            frame.tick=2;frame.receiptMs=1100;
            for(uint8_t id=1;id<=count;++id)
                frame.humans[id]={id,200*id,-300*id,400*id,
                    id%2?-17000:17000,2};
            assert(gate.AcceptContinuing(pool,generations,frame,1105,current));
            assert(previous.sourceTick==1&&current.sourceTick==2&&
                previous.receiptMs==1000&&current.receiptMs==1100&&
                current.story==901&&current.self==self&&current.rosterMask==mask);
            PuppetDisplaySample shown{};
            auto check=[&](uint64_t time){
                assert(SamplePuppetDisplayPoses(previous,current,time,1105,shown));
                assert(shown.count==count-1&&shown.sceneEpoch==scene&&
                    shown.story==901&&shown.fromTick==1&&shown.toTick==2&&
                    shown.fromReceiptMs==1000&&shown.toReceiptMs==1100&&shown.sampleMs==time);
                const auto step=int32_t((time-1000)/25);
                uint8_t at=0;
                for(uint8_t id=1;id<=count;++id){
                    if(id==self)continue;
                    const auto& v=shown.humans[at];
                    const auto& a=previous.humans[at++];
                    assert(v.id==id&&v.humanGeneration==a.humanGeneration&&
                        v.blankSlot==a.blankSlot&&v.lookSlot==a.lookSlot&&
                        v.opaqueModel==a.opaqueModel&&v.xCm==(100+25*step)*id&&
                        v.yCm==-(200+25*step)*id&&v.zCm==(300+25*step)*id);
                    int32_t yaw=17000+500*step;
                    if(yaw>18000)yaw-=36000;
                    assert(v.yawCentiDeg==(id%2?yaw:-yaw)&&v.flags==(step==4?2:1));
                }
            };
            for(uint64_t t=1000;t<=1100;t+=25)check(t);
            // Expiry is inherited from the original receipt time, not
            // the interpolation timestamp. No extrapolation beyond samples.
            assert(SamplePuppetDisplayPoses(previous,current,1050,1350,shown));
            const auto retained=shown;
            assert(!SamplePuppetDisplayPoses(previous,current,1050,1351,shown));
            assert(!SamplePuppetDisplayPoses(previous,current,1101,1105,shown));
            assert(shown.sampleMs==retained.sampleMs&&shown.fromTick==retained.fromTick);
            // Fresh next-stage accepted samples are valid on their own;
            // neither is a continuation of an old-stage interpolation.
            assert(gate.Reset()&&gate.Arm(scene+1,902,self,mask,true,true));
            assert(planner.Bind(scene+1,self,mask,true,true)&&planner.Plan(pool,generations,plan));
            frame.sceneEpoch=scene+1;frame.tick=1;frame.receiptMs=1200;
            PuppetPoseBatch nextStage{};
            assert(gate.Accept(plan,pool,generations,frame,1205,nextStage));
            assert(!SamplePuppetDisplayPoses(current,nextStage,1150,1205,shown));
            assert(previous.sourceTick==1&&current.sourceTick==2&&
                current.humans[0].flags==2);
        }
    }
    std::cout<<"ORIGINAL_PUPPET_DISPLAY_SAMPLE_PASS accepted endpoints, independent cosmetic movement, shortest yaw wrap, unchanged identities and flags, bounded age and no cross-stage interpolation; staged only\n";
}
// Rendering cadence is independent from the arrival cadence. Read
// accepted poses repeatedly while each original assignment is still valid.
static void OrdinaryPinnedPoseDisplayReads(){
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        for(uint8_t self=1;self<=count;++self){
            std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
            pool[6]={0xA155,0x9999,0x1000,0x2000,0x3000};
            for(uint8_t i=0;i<3;++i)
                pool[31-i]={0,0,uint32_t(101+i),uint32_t(201+i),uint32_t(301+i)};
            const std::array<uint64_t,5> generations{{0,11,22,33,44}};
            OriginalBotPuppetPlanner planner;
            OriginalBotLookPlan plan{};
            OriginalPuppetCanonicalPoseGate gate;
            uint32_t scene=81+count;
            uint64_t story=901,now=1000;
            assert(planner.Bind(scene,self,mask,true,true)&&planner.Plan(pool,generations,plan));
            assert(gate.Arm(scene,story,self,mask,true,true));
            CanonicalHumanFrame frame{};
            frame.sceneEpoch=scene;frame.self=self;frame.rosterMask=mask;
            auto advance=[&](uint32_t tick,uint64_t receipt){
                frame.tick=tick;frame.receiptMs=receipt;
                for(uint8_t id=1;id<=count;++id)
                    frame.humans[id]={id,int32_t(100*id+tick),
                        -int32_t(200*id+tick),int32_t(300*id),
                        int32_t(1000*id),int32_t((tick+id)%4)};
            };
            PuppetPoseBatch accepted{},shown{};
            auto read=[&]{
                return gate.ReadPinnedPose(scene,story,self,mask,true,true,
                    pool,generations,now,shown);
            };
            assert(!read());
            advance(1,1000);now=1005;
            assert(gate.Accept(plan,pool,generations,frame,now,accepted));
            auto check=[&](uint32_t tick,uint64_t receipt){
                assert(shown.sourceTick==tick&&shown.receiptMs==receipt&&
                    shown.sceneEpoch==scene&&shown.story==story&&
                    shown.self==self&&shown.rosterMask==mask&&shown.count==count-1&&
                    !shown.originalDrawCalled&&!shown.originalEngineMemoryWritten);
                uint8_t at=0;
                for(uint8_t id=1;id<=count;++id){
                    if(id==self)continue;
                    const auto& v=shown.humans[at];
                    const auto& pin=plan.remotes[at++];
                    assert(v.id==id&&v.humanGeneration==generations[id]&&
                        v.blankSlot==pin.emptyOriginalCharacterSlot&&v.lookSlot==pin.sourceBotSlot&&
                        v.xCm==int32_t(100*id+tick)&&v.yCm==-int32_t(200*id+tick));
                }
            };
            for(now=1010;now<=1060;now+=10){
                if(now==1030)pool[2]={0xB166,0x8888,0x1100,0x2100,0x3100};
                assert(read());check(1,1000);
            }
            // A new accepted endpoint replaces the prior one; reads
            // neither increment its tick nor extend its receive clock.
            now=1075;advance(2,1070);
            assert(gate.AcceptContinuing(pool,generations,frame,now,accepted));
            for(now=1080;now<=1130;now+=10){assert(read());check(2,1070);}
            now=1420;assert(read());check(2,1070);
            const auto retained=shown;
            ++now;assert(!read()&&!gate.Invalidated());
            now=1420;assert(!read()); // rollback cannot revive a read
            assert(shown.sourceTick==retained.sourceTick&&shown.receiptMs==retained.receiptMs);
            now=1430;advance(3,1425);
            assert(gate.AcceptContinuing(pool,generations,frame,now,accepted));
            assert(read());check(3,1425);
            // An ordinary original NPC takes a pinned slot between host
            // packets. Detect it before another detached display read.
            const auto pinned=plan.remotes[0].emptyOriginalCharacterSlot;
            pool[pinned].controller=777;now+=10;
            assert(!read()&&gate.Invalidated());
            pool[pinned].controller=0;now+=10;
            assert(!read());
            // Explicit new story scope can initialize a new appearance.
            ++scene;++story;frame.sceneEpoch=scene;
            assert(gate.Reset()&&gate.Arm(scene,story,self,mask,true,true));
            assert(planner.Bind(scene,self,mask,true,true)&&planner.Plan(pool,generations,plan));
            assert(!read());
            now+=20;advance(1,now);
            assert(gate.Accept(plan,pool,generations,frame,now,accepted));
            assert(read());check(1,now);
        }
    }
    std::cout<<"ORIGINAL_PINNED_POSE_DISPLAY_READ_PASS independent display cadence, unchanged accepted receipt and tick, expiry without revival, current pool reclaim and new stage; staged only\n";
}
// Compose ordinary accepted pose history, fresh local pool validation
// and display sampling. No caller-owned old samples enter the reader.
static void OrdinaryPuppetDisplayWindow(){
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        for(uint8_t self=1;self<=count;++self){
            std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
            pool[6]={0xA155,0x9999,0x1000,0x2000,0x3000};
            for(uint8_t i=0;i<3;++i)
                pool[31-i]={0,0,uint32_t(101+i),uint32_t(201+i),uint32_t(301+i)};
            const std::array<uint64_t,5> generations{{0,11,22,33,44}};
            OriginalBotPuppetPlanner planner;
            OriginalBotLookPlan plan{};
            OriginalPuppetCanonicalPoseGate gate;
            uint32_t scene=91+count;
            uint64_t story=901;
            assert(planner.Bind(scene,self,mask,true,true)&&planner.Plan(pool,generations,plan));
            assert(gate.Arm(scene,story,self,mask,true,true));
            CanonicalHumanFrame frame{};
            frame.sceneEpoch=scene;frame.self=self;frame.rosterMask=mask;
            auto advance=[&](uint32_t tick,uint64_t receipt){
                frame.tick=tick;frame.receiptMs=receipt;
                for(uint8_t id=1;id<=count;++id)
                    frame.humans[id]={id,int32_t(100*id*tick),
                        -int32_t(200*id*tick),int32_t(300*id),
                        int32_t(1000*id),int32_t(tick%4)};
            };
            PuppetPoseBatch accepted{};
            PuppetDisplaySample shown{};
            auto read=[&](uint64_t target,uint64_t now){
                return ReadPuppetDisplaySample(gate,scene,story,self,mask,true,true,
                    pool,generations,target,now,shown);
            };
            auto check=[&](uint32_t from,uint32_t to,uint64_t stamp,int32_t xFactor,
                           int32_t flags){
                assert(shown.sceneEpoch==scene&&shown.story==story&&shown.count==count-1&&
                    shown.fromTick==from&&shown.toTick==to&&shown.sampleMs==stamp);
                uint8_t at=0;
                for(uint8_t id=1;id<=count;++id){
                    if(id==self)continue;
                    const auto& v=shown.humans[at];
                    const auto& pin=plan.remotes[at++];
                    assert(v.id==id&&v.humanGeneration==generations[id]&&
                        v.blankSlot==pin.emptyOriginalCharacterSlot&&
                        v.xCm==xFactor*id&&v.yCm==-2*xFactor*id&&v.flags==flags);
                }
            };
            assert(!read(1000,1000));
            advance(1,1000);
            assert(gate.Accept(plan,pool,generations,frame,1005,accepted));
            assert(read(980,1005));check(1,1,1000,100,1);
            advance(2,1100);
            assert(gate.AcceptContinuing(pool,generations,frame,1105,accepted));
            assert(read(990,1105));check(1,2,1000,100,1);
            assert(read(1050,1110));check(1,2,1050,150,1);
            assert(read(1115,1115));check(1,2,1100,200,2);
            // Same pair through the exact boundary; after older receipt
            // expires hold the still-fresh current endpoint without renewal.
            assert(read(1050,1350));check(1,2,1050,150,1);
            assert(read(1050,1351));check(2,2,1100,200,2);
            assert(shown.fromReceiptMs==1100&&shown.toReceiptMs==1100);
            assert(!read(1451,1451));
            // A normal traffic lull cannot bridge an expired prior pose.
            advance(3,1460);
            assert(gate.AcceptContinuing(pool,generations,frame,1465,accepted));
            assert(read(1440,1465));check(3,3,1460,300,3);
            advance(4,1500);
            assert(gate.AcceptContinuing(pool,generations,frame,1505,accepted));
            assert(read(1480,1505));check(3,4,1480,350,3);
            // Local pool reclaim during a display-only read prevents
            // cached endpoints from being reused, even after it is freed.
            const auto pinned=plan.remotes[0].emptyOriginalCharacterSlot;
            pool[pinned].controller=777;
            assert(!read(1480,1510)&&gate.Invalidated());
            pool[pinned].controller=0;
            assert(!read(1480,1515));
            ++scene;++story;frame.sceneEpoch=scene;
            assert(gate.Reset()&&gate.Arm(scene,story,self,mask,true,true));
            assert(planner.Bind(scene,self,mask,true,true)&&planner.Plan(pool,generations,plan));
            assert(!read(1520,1520));
            advance(1,1530);
            assert(gate.Accept(plan,pool,generations,frame,1535,accepted));
            assert(read(1520,1535));check(1,1,1530,100,1);
        }
    }
    std::cout<<"ORIGINAL_PUPPET_DISPLAY_WINDOW_PASS accepted bounded history, clamped cosmetic samples, fresh endpoint fallback, no expired interval, pool revalidation and new stage; staged only\n";
}
int main(){
    OrdinaryPuppetDisplayWindow();
    OrdinaryPinnedPoseDisplayReads();
    OrdinaryPuppetDisplaySampling();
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
