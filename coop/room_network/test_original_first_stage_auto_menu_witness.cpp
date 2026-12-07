// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Actual staged auto-menu witness, pinned original layout, synthetic memory
// and JNI/SDL shims only. No original engine, assets, or live room.
#include <array>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string_view>
#include <vector>

namespace fixture {
std::vector<uint8_t> memory(0x400000u, 0);
std::array<int32_t, 8> plan{23, 0, 1, 17, 0, 19, 1, 3};
std::vector<int32_t> events;
uint64_t now = 1000;
uint32_t blockedPage = 0; // fixture-only inaccessible guest page
unsigned polls = 0, preparedPolls = 0;
unsigned changeAtPlanPoll = 0;
void (*changePlanOrMenu)() = nullptr;
void (*changeOnPreparedRead)() = nullptr;
int activity, cls, planMethod, preparedMethod, eventMethod, array;
int bodyMethod,bodyArray;
int canonicalWorldMethod,canonicalNpcMethod,canonicalWorldArray,canonicalNpcArray;
std::array<int32_t,25> canonicalWorld{9,2,0,3,0,0,2,3,
    17,1,2,2,1,100,200,300,0,0,2,120,200,300,0,0,350};
std::array<int32_t,18> canonicalNpc{9,2,0,3,0,0,2,3,
    17,1,1,0,10,20,30,100,0,350};
void (*changeOnCanonicalRead)()=nullptr;
unsigned canonicalPolls=0;
std::array<int32_t,11> bodies{17,2,1,2,1,1,100,200,300,0,0};
void (*changeOnBodyRead)()=nullptr;
bool bodyTombstone=false;
int refs = 0, localFrameBase = -1;
// Only the input-bridge-failure role changes these synthetic JNI results.
unsigned inputBridgeFault=0,activityGets=0,classGets=0;
bool exceptionPending=false;
int unloadMethod;
std::vector<std::array<int32_t,3>> unloads;

template <class T>
void put(std::vector<uint8_t>& bytes, uint32_t at, T value) {
    assert(uint64_t(at) + sizeof(T) <= bytes.size());
    std::memcpy(bytes.data() + at, &value, sizeof(T));
}
}

using jint = int32_t;
using jboolean = uint8_t;
using jsize = int32_t;
using jobject = void*;
using jclass = void*;
using jmethodID = void*;
using jintArray = void*;
struct JNIEnv {
    jclass GetObjectClass(jobject obj) {
        assert(obj == &fixture::activity&&!fixture::exceptionPending);
        ++fixture::classGets;
        if(fixture::inputBridgeFault==3)return nullptr;
        if(fixture::inputBridgeFault==4){
            fixture::exceptionPending=true;return nullptr;
        }
        ++fixture::refs;
        if(fixture::inputBridgeFault==5)fixture::exceptionPending=true;
        return &fixture::cls;
    }
    jmethodID GetMethodID(jclass c, const char* name, const char* signature) {
        assert(c == &fixture::cls&&!fixture::inputBridgeFault&&!fixture::exceptionPending);
        if (std::string_view(name) == "coopPollFirstStageAutoMenuPlanFromOriginalFrontend") {
            assert(std::string_view(signature) == "()[I");
            return &fixture::planMethod;
        }
        if (std::string_view(name) == "coopPollGuestPreparedStoryFromOriginalFrontend") {
            assert(std::string_view(signature) == "()[I");
            return &fixture::preparedMethod;
        }
        if(std::string_view(name)=="coopPollHostWorldSnapshotFromGameThread"){
            assert(std::string_view(signature)=="()[I");return &fixture::canonicalWorldMethod;
        }
        if(std::string_view(name)=="coopPollHostOriginalNpcWorldFromGameThread"){
            assert(std::string_view(signature)=="()[I");return &fixture::canonicalNpcMethod;
        }
        if (std::string_view(name) == "coopPollAllOtherHumanBodiesFromGameThread") {
            assert(std::string_view(signature)=="()[I");
            return &fixture::bodyMethod;
        }
        if (std::string_view(name) == "coopRetireOriginalSceneUnload") {
            assert(std::string_view(signature) == "(III)V");
            return &fixture::unloadMethod;
        }
        assert(std::string_view(name) == "coopRecordWorldTick");
        assert(std::string_view(signature) == "(I)V");
        return &fixture::eventMethod;
    }
    jobject CallObjectMethod(jobject obj, jmethodID method) {
        assert(obj == &fixture::activity);
        if(method==&fixture::canonicalWorldMethod||method==&fixture::canonicalNpcMethod){
            ++fixture::canonicalPolls;
            if(auto change=fixture::changeOnCanonicalRead){
                fixture::changeOnCanonicalRead=nullptr;change();
            }
            ++fixture::refs;
            return method==&fixture::canonicalWorldMethod?&fixture::canonicalWorldArray:&fixture::canonicalNpcArray;
        }
        if(method==&fixture::bodyMethod){
            if(auto change=fixture::changeOnBodyRead){
                fixture::changeOnBodyRead=nullptr;change();
            }
            ++fixture::refs;return &fixture::bodyArray;
        }
        assert(method == &fixture::planMethod || method == &fixture::preparedMethod);
        if (method == &fixture::planMethod) {
            ++fixture::polls;
            if(fixture::changePlanOrMenu&&fixture::polls==fixture::changeAtPlanPoll)
                fixture::changePlanOrMenu();
        } else {
            ++fixture::preparedPolls;
            if(auto change=fixture::changeOnPreparedRead){
                fixture::changeOnPreparedRead=nullptr;
                change();
            }
        }
        ++fixture::refs;
        return &fixture::array;
    }
    void CallVoidMethod(jobject obj, jmethodID method, jint code) {
        assert(obj == &fixture::activity && method == &fixture::eventMethod);
        fixture::events.push_back(code);
    }
    void CallVoidMethod(jobject obj,jmethodID method,jint episode,jint level,jint stage) {
        assert(obj==&fixture::activity&&method==&fixture::unloadMethod);
        fixture::unloads.push_back({episode,level,stage});
    }
    jint PushLocalFrame(jint capacity) {
        assert(capacity>=2&&fixture::localFrameBase==-1);
        fixture::localFrameBase=fixture::refs;
        return 0;
    }
    jobject PopLocalFrame(jobject retained) {
        assert(retained==nullptr&&fixture::localFrameBase>=0);
        fixture::refs=fixture::localFrameBase;
        fixture::localFrameBase=-1;
        return nullptr;
    }
    jsize GetArrayLength(jintArray arr) {
        if(arr==&fixture::canonicalWorldArray)return 25;
        if(arr==&fixture::canonicalNpcArray)return 18;
        if(arr==&fixture::bodyArray)return fixture::bodyTombstone?5:11;
        assert(arr == &fixture::array);
        return 8;
    }
    void GetIntArrayRegion(jintArray arr, jsize start, jsize count, jint* out) {
        if(arr==&fixture::canonicalWorldArray||arr==&fixture::canonicalNpcArray){
            assert(start==0&&count==(arr==&fixture::canonicalWorldArray?25:18));
            for(jsize i=0;i<count;++i)out[i]=arr==&fixture::canonicalWorldArray?
                fixture::canonicalWorld[size_t(i)]:fixture::canonicalNpc[size_t(i)];
            return;
        }
        if(arr==&fixture::bodyArray){
            assert(start==0&&count==(fixture::bodyTombstone?5:11));
            for(jsize i=0;i<count;++i)out[i]=fixture::bodyTombstone?0:fixture::bodies[size_t(i)];
            return;
        }
        assert(arr == &fixture::array && start == 0 && count == 8);
        std::memcpy(out, fixture::plan.data(), sizeof(fixture::plan));
    }
    template<class... Args> jboolean CallBooleanMethod(jobject,jmethodID,Args...){
        assert(false&&"unexpected guest control call in fixture");
        return 0;
    }
    bool ExceptionCheck() const { return fixture::exceptionPending; }
    void ExceptionClear() { fixture::exceptionPending=false; }
    void DeleteLocalRef(jobject obj) {
        assert(obj == &fixture::activity || obj == &fixture::cls || obj == &fixture::array ||
               obj==&fixture::bodyArray||obj==&fixture::canonicalWorldArray||
               obj==&fixture::canonicalNpcArray);
        assert(fixture::refs > 0);
        --fixture::refs;
    }
};
void* SDL_GetAndroidJNIEnv() {
    static JNIEnv env;
    return fixture::inputBridgeFault==1?nullptr:&env;
}
void* SDL_GetAndroidActivity() {
    ++fixture::activityGets;
    assert(fixture::inputBridgeFault!=1);
    if(fixture::inputBridgeFault==2){
        fixture::exceptionPending=true;return nullptr;
    }
    ++fixture::refs;
    if(fixture::inputBridgeFault==6)fixture::exceptionPending=true;
    return &fixture::activity;
}
uint64_t SDL_GetTicks() { return fixture::now; }
struct X86Context { uint32_t ebp = 0; };
namespace kernel {
template <class T> T G(uint32_t at) {
    assert(uint64_t(at) + sizeof(T) <= fixture::memory.size());
    assert(!fixture::blockedPage||(at&~0xfffu)!=fixture::blockedPage);
    T value{};
    std::memcpy(&value, fixture::memory.data() + at, sizeof(T));
    return value;
}
uint32_t R32(uint32_t at) { return G<uint32_t>(at); }
uint16_t R16(uint32_t at) { return G<uint16_t>(at); }
void W32(uint32_t at, uint32_t value) {
    fixture::put(fixture::memory, at, value);
}
void* HostPtr(uint32_t at) {
    assert(at < fixture::memory.size());
    return fixture::memory.data() + at;
}
}
namespace mem {
bool IsCommitted(uint32_t page) {
    return page >= 0x10000u && uint64_t(page) + 4096 <= fixture::memory.size() &&
           page!=fixture::blockedPage;
}
}

