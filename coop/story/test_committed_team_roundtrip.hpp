// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Positive integration fixture. All positions, NPC values and objective
// changes below belong to a detached test world, NOT original gameplay.
// No production input injection, actor creation, network or engine calls.
#pragma once
#include "guest_committed_pad.hpp"
#include "host_committed_control.hpp"
#include "host_committed_objective.hpp"
#include "guest_committed_display_loop.hpp"
#include "guest_scene_display_model.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <iostream>

namespace bo_story {
inline void OrdinaryCommittedTeamRoundTrip(){
    using namespace blackcoop;
    using namespace bo_bridge;
    using Clock=std::chrono::steady_clock;
    using namespace std::chrono;
    constexpr OriginalObjectiveDescriptorId id{4,8,2,6,1,5,3,7};
    constexpr std::array<OriginalObjectiveDescriptorId,1> ids{id};
    for(uint8_t count=2;count<=4;++count){
        HostMissionBarrier host;
        std::array<GuestMissionBarrier,3> guests{};
        std::array<GuestCommittedPadReader,3> readers{};
        std::array<OriginalLocalPadTap,3> taps{};
        std::array<OriginalGuestHostWorldInbox,3> worlds{};
        std::array<OriginalGuestHostNpcInbox,3> npcs{};
        std::array<OriginalGuestCanonicalSourceBarrier,3> barriers{};
        std::array<GuestCommittedDisplayLoop,3> loops{};
        std::array<GuestSceneDisplayModel,3> models{};
        std::array<OriginalGuestLaunchMatchKey,3> keys{};
        std::array<uint32_t,3> sequence{};
        std::array<OriginalHostAvatar,5> hostRows{};
        OriginalHostHumanInbox inputs;
        HostCommittedControlConsumer controls;
        HostControlTransitionFrame control{};
        const uint8_t mask=uint8_t((1u<<count)-1);
        MissionTicket ticket{103,104,0,1,915,mask},commit{};
        OriginalObjectiveStoryScope scope{};
        scope.session[0]=103;scope.token=104;scope.rosterRevision=18;
        scope.sceneEpoch=915;scope.stage=1;scope.participants=mask;
        uint64_t now=4000,generation=1;
        uint32_t episode=220,humanTick=0,npcTick=0,counter=1;
        int32_t health=900;
        auto clock=[&]{return Clock::time_point{milliseconds(now)};};
        auto readPad=[&](uint8_t i){
            return readers[i].Read(guests[i],ticket,taps[i],true,keys[i],
                uint32_t(600+i),now);
        };
        auto capture=[&]{
            const std::array<OriginalObjectiveValue,1> values{{{id,counter,1}}};
            return CaptureCommittedHostObjectives(host,ticket,scope,values);
        };
        auto install=[&](bool visible){
            const auto selected=capture();
            for(uint8_t i=0;i<count-1;++i){
                GuestSceneDisplayFrame frame{};
                assert(loops[i].RefreshAndPoll(guests[i],ticket,
                    selected?&*selected:nullptr,scope,ids,keys[i],600+i,
                    barriers[i],worlds[i],npcs[i],[&]{return now;},frame));
                assert(models[i].Install(frame));
                const auto model=models[i].ReadInstalled();
                assert(model&&model->visible==visible);
                if(!visible){
                    assert(!model->allyMask&&!model->npcMask&&model->objectives.empty());
                    continue;
                }
                const uint8_t self=i+2;
                assert(model->scope==scope&&model->humanTick==humanTick&&
                    model->npcTick==npcTick&&model->allyMask==uint8_t(mask&~(1u<<(self-1)))&&
                    model->objectives.size()==1&&model->objectives[0].counter==counter);
                for(uint8_t peer=1;peer<=count;++peer){
                    if(peer==self)assert(!model->allies[peer].id);
                    else assert(model->allies[peer]==hostRows[peer]);
                }
                assert(model->npcMask==(health?uint32_t(1)<<9:0u));
                if(health)assert(model->npcs[9].healthCenti==health);
            }
        };
        auto publish=[&](bool humans,bool enemies,bool coherent){
            if(humans)++humanTick;
            if(enemies)++npcTick;
            for(uint8_t i=0;i<count-1;++i){
                const auto& key=keys[i];
                if(humans){
                    std::array<int32_t,28> words{};
                    words[0]=int32_t(key.sceneEpoch);words[1]=int32_t(humanTick);
                    words[2]=key.selfSlot;words[3]=count;
                    size_t at=4;
                    for(uint8_t peer=1;peer<=count;++peer){
                        const auto& p=hostRows[peer];
                        const int32_t row[]={p.id,p.x,p.y,p.z,p.yaw,p.flags};
                        for(auto value:row)words[at++]=value;
                    }
                    assert(worlds[i].IngestScoped(key,words.data(),at,now));
                }
                if(enemies){
                    const int32_t words[]={int32_t(key.sceneEpoch),int32_t(npcTick),
                        health?1:0,9,100,200,300,health,0};
                    assert(npcs[i].IngestScoped(key,words,health?9u:3u,now));
                }
                assert(barriers[i].Observe(key,600+i,worlds[i],npcs[i],now)==coherent);
            }
            install(coherent);
        };
        auto inputRound=[&](uint8_t moving){
            std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
            const int32_t prefix[]={int32_t(episode),int32_t(ticket.mission),
                int32_t(ticket.stage),18,0,int32_t(ticket.nonce),mask,
                103,22,33,44,int32_t(ticket.scene_epoch),int32_t(count-1)};
            size_t at=0;for(auto value:prefix)words[at++]=value;
            for(uint8_t i=0;i<count-1;++i){
                OriginalLocalPadFrame sample{};sample.connected=true;
                if(i+2==moving){sample.lx=int16_t(12000+1000*i);
                    sample.ly=-16000;sample.a=255;sample.rx=1000;}
                taps[i].Capture(sample,now);
                const auto report=readPad(i);assert(report&&report->ageMs==0);
                const auto cmd=QuantizeOriginalGuestPad(true,report->lx,report->ly,
                    report->a,report->rightTrigger);
                const int32_t row[]={i+2,int32_t(++sequence[i]),cmd.moveX,cmd.moveY,
                    1000*(i+2),(cmd.fire?1:0)|(cmd.jump?2:0),
                    report->rx,report->ry,250};
                for(auto value:row)words[at++]=value;
            }
            const auto observed=clock();
            assert(inputs.IngestScoped(words.data(),at,observed,observed,[&]{return observed;})
                ==unsigned(count-1));
            assert(controls.Poll(host,ticket,inputs,generation,clock(),control)&&
                control.available&&control.current.freshMask==uint8_t(mask&~1u));
            // Fixture-only transform: add each accepted axis to its own
            // detached row. This is NOT BLACK movement or physics.
            const auto previous=hostRows;
            for(uint8_t peer=2;peer<=count;++peer){
                const auto& cmd=control.current.remote[peer-2];
                assert(cmd.peer==peer&&cmd.sequence==sequence[peer-2]);
                hostRows[peer].x+=cmd.x;hostRows[peer].y+=cmd.y;
                hostRows[peer].flags=cmd.flags;
                if(peer==moving)assert(cmd.x>0&&cmd.y<0&&cmd.flags==2);
                else assert(!cmd.x&&!cmd.y&&!cmd.flags&&hostRows[peer].x==previous[peer].x&&
                    hostRows[peer].y==previous[peer].y);
            }
            assert(hostRows[1]==previous[1]);
        };
        for(unsigned stage=0;stage<2;++stage){
            if(!stage){
                assert(host.Prepare(ticket,true));
                for(uint8_t i=0;i<count-1;++i)
                    assert(guests[i].AcceptPrepare(ticket,i+2,true));
            }else{
                const MissionTicket next{103,105,0,2,916,mask};
                assert(host.PrepareNext(ticket,next,true,true));
                for(uint8_t i=0;i<count-1;++i)
                    assert(guests[i].AcceptNextPrepare(ticket,next,true));
                install(false);
                assert(controls.Poll(host,ticket,inputs,generation,clock(),control)&&!control.available);
                ticket=next;++scope.token;++scope.sceneEpoch;++scope.stage;
                ++generation;++episode;sequence={};humanTick=npcTick=0;
                counter=1;health=900;
            }
            for(uint8_t i=0;i<count-1;++i){
                auto& key=keys[i];key.originalEpisode=230+i+stage;
                key.sceneEpoch=ticket.scene_epoch;key.rosterRevision=18;
                key.tokenLo=uint32_t(ticket.nonce);key.stage=uint8_t(ticket.stage);
                key.selfSlot=i+2;key.participants=mask;barriers[i].Reset();
            }
            for(uint8_t peer=1;peer<=count;++peer)
                hostRows[peer]={peer,int32_t(1000*stage+100*peer),20*peer,-30*peer,1000*peer,0};
            assert(host.Ready(ticket,1,ticket.scene_epoch,true));
            for(uint8_t i=0;i<count-1;++i){
                assert(guests[i].MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
                assert(host.Ready(ticket,i+2,ticket.scene_epoch,true));
            }
            assert(!capture());install(false);
            assert(host.Commit(commit)&&commit==ticket);
            for(uint8_t i=0;i<count-1;++i){
                assert(guests[i].AcceptCommit(commit,true));assert(!readPad(i));
            }
            for(unsigned tick=1;tick<=3;++tick){now+=20;publish(true,tick==1,tick==3);}
            const auto initial=models[0].ReadInstalled();
            assert(initial&&initial->visible&&initial->objectives[0].counter==1);
            for(uint8_t moving=2;moving<=count;++moving){
                now+=20;inputRound(moving);publish(true,false,true);
            }
            // Connected neutral releases every guest, keeping all detached
            // positions. Host independently updates NPC and objective lanes.
            now+=20;inputRound(0);publish(true,false,true);
            const auto stopped=hostRows;
            now+=10;health=500;publish(false,true,true);
            ++counter;++now;install(true); // objective-only change
            // A later host poll may retain no fresh input. Do not invent
            // movement or a release event; all rows remain stationary.
            now+=76;
            assert(controls.Poll(host,ticket,inputs,generation,clock(),control)&&
                control.available&&!control.current.freshMask);
            health=0;publish(true,true,true);
            assert(hostRows==stopped);
            ++counter;++now;install(true);
            assert(initial->objectives[0].counter==1&&initial->npcMask==(uint32_t(1)<<9));
        }
    }
    std::cout<<"ORIGINAL_COMMITTED_TEAM_ROUND_TRIP_PASS independent guest pad to host rows to every guest model, separate NPC and objective values, neutral and expiry, next stage; detached fixture only\n";
}
} // namespace bo_story
