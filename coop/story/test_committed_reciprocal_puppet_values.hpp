// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Reciprocal staged host/guest body values, not renderer or original gameplay.
#pragma once
#include "host_committed_puppet_values.hpp"
#include "guest_committed_puppet_values.hpp"
#include <array>
#include <cassert>
#include <iostream>

namespace bo_story {
inline void OrdinaryCommittedReciprocalPuppetValues(){
    using namespace blackcoop;
    using namespace bo_bridge;
    struct View {
        OriginalBotPuppetPlanner planner;
        OriginalPuppetCanonicalPoseGate gate;
        std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
        OriginalBotLookPlan plan{};
        GuestMissionBarrier guest;
        OriginalGuestHostWorldInbox world;
        OriginalGuestHostNpcInbox npcs;
        OriginalGuestCanonicalSourceBarrier barrier;
        OriginalGuestLaunchMatchKey key{};
    };
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1);
        HostMissionBarrier host;
        MissionTicket ticket{145,900,0,1,960,mask},committed{};
        constexpr uint32_t revision=22;
        std::array<View,4> views{};
        const std::array<uint64_t,5> generations{0,12,24,36,48};
        OriginalAllOtherHumansSource hostSource;
        CanonicalHumanFrame canonical{};
        canonical.sceneEpoch=ticket.scene_epoch;canonical.rosterMask=mask;
        for(uint8_t id=1;id<=count;++id){
            auto& v=views[id-1];
            // Each local view has its own synthetic appearance resources.
            v.pool[5]={uint32_t(100+id),200,300,400,500};
            for(uint8_t i=0;i<3;++i)
                v.pool[31-i]={0,0,uint32_t(100+i),uint32_t(200+i),uint32_t(300+i)};
            canonical.humans[id]={id,1000*id,200*id,-300*id,1000*id,0};
            if(id==1)continue;
            v.key.originalEpisode=600+id;v.key.sceneEpoch=ticket.scene_epoch;
            v.key.rosterRevision=revision;v.key.tokenLo=uint32_t(ticket.nonce);
            v.key.stage=uint8_t(ticket.stage);v.key.selfSlot=id;v.key.participants=mask;
            assert(v.guest.AcceptPrepare(ticket,id,true));
        }
        assert(host.Prepare(ticket,true));
        for(uint8_t id=1;id<=count;++id){
            auto& v=views[id-1];
            if(id!=1)assert(v.guest.MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
            assert(host.Ready(ticket,id,ticket.scene_epoch,true));
        }
        assert(host.Commit(committed)&&committed==ticket);
        for(uint8_t id=1;id<=count;++id){
            auto& v=views[id-1];
            if(id!=1)assert(v.guest.AcceptCommit(committed,true));
            assert(v.planner.Bind(ticket.scene_epoch,id,mask,true,true)&&
                v.planner.Plan(v.pool,generations,v.plan));
            assert(v.gate.Arm(ticket.scene_epoch,ticket.nonce,id,mask,true,true));
        }
        uint64_t now=9000;
        auto publish=[&]{
            ++canonical.tick;canonical.receiptMs=now;
            std::array<int32_t,23> hostWords{};
            hostWords[0]=int32_t(ticket.scene_epoch);hostWords[1]=revision;
            hostWords[2]=int32_t(canonical.tick);hostWords[3]=1;hostWords[4]=count-1;
            size_t at=5;
            for(uint8_t peer=2;peer<=count;++peer){
                const auto& p=canonical.humans[peer];
                const int32_t row[]={p.id,p.xCm,p.yCm,p.zCm,p.yawCentiDeg,p.flags};
                for(auto x:row)hostWords[at++]=x;
            }
            assert(hostSource.IngestAfterRead(hostWords.data(),at,now,now));
            for(uint8_t id=2;id<=count;++id){
                auto& v=views[id-1];
                std::array<int32_t,28> words{};
                words[0]=int32_t(ticket.scene_epoch);words[1]=int32_t(canonical.tick);
                words[2]=id;words[3]=count;at=4;
                for(uint8_t peer=1;peer<=count;++peer){
                    const auto& p=canonical.humans[peer];
                    const int32_t row[]={p.id,p.xCm,p.yCm,p.zCm,p.yawCentiDeg,p.flags};
                    for(auto x:row)words[at++]=x;
                }
                assert(v.world.IngestScoped(v.key,words.data(),at,now));
                if(canonical.tick==1){
                    const int32_t npc[]={int32_t(ticket.scene_epoch),1,0};
                    assert(v.npcs.IngestScoped(v.key,npc,3,now));
                }
                assert(v.barrier.Observe(v.key,800+id,v.world,v.npcs,now)==(canonical.tick>=3));
            }
        };
        auto accept=[&](bool first){
            for(uint8_t id=1;id<=count;++id){
                auto& v=views[id-1];canonical.self=id;
                PuppetPoseBatch accepted{};
                if(first)assert(v.gate.Accept(v.plan,v.pool,generations,canonical,now,accepted));
                else assert(v.gate.AcceptContinuing(v.pool,generations,canonical,now,accepted));
            }
        };
        auto read=[&](uint8_t id){
            auto& v=views[id-1];
            if(id==1)return ReadCommittedHostPuppetValues(host,ticket,revision,hostSource,
                v.gate,v.pool,generations,true,true,true,now);
            return ReadCommittedGuestPuppetValues(v.guest,ticket,v.key,800+id,
                v.barrier,v.world,v.npcs,v.gate,v.pool,generations,true,true,now);
        };
        auto check=[&]{
            std::array<PuppetPoseBatch,4> output{};
            for(uint8_t id=1;id<=count;++id){
                const auto result=read(id);
                assert(result&&result->count==count-1&&result->sourceTick==canonical.tick&&
                    result->receiptMs==canonical.receiptMs&&result->self==id);
                uint8_t seen=0;
                for(uint8_t i=0;i<result->count;++i){
                    const auto& row=result->humans[i];
                    const auto& pose=canonical.humans[row.id];
                    assert(row.id!=id&&row.xCm==pose.xCm&&row.yCm==pose.yCm&&
                        row.zCm==pose.zCm&&row.yawCentiDeg==pose.yawCentiDeg&&row.flags==pose.flags);
                    assert(row.opaqueModel==uint32_t(100+id)&&row.humanGeneration==generations[row.id]);
                    seen|=uint8_t(1u<<(row.id-1));
                }
                assert(seen==uint8_t(mask&~(1u<<(id-1))));
                output[id-1]=*result;
            }
            return output;
        };
        for(unsigned i=0;i<3;++i){now+=10;publish();}
        accept(true);
        const auto baseline=check();
        // Each remote peer moves on its own axis; host first-person moves
        // independently too. Ordinary canonical publication can precede
        // the local pinned acceptance, so no view returns the earlier pose.
        for(uint8_t moving=1;moving<=count;++moving){
            now+=10;
            canonical.humans[moving].xCm+=int32_t(moving)*15;
            canonical.humans[moving].flags=moving%4;
            publish();
            for(uint8_t id=1;id<=count;++id)assert(!read(id));
            accept(false);
            check();
        }
        assert(baseline[0].humans[0].xCm==2000);
        // An independently observed host source withdrawal hides the host
        // body lane even while the accepted gate's values still exist.
        const int32_t unavailable[5]={};
        assert(hostSource.IngestAfterRead(unavailable,5,now,now));
        assert(!read(1));
        // Ordinary departure then retires the committed host ticket.
        assert(host.RemovePeer(count)&&!read(1));
    }
    std::cout<<"ORIGINAL_COMMITTED_RECIPROCAL_PUPPET_VALUES_PASS host and every guest use separate local appearance values, independently moving peers, current ticks and source withdrawal; detached only\n";
}
} // namespace bo_story
