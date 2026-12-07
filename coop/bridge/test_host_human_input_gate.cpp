// Synthetic-only host ingress checks. Not BLACK engine or TLS integration.
// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "host_human_input_gate.hpp"
#include "host_control_frame.hpp"
#include "test_host_human_serial_dispatch.hpp"
#include "../room_network/room_original_local_pad_tap.hpp"
#include "../room_network/room_original_host_pad_port_bridge.hpp"
#include <array>
#include <chrono>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>
using namespace bo_bridge;

static HumanInput Frame(uint64_t session,uint32_t scene,uint32_t revision,
                        uint8_t player,uint64_t generation,uint32_t seq,
                        uint64_t ms) {
    HumanInput f{};
    f.scope={session,scene,revision};
    f.player=player;
    f.peer_generation=generation;
    f.sequence=seq;f.received_ms=ms;
    f.move_x=100;f.move_y=-100;f.yaw=1200;f.fire=1;f.jump=0;
    return f;
}

// Ordinary positive-control integration across the production native
// contracts. No sockets, engine actors, physical gamepad or private assets.
// Local captures are independently qualified, then encoded as the same
// scoped value rows that the original host JNI inbox consumes.
static void OrdinaryScopedPadRounds(){
    using namespace blackcoop;
    using Clock=std::chrono::steady_clock;
    struct Pad {
        bool connected=false;uint16_t buttons=0;
        int16_t lx=0,ly=0,rx=0,ry=0;
        uint8_t analog[8]{};
    };
    std::array<OriginalLocalPadTap,3> taps{};
    std::array<OriginalGuestScopedPadReportGate,3> gates{};
    std::array<OriginalGuestLaunchMatchKey,3> keys{};
    for(std::size_t i=0;i<3;++i){
        auto& k=keys[i];
        k.originalEpisode=uint32_t(80+i);k.sceneEpoch=21;k.rosterRevision=9;
        k.tokenHi=1;k.tokenLo=42;k.level=0;k.stage=1;
        k.selfSlot=uint8_t(2+i);k.participants=15;
        assert(!gates[i].Observe(taps[i],true,k,uint32_t(500+i),1000).connected);
    }
    OriginalHostHumanInbox inbox;
    std::array<int32_t,3> seq{};
    std::array<OriginalLocalPadFrame,3> samples{};
    for(auto& sample:samples)sample.connected=true;
    samples[0].lx=32767;samples[0].ly=-32768;samples[0].rx=1234;
    samples[0].ry=-2345;samples[0].rightTrigger=255;
    samples[1].lx=-32768;samples[1].ly=32767;samples[1].rx=-3456;
    samples[1].ry=4567;samples[1].a=255;
    samples[2].lx=4097;samples[2].ly=-4097;samples[2].rx=5678;
    samples[2].ry=-6789;samples[2].a=255;samples[2].rightTrigger=255;
    auto publish=[&](uint8_t mask,uint64_t atMs){
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> frame{};
        // Host episode is independent from each guest's local episode.
        const int32_t scope[]={71,0,1,9,1,42,15,11,22,33,44,21,0};
        for(std::size_t i=0;i<13;++i)frame[i]=scope[i];
        std::size_t at=13;
        int32_t count=0;
        for(std::size_t i=0;i<3;++i){
            if(!(mask&(1u<<i)))continue;
            taps[i].Capture(samples[i],atMs);
            const auto report=gates[i].Observe(taps[i],true,keys[i],
                uint32_t(500+i),atMs+1);
            assert(report.connected&&report.ageMs==1&&report.rx==samples[i].rx&&
                report.ry==samples[i].ry);
            const auto cmd=QuantizeOriginalGuestPad(report.connected,report.lx,
                report.ly,report.a,report.rightTrigger);
            const int32_t row[]={int32_t(i+2),++seq[i],cmd.moveX,cmd.moveY,
                int32_t(1000*(i+1)),(cmd.fire?1:0)|(cmd.jump?2:0),
                report.rx,report.ry,250-int32_t(report.ageMs)};
            for(auto value:row)frame[at++]=value;
            ++count;
        }
        frame[12]=count;
        const auto now=Clock::now();
        assert(inbox.IngestScoped(frame.data(),at,now,now,[now]{return now;})
            ==static_cast<unsigned>(count));
    };
    auto check=[&]{
        Pad local{};local.connected=true;local.buttons=0x1234;
        local.lx=-321;local.analog[7]=199;
        assert(OriginalHostPadPortBridge::Route(local,inbox,21,0,true,true)
            ==OriginalHostPadRoute::Unowned);
        assert(local.connected&&local.buttons==0x1234&&local.lx==-321&&local.analog[7]==199);
        for(std::size_t i=0;i<3;++i){
            Pad pad{};pad.buttons=0xFFFF;pad.analog[7]=255;
            assert(OriginalHostPadPortBridge::Route(pad,inbox,21,int(i+1),true,true)
                ==OriginalHostPadRoute::Applied);
            const auto expected=QuantizeOriginalGuestPad(true,samples[i].lx,
                samples[i].ly,samples[i].a,samples[i].rightTrigger);
            assert(pad.connected&&pad.buttons==0&&
                pad.lx==ExpandOriginalPadAxis(expected.moveX)&&
                pad.ly==ExpandOriginalPadAxis(expected.moveY)&&
                pad.rx==samples[i].rx&&pad.ry==samples[i].ry&&
                pad.analog[0]==(expected.jump?255:0)&&
                pad.analog[7]==(expected.fire?255:0));
            TrustedHumanCommand cmd{};
            assert(inbox.Fresh(uint8_t(i+2),cmd)&&cmd.sequence==uint32_t(seq[i])&&
                cmd.yaw==int32_t(1000*(i+1)));
        }
    };
    publish(7,1010);check();
    // Ordinary asynchronous P2 release, with P3/P4 still pressing their
    // own buttons. Subsequent rounds release P3 and P4 independently.
    samples[0]={};samples[0].connected=true;
    publish(1,1020);check();
    samples[1]={};samples[1].connected=true;
    publish(2,1030);check();
    samples[2]={};samples[2].connected=true;
    publish(4,1040);check();
    // All three can immediately resume distinct movement/aim on the same
    // valid scope without carrying any previous trigger state.
    for(std::size_t i=0;i<3;++i){
        samples[i].lx=int16_t(-7000-1000*int(i));
        samples[i].ly=int16_t(8000+1000*int(i));
        samples[i].rx=int16_t(500+int(i));samples[i].ry=int16_t(-600-int(i));
    }
    publish(7,1050);check();
    std::cout<<"ORIGINAL_SCOPED_PAD_ORDINARY_ROUNDS_PASS three independent captures, scoped JNI rows, port routes, staggered releases and resumed motion; synthetic only\n";
}

