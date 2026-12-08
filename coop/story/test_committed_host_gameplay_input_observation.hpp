// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Ordinary current-frame lane proofs and independently fresh control values.
#pragma once
#include "host_committed_gameplay_input_observation.hpp"
#include <cassert>
#include <iostream>

namespace bo_story {
inline void OrdinaryCommittedHostGameplayInputObservation(){
    using namespace blackcoop;
    using Clock=std::chrono::steady_clock;
    using namespace std::chrono;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{181,1100,0,1,1110,mask},commit{};
        OriginalHostHumanLanes lanes;
        OriginalHostHumanInbox inputs;
        std::array<OriginalHumanProof,5> proofs{};
        uint64_t now=18000,generation=1;
        auto clock=[&]{return Clock::time_point{milliseconds(now)};};
        for(unsigned stage=0;stage<2;++stage){
            if(!stage)assert(host.Prepare(ticket,true));
            else{
                const MissionTicket next{181,1101,0,2,1111,mask};
                assert(host.PrepareNext(ticket,next,true,true));
                // Fixture explicitly attests observed old scene teardown.
                assert(lanes.ReleaseAfterEngineTeardown(true));
                ticket=next;++generation;
            }
            const OriginalHumanHostScene scene{55+stage,ticket.scene_epoch,
                0x300000,0x300030,0x3a0000,0x400000,0x500000,mask};
            assert(lanes.Bind(scene));
            uint32_t seq=0;
            auto ingest=[&](uint8_t moving,int32_t budget){
                std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                const int32_t prefix[]={int32_t(70+stage),0,int32_t(ticket.stage),
                    38,0,int32_t(ticket.nonce),mask,181,22,33,44,
                    int32_t(ticket.scene_epoch),int32_t(count-1)};
                size_t at=0;
                for(auto x:prefix)words[at++]=x;
                ++seq;
                for(uint8_t id=2;id<=count;++id){
                    const bool active=id==moving;
                    const int32_t row[]={id,int32_t(seq),active?100*id:0,
                        active?-100*id:0,1000*id,active?1:0,
                        active?2000:0,active?-1000:0,budget};
                    for(auto x:row)words[at++]=x;
                }
                const auto observed=clock();
                assert(inputs.IngestScoped(words.data(),at,observed,observed,
                    [&]{return observed;})==unsigned(count-1));
            };
            auto read=[&](uint32_t frame){
                return ObserveCommittedHostGameplayInputs(host,ticket,lanes,inputs,
                    generation,frame,true,true,clock());
            };
            // Valid native control values alone cannot supply lane evidence.
            ingest(2,250);assert(!read(1));
            for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
            assert(host.Commit(commit)&&commit==ticket);
            for(uint8_t id=2;id<=count;++id){
                auto& proof=proofs[id];proof={};
                proof.peer=id;proof.phase=OriginalHumanPhase::ConstructorOwned;proof.frame=1;
                const uint32_t start=0x100000u+uint32_t(id)*0x40000u;
                proof.resources={start,start+0x1000,start+0x2000,start+0x3000,
                    start+0x4000,start+0x5000,start+0x6000,start+0x7000,
                    start+0x8000,start+0x9000};
                proof.nativeOwned=proof.setupDone=proof.proxyOwned=proof.aiBound=true;
                proof.animationOwned=proof.audioOwned=proof.weaponOwned=proof.bodyVisible=true;
                proof.engineTeardownProven=proof.hostWorldAuthoritative=true;
                assert(lanes.Advance(proof));
                for(unsigned phase=2;phase<=5;++phase){
                    proof.phase=static_cast<OriginalHumanPhase>(phase);++proof.frame;
                    assert(lanes.Advance(proof));
                    if(id!=count||phase!=5)assert(!read(5));
                }
            }
            auto first=read(5);
            assert(first&&first->ticket==ticket&&first->originalFrame==5&&
                first->lifecycleGeneration==generation&&first->commands.freshMask==uint8_t(mask&~1u));
            uint32_t frame=5;
            for(uint8_t moving=2;moving<=count;++moving){
                now+=10;ingest(moving,moving==count?20:250);++frame;
                assert(!read(frame)); // next input is not proof of a new original frame
                for(uint8_t id=2;id<=count;++id){
                    proofs[id].frame=frame;assert(lanes.Advance(proofs[id]));
                    if(id!=count)assert(!read(frame));
                }
                const auto current=read(frame);
                assert(current&&current->originalFrame==frame&&
                    current->commands.freshMask==uint8_t(mask&~1u));
                for(uint8_t id=2;id<=count;++id){
                    const auto& row=current->commands.remote[id-2];
                    assert(row.peer==id&&row.sequence==seq&&row.sceneEpoch==ticket.scene_epoch);
                    assert(row.x==(id==moving?100*id:0)&&row.y==(id==moving?-100*id:0));
                    assert(row.flags==(id==moving?1:0)&&row.lookX==(id==moving?2000:0));
                }
            }
            // All lanes still observed on the next original frame; the
            // independent short input budget expires, not the lane proof.
            now+=21;++frame;
            for(uint8_t id=2;id<=count;++id){
                proofs[id].frame=frame;assert(lanes.Advance(proofs[id]));
            }
            const auto idle=read(frame);assert(idle&&!idle->commands.freshMask);
            for(const auto& row:idle->commands.remote)assert(!row.peer&&!row.sequence);
            now+=10;ingest(0,250);++frame;
            for(uint8_t id=2;id<=count;++id){
                proofs[id].frame=frame;assert(lanes.Advance(proofs[id]));
            }
            const auto neutral=read(frame);
            assert(neutral&&neutral->commands.freshMask==uint8_t(mask&~1u));
            for(uint8_t id=2;id<=count;++id)
                assert(neutral->commands.remote[id-2].peer==id&&!neutral->commands.remote[id-2].flags);
            assert(first->commands.remote[0].x==200);
        }
    }
    std::cout<<"ORIGINAL_COMMITTED_HOST_GAMEPLAY_INPUT_OBSERVATION_PASS current original frame for all independent lanes, per-peer commands, expiry and neutral, next stage; synthetic proofs only, no dispatch\n";
}
} // namespace bo_story
