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

int main(){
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
    assert(inbox.Fresh(2,out)&&out.sequence==10);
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