// Included AFTER fixture-only runtime declarations. game/layout.h is the
// exact pinned upstream source, and the witness is the actual staged header.
#include "coop/room_original_first_stage_auto_menu_witness.hpp"

// The source launch/stream observers share the real stage resource contract.
// LOGR is an external logging boundary only; never print raw fixture memory.
template<class... Args> void LOGR(const char*, Args...) {}
#include "coop/room_original_launch_difficulty_witness.hpp"
#include "coop/room_original_streaming_stage_witness.hpp"
#include "coop/room_original_trusted_input_witness.hpp"
#include "coop/room_original_eye_value_bridge.hpp"

static void CheckInputBridgeFailure(){
    using namespace blackcoop;
    auto& inputs=OriginalHostHumanInputs();
    auto& world=OriginalGuestHostWorld();
    OriginalGuestLaunchMatchKey scope{};
    scope.originalEpisode=9;scope.sceneEpoch=17;scope.rosterRevision=2;
    scope.tokenLo=3;scope.selfSlot=2;scope.participants=3;
    const auto unchanged=fixture::memory;
    for(unsigned fault=1;fault<=6;++fault){
        const auto clock=std::chrono::steady_clock::now();
        const auto sequence=static_cast<int32_t>(fault);
        const int32_t command[]={17,1,2,sequence,1000,-500,0,3,0,0,250};
        const int32_t people[]={17,sequence,2,2,1,100,200,300,0,0,2,120,200,300,0,0};
        assert(inputs.Ingest(command,11,clock)==1);
        assert(world.IngestScoped(scope,people,16,fixture::now));
        TrustedHumanCommand input{};OriginalHostAvatar avatar{};
        assert(inputs.Fresh(2,input,clock)&&input.flags==3);
        assert(world.ReadRemote(1,fixture::now,avatar)&&world.MatchesSourceScope(scope));
        const auto activityGets=fixture::activityGets,classGets=fixture::classGets;
        fixture::inputBridgeFault=fault;
        // Real staged game-thread dispatch; only JNI acquisition is mocked.
        ObserveOriginalHostInputTick(0x10000u);
        fixture::inputBridgeFault=0;
        assert(!inputs.Fresh(2,input,clock)&&inputs.Epoch()==17);
        assert(inputs.Ingest(command,11,clock)==0); // no replay after bridge loss
        assert(!inputs.Fresh(2,input,clock));
        assert(!world.Fresh(fixture::now)&&!world.ReadRemote(1,fixture::now,avatar)&&
               !world.MatchesSourceScope(scope)&&world.Scene()==17&&
               world.Tick()==static_cast<uint32_t>(sequence));
        assert(!world.IngestScoped(scope,people,16,fixture::now,350));
        assert(!world.Fresh(fixture::now));
        assert(fixture::activityGets==activityGets+(fault==1?0u:1u));
        assert(fixture::classGets==classGets+(fault>=3&&fault<=5?1u:0u));
        assert(!fixture::exceptionPending&&fixture::refs==0&&fixture::memory==unchanged);
        fixture::now+=25u;
    }
    std::cout<<"ORIGINAL_HUMAN_BRIDGE_ACQUIRE_REVOCATION_PASS six JNI acquisition failures revoke both read channels, preserve host and guest replay watermarks and balance local refs; SYNTHETIC ONLY\n";
    std::cout<<"ORIGINAL_GUEST_HUMAN_BRIDGE_WATERMARK_PASS no same-tick revival across acquisition faults; synthetic only\n";
}

static void CheckEyeValueBridgeFailure(){
    using namespace blackcoop;
    auto& bodies=AllOtherHumanBodies();
    auto& npcs=GuestOriginalHostNpcs();
    OriginalGuestLaunchMatchKey scope{};
    scope.originalEpisode=9;scope.sceneEpoch=17;scope.rosterRevision=2;
    scope.tokenLo=3;scope.selfSlot=2;scope.participants=3;
    const auto unchanged=fixture::memory;
    for(unsigned fault=0;fault<=7;++fault){
        const auto tick=static_cast<int32_t>(fault+1);
        const int32_t people[]={17,2,tick,2,1,1,100,200,300,0,0};
        const int32_t enemies[]={17,tick,1,0,10,20,30,100,0};
        assert(bodies.Ingest(people,11,fixture::now));
        assert(npcs.IngestScoped(scope,enemies,9,fixture::now));
        OriginalOtherHumanBody body{};OriginalNpcValue npc{};
        assert(bodies.Read(1,fixture::now,body)&&npcs.Read(0,fixture::now,npc));
        assert(npcs.MatchesSourceScope(scope));
        const auto activityGets=fixture::activityGets,classGets=fixture::classGets;
        if(fault==7)fixture::exceptionPending=true;
        else fixture::inputBridgeFault=fault;
        JNIEnv* env=nullptr;jobject activity=nullptr;jclass cls=nullptr;
        const bool acquired=AcquireOriginalEyeValueBridge(env,activity,cls);
        fixture::inputBridgeFault=0;
        if(!fault){
            assert(acquired&&env&&activity&&cls);
            assert(bodies.Read(1,fixture::now,body)&&npcs.Read(0,fixture::now,npc));
            env->DeleteLocalRef(cls);env->DeleteLocalRef(activity);
        }else{
            assert(!acquired&&!activity&&!cls);
            assert(!bodies.Read(1,fixture::now,body)&&!bodies.Self());
            assert(!npcs.Fresh(fixture::now)&&!npcs.Read(0,fixture::now,npc)&&
                   !npcs.MatchesSourceScope(scope)&&npcs.Epoch()==17&&
                   npcs.Tick()==static_cast<uint32_t>(tick));
            assert(!npcs.IngestScoped(scope,enemies,9,fixture::now,350));
            assert(!npcs.Fresh(fixture::now));
        }
        assert(fixture::activityGets==activityGets+((fault==1||fault==7)?0u:1u));
        assert(fixture::classGets==classGets+((fault==0||(fault>=3&&fault<=5))?1u:0u));
        assert(!fixture::exceptionPending&&fixture::refs==0&&fixture::memory==unchanged);
        fixture::now+=100u;
    }
    std::cout<<"ORIGINAL_EYE_VALUE_BRIDGE_REVOCATION_PASS seven acquisition failures revoke NPC and other-human values, success retains values, balanced refs; SYNTHETIC ONLY\n";
    std::cout<<"ORIGINAL_GUEST_NPC_BRIDGE_WATERMARK_PASS no same-tick revival across acquisition faults; synthetic only\n";
}

