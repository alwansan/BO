#include "room_original_eye_contract.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
static void TestNpcMembershipFinalRead(){
    using namespace blackcoop;
    constexpr uint32_t root=0x100000u,poolAddr=0x002D1980u,off=0xA0u,stride=0x3C0u;
    std::array<OriginalHostNpcSlotMembership,32> captured{};
    captured[0]={0x200000u,0x300000u};
    captured[12]={0x220000u,0}; // non-AI LOOK
    captured[31]={0x240000u,0x340000u};
    auto live=captured;
    uint32_t liveRoot=root,failAddress=0;
    unsigned rootReads=0,reads=0;
    bool changeAtEnd=false;
    const auto read=[&](uint32_t address,uint32_t& out)noexcept{
        ++reads;
        if(address==failAddress)return false;
        if(address==poolAddr){
            ++rootReads;
            out=changeAtEnd&&rootReads==2?root+0x10000u:liveRoot;
            return true;
        }
        for(uint32_t i=0;i<32u;++i){
            const uint32_t slot=root+off+i*stride;
            if(address==slot+0x320u){out=live[i].model;return true;}
            if(address==slot+0x324u){out=live[i].controller;return true;}
        }
        return false;
    };
    const auto current=[&]{rootReads=reads=0;return OriginalHostNpcPoolStillCurrent(root,captured,read);};
    assert(current()&&rootReads==2&&reads==66);
    // Every omitted and included slot matters, not merely the rows sent.
    for(uint32_t i=0;i<32u;++i){
        live[i].model^=0x10000u;assert(!current());live=captured;
        live[i].controller^=0x10000u;assert(!current());live=captured;
        failAddress=root+off+i*stride+0x320u;assert(!current());
        failAddress=root+off+i*stride+0x324u;assert(!current());failAddress=0;
    }
    liveRoot=root+0x10000u;assert(!current()&&reads==1);liveRoot=root;
    failAddress=poolAddr;assert(!current()&&reads==1);failAddress=0;
    changeAtEnd=true;assert(!current()&&rootReads==2);changeAtEnd=false;
    reads=0;
    assert(!OriginalHostNpcPoolStillCurrent(0,captured,read)&&reads==0);
    assert(!OriginalHostNpcPoolStillCurrent(0xffffff00u,captured,read)&&reads==0);
    assert(current()&&rootReads==2&&reads==66);
    std::cout<<"ORIGINAL_HOST_NPC_FINAL_MEMBERSHIP_PASS complete slot membership, missing read and root replacement denied after preparation; synthetic only\n";
}
static void TestNpcPublicationSceneOrder(){
    using namespace blackcoop;
    for(unsigned mode=0;mode<4;++mode){
        bool live=mode!=0;
        unsigned sceneReads=0,poolReads=0,offers=0;
        const auto scene=[&]()noexcept{++sceneReads;return live;};
        const auto membership=[&]()noexcept{
            ++poolReads;
            if(mode==2)live=false; // scene retired during membership read
            return mode!=1;
        };
        if(ConfirmOriginalHostNpcPublication(scene,membership))++offers;
        assert(sceneReads==(mode<2?1u:2u));
        assert(poolReads==(mode==0?0u:1u));
        assert(offers==(mode==3?1u:0u));
    }
    std::cout<<"ORIGINAL_HOST_NPC_FINAL_SCENE_PASS expired scene, failed membership, retirement during membership, current source accepted; synthetic only\n";
}
static void TestEyePublicationSampleAge(){
    using namespace blackcoop;
    constexpr uint32_t world=0x100000u,player=world+0x30u;
    constexpr uint64_t sampled=1000;
    for(unsigned mode=0;mode<9;++mode){
        uint64_t now=mode==1?1351:mode==2?999:1350;
        unsigned reads=0;
        const auto clock=[&]()noexcept{return now;};
        const auto scene=[&]()noexcept{
            ++reads;
            if(mode==6)++now; // lifetime checks spent the remaining budget
            return mode!=5;
        };
        const bool current=ConfirmOriginalEyePublication(mode!=0,
            mode==3?8u:7u,7u,world,mode==4?player+4u:player,
            mode==7?0u:sampled,clock,scene);
        assert(current==(mode==8));
        assert(reads==((mode==5||mode==6||mode==8)?1u:0u));
    }
    assert(OriginalEyeSampleFresh(sampled,1350)&&!OriginalEyeSampleFresh(sampled,1351));
    assert(!OriginalEyeSampleFresh(sampled,999)&&!OriginalEyeSampleFresh(0,0));
    std::cout<<"ORIGINAL_EYE_FINAL_SAMPLE_SCOPE_PASS original episode and P1, expiry before/after live scene probe, rollback and current boundary; synthetic only\n";
}
int main(){
    TestNpcMembershipFinalRead();
    TestNpcPublicationSceneOrder();
    TestEyePublicationSampleAge();
    // Exact original vector ranges, with a synthetic guest-page probe.
    // A vector crossing a page boundary requires both pages, and wrapped
    // addresses must never be passed to the commitment checker.
    unsigned probes=0;uint32_t checkedAt=0,checkedSize=0;
    bool secondPage=true;
    const auto contains=[&](uint32_t at,uint32_t size) noexcept {
        ++probes;checkedAt=at;checkedSize=size;
        return at>=0x10000u&&uint64_t(at)+size<=0x12000u&&
               (uint64_t(at)+size<=0x11000u||secondPage);
    };
    constexpr uint32_t player=0x10ef8u;
    assert(blackcoop::OriginalPlayerVectorReadable(player,0xA0u,contains));
    assert(checkedAt==player+0xA0u&&checkedSize==12u);
    assert(blackcoop::OriginalPlayerVectorReadable(player,0xF0u,contains));
    assert(checkedAt==player+0xF0u&&checkedSize==12u);
    assert(blackcoop::OriginalPlayerVectorReadable(player,0x100u,contains));
    assert(checkedAt==0x10ff8u&&checkedSize==12u);
    secondPage=false;
    assert(!blackcoop::OriginalPlayerVectorReadable(player,0x100u,contains));
    assert(blackcoop::OriginalPlayerVectorReadable(player,0xA0u,contains));
    assert(blackcoop::OriginalPlayerVectorReadable(player,0xF0u,contains));
    const unsigned before=probes;
    assert(!blackcoop::OriginalPlayerVectorReadable(0,0x100u,contains));
    assert(!blackcoop::OriginalPlayerVectorReadable(0xffffff00u,0x100u,contains));
    assert(!blackcoop::OriginalPlayerVectorReadable(0xffffff08u,0xF0u,contains));
    assert(!blackcoop::OriginalPlayerVectorReadable(0xffffff60u,0xA0u,contains));
    assert(!blackcoop::OriginalPlayerVectorReadable(player,0x104u,contains));
    assert(probes==before);
    std::cout<<"ORIGINAL_PLAYER_VECTOR_SPAN_BEFORE_READ_PASS exact eye/feet/forward spans, cross-page failure and overflow rejection; synthetic memory only\n";
    blackcoop::OriginalEyeCm out{};
    assert(blackcoop::QuantizeOriginalEye(1.234f,-2.0f,0.005f,out));
    assert(out.x==123&&out.y==-200&&out.z==0);
    assert(blackcoop::QuantizeOriginalEye(0.f,0.f,1.0f,out));
    assert(out.x==0&&out.y==0&&out.z==100);
    const auto nan=std::numeric_limits<float>::quiet_NaN();
    const auto inf=std::numeric_limits<float>::infinity();
    assert(!blackcoop::QuantizeOriginalEye(nan,0,0,out));
    assert(!blackcoop::QuantizeOriginalEye(0,inf,0,out));
    assert(!blackcoop::QuantizeOriginalEye(0,0,-inf,out));
    assert(!blackcoop::QuantizeOriginalEye(200001.f,0,0,out));
    assert(!blackcoop::QuantizeOriginalEye(0,0,-200001.f,out));
    assert(blackcoop::QuantizeOriginalEye(200000.f,-200000.f,0.f,out));
    assert(out.x==20000000&&out.y==-20000000);
    blackcoop::OriginalBodyFeetCm feet{};
    assert(blackcoop::QuantizeOriginalBodyFeet(-1.234f,3.f,.005f,feet));
    assert(feet.x==-123&&feet.y==300&&feet.z==0);
    assert(!blackcoop::QuantizeOriginalBodyFeet(nan,0.f,0.f,feet));
    assert(!blackcoop::QuantizeOriginalBodyFeet(0.f,inf,0.f,feet));
    assert(!blackcoop::QuantizeOriginalBodyFeet(0.f,0.f,200001.f,feet));
    int32_t yaw=900;
    assert(blackcoop::QuantizeOriginalForwardYaw(0.f,1.f,yaw)&&yaw==0);
    assert(blackcoop::QuantizeOriginalForwardYaw(1.f,0.f,yaw)&&yaw==9000);
    assert(blackcoop::QuantizeOriginalForwardYaw(-1.f,0.f,yaw)&&yaw==-9000);
    assert(blackcoop::QuantizeOriginalForwardYaw(0.f,-1.f,yaw)&&std::abs(yaw)==18000);
    assert(!blackcoop::QuantizeOriginalForwardYaw(0.f,0.f,yaw));
    assert(!blackcoop::QuantizeOriginalForwardYaw(nan,0.f,yaw));
    assert(!blackcoop::QuantizeOriginalForwardYaw(0.f,inf,yaw));
    assert(!blackcoop::QuantizeOriginalForwardYaw(3.f,0.f,yaw));
    float x=0,z=0;
    assert(blackcoop::RotateOriginalSoldierHorizontalBasis(0,1,0,9000,x,z));
    assert(std::fabs(x-1.f)<0.0001f&&std::fabs(z)<0.0001f);
    assert(blackcoop::RotateOriginalSoldierHorizontalBasis(0,1,0,-9000,x,z));
    assert(std::fabs(x+1.f)<0.0001f&&std::fabs(z)<0.0001f);
    assert(!blackcoop::RotateOriginalSoldierHorizontalBasis(nan,1,0,0,x,z));
    assert(!blackcoop::RotateOriginalSoldierHorizontalBasis(1,0,18001,0,x,z));
    blackcoop::OriginalHostNpcPublishCadence npcCadence;
    // PREPARE / connected players alone must not consume a scan attempt.
    assert(!npcCadence.Take(true,90,0x10000u,2,0,0,1000));
    assert(!npcCadence.Take(false,90,0x10000u,2,0,7,1000));
    assert(!npcCadence.Take(true,0,0x10000u,2,0,7,1000));
    assert(!npcCadence.Take(true,90,0x10000u,2,0,7,0));
    assert(npcCadence.Take(true,90,0x10000u,2,0,7,1001));
    assert(!npcCadence.Take(true,90,0x10000u,2,0,7,1200)); // 199 ms
    assert(npcCadence.Take(true,90,0x10000u,2,0,7,1201)); // 200 ms
    assert(!npcCadence.Take(false,90,0x10000u,2,0,7,1202));
    assert(!npcCadence.Take(true,90,0x10000u,2,0,0,1203));
    assert(!npcCadence.Take(true,90,0x10000u,2,0,7,1204)); // no reset after transient loss
    assert(!npcCadence.Take(true,90,0x10000u,2,0,7,1200)); // clock rollback
    assert(npcCadence.Take(true,91,0x10000u,2,0,7,1205)); // new original episode
    assert(!npcCadence.Take(true,91,0x10000u,2,0,7,1206));
    assert(npcCadence.Take(true,91,0x10000u,2,0,8,1207)); // new signed stage epoch
    assert(!npcCadence.Take(true,91,0x10000u,2,0,8,1406));
    assert(npcCadence.Take(true,91,0x10000u,2,0,8,1407));
    std::cout<<"ORIGINAL_HOST_NPC_COMMITTED_READ_CADENCE_PASS first eligible read, per-scope 200ms budget, no pre-COMMIT or transient reset; synthetic clock only\n";
    // A natural local NPC hit can advance the next full scan, not send
    // a damage event. Use deterministic original monotonic times.
    {
        blackcoop::OriginalHostNpcPublishCadence combat;
        constexpr uint32_t world=0x10000u,other=0x20000u;
        auto take=[&](uint64_t t){return combat.Take(true,10,world,2,0,7,t);};
        auto hit=[&](uint64_t t){combat.NoteNpcHit(10,world,2,0,t);};
        hit(999);
        assert(take(1000));
        assert(!take(1099));
        hit(1050);hit(1060);hit(1055);
        assert(!take(1099));
        assert(take(1100)); // exact early boundary
        assert(!take(1200)); // consume once, even after a failed capture
        assert(take(1300)); // ordinary 5 Hz
        hit(1299);
        combat.NoteNpcHit(11,world,2,0,1350);
        combat.NoteNpcHit(10,other,2,0,1350);
        combat.NoteNpcHit(10,world,3,0,1350);
        combat.NoteNpcHit(10,world,2,1,1350);
        assert(!take(1400));assert(take(1500));
        hit(1550);
        assert(!combat.Take(true,10,world,2,0,0,1560));
        hit(1570);
        assert(!take(1600));assert(take(1700));
        hit(1750);
        assert(!combat.Take(true,10,other,2,0,7,1800));
        hit(1801);
        assert(!take(1802));assert(take(1900));
        hit(1950);
        assert(!take(1899)); // rollback preserves periodic budget
        hit(1951);
        assert(!take(2000));assert(take(2100));
        hit(2150);
        assert(!take(2149)); // future hint is discarded
        assert(!take(2200));assert(take(2300));
        hit(2350);
        assert(combat.Take(true,10,world,2,0,8,2400));
        assert(!combat.Take(true,10,world,2,0,8,2500));
        assert(combat.Take(true,10,world,2,0,8,2600));
        combat.NoteNpcHit(10,world,2,0,2610);
        assert(combat.Take(true,10,world,2,0,8,2811));
        assert(!combat.Take(true,10,world,2,0,8,2911));
    }
    std::cout<<"ORIGINAL_HOST_NPC_HIT_REFRESH_PASS one bounded early capture, burst coalescing, invalid source/clock and replacement scope isolation; synthetic only\n";
    std::cout<<"ORIGINAL_PLAYER_EYE_AND_BODY_FEET_CONTRACT_PASS: original +0xF0 forward heading, actor +0xA0 feet, safe planar soldier orientation; not a remote physics actor or scene READY\n";
}
