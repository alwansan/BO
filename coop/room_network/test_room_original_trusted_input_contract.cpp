#include "room_original_trusted_input_contract.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <thread>
using blackcoop::OriginalHostHumanInbox;
using blackcoop::TrustedHumanCommand;
static void TestElapsedTimeAndBridgeFailure(){
    using namespace std::chrono;
    OriginalHostHumanInbox inbox;
    TrustedHumanCommand out{};
    const auto received=steady_clock::time_point{}+seconds(1);
    const int32_t first[]={42,1,2,10,0,0,0,1,18000,0,250};
    const int32_t next[]={42,1,2,11,0,0,0,0,0,0,250};
    const int32_t olderEpoch[]={41,1,2,100,0,0,0,1,18000,0,250};
    assert(inbox.Ingest(first,std::size(first),received)==1);
    assert(inbox.Fresh(2,out,received+milliseconds(75))&&out.lookX==18000);
    assert(!inbox.Fresh(2,out,received+milliseconds(76)));
    assert(!inbox.Fresh(2,out,received-milliseconds(1)));
    inbox.ClearCommands();
    assert(!inbox.Fresh(2,out,received)&&inbox.Epoch()==42);
    assert(inbox.Ingest(first,std::size(first),received)==0);
    assert(inbox.Ingest(olderEpoch,std::size(olderEpoch),received)==0);
    assert(inbox.Ingest(next,std::size(next),received)==1);
    assert(inbox.Fresh(2,out,received)&&out.flags==0&&out.lookX==0);
}

static void TestReceiveBudget(){
    using namespace std::chrono;
    OriginalHostHumanInbox inbox;
    TrustedHumanCommand out{};
    const auto query=steady_clock::time_point{}+seconds(1);
    // Different original receipt ages, same JNI result. Only 5ms left for
    // peer 2, 250ms for peer 3; native still has its independent 75ms limit.
    const int32_t mixed[]={42,2,2,1,500,0,0,1,0,0,5,
                                3,1,0,500,0,2,0,0,250};
    assert(inbox.Ingest(mixed,std::size(mixed),query+milliseconds(2),query)==2);
    assert(inbox.Fresh(2,out,query+milliseconds(5))&&out.flags==1);
    assert(!inbox.Fresh(2,out,query+milliseconds(6)));
    assert(inbox.Fresh(3,out,query+milliseconds(77))&&out.flags==2);
    assert(!inbox.Fresh(3,out,query+milliseconds(78)));
    const int32_t fresh[]={42,1,2,2,0,0,0,3,0,0,250};
    assert(inbox.Ingest(fresh,std::size(fresh),query+milliseconds(10))==1);
    const int32_t late[]={42,1,2,3,0,0,0,1,0,0,1};
    assert(inbox.Ingest(late,std::size(late),query+milliseconds(13),query+milliseconds(11))==0);
    assert(!inbox.Fresh(2,out,query+milliseconds(13)));
    const int32_t replay[]={42,1,2,3,0,0,0,1,0,0,250};
    assert(inbox.Ingest(replay,std::size(replay),query+milliseconds(14))==0);
    const int32_t release[]={42,1,2,4,0,0,0,0,0,0,250};
    assert(inbox.Ingest(release,std::size(release),query+milliseconds(15))==1);
    const int32_t expired[]={42,1,2,5,0,0,0,1,0,0,-1};
    assert(inbox.Ingest(expired,std::size(expired),query+milliseconds(16))==0);
    assert(!inbox.Fresh(2,out,query+milliseconds(16)));
    const int32_t badBudget[]={42,1,2,6,0,0,0,0,0,0,251};
    assert(inbox.Ingest(badBudget,std::size(badBudget),query+milliseconds(17))==0);
    const int32_t next[]={43,1,2,1,0,0,0,0,0,0,250};
    assert(inbox.Ingest(next,std::size(next),query+milliseconds(18))==1);
    assert(inbox.Fresh(2,out,query+milliseconds(18))&&out.sceneEpoch==43);
    std::cout<<"ORIGINAL_HOST_INPUT_RECEIVE_BUDGET_NATIVE_PASS per-peer deadline, JNI delay, expired sequence retirement, native cap; synthetic only\n";
}