static void CheckOtherHumanReadClock(){
    using namespace blackcoop;
    const auto unchanged=fixture::memory;
    auto& bodies=AllOtherHumanBodies();
    OriginalOtherHumanBody out{};
    const auto poll=[&]{
        JNIEnv* env=nullptr;jobject activity=nullptr;jclass cls=nullptr;
        assert(AcquireOriginalEyeValueBridge(env,activity,cls));
        PollOriginalOtherHumanBodySource(env,activity,cls,true);
        env->DeleteLocalRef(cls);env->DeleteLocalRef(activity);
        assert(!fixture::changeOnBodyRead&&fixture::refs==0&&fixture::memory==unchanged);
    };
    fixture::changeOnBodyRead=+[]{fixture::now+=350u;};
    poll();
    assert(bodies.Read(1,fixture::now,out)&&out.tick==1&&out.x==100);
    ++fixture::now;
    assert(!bodies.Read(1,fixture::now,out));
    poll(); // duplicate cannot renew the original start timestamp
    assert(!bodies.Read(1,fixture::now,out));
    fixture::bodies[2]=2;fixture::bodies[6]=200;
    fixture::changeOnBodyRead=+[]{fixture::now+=351u;};
    poll();
    assert(!bodies.Self()&&!bodies.Read(1,fixture::now,out));
    fixture::bodies[2]=1; // accepted old tick cannot revive availability
    poll();assert(!bodies.Read(1,fixture::now,out));
    fixture::bodies[2]=2;
    poll();assert(bodies.Read(1,fixture::now,out)&&out.tick==2&&out.x==200);
    ++fixture::now;fixture::bodies[2]=3;
    fixture::changeOnBodyRead=+[]{fixture::now-=2u;};
    poll();
    assert(!bodies.Self()&&!bodies.Read(1,fixture::now+2,out));
    fixture::now+=2u;fixture::bodies[2]=2;
    poll();assert(!bodies.Read(1,fixture::now,out));
    fixture::bodies[2]=3;
    poll();assert(bodies.Read(1,fixture::now,out)&&out.tick==3);
    fixture::bodyTombstone=true;
    fixture::changeOnBodyRead=+[]{fixture::now+=351u;};
    poll();assert(!bodies.Self()&&!bodies.Read(1,fixture::now,out));
    fixture::bodyTombstone=false;fixture::bodies[2]=1;
    poll();assert(bodies.Read(1,fixture::now,out)&&out.tick==1);
    std::cout<<"ORIGINAL_OTHER_HUMANS_FINAL_READ_CLOCK_PASS staged JNI 350/351ms, original start age, rollback and replay floor, tombstone and fresh recovery; SYNTHETIC ONLY\n";
}

static void CheckCanonicalIngressNativeScope(){
    using namespace blackcoop;
    auto& launch=GuestOriginalLaunchMatch();
    auto& humans=OriginalGuestHostWorld();
    auto& npcs=GuestOriginalHostNpcs();
    const auto unchanged=fixture::memory;
    const auto poll=[&](bool human){
        JNIEnv* env=nullptr;jobject activity=nullptr;jclass cls=nullptr;
        assert(AcquireOriginalEyeValueBridge(env,activity,cls));
        if(human)PollOriginalGuestHostWorld(env,activity,cls);
        else PollHostNpcValuesOnOriginalGuestThread(env,activity,cls,true);
        env->DeleteLocalRef(cls);env->DeleteLocalRef(activity);
        assert(fixture::refs==0&&fixture::memory==unchanged);
    };
    const auto match=[&](uint32_t ep,uint32_t epoch){
        OriginalGuestPreparedStory plan{epoch,2,0,3,0,0,2,3};
        assert(launch.ObserveOriginalStreamingEntry(ep,0,0,&plan)==78);
        for(unsigned i=0;i<30;++i)
            launch.ObserveOriginalRunningWorld(ep,0x100000u,0,0,true);
    };
    poll(true);poll(false);
    assert(fixture::canonicalPolls==0&&!humans.Fresh(fixture::now)&&!npcs.Fresh(fixture::now));
    match(9,17);
    poll(true);poll(false);
    assert(humans.Fresh(fixture::now)&&humans.Tick()==1&&npcs.Fresh(fixture::now)&&npcs.Tick()==1);
    // A wrong JNI scope cannot consume a tick, even if internally valid.
    ++fixture::now;
    fixture::canonicalWorld[3]=4;fixture::canonicalWorld[9]=2;
    fixture::canonicalNpc[3]=4;fixture::canonicalNpc[9]=2;
    poll(true);poll(false);
    assert(!humans.Fresh(fixture::now)&&humans.Tick()==1&&!npcs.Fresh(fixture::now)&&npcs.Tick()==1);
    fixture::canonicalWorld[3]=fixture::canonicalNpc[3]=3;
    poll(true);poll(false);
    assert(humans.Fresh(fixture::now)&&humans.Tick()==2&&npcs.Fresh(fixture::now)&&npcs.Tick()==2);
    // Java returns the old exact ticket after an independently retired launch.
    ++fixture::now;fixture::canonicalWorld[9]=3;
    fixture::changeOnCanonicalRead=+[]{GuestOriginalLaunchMatch().RetireOriginalUnload(9);};
    poll(true);
    assert(!fixture::changeOnCanonicalRead&&!humans.Fresh(fixture::now)&&humans.Tick()==2);
    const auto before=fixture::canonicalPolls;
    poll(false);assert(fixture::canonicalPolls==before&&!npcs.Fresh(fixture::now)&&npcs.Tick()==2);
    match(10,18);
    fixture::canonicalWorld[0]=fixture::canonicalNpc[0]=10;
    fixture::canonicalWorld[8]=fixture::canonicalNpc[8]=18;
    fixture::canonicalWorld[9]=fixture::canonicalNpc[9]=1;
    ++fixture::now;poll(true);poll(false);
    assert(humans.Fresh(fixture::now)&&humans.Tick()==1&&npcs.Fresh(fixture::now)&&npcs.Tick()==1);
    ++fixture::now;fixture::canonicalNpc[9]=2;
    fixture::changeOnCanonicalRead=+[]{GuestOriginalLaunchMatch().RetireOriginalUnload(10);};
    poll(false);
    assert(!fixture::changeOnCanonicalRead&&!npcs.Fresh(fixture::now)&&npcs.Tick()==1);
    poll(true);assert(!humans.Fresh(fixture::now)&&humans.Tick()==1);
    match(11,19);
    fixture::canonicalWorld[0]=fixture::canonicalNpc[0]=11;
    fixture::canonicalWorld[8]=fixture::canonicalNpc[8]=19;
    fixture::canonicalWorld[9]=fixture::canonicalNpc[9]=1;
    ++fixture::now;poll(true);poll(false);
    assert(humans.Fresh(fixture::now)&&npcs.Fresh(fixture::now));
    std::cout<<"ORIGINAL_GUEST_CANONICAL_INGRESS_NATIVE_SCOPE_PASS both staged JNI readers reject wrong or retired launch before tick admission, retain watermarks and recover under independent new launch; SYNTHETIC ONLY\n";
}

