// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include <jni.h>
#include <android/log.h>
#include "../room_network/room_original_scene_lifetime_trace.hpp"
#if !defined(__aarch64__) || !defined(__ANDROID__)
#error This fixture must execute Android AArch64 native code.
#endif

using namespace blackcoop;
// These are synthetic inputs to the real detached diagnostic contracts.
// No guest addresses are dereferenced; no original engine is linked.
extern "C" JNIEXPORT jboolean JNICALL
Java_org_bocoop_arm64smoke_SceneGapActivity_emitSceneGap(JNIEnv*,jclass,jint phase){
    static OriginalFrameGapTrace frame;
    static OriginalLifetimeGapTrace lifetime;
    static int accepted=0;
    const OriginalFrameSceneScope scope{1,0x100000u,0,1};
    if(phase!=accepted+1||phase>2)return JNI_FALSE;
    if(phase==1){
        frame.Eye(scope,100);
        lifetime.Eye(scope,ObserveOriginalBoundarySnapshot(),{0x6000u,9,1});
        frame.Enter();frame.Post(scope);
    }else{
        frame.Enter();frame.Post(scope);frame.Enter();frame.Post(scope);
        frame.EyeSkipped(OriginalEyeSkip::Throttle);
        frame.EyeSkipped(OriginalEyeSkip::Yaw);
        OriginalObservedBoundaryScope unload(OriginalBoundaryKind::Unload);
    }
    const auto gap=frame.Eye(scope,phase==1?600u:1901u);
    const auto life=lifetime.Eye(scope,ObserveOriginalBoundarySnapshot(),
                                {0x6000u,phase==1?9u:10u,1});
    if(!gap.report)return JNI_FALSE;
    __android_log_print(ANDROID_LOG_INFO,"BLACK",
        "OriginalSceneGapV2 gap=%u entry=%u post=%u faults=%u skips=%u boundaries=%u backing=%u",
        gap.gapBucket,gap.entryBucket,gap.postBucket,gap.faults,gap.skips,
        life.boundaryMask,life.backingCategory);
    // Deliberately synthetic gate bits: exercise the production log format
    // and collector's anchor handling, NOT the original scene predicate.
    __android_log_print(ANDROID_LOG_INFO,"BLACK","OriginalSceneGate mask=%u",
                        phase==1?7u:4095u);
    if(phase==1){
        for(unsigned i=1;i<=4;++i)
            __android_log_print(ANDROID_LOG_INFO,"BLACK","BOFixtureSceneGap anchor=%u",i);
    }else{
        __android_log_print(ANDROID_LOG_INFO,"BLACK","BOFixtureSceneGap final=1");
    }
    accepted=phase;
    return JNI_TRUE;
}
