#include "remote_ally_roster.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <thread>
using namespace bo_bridge;
static bo::Packet Snap(uint32_t tick,std::initializer_list<bo::Actor> actors){
    std::array<bo::Actor,bo::kMaxPlayers> array{};
    uint8_t n=0;
    for(const auto& actor:actors){assert(n<bo::kMaxPlayers);array[n++]=actor;}
    bo::Packet packet{};
    assert(bo::Decode(bo::Snapshot(tick,array,n),packet));
    return packet;
}
// Valid ordinary movement: each participant sees exactly the other
// participants in one immutable, consistently ordered display batch.
static void CheckOrdinaryDisplayFrames(){
    for(uint8_t count=2;count<=4;++count){
        std::array<RemoteAllyRoster,4> phones{};
        std::array<bo::Actor,bo::kMaxPlayers> positions{};
        std::array<std::array<uint64_t,5>,4> generations{};
        const uint32_t scene=41+count;
        for(uint8_t i=0;i<count;++i)
            assert(phones[i].BindScene(scene,i+1));
        for(uint32_t tick=1;tick<=4;++tick){
            // Reverse wire enumeration on alternating valid ticks. Slot
            // identity and display ordering must not depend on packet order.
            for(uint8_t i=0;i<count;++i){
                const uint8_t id=tick%2?i+1:count-i;
                positions[i]={id,int32_t(100*id+tick*id),
                    -int32_t(50*id+tick*(5-id))};
            }
            bo::Packet packet{};
            assert(bo::Decode(bo::Snapshot(tick,positions,count),packet));
            const uint64_t now=1000+tick*50;
            for(uint8_t i=0;i<count;++i){
                auto& phone=phones[i];
                assert(phone.ApplyTrustedSnapshot(packet,scene,now));
                AllyDisplayFrame frame{};
                assert(phone.ReadFrame(now,frame));
                assert(frame.local.player==i+1&&frame.local.scene==scene&&
                    frame.local.tick==tick&&frame.local.generation==0&&
                    frame.local.appearance==VisualKind::OriginalFirstPerson);
                assert(frame.count==count-1);
                uint8_t at=0;
                for(uint8_t id=1;id<=count;++id){
                    if(id==i+1)continue;
                    const auto& body=frame.remotes[at++];
                    assert(body.player==id&&body.scene==scene&&body.tick==tick&&
                        body.appearance==VisualKind::RemoteAllyBody&&
                        body.x==int32_t(100*id+tick*id)&&
                        body.y==-int32_t(50*id+tick*(5-id))&&body.generation);
                    auto& generation=generations[i][id];
                    if(tick==1)generation=body.generation;
                    else assert(generation==body.generation);
                }
                for(;at<frame.remotes.size();++at)
                    assert(frame.remotes[at].player==0);
                const auto retained=frame;
                assert(!phone.ReadFrame(now+bo::kPeerTimeoutMs+1,frame));
                assert(frame.local.tick==retained.local.tick&&frame.count==retained.count);
                bool foreignRead=true;
                std::thread foreign([&]{AllyDisplayFrame other{};
                    foreignRead=phone.ReadFrame(now,other);});
                foreign.join();assert(!foreignRead);
            }
        }
    }
    std::cout<<"ORIGINAL_ALLY_ATOMIC_DISPLAY_FRAME_PASS two to four participants, local FPS separate, ordered independent remote poses and stable generations over ordinary movement; staged values only\n";
}
// Valid successive snapshots only: keep other bodies while one guest
// leaves and later returns, and retire all old identities at stage/room
// handoff. A detached renderer fixture consumes retire before create.
static void CheckOrdinaryDisplayTransitions(){
    for(uint8_t count=2;count<=4;++count){
        for(uint8_t self=1;self<=count;++self){
            // The local phone must remain in every snapshot it consumes.
            if(count>2&&self==count)continue;
            RemoteAllyRoster roster;
            const uint32_t scene=70+count;
            assert(roster.BindScene(scene,self));
            std::array<AllyDisplayIdentity,5> visible{};
            AllyDisplayFrame last{};
            bool started=false;
            uint64_t now=1000;
            auto consume=[&](uint32_t tick,uint32_t currentScene,uint8_t members,
                             uint8_t expectedRetired,uint8_t expectedCreated){
                std::array<bo::Actor,bo::kMaxPlayers> positions{};
                for(uint8_t i=0;i<members;++i){
                    const uint8_t id=members-i;
                    positions[i]={id,int32_t(100*id+tick),-int32_t(50*id+tick)};
                }
                bo::Packet packet{};
                assert(bo::Decode(bo::Snapshot(tick,positions,members),packet));
                now+=50;
                assert(roster.ApplyTrustedSnapshot(packet,currentScene,now));
                AllyDisplayTransition change{};
                assert(roster.ReadTransition(now,started?&last:nullptr,change));
                assert(change.retiredCount==expectedRetired);
                for(uint8_t i=0;i<change.retiredCount;++i){
                    const auto id=change.retired[i];
                    assert(id.player!=self&&id.player>=1&&id.player<=4);
                    assert(visible[id.player]==id);
                    visible[id.player]={};
                }
                uint8_t created=0;
                assert(change.current.local.player==self&&
                    change.current.local.scene==currentScene&&
                    change.current.local.tick==tick&&change.current.count==members-1);
                for(uint8_t i=0;i<change.current.count;++i){
                    const auto& body=change.current.remotes[i];
                    const auto id=DisplayIdentity(body);
                    assert(id.player!=self&&body.tick==tick&&body.scene==currentScene);
                    assert(body.x==int32_t(100*id.player+tick)&&
                        body.y==-int32_t(50*id.player+tick)&&id.generation);
                    if(change.create[i]){
                        assert(!visible[id.player].generation);
                        visible[id.player]=id;++created;
                    }else assert(visible[id.player]==id);
                }
                assert(created==expectedCreated);
                for(uint8_t id=1;id<=4;++id)
                    assert(bool(visible[id].generation)==(id<=members&&id!=self));
                last=change.current;started=true;
            };
            consume(1,scene,count,0,count-1);
            consume(2,scene,count,0,0);
            consume(3,scene,count,0,0);
            if(count>2){
                const auto old=visible[count];
                consume(4,scene,count-1,1,0);
                consume(5,scene,count-1,0,0);
                consume(6,scene,count,0,1);
                assert(visible[count].generation!=old.generation);
            }
            assert(roster.BindScene(scene+1,self));
            consume(1,scene+1,count,count-1,count-1);
            consume(2,scene+1,count,0,0);
            assert(roster.ResetSession());
            assert(roster.BindScene(scene+1,self));
            consume(1,scene+1,count,count-1,count-1);
            consume(2,scene+1,count,0,0);
        }
    }
    std::cout<<"ORIGINAL_ALLY_DISPLAY_TRANSITION_PASS retained poses, departed body retirement, same-slot rejoin, stage and room replacement; staged values only\n";
}
int main(){
    CheckOrdinaryDisplayTransitions();
    CheckOrdinaryDisplayFrames();
    auto two=Snap(1,{{1,2,3},{2,5,6}});
    RemoteAllyRoster host,guest;
    AvatarView view{};
    assert(!host.BindScene(0,1));
    assert(!host.BindScene(10,0));
    assert(host.BindScene(10,1)&&guest.BindScene(10,2));
    assert(!host.ReadRemote(2,100,view));
    assert(!guest.ApplyTrustedSnapshot(two,11,100));
    assert(host.ApplyTrustedSnapshot(two,10,100));
    assert(guest.ApplyTrustedSnapshot(two,10,100));
    assert(host.ReadLocal(100,view)&&view.player==1&&view.appearance==VisualKind::OriginalFirstPerson);
    assert(!host.ReadRemote(1,100,view));
    assert(host.ReadRemote(2,100,view)&&view.appearance==VisualKind::RemoteAllyBody);
    const auto hostRemoteGeneration=view.generation;
    assert(guest.ReadLocal(100,view)&&view.player==2&&view.appearance==VisualKind::OriginalFirstPerson);
    assert(!guest.ReadRemote(2,100,view));
    assert(guest.ReadRemote(1,100,view)&&view.player==1&&view.appearance==VisualKind::RemoteAllyBody);
    assert(!guest.ReadRemote(5,100,view));
    assert(!guest.ApplyTrustedSnapshot(two,10,101)); // duplicate
    auto wrong=Snap(2,{{1,0,0},{3,4,5}});
    assert(!guest.ApplyTrustedSnapshot(wrong,10,102)); // guest's self ID missing
    auto dup=two;dup.tick=2;dup.actors[1].id=1;
    assert(!host.ApplyTrustedSnapshot(dup,10,102));
    assert(host.ReadRemote(2,100,view)&&view.generation==hostRemoteGeneration);
    assert(!host.ReadRemote(2,100+bo::kPeerTimeoutMs+1,view));
    bool foreign=false;
    std::thread worker([&]{foreign=guest.ReadRemote(1,101,view);});
    worker.join();assert(!foreign);
    // The guest who leaves and later rejoins must get a new appearance generation.
    assert(host.ApplyTrustedSnapshot(Snap(2,{{1,1,1},{3,3,3}}),10,200));
    assert(!host.ReadRemote(2,200,view));
    assert(host.ApplyTrustedSnapshot(Snap(3,{{1,2,2},{2,7,7}}),10,300));
    assert(host.ReadRemote(2,300,view)&&view.generation!=hostRemoteGeneration);
    // Scene epoch and the local-self selection invalidate all remote body state.
    assert(guest.BindScene(11,2));
    assert(!guest.ReadRemote(1,300,view));
    assert(!guest.ApplyTrustedSnapshot(two,10,301));
    assert(guest.ApplyTrustedSnapshot(two,11,301));
    assert(guest.BindScene(12,1)); // this phone later becomes the host
    assert(!guest.ReadRemote(2,302,view));
    assert(guest.ApplyTrustedSnapshot(two,12,302));
    assert(guest.ReadRemote(2,302,view));
    const uint64_t oldGeneration=view.generation;
    assert(oldGeneration!=0);
    assert(guest.ReadLocal(302,view)&&view.player==1);
    // A different authenticated room in the SAME scene starts at tick=1.
    // Foreign threads must not erase the live guest or host view.
    bool foreignReset=true;
    std::thread resetWorker([&]{foreignReset=guest.ResetSession();});
    resetWorker.join();
    assert(!foreignReset);
    assert(guest.ReadRemote(2,302,view));
    assert(guest.ResetSession());
    assert(!guest.ReadRemote(2,302,view));
    assert(!guest.ApplyTrustedSnapshot(two,12,400));
    assert(guest.BindScene(12,1));
    assert(guest.ApplyTrustedSnapshot(two,12,400));
    assert(guest.ReadRemote(2,400,view));
    assert(view.tick==1 && view.generation!=oldGeneration && view.generation!=0);
    // Replayed packets from the old session cannot replace the fresh roster.
    assert(!guest.ApplyTrustedSnapshot(two,12,401));
    assert(guest.ReadRemote(2,401,view) && view.generation!=oldGeneration);
    std::cout<<"ALLY_VIEW_CONTRACT_PASS: host sees guest body, guest sees host body,"
                " self only first-person, stale/scene/ownership guarded\\n";
    std::cout<<"No actual BLACK render, actor creation, AI ownership or mission start\\n";
}