// Valid receipt stamps at extraction, but ordinary callback work
// spends part of the remaining budget. Retain FIFO order for live inputs,
// allow the exact 250ms boundary, and deliver each fresh release once.
static void OrdinaryHostDispatchAge(){
    for(uint8_t players=2;players<=4;++players){
        HostHumanInputGate gate;
        const HumanWorldScope scope{81,42,9};
        assert(gate.Bind(scope));
        for(uint8_t id=2;id<=players;++id)
            assert(gate.SetPeer(id,100+id));
        auto offer=[&](uint8_t id,uint32_t seq,uint64_t received,bool release){
            auto f=Frame(scope.session,scope.scene,scope.roster_revision,
                id,100+id,seq,received);
            f.move_x=release?0:int16_t(100*id);
            f.move_y=release?0:int16_t(-100*id);
            f.fire=release?0:1;
            assert(gate.OfferTrusted(f,true));
        };
        offer(2,1,1000,false);
        offer(2,2,1000,false);
        offer(2,3,1000,false);
        for(uint8_t id=3;id<=players;++id)offer(id,1,1000,false);
        for(uint8_t id=2;id<=players;++id)
            offer(id,id==2?4u:2u,1200,true);
        uint64_t now=1249;
        unsigned clockReads=0;
        std::vector<HumanInput> delivered;
        const auto clock=[&]{++clockReads;return now;};
        const auto consumer=[&](const HumanInput& input){
            delivered.push_back(input);
            if(delivered.size()==1)now=1250;
            if(delivered.size()==2)now=1251;
        };
        assert(gate.DrainWithClock(now,clock,consumer)==size_t(players+1));
        assert(clockReads==unsigned(2*players)&&gate.Pending()==0);
        assert(delivered[0].player==2&&delivered[0].sequence==1&&delivered[0].fire);
        assert(delivered[1].player==2&&delivered[1].sequence==2&&delivered[1].fire);
        for(uint8_t id=2;id<=players;++id){
            const auto& f=delivered[id];
            assert(f.player==id&&f.sequence==(id==2?4u:2u)&&
                f.received_ms==1200&&!f.fire&&!f.move_x&&!f.move_y);
            offer(id,id==2?5u:3u,1251,false);
        }
        // Fresh controls resume independently, without replaying the
        // expired extracted motion or changing sequence watermarks.
        uint8_t next=2;
        assert(gate.DrainWithClock(now,clock,[&](const HumanInput& f){
            assert(f.player==next&&f.sequence==(next==2?5u:3u)&&
                f.move_x==100*next&&f.fire);
            ++next;
        })==size_t(players-1));
        assert(next==players+1&&gate.Pending()==0);
        // A clock rollback inside a callback cannot renew the next input.
        offer(2,6,1251,false);offer(2,7,1251,false);
        now=1252;
        assert(gate.DrainWithClock(now,clock,[&](const HumanInput& f){
            assert(f.sequence==6);now=1251;
        })==1);
        assert(gate.Pending()==0);
        offer(2,8,1253,true);now=1253;
        assert(gate.DrainWithClock(now,clock,[](const HumanInput& f){
            assert(f.sequence==8&&!f.fire);
        })==1);
    }
    std::cout<<"ORIGINAL_HOST_INPUT_DISPATCH_AGE_PASS valid movement and releases, exact 250ms boundary, expired suffix skipped, fresh peer controls continue and clock rollback stops batch; staged only\n";
}

