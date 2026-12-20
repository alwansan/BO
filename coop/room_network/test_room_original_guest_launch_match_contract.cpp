#include "room_original_guest_launch_match_contract.hpp"
#include "room_original_running_scene_source_gate.hpp"
#include <cassert>
#include <iostream>
#include <thread>
using namespace blackcoop;
static OriginalGuestPreparedStory p(uint32_t epoch,uint8_t mission,
                                   uint8_t stage,uint8_t slot=2){
    OriginalGuestPreparedStory s{};
    s.sceneEpoch=epoch;s.revision=7;s.tokenHi=5;s.tokenLo=123;
    s.mission=mission;s.stage=stage;s.selfSlot=slot;
    s.participants=slot==2?3:7;
    return s;
}
// Two independent local source timelines; these are synthetic observations,
// not an actual room, renderer, original engine, or Android READY/COMMIT.
static void testIndependentSceneProgress(){
    OriginalRunningSceneSourceGate hostScene,guestScene;
    OriginalGuestLaunchMatchGate guestLaunch;
    OriginalGuestLaunchMatchKey key{};
    constexpr uint32_t hostWorld=0x10000u,guestWorld=0x20000u;
    const auto first=p(200,3,2);
    assert(guestLaunch.ObserveOriginalStreamingEntry(10,3,2,&first)==78);
    for(int i=1;i<=30;++i){
        assert(hostScene.Observe(1,hostWorld,3,2,true)==(i==30));
        assert(!guestScene.Observe(10,guestWorld,3,2,false));
        assert(!guestLaunch.ObserveOriginalRunningWorld(10,guestWorld,3,2,false));
        assert(!guestLaunch.ReadMatchedKey(key));
    }
    for(int i=1;i<=30;++i){
        assert(hostScene.Observe(1,hostWorld,3,2,true));
        assert(guestScene.Observe(10,guestWorld,3,2,true)==(i==30));
        assert(guestLaunch.ObserveOriginalRunningWorld(10,guestWorld,3,2,true)==(i==30?81:0));
        assert(guestLaunch.ReadMatchedKey(key,guestWorld)==(i==30));
    }
    assert(key.originalEpisode==10&&key.sceneEpoch==200&&key.level==3&&key.stage==2);
    // Reload the very same stage locally, without a prepared story ticket.
    // Local RUNNING can recover independently; the previous launch key cannot.
    assert(guestLaunch.ObserveOriginalStreamingEntry(11,3,2,nullptr)==0);
    assert(!guestLaunch.ReadMatchedKey(key));
    for(int i=1;i<=30;++i){
        assert(hostScene.Observe(1,hostWorld,3,2,true));
        assert(guestScene.Observe(11,guestWorld,3,2,true)==(i==30));
        assert(!guestLaunch.ObserveOriginalRunningWorld(11,guestWorld,3,2,true));
        assert(!guestLaunch.ReadMatchedKey(key));
    }
    // A new prepared stage advances each role's own episode and sample chain.
    const auto next=p(201,3,3);
    assert(guestLaunch.ObserveOriginalStreamingEntry(12,3,3,&next)==78);
    for(int i=1;i<=30;++i){
        assert(hostScene.Observe(2,hostWorld,3,3,true)==(i==30));
        assert(!guestScene.Observe(12,guestWorld,3,3,false));
        assert(!guestLaunch.ObserveOriginalRunningWorld(12,guestWorld,3,3,false));
        assert(!guestLaunch.ReadMatchedKey(key));
    }
    for(int i=1;i<=30;++i){
        assert(guestScene.Observe(12,guestWorld,3,3,true)==(i==30));
        assert(guestLaunch.ObserveOriginalRunningWorld(12,guestWorld,3,3,true)==(i==30?81:0));
        assert(guestLaunch.ReadMatchedKey(key,guestWorld)==(i==30));
    }
    assert(key.originalEpisode==12&&key.sceneEpoch==201&&key.level==3&&key.stage==3);
    std::cout<<"INDEPENDENT_LOCAL_SCENE_TIMELINES_PASS: host ahead, guest independent, same-stage reload without ticket, next stage; SOURCE FIXTURE ONLY\n";
}
static void testFinalReadySource(){
    constexpr uint32_t episode=10,world=0x20000;
    auto prepared=p(200,3,2);
    for(unsigned mode=0;mode<14;++mode){
        OriginalGuestLaunchMatchGate launch;
        auto qualify=[&](const OriginalGuestPreparedStory& plan,uint32_t address){
            assert(launch.ObserveOriginalStreamingEntry(episode,3,2,&plan)==78);
            for(unsigned i=0;i<30;++i)
                launch.ObserveOriginalRunningWorld(episode,address,3,2,true);
        };
        const bool guest=mode!=0&&mode!=1&&mode!=2;
        if(guest)qualify(prepared,world);
        OriginalGuestLaunchMatchKey expected{};
        assert(launch.ReadMatchedKey(expected)==guest);
        if(mode==2)qualify(prepared,world); // no guest key at preparation, now present
        if(mode==4)launch.RetireOriginalUnload(episode);
        if(mode==5){
            launch.ObserveOriginalRunningWorld(episode,world+4,3,2,true);
            for(unsigned i=1;i<30;++i)
                launch.ObserveOriginalRunningWorld(episode,world+4,3,2,true);
        }
        if(mode==6)++expected.sceneEpoch;
        if(mode==7)++expected.rosterRevision;
        if(mode==8)++expected.tokenLo;
        if(mode==9){expected.selfSlot=3;expected.participants=7;}
        if(mode==10)++expected.originalEpisode;
        if(mode==11)++expected.stage;
        if(mode==12)++expected.level;
        unsigned nativeReads=0;
        const auto current=[&](){++nativeReads;return mode!=1&&mode!=13;};
        const bool accepted=ConfirmOriginalRunningReadySource(launch,guest,expected,
            episode,world,3,2,current);
        assert(accepted==(mode==0||mode==3));
        assert(nativeReads==((mode==0||mode==1||mode==3||mode==13)?1u:0u));
    }
    // A valid native guest candidate before preparation cannot survive a
    // new launch attempt during preparation, even for the same stage.
    OriginalGuestLaunchMatchGate launch;
    assert(launch.ObserveOriginalStreamingEntry(episode,3,2,&prepared)==78);
    for(unsigned i=0;i<30;++i)launch.ObserveOriginalRunningWorld(episode,world,3,2,true);
    OriginalGuestLaunchMatchKey expected{};
    assert(launch.ReadMatchedKey(expected));
    const auto current=[](){return true;};
    assert(ConfirmOriginalRunningReadySource(launch,true,expected,episode,world,3,2,current));
    launch.ObserveOriginalLaunchAttempt(episode+1);
    assert(!ConfirmOriginalRunningReadySource(launch,true,expected,episode,world,3,2,current));
    std::cout<<"ORIGINAL_RUNNING_READY_FINAL_SOURCE_PASS stable host/guest, changed native scope or guest key rejected before READY; synthetic only\n";
}
int main(){
    {
        GuestControlTrace trace;
        OriginalGuestLaunchMatchKey key{1,2,3,4,5,0,1,2,3};
        unsigned reads=0,checks=0;
        auto current=[](){return true;};
        auto pad=[&](){++reads;return uint8_t{16};};
        assert(!trace.Sample({},1,current,pad));
        assert(!trace.Sample(key,0,current,pad));
        assert(!trace.Sample(key,1,[](){return false;},pad)&&reads==0);
        assert(!trace.Sample(key,1,[&](){return ++checks==1;},pad)&&reads==1);
        assert(trace.Sample(key,1,current,pad)==16);
        assert(!trace.Sample(key,1,current,pad));
        auto next=key;
        ++next.tokenLo;
        checks=0;
        assert(!trace.Sample(next,1,[&](){return ++checks==1;},pad));
        assert(!trace.Sample(key,1,current,pad));
        assert(trace.Sample(next,1,current,pad)==16);
        ++next.originalEpisode;
        assert(trace.Sample(next,1,current,pad)==16);
        assert(trace.Sample(next,2,current,pad)==16);
        assert(trace.Sample(next,2,current,[](){return uint8_t{12};})==12);
        assert(!trace.Sample(next,2,current,[](){return uint8_t{32};}));
        std::cout<<"GUEST_CONTROL_TRACE_SCOPE_PASS synthetic only\n";
    }
    testIndependentSceneProgress();
    testFinalReadySource();
    OriginalGuestLaunchMatchGate g;
    OriginalGuestLaunchMatchKey result{};
    auto a=p(100,3,0);
    assert(g.ObserveOriginalStreamingEntry(0,3,0,&a)==0);
    assert(g.ObserveOriginalStreamingEntry(1,3,0,nullptr)==0);
    assert(g.ObserveOriginalStreamingEntry(1,3,0,&a)==78);
    assert(g.ObserveOriginalStreamingEntry(1,4,0,&a)==0); // same original episode: not relabeled
    assert(!g.ReadMatchedKey(result));
    for(int i=0;i<29;i++)
        assert(g.ObserveOriginalRunningWorld(1,0x2d0000,3,0,true)==0);
    assert(g.ObserveOriginalRunningWorld(1,0x2d0000,3,0,true)==81);
    assert(g.ReadMatchedKey(result));
    assert(g.ReadMatchedKey(result,0x2d0000));
    assert(!g.ReadMatchedKey(result,0x2e0000));
    assert(result.originalEpisode==1&&result.sceneEpoch==100&&
           result.level==3&&result.stage==0&&result.tokenLo==123);
    assert(g.ObserveOriginalRunningWorld(1,0x2d0000,3,0,true)==0);
    bool fromAnotherThread=false;
    std::thread t([&]{OriginalGuestLaunchMatchKey other{};
        fromAnotherThread=g.ReadMatchedKey(other)&&
                         other.sceneEpoch==100;});
    t.join();assert(fromAnotherThread); // mutex-safe distinct native threads
    auto second=p(101,4,1,3);
    assert(g.ObserveOriginalStreamingEntry(2,0,1,&second)==79);
    assert(!g.ReadMatchedKey(result));
    for(int i=0;i<40;i++)
        assert(g.ObserveOriginalRunningWorld(2,0x2d0000,4,1,true)==0);
    assert(g.ObserveOriginalStreamingEntry(2,4,1,&second)==0);
    assert(g.ObserveOriginalStreamingEntry(3,4,1,&second)==78);
    for(int i=0;i<20;i++)
        assert(g.ObserveOriginalRunningWorld(3,0x2d0000,4,1,true)==0);
    assert(g.ObserveOriginalRunningWorld(3,0x2d0000,4,1,false)==0);
    for(int i=0;i<29;i++)
        assert(g.ObserveOriginalRunningWorld(3,0x2d0000,4,1,true)==0);
    assert(g.ObserveOriginalRunningWorld(3,0x2d0000,4,1,true)==81);
    assert(g.ReadMatchedKey(result)&&result.sceneEpoch==101&&
           result.selfSlot==3&&result.participants==7);
    g.Reset();assert(!g.ReadMatchedKey(result));
    auto stale=p(102,7,15);
    assert(g.ObserveOriginalStreamingEntry(4,7,15,&stale)==78);
    for(int i=0;i<20;i++)
        assert(g.ObserveOriginalRunningWorld(4,0x2d0000,7,15,true)==0);
    for(int i=0;i<29;i++)
        assert(g.ObserveOriginalRunningWorld(4,0x3d0000,7,15,true)==0);
    assert(g.ObserveOriginalRunningWorld(4,0x3d0000,7,15,true)==81);
    assert(g.ReadMatchedKey(result));
    assert(g.ObserveOriginalRunningWorld(4,0x3d0000,7,14,true)==0);
    assert(!g.ReadMatchedKey(result)); // source disagreed, no stale ready proof
    assert(g.ObserveOriginalStreamingEntry(5,7,15,nullptr)==0);
    assert(!g.ReadMatchedKey(result)); // new source launch without TLS ticket
    auto renewed=p(103,7,15);
    assert(g.ObserveOriginalStreamingEntry(5,7,15,&renewed)==78);
    // A reconnected room may NOT overwrite first streaming evidence of
    // the same original episode even if its TLS scene epoch changed.
    auto tooLate=p(104,7,15);
    assert(g.ObserveOriginalStreamingEntry(5,7,15,&tooLate)==0);
    for(int i=0;i<29;i++)
        assert(g.ObserveOriginalRunningWorld(5,0x3d0000,7,15,true)==0);
    assert(g.ObserveOriginalRunningWorld(5,0x3d0000,7,15,true)==81);
    assert(g.ReadMatchedKey(result)&&result.sceneEpoch==103);
    assert(g.ObserveOriginalStreamingEntry(3,7,15,&stale)==0);
    std::cout<<"ORIGINAL_GUEST_LAUNCH_STAGE_CORRELATION_PASS: source stage, real local original world 30 samples, mismatches and resets; NO READY\n";
}