static void CheckLaunchStream() {
    using namespace blackcoop;
    constexpr uint32_t game = 0x10000u;
    fixture::plan[6] = 2;
    kernel::W32(layout::kGame, game);
    kernel::W32(game + 0x2014Cu, 1u); // Normal, not mission identity.
    fixture::put(fixture::memory, game + 0x2020Cu, uint8_t{0});
    fixture::put(fixture::memory, game + 0x2020Eu, uint8_t{1});
    const auto unchanged = fixture::memory;

    // Ordinary guest PREPARE from the actual staged frontend observer.
    // Its inputs are entirely synthetic; no live TLS credentials or loader.
    ObserveOriginalGuestPreparedStoryFrontend();
    assert(fixture::preparedPolls == 1 && fixture::refs == 0);
    assert((fixture::events == std::vector<int32_t>{76}));
    fixture::now += 150u;

    // Natural original launch and stream entry are separate callbacks.
    ObserveMissionLaunchCandidate();
    const uint32_t episode = ObserveOriginalLaunchDifficulty();
    assert(fixture::preparedPolls==2&&fixture::refs==0);
    assert(episode && g_originalStageFileOpen.ActiveEpisode() == episode);
    assert(g_originalStreamingStageHints.ForCorrelatedEpisode(episode).episode == 0);
    assert(g_originalMissionFieldHints.ForCorrelatedEpisode(episode).episode == 0);
    OriginalStageResource resource{};
    // This is a synthetic open-result record, never an actual file operation.
    constexpr auto first = R"(D:\LEVELS\LEVEL_00\LEVELDAT.BIN)";
    constexpr auto second = R"(D:\LEVELS\LEVEL_00\UNIT_01.BIN)";
    assert(!g_originalStageFileOpen.ObserveSuccessfulOpen(first, resource));
    assert(!g_originalStageFileOpen.ResourcePairForEpisode(episode).generation);
    ObserveOriginalLaunchReturn(episode);
    assert(g_originalMissionFieldHints.ForCorrelatedEpisode(episode).episode == episode);
    assert((fixture::events == std::vector<int32_t>{76, 3, 21}));

    fixture::now += 150u;
    ObserveOriginalStreamingStageEntry();
    const auto stage = g_originalStreamingStageHints.ForCorrelatedEpisode(episode);
    assert(stage.episode == episode && stage.level == 0 && stage.stage == 1);
    assert((fixture::events == std::vector<int32_t>{76, 3, 21, 78}));
    assert(!g_originalStageFileOpen.ResourcePairForEpisode(episode).generation);

    // Accepted opens come only after the original stream callback arms
    // collection. One file is insufficient; the exact pair is observable.
    assert(g_originalStageFileOpen.ObserveSuccessfulOpen(first, resource));
    assert(!g_originalStageFileOpen.ResourcePairForEpisode(episode).generation);
    assert(g_originalStageFileOpen.ObserveSuccessfulOpen(second, resource));
    const auto pair = g_originalStageFileOpen.ResourcePairForEpisode(episode);
    assert(pair.generation && pair.fresh);
    // The first selected stage is retained; repeated stream observation
    // does not publish another match or replace the accepted resource pair.
    ObserveOriginalStreamingStageEntry();
    const auto retained = g_originalStageFileOpen.ResourcePairForEpisode(episode);
    assert(retained.generation == pair.generation && retained.fresh);
    assert((fixture::events == std::vector<int32_t>{76, 3, 21, 78}));
    OriginalGuestLaunchMatchKey key{};
    assert(!GuestOriginalLaunchMatch().ReadMatchedKey(key));
    assert(fixture::refs == 0 && fixture::memory == unchanged);

    // Admit only a synthetic source-correlation chain for the first launch.
    // The actual staged launch witness must then retire it before streaming
    // or player updates, even when the next launch has no cached PREPARE.
    constexpr uint32_t syntheticWorld = 0x20000u;
    for(int i=1;i<=30;++i)
        assert(GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(
                   episode,syntheticWorld,0,1,true)==(i==30?81:0));
    assert(GuestOriginalLaunchMatch().ReadMatchedKey(key,syntheticWorld));
    assert(key.originalEpisode==episode);
    const auto nextPlan=fixture::plan;
    fixture::plan.fill(0);
    fixture::now+=150u;
    ObserveOriginalGuestPreparedStoryFrontend();
    assert(GuestOriginalLaunchMatch().ReadMatchedKey(key,syntheticWorld));
    ObserveMissionLaunchCandidate();
    const uint32_t next=ObserveOriginalLaunchDifficulty();
    assert(next>episode);
    assert(!GuestOriginalLaunchMatch().ReadMatchedKey(key,syntheticWorld));
    assert(!g_originalStreamingStageHints.ForCorrelatedEpisode(next).episode);
    assert(!g_originalStageFileOpen.ResourcePairForEpisode(episode).generation);
    // No subsequent eye observation is needed to retire the older key.
    ObserveOriginalLaunchReturn(next);
    fixture::now+=150u;
    // A PREPARE arriving after the real launch attempt may be observed by
    // the frontend, but cannot adopt the already-started local scene.
    fixture::plan=nextPlan;
    ++fixture::plan[0];++fixture::plan[5];
    ObserveOriginalGuestPreparedStoryFrontend();
    ObserveOriginalStreamingStageEntry();
    for(int i=0;i<30;++i){
        assert(!GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(
                    next,syntheticWorld,0,1,true));
        assert(!GuestOriginalLaunchMatch().ReadMatchedKey(key));
    }
    // The next mission/stage ticket arrives BETWEEN ordinary frontend polls.
    // Force the exact authenticated facade read before the new launch, not
    // after it. No new loader call or weakened 30-sample READY gate.
    ++fixture::plan[0];++fixture::plan[5];fixture::plan[1]=1;fixture::plan[2]=2;
    fixture::put(fixture::memory,game+0x2020Cu,uint8_t{1});
    fixture::put(fixture::memory,game+0x2020Eu,uint8_t{2});
    const auto transitionMemory=fixture::memory;
    ++fixture::now;
    const auto pollsBefore=fixture::preparedPolls;
    ObserveOriginalGuestPreparedStoryFrontend();
    assert(fixture::preparedPolls==pollsBefore); // cadence still in force
    ObserveMissionLaunchCandidate();
    const uint32_t renewed=ObserveOriginalLaunchDifficulty();
    assert(fixture::preparedPolls==pollsBefore+1&&fixture::refs==0);
    assert(renewed>next&&!GuestOriginalLaunchMatch().ReadMatchedKey(key));
    ObserveOriginalLaunchReturn(renewed);
    // Simulate a slow original loader without any intervening frontend
    // callback. The pinned launch remains exact, but its cached read expired.
    fixture::now+=1201u;
    OriginalGuestPreparedStory expired{};
    assert(!GuestOriginalFrontendPrepare().FreshForLaunch(renewed,fixture::now,expired));
    const auto beforeStreaming=fixture::preparedPolls;
    ObserveOriginalStreamingStageEntry();
    assert(fixture::preparedPolls==beforeStreaming+1);
    for(int i=1;i<=30;++i){
        assert(GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(
                   renewed,syntheticWorld,1,2,true)==(i==30?81:0));
        assert(GuestOriginalLaunchMatch().ReadMatchedKey(key)==(i==30));
    }
    assert(key.originalEpisode==renewed&&key.sceneEpoch==uint32_t(fixture::plan[0])&&
           key.level==1&&key.stage==2&&key.tokenLo==uint32_t(fixture::plan[5]));
    assert(fixture::refs==0&&fixture::memory==transitionMemory);
    // Revoking/replacing a captured ticket between launch and streaming
    // invalidates the exact launch binding, even for the same stage.
    const uint32_t replaced=ObserveOriginalLaunchDifficulty();
    ++fixture::plan[0];++fixture::plan[5];++fixture::now;
    // Cache still has the earlier plan, and no periodic poll has run.
    assert(GuestOriginalFrontendPrepare().FreshForLaunch(replaced,fixture::now,expired));
    const auto replacementPolls=fixture::preparedPolls;
    ObserveOriginalLaunchReturn(replaced);ObserveOriginalStreamingStageEntry();
    assert(fixture::preparedPolls==replacementPolls+1);
    for(int i=0;i<30;++i){
        assert(!GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(replaced,syntheticWorld,1,2,true));
        assert(!GuestOriginalLaunchMatch().ReadMatchedKey(key));
    }
    // An ordinary ABORT after launch, also between polls, must prevent
    // correlation on first streaming entry. Repeated entries cannot pin.
    const auto active=fixture::plan;
    const uint32_t aborted=ObserveOriginalLaunchDifficulty();
    fixture::plan.fill(0);++fixture::now;
    assert(GuestOriginalFrontendPrepare().FreshForLaunch(aborted,fixture::now,expired));
    const auto abortPolls=fixture::preparedPolls;
    ObserveOriginalLaunchReturn(aborted);ObserveOriginalStreamingStageEntry();
    assert(fixture::preparedPolls==abortPolls+1);
    fixture::plan=active;++fixture::plan[0];++fixture::plan[5];
    ObserveOriginalStreamingStageEntry();
    assert(fixture::preparedPolls==abortPolls+1);
    for(int i=0;i<30;++i){
        assert(!GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(aborted,syntheticWorld,1,2,true));
        assert(!GuestOriginalLaunchMatch().ReadMatchedKey(key));
    }
    assert(fixture::refs==0&&fixture::memory==transitionMemory);
    // Genuine first entry with missing/unreadable source: no raw byte
    // read, no JNI poll, and no late correlation after the source returns.
    // Each fault uses a separate original launch; launch itself is healthy.
    const auto rejectUnreadableEntry=[&](uint32_t rootValue,uint32_t blockedPage){
        ++fixture::plan[0];++fixture::plan[5];++fixture::now;
        const uint32_t missing=ObserveOriginalLaunchDifficulty();
        ObserveOriginalLaunchReturn(missing);
        assert(GuestOriginalFrontendPrepare().FreshForLaunch(missing,fixture::now,expired));
        const auto before=fixture::preparedPolls;
        kernel::W32(layout::kGame,rootValue);
        fixture::blockedPage=blockedPage;
        ObserveOriginalStreamingStageEntry();
        fixture::blockedPage=0;
        kernel::W32(layout::kGame,game);
        const auto unknown=g_originalStreamingStageHints.ForCorrelatedEpisode(missing);
        assert(unknown.episode==missing&&unknown.level==-1&&unknown.stage==-1);
        assert(fixture::preparedPolls==before);
        ObserveOriginalStreamingStageEntry();
        const auto retained=g_originalStreamingStageHints.ForCorrelatedEpisode(missing);
        assert(retained.episode==missing&&retained.level==-1&&retained.stage==-1);
        assert(fixture::preparedPolls==before);
        for(int i=0;i<30;++i){
            assert(!GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(missing,syntheticWorld,1,2,true));
            assert(!GuestOriginalLaunchMatch().ReadMatchedKey(key));
        }
        assert(fixture::refs==0&&fixture::memory==transitionMemory);
    };
    rejectUnreadableEntry(0u,0u);
    rejectUnreadableEntry(0xfffe0000u,0u);
    rejectUnreadableEntry(0x3e0000u,0u);
    rejectUnreadableEntry(game,(game+0x2020Cu)&~0xfffu);
    rejectUnreadableEntry(game,layout::kGame&~0xfffu);
    ++fixture::plan[0];++fixture::plan[5];++fixture::now;
    const uint32_t readableLaunch=ObserveOriginalLaunchDifficulty();
    ObserveOriginalLaunchReturn(readableLaunch);
    ObserveOriginalStreamingStageEntry();
    const auto recovered=g_originalStreamingStageHints.ForCorrelatedEpisode(readableLaunch);
    assert(recovered.episode==readableLaunch&&recovered.level==1&&recovered.stage==2);
    for(int i=1;i<=30;++i)
        assert(GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(
            readableLaunch,syntheticWorld,1,2,true)==(i==30?81:0));
    assert(GuestOriginalLaunchMatch().ReadMatchedKey(key)&&key.originalEpisode==readableLaunch);
    assert(fixture::refs==0&&fixture::memory==transitionMemory);
    // The initial stage is still a first-entry observation, but the exact
    // PREPARE must not be attached after native source continuity is lost.
    const auto rejectChangedEntry=[&](void (*change)(),bool newEpisode=false){
        ++fixture::plan[0];++fixture::plan[5];++fixture::now;
        const uint32_t changed=ObserveOriginalLaunchDifficulty();
        ObserveOriginalLaunchReturn(changed);
        const auto before=fixture::preparedPolls;
        const auto eventsBefore=fixture::events.size();
        fixture::changeOnPreparedRead=change;
        ObserveOriginalStreamingStageEntry();
        assert(!fixture::changeOnPreparedRead&&fixture::preparedPolls==before+1);
        assert(fixture::events.size()==eventsBefore); // neither match nor mismatch published
        fixture::blockedPage=0;
        fixture::memory=transitionMemory;
        const auto firstEntry=g_originalStreamingStageHints.ForCorrelatedEpisode(changed);
        assert(firstEntry.episode==changed&&firstEntry.level==1&&firstEntry.stage==2);
        if(!newEpisode){
            ObserveOriginalStreamingStageEntry();
            assert(fixture::preparedPolls==before+1); // no retroactive attachment
        }
        for(int i=0;i<30;++i){
            assert(!GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(
                changed,syntheticWorld,1,2,true));
            assert(!GuestOriginalLaunchMatch().ReadMatchedKey(key));
        }
        assert(fixture::refs==0&&fixture::memory==transitionMemory);
    };
    rejectChangedEntry(+[]{
        const auto root=kernel::R32(layout::kGame);
        fixture::put(fixture::memory,root+0x2020Cu,uint8_t{2});
    });
    rejectChangedEntry(+[]{
        const auto root=kernel::R32(layout::kGame);
        fixture::put(fixture::memory,root+0x2020Eu,uint8_t{3});
    });
    rejectChangedEntry(+[]{
        constexpr uint32_t replacement=0x40000u;
        fixture::put(fixture::memory,replacement+0x2020Cu,uint8_t{1});
        fixture::put(fixture::memory,replacement+0x2020Eu,uint8_t{2});
        kernel::W32(layout::kGame,replacement); // same stage bytes, new root
    });
    rejectChangedEntry(+[]{
        fixture::blockedPage=(kernel::R32(layout::kGame)+0x2020Cu)&~0xfffu;
    });
    rejectChangedEntry(+[]{fixture::blockedPage=layout::kGame&~0xfffu;});
    rejectChangedEntry(+[]{(void)g_originalStageFileOpen.BeginOriginalLaunchAttempt();},true);
    ++fixture::plan[0];++fixture::plan[5];++fixture::now;
    const uint32_t stableAgain=ObserveOriginalLaunchDifficulty();
    ObserveOriginalLaunchReturn(stableAgain);
    ObserveOriginalStreamingStageEntry();
    for(int i=1;i<=30;++i)
        assert(GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(
            stableAgain,syntheticWorld,1,2,true)==(i==30?81:0));
    assert(GuestOriginalLaunchMatch().ReadMatchedKey(key)&&key.originalEpisode==stableAgain);
    assert(fixture::refs==0&&fixture::memory==transitionMemory);
    // Exercise the real staged PREPARE facade read with a clock change
    // inside JNI, not merely a delayed caller between frontend callbacks.
    ++fixture::plan[0];++fixture::plan[5];++fixture::now;
    fixture::changeOnPreparedRead=+[]{fixture::now+=1200u;};
    const uint32_t boundaryLaunch=ObserveOriginalLaunchDifficulty();
    assert(!fixture::changeOnPreparedRead&&fixture::refs==0);
    assert(GuestOriginalFrontendPrepare().FreshForLaunch(boundaryLaunch,fixture::now,expired));
    assert(!GuestOriginalFrontendPrepare().FreshForLaunch(boundaryLaunch,fixture::now+1,expired));
    ++fixture::now;
    fixture::changeOnPreparedRead=+[]{fixture::now+=1201u;};
    const uint32_t timedOutLaunch=ObserveOriginalLaunchDifficulty();
    assert(!fixture::changeOnPreparedRead&&fixture::refs==0);
    assert(!GuestOriginalFrontendPrepare().Fresh(fixture::now,expired));
    assert(!GuestOriginalFrontendPrepare().FreshForLaunch(timedOutLaunch,fixture::now,expired));
    ++fixture::now;
    assert(ObserveOriginalGuestPreparedStoryFrontend(0,true));
    assert(GuestOriginalFrontendPrepare().Fresh(fixture::now,expired));
    assert(!GuestOriginalFrontendPrepare().FreshForLaunch(timedOutLaunch,fixture::now,expired));
    ++fixture::now;
    const uint32_t rollbackLaunch=ObserveOriginalLaunchDifficulty();
    assert(GuestOriginalFrontendPrepare().FreshForLaunch(rollbackLaunch,fixture::now,expired));
    fixture::now+=150u;
    fixture::changeOnPreparedRead=+[]{--fixture::now;};
    assert(!ObserveOriginalGuestPreparedStoryFrontend(0,true));
    assert(!fixture::changeOnPreparedRead&&fixture::refs==0);
    assert(!GuestOriginalFrontendPrepare().Fresh(fixture::now,expired));
    assert(!GuestOriginalFrontendPrepare().FreshForLaunch(rollbackLaunch,fixture::now,expired));
    ++fixture::now;
    const uint32_t clockRecovery=ObserveOriginalLaunchDifficulty();
    assert(GuestOriginalFrontendPrepare().FreshForLaunch(clockRecovery,fixture::now,expired));
    assert(fixture::refs==0&&fixture::memory==transitionMemory);
    std::cout<<"ORIGINAL_GUEST_PREPARE_FINAL_READ_CLOCK_PASS real staged JNI read, 1200/1201ms, rollback, original stamp and no retroactive launch pin; SYNTHETIC ONLY\n";
    std::cout<<"ORIGINAL_FIRST_STREAM_FINAL_SOURCE_PASS exact episode/root/stage after JNI, no retroactive attachment, independent launch recovery; SYNTHETIC SOURCE ONLY\n";
    std::cout<<"ORIGINAL_FIRST_STREAM_SOURCE_SPAN_PASS missing root/overflow/uncommitted source freezes unknown first entry, readable next launch recovers; SYNTHETIC SOURCE ONLY\n";
    std::cout<<"ORIGINAL_STREAMING_ENTRY_EXACT_PREPARE_REFRESH_PASS expired cache with same pinned plan, unseen replacement and abort rejected; SYNTHETIC SOURCE ONLY\n";
    std::cout<<"ORIGINAL_NEXT_STAGE_PRELAUNCH_PREPARE_PASS exact launch poll between ticks, later independent mission/stage, late and replaced ticket rejected; SYNTHETIC SOURCE ONLY\n";
    std::cout << "ORIGINAL_LAUNCH_ATTEMPT_RETIRES_GUEST_MATCH_PASS: actual staged launch witness, no next streaming/eye needed, later independent source chain; SYNTHETIC SOURCE ONLY\n";
    std::cout << "ORIGINAL_LAUNCH_STREAM_WITNESS_PASS: natural callback fixture, "
                 "resource collection after stream only, first source match, "
                 "NO_READY_OR_ORIGINAL_ENGINE\n";
}