// Ordinary scoped native input samples with independent release times.
// Every row uses the same observation clock, including partial freshness.
static void OrdinaryHostControlFrame(){
    using namespace blackcoop;
    using Clock=std::chrono::steady_clock;
    using namespace std::chrono;
    for(uint8_t players=2;players<=4;++players){
        OriginalHostHumanInbox inbox;
        const uint8_t mask=uint8_t((1u<<players)-1);
        auto now=Clock::time_point{milliseconds(1000)};
        uint32_t epoch=71;
        uint32_t episode=91,stage=1;
        std::array<uint32_t,5> sequences{};
        auto publish=[&](uint8_t selected,bool release){
            std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> rows{};
            const int32_t prefix[]={int32_t(episode),0,int32_t(stage),12,0,
                int32_t(episode+10),mask,11,22,33,44,int32_t(epoch),0};
            size_t at=0;
            for(auto value:prefix)rows[at++]=value;
            int32_t count=0;
            for(uint8_t id=2;id<=players;++id){
                if(!(selected&(1u<<(id-1))))continue;
                const int32_t row[]={id,int32_t(++sequences[id]),
                    release?0:100*id,release?0:-100*id,1000*id,
                    release?0:int32_t(id%3+1),release?0:500*id,
                    release?0:-500*id,250};
                for(auto value:row)rows[at++]=value;
                ++count;
            }
            rows[12]=count;
            assert(inbox.IngestScoped(rows.data(),at,now,now,[&]{return now;})
                ==unsigned(count));
        };
        HostControlFrame frame{};
        auto read=[&]{assert(ReadHostControlFrame(inbox,epoch,mask,now,frame));};
        publish(uint8_t(mask&~1u),false);
        read();
        assert(frame.epoch==epoch&&frame.participants==mask&&
            frame.freshMask==(mask&~1u));
        for(uint8_t id=2;id<=players;++id){
            const auto& cmd=frame.remote[id-2];
            assert(cmd.peer==id&&cmd.sequence==1&&cmd.x==100*id&&
                cmd.y==-100*id&&cmd.lookX==500*id&&cmd.lookY==-500*id);
        }
        const auto retained=frame;
        now+=milliseconds(40);
        publish(2,true);read();
        assert(frame.remote[0].sequence==2&&!frame.remote[0].flags&&
            !frame.remote[0].x&&!frame.remote[0].lookX);
        for(uint8_t id=3;id<=players;++id)
            assert(frame.remote[id-2].sequence==1&&frame.remote[id-2].x==100*id);
        now+=milliseconds(35);read();
        assert(frame.freshMask==(mask&~1u)); // original 75ms boundary
        now+=milliseconds(1);read();
        assert(frame.freshMask==2&&frame.remote[0].sequence==2);
        for(uint8_t id=3;id<=4;++id)
            assert(!frame.remote[id-2].sequence&&!frame.remote[id-2].flags);
        now+=milliseconds(40);read();
        assert(!frame.freshMask&&!frame.remote[0].sequence);
        assert(retained.remote[0].sequence==1&&retained.remote[0].x==200);
        publish(uint8_t(mask&~1u),false);read();
        assert(frame.freshMask==(mask&~1u));
        // Normal next story stage admits new input sequences at one;
        // the previous numeric epoch cannot expose the new frame.
        ++epoch;++episode;++stage;sequences={};now+=milliseconds(25);
        publish(uint8_t(mask&~1u),true);
        assert(!ReadHostControlFrame(inbox,epoch-1,mask,now,frame));
        assert(!frame.epoch&&!frame.freshMask);
        read();assert(frame.epoch==epoch&&frame.freshMask==(mask&~1u));
        for(uint8_t id=2;id<=players;++id)
            assert(frame.remote[id-2].sequence==1&&!frame.remote[id-2].flags&&
                !frame.remote[id-2].x&&!frame.remote[id-2].lookX);
        for(uint8_t id=players+1;id<=4;++id)
            assert(!frame.remote[id-2].sequence);
    }
    std::cout<<"ORIGINAL_HOST_CONTROL_FRAME_PASS same-clock independent movement, staggered release, partial expiry, fresh resume and new stage; staged values only\n";
}

