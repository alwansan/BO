// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Ordinary current-frame lane proofs and independently fresh control values.
#pragma once
#include "host_committed_gameplay_input_observation.hpp"
#include "committed_host_pad_batch.hpp"
#include <cassert>
#include <iostream>

namespace bo_story {
inline void OrdinaryCommittedHostGameplayInputObservation(){
    using namespace blackcoop;
    using Clock=std::chrono::steady_clock;
    using namespace std::chrono;
    unsigned orderCases=0,orderFrames=0,orderReports=0,orderBlocked=0,orderRows=0,orderRepeated=0;
    unsigned sameFrameCycles=0,sameFrameSeeds=0,sameFrameReports=0,
        sameFrameCaptures=0,sameFrameRows=0,sameFrameRetained=0,sameFrameHistoricalRows=0;
    unsigned cadenceCases=0,cadenceSeedRows=0,cadenceReports=0,cadenceReads=0,
        cadenceRows=0,cadenceSkipped=0,cadenceDivergent=0,cadenceRepeated=0;
    unsigned rolloverCases=0,rolloverFrames=0,rolloverReports=0,rolloverBlocked=0,
        rolloverMixed=0,rolloverSkipped=0,rolloverReads=0,rolloverRows=0;
    unsigned deadlineCases=0,deadlineSeeds=0,deadlineReports=0,deadlineBlocked=0,
        deadlineReads=0,deadlineRows=0,deadlineAbsent=0,deadlineBoundaries=0,deadlineRepeated=0;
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
            // Even a positive external scope check cannot authorize a
            // different ready native roster at the same epoch and frame.
            for(uint8_t other:{3,7,15}){
                if(other==mask)continue;
                OriginalHostHumanLanes different;
                auto alternate=scene;alternate.participants=other;
                assert(different.Bind(alternate));
                for(uint8_t id=2;id<=4;++id)if(other&(1u<<(id-1))){
                    auto p=proofs[2];p.peer=id;
                    const uint32_t base=0x100000u+uint32_t(id)*0x40000u;
                    p.resources={base,base+0x1000,base+0x2000,base+0x3000,
                        base+0x4000,base+0x5000,base+0x6000,base+0x7000,
                        base+0x8000,base+0x9000};
                    for(p.frame=1;p.frame<=5;++p.frame){
                        p.phase=static_cast<OriginalHumanPhase>(p.frame);
                        assert(different.Advance(p));
                    }
                }
                assert(different.AllPadsReadyAtFrame(ticket.scene_epoch,5));
                assert(!ObserveCommittedHostGameplayInputs(host,ticket,different,inputs,
                    generation,5,true,true,clock()));
                // The same sparse P2 command fits every roster. Its source
                // mask still has to agree with the selected mission.
                OriginalHostHumanInbox foreign;
                const int32_t packet[]={int32_t(70+stage),0,int32_t(ticket.stage),
                    38,0,int32_t(ticket.nonce),other,181,22,33,44,
                    int32_t(ticket.scene_epoch),1,2,1,200,-200,2000,1,2000,-1000,250};
                const auto at=clock();
                assert(foreign.IngestScoped(packet,std::size(packet),at,at,clock)==1);
                TrustedHumanCommand command{};
                assert(foreign.Fresh(2,command,at));
                assert(!ObserveCommittedHostGameplayInputs(host,ticket,lanes,foreign,
                    generation,5,true,true,at));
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

            // Distinct valid reports arrive while current-frame native lane
            // observations complete in opposite orders. Input freshness is
            // independent of the lane observation order. Replace the first
            // peer's report before the last lane becomes current, and check
            // only the latest detached input at the common read clock.
            struct ExpectedCommand {
                uint32_t sequence=0;
                int32_t x=0,y=0,yaw=0,flags=0,lookX=0,lookY=0;
            };
            std::array<ExpectedCommand,5> expected{};
            auto oneReport=[&](uint8_t id,bool replacement,unsigned round){
                const int32_t sign=round==0?1:-1;
                auto& e=expected[id];
                e.sequence=++seq;
                e.x=replacement?0:sign*100*id;
                e.y=replacement?-sign*80*id:0;
                e.yaw=sign*1000*id;
                e.flags=replacement?2:1;
                e.lookX=replacement?0:sign*500*id;
                e.lookY=replacement?-sign*600*id:0;
                const int32_t words[]={int32_t(70+stage),0,int32_t(ticket.stage),
                    38,0,int32_t(ticket.nonce),mask,181,22,33,44,
                    int32_t(ticket.scene_epoch),1,
                    id,int32_t(e.sequence),e.x,e.y,e.yaw,e.flags,e.lookX,e.lookY,250};
                ++now;const auto t=clock();
                assert(inputs.IngestScoped(words,std::size(words),t,t,[&]{return t;})==1u);
                ++orderReports;
            };
            auto preview=[&]{
                return PreviewCommittedHostPadBatch(host,ticket,lanes,inputs,generation,
                    frame,true,true,clock());
            };
            auto blocked=[&]{
                assert(!read(frame)&&!preview());++orderBlocked;
            };
            ++orderCases;
            for(unsigned round=0;round<2;++round){
                ++frame;blocked();
                const uint8_t firstPeer=round==0?count:2;
                const uint8_t lastPeer=round==0?2:count;
                for(uint8_t ordinal=0;ordinal<count-1;++ordinal){
                    const uint8_t id=round==0?uint8_t(count-ordinal):uint8_t(2+ordinal);
                    oneReport(id,false,round);
                    blocked();
                    if(id!=lastPeer){
                        proofs[id].frame=frame;assert(lanes.Advance(proofs[id]));
                    }
                }
                // Even if the first lane already witnessed this frame,
                // its new report remains eligible at the eventual poll.
                const auto superseded=expected[firstPeer];
                oneReport(firstPeer,true,round);blocked();
                assert(expected[firstPeer].sequence>superseded.sequence);
                proofs[lastPeer].frame=frame;assert(lanes.Advance(proofs[lastPeer]));
                const auto observation=read(frame);
                const auto pads=preview();
                const uint8_t remote=uint8_t(mask&~1u);
                assert(observation&&pads&&observation->ticket==ticket&&pads->ticket==ticket&&
                    observation->originalFrame==frame&&pads->originalFrame==frame&&
                    observation->lifecycleGeneration==generation&&pads->lifecycleGeneration==generation&&
                    observation->commands.freshMask==remote&&pads->reservedPeerMask==remote&&
                    pads->freshPeerMask==remote);
                ++orderFrames;
                for(uint8_t id=2;id<=count;++id){
                    const auto& e=expected[id];
                    const auto& command=observation->commands.remote[id-2];
                    const auto& pad=pads->ports[id-2];
                    assert(command.peer==id&&command.sequence==e.sequence&&
                        command.sceneEpoch==ticket.scene_epoch&&command.x==e.x&&command.y==e.y&&
                        command.yaw==e.yaw&&command.flags==uint32_t(e.flags)&&
                        command.lookX==e.lookX&&command.lookY==e.lookY);
                    assert(pad.connected&&pad.port==id-1&&pad.sequence==e.sequence&&
                        pad.epoch==ticket.scene_epoch&&pad.lx==ExpandOriginalPadAxis(e.x)&&
                        pad.ly==ExpandOriginalPadAxis(e.y)&&pad.rx==e.lookX&&pad.ry==e.lookY&&
                        pad.yawCentiDegrees==e.yaw&&!pad.buttons&&
                        pad.analog[0]==(e.flags&2?255:0)&&pad.analog[7]==(e.flags&1?255:0));
                    for(unsigned i=1;i<7;++i)assert(!pad.analog[i]);
                    ++orderRows;
                }
                for(uint8_t id=count+1;id<=4;++id){
                    assert(!observation->commands.remote[id-2].peer&&!pads->ports[id-2].connected&&
                        !pads->ports[id-2].sequence);
                }
                ++now;
                const auto repeat=read(frame);
                const auto repeatPads=preview();
                assert(repeat&&repeatPads&&repeat->commands.freshMask==remote&&
                    repeatPads->freshPeerMask==remote);
                for(uint8_t id=2;id<=count;++id){
                    const auto& e=expected[id];
                    const auto& row=repeat->commands.remote[id-2];
                    const auto& pad=repeatPads->ports[id-2];
                    assert(row.sequence==e.sequence&&row.x==e.x&&row.y==e.y&&
                        row.yaw==e.yaw&&row.flags==uint32_t(e.flags)&&row.lookX==e.lookX&&row.lookY==e.lookY&&
                        pad.sequence==e.sequence&&pad.lx==pads->ports[id-2].lx&&pad.ly==pads->ports[id-2].ly&&
                        pad.rx==pads->ports[id-2].rx&&pad.ry==pads->ports[id-2].ry&&
                        pad.analog==pads->ports[id-2].analog);
                }
                ++orderRepeated;
            }

            // A fully witnessed original frame is a read gate, not a cache
            // of a guest's input report. Each focus peer changes from active
            // to explicitly neutral to a different active command while
            // the original frame and all native lane proofs stay fixed.
            // Re-seed every peer before each independent cycle: only two
            // additional ingress polls, within the existing three-poll hold.
            struct DetachedSnapshot {
                HostCommittedGameplayInputObservation observation;
                CommittedHostPadBatch pads;
                bo_bridge::HostControlTransitionFrame transition;
                std::array<ExpectedCommand,5> expected;
                uint8_t changed;
                bool replace;
            };
            for(uint8_t focus=2;focus<=count;++focus){
                const uint8_t remote=uint8_t(mask&~1u);
                const uint8_t focusBit=uint8_t(1u<<(focus-1));
                ++frame;
                for(uint8_t id=2;id<=count;++id){
                    proofs[id].frame=frame;assert(lanes.Advance(proofs[id]));
                }
                auto author=[&](uint8_t id,unsigned phase){
                    auto& e=expected[id];e.sequence=++seq;
                    e.x=phase==1?0:(phase==0?90*id:-110*id);
                    e.y=phase==1?0:(phase==0?-70*id:130*id);
                    e.yaw=phase==2?-900*id:900*id;
                    e.flags=phase==0?3:(phase==1?0:1);
                    e.lookX=phase==1?0:(phase==0?450*id:-550*id);
                    e.lookY=phase==1?0:(phase==0?-350*id:650*id);
                };
                auto publish=[&](uint8_t firstPeer,uint8_t lastPeer,unsigned phase){
                    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                    const int32_t prefix[]={int32_t(70+stage),0,int32_t(ticket.stage),
                        38,0,int32_t(ticket.nonce),mask,181,22,33,44,
                        int32_t(ticket.scene_epoch),int32_t(lastPeer-firstPeer+1)};
                    size_t at=0;for(auto x:prefix)words[at++]=x;
                    for(uint8_t id=firstPeer;id<=lastPeer;++id){
                        author(id,phase);const auto& e=expected[id];
                        const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                            e.flags,e.lookX,e.lookY,250};
                        for(auto x:row)words[at++]=x;
                    }
                    ++now;const auto t=clock();
                    assert(inputs.IngestScoped(words.data(),at,t,t,[&]{return t;})==
                        unsigned(lastPeer-firstPeer+1));
                };
                HostCommittedControlConsumer consumer;
                auto verify=[&](const DetachedSnapshot& saved){
                    const auto& observation=saved.observation;
                    const auto& pads=saved.pads;
                    const auto& transition=saved.transition;
                    assert(observation.ticket==ticket&&pads.ticket==ticket&&
                        observation.originalFrame==frame&&pads.originalFrame==frame&&
                        observation.lifecycleGeneration==generation&&pads.lifecycleGeneration==generation);
                    assert(observation.commands.epoch==ticket.scene_epoch&&
                        observation.commands.participants==mask&&observation.commands.freshMask==remote&&
                        pads.reservedPeerMask==remote&&pads.freshPeerMask==remote);
                    assert(transition.available&&transition.lifecycleGeneration==generation&&
                        transition.replaceAll==saved.replace&&transition.changedMask==saved.changed&&
                        !transition.clearedMask&&transition.current.epoch==ticket.scene_epoch&&
                        transition.current.participants==mask&&transition.current.freshMask==remote);
                    for(uint8_t id=2;id<=count;++id){
                        const auto& e=saved.expected[id];
                        const auto exact=[&](const auto& row){
                            assert(row.peer==id&&row.sequence==e.sequence&&
                                row.sceneEpoch==ticket.scene_epoch&&row.x==e.x&&row.y==e.y&&
                                row.yaw==e.yaw&&row.flags==uint32_t(e.flags)&&
                                row.lookX==e.lookX&&row.lookY==e.lookY);
                        };
                        exact(observation.commands.remote[id-2]);exact(transition.current.remote[id-2]);
                        const auto& pad=pads.ports[id-2];
                        assert(pad.connected&&pad.port==id-1&&pad.epoch==ticket.scene_epoch&&
                            pad.sequence==e.sequence&&pad.lx==ExpandOriginalPadAxis(e.x)&&
                            pad.ly==ExpandOriginalPadAxis(e.y)&&pad.rx==e.lookX&&pad.ry==e.lookY&&
                            pad.yawCentiDegrees==e.yaw&&!pad.buttons&&
                            pad.analog[0]==(e.flags&2?255:0)&&pad.analog[7]==(e.flags&1?255:0));
                        for(unsigned i=1;i<7;++i)assert(!pad.analog[i]);
                    }
                    for(uint8_t id=count+1;id<=4;++id){
                        assert(!observation.commands.remote[id-2].peer&&
                            !transition.current.remote[id-2].peer&&
                            !pads.ports[id-2].connected&&!pads.ports[id-2].sequence);
                    }
                };
                auto capture=[&](bool replace,uint8_t changed){
                    const auto observation=read(frame);
                    const auto pads=preview();
                    bo_bridge::HostControlTransitionFrame transition{};
                    assert(observation&&pads&&consumer.Poll(host,ticket,inputs,generation,clock(),transition));
                    const DetachedSnapshot saved{*observation,*pads,transition,expected,changed,replace};
                    verify(saved);++sameFrameCaptures;sameFrameRows+=count-1;
                    return saved;
                };
                publish(2,count,0);sameFrameSeeds+=count-1;
                const auto baseline=capture(true,remote);
                publish(focus,focus,1);++sameFrameReports;
                const auto neutral=capture(false,focusBit);
                assert(neutral.pads.ports[focus-2].connected&&
                    !neutral.pads.ports[focus-2].lx&&!neutral.pads.ports[focus-2].ly&&
                    !neutral.pads.ports[focus-2].rx&&!neutral.pads.ports[focus-2].ry&&
                    !neutral.pads.ports[focus-2].analog[0]&&!neutral.pads.ports[focus-2].analog[7]&&
                    neutral.expected[focus].sequence>baseline.expected[focus].sequence);
                publish(focus,focus,2);++sameFrameReports;
                const auto reversed=capture(false,focusBit);
                assert(reversed.expected[focus].sequence>neutral.expected[focus].sequence&&
                    reversed.pads.ports[focus-2].lx<0&&reversed.pads.ports[focus-2].ly>0&&
                    reversed.pads.ports[focus-2].analog[7]==255);
                ++now;capture(false,0);
                // Retained values are detached historical copies, not
                // live input authority; neither later input nor cache
                // reconciliation may mutate them.
                verify(baseline);verify(neutral);
                sameFrameRetained+=2;sameFrameHistoricalRows+=2*(count-1);
                ++sameFrameCycles;
            }

            // Two independent detached consumers may miss different reports.
            // Their hints describe changes since THEIR last read, not shared
            // events. Every current value still agrees with the same complete
            // native-frame observation and pad preview at the common clock.
            for(uint8_t focus=2;focus<=count;++focus){
                const uint8_t other=focus==count?2:uint8_t(focus+1);
                const uint8_t firstBit=uint8_t(1u<<(focus-1));
                const uint8_t otherBit=uint8_t(1u<<(other-1));
                const uint8_t remote=uint8_t(mask&~1u);
                ++frame;
                for(uint8_t id=2;id<=count;++id){
                    proofs[id].frame=frame;assert(lanes.Advance(proofs[id]));
                }
                auto send=[&](bool all,uint8_t selected,unsigned phase){
                    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                    const int32_t prefix[]={int32_t(70+stage),0,int32_t(ticket.stage),
                        38,0,int32_t(ticket.nonce),mask,181,22,33,44,
                        int32_t(ticket.scene_epoch),all?int32_t(count-1):1};
                    size_t at=0;for(auto value:prefix)words[at++]=value;
                    for(uint8_t id=2;id<=count;++id){
                        if(!all&&id!=selected)continue;
                        auto& e=expected[id];
                        e.sequence=++seq;
                        e.x=phase==1?0:(phase==3?-140*id:100*id);
                        e.y=phase==1?0:(phase==3?120*id:-80*id);
                        e.yaw=phase==3?-700*id:700*id;
                        e.flags=phase==0?1:(phase==1?0:(phase==2?2:3));
                        e.lookX=phase==1?0:(phase==3?-500*id:400*id);
                        e.lookY=phase==1?0:(phase==3?600*id:-300*id);
                        const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                            e.flags,e.lookX,e.lookY,250};
                        for(auto value:row)words[at++]=value;
                    }
                    ++now;const auto t=clock();
                    assert(inputs.IngestScoped(words.data(),at,t,t,[&]{return t;})==
                        (all?unsigned(count-1):1u));
                    if(all)cadenceSeedRows+=count-1;else ++cadenceReports;
                };
                HostCommittedControlConsumer fast,slow;
                auto consume=[&](HostCommittedControlConsumer& consumer,bool replace,uint8_t changes){
                    const auto observation=read(frame);
                    const auto pads=preview();
                    bo_bridge::HostControlTransitionFrame transition{};
                    assert(observation&&pads&&consumer.Poll(host,ticket,inputs,generation,clock(),transition));
                    assert(observation->ticket==ticket&&pads->ticket==ticket&&
                        observation->originalFrame==frame&&pads->originalFrame==frame&&
                        observation->lifecycleGeneration==generation&&pads->lifecycleGeneration==generation&&
                        transition.available&&transition.lifecycleGeneration==generation&&
                        transition.replaceAll==replace&&transition.changedMask==changes&&!transition.clearedMask);
                    assert(observation->commands.epoch==ticket.scene_epoch&&
                        transition.current.epoch==ticket.scene_epoch&&observation->commands.participants==mask&&
                        transition.current.participants==mask&&observation->commands.freshMask==remote&&
                        transition.current.freshMask==remote&&pads->reservedPeerMask==remote&&
                        pads->freshPeerMask==remote);
                    for(uint8_t id=2;id<=count;++id){
                        const auto& e=expected[id];
                        auto exact=[&](const auto& row){
                            assert(row.peer==id&&row.sequence==e.sequence&&row.sceneEpoch==ticket.scene_epoch&&
                                row.x==e.x&&row.y==e.y&&row.yaw==e.yaw&&row.flags==uint32_t(e.flags)&&
                                row.lookX==e.lookX&&row.lookY==e.lookY);
                        };
                        exact(transition.current.remote[id-2]);exact(observation->commands.remote[id-2]);
                        const auto& pad=pads->ports[id-2];
                        assert(pad.connected&&pad.port==id-1&&pad.epoch==ticket.scene_epoch&&pad.sequence==e.sequence&&
                            pad.lx==ExpandOriginalPadAxis(e.x)&&pad.ly==ExpandOriginalPadAxis(e.y)&&
                            pad.rx==e.lookX&&pad.ry==e.lookY&&pad.yawCentiDegrees==e.yaw&&!pad.buttons&&
                            pad.analog[0]==(e.flags&2?255:0)&&pad.analog[7]==(e.flags&1?255:0));
                        for(unsigned i=1;i<7;++i)assert(!pad.analog[i]);
                        ++cadenceRows;
                    }
                    for(uint8_t id=count+1;id<=4;++id)
                        assert(!observation->commands.remote[id-2].peer&&!transition.current.remote[id-2].peer&&
                            !pads->ports[id-2].connected&&!pads->ports[id-2].sequence);
                    ++cadenceReads;
                    return transition.changedMask;
                };
                send(true,focus,0);
                consume(fast,true,remote);consume(slow,true,remote);
                send(false,focus,1);
                consume(fast,false,firstBit);++cadenceSkipped;
                send(false,other,2);
                const auto fastChanges=consume(fast,false,otherBit);
                const auto slowChanges=consume(slow,false,uint8_t(firstBit|otherBit));
                assert((fastChanges!=slowChanges)==(focus!=other));
                if(focus!=other)++cadenceDivergent;
                send(false,focus,3);
                consume(slow,false,firstBit);++cadenceSkipped;
                // Catch up without ingesting a fourth report. The last
                // seed-only peer is still within its unchanged three-poll
                // hold; neither consumer's reads consume ingress polls.
                consume(fast,false,firstBit);
                ++now;consume(fast,false,0);consume(slow,false,0);
                cadenceRepeated+=2;++cadenceCases;
            }

