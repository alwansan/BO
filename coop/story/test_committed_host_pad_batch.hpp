// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Positive scoped source with independently expiring pad values, no live IO.
#pragma once
#include "committed_host_pad_batch.hpp"
#include <cassert>
#include <iostream>

namespace bo_story {
inline void OrdinaryCommittedHostPadBatch(){
    using namespace blackcoop;
    using Clock=std::chrono::steady_clock;
    using namespace std::chrono;
    for(uint8_t count=2;count<=4;++count){
        const uint8_t mask=uint8_t((1u<<count)-1),remote=uint8_t(mask&~1u);
        HostMissionBarrier host;
        MissionTicket ticket{191,1200,0,1,1210,mask},commit{};
        OriginalHostHumanLanes lanes;
        OriginalHostHumanInbox inbox;
        std::array<OriginalHumanProof,5> proofs{};
        const OriginalHumanHostScene scene{61,ticket.scene_epoch,
            0x300000,0x300030,0x3a0000,0x400000,0x500000,mask};
        assert(host.Prepare(ticket,true)&&lanes.Bind(scene));
        for(uint8_t id=1;id<=count;++id)assert(host.Ready(ticket,id,ticket.scene_epoch,true));
        assert(host.Commit(commit)&&commit==ticket);
        for(uint8_t id=2;id<=count;++id){
            auto& proof=proofs[id];proof.peer=id;
            const uint32_t start=0x100000u+uint32_t(id)*0x40000u;
            proof.resources={start,start+0x1000,start+0x2000,start+0x3000,
                start+0x4000,start+0x5000,start+0x6000,start+0x7000,
                start+0x8000,start+0x9000};
            proof.nativeOwned=proof.setupDone=proof.proxyOwned=proof.aiBound=true;
            proof.animationOwned=proof.audioOwned=proof.weaponOwned=proof.bodyVisible=true;
            proof.engineTeardownProven=proof.hostWorldAuthoritative=true;
            for(unsigned phase=1;phase<=5;++phase){
                proof.phase=static_cast<OriginalHumanPhase>(phase);proof.frame=phase;
                assert(lanes.Advance(proof));
            }
        }
        uint32_t frame=5;
        uint64_t now=20000;
        auto clock=[&]{return Clock::time_point{milliseconds(now)};};
        auto ingest=[&](bool neutral){
            std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
            const int32_t prefix[]={81,0,1,40,0,1200,mask,191,22,33,44,
                int32_t(ticket.scene_epoch),neutral?1:int32_t(count-1)};
            size_t at=0;for(auto x:prefix)words[at++]=x;
            for(uint8_t id=2;id<=count;++id){
                if(neutral&&id!=2)break;
                // Distinct original stick samples, exact dead-zone and
                // endpoints included, encoded using the existing encoder.
                const int32_t lx=id==2?4097:id==3?32767:-16384;
                const int32_t ly=id==2?-4097:id==3?-32768:8192;
                const auto cmd=QuantizeOriginalGuestPad(true,neutral?0:lx,neutral?0:ly,
                    !neutral&&id==2?255:0,!neutral&&id!=2?255:0);
                const int32_t row[]={id,neutral?2:1,cmd.moveX,cmd.moveY,
                    neutral?0:1000*id,(cmd.fire?1:0)|(cmd.jump?2:0),
                    neutral?0:100*id,neutral?0:-100*id,
                    neutral?250:id==2?20:250};
                for(auto x:row)words[at++]=x;
            }
            const auto observed=clock();
            assert(inbox.IngestScoped(words.data(),at,observed,observed,[&]{return observed;})
                ==unsigned(neutral?1:count-1));
        };
        auto read=[&]{
            return PreviewCommittedHostPadBatch(host,ticket,lanes,inbox,1,frame,true,true,clock());
        };
        auto advance=[&]{
            ++frame;
            assert(!read());
            for(uint8_t id=2;id<=count;++id){
                proofs[id].frame=frame;assert(lanes.Advance(proofs[id]));
            }
        };
        auto empty=[](const OriginalHostRemotePadValue& v){
            assert(!v.connected&&!v.port&&!v.buttons&&!v.lx&&!v.ly&&!v.rx&&!v.ry&&
                !v.yawCentiDegrees&&!v.epoch&&!v.sequence);
            for(auto analog:v.analog)assert(!analog);
        };
        ingest(false);
        const auto initial=read();
        assert(initial&&initial->ticket==ticket&&initial->originalFrame==frame&&
            initial->reservedPeerMask==remote&&initial->freshPeerMask==remote);
        for(uint8_t id=2;id<=4;++id){
            const auto& pad=initial->ports[id-2];
            if(id>count){empty(pad);continue;}
            const int32_t lx=id==2?4097:id==3?32767:-16384;
            const int32_t ly=id==2?-4097:id==3?-32768:8192;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==1&&!pad.buttons&&
                pad.epoch==ticket.scene_epoch&&pad.yawCentiDegrees==1000*id&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==100*id&&pad.ry==-100*id&&
                pad.analog[0]==(id==2?255:0)&&pad.analog[7]==(id==2?0:255));
            for(unsigned i=1;i<7;++i)assert(!pad.analog[i]);
        }
        now+=20;advance();
        const auto boundary=read();assert(boundary&&boundary->freshPeerMask==remote);
        ++now;advance();
        const auto expired=read();
        assert(expired&&expired->reservedPeerMask==remote&&
            expired->freshPeerMask==uint8_t(remote&~2u));
        empty(expired->ports[0]);
        for(uint8_t id=3;id<=count;++id)
            assert(expired->ports[id-2].connected&&expired->ports[id-2].analog[7]==255&&
                expired->ports[id-2].sequence==1);
        // New connected-neutral report belongs to P2 alone; peers 3/4
        // retain their independently current inputs without replay.
        ingest(true);advance();
        const auto neutral=read();
        assert(neutral&&neutral->freshPeerMask==remote);
        const auto& pad=neutral->ports[0];
        assert(pad.connected&&pad.port==1&&pad.sequence==2&&!pad.lx&&!pad.ly&&
            !pad.rx&&!pad.ry&&!pad.analog[0]&&!pad.analog[7]);
        for(uint8_t id=3;id<=count;++id)
            assert(neutral->ports[id-2].sequence==1&&neutral->ports[id-2].analog[7]==255);
        now+=55;advance(); // original 75 ms local hold expired only for old rows
        const auto later=read();
        assert(later&&later->reservedPeerMask==remote&&later->freshPeerMask==2&&
            later->ports[0].connected&&later->ports[0].sequence==2);
        for(uint8_t id=3;id<=4;++id)empty(later->ports[id-2]);
        assert(initial->ports[0].sequence==1&&initial->ports[0].analog[0]==255);
    }
    std::cout<<"ORIGINAL_COMMITTED_HOST_PAD_BATCH_PASS one clock, compact ports, independent short and local expiry, connected neutral distinct from missing, absolute yaw metadata; detached only\n";
}
} // namespace bo_story
