// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Offline JVM JNI input fixture. No Android, TLS connection, or engine IO.
#include "../bridge/host_control_frame.hpp"
#include <jni.h>
#include <array>
#include <cassert>
#include <chrono>

namespace {
using namespace blackcoop;
using namespace bo_bridge;
using Clock=std::chrono::steady_clock;
using std::chrono::milliseconds;
struct Stream {
    OriginalHostHumanInbox inbox;
    int stage=0,sequence=0;
};
// The owner thread and each room's inbox persist across both stages.
std::array<Stream,5> streams{};
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_consumeInputBatch(
    JNIEnv* env,jclass,jint count,jint stage,jint sequence,jintArray envelope,jlong queryStarted){
    if(!env||!envelope||count<2||count>4||stage<1||stage>2||
       sequence<1||sequence>count+1||queryStarted<=0)return nullptr;
    const jsize n=env->GetArrayLength(envelope);
    if(env->ExceptionCheck()||n!=13+9*(count-1))return nullptr;
    std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> received{};
    env->GetIntArrayRegion(envelope,0,n,received.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
    for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(received[std::size_t(i)]);
    const auto mask=uint8_t((1u<<count)-1u);
    const auto remote=uint8_t(mask&~1u);
    const auto epoch=uint32_t(1309+stage);
    // Independent positive fixture scope. Not transport authentication.
    const std::array<int32_t,13> expected{90+stage,0,stage,42,0,
        1299+stage,mask,201,22,33,44,int32_t(epoch),count-1};
    for(std::size_t i=0;i<expected.size();++i)
        if(words[i]!=expected[i])return nullptr;
    auto& stream=streams[std::size_t(count)];
    const auto at=Clock::time_point{milliseconds(queryStarted)};
    const auto acceptedAt=at+milliseconds(2);
    const auto checkedAt=at+milliseconds(3);
    const bool newStage=stream.stage!=stage;
    if(newStage){
        if(sequence!=1||stream.stage!=stage-1)return nullptr;
        if(stage==2){
            // Old stage remains fresh at the new query clock. Retirement
            // must be due to the new scope, not elapsed input hold.
            HostControlFrame old{};
            assert(stream.sequence==count+1&&
                ReadHostControlFrame(stream.inbox,epoch-1,mask,at,old)&&
                old.freshMask==remote);
        }
    }else if(sequence!=stream.sequence+1)return nullptr;
    if(stream.inbox.IngestScoped(words.data(),std::size_t(n),acceptedAt,at,
        [checkedAt]()noexcept{return checkedAt;})!=unsigned(count-1))return nullptr;
    if(newStage&&stage==2){
        HostControlFrame old{};
        assert(!ReadHostControlFrame(stream.inbox,epoch-1,mask,checkedAt,old));
    }
    stream.stage=stage;stream.sequence=sequence;
    HostControlFrame current{};
    if(!ReadHostControlFrame(stream.inbox,epoch,mask,checkedAt,current)||
       current.freshMask!=remote)return nullptr;
    auto freshAt=[&](Clock::time_point time)noexcept -> uint8_t{
        HostControlFrame frame{};
        assert(ReadHostControlFrame(stream.inbox,epoch,mask,time,frame));
        return frame.freshMask;
    };
    // The 20ms receive budget includes JNI transfer time. The independent
    // 75ms native hold ends relative to acceptance, not query start.
    std::array<jint,34> result{};
    result[0]=jint(current.epoch);result[1]=current.participants;
    result[2]=current.freshMask;
    result[3]=freshAt(at+milliseconds(20));
    result[4]=freshAt(at+milliseconds(21));
    result[5]=freshAt(acceptedAt+milliseconds(75));
    result[6]=freshAt(acceptedAt+milliseconds(76));
    std::size_t used=7;
    for(uint8_t peer=2;peer<=uint8_t(count);++peer){
        const auto& row=current.remote[peer-2];
        assert(row.peer==peer&&row.sequence==uint32_t(sequence)&&row.sceneEpoch==epoch);
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint value:fields)result[used++]=value;
    }
    auto out=env->NewIntArray(static_cast<jsize>(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,static_cast<jsize>(used),result.data());
    return env->ExceptionCheck()?nullptr:out;
}