            // A new original frame can supersede an older fully witnessed
            // frame before ALL lanes have caught up. Neither old nor new
            // frame is then a complete common read; detached control data
            // has its own freshness and is not renewed by frame evidence.
            {
                const uint8_t remote=uint8_t(mask&~1u);
                const uint8_t focus=count;
                const uint8_t focusBit=uint8_t(1u<<(focus-1));
                ++frame;
                for(uint8_t id=2;id<=count;++id){
                    proofs[id].frame=frame;assert(lanes.Advance(proofs[id]));
                }
                auto send=[&](bool all){
                    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                    const int32_t prefix[]={int32_t(70+stage),0,int32_t(ticket.stage),
                        38,0,int32_t(ticket.nonce),mask,181,22,33,44,
                        int32_t(ticket.scene_epoch),all?int32_t(count-1):1};
                    size_t at=0;for(auto v:prefix)words[at++]=v;
                    for(uint8_t id=2;id<=count;++id){
                        if(!all&&id!=focus)continue;
                        auto& e=expected[id];e.sequence=++seq;
                        e.x=all?160*id:0;e.y=all?-100*id:0;
                        e.yaw=all?1100*id:-800*id;e.flags=all?3:0;
                        e.lookX=all?600*id:0;e.lookY=all?-700*id:0;
                        const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                            e.flags,e.lookX,e.lookY,250};
                        for(auto v:row)words[at++]=v;
                    }
                    ++now;const auto t=clock();
                    assert(inputs.IngestScoped(words.data(),at,t,t,[&]{return t;})==
                        (all?unsigned(count-1):1u));
                    rolloverReports+=all?unsigned(count-1):1u;
                };
                HostCommittedControlConsumer consumer;
                auto padsAt=[&](uint32_t target){
                    return PreviewCommittedHostPadBatch(host,ticket,lanes,inputs,generation,
                        target,true,true,clock());
                };
                auto unavailable=[&](uint32_t target){
                    assert(!read(target)&&!padsAt(target));++rolloverBlocked;
                };
                auto complete=[&](bool replace,uint8_t changes){
                    const auto observation=read(frame);
                    const auto pads=padsAt(frame);
                    bo_bridge::HostControlTransitionFrame transition{};
                    assert(observation&&pads&&consumer.Poll(host,ticket,inputs,generation,clock(),transition));
                    assert(observation->ticket==ticket&&pads->ticket==ticket&&
                        observation->originalFrame==frame&&pads->originalFrame==frame&&
                        observation->lifecycleGeneration==generation&&pads->lifecycleGeneration==generation&&
                        transition.available&&transition.lifecycleGeneration==generation&&
                        transition.replaceAll==replace&&transition.changedMask==changes&&!transition.clearedMask);
                    assert(observation->commands.epoch==ticket.scene_epoch&&transition.current.epoch==ticket.scene_epoch&&
                        observation->commands.participants==mask&&transition.current.participants==mask&&
                        observation->commands.freshMask==remote&&transition.current.freshMask==remote&&
                        pads->reservedPeerMask==remote&&pads->freshPeerMask==remote);
                    for(uint8_t id=2;id<=count;++id){
                        const auto& e=expected[id];
                        auto exact=[&](const auto& row){
                            assert(row.peer==id&&row.sequence==e.sequence&&row.sceneEpoch==ticket.scene_epoch&&
                                row.x==e.x&&row.y==e.y&&row.yaw==e.yaw&&row.flags==uint32_t(e.flags)&&
                                row.lookX==e.lookX&&row.lookY==e.lookY);
                        };
                        exact(observation->commands.remote[id-2]);exact(transition.current.remote[id-2]);
                        const auto& pad=pads->ports[id-2];
                        assert(pad.connected&&pad.port==id-1&&pad.epoch==ticket.scene_epoch&&
                            pad.sequence==e.sequence&&pad.lx==ExpandOriginalPadAxis(e.x)&&pad.ly==ExpandOriginalPadAxis(e.y)&&
                            pad.rx==e.lookX&&pad.ry==e.lookY&&pad.yawCentiDegrees==e.yaw&&!pad.buttons&&
                            pad.analog[0]==(e.flags&2?255:0)&&pad.analog[7]==(e.flags&1?255:0));
                        for(unsigned i=1;i<7;++i)assert(!pad.analog[i]);
                        ++rolloverRows;
                    }
                    for(uint8_t id=count+1;id<=4;++id)
                        assert(!observation->commands.remote[id-2].peer&&!transition.current.remote[id-2].peer&&
                            !pads->ports[id-2].connected&&!pads->ports[id-2].sequence);
                    ++rolloverReads;
                };
                send(true);complete(true,remote);++rolloverFrames;
                for(unsigned round=0;round<2;++round){
                    const uint32_t prior=frame;
                    const uint32_t next=prior+1+round;
                    ++now;
                    assert(read(prior)&&padsAt(prior));
                    unavailable(next);
                    // Second transition skips a frame. A valid neutral
                    // report arrives before any new proof is available.
                    if(round)send(false);
                    for(uint8_t ordinal=0;ordinal<count-1;++ordinal){
                        const uint8_t id=round?uint8_t(count-ordinal):uint8_t(2+ordinal);
                        proofs[id].frame=next;assert(lanes.Advance(proofs[id]));
                        unavailable(prior);
                        if(ordinal+1<count-1){
                            unavailable(next);++rolloverMixed;
                        }
                    }
                    frame=next;complete(false,round?focusBit:0);++rolloverFrames;
                    if(round){unavailable(prior+1);++rolloverSkipped;}
                    ++now;complete(false,0);
                }
                ++rolloverCases;
            }

            // A valid report may expire while the next original frame is
            // still incomplete. Completing the final lane must not refresh
            // the independent receive deadline or synthesize a neutral pad.
            for(uint8_t focus=2;focus<=count;++focus){
                const uint8_t remote=uint8_t(mask&~1u);
                const uint8_t focusBit=uint8_t(1u<<(focus-1));
                const uint8_t retained=uint8_t(remote&~focusBit);
                ++frame;
                for(uint8_t id=2;id<=count;++id){
                    proofs[id].frame=frame;assert(lanes.Advance(proofs[id]));
                }
                auto send=[&](bool all){
                    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
                    const int32_t prefix[]={int32_t(70+stage),0,int32_t(ticket.stage),
                        38,0,int32_t(ticket.nonce),mask,181,22,33,44,
                        int32_t(ticket.scene_epoch),all?int32_t(count-1):1};
                    size_t at=0;for(auto value:prefix)words[at++]=value;
                    for(uint8_t id=2;id<=count;++id){
                        if(!all&&id!=focus)continue;
                        auto& e=expected[id];e.sequence=++seq;
                        e.x=all?125*id:0;e.y=all?-150*id:0;
                        e.yaw=all?1200*id:-900*id;e.flags=all?3:0;
                        e.lookX=all?850*id:0;e.lookY=all?-450*id:0;
                        const int32_t row[]={id,int32_t(e.sequence),e.x,e.y,e.yaw,
                            e.flags,e.lookX,e.lookY,all&&id==focus?15:250};
                        for(auto value:row)words[at++]=value;
                    }
                    ++now;const auto t=clock();
                    assert(inputs.IngestScoped(words.data(),at,t,t,[&]{return t;})==
                        (all?unsigned(count-1):1u));
                    if(all)deadlineSeeds+=count-1;else ++deadlineReports;
                };
                HostCommittedControlConsumer a,b;
                auto padsAt=[&](uint32_t target){
                    return PreviewCommittedHostPadBatch(host,ticket,lanes,inputs,generation,
                        target,true,true,clock());
                };
                auto verify=[&](HostCommittedControlConsumer& consumer,bool replace,
                        uint8_t fresh,uint8_t changed,uint8_t cleared){
                    const auto observation=read(frame);
                    const auto pads=padsAt(frame);
                    bo_bridge::HostControlTransitionFrame t{};
                    assert(observation&&pads&&consumer.Poll(host,ticket,inputs,generation,clock(),t));
                    assert(observation->ticket==ticket&&pads->ticket==ticket&&
                        observation->originalFrame==frame&&pads->originalFrame==frame&&
                        observation->lifecycleGeneration==generation&&pads->lifecycleGeneration==generation&&
                        t.available&&t.lifecycleGeneration==generation&&t.replaceAll==replace&&
                        t.changedMask==changed&&t.clearedMask==cleared);
                    assert(observation->commands.epoch==ticket.scene_epoch&&t.current.epoch==ticket.scene_epoch&&
                        observation->commands.participants==mask&&t.current.participants==mask&&
                        observation->commands.freshMask==fresh&&t.current.freshMask==fresh&&
                        pads->reservedPeerMask==remote&&pads->freshPeerMask==fresh);
                    for(uint8_t id=2;id<=4;++id){
                        const auto& row=observation->commands.remote[id-2];
                        const auto& cached=t.current.remote[id-2];
                        const auto& pad=pads->ports[id-2];
                        auto exact=[&](const auto& v){
                            const auto& e=expected[id];
                            assert(v.peer==id&&v.sequence==e.sequence&&v.sceneEpoch==ticket.scene_epoch&&
                                v.x==e.x&&v.y==e.y&&v.yaw==e.yaw&&v.flags==uint32_t(e.flags)&&
                                v.lookX==e.lookX&&v.lookY==e.lookY);
                        };
                        if(fresh&(1u<<(id-1))){
                            const auto& e=expected[id];exact(row);exact(cached);
                            assert(pad.connected&&pad.port==id-1&&pad.epoch==ticket.scene_epoch&&
                                pad.sequence==e.sequence&&pad.lx==ExpandOriginalPadAxis(e.x)&&
                                pad.ly==ExpandOriginalPadAxis(e.y)&&pad.rx==e.lookX&&pad.ry==e.lookY&&
                                pad.yawCentiDegrees==e.yaw&&!pad.buttons&&
                                pad.analog[0]==(e.flags&2?255:0)&&pad.analog[7]==(e.flags&1?255:0));
                            for(unsigned i=1;i<7;++i)assert(!pad.analog[i]);
                            ++deadlineRows;
                        }else{
                            auto empty=[](const auto& v){
                                assert(!v.peer&&!v.sequence&&!v.sceneEpoch&&!v.x&&!v.y&&!v.yaw&&
                                    !v.flags&&!v.lookX&&!v.lookY);
                            };
                            empty(row);empty(cached);
                            assert(!pad.connected&&!pad.port&&!pad.epoch&&!pad.sequence&&!pad.lx&&!pad.ly&&
                                !pad.rx&&!pad.ry&&!pad.yawCentiDegrees&&!pad.buttons);
                            for(auto value:pad.analog)assert(!value);
                            if(id<=count)++deadlineAbsent;
                        }
                    }
                    ++deadlineReads;
                };
                send(true);verify(a,true,remote,remote,0);verify(b,true,remote,remote,0);
                const uint32_t next=frame+1;
                now+=15;
                for(uint8_t id=2;id<=count;++id)if(id!=focus){
                    proofs[id].frame=next;assert(lanes.Advance(proofs[id]));
                }
                TrustedHumanCommand atBoundary{};
                assert(inputs.Fresh(focus,atBoundary,clock())&&
                    atBoundary.sequence==expected[focus].sequence);
                assert(!read(next)&&!padsAt(next));++deadlineBlocked;++deadlineBoundaries;
                ++now;
                assert(!inputs.Fresh(focus,atBoundary,clock()));
                assert(!read(next)&&!padsAt(next));++deadlineBlocked;++deadlineBoundaries;
                proofs[focus].frame=next;assert(lanes.Advance(proofs[focus]));frame=next;
                // A observes absence; B has not yet observed this frame.
                verify(a,false,retained,0,focusBit);
                const auto expiredSequence=expected[focus].sequence;
                send(false);assert(expected[focus].sequence>expiredSequence);
                verify(a,false,remote,focusBit,0);verify(b,false,remote,focusBit,0);
                ++now;verify(a,false,remote,0,0);verify(b,false,remote,0,0);
                deadlineRepeated+=2;++deadlineCases;
            }
        }
    }
    std::cout<<"ORIGINAL_COMMITTED_HOST_GAMEPLAY_INPUT_OBSERVATION_PASS current original frame for all independent lanes, per-peer commands, expiry and neutral, next stage; synthetic proofs only, no dispatch\n";
    assert(orderCases==6&&orderFrames==12&&orderReports==36&&orderBlocked==48&&orderRows==24&&orderRepeated==12);
    std::cout<<"ORIGINAL_COMMITTED_HOST_STAGGERED_LANE_INPUT_SELECTION_PASS cases="<<orderCases
        <<" frames="<<orderFrames<<" reports="<<orderReports<<" blocked="<<orderBlocked
        <<" rows="<<orderRows<<" repeated="<<orderRepeated<<" fixture only\n";
    assert(sameFrameCycles==12&&sameFrameSeeds==28&&sameFrameReports==24&&
        sameFrameCaptures==48&&sameFrameRows==112&&sameFrameRetained==24&&sameFrameHistoricalRows==56);
    std::cout<<"ORIGINAL_COMMITTED_HOST_SAME_FRAME_CONTROL_REFRESH_PASS cycles="<<sameFrameCycles
        <<" seedRows="<<sameFrameSeeds<<" reports="<<sameFrameReports<<" captures="<<sameFrameCaptures
        <<" rows="<<sameFrameRows<<" retained="<<sameFrameRetained
        <<" historicalRows="<<sameFrameHistoricalRows<<" fixture only\n";
    assert(cadenceCases==12&&cadenceSeedRows==28&&cadenceReports==36&&
        cadenceReads==108&&cadenceRows==252&&cadenceSkipped==24&&cadenceDivergent==10&&cadenceRepeated==24);
    std::cout<<"ORIGINAL_COMMITTED_HOST_INDEPENDENT_CONTROL_CADENCE_PASS cases="<<cadenceCases
        <<" seedRows="<<cadenceSeedRows<<" reports="<<cadenceReports<<" reads="<<cadenceReads
        <<" rows="<<cadenceRows<<" skipped="<<cadenceSkipped<<" divergent="<<cadenceDivergent
        <<" repeated="<<cadenceRepeated<<" fixture only\n";
    assert(rolloverCases==6&&rolloverFrames==18&&rolloverReports==18&&
        rolloverBlocked==54&&rolloverMixed==12&&rolloverSkipped==6&&rolloverReads==30&&rolloverRows==60);
    std::cout<<"ORIGINAL_COMMITTED_HOST_FRAME_ROLLOVER_CONTINUITY_PASS cases="<<rolloverCases
        <<" frames="<<rolloverFrames<<" reports="<<rolloverReports<<" blocked="<<rolloverBlocked
        <<" mixed="<<rolloverMixed<<" skipped="<<rolloverSkipped<<" reads="<<rolloverReads
        <<" rows="<<rolloverRows<<" fixture only\n";
    assert(deadlineCases==12&&deadlineSeeds==28&&deadlineReports==12&&deadlineBlocked==24&&
        deadlineReads==84&&deadlineRows==184&&deadlineAbsent==12&&deadlineBoundaries==24&&deadlineRepeated==24);
    std::cout<<"ORIGINAL_COMMITTED_HOST_INCOMPLETE_FRAME_INPUT_DEADLINE_PASS cases="<<deadlineCases
        <<" seeds="<<deadlineSeeds<<" reports="<<deadlineReports<<" blocked="<<deadlineBlocked
        <<" reads="<<deadlineReads<<" rows="<<deadlineRows<<" absent="<<deadlineAbsent
        <<" boundaries="<<deadlineBoundaries<<" repeated="<<deadlineRepeated<<" fixture only\n";
}
} // namespace bo_story