// Ordinary valid per-peer groups at a frame boundary. A full queue
// must not accept just the first release and strand the other guests.
static void OrdinaryHostControlBatchOffer(){
    for(uint8_t players=2;players<=4;++players){
        HostHumanInputGate gate;
        const HumanWorldScope scope{91,51,12};
        assert(gate.Bind(scope));
        for(uint8_t id=2;id<=players;++id)assert(gate.SetPeer(id,100+id));
        const size_t groupSize=players-1;
        std::array<HumanInput,3> group{};
        // Arrival order is deliberately reversed; it is not rewritten
        // into slot order or coalesced across frames.
        auto prepare=[&](uint32_t seq,bool release,uint64_t stamp){
            for(uint8_t i=0;i<groupSize;++i){
                const uint8_t id=players-i;
                auto f=Frame(scope.session,scope.scene,scope.roster_revision,
                    id,100+id,seq,stamp);
                f.move_x=release?0:int16_t(100*id);
                f.move_y=release?0:int16_t(-100*id);
                f.fire=release?0:1;
                f.jump=release?0:uint8_t(id%2);
                group[i]=f;
            }
        };
        const auto offer=[&]{
            return gate.OfferTrustedBatch(
                std::span<const HumanInput>{group.data(),groupSize},true);
        };
        prepare(1,false,1000);assert(offer());
        uint8_t next=players;
        assert(gate.Drain(1001,[&](const HumanInput& f){
            assert(f.player==next&&f.sequence==1&&f.move_x==100*next);
            --next;
        })==groupSize);
        assert(next==1&&gate.Pending()==0);
        // Fill until strictly fewer than groupSize slots remain.
        const size_t fill=gate.Capacity()-groupSize+1;
        for(size_t i=0;i<fill;++i)
            assert(gate.OfferTrusted(Frame(scope.session,scope.scene,
                scope.roster_revision,2,102,uint32_t(i+2),1010),true));
        prepare(uint32_t(fill+2),true,1011);
        const auto pending=gate.Pending();
        assert(!offer()&&gate.Pending()==pending);
        uint32_t expected=2;
        auto consumeBacklog=[&](const HumanInput& f){
            assert(f.player==2&&f.sequence==expected&&f.fire);
            ++expected;
        };
        assert(gate.Drain(1012,consumeBacklog)==gate.MaxDrain());
        // Same entire valid group fits now. Original stamps and order
        // are preserved; there was no earlier partial acceptance.
        assert(offer()&&gate.Pending()==pending-gate.MaxDrain()+groupSize);
        size_t released=0;
        next=players;
        while(gate.Pending()){
            const auto drained=gate.Drain(1012,[&](const HumanInput& f){
                if(expected<=fill+1){consumeBacklog(f);return;}
                assert(f.player==next&&f.sequence==fill+2&&
                    f.received_ms==1011&&!f.move_x&&!f.move_y&&!f.fire&&!f.jump);
                --next;++released;
            });
            assert(drained&&drained<=gate.MaxDrain());
        }
        assert(released==groupSize&&next==1&&expected==fill+2);
        prepare(uint32_t(fill+3),false,1020);assert(offer());
        next=players;
        assert(gate.DrainWithClock(1021,[]{return uint64_t(1021);},
            [&](const HumanInput& f){
                assert(f.player==next&&f.sequence==fill+3&&f.fire&&
                    f.move_x==100*next&&f.move_y==-100*next);
                --next;
            })==groupSize);
        assert(next==1&&gate.Pending()==0);
    }
    std::cout<<"ORIGINAL_HOST_CONTROL_BATCH_OFFER_PASS valid two to four player groups, whole-group backpressure, unchanged queue on failure, ordered releases and resumed movement; staged only\n";
}