// Final time after full detached decode, independently for each human.
// Same sequence retirement on expired observations, no local age renewal.
static void TestFinalIngressClock(){
    using namespace std::chrono;
    const auto t=steady_clock::time_point{}+seconds(4);
    for(int elapsed:{5,6,77,78}){
        OriginalHostHumanInbox inbox;
        TrustedHumanCommand out{};
        const int32_t frame[]={42,3,2,10,500,0,0,1,0,0,5,
                                    3,10,0,500,0,2,0,0,250,
                                    4,10,0,0,0,0,0,0,-1};
        const auto before=t+milliseconds(2);
        const auto after=t+milliseconds(elapsed);
        unsigned clocks=0;
        const auto accepted=inbox.Ingest(frame,std::size(frame),before,t,
            [&](){++clocks;return after;});
        assert(clocks==1);
        assert(accepted==((elapsed<=5?1u:0u)+(elapsed<=77?1u:0u)));
        assert(inbox.Fresh(2,out,after)==(elapsed<=5));
        assert(inbox.Fresh(3,out,after)==(elapsed<=77));
        assert(!inbox.Fresh(4,out,after));
        if(elapsed<=77)assert(!inbox.Fresh(3,out,t+milliseconds(78)));
        // Expired rows retire their own sequence, not another player's.
        const int32_t duplicate[]={42,3,2,10,500,0,0,1,0,0,250,
                                        3,10,0,500,0,2,0,0,250,
                                        4,10,0,0,0,3,0,0,250};
        assert(inbox.Ingest(duplicate,std::size(duplicate),after)==0);
        assert(inbox.Fresh(2,out,after)==(elapsed<=5));
        assert(inbox.Fresh(3,out,after)==(elapsed<=77));
        assert(!inbox.Fresh(4,out,after));
        const int32_t release[]={42,3,2,11,0,0,0,0,0,0,250,
                                      3,11,0,0,0,0,0,0,250,
                                      4,11,0,0,0,0,0,0,250};
        assert(inbox.Ingest(release,std::size(release),after)==3);
        for(uint8_t slot=2;slot<=4;++slot)
            assert(inbox.Fresh(slot,out,after)&&out.sequence==11&&out.flags==0);
    }
    OriginalHostHumanInbox inbox;
    TrustedHumanCommand out{};
    const int32_t held[]={42,1,2,1,500,0,0,1,0,0,250};
    const int32_t next[]={42,1,2,2,0,0,0,0,0,0,250};
    const int32_t wrongEpoch[]={43,1,2,100,0,0,0,3,0,0,250};
    assert(inbox.Ingest(held,std::size(held),t)==1);
    // A rollback during decode invalidates values but not their replay floor.
    assert(inbox.Ingest(wrongEpoch,std::size(wrongEpoch),t+milliseconds(2),t,
        [&](){return t+milliseconds(1);})==0);
    assert(inbox.Epoch()==42&&!inbox.Fresh(2,out,t+milliseconds(3)));
    assert(inbox.Ingest(held,std::size(held),t+milliseconds(3))==0);
    assert(inbox.Ingest(next,std::size(next),t+milliseconds(3))==1);
    assert(inbox.Fresh(2,out,t+milliseconds(3))&&out.sequence==2&&out.flags==0);
    for(int delay:{0,1}){
        OriginalHostHumanInbox zero;
        const int32_t immediate[]={42,1,2,1,0,0,0,0,0,0,0};
        assert(zero.Ingest(immediate,std::size(immediate),t,t,
            [&](){return t+milliseconds(delay);})==(delay==0?1u:0u));
        assert(zero.Fresh(2,out,t+milliseconds(delay))==(delay==0));
        assert(!zero.Fresh(2,out,t+milliseconds(1)));
    }
    std::cout<<"ORIGINAL_HOST_INPUT_FINAL_INGRESS_CLOCK_PASS per-peer final deadline, 75ms hold unchanged, rollback and zero budget, expired sequence retirement and recovery; synthetic only\n";
}

