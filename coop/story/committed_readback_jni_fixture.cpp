// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Offline JVM JNI fixture. Not the Android activity or live guest poll.
#include "guest_committed_pose_ingress.hpp"
#include "guest_committed_puppet_values.hpp"
#include <jni.h>
#include <array>
#include <cassert>

namespace {
using namespace bo_story;
using namespace bo_bridge;
using namespace blackcoop;
struct Stream {
    GuestMissionBarrier mission;
    OriginalGuestHostWorldInbox players;
    OriginalGuestHostNpcInbox npcs;
    OriginalGuestCanonicalSourceBarrier barrier;
    OriginalPuppetCanonicalPoseGate gate;
    OriginalBotLookPlan plan{};
    std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
    std::array<uint64_t,5> generations{0,11,22,33,44};
    uint32_t tick=0;
};
// One independently selected synthetic lifetime for each fixture stream.
// No engine addresses, real room credentials, or Android hooks.
std::array<Stream,5u*3u*5u> streams{};
}
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostReadbackWireFixture_consumePacked(
    JNIEnv* env,jclass,jint count,jint stage,jint self,jintArray envelope,jlong queryStarted){
    if(!env||!envelope||count<2||count>4||stage<1||stage>2||
       self<2||self>count||queryStarted<=0)return nullptr;
    const jsize n=env->GetArrayLength(envelope);
    if(env->ExceptionCheck()||n!=13+6*count)return nullptr;
    std::array<jint,37> received{};
    env->GetIntArrayRegion(envelope,0,n,received.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,37> safe{};
    for(jsize i=0;i<n;++i)safe[static_cast<std::size_t>(i)]=int32_t(received[static_cast<std::size_t>(i)]);
    const auto mask=uint8_t((1u<<count)-1u);
    const MissionTicket ticket{201,uint64_t(1299+stage),0,uint32_t(stage),
        uint32_t(1309+stage),mask};
    OriginalGuestLaunchMatchKey expected{};
    expected.originalEpisode=uint32_t(139+stage);
    expected.sceneEpoch=ticket.scene_epoch;expected.rosterRevision=42;
    expected.tokenLo=uint32_t(ticket.nonce);expected.stage=uint8_t(stage);
    expected.selfSlot=uint8_t(self);expected.participants=mask;
    OriginalGuestLaunchMatchKey decoded{};
    if(!DecodeOriginalGuestCanonicalScope(safe.data(),std::size_t(n),decoded)||
       !SameOriginalGuestCanonicalScope(expected,decoded)||safe[11]!=count||
       safe[std::size_t(n)-1]!=40+10*self)return nullptr;
    const auto at=uint64_t(queryStarted),checkedAt=at+3;
    const auto budget=uint32_t(safe[std::size_t(n)-1]);
    const uint64_t nativeScene=uint64_t(200+4*(stage-1)+self);
    auto& stream=streams[(std::size_t(count)*3u+std::size_t(stage))*5u+std::size_t(self)];
    const uint32_t nextTick=stream.tick+1;
    if(safe[9]!=int32_t(nextTick))return nullptr;
    if(!stream.tick){
        // Explicit synthetic mission/lifetime premises; not native loading.
        assert(stream.mission.AcceptPrepare(ticket,uint8_t(self),true));
        assert(stream.mission.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
        assert(stream.mission.AcceptCommit(ticket,true));
        stream.pool[7]={111u+uint32_t(self),222,333,444,555};
        for(uint8_t i=0;i<3;++i)
            stream.pool[31-i]={0,0,uint32_t(10+i),uint32_t(20+i),uint32_t(30+i)};
        OriginalBotPuppetPlanner planner;
        assert(planner.Bind(ticket.scene_epoch,uint8_t(self),mask,true,true));
        assert(planner.Plan(stream.pool,stream.generations,stream.plan));
        assert(stream.gate.Arm(ticket.scene_epoch,ticket.nonce,uint8_t(self),mask,true,true));
        const int32_t emptyNpc[]={int32_t(ticket.scene_epoch),1,0};
        assert(stream.npcs.IngestScoped(expected,emptyNpc,3,at+1,100));
    }
    // Actual JNI-returned words, not a precomputed native projection.
    const auto pose=IngestCommittedGuestPoseFrame(stream.mission,ticket,expected,true,
        stream.players,std::span<const int32_t>(safe.data()+kOriginalCanonicalScopeWords,
            std::size_t(n)-kOriginalCanonicalScopeWords-1u),at,budget,
        [checkedAt]()noexcept{return checkedAt;});
    if(!pose||pose->tick!=nextTick||pose->receiptMs!=at)return nullptr;
    stream.tick=nextTick;
    assert(stream.players.Fresh(at+budget)&&!stream.players.Fresh(at+budget+1));
    const bool visible=stream.barrier.Observe(expected,nativeScene,stream.players,stream.npcs,checkedAt);
    assert(visible==(nextTick>=3));
    if(visible){
        PuppetPoseBatch accepted{};
        const bool ok=nextTick==3?
            stream.gate.Accept(stream.plan,stream.pool,stream.generations,*pose,checkedAt,accepted):
            stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,checkedAt,accepted);
        assert(ok);
    }
    const auto bodies=ReadCommittedGuestPuppetValues(stream.mission,ticket,expected,nativeScene,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
        true,true,checkedAt);
    assert(bool(bodies)==visible);
    // Return actual detached body values across JNI for Java to compare.
    std::array<jint,22> result{};
    result[0]=jint(ticket.scene_epoch);result[1]=jint(nextTick);
    result[2]=self;result[3]=bodies?jint(bodies->count):0;
    std::size_t words=4;
    if(bodies){
        assert(bodies->count==count-1&&bodies->receiptMs==at&&bodies->sourceTick==nextTick);
        for(uint8_t i=0;i<bodies->count;++i){
            const auto& row=bodies->humans[i];
            assert(row.id!=self);
            const jint fields[]={jint(row.id),row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags};
            for(auto value:fields)result[words++]=value;
        }
    }
    auto out=env->NewIntArray(static_cast<jsize>(words));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,static_cast<jsize>(words),result.data());
    return env->ExceptionCheck()?nullptr:out;
}
