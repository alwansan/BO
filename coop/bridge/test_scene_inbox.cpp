#include "scene_inbox.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>
using namespace bo_bridge;

Command Make(uint8_t player,uint32_t scene,uint32_t seq,int16_t x=0,int16_t y=0) {
    return {Kind::RemoteInput,player,scene,seq,x,y};
}
// All commands in these rounds are valid. The first old-stage callback
// models a normal synchronous story transition on the owner thread.
static void OrdinaryStageHandoff(){
    for(uint8_t players=2;players<=4;++players){
        SceneInbox inbox;
        const uint32_t stage=101+players,next=stage+1;
        assert(inbox.BindScene(stage));
        // Fill more than one bounded drain, with independent guest input.
        for(uint32_t seq=1;seq<=17;++seq)
            for(uint8_t id=2;id<=players;++id)
                assert(inbox.Offer(Make(id,stage,seq,100*id,-100*id)));
        unsigned oldDelivered=0;
        assert(inbox.Drain([&](const Command& c){
            ++oldDelivered;
            assert(c.scene==stage&&c.player==2&&c.sequence==1);
            assert(inbox.BindScene(next));
            for(uint8_t id=2;id<=players;++id)
                assert(inbox.Offer(Make(id,next,1,-100*id,100*id)));
        })==1);
        assert(oldDelivered==1&&inbox.Pending()==size_t(players-1));
        uint8_t expected=2;
        assert(inbox.Drain([&](const Command& c){
            assert(c.scene==next&&c.player==expected&&c.sequence==1);
            assert(c.move_x==-100*expected&&c.move_y==100*expected);
            ++expected;
            // Reobserving the SAME loaded stage preserves the other peers.
            assert(inbox.BindScene(next));
        })==size_t(players-1));
        assert(expected==players+1&&inbox.Pending()==0);
        for(uint8_t id=2;id<=players;++id)
            assert(inbox.Offer(Make(id,next,2,0,0)));
        expected=2;
        assert(inbox.Drain([&](const Command& c){
            assert(c.scene==next&&c.player==expected++&&c.sequence==2);
            assert(c.move_x==0&&c.move_y==0);
        })==size_t(players-1));
        assert(inbox.Pending()==0);
    }
    // Local engine can leave and re-enter the same numerical scene.
    // Its old detached commands must not enter the new incarnation.
    SceneInbox revisit;
    assert(revisit.BindScene(20));
    assert(revisit.Offer(Make(2,20,1,100,0)));
    assert(revisit.Offer(Make(3,20,1,200,0)));
    assert(revisit.Drain([&](const Command& c){
        assert(c.player==2);
        assert(revisit.BindScene(21)&&revisit.BindScene(20));
        assert(revisit.Offer(Make(3,20,1,-200,0)));
    })==1);
    assert(revisit.Drain([](const Command& c){
        assert(c.player==3&&c.scene==20&&c.sequence==1&&c.move_x==-200);
    })==1);
    std::cout<<"ORIGINAL_SCENE_INBOX_ORDINARY_HANDOFF_PASS old extracted suffix retired, new stage independent input, same-stage rebind continuity and revisit identity; staged only\n";
}
// A consumer may enqueue more ordinary control values and indirectly
// request another drain. The outer dispatch must finish in FIFO order;
// nested drains defer without removing commands or spending another budget.
static void OrdinarySerializedDispatch(){
    for(uint8_t players=2;players<=4;++players){
        SceneInbox inbox;
        constexpr uint32_t scene=61;
        assert(inbox.BindScene(scene));
        std::vector<Command> expected;
        for(uint32_t seq=1;seq<=18;++seq){
            for(uint8_t id=2;id<=players;++id){
                const auto cmd=Make(id,scene,seq,100*id,-100*id);
                assert(inbox.Offer(cmd));expected.push_back(cmd);
            }
        }
        size_t at=0;
        auto check=[&](const Command& c){
            assert(at<expected.size());const auto& want=expected[at++];
            assert(c.player==want.player&&c.sequence==want.sequence&&
                c.scene==want.scene&&c.move_x==want.move_x&&c.move_y==want.move_y);
        };
        assert(inbox.Drain([&](const Command& c){
            check(c);
            if(at==1){
                for(uint8_t id=2;id<=players;++id){
                    const auto release=Make(id,scene,19,0,0);
                    assert(inbox.Offer(release));expected.push_back(release);
                }
                const auto pending=inbox.Pending();
                assert(inbox.Drain([](const Command&){assert(false);})==0);
                assert(inbox.Pending()==pending);
            }
        })==16);
        assert(at==16);
        while(inbox.Pending()){
            const auto before=at;
            const size_t delivered=inbox.Drain(check);
            assert(delivered&&delivered<=16&&at-before==delivered);
        }
        assert(at==expected.size());
    }
    // New-scene controls remain queued if a stage change and a nested drain
    // both occur in the original owner callback.
    SceneInbox next;
    assert(next.BindScene(70));
    assert(next.Offer(Make(2,70,1,100,0)));
    assert(next.Offer(Make(3,70,1,200,0)));
    assert(next.Drain([&](const Command& c){
        assert(c.player==2&&c.scene==70);
        assert(next.BindScene(71));
        assert(next.Offer(Make(2,71,1,-200,0)));
        assert(next.Offer(Make(3,71,1,-300,0)));
        assert(next.Drain([](const Command&){assert(false);})==0);
        assert(next.Pending()==2);
    })==1);
    uint8_t id=2;
    assert(next.Drain([&](const Command& c){
        assert(c.scene==71&&c.sequence==1&&c.player==id&&c.move_x==-100*id);
        ++id;
    })==2);
    assert(id==4&&next.Pending()==0);
    std::cout<<"ORIGINAL_SCENE_INBOX_SERIAL_DISPATCH_PASS FIFO independent movement and release, bounded nonoverlapping drains, new-stage commands deferred; staged only\n";
}
int main() {
    OrdinarySerializedDispatch();
    OrdinaryStageHandoff();
    SceneInbox inbox;
    auto first=Make(2,11,1,100,0);
    assert(!inbox.Offer(first)); // no game-thread owner until bound
    assert(!inbox.BindScene(0));
    assert(inbox.BindScene(11));
    assert(!inbox.Offer(Make(1,11,1)));
    assert(!inbox.Offer(Make(5,11,1)));
    assert(!inbox.Offer(Make(2,11,0)));
    assert(!inbox.Offer(Make(2,0,1)));
    assert(!inbox.Offer(Make(2,12,1)));
    assert(!inbox.Offer(Make(2,11,1,1001,0)));
    assert(!inbox.Offer(Make(2,11,1,0,-1001)));
    auto forged=Make(2,11,1);
    forged.kind=static_cast<Kind>(99);
    assert(!inbox.Offer(forged));
    forged.kind=Kind::PeerLeave; forged.move_x=1;
    assert(!inbox.Offer(forged));

    // Worker may enqueue but cannot bind a different game thread or drain.
    bool foreign_bound=true;
    std::size_t foreign_drained=99;
    std::thread worker([&]{
        foreign_bound=inbox.BindScene(12);
        assert(inbox.Offer(first));
        foreign_drained=inbox.Drain([](const Command&){assert(false);});
    });
    worker.join();
    assert(!foreign_bound && foreign_drained==0);
    assert(inbox.Pending()==1);
    std::vector<uint32_t> observed;
    assert(inbox.Drain([&](const Command& c){
        observed.push_back(c.sequence);
        // Callback executes outside the queue mutex: reentrant Offer is safe.
        assert(inbox.Offer(Make(2,11,2,0,-1000)));
    })==1);
    assert((observed==std::vector<uint32_t>{1}));
    assert(inbox.Drain([&](const Command& c){observed.push_back(c.sequence);})==1);
    assert((observed==std::vector<uint32_t>{1,2}));
    // Old and duplicate sequence values cannot be applied twice.
    assert(inbox.Offer(Make(2,11,2)));
    assert(inbox.Offer(Make(2,11,1)));
    assert(inbox.Offer(Make(2,11,4)));
    assert(inbox.Offer(Make(2,11,3)));
    assert(inbox.Drain([&](const Command& c){observed.push_back(c.sequence);})==1);
    assert(observed.back()==4);

    // Fixed-capacity ingress; no unbounded allocations from incoming packets.
    assert(inbox.BindScene(12));
    for(uint32_t seq=1;seq<=64;++seq) assert(inbox.Offer(Make(3,12,seq)));
    assert(!inbox.Offer(Make(3,12,65)));
    assert(inbox.Pending()==64);
    uint32_t prev=0;
    for(int step=0;step<4;++step) {
        assert(inbox.Drain([&](const Command& c){
            assert(c.player==3 && c.sequence==prev+1);
            prev=c.sequence;
        })==16);
    }
    assert(prev==64 && inbox.Pending()==0);
    assert(inbox.Offer(Make(3,12,65)));
    assert(inbox.Offer(Make(2,12,1)));
    // Re-enter scene from same game thread must keep queued commands.
    assert(inbox.BindScene(12));
    assert(inbox.Pending()==2);
    assert(inbox.Drain([&](const Command& c){assert(c.player==3 || c.player==2);})==2);

    // Change scene: invalidate pending events and reset per-peer sequence.
    assert(inbox.Offer(Make(2,12,900)));
    assert(inbox.BindScene(13));
    assert(inbox.Pending()==0);
    assert(!inbox.Offer(Make(2,12,901)));
    assert(inbox.Offer(Make(2,13,1)));
    assert(inbox.Drain([&](const Command& c){
        assert(c.scene==13 && c.sequence==1);
    })==1);
    assert(inbox.Pending()==0);

    // Peer leave is a value-only event, not a game object deletion.
    Command left{Kind::PeerLeave,3,13,1,0,0};
    assert(inbox.Offer(left));
    assert(inbox.Drain([&](const Command& c){assert(c.kind==Kind::PeerLeave);})==1);
    std::cout<<"PASS bounded cross-thread game-thread inbox, scene epochs, dedup, validation\n";
    std::cout<<"No BLACK hooks, guest writes, device test or networking performed\n";
}