// Deterministic malformed bridge replies versus ordinary idle/replay.
// All three independent accepted commands must be neutralized on invalid
// framing; no earlier accepted watermark or epoch can be reset by it.
static void TestMalformedBridgeNeutralizes(){
    using namespace std::chrono;
    OriginalHostHumanInbox inbox;
    TrustedHumanCommand out{};
    const auto t=steady_clock::time_point{}+seconds(2);
    const int32_t idle[]={42,0};
    const int32_t wrongEpoch[]={41,0};
    const int32_t badHeader[]={42,4};
    for(int kind=0;kind<10;++kind){
        const int32_t seq=10+kind;
        const int32_t held[]={42,3,2,seq,100,0,0,1,0,0,250,
                                   3,seq,0,200,0,2,0,0,250,
                                   4,seq,-300,0,0,3,0,0,250};
        assert(inbox.Ingest(held,std::size(held),t)==3);
        for(uint8_t slot=2;slot<=4;++slot)
            assert(inbox.Fresh(slot,out,t)&&out.sequence==static_cast<uint32_t>(seq));
        int32_t broken[std::size(held)];
        for(size_t i=0;i<std::size(held);++i)broken[i]=held[i];
        // Include an apparently newer valid first row, followed by a
        // malformed last row: parsing must remain all-or-nothing.
        broken[3]=seq+100;
        switch(kind){
        case 0: assert(inbox.Ingest(nullptr,8,t)==0);break;
        case 1: assert(inbox.Ingest(held,1,t)==0);break;
        case 2: assert(inbox.Ingest(held,OriginalHostHumanInbox::kMaxFrame+1,t)==0);break;
        case 3: assert(inbox.Ingest(badHeader,std::size(badHeader),t)==0);break;
        case 4: assert(inbox.Ingest(held,std::size(held)-1,t)==0);break;
        case 5: broken[20]=3;assert(inbox.Ingest(broken,std::size(broken),t)==0);break;
        case 6: broken[23]=1001;assert(inbox.Ingest(broken,std::size(broken),t)==0);break;
        case 7: broken[25]=4;assert(inbox.Ingest(broken,std::size(broken),t)==0);break;
        case 8: broken[28]=251;assert(inbox.Ingest(broken,std::size(broken),t)==0);break;
        case 9: assert(inbox.Ingest(held,std::size(held),t,t+milliseconds(1))==0);break;
        }
        assert(inbox.Epoch()==42);
        for(uint8_t slot=2;slot<=4;++slot)assert(!inbox.Fresh(slot,out,t));
        // Replaying accepted rows cannot restore the cleared commands.
        // The next loop supplies exactly seq+1, not the malformed row's
        // apparent seq+100, proving invalid rows never advance a watermark.
        assert(inbox.Ingest(held,std::size(held),t)==0);
        for(uint8_t slot=2;slot<=4;++slot)assert(!inbox.Fresh(slot,out,t));
    }
    const int32_t recovered[]={42,3,2,20,0,0,0,0,0,0,250,
                                    3,20,0,0,0,0,0,0,250,
                                    4,20,0,0,0,0,0,0,250};
    assert(inbox.Ingest(recovered,std::size(recovered),t)==3);
    assert(inbox.Ingest(idle,std::size(idle),t+milliseconds(10))==0);
    assert(inbox.Ingest(wrongEpoch,std::size(wrongEpoch),t+milliseconds(20))==0);
    assert(inbox.Ingest(recovered,std::size(recovered),t+milliseconds(30))==0);
    std::thread other([&]{assert(inbox.Ingest(nullptr,8,t)==0);});other.join();
    for(uint8_t slot=2;slot<=4;++slot){
        assert(inbox.Fresh(slot,out,t+milliseconds(75))&&out.sequence==20&&out.flags==0);
        assert(!inbox.Fresh(slot,out,t+milliseconds(76)));
    }
    std::cout<<"ORIGINAL_HOST_INPUT_MALFORMED_BRIDGE_NEUTRAL_PASS all three slots neutral, atomic validation, no replay/age renewal, valid idle/old epoch/foreign thread preserve eligible state; synthetic only\n";
}

