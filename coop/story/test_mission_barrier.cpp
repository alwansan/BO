#include "mission_barrier.hpp"
#include "../room_network/room_original_guest_host_world_contract.hpp"
#include "../room_network/room_original_trusted_input_contract.hpp"
#include <array>
#include <chrono>
#include <cassert>
#include <iostream>
#include <thread>
using namespace bo_story;
// Exercise ordinary positive stage continuation across the staged story
// contract and the existing native value consumers. The engine transition,
// scene loading and authenticated host delivery are synthetic attestations.
static void OrdinaryTeamContinuation(){
    using namespace blackcoop;
    using Clock=std::chrono::steady_clock;
    for(uint8_t count=2;count<=4;++count){
        HostMissionBarrier host;
        std::array<GuestMissionBarrier,3> guests{};
        std::array<OriginalGuestHostWorldInbox,3> world{};
        OriginalHostHumanInbox inputs;
        const uint8_t mask=uint8_t((1u<<count)-1);
        MissionTicket last{},committed{};
        // Successive stages within mission 0, then the next mission.
        for(uint32_t round=0;round<3;++round){
            const MissionTicket next{90,100+round,round==2?1u:0u,
                round==0?1u:round==1?2u:1u,300+round,mask};
            if(!round){
                assert(host.Prepare(next,true));
                for(uint8_t i=0;i<count-1;++i)
                    assert(guests[i].AcceptPrepare(next,i+2,true));
            }else{
                assert(host.PrepareNext(last,next,true,true));
                for(uint8_t i=0;i<count-1;++i){
                    assert(guests[i].AcceptNextPrepare(last,next,true));
                    world[i].InvalidateValues();
                    assert(!world[i].Fresh(1000+round*100));
                }
                // This is the existing uncommitted JNI reply, not a new
                // input policy. It retires all old held controls.
                const int32_t idle[]={0,0};
                assert(inputs.Ingest(idle,2)==0&&inputs.Epoch()==0);
            }
            assert(host.Prepared()&&!host.Committed()&&host.ReadyMask()==0);
            assert(host.Ticket()==next);
            for(uint8_t i=0;i<count-1;++i)
                assert(!guests[i].Ready()&&!guests[i].Committed());
            assert(host.Ready(next,1,next.scene_epoch,true));
            // Normal arrivals: do not synthesize the slowest player's READY.
            for(uint8_t i=0;i<count-1;++i){
                assert(!host.Commit(committed));
                assert(guests[i].MarkActuallyLoaded(next.mission,next.stage,next.scene_epoch));
                assert(host.Ready(next,i+2,next.scene_epoch,true));
            }
            assert(host.ReadyMask()==mask&&host.Commit(committed)&&committed==next);
            for(uint8_t i=0;i<count-1;++i)
                assert(guests[i].AcceptCommit(committed,true));
            // Same participants resume at tick/sequence one in the new scene.
            // Use the actual scoped native world/input parsers; no socket or
            // original actor is instantiated by this composition fixture.
            const uint64_t at=1000+round*100;
            for(uint8_t i=0;i<count-1;++i){
                OriginalGuestLaunchMatchKey key{};
                key.originalEpisode=40+round;key.sceneEpoch=next.scene_epoch;
                key.rosterRevision=9;key.tokenLo=uint32_t(next.nonce);
                key.level=uint8_t(next.mission);key.stage=uint8_t(next.stage);
                key.selfSlot=i+2;key.participants=mask;
                std::array<int32_t,28> frame{};
                frame[0]=int32_t(next.scene_epoch);frame[1]=1;
                frame[2]=i+2;frame[3]=count;
                size_t offset=4;
                for(uint8_t id=1;id<=count;++id){
                    const int32_t row[]={id,int32_t(100*id+10*round),
                        int32_t(20*id),-int32_t(30*id),int32_t(1000*id),0};
                    for(int32_t value:row)frame[offset++]=value;
                }
                assert(world[i].IngestScoped(key,frame.data(),offset,at,350));
                assert(world[i].MatchesSourceScope(key)&&world[i].Tick()==1&&
                       world[i].PlayerMask(at)==mask);
                for(uint8_t id=1;id<=count;++id){
                    OriginalHostAvatar pose{};
                    if(id==key.selfSlot){assert(!world[i].ReadRemote(id,at,pose));continue;}
                    assert(world[i].ReadRemote(id,at,pose)&&pose.id==id&&
                        pose.x==int32_t(100*id+10*round)&&pose.y==20*id);
                }
            }
            std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> input{};
            const int32_t prefix[]={int32_t(70+round),int32_t(next.mission),
                int32_t(next.stage),9,0,int32_t(next.nonce),mask,90,0,0,0,
                int32_t(next.scene_epoch),int32_t(count-1)};
            size_t offset=0;
            for(int32_t value:prefix)input[offset++]=value;
            for(uint8_t id=2;id<=count;++id){
                const int32_t row[]={id,1,int32_t(id*100),-int32_t(id*100),
                    int32_t(id*1000),int32_t(round%2),0,0,250};
                for(int32_t value:row)input[offset++]=value;
            }
            const auto now=Clock::now();
            assert(inputs.IngestScoped(input.data(),offset,now,now,[now]{return now;})
                ==unsigned(count-1));
            for(uint8_t id=2;id<=count;++id){
                TrustedHumanCommand command{};
                assert(inputs.Fresh(id,command,now)&&command.sequence==1&&
                    command.sceneEpoch==next.scene_epoch&&command.x==100*id);
            }
            last=next;
        }
    }
    std::cout<<"ORIGINAL_TEAM_STAGE_CONTINUATION_PASS two to four players, successive stages and mission, fresh READY/COMMIT, native world/input resume at tick one; synthetic only\n";
}
int main(){
    OrdinaryTeamContinuation();
    HostMissionBarrier host;GuestMissionBarrier guest,third;
    const MissionTicket a{31,751,7,1,900,0b0111};
    MissionTicket commit{};
    assert(!host.Prepare(a,false)); // guest cannot select mission
    assert(host.Prepare(a,true));
    assert(!host.Commit(commit)); // roster 2/4 or 3/4 alone is not START
    assert(!host.Ready(a,2,900,false)); // untrusted peer
    assert(!host.Ready(a,2,899,true)); // loaded wrong scene
    assert(!host.Ready(a,4,900,true)); // not a roster member
    assert(!guest.AcceptPrepare(a,2,false));
    assert(guest.AcceptPrepare(a,2,true));
    assert(third.AcceptPrepare(a,3,true));
    assert(!guest.MarkActuallyLoaded(8,1,900));
    assert(!guest.MarkActuallyLoaded(7,2,900));
    assert(!guest.MarkActuallyLoaded(7,1,899));
    assert(!guest.AcceptCommit(a,true)); // commit before READY prohibited
    assert(guest.MarkActuallyLoaded(7,1,900));
    assert(third.MarkActuallyLoaded(7,1,900));
    assert(!guest.AcceptCommit(a,false)); // forged host
    assert(host.Ready(a,1,900,true));
    assert(host.Ready(a,2,900,true));
    assert(!host.Ready(a,2,900,true)); // duplicate
    assert(!host.Commit(commit)); // still waiting on third phone
    assert(host.Ready(a,3,900,true));
    assert(host.ReadyMask()==a.participants);
    assert(host.Commit(commit)&&commit==a);
    assert(!host.Commit(commit)); // one-shot
    assert(guest.AcceptCommit(commit,true));
    assert(third.AcceptCommit(commit,true));
    assert(!guest.AcceptCommit(commit,true));
    assert(guest.Committed()&&third.Committed()&&host.Committed());
    bool foreign=false;
    std::thread worker([&]{foreign=host.Reset();});
    worker.join();assert(!foreign);
    assert(host.Reset()&&guest.Reset()&&third.Reset());
    // A stale READY from an earlier mission cannot authorize a later mission.
    const MissionTicket b{31,752,7,2,901,0b0011};
    assert(host.Prepare(b,true));
    assert(!host.Ready(a,2,900,true));
    assert(host.Ready(b,1,901,true));
    assert(!host.Commit(commit));
    assert(host.RemovePeer(2)); // do not silently switch to single-player
    assert(!host.Commit(commit));
    assert(!host.Prepare(MissionTicket{31,0,7,1,903,3},true));
    assert(!host.Prepare(MissionTicket{31,753,7,1,903,1},true));
    assert(host.Prepare(MissionTicket{31,753,7,1,903,3},true));
    assert(host.Reset());
    // The FIRST campaign mission is index 0, and stage 0 is legitimate.
    // This exact bug previously rejected the first selectable mission.
    const MissionTicket first{44,333,0,0,1,0b0011};
    assert(host.Prepare(first,true));
    assert(guest.AcceptPrepare(first,2,true));
    assert(guest.MarkActuallyLoaded(0,0,1));
    assert(host.Ready(first,1,1,true));
    assert(host.Ready(first,2,1,true));
    assert(host.Commit(commit)&&commit==first);
    assert(guest.AcceptCommit(commit,true));
    assert(host.Reset()&&guest.Reset());
    assert(!host.Prepare(MissionTicket{45,777,8,0,1,3},true)); // no mission #8
    std::cout<<"MISSION_BARRIER_PASS: host ticket, all connected peers loaded exact scene,"
                " authenticated ready/commit, cancellation and replay fences\n";
    std::cout<<"No BLACK engine Start, game scene loader, or live TLS wiring claimed\n";
}
