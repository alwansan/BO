// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Offline JVM JNI fixture. Not the Android activity or live guest poll.
#include "guest_committed_pose_ingress.hpp"
#include "guest_committed_puppet_values.hpp"
#include "committed_body_display_consumer.hpp"
#include <jni.h>
#include <array>
#include <cassert>

namespace {
using namespace bo_story;
using namespace bo_bridge;
using namespace blackcoop;
struct Stream {
    GuestMissionBarrier mission;
    OriginalGuestPreparedStoryInbox prepared;
    OriginalGuestLaunchMatchGate launch;
    CommittedBodyDisplayConsumer display;
    OriginalGuestHostWorldInbox players;
    OriginalGuestHostNpcInbox npcs;
    OriginalGuestCanonicalSourceBarrier barrier;
    OriginalPuppetCanonicalPoseGate gate;
    OriginalBotLookPlan plan{};
    std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
    std::array<uint64_t,5> generations{0,11,22,33,44};
    MissionTicket ticket{};
    OriginalGuestLaunchMatchKey expected{};
    uint64_t nativeScene=0,lastChecked=0;
    uint32_t tick=0;
};
// Retain the same guest instance across both stages for each room size.
// No engine addresses, real room credentials, or Android hooks.
std::array<Stream,25> streams{};
Stream& guestStream(jint count,jint self)noexcept{
    return streams[std::size_t(count)*5u+std::size_t(self)];
}
}
extern "C" JNIEXPORT jint JNICALL
Java_com_racas_black_coop_CommittedHostReadbackWireFixture_prepareStage(
    JNIEnv* env,jclass,jint count,jint stage,jint self,jintArray prepared,jlong observedAt){
    if(!env||!prepared||count<2||count>4||stage<1||stage>2||
       self<2||self>count||observedAt<=0||env->GetArrayLength(prepared)!=8||
       env->ExceptionCheck())return -1;
    std::array<jint,8> raw{};
    env->GetIntArrayRegion(prepared,0,8,raw.data());
    if(env->ExceptionCheck())return -1;
    std::array<int32_t,8> words{};
    for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
    const auto mask=uint8_t((1u<<count)-1u);
    const MissionTicket next{201,uint64_t(1299+stage),0,uint32_t(stage),
        uint32_t(1309+stage),mask};
    auto& stream=guestStream(count,self);
    const auto at=uint64_t(observedAt);
    const auto episode=uint32_t(139+stage);
    const uint64_t nativeScene=uint64_t(200+4*(stage-1)+self);
    if(words!=std::array<int32_t,8>{int32_t(next.scene_epoch),0,stage,42,0,
            int32_t(next.nonce),self,mask})return -1;
    uint8_t retired=0;
    if(stage==1){
        assert(!stream.tick&&!stream.ticket.session);
        assert(stream.mission.AcceptPrepare(next,uint8_t(self),true));
    }else{
        assert(stream.ticket.stage==1&&stream.tick==uint32_t(count+2)&&
            stream.lastChecked&&stream.players.Fresh(stream.lastChecked));
        const auto previous=stream.ticket;
        const auto prior=ReadCommittedGuestPuppetValues(stream.mission,previous,
            stream.expected,stream.nativeScene,stream.barrier,stream.players,stream.npcs,
            stream.gate,stream.pool,stream.generations,true,true,stream.lastChecked);
        assert(prior&&prior->count==count-1);
        assert(stream.mission.AcceptNextPrepare(previous,next,true));
        // The old values are still fresh at their own local read clock.
        // PREPARE, not a conveniently elapsed timeout, retires the view.
        const auto unavailable=ReadCommittedGuestPuppetValues(stream.mission,previous,
            stream.expected,stream.nativeScene,stream.barrier,stream.players,stream.npcs,
            stream.gate,stream.pool,stream.generations,true,true,stream.lastChecked);
        assert(!unavailable&&!stream.mission.MatchesCommitted(next,uint8_t(self)));
        BodyDisplayChange hidden{};
        assert(stream.display.Poll(previous,uint8_t(self),1,unavailable,hidden));
        retired=hidden.retiredMask;
        assert(retired==uint8_t(mask&~(1u<<(self-1)))&&!hidden.current.visibleMask);
        // Independently simulated original unload and new scene lifetime,
        // not inferred from network PREPARE or a display retirement.
        stream.launch.RetireOriginalUnload(stream.expected.originalEpisode);
        stream.players.InvalidateValues();stream.npcs.InvalidateValues();
        stream.barrier.Reset();assert(stream.gate.Reset());
        stream.generations={0,111,122,133,144};
    }
    stream.ticket=next;stream.nativeScene=nativeScene;stream.tick=0;stream.lastChecked=0;
    // The actual prepared-source and launch-match contracts consume the
    // decoded Java fixture ticket and independent synthetic original events.
    stream.launch.ObserveOriginalLaunchAttempt(episode);
    stream.prepared.BeginLaunch(episode);
    bool accepted=false;
    assert(stream.prepared.IngestAfterRead(words.data(),words.size(),at,at+1,&accepted)==
        (stage==1?76:77)&&accepted);
    assert(stream.prepared.PinLaunch(episode,at));
    OriginalGuestPreparedStory plan{};
    assert(stream.prepared.FreshForLaunch(episode,at+1,plan));
    assert(stream.launch.ObserveOriginalStreamingEntry(episode,0,stage,&plan)==78);
    for(unsigned i=1;i<=30;++i)
        assert(stream.launch.ObserveOriginalRunningWorld(episode,uint32_t(nativeScene),
            0,stage,true)==(i==30?81:0));
    assert(stream.launch.ReadMatchedKey(stream.expected,uint32_t(nativeScene)));
    assert(stream.expected.originalEpisode==episode&&stream.expected.sceneEpoch==next.scene_epoch&&
        stream.expected.rosterRevision==42&&stream.expected.tokenLo==next.nonce&&
        stream.expected.selfSlot==self&&stream.expected.participants==mask);
    assert(stream.mission.MarkActuallyLoaded(next.mission,next.stage,next.scene_epoch));
    assert(stream.mission.AcceptCommit(next,true));
    stream.pool[7]={111u+uint32_t(self),222,333,444,555};
    for(uint8_t i=0;i<3;++i)
        stream.pool[31-i]={0,0,uint32_t(10+i),uint32_t(20+i),uint32_t(30+i)};
    OriginalBotPuppetPlanner planner;
    assert(planner.Bind(next.scene_epoch,uint8_t(self),mask,true,true));
    assert(planner.Plan(stream.pool,stream.generations,stream.plan));
    assert(stream.gate.Arm(next.scene_epoch,next.nonce,uint8_t(self),mask,true,true));
    return jint(retired);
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
    auto& stream=guestStream(count,self);
    if(stream.ticket!=ticket||!stream.nativeScene)return nullptr;
    const auto expected=stream.expected;
    OriginalGuestLaunchMatchKey live{},decoded{};
    if(!stream.launch.ReadMatchedKey(live,uint32_t(stream.nativeScene))||
       !SameOriginalGuestCanonicalScope(live,expected))return nullptr;
    if(!DecodeOriginalGuestCanonicalScope(safe.data(),std::size_t(n),decoded)||
       !SameOriginalGuestCanonicalScope(expected,decoded)||safe[11]!=count||
       safe[std::size_t(n)-1]!=40+10*self)return nullptr;
    const auto at=uint64_t(queryStarted),checkedAt=at+3;
    const auto budget=uint32_t(safe[std::size_t(n)-1]);
    const uint64_t nativeScene=stream.nativeScene;
    const uint32_t nextTick=stream.tick+1;
    if(safe[9]!=int32_t(nextTick))return nullptr;
    if(!stream.tick){
        assert(stream.mission.MatchesCommitted(ticket,uint8_t(self)));
        const int32_t emptyNpc[]={int32_t(ticket.scene_epoch),1,0};
        assert(stream.npcs.IngestScoped(expected,emptyNpc,3,at+1,100));
    }
    // Actual JNI-returned words, not a precomputed native projection.
    const auto pose=IngestCommittedGuestPoseFrame(stream.mission,ticket,expected,true,
        stream.players,std::span<const int32_t>(safe.data()+kOriginalCanonicalScopeWords,
            std::size_t(n)-kOriginalCanonicalScopeWords-1u),at,budget,
        [checkedAt]()noexcept{return checkedAt;});
    if(!pose||pose->tick!=nextTick||pose->receiptMs!=at)return nullptr;
    stream.tick=nextTick;stream.lastChecked=checkedAt;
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
    BodyDisplayChange display{};
    assert(stream.display.Poll(ticket,uint8_t(self),uint64_t(stage),bodies,display));
    const auto others=uint8_t(mask&~(1u<<(self-1)));
    assert(display.current.visibleMask==(visible?others:0)&&!display.retiredMask);
    if(visible){
        assert(display.addedMask==(nextTick==3?others:0));
        assert(display.current.localLifetime==uint64_t(stage)&&display.current.ticket==ticket);
    }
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