static void TestScopedRoomGeneration(){
    using namespace std::chrono;
    OriginalHostHumanInbox inbox;
    TrustedHumanCommand out{};
    const auto t=steady_clock::time_point{}+seconds(6);
    const auto ingest=[&](const auto& frame){
        return inbox.IngestScoped(frame,std::size(frame),t,t,[&](){return t;});
    };
    // [episode, level, stage, revision, tokenHi, tokenLo, participants,
    //  four session words], followed by the ordinary nine-field rows.
    const int32_t first[]={9,2,1,7,1,11,15,101,102,103,104,42,3,
        2,10,500,0,0,1,0,0,250,3,10,0,500,0,2,0,0,250,
        4,10,-500,0,0,3,0,0,250};
    assert(ingest(first)==3&&inbox.Epoch()==42);
    assert(inbox.MatchesActorScope(9,14,42));
    assert(!inbox.MatchesActorScope(9,6,42)&&!inbox.MatchesActorScope(9,15,42));
    assert(!inbox.MatchesActorScope(10,14,42)&&!inbox.MatchesActorScope(9,14,43));
    assert(!inbox.PairIntent(t));
    for(uint8_t peer=2;peer<=4;++peer)assert(inbox.Fresh(peer,out,t)&&out.sequence==10);
    // A different room header with a malformed row must not reset the
    // old accepted watermark; no peer may retain a held command.
    const int32_t malformed[]={1,0,1,2,1,22,3,201,202,203,204,42,1,
        4,1,500,0,0,1,0,0,250};
    assert(ingest(malformed)==0&&inbox.Epoch()==42);
    for(uint8_t peer=2;peer<=4;++peer)assert(!inbox.Fresh(peer,out,t));
    assert(ingest(first)==0);
    const int32_t changedToken[]={9,2,1,7,1,12,15,101,102,103,104,42,0};
    assert(ingest(changedToken)==0&&ingest(first)==0);
    const int32_t sameRoomNext[]={10,3,1,7,1,13,15,101,102,103,104,43,1,
        2,1,0,0,0,0,0,0,250};
    assert(ingest(sameRoomNext)==1&&inbox.Epoch()==43);
    assert(inbox.MatchesActorScope(10,14,43)&&!inbox.MatchesActorScope(9,14,43));
    assert(inbox.Fresh(2,out,t)&&out.sequence==1&&!out.flags);
    assert(ingest(first)==0&&inbox.Epoch()==43);
    const int32_t newRoomIdle[]={1,0,1,2,1,22,3,201,202,203,204,43,0};
    assert(ingest(newRoomIdle)==0&&inbox.Epoch()==43&&!inbox.Fresh(2,out,t));
    const int32_t newRoomFirst[]={1,0,1,2,1,22,3,201,202,203,204,43,1,
        2,1,0,0,0,0,0,0,250};
    assert(ingest(newRoomFirst)==1&&inbox.Fresh(2,out,t)&&out.sequence==1);
    assert(!inbox.Fresh(3,out,t)&&!inbox.Fresh(4,out,t));
    const int32_t lowerNewRoom[]={2,0,1,4,1,33,3,301,302,303,304,1,1,
        2,1,0,0,0,0,0,0,250};
    assert(ingest(lowerNewRoom)==1&&inbox.Epoch()==1&&inbox.Fresh(2,out,t));
    const int32_t raw[]={1,1,2,2,0,0,0,3,0,0,250};
    assert(inbox.Ingest(raw,std::size(raw),t)==0&&!inbox.Fresh(2,out,t));
    assert(ingest(lowerNewRoom)==0);
    const int32_t ended[]={0,0};
    assert(ingest(ended)==0&&inbox.Epoch()==0);
    assert(ingest(lowerNewRoom)==1);
    std::cout<<"ORIGINAL_HOST_INPUT_ROOM_GENERATION_PASS exact room scope, idle replacement, lower/reused epoch, malformed row and conflicting ticket fail closed; synthetic only\n";
}