// Reconcile independently fresh controls in ordinary movement/release,
// partial expiry, valid idle frames and normal lifecycle changes.
// No expired row is converted into a command or a native port write.
static void OrdinaryHostControlTransitions(){
    using namespace blackcoop;
    using Clock=std::chrono::steady_clock;
    using namespace std::chrono;
    for(uint8_t players=2;players<=4;++players){
        OriginalHostHumanInbox inbox;
        HostControlFrameConsumer consumer;
        const uint8_t mask=uint8_t((1u<<players)-1);
        const uint8_t remotes=uint8_t(mask&~1u);
        auto now=Clock::time_point{milliseconds(2000)};
        uint32_t epoch=71,episode=91,stage=1,session=11;
        uint64_t generation=1;
        std::array<uint32_t,5> sequences{};
        auto publish=[&](uint8_t selected,bool release){
            std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> rows{};
            const int32_t prefix[]={int32_t(episode),0,int32_t(stage),12,0,
                int32_t(episode+10),mask,int32_t(session),22,33,44,int32_t(epoch),0};
            size_t at=0;
            for(auto value:prefix)rows[at++]=value;
            int32_t count=0;
            for(uint8_t id=2;id<=players;++id){
                if(!(selected&(1u<<(id-1))))continue;
                const int32_t row[]={id,int32_t(++sequences[id]),
                    release?0:100*id,release?0:-100*id,1000*id,
                    release?0:int32_t(id%3+1),release?0:500*id,
                    release?0:-500*id,250};
                for(auto value:row)rows[at++]=value;
                ++count;
            }
            rows[12]=count;
            assert(inbox.IngestScoped(rows.data(),at,now,now,[&]{return now;})
                ==unsigned(count));
        };
        HostControlTransitionFrame shown{};
        auto poll=[&](bool available,bool replace,uint8_t fresh,
                      uint8_t changed,uint8_t cleared){
            assert(consumer.Poll(inbox,generation,epoch,mask,now,shown));
            assert(shown.available==available&&shown.replaceAll==replace&&
                shown.current.freshMask==fresh&&shown.changedMask==changed&&
                shown.clearedMask==cleared);
            assert(shown.lifecycleGeneration==(available?generation:0));
            assert(shown.current.epoch==(available?epoch:0)&&
                shown.current.participants==(available?mask:0));
            for(uint8_t id=2;id<=4;++id){
                const auto& value=shown.current.remote[id-2];
                if(fresh&(1u<<(id-1))){
                    assert(value.peer==id&&value.sceneEpoch==epoch&&value.sequence);
                }else{
                    assert(!value.peer&&!value.sequence&&!value.sceneEpoch&&
                        !value.x&&!value.y&&!value.yaw&&!value.flags&&
                        !value.lookX&&!value.lookY);
                }
            }
        };
        // Valid idle committed state is distinct from an unavailable frame.
        publish(0,false);poll(true,true,0,0,0);
        publish(remotes,false);poll(true,false,remotes,remotes,0);
        const auto retained=shown;
        poll(true,false,remotes,0,0);
        now+=milliseconds(40);
        publish(2,true);poll(true,false,remotes,2,0);
        const auto released=shown.current.remote[0];
        assert(released.sequence==2&&!released.flags&&!released.x&&
            !released.y&&!released.lookX&&!released.lookY);
        for(uint8_t id=3;id<=players;++id)
            assert(shown.current.remote[id-2].x==100*id);
        now+=milliseconds(35);poll(true,false,remotes,0,0);
        now+=milliseconds(1);
        poll(true,false,2,0,uint8_t(remotes&~2u));
        assert(shown.current.remote[0].sequence==2);
        now+=milliseconds(40);
        poll(true,false,0,0,2);
        poll(true,false,0,0,0);
        assert(retained.current.remote[0].sequence==1&&
            retained.current.remote[0].x==200);
        // Skip application of earlier hints: the full new table is usable.
        publish(remotes,false);poll(true,false,remotes,remotes,0);
        assert(shown.current.remote[0].sequence==3&&shown.current.remote[0].x==200);
        // A different valid room can reuse the numeric epoch. The caller's
        // lifecycle generation must change, so no prior lane is retained.
        ++generation;++session;sequences={};now+=milliseconds(10);
        publish(2,true);poll(true,true,2,2,0);
        assert(shown.current.remote[0].sequence==1&&!shown.current.remote[0].x);
        ++generation;++epoch;++episode;++stage;sequences={};
        now+=milliseconds(10);
        publish(remotes,false);poll(true,true,remotes,remotes,0);
        // Ordinary end-of-session notification clears the entire cache.
        const int32_t ended[]={0,0};
        assert(inbox.IngestScoped(ended,2,now,now,[&]{return now;})==0);
        poll(false,true,0,0,0);
    }
    std::cout<<"ORIGINAL_HOST_CONTROL_TRANSITIONS_PASS real release distinct from expired cache row, independent live controls, valid idle and room/stage replacement; staged only\n";
}

