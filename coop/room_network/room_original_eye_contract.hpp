// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Original BLACK local-player eye vector from pinned upstream hooks.cpp:
// player+0x100, floating XYZ (camera eye). Separate original body-feet
// source +0xA0 is from MIT PC port black_puppet_follow (pinned b2512fafd).
// Actual original actor forward aiming vector is player+0xF0..+0xFB:
// pinned original RanggaCasper/Black-Android hooks.cpp kPlayerForward.
// Heading is an ORIGINAL scene value, not a gamepad right-stick angle.
// Neither indicates engine-loaded scene, quest or rendered remote actor.
#pragma once
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>

namespace blackcoop {
// Source scan scheduling only: the authenticated host epoch must already
// have been observed. Java remains the authority for the exact ticket.
// A temporary loss of qualification cannot restart the 5 Hz budget.
// A positively witnessed natural local NPC health decrease can request
// one earlier scan, no faster than the existing 10 Hz eye sample limit.
class OriginalHostNpcPublishCadence final {
    uint32_t episode_=0,epoch_=0,world_=0;
    int level_=-1,stage_=-1;
    uint64_t lastAttempt_=0,hitAt_=0;
    bool MatchesLocal(uint32_t episode,uint32_t world,int level,int stage)const noexcept{
        return episode==episode_&&world==world_&&world&&
               level==level_&&stage==stage_;
    }
public:
    // The existing post-frame hit witness supplies only its scene and
    // observation time. Never use a pool slot or damage as a network key.
    // A hint requires an already attempted, matching committed scope.
    void NoteNpcHit(uint32_t episode,uint32_t world,int level,int stage,
                    uint64_t observedAt) noexcept {
        if(!lastAttempt_||!MatchesLocal(episode,world,level,stage)||
           !observedAt||observedAt<lastAttempt_||
           (hitAt_&&observedAt<hitAt_))return;
        hitAt_=observedAt;
    }
    bool Take(bool qualified,uint32_t episode,uint32_t world,int level,int stage,
              int32_t signedEpoch,uint64_t now) noexcept {
        if(!qualified||!episode||episode>0x7fffffffu||!world||
           level<0||level>7||stage<0||stage>15||signedEpoch<=0||!now){
            hitAt_=0;
            // Require a new scheduling attempt before a hint can be
            // armed after an observed loss of local qualification.
            world_=0;level_=stage_=-1;
            return false;
        }
        const auto epoch=static_cast<uint32_t>(signedEpoch);
        const bool sameBudget=episode==episode_&&epoch==epoch_&&lastAttempt_;
        if(!sameBudget||!MatchesLocal(episode,world,level,stage)){
            hitAt_=0;world_=0;level_=stage_=-1;
        }
        if(sameBudget){
            if(now<lastAttempt_){
                hitAt_=0;world_=0;level_=stage_=-1;return false;
            }
            if(hitAt_&&(now<hitAt_||now-hitAt_>200u))hitAt_=0;
            const auto elapsed=now-lastAttempt_;
            if(elapsed<200u&&(!hitAt_||elapsed<100u))return false;
        }
        // Consume on ATTEMPT even if the later read or JNI call fails.
        // Ordinary 200ms cadence and original per-episode/epoch budget
        // remain unchanged; a burst of hits cannot force extra retries.
        hitAt_=0;episode_=episode;epoch_=epoch;
        world_=world;level_=level;stage_=stage;lastAttempt_=now;
        return true;
    }
};
// Both observers are confined to the original game thread. A guest or a
// different thread cannot lend its hint to a host scan on this thread.
inline OriginalHostNpcPublishCadence& OriginalHostNpcCadence() noexcept {
    static thread_local OriginalHostNpcPublishCadence cadence;
    return cadence;
}
// Membership evidence only, not a stable NPC actor identity. Recheck every
// slot (including omitted slots) and both ends of the root read after JNI
// preparation. Nothing in this local witness crosses the network.
struct OriginalHostNpcSlotMembership {
    uint32_t model=0,controller=0;
};
template<class Read,class ValueCurrent>
inline bool OriginalHostNpcPoolStillCurrent(uint32_t root,
    const std::array<OriginalHostNpcSlotMembership,32>& captured,
    Read&& read,ValueCurrent&& valueCurrent) noexcept {
    constexpr uint32_t poolAddr=0x002D1980u,off=0xA0u,stride=0x3C0u;
    if(!root||uint64_t(root)+off+stride*32u>0x100000000ull)return false;
    uint32_t currentRoot=0;
    if(!read(poolAddr,currentRoot)||currentRoot!=root)return false;
    for(uint32_t i=0;i<32u;++i){
        const uint32_t slot=root+off+i*stride;
        uint32_t model=0,controller=0;
        if(!read(slot+0x320u,model)||!read(slot+0x324u,controller)||
           model!=captured[i].model||controller!=captured[i].controller)
            return false;
        // Only AI-owned, published rows carry values. A changed omitted
        // member is still rejected by the membership check above.
        if(model&&controller&&!valueCurrent(i,slot,model))return false;
    }
    return read(poolAddr,currentRoot)&&currentRoot==root;
}
template<class Read>
inline bool OriginalHostNpcPoolStillCurrent(uint32_t root,
    const std::array<OriginalHostNpcSlotMembership,32>& captured,
    Read&& read) noexcept {
    return OriginalHostNpcPoolStillCurrent(root,captured,read,
        [](uint32_t,uint32_t,uint32_t)noexcept{return true;});
}
// JNI preparation can retire the original scene while the pool membership
// stays numerically unchanged. Check the local scene on both sides of
// the complete membership read, immediately before the publication call.
// This is read-only admission, not a lifetime lease across JNI.
template<class SceneCurrent,class MembershipCurrent>
inline bool ConfirmOriginalHostNpcPublication(SceneCurrent&& sceneCurrent,
    MembershipCurrent&& membershipCurrent) noexcept {
    return sceneCurrent()&&membershipCurrent()&&sceneCurrent();
}
// Age is measured from the original vector sampling attempt, not JNI
// arrival. Requalifying the scene must not renew an earlier sample.
inline bool OriginalEyeSampleFresh(uint64_t sampledAt,uint64_t now)noexcept{
    return sampledAt&&now>=sampledAt&&now-sampledAt<=350u;
}
// Export a duration in milliseconds, never the absolute native clock.
// The final freshness check and duration derive from one clock reading.
inline bool OriginalEyeSampleAgeMs(uint64_t sampledAt,uint64_t now,
                                  uint32_t& ageMs)noexcept{
    if(!OriginalEyeSampleFresh(sampledAt,now))return false;
    ageMs=static_cast<uint32_t>(now-sampledAt);return true;
}
// Host NPC snapshots and host eye snapshots share the 350ms sender
// age budget. Retain the pre-scan time across the full final pool and
// scene recheck; a successful reread is not a new independent capture.
template<class Clock,class SceneCurrent,class MembershipCurrent>
inline bool ConfirmOriginalHostNpcTimedPublication(uint64_t sampledAt,
    Clock&& clock,SceneCurrent&& sceneCurrent,MembershipCurrent&& membershipCurrent,
    uint32_t& ageMs)noexcept{
    uint32_t before=0;
    return OriginalEyeSampleAgeMs(sampledAt,clock(),before)&&
        ConfirmOriginalHostNpcPublication(sceneCurrent,membershipCurrent)&&
        OriginalEyeSampleAgeMs(sampledAt,clock(),ageMs);
}
template<class Clock,class SceneCurrent>
inline bool ConfirmOriginalEyePublication(bool qualified,uint32_t sampledEpisode,
    uint32_t episode,uint32_t world,uint32_t player,uint64_t sampledAt,
    Clock&& clock,SceneCurrent&& sceneCurrent)noexcept{
    return qualified&&sampledEpisode&&sampledEpisode==episode&&
        world>=0x10000u&&!(world&3u)&&uint64_t(world)+0x5CC0u<=0x100000000ull&&
        uint64_t(world)+0x30u==player&&OriginalEyeSampleFresh(sampledAt,clock())&&
        sceneCurrent()&&OriginalEyeSampleFresh(sampledAt,clock());
}
// A valid original player identity alone does not establish that all
// three floats of each source vector are in committed guest pages.
// Keep address addition in 64 bits before the existing commitment probe.
template<class Contains>
inline bool OriginalPlayerVectorReadable(uint32_t player,uint32_t offset,
                                         Contains&& contains) noexcept {
    if(player<0x10000u||(offset!=0xA0u&&offset!=0xF0u&&offset!=0x100u))
        return false;
    const uint64_t address=uint64_t(player)+offset;
    return address+12u<=0x100000000ull&&
           contains(static_cast<uint32_t>(address),12u);
}
struct OriginalEyeCm {
    int32_t x=0,y=0,z=0;
};
struct OriginalBodyFeetCm {
    int32_t x=0,y=0,z=0;
};
inline bool QuantizeOriginalEye(float x,float y,float z,
                               OriginalEyeCm& result) noexcept {
    const auto safe=[](float n)noexcept{
        return std::isfinite(n)&&std::fabs(n)<=200000.0f;
    };
    if(!safe(x)||!safe(y)||!safe(z))return false;
    const double cx=std::round(static_cast<double>(x)*100.0);
    const double cy=std::round(static_cast<double>(y)*100.0);
    const double cz=std::round(static_cast<double>(z)*100.0);
    if(std::fabs(cx)>20000000.0||std::fabs(cy)>20000000.0||
       std::fabs(cz)>20000000.0)return false;
    result={static_cast<int32_t>(cx),static_cast<int32_t>(cy),
            static_cast<int32_t>(cz)};
    return true;
}
// BODY orientation from the ORIGINAL actor's gun/aim forward vector.
// Horizontal vector angles use signed centidegrees [-18000,18000]. No yaw
// is invented from the Xbox stick or from a remote packet's raw address.
inline bool QuantizeOriginalForwardYaw(float forwardX,float forwardZ,
                                      int32_t& yawCentiDeg)noexcept{
    if(!std::isfinite(forwardX)||!std::isfinite(forwardZ)||
       std::fabs(forwardX)>2.0f||std::fabs(forwardZ)>2.0f)return false;
    const double norm=static_cast<double>(forwardX)*forwardX+
                      static_cast<double>(forwardZ)*forwardZ;
    if(norm<0.0025||norm>4.0)return false;
    constexpr double kRadToCentiDeg=18000.0/3.14159265358979323846;
    const double angle=std::round(std::atan2(
        static_cast<double>(forwardX),static_cast<double>(forwardZ))*kRadToCentiDeg);
    if(!std::isfinite(angle)||angle< -18000.0||angle>18000.0)return false;
    yawCentiDeg=static_cast<int32_t>(angle);return true;
}
// Apply a delta between TWO source-verified headings to the original
// soldier's horizontal basis. Leaves pitch/y untouched; not an NPC actor.
inline bool RotateOriginalSoldierHorizontalBasis(
    float x,float z,int32_t originalYaw,int32_t remoteYaw,
    float& outputX,float& outputZ)noexcept{
    if(!std::isfinite(x)||!std::isfinite(z)||
       std::fabs(x)>4.f||std::fabs(z)>4.f||
       originalYaw< -18000||originalYaw>18000||
       remoteYaw< -18000||remoteYaw>18000)return false;
    constexpr double kCentiDegToRad=3.14159265358979323846/18000.0;
    const double delta=(static_cast<double>(remoteYaw)-originalYaw)*kCentiDegToRad;
    const double co=std::cos(delta),si=std::sin(delta);
    const double nx=co*static_cast<double>(x)+si*static_cast<double>(z);
    const double nz=co*static_cast<double>(z)-si*static_cast<double>(x);
    if(!std::isfinite(nx)||!std::isfinite(nz))return false;
    outputX=static_cast<float>(nx);outputZ=static_cast<float>(nz);return true;
}
inline bool QuantizeOriginalBodyFeet(float x,float y,float z,OriginalBodyFeetCm& result)noexcept{
    OriginalEyeCm valid{};
    if(!QuantizeOriginalEye(x,y,z,valid))return false;
    result={valid.x,valid.y,valid.z};return true;
}
// Detached wire-domain values only. Reuse the SAME checked decoder for
// the original capture and final comparison after JNI preparation.
struct OriginalHostNpcWireValue {
    int32_t x=0,y=0,z=0,health=0,dead=0;
    bool operator==(const OriginalHostNpcWireValue&)const noexcept=default;
};
template<class Read32,class Read8,class Contains>
inline bool ReadOriginalHostNpcWireValue(uint32_t slot,uint32_t model,
    Read32&& read32,Read8&& read8,Contains&& contains,
    OriginalHostNpcWireValue& out) noexcept {
    if(!slot||!model||uint64_t(slot)+0x3C0u>0x100000000ull||
       uint64_t(model)+0x60u>0x100000000ull||!contains(model,0x60u))return false;
    uint32_t x=0,y=0,z=0,hpBits=0,dying=0;
    uint8_t dead=0;
    if(!read32(slot+0xA0u,x)||!read32(slot+0xA4u,y)||
       !read32(slot+0xA8u,z)||!read32(slot+0x2F0u,hpBits)||
       !read32(slot+0x384u,dying)||!read8(slot+0x3ADu,dead))return false;
    OriginalBodyFeetCm feet{};
    const float hp=std::bit_cast<float>(hpBits);
    if(!QuantizeOriginalBodyFeet(std::bit_cast<float>(x),std::bit_cast<float>(y),
                                std::bit_cast<float>(z),feet)||
       !std::isfinite(hp)||hp< -10000.0f||hp>10000.0f)return false;
    const float clampedHealth=hp<0.0f?0.0f:hp;
    const int32_t health=static_cast<int32_t>(
        std::round(static_cast<double>(clampedHealth)*100.0));
    out={feet.x,feet.y,feet.z,health,(dying||dead||hp<=0.0f)?1:0};
    return true;
}
// Full bounded second observation in the published quantized domain.
// Membership, omitted slots, model spans and every sent field must agree.
// No atomic allocation/engine-frame lifetime proof is inferred.
template<class Read,class ReadValue>
inline bool OriginalHostNpcSnapshotStillCurrent(uint32_t root,
    const std::array<OriginalHostNpcSlotMembership,32>& membership,
    const std::array<OriginalHostNpcWireValue,32>& values,
    Read&& read,ReadValue&& readValue) noexcept {
    return OriginalHostNpcPoolStillCurrent(root,membership,read,
        [&](uint32_t i,uint32_t slot,uint32_t model)noexcept{
            OriginalHostNpcWireValue current{};
            return readValue(slot,model,current)&&current==values[i];
        });
}
} // namespace blackcoop