static void TestScopedRoster(){
    using namespace std::chrono;
    const auto t=steady_clock::time_point{}+seconds(7);
    for(int mask:{3,7,15}){
        OriginalHostHumanInbox inbox;
        TrustedHumanCommand out{};
        const int32_t raw[]={42,1,2,1,0,500,0,1,0,0,250};
        assert(!inbox.MatchesRoster(42,mask));
        assert(inbox.Ingest(raw,std::size(raw),t)==1);
        assert(inbox.Fresh(2,out,t)&&!inbox.MatchesRoster(42,mask));
        const int32_t idle[]={9,2,1,7,1,11,mask,101,102,103,104,42,0};
        const int32_t sparse[]={9,2,1,7,1,11,mask,101,102,103,104,42,1,
                                2,1,0,500,0,1,0,0,250};
        auto poll=[&](const auto& frame,auto now){
            return inbox.IngestScoped(frame,std::size(frame),now,now,[now]{return now;});
        };
        assert(!poll(idle,t)&&!inbox.Fresh(2,out,t));
        for(int candidate=0;candidate<16;++candidate)
            assert(inbox.MatchesRoster(42,candidate)==(candidate==mask));
        for(int epoch:{0,41,43})assert(!inbox.MatchesRoster(epoch,mask));
        assert(poll(sparse,t)==1&&inbox.MatchesRoster(42,mask));
        std::thread other([&]{
            assert(!inbox.MatchesRoster(42,mask));
            assert(!inbox.Reset());
        });
        other.join();
        // Idle membership survives independently of the original input deadline.
        assert(!poll(idle,t+milliseconds(50))&&inbox.MatchesRoster(42,mask));
        assert(inbox.Fresh(2,out,t+milliseconds(75))&&out.sequence==1);
        assert(!inbox.Fresh(2,out,t+milliseconds(76)));
        assert(inbox.Reset()&&!inbox.MatchesRoster(42,mask));
    }
    std::cout<<"HOST_INPUT_SCOPED_ROSTER_PASS idle, sparse, foreign thread and reset; synthetic only\n";
}

static void TestPairIntent(){
    using namespace std::chrono;
    OriginalHostHumanInbox inbox;
    const auto t=steady_clock::time_point{}+seconds(6);
    auto ingest=[&](const auto& f){return inbox.IngestScoped(f,std::size(f),t,t,[&](){return t;});};
    int32_t frame[]={9,2,1,7,1,11,3,101,102,103,104,42,1,
                     2,1,0,500,0,1,0,0,250};
    assert(ingest(frame)==1&&inbox.PairIntent(t)==3);
    assert(inbox.MatchesActorScope(9,2,42)&&!inbox.MatchesActorScope(9,14,42));
    std::thread other([&](){assert(!inbox.MatchesActorScope(9,2,42));});
    other.join();
    assert(inbox.PairIntent(t+milliseconds(75))==3&&!inbox.PairIntent(t+milliseconds(76)));
    const int32_t idle[]={9,2,1,7,1,11,3,101,102,103,104,42,0};
    assert(!ingest(idle)&&!inbox.PairIntent(t));
    assert(!ingest(frame)&&!inbox.PairIntent(t));
    frame[14]=2;frame[18]=2;
    assert(ingest(frame)==1&&inbox.PairIntent(t)==1);
    frame[14]=3;frame[16]=0;frame[18]=1;frame[21]=5;
    assert(ingest(frame)==1&&inbox.PairIntent(t)==2&&!inbox.PairIntent(t+milliseconds(6)));
    inbox.ClearCommands();
    assert(!inbox.PairIntent(t));
    assert(inbox.Reset()&&!inbox.MatchesActorScope(9,2,42));
    std::cout<<"PAIR_INTENT_FRESH_CURRENT_POLL_PASS synthetic only\n";
}