// Actual staged production unload observer; the fixture alone changes
// phase bytes, exactly as an original call would. No original game runs.
static void CheckUnloadWitness() {
    using namespace blackcoop;
    constexpr uint32_t world=0x20000u, root=0x002D45D4u;
    const auto episode=g_originalStageFileOpen.BeginOriginalLaunchAttempt();
    assert(episode);
    kernel::W32(root,world);
    kernel::W32(world+0x5AE0u,0x1Cu);
    kernel::W32(world+0x5AE4u,0x1Du);
    fixture::put(fixture::memory,world+0x5AECu,uint8_t{2});
    fixture::put(fixture::memory,world+0x5AEDu,uint8_t{1});
    assert(!ObserveOriginalUnloadBefore().Exact());
    OriginalModHumanScenes().Observe(episode,world,2,1,true,fixture::now);
    const auto before=ObserveOriginalUnloadBefore();
    assert(before.Exact()&&before.episode==episode&&before.world==world);
    // Establish the actual launch-match contract with synthetic source only.
    OriginalGuestPreparedStory prepared{23,17,0,19,2,1,2,3};
    assert(GuestOriginalLaunchMatch().ObserveOriginalStreamingEntry(episode,2,1,&prepared)==78);
    for(int i=0;i<30;++i)
        GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(episode,world,2,1,true);
    OriginalGuestLaunchMatchKey match{};
    assert(GuestOriginalLaunchMatch().ReadMatchedKey(match,world));
    ObserveOriginalUnloadAfter(before); // no change
    assert(fixture::unloads.empty());
    // Different root or stage cannot retire the captured scene.
    kernel::W32(world+0x5AE4u,0x1Eu);
    kernel::W32(root,world+4);
    ObserveOriginalUnloadAfter(before);
    kernel::W32(root,world);
    fixture::put(fixture::memory,world+0x5AEDu,uint8_t{2});
    ObserveOriginalUnloadAfter(before);
    fixture::put(fixture::memory,world+0x5AEDu,uint8_t{1});
    assert(fixture::unloads.empty()&&fixture::refs==0);
    const auto snapshot=fixture::memory;
    // A foreign thread cannot consume the owner's qualified unload witness.
    std::thread foreign([&]{ObserveOriginalUnloadAfter(before);});
    foreign.join();
    assert(fixture::unloads.empty()&&GuestOriginalLaunchMatch().ReadMatchedKey(match,world));
    ObserveOriginalUnloadAfter(before);
    const std::array<int32_t,3> expected{static_cast<int32_t>(episode),2,1};
    assert(fixture::unloads.size()==1&&fixture::unloads[0]==expected);
    assert(fixture::memory==snapshot&&fixture::refs==0&&fixture::localFrameBase==-1);
    // Native authority is gone immediately, not after its 350ms TTL.
    ModHumanOriginalScene retired{};
    assert(OriginalModHumanScenes().Retired(episode));
    assert(!OriginalModHumanScenes().Read(fixture::now,retired));
    assert(!GuestOriginalLaunchMatch().ReadMatchedKey(match,world));
    ObserveOriginalUnloadAfter(before);
    assert(fixture::unloads.size()==1);
    // Even if the same bytes look running again, the old episode is consumed.
    kernel::W32(world+0x5AE4u,0x1Du);
    OriginalModHumanScenes().Observe(episode,world,2,1,true,fixture::now);
    assert(!OriginalModHumanScenes().Read(fixture::now,retired));
    assert(!GuestOriginalLaunchMatch().ObserveOriginalStreamingEntry(episode,2,1,&prepared));
    for(int i=0;i<30;++i)
        assert(!GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(episode,world,2,1,true));
    assert(!GuestOriginalLaunchMatch().ReadMatchedKey(match,world));
    assert(!ObserveOriginalUnloadBefore().Exact());
    const auto fresh=g_originalStageFileOpen.BeginOriginalLaunchAttempt();
    assert(fresh>episode);
    ObserveOriginalUnloadAfter(before);
    assert(fixture::unloads.size()==1);
    kernel::W32(world+0x5AE4u,0x1Du);
    OriginalModHumanScenes().Observe(fresh,world,2,1,true,fixture::now);
    assert(OriginalModHumanScenes().Read(fixture::now,retired)&&retired.episode==fresh);
    GuestOriginalLaunchMatch().ObserveOriginalLaunchAttempt(fresh);
    ++prepared.sceneEpoch;++prepared.tokenLo;
    assert(GuestOriginalLaunchMatch().ObserveOriginalStreamingEntry(fresh,2,1,&prepared)==78);
    for(int i=0;i<30;++i)
        GuestOriginalLaunchMatch().ObserveOriginalRunningWorld(fresh,world,2,1,true);
    assert(GuestOriginalLaunchMatch().ReadMatchedKey(match,world)&&match.originalEpisode==fresh);
    ObserveOriginalUnloadAfter(before);
    assert(OriginalModHumanScenes().Read(fixture::now,retired)&&retired.episode==fresh);
    bool offThread=false;
    std::thread other([&]{offThread=ObserveOriginalUnloadBefore().Exact();});
    other.join();
    assert(!offThread);
    fixture::now+=351;
    assert(!ObserveOriginalUnloadBefore().Exact());
    assert(fixture::unloads.size()==1&&fixture::refs==0);
    std::cout<<"ORIGINAL_GUEST_UNLOAD_NATIVE_SCOPE_PASS immediate local retirement, same episode cannot requalify, newer launch unaffected; synthetic source only\n";
    std::cout<<"ORIGINAL_UNLOAD_JNI_WITNESS_PASS actual staged before/after, exact scoped values, no writes, local refs released; synthetic source only\n";
}

