#include "room_original_eye_contract.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
int main(){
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
    assert(!npcCadence.Take(true,90,0,1000));
    assert(!npcCadence.Take(false,90,7,1000));
    assert(!npcCadence.Take(true,0,7,1000));
    assert(!npcCadence.Take(true,90,7,0));
    assert(npcCadence.Take(true,90,7,1001));
    assert(!npcCadence.Take(true,90,7,1200)); // 199 ms
    assert(npcCadence.Take(true,90,7,1201)); // 200 ms
    assert(!npcCadence.Take(false,90,7,1202));
    assert(!npcCadence.Take(true,90,0,1203));
    assert(!npcCadence.Take(true,90,7,1204)); // no reset after transient loss
    assert(!npcCadence.Take(true,90,7,1200)); // clock rollback
    assert(npcCadence.Take(true,91,7,1205)); // new original episode
    assert(!npcCadence.Take(true,91,7,1206));
    assert(npcCadence.Take(true,91,8,1207)); // new signed stage epoch
    assert(!npcCadence.Take(true,91,8,1406));
    assert(npcCadence.Take(true,91,8,1407));
    std::cout<<"ORIGINAL_HOST_NPC_COMMITTED_READ_CADENCE_PASS first eligible read, per-scope 200ms budget, no pre-COMMIT or transient reset; synthetic clock only\n";
    std::cout<<"ORIGINAL_PLAYER_EYE_AND_BODY_FEET_CONTRACT_PASS: original +0xF0 forward heading, actor +0xA0 feet, safe planar soldier orientation; not a remote physics actor or scene READY\n";
}