int main(){
    OrdinaryHostControlTransitions();
    OrdinaryHostControlBatchOffer();
    OrdinaryHostControlFrame();
    OrdinaryHostDispatchAge();
    bo_bridge::OrdinaryHostSerialDispatch();
    OrdinaryScopedPadRounds();
    HostHumanInputGate gate;
    const HumanWorldScope first{19,8,21},next{19,8,22},otherScene{19,9,23};
    assert(!gate.Bind({0,8,1})&&!gate.Bind({19,0,1})&&!gate.Bind({19,8,0}));
    assert(gate.Bind(first));
    assert(gate.SetPeer(2,90)&&gate.SetPeer(3,81));
    assert(!gate.SetPeer(1,33)&&!gate.SetPeer(5,33));
    auto f=Frame(19,8,21,2,90,1,1000);
    assert(!gate.OfferTrusted(f,false));
    assert(!gate.OfferTrusted(Frame(19,8,21,1,90,1,1000),true));
    assert(!gate.OfferTrusted(Frame(19,8,21,4,33,1,1000),true));
    assert(!gate.OfferTrusted(Frame(19,8,20,2,90,1,1000),true));
    assert(!gate.OfferTrusted(Frame(19,9,21,2,90,1,1000),true));
    assert(!gate.OfferTrusted(Frame(20,8,21,2,90,1,1000),true));
    assert(!gate.OfferTrusted(Frame(19,8,21,2,91,1,1000),true));
    auto invalid=f;invalid.move_x=1001;
    assert(!gate.OfferTrusted(invalid,true));
    invalid=f;invalid.yaw=18001;
    assert(!gate.OfferTrusted(invalid,true));
    invalid=f;invalid.jump=2;
    assert(!gate.OfferTrusted(invalid,true));
    invalid=f;invalid.fire=2;
    assert(!gate.OfferTrusted(invalid,true));
    assert(gate.OfferTrusted(f,true));
    bool outsiderBound=true,outsiderSet=true;
    std::size_t outsiderDrained=7;
    std::thread outsider([&]{
        outsiderBound=gate.Bind(next);
        outsiderSet=gate.SetPeer(2,91);
        outsiderDrained=gate.Drain(1001,[](const HumanInput&){assert(false);});
    });
    outsider.join();
    assert(!outsiderBound&&!outsiderSet&&outsiderDrained==0);
    std::vector<uint32_t> seen;
    assert(gate.Drain(1001,[&](const HumanInput& value){
        seen.push_back(value.sequence);
        // Reentrant producer: callback must never run while holding mutex.
        assert(gate.OfferTrusted(Frame(19,8,21,2,90,2,1001),true));
    })==1);
    assert(gate.Drain(1002,[&](const HumanInput& value){seen.push_back(value.sequence);})==1);
    assert((seen==std::vector<uint32_t>{1,2}));
    // Duplicate, replay and older sequence all filtered on owning game thread.
    assert(gate.OfferTrusted(Frame(19,8,21,2,90,2,1002),true));
    assert(gate.OfferTrusted(Frame(19,8,21,2,90,4,1002),true));
    assert(gate.OfferTrusted(Frame(19,8,21,2,90,3,1002),true));
    assert(gate.Drain(1004,[&](const HumanInput& x){seen.push_back(x.sequence);})==1);
    assert(seen.back()==4);
    // Stale clock packets and future timestamps are dropped.
    assert(gate.OfferTrusted(Frame(19,8,21,2,90,5,100),true));
    assert(gate.OfferTrusted(Frame(19,8,21,2,90,6,1800),true));
    assert(gate.Drain(1500,[](const HumanInput&){assert(false);})==0);
    // A peer leaves; identity is NOT a reused slot index.
    assert(gate.OfferTrusted(Frame(19,8,21,2,90,7,1500),true));
    assert(gate.SetPeer(2,0));
    assert(gate.Pending()==0);
    assert(!gate.OfferTrusted(Frame(19,8,21,2,90,8,1500),true));
    // New join same id must take a DIFFERENT authoritative generation.
    assert(gate.SetPeer(2,91));
    assert(!gate.OfferTrusted(Frame(19,8,21,2,90,8,1500),true));
    assert(gate.OfferTrusted(Frame(19,8,21,2,91,1,1501),true));
    assert(gate.Drain(1502,[&](const HumanInput& value){
        assert(value.peer_generation==91&&value.sequence==1);
    })==1);
    // Changing roster revision or actual game-scene epoch resets all identities.
    assert(gate.OfferTrusted(Frame(19,8,21,2,91,2,1503),true));
    assert(gate.Bind(next)&&gate.Pending()==0);
    assert(!gate.OfferTrusted(Frame(19,8,21,2,91,3,1503),true));
    assert(!gate.OfferTrusted(Frame(19,8,22,2,91,3,1503),true));
    assert(gate.SetPeer(2,92));
    assert(gate.OfferTrusted(Frame(19,8,22,2,92,1,1504),true));
    assert(gate.Bind(otherScene)&&gate.Pending()==0);
    assert(gate.SetPeer(2,93));
    assert(!gate.OfferTrusted(Frame(19,8,22,2,92,2,1505),true));
    // Ring exhaustion must reject new work, never grow or block a game frame.
    for(uint32_t seq=1;seq<=gate.Capacity();++seq)
        assert(gate.OfferTrusted(Frame(19,9,23,2,93,seq,1600),true));
    assert(!gate.OfferTrusted(Frame(19,9,23,2,93,49,1600),true));
    uint32_t last=0,total=0;
    while(gate.Pending()) {
        assert(gate.Drain(1610,[&](const HumanInput& value){
            assert(value.sequence==++last);++total;
        })<=gate.MaxDrain());
    }
    assert(total==gate.Capacity()&&last==48);
    // A callback is allowed to advance the actual game scene. The second
    // already-drained command MUST NOT run against the new scene.
    assert(gate.Bind({19,11,24})&&gate.SetPeer(2,97));
    assert(gate.OfferTrusted(Frame(19,11,24,2,97,1,2000),true));
    assert(gate.OfferTrusted(Frame(19,11,24,2,97,2,2000),true));
    uint32_t reentrant_scene_calls=0;
    assert(gate.Drain(2001,[&](const HumanInput& input){
        ++reentrant_scene_calls;
        assert(input.sequence==1);
        assert(gate.Bind({19,12,25}));
    })==1);
    assert(reentrant_scene_calls==1);
    // The same guard must stop callbacks when the first event removes a
    // player (leave/disconnect/rejoin) from its authenticated roster.
    assert(gate.SetPeer(2,98));
    assert(gate.OfferTrusted(Frame(19,12,25,2,98,1,2100),true));
    assert(gate.OfferTrusted(Frame(19,12,25,2,98,2,2100),true));
    uint32_t reentrant_leave_calls=0;
    assert(gate.Drain(2101,[&](const HumanInput& input){
        ++reentrant_leave_calls;
        assert(input.sequence==1);
        assert(gate.SetPeer(2,0));
    })==1);
    assert(reentrant_leave_calls==1);
    std::cout<<"HOST_HUMAN_INPUT_GATE_PASS: authenticated source required, host scene/roster and reconnect identity fenced, replay/overflow/stale/thread guarded\n";
    std::cout<<"NO BLACK gameplay, remote body, actual authenticated transport integration, or original world mutation\n";
}