static void CheckLaterMissionMenu() {
    using namespace blackcoop;
    constexpr uint32_t game=0x10000u,ui=0x50000u;
    X86Context ctx{ui};
    kernel::W32(layout::kGame,game);
    kernel::W32(game+layout::kGameState,game+layout::kFrontEnd);
    kernel::W32(layout::kUi,ui);
    fixture::put(fixture::memory,ui+layout::kUiReady,uint8_t{1});
    fixture::put(fixture::memory,ui+layout::kInputOn,uint8_t{1});
    kernel::W32(ui+layout::kPageReady,layout::kPageRunning);
    std::memcpy(kernel::HostPtr(ui+layout::kPageName),"blacktitlemenu",15);
    fixture::plan={23,1,1,17,0,19,2,3};
    ObserveOriginalGuestPreparedStoryFrontend();
    unsigned focusCalls=0;bool focus=false,replace=false,loseDuringRefresh=false;
    unsigned focusAllowedAtPoll=0;
    auto focused=[&]{
        ++focusCalls;
        if(replace)++fixture::plan[5];
        return focus&&(!loseDuringRefresh||fixture::preparedPolls==focusAllowedAtPoll);
    };
    auto poll=[&](bool confirm){
        const auto before=fixture::memory;
        ObserveOriginalLaterMissionContinue(ctx,focused);
        auto expected=before;
        if(confirm)fixture::put(expected,ui+layout::kMenuInput,uint32_t(layout::kInputConfirm));
        assert(fixture::memory==expected&&fixture::refs==0&&ctx.ebp==ui);
        fixture::now+=150;
    };
    poll(false); // no local difficulty unlock, no focus lookup
    assert(focusCalls==0);
    fixture::put(fixture::memory,0x2D0D9Eu+0x100u+0x20u,uint8_t{1});
    poll(false);assert(focusCalls==1); // other stock button selected
    focus=true;
    kernel::W32(ui+layout::kMenuInput,layout::kInputDown);
    poll(false);assert(focusCalls==1); // preserve user input
    kernel::W32(ui+layout::kMenuInput,layout::kNoInput);
    replace=true;
    poll(false);assert(focusCalls==2); // ticket changed during focus
    replace=false;
    // The first focus is valid; the forced JNI plan read occurs before
    // the second focus lookup. Simulate a different stock button then.
    loseDuringRefresh=true;focusAllowedAtPoll=fixture::preparedPolls;
    poll(false);assert(focusCalls==4&&fixture::preparedPolls>focusAllowedAtPoll);
    loseDuringRefresh=false;
    poll(true);assert(focusCalls==6); // same ticket remains unconsumed
    kernel::W32(ui+layout::kMenuInput,layout::kNoInput);
    poll(false);assert(focusCalls==6);
    auto saved=fixture::plan;
    fixture::plan.fill(0);ObserveOriginalGuestPreparedStoryFrontend();
    poll(false);
    fixture::plan=saved;ObserveOriginalGuestPreparedStoryFrontend();
    poll(false);assert(focusCalls==6); // disappearance cannot re-arm
    ++fixture::plan[0];++fixture::plan[5];ObserveOriginalGuestPreparedStoryFrontend();
    kernel::W32(ui+layout::kPageAsked,1);
    poll(false);assert(focusCalls==6);
    kernel::W32(ui+layout::kPageAsked,0);
    poll(true);assert(focusCalls==8);
    kernel::W32(ui+layout::kMenuInput,layout::kNoInput);
    fixture::plan[1]=0;++fixture::plan[0];++fixture::plan[5];
    ObserveOriginalGuestPreparedStoryFrontend();
    poll(false);assert(focusCalls==8);
    // Keep the same authenticated ticket, but change the original game
    // identity during stock focus inspection. Even another readable
    // frontend with valid state cannot authorize the old action.
    fixture::plan[1]=1;++fixture::plan[0];++fixture::plan[5];
    ObserveOriginalGuestPreparedStoryFrontend();
    constexpr uint32_t otherGame=0x90000u;
    constexpr uint32_t unlock=0x2D0D9Eu+0x100u+0x20u;
    kernel::W32(otherGame+layout::kGameState,otherGame+layout::kFrontEnd);
    const auto stable=fixture::memory;
    auto rejectDuringFocus=[&](unsigned at,bool revokeUnlock){
        unsigned calls=0;
        ObserveOriginalLaterMissionContinue(ctx,[&]{
            if(++calls==at){
                if(revokeUnlock)fixture::put(fixture::memory,unlock,uint8_t{0});
                else kernel::W32(layout::kGame,otherGame);
            }
            return true;
        });
        auto expected=stable;
        if(revokeUnlock)fixture::put(expected,unlock,uint8_t{0});
        else fixture::put(expected,layout::kGame,otherGame);
        assert(calls==at&&fixture::memory==expected&&fixture::refs==0&&ctx.ebp==ui);
        fixture::memory=stable;
        fixture::now+=150;
    };
    rejectDuringFocus(1,false); // changed during initial focus
    rejectDuringFocus(2,false); // changed during final focus
    rejectDuringFocus(2,true);  // permission withdrawn during final focus
    poll(true); // rejected attempts did not consume this exact ticket
    kernel::W32(ui+layout::kMenuInput,layout::kNoInput);
    poll(false); // successful action is still one-shot
    assert(fixture::memory==stable);
    std::cout<<"ORIGINAL_LATER_MISSION_FINAL_STOCK_PERMISSION_PASS same frontend roots and final local unlock, rejected attempts leave ticket unconsumed, independent recovery; SYNTHETIC ONLY\n";
    std::cout<<"ORIGINAL_LATER_MISSION_FINAL_FOCUS_PASS focus lost across forced plan read, no confirm or consumption; same ticket later permitted; SYNTHETIC SOURCE ONLY\n";
    std::cout<<"ORIGINAL_LATER_MISSION_CONTINUE_MENU_PASS local unlock, exact focus/ticket, ordinary input preserved, once per ticket; SYNTHETIC SOURCE ONLY\n";
}
int main(int argc, char** argv) {
    assert(argc == 2);
    const std::string_view role = argv[1];
    if(role=="later-menu"){CheckLaterMissionMenu();return 0;}
    if(role=="unload"){CheckUnloadWitness();return 0;}
    if(role=="input-bridge-failure"){CheckInputBridgeFailure();return 0;}
    if(role=="eye-value-bridge-failure"){CheckEyeValueBridgeFailure();return 0;}
    if(role=="other-human-read-clock"){CheckOtherHumanReadClock();return 0;}
    if(role=="canonical-ingress-native-scope"){CheckCanonicalIngressNativeScope();return 0;}
    if (role == "launch-stream") {
        CheckLaunchStream();
        return 0;
    }
    assert(role == "host" || role == "guest");
    fixture::plan[6] = role == "host" ? 1 : 2;
    constexpr uint32_t game = 0x10000u, ui = 0x50000u;
    X86Context ctx{ui};
    kernel::W32(layout::kGame, game);
    kernel::W32(game + layout::kGameState, game + layout::kFrontEnd);
    kernel::W32(layout::kUi, ui);
    fixture::put(fixture::memory, ui + layout::kUiReady, uint8_t{1});
    auto page = [&](const char* name) {
        std::memset(kernel::HostPtr(ui + layout::kPageName), 0, 0x44u);
        std::memcpy(kernel::HostPtr(ui + layout::kPageName), name, std::strlen(name));
    };
    page(role == "host" ? "blacktitlemenu2" : "blacktitlemenu");
    std::memset(kernel::HostPtr(ui + layout::kTargetPage), 0x55, 0x20u);

    // Each poll is on the same original frontend-owner fixture thread.
    // Compare all bytes, not just the requested fields.
    auto poll = [&](const std::vector<uint8_t>& expected,
                    const std::vector<int32_t>& events,unsigned expectedReads=1) {
        const unsigned before = fixture::polls;
        blackcoop::ObserveOriginalFirstStageAutoMenu(ctx);
        assert(fixture::polls == before + expectedReads);
        assert(fixture::memory == expected);
        assert(fixture::events == events);
        assert(fixture::refs == 0 && ctx.ebp == ui);
        fixture::now += 150u;
    };
    // Page still loading; no request and no confirm.
    const auto loading = fixture::memory;
    poll(loading, {});
    // Stable original title page: exactly one ordinary Difficulty request.
    kernel::W32(ui + layout::kPageReady, layout::kPageRunning);
    // ABORT after the first authenticated read but before the page action.
    // A failed recheck must not consume the page request.
    const auto originalPlan=fixture::plan;
    fixture::changeAtPlanPoll=fixture::polls+2;
    fixture::changePlanOrMenu=[] {fixture::plan.fill(0);};
    const auto canceledPage=fixture::memory;
    poll(canceledPage, {},2);
    fixture::changePlanOrMenu=nullptr;
    fixture::plan=originalPlan;
    // Title requests are permitted without InputTaken, but must not
    // preempt an ordinary input already awaiting the stock Tick.
    kernel::W32(ui+layout::kMenuInput,layout::kInputDown);
    poll(fixture::memory, {});
    kernel::W32(ui+layout::kMenuInput,layout::kNoInput);
    // Nor can a title request borrow the first idle observation when
    // a normal input appears during the final exact ticket read.
    auto titleInput=fixture::memory;
    fixture::put(titleInput,ui+layout::kMenuInput,uint32_t(layout::kInputDown));
    fixture::changeAtPlanPoll=fixture::polls+2;
    fixture::changePlanOrMenu=[] {kernel::W32(0x50000u+layout::kMenuInput,layout::kInputDown);};
    poll(titleInput,{},2);
    fixture::changePlanOrMenu=nullptr;
    kernel::W32(ui+layout::kMenuInput,layout::kNoInput);
    auto requested = fixture::memory;
    std::memset(requested.data() + ui + layout::kTargetPage, 0, 0x20u);
    std::memcpy(requested.data() + ui + layout::kTargetPage, "Difficulty", 10u);
    fixture::put(requested, ui + layout::kPageAsked, uint32_t{1});
    poll(requested, {92},2);
    auto unchanged = fixture::memory;
    poll(unchanged, {92});

    // Original menu transition is simulated by the fixture, not the witness.
    page("Difficulty");
    kernel::W32(ui + layout::kPageAsked, 0);
    // Input not yet taken by the page.
    unchanged = fixture::memory;
    poll(unchanged, {92});
    // Preserve an existing ordinary menu input.
    fixture::put(fixture::memory, ui + layout::kInputOn, uint8_t{1});
    kernel::W32(ui + layout::kMenuInput, layout::kInputDown);
    unchanged = fixture::memory;
    poll(unchanged, {92});
    // A replacement ticket in the second read cannot trigger the original
    // captured CONFIRM, even if mission and local stock page are unchanged.
    kernel::W32(ui + layout::kMenuInput, layout::kNoInput);
    fixture::changeAtPlanPoll=fixture::polls+2;
    fixture::changePlanOrMenu=[] {++fixture::plan[0];++fixture::plan[5];};
    const auto replacedConfirm=fixture::memory;
    poll(replacedConfirm, {92},2);
    fixture::changePlanOrMenu=nullptr;
    fixture::plan=originalPlan;
    // The ticket remains exact, but the stock menu receives ordinary input
    // during the second read. Preserve that input and do not consume CONFIRM.
    auto ordinary=fixture::memory;
    fixture::put(ordinary,ui+layout::kMenuInput,uint32_t(layout::kInputDown));
    fixture::changeAtPlanPoll=fixture::polls+2;
    fixture::changePlanOrMenu=[] {kernel::W32(0x50000u+layout::kMenuInput,layout::kInputDown);};
    poll(ordinary,{92},2);
    fixture::changePlanOrMenu=nullptr;
    kernel::W32(ui+layout::kMenuInput,layout::kNoInput);
    // Now the genuine page accepts input; only the confirm field changes.
    auto confirmed = fixture::memory;
    fixture::put(confirmed, ui + layout::kMenuInput,
                 static_cast<uint32_t>(layout::kInputConfirm));
    poll(confirmed, {92, 93},2);
    // The original page consumes input, then observes another two ticks.
    // The same Start must never be confirmed again.
    kernel::W32(ui + layout::kMenuInput, layout::kNoInput);
    unchanged = fixture::memory;
    poll(unchanged, {92, 93});
    poll(unchanged, {92, 93});
    assert(fixture::polls == 19);
    std::cout<<"ORIGINAL_FIRST_STAGE_TITLE_INPUT_PRIORITY_PASS role="<<role
             <<" pending title input before or during final JNI blocks request without consuming ticket; normal idle recovery; synthetic only\n";
    std::cout<<"ORIGINAL_FIRST_STAGE_ACTION_RECHECK_PASS role="<<role
             <<" canceled/replaced ticket and stock input reject before consume; synthetic only\n";
    std::cout << "ORIGINAL_FIRST_STAGE_MENU_WITNESS_PASS role=" << role
              << ": one Difficulty request, one confirm, no other writes; "
                 "SYNTHETIC SOURCE ONLY\n";
}