int main(){
    TestScopedRoster();
    TestPairIntent();
    TestScopedRoomGeneration();
    TestFinalIngressClock();
    TestMalformedBridgeNeutralizes();
    TestElapsedTimeAndBridgeFailure();
    TestReceiveBudget();
    OriginalHostHumanInbox inbox;
    const int32_t one[]={42,1,2,10,500,-500,1200,3,-32768,32767,250};
    const int32_t second[]={42,2,2,11,501,-499,1201,1,0,0,250,
                               3,7,-900,800,-9000,2,123,-456,250};
    const int32_t invalid[]={42,2,2,12,800,800,0,0,0,0,250,
                               2,14,0,0,0,0,0,0,250};
    const int32_t wrongOrder[]={42,2,3,1,0,0,0,0,0,0,250,
                               2,1,0,0,0,0,0,0,250};
    const int32_t invalidFlag[]={42,1,2,13,100,100,0,4,0,0,250};
    const int32_t invalidLook[]={42,1,2,13,100,100,0,0,32768,-32769,250};
    const int32_t stale[]={42,1,2,10,100,100,0,0,0,0,250};
    const int32_t idle[]={42,0};
    const int32_t ended[]={0,0};
    TrustedHumanCommand out{};
    assert(!inbox.Fresh(2,out));
    assert(inbox.Ingest(one,std::size(one))==1);
    assert(inbox.Epoch()==42);
    assert(inbox.Fresh(2,out));
    assert(out.peer==2&&out.sequence==10&&out.x==500&&out.y==-500&&out.flags==3);
    assert(out.lookX==-32768&&out.lookY==32767);
    assert(inbox.Ingest(invalid,std::size(invalid))==0);
    assert(inbox.Ingest(wrongOrder,std::size(wrongOrder))==0);
    assert(inbox.Ingest(invalidFlag,std::size(invalidFlag))==0);
    assert(inbox.Ingest(invalidLook,std::size(invalidLook))==0);
    assert(inbox.Ingest(stale,std::size(stale))==0);
    assert(!inbox.Fresh(2,out)&&inbox.Epoch()==42);
    assert(inbox.Ingest(second,std::size(second))==2);
    assert(inbox.Fresh(2,out)&&out.sequence==11);
    assert(inbox.Fresh(3,out)&&out.sequence==7&&out.yaw==-9000&&out.flags==2);
    assert(out.lookX==123&&out.lookY==-456);
    assert(!inbox.Fresh(4,out));
    // Neither no-new-input polls nor gameplay pause can retain commands forever.
    for(int i=0;i<4;++i)assert(inbox.Ingest(idle,2)==0);
    assert(!inbox.Fresh(2,out)&&!inbox.Fresh(3,out));
    // New actual committed ticket-scene epoch starts a fresh generation.
    const int32_t newEpoch[]={43,1,2,1,0,0,0,0,0,0,250};
    assert(inbox.Ingest(newEpoch,std::size(newEpoch))==1);
    assert(inbox.Fresh(2,out)&&out.sceneEpoch==43&&out.sequence==1);
    assert(!inbox.Fresh(3,out));
    const int32_t oldSceneReplay[]={42,1,2,999,1000,-1000,0,3,-700,18000,250};
    assert(inbox.Ingest(oldSceneReplay,std::size(oldSceneReplay))==0);
    assert(inbox.Epoch()==43);
    assert(inbox.Fresh(2,out)&&out.sceneEpoch==43&&out.sequence==1&&out.flags==0);
    // A foreign worker can NEVER drain or modify original game-thread inbox.
    bool foreign=false,foreignRead=true;
    std::thread worker([&]{
        foreign=inbox.Ingest(one,std::size(one))!=0;
        foreignRead=inbox.Fresh(2,out);
        assert(!inbox.Reset());
    });worker.join();
    assert(!foreign&&!foreignRead&&inbox.Fresh(2,out)&&out.sceneEpoch==43);
    assert(inbox.Ingest(ended,2)==0);
    assert(inbox.Epoch()==0&&!inbox.Fresh(2,out));
    assert(inbox.Ingest(nullptr,8)==0);
    assert(inbox.Ingest(one,7)==0);
    assert(inbox.Ingest(one,OriginalHostHumanInbox::kMaxFrame+1)==0);
    std::cout<<"ORIGINAL_VERIFIED_TLS_INPUT_NATIVE_INBOX_PASS: game-thread only, host authenticated source, 3 humans, stale/epoch reset, no bot AI or gameplay writes\n";
}
