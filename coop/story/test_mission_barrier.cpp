#include "mission_barrier.hpp"
#include "host_committed_control.hpp"
#include "guest_committed_pad.hpp"
#include "host_committed_objective.hpp"
#include "guest_team_progress_view.hpp"
#include "guest_team_battle_view.hpp"
#include "guest_team_scene_view.hpp"
#include "guest_committed_display_loop.hpp"
#include "guest_scene_display_model.hpp"
#include "test_committed_team_roundtrip.hpp"
#include "test_committed_guest_puppet_values.hpp"
#include "test_committed_reciprocal_puppet_values.hpp"
#include "test_committed_guest_presentation.hpp"
#include "test_committed_body_display_transitions.hpp"
#include "test_committed_host_gameplay_input_observation.hpp"
#include "test_committed_host_pad_batch.hpp"
#include "test_committed_host_scheduled_pad_rounds.hpp"
#include "test_canonical_same_tick_object_fifo.hpp"
#include "test_committed_display_while_object_waits.hpp"
#include "test_canonical_repeated_object_identity.hpp"
#include "test_canonical_distinct_prop_receipts.hpp"
#include "test_canonical_part_receipt_during_npc_wait.hpp"
#include "test_canonical_part_receipt_behind_object.hpp"
#include "test_canonical_part_receipt_age_continuity.hpp"
#include "test_canonical_part_receipt_between_batches.hpp"
#include "test_canonical_apply_committed_stage_successor.hpp"
#include "test_canonical_retire_pending_stage_tail.hpp"
#include "test_committed_display_during_npc_table_replacement.hpp"
#include "test_committed_display_skipped_empty_npc_frame.hpp"
#include "test_committed_display_same_npc_frame_identity_recovery.hpp"
#include "test_committed_display_npc_generation_recheck_recovery.hpp"
#include "test_committed_display_object_generation_recovery.hpp"
#include "test_committed_display_objective_gap_during_object_backlog.hpp"
#include "test_committed_display_before_refilled_object_application.hpp"
#include "test_committed_display_superseded_npc_before_apply.hpp"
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
// Normal host progress, independent avatar/NPC ticks, exact detached
// objective values for each guest. This is not original engine execution.
static void OrdinaryTeamProgress(){
    using namespace blackcoop;
    constexpr OriginalObjectiveDescriptorId first{1,2,3,4,5,6,7,8};
    constexpr OriginalObjectiveDescriptorId second{8,7,6,5,4,3,2,1};
    constexpr std::array<OriginalObjectiveDescriptorId,2> descriptors{first,second};
    for(uint8_t count=2;count<=4;++count){
        OriginalObjectiveStoryScope scope{};
        scope.session[0]=15;scope.session[15]=81;scope.token=71;
        scope.rosterRevision=12;scope.mission=0;scope.stage=1;
        scope.sceneEpoch=301;scope.participants=(1u<<count)-1;
        std::array<OriginalGuestHostWorldInbox,3> worlds{};
        std::array<OriginalGuestHostNpcInbox,3> npcs{};
        std::array<OriginalGuestCanonicalSourceBarrier,3> barriers{};
        std::array<GuestTeamProgressView,3> views{};
        std::array<OriginalGuestLaunchMatchKey,3> keys{};
        for(uint8_t i=0;i<count-1;++i){
            auto& key=keys[i];
            key.originalEpisode=90+i;key.sceneEpoch=301;key.rosterRevision=12;
            key.tokenLo=71;key.level=0;key.stage=1;
            key.selfSlot=i+2;key.participants=uint8_t(scope.participants);
        }
        for(uint32_t round=1;round<=6;++round){
            const uint64_t now=1000+round*40;
            const std::array<OriginalObjectiveValue,2> values{{
                {first,round,1u},{second,round+10u,round==6?2u:1u}
            }};
            OriginalObjectiveStorySnapshot snapshot{};
            assert(CaptureOriginalObjectiveStorySnapshot(scope,values,snapshot));
            for(uint8_t i=0;i<count-1;++i){
                auto& key=keys[i];
                const uint64_t scene=0x100000u+uint64_t(i)*0x10000u;
                std::array<int32_t,28> humans{};
                humans[0]=301;humans[1]=int32_t(round);
                humans[2]=key.selfSlot;humans[3]=count;
                size_t at=4;
                for(uint8_t id=1;id<=count;++id){
                    const int32_t row[]={id,int32_t(100*id+round*id),
                        int32_t(20*id),-int32_t(30*id),int32_t(1000*id),0};
                    for(int32_t value:row)humans[at++]=value;
                }
                assert(worlds[i].IngestScoped(key,humans.data(),at,now));
                // NPC lane publishes at its own cadence; the final complete
                // empty snapshot removes every earlier NPC value.
                if(round%2==1||round==6){
                    const int32_t enemies[]={301,int32_t(20+round),
                        round==6?0:1,0,int32_t(120+round),200,300,
                        int32_t(1000-100*round),0};
                    assert(npcs[i].IngestScoped(key,enemies,round==6?3u:9u,now));
                }
                const bool coherent=barriers[i].Observe(key,scene,worlds[i],npcs[i],now);
                assert(coherent==(round>=3));
                const auto prior=views[i];
                unsigned clockReads=0;
                const auto clock=[&]{++clockReads;return now;};
                const bool prepared=PrepareGuestTeamProgressView(snapshot,scope,descriptors,
                    key,scene,barriers[i],worlds[i],npcs[i],clock,views[i]);
                assert(prepared==coherent);
                if(!prepared){
                    assert(views[i].objectives==prior.objectives&&
                           views[i].humanTick==prior.humanTick);
                    continue;
                }
                const auto& view=views[i];
                assert(clockReads==2&&view.objectives.scope==scope&&
                    view.objectives.values.size()==2&&
                    view.objectives.values[0]==values[0]&&
                    view.objectives.values[1]==values[1]&&
                    SameOriginalGuestCanonicalScope(view.launch,key)&&
                    view.humanTick==round&&view.npcTick==npcs[i].Tick());
                OriginalNpcValue enemy{};
                assert(npcs[i].Read(0,now,enemy)==(round!=6));
                if(round>3)assert(prior.objectives.values[0].counter==round-1);
                const auto update=BuildGuestTeamProgressUpdate(round==3?nullptr:&prior,view);
                assert(update.replaceAll==(round==3)&&update.rows.size()==2&&
                    update.scope==scope&&update.humanTick==round&&
                    update.npcTick==npcs[i].Tick()&&
                    SameOriginalGuestCanonicalScope(update.launch,key));
                for(size_t row=0;row<2;++row)
                    assert(update.rows[row].row==row&&update.rows[row].value==values[row]);
            }
            if(round>=3){
                for(uint8_t i=1;i<count-1;++i)
                    assert(views[i].objectives==views[0].objectives);
                // Independently owned detached records, not aliases of host bytes.
                snapshot.records.clear();
                assert(views[0].objectives.values[0]==values[0]);
            }
        }
    }
    std::cout<<"ORIGINAL_TEAM_OBJECTIVE_PROGRESS_VIEW_PASS coherent human and independent NPC lanes, empty final NPC frame, identical detached progress for all guests; staged values only\n";
}
// A display consumer of valid prepared records sees value changes, not
// the human/NPC publication cadence. Test ordinary counters, opaque states
// and a fresh stage with an empty then repopulated local descriptor layout.
static void OrdinaryObjectiveDisplayUpdates(){
    using namespace blackcoop;
    constexpr OriginalObjectiveDescriptorId first{1,2,3,4,5,6,7,8};
    constexpr OriginalObjectiveDescriptorId second{8,7,6,5,4,3,2,1};
    constexpr OriginalObjectiveDescriptorId third{3,1,4,1,5,9,2,6};
    OriginalObjectiveStoryScope scope{};
    scope.session[0]=91;scope.token=11;scope.rosterRevision=4;
    scope.mission=0;scope.stage=1;scope.sceneEpoch=21;scope.participants=7;
    OriginalGuestLaunchMatchKey key{};
    key.originalEpisode=10;key.sceneEpoch=21;key.rosterRevision=4;
    key.tokenLo=11;key.stage=1;key.selfSlot=2;key.participants=7;
    const std::array<OriginalObjectiveDescriptorId,3> ids{first,second,third};
    std::array<OriginalObjectiveValue,3> values{{
        {first,1,1},{second,7,1},{third,3,0}
    }};
    auto prepare=[&](std::span<const OriginalObjectiveDescriptorId> expected,
                     std::span<const OriginalObjectiveValue> records,
                     uint32_t tick){
        OriginalObjectiveStorySnapshot snapshot{};
        GuestTeamProgressView view{};
        assert(CaptureOriginalObjectiveStorySnapshot(scope,records,snapshot));
        assert(PrepareOriginalObjectiveStorySnapshot(snapshot,scope,expected,view.objectives));
        view.launch=key;view.humanTick=tick;view.npcTick=20+tick/2;
        return view;
    };
    // Model only an owned detached display table, never an engine/HUD write.
    std::vector<OriginalObjectiveValue> display;
    auto consume=[&](const GuestTeamProgressUpdate& update){
        if(update.replaceAll)display.resize(update.rows.size());
        for(const auto& row:update.rows){
            assert(row.row<display.size());display[row.row]=row.value;
        }
    };
    auto previous=prepare(ids,values,1);
    auto delta=BuildGuestTeamProgressUpdate(nullptr,previous);
    assert(delta.replaceAll&&delta.rows.size()==3);
    consume(delta);assert(display==previous.objectives.values);
    auto current=prepare(ids,values,2);
    delta=BuildGuestTeamProgressUpdate(&previous,current);
    assert(!delta.replaceAll&&delta.rows.empty()&&delta.humanTick==2);
    consume(delta);assert(display==current.objectives.values);
    previous=current;
    // Counter-only, state-only, then two independently changed rows.
    ++values[0].counter;
    current=prepare(ids,values,3);
    delta=BuildGuestTeamProgressUpdate(&previous,current);
    assert(!delta.replaceAll&&delta.rows.size()==1&&delta.rows[0].row==0);
    consume(delta);assert(display==current.objectives.values);
    previous=current;
    values[1].state=2;
    current=prepare(ids,values,4);
    delta=BuildGuestTeamProgressUpdate(&previous,current);
    assert(!delta.replaceAll&&delta.rows.size()==1&&delta.rows[0].row==1);
    consume(delta);assert(display==current.objectives.values);
    previous=current;
    values[0].counter+=2;values[2].state=1;
    current=prepare(ids,values,5);
    delta=BuildGuestTeamProgressUpdate(&previous,current);
    assert(!delta.replaceAll&&delta.rows.size()==2&&
        delta.rows[0].row==0&&delta.rows[1].row==2);
    consume(delta);assert(display==current.objectives.values);
    const auto retained=delta.rows[0].value;
    previous=current;
    // The next stage has no descriptors initially. Full replace clears
    // the previous mission display even though this update has no rows.
    ++scope.token;++scope.stage;++scope.sceneEpoch;
    ++key.tokenLo;++key.stage;++key.sceneEpoch;++key.originalEpisode;
    current=prepare({}, {},1);
    delta=BuildGuestTeamProgressUpdate(&previous,current);
    assert(delta.replaceAll&&delta.rows.empty()&&delta.scope==scope);
    consume(delta);assert(display.empty());
    previous=current;
    current=prepare(ids,values,2);
    delta=BuildGuestTeamProgressUpdate(&previous,current);
    assert(delta.replaceAll&&delta.rows.size()==3);
    consume(delta);assert(display==current.objectives.values);
    // Stable layout and scope still require a whole new baseline on a new
    // signed scene, not a patch against a previous mission's row indices.
    previous=current;
    ++scope.token;++scope.sceneEpoch;++key.tokenLo;++key.sceneEpoch;
    ++key.originalEpisode;
    current=prepare(ids,values,1);
    delta=BuildGuestTeamProgressUpdate(&previous,current);
    assert(delta.replaceAll&&delta.rows.size()==3);
    consume(delta);assert(display==current.objectives.values);
    current.objectives.values.clear();
    assert(delta.rows.size()==3&&delta.rows[0].value==retained);
    std::cout<<"ORIGINAL_TEAM_OBJECTIVE_DISPLAY_UPDATES_PASS stable rows, independent counter/state changes, no-op frames, empty stage clear and new scope full refresh; staged values only\n";
}
// Ordinary valid native source frames, separate human/NPC publication
// cadences, all guest perspectives and a subsequent original stage.
// Synthetic inputs to the existing scoped inboxes; no engine calls.
static void OrdinaryGuestBattleView(){
    using namespace blackcoop;
    for(uint8_t count=2;count<=4;++count){
        for(uint8_t self=2;self<=count;++self){
            OriginalGuestHostWorldInbox humans;
            OriginalGuestHostNpcInbox enemies;
            OriginalGuestCanonicalSourceBarrier barrier;
            GuestTeamBattleView view{};
            uint64_t now=1000;
            OriginalGuestLaunchMatchKey key{};
            key.originalEpisode=90+self;key.sceneEpoch=401;
            key.rosterRevision=12;key.tokenLo=71;key.level=0;
            key.stage=1;key.selfSlot=self;key.participants=uint8_t((1u<<count)-1);
            uint64_t nativeScene=0x100000u+uint64_t(self)*0x10000u;
            auto publishHumans=[&](uint32_t tick){
                std::array<int32_t,28> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                rows[2]=self;rows[3]=count;
                size_t at=4;
                for(uint8_t id=1;id<=count;++id){
                    const int32_t row[]={id,int32_t(100*id+tick*id),
                        -int32_t(50*id+tick),int32_t(20*id),
                        int32_t(1000*id),int32_t((id+tick)%4)};
                    for(int32_t value:row)rows[at++]=value;
                }
                assert(humans.IngestScoped(key,rows.data(),at,now));
            };
            auto publishNpcs=[&](uint32_t tick,bool empty,bool one){
                // Valid non-contiguous original NPC slots; zero health with
                // dead flag remains a value until a complete frame omits it.
                const int32_t rows[]={int32_t(key.sceneEpoch),int32_t(tick),
                    empty?0:one?1:2,3,100+int32_t(tick),-200,30,400,0,
                    27,800,900,-10,0,1};
                assert(enemies.IngestScoped(key,rows,empty?3u:one?9u:15u,now));
            };
            auto check=[&](uint32_t tick,uint32_t npcTick,uint8_t npcCount){
                assert(SameOriginalGuestCanonicalScope(key,view.launch));
                assert(view.humanTick==tick&&view.npcTick==npcTick&&
                    view.allyCount==count-1&&view.npcCount==npcCount);
                uint8_t at=0;
                for(uint8_t id=1;id<=count;++id){
                    if(id==self)continue;
                    const auto& v=view.allies[at++];
                    assert(v.id==id&&v.x==int32_t(100*id+tick*id)&&
                        v.y==-int32_t(50*id+tick)&&v.z==20*id&&
                        v.yaw==1000*id&&v.flags==int32_t((id+tick)%4));
                }
                for(;at<view.allies.size();++at)assert(view.allies[at].id==0);
                if(npcCount){
                    assert(view.npcs[0].slot==3&&view.npcs[0].x==100+int32_t(npcTick)&&
                        view.npcs[0].healthCenti==400&&view.npcs[0].flags==0);
                }
                if(npcCount==2)assert(view.npcs[1].slot==27&&
                    view.npcs[1].healthCenti==0&&view.npcs[1].flags==1);
                for(uint8_t i=npcCount;i<view.npcs.size();++i)
                    assert(view.npcs[i].slot==255);
            };
            uint32_t npcTick=0;
            GuestTeamBattleView retained{};
            for(uint32_t tick=1;tick<=6;++tick){
                now+=40;publishHumans(tick);
                if(tick==1||tick==3||tick==5){
                    npcTick=10+tick;
                    publishNpcs(npcTick,tick==5,tick==3);
                }
                assert(barrier.Observe(key,nativeScene,humans,enemies,now)==(tick>=3));
                unsigned reads=0;
                const auto clock=[&]{++reads;return now;};
                assert(PrepareGuestTeamBattleView(key,nativeScene,barrier,
                    humans,enemies,clock,view)==(tick>=3));
                if(tick<3){assert(view.humanTick==0&&reads==1);continue;}
                assert(reads==2);
                check(tick,npcTick,tick<5?1:0);
                if(tick==3)retained=view;
            }
            assert(retained.humanTick==3&&retained.npcCount==1&&
                retained.npcs[0].slot==3&&view.npcCount==0);
            // During preparation a valid next human frame and its new
            // observation cannot be substituted for the captured pair.
            const auto prior=view;
            unsigned reads=0;
            const auto advancingClock=[&]{
                if(++reads==2){now+=40;publishHumans(7);
                    assert(barrier.Observe(key,nativeScene,humans,enemies,now));}
                return now;
            };
            assert(!PrepareGuestTeamBattleView(key,nativeScene,barrier,
                humans,enemies,advancingClock,view));
            assert(reads==2&&view.humanTick==prior.humanTick&&view.allies==prior.allies);
            assert(PrepareGuestTeamBattleView(key,nativeScene,barrier,humans,enemies,
                [&]{return now;},view));
            check(7,npcTick,0);
            // A new independently verified stage requires its own quorum;
            // all previous poses and NPC values are detached, not renewed.
            barrier.Reset();++key.sceneEpoch;++key.originalEpisode;++key.tokenLo;
            ++key.stage;nativeScene+=0x1000;
            for(uint32_t tick=1;tick<=3;++tick){
                now+=40;publishHumans(tick);publishNpcs(tick,false,false);
                assert(barrier.Observe(key,nativeScene,humans,enemies,now)==(tick==3));
                assert(PrepareGuestTeamBattleView(key,nativeScene,barrier,humans,enemies,
                    [&]{return now;},view)==(tick==3));
            }
            check(3,3,2);
        }
    }
    std::cout<<"ORIGINAL_GUEST_TEAM_BATTLE_VIEW_PASS two to four participants, all guest perspectives, separate native human/NPC ticks, complete NPC retirement, exact pair recheck and new stage; staged values only\n";
}
// A detached consumer receives battle and objective values together,
// including objective-only progress at unchanged human/NPC ticks.
// A valid newer pair at the final clock cannot mix into the old frame.
static void OrdinaryGuestTeamSceneView(){
    using namespace blackcoop;
    constexpr OriginalObjectiveDescriptorId descriptor{2,4,6,8,1,3,5,7};
    constexpr std::array<OriginalObjectiveDescriptorId,1> ids{descriptor};
    for(uint8_t count=2;count<=4;++count){
        for(uint8_t self=2;self<=count;++self){
            OriginalGuestHostWorldInbox humans;
            OriginalGuestHostNpcInbox npcs;
            OriginalGuestCanonicalSourceBarrier barrier;
            OriginalObjectiveStoryScope scope{};
            scope.session[0]=17;scope.session[15]=91;scope.token=73;
            scope.rosterRevision=12;scope.mission=0;scope.stage=1;
            scope.sceneEpoch=501;scope.participants=(1u<<count)-1;
            OriginalGuestLaunchMatchKey key{};
            key.originalEpisode=50+self;key.sceneEpoch=501;key.rosterRevision=12;
            key.tokenLo=73;key.level=0;key.stage=1;key.selfSlot=self;
            key.participants=uint8_t(scope.participants);
            uint64_t now=1000,nativeScene=0x200000u+uint64_t(self)*0x10000u;
            GuestTeamSceneView visible{};
            auto world=[&](uint32_t tick){
                std::array<int32_t,28> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                rows[2]=self;rows[3]=count;
                size_t at=4;
                for(uint8_t id=1;id<=count;++id){
                    const int32_t row[]={id,int32_t(100*id+tick*id),
                        int32_t(20*id),-int32_t(30*id),int32_t(1000*id),0};
                    for(auto value:row)rows[at++]=value;
                }
                assert(humans.IngestScoped(key,rows.data(),at,now));
            };
            auto enemies=[&](uint32_t tick,bool empty){
                const int32_t rows[]={int32_t(key.sceneEpoch),int32_t(tick),
                    empty?0:1,9,300,400,500,800,0};
                assert(npcs.IngestScoped(key,rows,empty?3u:9u,now));
            };
            OriginalObjectiveStorySnapshot selected{};
            auto objective=[&](uint32_t counter,bool empty){
                const std::array<OriginalObjectiveValue,1> values{{{descriptor,counter,1}}};
                assert(CaptureOriginalObjectiveStorySnapshot(scope,
                    empty?std::span<const OriginalObjectiveValue>{}:
                        std::span<const OriginalObjectiveValue>{values},selected));
            };
            const auto clock=[&]{return now;};
            auto prepare=[&](bool empty){
                return PrepareGuestTeamSceneView(selected,scope,
                    empty?std::span<const OriginalObjectiveDescriptorId>{}:
                        std::span<const OriginalObjectiveDescriptorId>{ids},
                    key,nativeScene,barrier,humans,npcs,clock,visible);
            };
            auto check=[&](uint32_t humanTick,uint32_t npcTick,uint32_t counter,bool empty){
                const auto& b=visible.battle;const auto& p=visible.progress;
                assert(SameOriginalGuestCanonicalScope(b.launch,key)&&
                    SameOriginalGuestCanonicalScope(p.launch,key));
                assert(b.humanTick==humanTick&&p.humanTick==humanTick&&
                    b.npcTick==npcTick&&p.npcTick==npcTick);
                assert(b.allyCount==count-1&&b.npcCount==(empty?0:1));
                uint8_t at=0;
                for(uint8_t id=1;id<=count;++id){
                    if(id==self)continue;
                    assert(b.allies[at].id==id&&
                        b.allies[at++].x==int32_t(100*id+humanTick*id));
                }
                if(!empty)assert(b.npcs[0].slot==9&&b.npcs[0].healthCenti==800);
                assert(p.objectives.scope==scope);
                if(empty)assert(p.objectives.values.empty());
                else assert(p.objectives.values.size()==1&&
                    p.objectives.values[0].descriptorId==descriptor&&
                    p.objectives.values[0].counter==counter);
            };
            for(uint32_t tick=1;tick<=3;++tick){
                now+=40;world(tick);
                if(tick==1||tick==3)enemies(10+tick,false);
                objective(tick,false);
                assert(barrier.Observe(key,nativeScene,humans,npcs,now)==(tick==3));
                assert(prepare(false)==(tick==3));
                if(tick<3)assert(!visible.battle.humanTick&&!visible.progress.humanTick);
            }
            check(3,13,3,false);
            const auto baseline=visible;
            // An independently selected objective-only update must not
            // require either world lane to advance.
            now+=1;objective(4,false);
            assert(prepare(false));check(3,13,4,false);
            assert(baseline.progress.objectives.values[0].counter==3);
            const auto before=visible;
            objective(5,false);
            unsigned reads=0;
            const auto advanceAtEnd=[&]{
                if(++reads==2){now+=40;world(4);enemies(14,false);
                    assert(barrier.Observe(key,nativeScene,humans,npcs,now));}
                return now;
            };
            assert(!PrepareGuestTeamSceneView(selected,scope,ids,key,nativeScene,
                barrier,humans,npcs,advanceAtEnd,visible));
            assert(reads==2&&visible.battle.humanTick==before.battle.humanTick&&
                visible.battle.npcTick==before.battle.npcTick&&
                visible.battle.allies==before.battle.allies&&
                visible.battle.npcs==before.battle.npcs&&
                visible.progress.objectives==before.progress.objectives);
            assert(prepare(false));check(4,14,5,false);
            // New stage: independently verified new scope, no descriptors
            // and a complete empty NPC world. Both display lanes reset.
            barrier.Reset();++scope.token;++scope.sceneEpoch;++scope.stage;
            ++key.tokenLo;++key.sceneEpoch;++key.stage;++key.originalEpisode;
            nativeScene+=0x1000;
            objective(0,true);
            for(uint32_t tick=1;tick<=3;++tick){
                now+=40;world(tick);enemies(tick,true);
                assert(barrier.Observe(key,nativeScene,humans,npcs,now)==(tick==3));
                assert(prepare(true)==(tick==3));
                if(tick<3)assert(visible.battle.humanTick==4&&
                    visible.progress.objectives.values[0].counter==5);
            }
            check(3,3,0,true);
        }
    }
    std::cout<<"ORIGINAL_GUEST_TEAM_SCENE_VIEW_PASS joint battle and objective display, independent objective progress, pinned world pair at final clock and empty next stage; staged values only\n";
}
// Ordinary display lifecycle: packet lull, resumed traffic and a new
// stage. ReadVisible does not grant freshness to old detached copies.
static void OrdinaryGuestScenePresentationLifecycle(){
    using namespace blackcoop;
    constexpr OriginalObjectiveDescriptorId descriptor{1,3,5,7,2,4,6,8};
    constexpr std::array<OriginalObjectiveDescriptorId,1> ids{descriptor};
    for(uint8_t count=2;count<=4;++count){
        for(uint8_t self=2;self<=count;++self){
            OriginalGuestHostWorldInbox humans;
            OriginalGuestHostNpcInbox npcs;
            OriginalGuestCanonicalSourceBarrier barrier;
            GuestTeamScenePresentation display;
            OriginalObjectiveStoryScope scope{};
            scope.session[0]=32;scope.token=81;scope.rosterRevision=7;
            scope.sceneEpoch=601;scope.stage=1;scope.participants=(1u<<count)-1;
            OriginalGuestLaunchMatchKey key{};
            key.originalEpisode=100+self;key.sceneEpoch=601;key.rosterRevision=7;
            key.tokenLo=81;key.stage=1;key.selfSlot=self;
            key.participants=uint8_t(scope.participants);
            uint64_t now=1000,scene=0x300000u+uint64_t(self)*0x10000u;
            OriginalObjectiveStorySnapshot snapshot{};
            auto publish=[&](uint32_t tick){
                std::array<int32_t,28> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                rows[2]=self;rows[3]=count;
                size_t at=4;
                for(uint8_t id=1;id<=count;++id){
                    const int32_t row[]={id,int32_t(100*id+tick),
                        int32_t(20*id),-int32_t(30*id),int32_t(1000*id),0};
                    for(auto value:row)rows[at++]=value;
                }
                assert(humans.IngestScoped(key,rows.data(),at,now));
                const int32_t npc[]={int32_t(key.sceneEpoch),int32_t(tick),1,
                    7,100,200,300,500,0};
                assert(npcs.IngestScoped(key,npc,9,now));
                const std::array<OriginalObjectiveValue,1> values{{{descriptor,tick,1}}};
                assert(CaptureOriginalObjectiveStorySnapshot(scope,values,snapshot));
                return barrier.Observe(key,scene,humans,npcs,now);
            };
            auto refresh=[&]{return display.Refresh(snapshot,scope,ids,key,scene,
                barrier,humans,npcs,[&]{return now;});};
            auto read=[&]{return display.ReadVisible(scope,key,scene,barrier,humans,npcs,now);};
            auto check=[&](uint32_t tick){
                const auto value=read();
                assert(value&&value->battle.humanTick==tick&&
                    value->battle.npcTick==tick&&value->battle.allyCount==count-1&&
                    value->battle.npcCount==1&&value->progress.humanTick==tick&&
                    value->progress.objectives.values[0].counter==tick);
            };
            assert(!read());
            for(uint32_t tick=1;tick<=3;++tick){
                now+=40;assert(publish(tick)==(tick==3));
                assert(refresh()==(tick==3));
                if(tick<3)assert(!read());
            }
            check(3);
            const auto prior=read();
            // The next valid pair needs its own combined preparation.
            now+=40;assert(publish(4));assert(!read());
            assert(refresh());check(4);
            // Source quorum is live through 100ms, but a normal lull beyond
            // it hides both views even while inbox receipt budgets remain.
            now+=100;check(4);
            ++now;assert(humans.Fresh(now)&&npcs.Fresh(now)&&!read());
            assert(!refresh()&&!read());
            // Three distinct valid frames rebuild the existing quorum;
            // an old display cannot resurrect merely because it is coherent.
            for(uint32_t tick=5;tick<=7;++tick){
                now+=40;assert(publish(tick)==(tick==7));
                assert(!read());
            }
            assert(refresh());check(7);
            assert(prior&&prior->battle.humanTick==3&&
                prior->progress.objectives.values[0].counter==3);
            // A new stage with a new signed scope retires the display
            // immediately, even before the first new native frame.
            barrier.Reset();++scope.token;++scope.sceneEpoch;++scope.stage;
            ++key.tokenLo;++key.sceneEpoch;++key.stage;++key.originalEpisode;
            scene+=0x1000;
            assert(!read());
            for(uint32_t tick=1;tick<=3;++tick){
                now+=40;assert(publish(tick)==(tick==3));
                assert(refresh()==(tick==3));
                if(tick<3)assert(!read());
            }
            check(3);
            assert(read()->progress.objectives.scope==scope);
        }
    }
    std::cout<<"ORIGINAL_GUEST_SCENE_PRESENTATION_LIFECYCLE_PASS coherent display, new pair refresh, normal source lull hides both lanes, three-frame recovery and stage handoff; staged values only\n";
}
// Consumer fixture applies owned row updates to a local detached table.
// Ordinary gameplay progress does not require the world pair to advance.
static void OrdinaryGuestObjectiveDisplayConsumer(){
    using namespace blackcoop;
    using Mode=GuestObjectiveDisplayMode;
    constexpr OriginalObjectiveDescriptorId a{2,3,4,5,6,7,8,9};
    constexpr OriginalObjectiveDescriptorId b{9,8,7,6,5,4,3,2};
    for(uint8_t count=2;count<=4;++count){
        for(uint8_t self=2;self<=count;++self){
            OriginalGuestHostWorldInbox humans;
            OriginalGuestHostNpcInbox npcs;
            OriginalGuestCanonicalSourceBarrier barrier;
            GuestTeamScenePresentation presentation;
            GuestTeamObjectiveDisplayConsumer consumer;
            OriginalObjectiveStoryScope scope{};
            scope.session[0]=71;scope.token=83;scope.rosterRevision=12;
            scope.sceneEpoch=701;scope.stage=1;scope.participants=(1u<<count)-1;
            OriginalGuestLaunchMatchKey key{};
            key.originalEpisode=110+self;key.sceneEpoch=701;key.rosterRevision=12;
            key.tokenLo=83;key.stage=1;key.selfSlot=self;
            key.participants=uint8_t(scope.participants);
            uint64_t now=1000,scene=0x400000u+uint64_t(self)*0x10000u;
            auto publish=[&](uint32_t tick){
                std::array<int32_t,28> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                rows[2]=self;rows[3]=count;
                size_t at=4;
                for(uint8_t id=1;id<=count;++id){
                    const int32_t row[]={id,int32_t(100*id+tick),
                        int32_t(20*id),-int32_t(30*id),int32_t(1000*id),0};
                    for(auto value:row)rows[at++]=value;
                }
                assert(humans.IngestScoped(key,rows.data(),at,now));
                const int32_t npc[]={int32_t(key.sceneEpoch),int32_t(tick),0};
                assert(npcs.IngestScoped(key,npc,3,now));
                return barrier.Observe(key,scene,humans,npcs,now);
            };
            std::vector<OriginalObjectiveValue> values{{a,1,1},{b,7,2}};
            std::vector<OriginalObjectiveDescriptorId> ids{a,b};
            OriginalObjectiveStorySnapshot snapshot{};
            auto refresh=[&]{
                assert(CaptureOriginalObjectiveStorySnapshot(scope,values,snapshot));
                return presentation.Refresh(snapshot,scope,ids,key,scene,barrier,
                    humans,npcs,[&]{return now;});
            };
            GuestObjectiveDisplayChange change{};
            bool shown=false;
            std::vector<OriginalObjectiveValue> rows;
            auto poll=[&](Mode mode,size_t changed){
                assert(consumer.Poll(presentation,scope,key,scene,barrier,humans,
                    npcs,now,change));
                assert(change.mode==mode&&change.update.rows.size()==changed);
                if(mode==Mode::Hidden){
                    rows.clear();shown=false;assert(!change.update.humanTick);return;
                }
                assert(change.update.scope==scope&&
                    SameOriginalGuestCanonicalScope(change.update.launch,key)&&
                    change.update.humanTick==humans.Tick()&&
                    change.update.npcTick==npcs.Tick());
                if(mode==Mode::Replace){
                    assert(change.update.replaceAll);
                    rows.clear();rows.resize(changed);
                }else assert(shown&&!change.update.replaceAll);
                for(const auto& patch:change.update.rows){
                    assert(patch.row<rows.size());
                    rows[patch.row]=patch.value;
                }
                shown=true;assert(rows==values);
            };
            poll(Mode::Hidden,0);
            for(uint32_t tick=1;tick<=3;++tick){
                now+=40;assert(publish(tick)==(tick==3));
                assert(refresh()==(tick==3));
                poll(tick==3?Mode::Replace:Mode::Hidden,tick==3?2:0);
            }
            poll(Mode::Patch,0);
            const auto oldRows=rows;
            // Only one objective changes; keep its display index and the
            // other row, without inferring mission completion from state.
            values[1].counter=8;values[1].state=3;
            ++now;assert(refresh());poll(Mode::Patch,1);
            assert(change.update.rows[0].row==1&&oldRows[1].counter==7);
            const auto retained=change;
            // Independently selected new descriptor order requires full
            // replacement even with the same native world pair.
            std::swap(values[0],values[1]);std::swap(ids[0],ids[1]);
            ++now;assert(refresh());poll(Mode::Replace,2);
            assert(retained.update.rows[0].value.descriptorId==b&&
                retained.update.rows[0].value.counter==8);
            assert(consumer.ForgetDisplay());poll(Mode::Replace,2);
            // A valid newer pair invalidates the previously prepared view.
            now+=30;assert(publish(4));poll(Mode::Hidden,0);
            assert(!shown&&rows.empty());
            assert(refresh());poll(Mode::Replace,2);
            // A fresh stage can have a valid empty descriptor table; it is
            // a visible replacement, not an unavailable source.
            barrier.Reset();++scope.token;++scope.sceneEpoch;++scope.stage;
            ++key.tokenLo;++key.sceneEpoch;++key.stage;++key.originalEpisode;
            scene+=0x1000;values.clear();ids.clear();
            poll(Mode::Hidden,0);
            for(uint32_t tick=1;tick<=3;++tick){
                now+=40;assert(publish(tick)==(tick==3));
                assert(refresh()==(tick==3));
                poll(tick==3?Mode::Replace:Mode::Hidden,0);
            }
            assert(shown&&rows.empty());poll(Mode::Patch,0);
        }
    }
    std::cout<<"ORIGINAL_GUEST_OBJECTIVE_DISPLAY_CONSUMER_PASS ordered row patches, objective-only progress, layout replacement, hide and full recovery, visible empty next stage; staged only\n";
}
// Independent human and NPC publication cadence, a full slot table and
// detached row-change hints. No actor identity or draw callback is inferred.
static void OrdinaryGuestBattleDisplayConsumer(){
    using namespace blackcoop;
    constexpr OriginalObjectiveDescriptorId descriptor{5,4,3,2,1,9,8,7};
    constexpr std::array<OriginalObjectiveDescriptorId,1> ids{descriptor};
    constexpr uint32_t low=uint32_t(1)<<3,high=uint32_t(1)<<31;
    for(uint8_t count=2;count<=4;++count){
        for(uint8_t self=2;self<=count;++self){
            OriginalGuestHostWorldInbox humans;
            OriginalGuestHostNpcInbox npcs;
            OriginalGuestCanonicalSourceBarrier barrier;
            GuestTeamScenePresentation presentation;
            GuestTeamBattleDisplayConsumer consumer;
            OriginalObjectiveStoryScope scope{};
            scope.session[0]=81;scope.token=85;scope.rosterRevision=13;
            scope.sceneEpoch=801;scope.stage=1;scope.participants=(1u<<count)-1;
            OriginalGuestLaunchMatchKey key{};
            key.originalEpisode=120+self;key.sceneEpoch=801;key.rosterRevision=13;
            key.tokenLo=85;key.stage=1;key.selfSlot=self;
            key.participants=uint8_t(scope.participants);
            const uint8_t others=uint8_t(key.participants&~(1u<<(self-1)));
            uint64_t now=1000,scene=0x500000u+uint64_t(self)*0x10000u;
            auto publishHumans=[&](uint32_t tick,int32_t hostShift){
                std::array<int32_t,28> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                rows[2]=self;rows[3]=count;
                size_t at=4;
                for(uint8_t id=1;id<=count;++id){
                    const int32_t row[]={id,100*id+(id==1?hostShift:0),
                        20*id,-30*id,1000*id,0};
                    for(auto value:row)rows[at++]=value;
                }
                assert(humans.IngestScoped(key,rows.data(),at,now));
            };
            auto publishNpcs=[&](uint32_t tick,uint32_t mask,int32_t health){
                std::array<int32_t,15> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                size_t at=3;int32_t n=0;
                if(mask&low){
                    const int32_t row[]={3,100,200,300,health,health?0:1};
                    for(auto value:row)rows[at++]=value;
                    ++n;
                }
                if(mask&high){
                    const int32_t row[]={31,400,500,600,900,0};
                    for(auto value:row)rows[at++]=value;
                    ++n;
                }
                rows[2]=n;
                assert(npcs.IngestScoped(key,rows.data(),at,now));
            };
            uint32_t counter=1;
            OriginalObjectiveStorySnapshot snapshot{};
            auto refresh=[&]{
                const std::array<OriginalObjectiveValue,1> values{{{descriptor,counter,1}}};
                assert(CaptureOriginalObjectiveStorySnapshot(scope,values,snapshot));
                return presentation.Refresh(snapshot,scope,ids,key,scene,barrier,
                    humans,npcs,[&]{return now;});
            };
            GuestBattleDisplayTable table{};
            auto poll=[&](bool shown,bool replaceAll,uint8_t changedHumans,
                           uint32_t changedNpcs,uint32_t npcMask){
                assert(consumer.Poll(presentation,scope,key,scene,barrier,humans,
                    npcs,now,table));
                assert(table.visible==shown&&table.replaceAll==replaceAll&&
                    table.allyChangedMask==changedHumans&&table.npcChangedMask==changedNpcs&&
                    table.npcMask==npcMask);
                if(!shown){assert(!table.allyMask&&!table.humanTick&&!table.npcTick);return;}
                assert(table.scope==scope&&SameOriginalGuestCanonicalScope(table.launch,key)&&
                    table.humanTick==humans.Tick()&&table.npcTick==npcs.Tick()&&
                    table.allyMask==others&&!table.allies[self].id&&!table.allies[0].id);
                for(uint8_t id=1;id<=4;++id)
                    assert(table.allies[id].id==((others&(1u<<(id-1)))?id:0));
                for(uint8_t slot=0;slot<32;++slot)
                    assert(table.npcs[slot].slot==((npcMask&(uint32_t(1)<<slot))?slot:255u));
            };
            poll(false,false,0,0,0);
            for(uint32_t tick=1;tick<=3;++tick){
                now+=30;publishHumans(tick,0);
                if(tick==1)publishNpcs(11,low|high,700);
                assert(barrier.Observe(key,scene,humans,npcs,now)==(tick==3));
                assert(refresh()==(tick==3));
            }
            poll(true,true,others,low|high,low|high);
            const auto retained=table;
            poll(true,false,0,0,low|high);
            ++counter;++now;assert(refresh());poll(true,false,0,0,low|high);
            now+=20;publishHumans(4,50);
            assert(barrier.Observe(key,scene,humans,npcs,now));
            assert(refresh());poll(true,false,1,0,low|high);
            assert(table.allies[1].x==150&&table.npcTick==11);
            now+=20;publishNpcs(12,low|high,0);
            assert(barrier.Observe(key,scene,humans,npcs,now));
            assert(refresh());poll(true,false,0,low,low|high);
            assert(table.npcs[3].flags==1&&!table.npcs[3].healthCenti&&table.humanTick==4);
            now+=20;publishNpcs(13,high,0);
            assert(barrier.Observe(key,scene,humans,npcs,now));
            assert(refresh());poll(true,false,0,low,high);
            now+=20;publishNpcs(14,0,0);
            assert(barrier.Observe(key,scene,humans,npcs,now));
            assert(refresh());poll(true,false,0,high,0);
            // A slot may later contain another value; no prior identity is
            // carried through its absence. Full table survives skipped polls.
            now+=20;publishNpcs(15,low,900);
            assert(barrier.Observe(key,scene,humans,npcs,now));
            assert(refresh());poll(true,false,0,low,low);
            assert(table.npcs[3].healthCenti==900&&retained.npcs[3].healthCenti==700);
            assert(consumer.ForgetDisplay());poll(true,true,others,low,low);
            now+=30;publishHumans(5,75);
            assert(barrier.Observe(key,scene,humans,npcs,now));
            poll(false,false,0,0,0);
            assert(refresh());poll(true,true,others,low,low);
            barrier.Reset();++scope.token;++scope.sceneEpoch;++scope.stage;
            ++key.tokenLo;++key.sceneEpoch;++key.stage;++key.originalEpisode;
            scene+=0x1000;poll(false,false,0,0,0);
            for(uint32_t tick=1;tick<=3;++tick){
                now+=30;publishHumans(tick,0);publishNpcs(tick,0,0);
                assert(barrier.Observe(key,scene,humans,npcs,now)==(tick==3));
                assert(refresh()==(tick==3));
            }
            poll(true,true,others,0,0);
            assert(table.allies[1].x==100&&table.npcTick==3);
        }
    }
    std::cout<<"ORIGINAL_GUEST_BATTLE_DISPLAY_CONSUMER_PASS separate human and NPC row changes, complete slot removal and return, owned full table, hide and stage replacement; staged only\n";
}
// Single detached publication for battle and objective tables. The
// full row values survive skipped polls; independent lanes can change
// without causing a false replacement of the other lane.
static void OrdinaryUnifiedGuestDisplay(){
    using namespace blackcoop;
    using Mode=GuestObjectiveDisplayMode;
    constexpr OriginalObjectiveDescriptorId a{1,3,5,7,2,4,6,8};
    constexpr OriginalObjectiveDescriptorId b{8,6,4,2,7,5,3,1};
    for(uint8_t count=2;count<=4;++count){
        for(uint8_t self=2;self<=count;++self){
            OriginalGuestHostWorldInbox humans;
            OriginalGuestHostNpcInbox npcs;
            OriginalGuestCanonicalSourceBarrier barrier;
            GuestTeamScenePresentation presentation;
            GuestTeamSceneDisplayConsumer consumer;
            OriginalObjectiveStoryScope scope{};
            scope.session[0]=91;scope.token=87;scope.rosterRevision=13;
            scope.sceneEpoch=901;scope.stage=1;scope.participants=(1u<<count)-1;
            OriginalGuestLaunchMatchKey key{};
            key.originalEpisode=130+self;key.sceneEpoch=901;key.rosterRevision=13;
            key.tokenLo=87;key.stage=1;key.selfSlot=self;
            key.participants=uint8_t(scope.participants);
            const uint8_t others=uint8_t(key.participants&~(1u<<(self-1)));
            constexpr uint32_t npcBit=uint32_t(1)<<9;
            uint64_t now=1000,scene=0x600000u+uint64_t(self)*0x10000u;
            auto publishHumans=[&](uint32_t tick,int32_t hostShift){
                std::array<int32_t,28> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                rows[2]=self;rows[3]=count;
                size_t at=4;
                for(uint8_t id=1;id<=count;++id){
                    const int32_t row[]={id,100*id+(id==1?hostShift:0),
                        20*id,-30*id,1000*id,0};
                    for(auto value:row)rows[at++]=value;
                }
                assert(humans.IngestScoped(key,rows.data(),at,now));
            };
            auto publishNpc=[&](uint32_t tick,bool empty,int32_t health){
                const int32_t row[]={int32_t(key.sceneEpoch),int32_t(tick),
                    empty?0:1,9,100,200,300,health,health?0:1};
                assert(npcs.IngestScoped(key,row,empty?3u:9u,now));
            };
            std::vector<OriginalObjectiveValue> values{{a,1,1},{b,5,2}};
            std::vector<OriginalObjectiveDescriptorId> ids{a,b};
            OriginalObjectiveStorySnapshot snapshot{};
            auto refresh=[&]{
                assert(CaptureOriginalObjectiveStorySnapshot(scope,values,snapshot));
                return presentation.Refresh(snapshot,scope,ids,key,scene,barrier,
                    humans,npcs,[&]{return now;});
            };
            GuestSceneDisplayFrame shown{};
            auto poll=[&](Mode mode,bool fullBattle,uint8_t changedHumans,
                          uint32_t changedNpcs,size_t objectiveChanges){
                assert(consumer.Poll(presentation,scope,key,scene,barrier,
                    humans,npcs,now,shown));
                assert(shown.objectives.mode==mode&&shown.battle.visible==(mode!=Mode::Hidden)&&
                    shown.battle.replaceAll==fullBattle&&
                    shown.battle.allyChangedMask==changedHumans&&
                    shown.battle.npcChangedMask==changedNpcs&&
                    shown.objectives.update.rows.size()==objectiveChanges);
                if(mode==Mode::Hidden){
                    assert(shown.objectiveRows.empty()&&!shown.battle.humanTick&&
                        !shown.battle.npcMask&&!shown.battle.allyMask);return;
                }
                const auto& u=shown.objectives.update;
                assert(shown.objectiveRows==values&&u.scope==scope&&shown.battle.scope==scope&&
                    u.humanTick==humans.Tick()&&u.npcTick==npcs.Tick()&&
                    shown.battle.humanTick==u.humanTick&&shown.battle.npcTick==u.npcTick&&
                    SameOriginalGuestCanonicalScope(u.launch,key)&&
                    SameOriginalGuestCanonicalScope(shown.battle.launch,key)&&
                    shown.battle.allyMask==others&&u.replaceAll==(mode==Mode::Replace));
            };
            poll(Mode::Hidden,false,0,0,0);
            for(uint32_t tick=1;tick<=3;++tick){
                now+=30;publishHumans(tick,0);
                if(tick==1)publishNpc(11,false,700);
                assert(barrier.Observe(key,scene,humans,npcs,now)==(tick==3));
                assert(refresh()==(tick==3));
            }
            poll(Mode::Replace,true,others,npcBit,2);
            const auto retained=shown;
            // Skip application of the first objective patch; the next
            // complete table still represents both changes.
            ++now;++values[0].counter;assert(refresh());
            poll(Mode::Patch,false,0,0,1);
            ++now;++values[1].counter;assert(refresh());
            poll(Mode::Patch,false,0,0,1);
            assert(shown.objectiveRows[0].counter==2&&shown.objectiveRows[1].counter==6);
            assert(retained.objectiveRows[0].counter==1&&retained.objectiveRows[1].counter==5);
            now+=20;publishHumans(4,50);assert(barrier.Observe(key,scene,humans,npcs,now));
            assert(refresh());poll(Mode::Patch,false,1,0,0);
            assert(shown.battle.allies[1].x==150);
            now+=20;publishNpc(12,true,0);assert(barrier.Observe(key,scene,humans,npcs,now));
            ++values[0].counter;assert(refresh());
            poll(Mode::Patch,false,0,npcBit,1);
            assert(!shown.battle.npcMask&&shown.objectiveRows[0].counter==3);
            // Objective layout changes without a battle replacement.
            std::swap(values[0],values[1]);std::swap(ids[0],ids[1]);
            ++now;assert(refresh());poll(Mode::Replace,false,0,0,2);
            assert(consumer.ForgetDisplay());poll(Mode::Replace,true,others,0,2);
            now+=20;publishHumans(5,75);assert(barrier.Observe(key,scene,humans,npcs,now));
            poll(Mode::Hidden,false,0,0,0);
            assert(refresh());poll(Mode::Replace,true,others,0,2);
            // New stage: both tables are replaced together, even when
            // objective and NPC tables are legitimately empty.
            barrier.Reset();++scope.token;++scope.sceneEpoch;++scope.stage;
            ++key.tokenLo;++key.sceneEpoch;++key.stage;++key.originalEpisode;
            scene+=0x1000;values.clear();ids.clear();
            poll(Mode::Hidden,false,0,0,0);
            for(uint32_t tick=1;tick<=3;++tick){
                now+=30;publishHumans(tick,0);publishNpc(tick,true,0);
                assert(barrier.Observe(key,scene,humans,npcs,now)==(tick==3));
                assert(refresh()==(tick==3));
            }
            poll(Mode::Replace,true,others,0,0);
            assert(shown.battle.visible&&shown.objectiveRows.empty()&&!shown.battle.npcMask);
        }
    }
    std::cout<<"ORIGINAL_UNIFIED_GUEST_DISPLAY_PASS one prepared pair, independent battle and objective changes, full owned tables after skipped patches, joint hide and replacement; staged only\n";
}
// A display may skip the entire hidden interval. Once an independently
// observed interruption has retired the presentation, no consumer may
// reuse an earlier patch baseline merely because the same scope returns.
static void OrdinaryGuestDisplayContinuity(){
    using namespace blackcoop;
    using Mode=GuestObjectiveDisplayMode;
    constexpr OriginalObjectiveDescriptorId id{1,3,5,7,2,4,6,8};
    constexpr std::array<OriginalObjectiveDescriptorId,1> ids{id};
    constexpr uint32_t npcBit=uint32_t(1)<<9;
    for(uint8_t count=2;count<=4;++count){
        for(uint8_t self=2;self<=count;++self){
            OriginalGuestHostWorldInbox humans;
            OriginalGuestHostNpcInbox npcs;
            OriginalGuestCanonicalSourceBarrier barrier;
            GuestTeamScenePresentation presentation;
            GuestTeamSceneDisplayConsumer unified;
            GuestTeamBattleDisplayConsumer battle;
            GuestTeamObjectiveDisplayConsumer objectives;
            OriginalObjectiveStoryScope scope{};
            scope.session[0]=92;scope.token=88;scope.rosterRevision=13;
            scope.sceneEpoch=902;scope.stage=1;scope.participants=(1u<<count)-1;
            OriginalGuestLaunchMatchKey key{};
            key.originalEpisode=140+self;key.sceneEpoch=902;key.rosterRevision=13;
            key.tokenLo=88;key.stage=1;key.selfSlot=self;
            key.participants=uint8_t(scope.participants);
            const uint8_t others=uint8_t(key.participants&~(1u<<(self-1)));
            uint64_t now=1000,scene=0x700000u+uint64_t(self)*0x10000u;
            uint32_t counter=1;
            auto publish=[&](uint32_t tick){
                std::array<int32_t,28> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                rows[2]=self;rows[3]=count;
                size_t at=4;
                for(uint8_t peer=1;peer<=count;++peer){
                    const int32_t row[]={peer,100*peer,20*peer,-30*peer,1000*peer,0};
                    for(auto value:row)rows[at++]=value;
                }
                assert(humans.IngestScoped(key,rows.data(),at,now));
                const int32_t npc[]={int32_t(key.sceneEpoch),int32_t(tick),
                    1,9,100,200,300,700,0};
                assert(npcs.IngestScoped(key,npc,9,now));
                return barrier.Observe(key,scene,humans,npcs,now);
            };
            auto refresh=[&]{
                OriginalObjectiveStorySnapshot snapshot{};
                const std::array<OriginalObjectiveValue,1> values{{{id,counter,1}}};
                assert(CaptureOriginalObjectiveStorySnapshot(scope,values,snapshot));
                return presentation.Refresh(snapshot,scope,ids,key,scene,barrier,
                    humans,npcs,[&]{return now;});
            };
            auto read=[&]{return presentation.ReadVisible(scope,key,scene,barrier,
                humans,npcs,now);};
            GuestSceneDisplayFrame frame{};
            GuestBattleDisplayTable table{};
            GuestObjectiveDisplayChange change{};
            auto poll=[&](bool replace,size_t rows){
                assert(unified.Poll(presentation,scope,key,scene,barrier,humans,npcs,now,frame));
                assert(battle.Poll(presentation,scope,key,scene,barrier,humans,npcs,now,table));
                assert(objectives.Poll(presentation,scope,key,scene,barrier,humans,npcs,now,change));
                const auto mode=replace?Mode::Replace:Mode::Patch;
                assert(frame.battle.visible&&table.visible&&frame.objectives.mode==mode&&
                    change.mode==mode&&frame.battle.replaceAll==replace&&table.replaceAll==replace);
                assert(frame.battle.allyMask==others&&table.allyMask==others&&
                    frame.battle.npcMask==npcBit&&table.npcMask==npcBit&&
                    frame.battle.allyChangedMask==(replace?others:0)&&
                    table.allyChangedMask==(replace?others:0)&&
                    frame.battle.npcChangedMask==(replace?npcBit:0)&&
                    table.npcChangedMask==(replace?npcBit:0));
                assert(frame.objectiveRows.size()==1&&frame.objectiveRows[0].counter==counter&&
                    frame.objectives.update.rows.size()==rows&&change.update.rows.size()==rows);
                if(rows)assert(change.update.rows[0].value.counter==counter);
            };
            for(uint32_t tick=1;tick<=3;++tick){
                now+=30;assert(publish(tick)==(tick==3));
                assert(refresh()==(tick==3));
            }
            const auto first=read();
            assert(first&&first->displayContinuity!=0);
            poll(true,1);poll(false,0);
            // A continuous refresh still produces patches, including when
            // the objective changes independently of the world pair.
            ++counter;++now;assert(refresh());
            assert(read()->displayContinuity==first->displayContinuity);
            poll(false,1);
            now+=30;assert(publish(4));assert(refresh());
            assert(read()->displayContinuity==first->displayContinuity);
            poll(false,0);
            // An observed source gap is hidden before any consumer polls.
            now+=101;assert(!read());
            for(uint32_t tick=5;tick<=7;++tick){
                now+=30;assert(publish(tick)==(tick==7));
            }
            assert(refresh());
            const auto recovered=read();
            assert(recovered&&recovered->displayContinuity!=first->displayContinuity);
            poll(true,1);poll(false,0);
            // Failed refresh alone also retires the lifetime, even when no
            // consumer observes Hidden and the absolute row values match.
            now+=101;assert(!refresh());
            for(uint32_t tick=8;tick<=10;++tick){
                now+=30;assert(publish(tick)==(tick==10));
            }
            assert(refresh());
            const auto second=read();
            assert(second&&second->displayContinuity!=recovered->displayContinuity);
            poll(true,1);poll(false,0);
            assert(first->progress.objectives.values[0].counter==1);
        }
    }
    std::cout<<"ORIGINAL_GUEST_DISPLAY_CONTINUITY_PASS continuous patches, skipped hidden interval and failed refresh force joint full recovery; staged only\n";
}

// Compose the staged READY/COMMIT barrier with live detached display.
// Old native values may still be fresh during an ordinary stage transition;
// no visible rows may cross the uncommitted interval in this consumer.
static void OrdinaryGuestCommittedDisplay(){
    using namespace blackcoop;
    using Mode=GuestObjectiveDisplayMode;
    constexpr OriginalObjectiveDescriptorId id{2,3,5,7,1,4,6,8};
    constexpr std::array<OriginalObjectiveDescriptorId,1> ids{id};
    for(uint8_t count=2;count<=4;++count){
        for(uint8_t self=2;self<=count;++self){
            HostMissionBarrier host;
            std::array<GuestMissionBarrier,3> guests{};
            auto& guest=guests[self-2];
            OriginalGuestHostWorldInbox humans;
            OriginalGuestHostNpcInbox npcs;
            OriginalGuestCanonicalSourceBarrier barrier;
            GuestTeamScenePresentation presentation;
            GuestCommittedSceneDisplayConsumer consumer;
            const uint8_t mask=uint8_t((1u<<count)-1);
            MissionTicket ticket{97,89,0,1,903,mask},commit{};
            OriginalObjectiveStoryScope scope{};
            scope.session[0]=93;scope.token=89;scope.rosterRevision=13;
            scope.sceneEpoch=903;scope.stage=1;scope.participants=mask;
            OriginalGuestLaunchMatchKey key{};
            key.originalEpisode=150+self;key.sceneEpoch=903;key.rosterRevision=13;
            key.tokenLo=89;key.stage=1;key.selfSlot=self;key.participants=mask;
            uint64_t now=1000,scene=0x800000u+uint64_t(self)*0x10000u;
            uint32_t counter=1;
            auto publish=[&](uint32_t tick){
                std::array<int32_t,28> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                rows[2]=self;rows[3]=count;
                size_t at=4;
                for(uint8_t peer=1;peer<=count;++peer){
                    const int32_t row[]={peer,100*peer+int32_t(tick),
                        20*peer,-30*peer,1000*peer,0};
                    for(auto value:row)rows[at++]=value;
                }
                assert(humans.IngestScoped(key,rows.data(),at,now));
                const int32_t npc[]={int32_t(key.sceneEpoch),int32_t(tick),
                    1,9,100,200,300,700,0};
                assert(npcs.IngestScoped(key,npc,9,now));
                return barrier.Observe(key,scene,humans,npcs,now);
            };
            auto refresh=[&]{
                OriginalObjectiveStorySnapshot snapshot{};
                const std::array<OriginalObjectiveValue,1> values{{{id,counter,1}}};
                assert(CaptureOriginalObjectiveStorySnapshot(scope,values,snapshot));
                return presentation.Refresh(snapshot,scope,ids,key,scene,barrier,
                    humans,npcs,[&]{return now;});
            };
            GuestSceneDisplayFrame frame{};
            auto poll=[&](Mode mode){
                assert(consumer.Poll(guest,ticket,presentation,scope,key,scene,
                    barrier,humans,npcs,now,frame));
                assert(frame.objectives.mode==mode&&frame.battle.visible==(mode!=Mode::Hidden));
                if(mode==Mode::Hidden){
                    assert(frame.objectiveRows.empty()&&!frame.battle.allyMask&&
                        !frame.battle.npcMask&&!frame.battle.humanTick);
                }else{
                    assert(frame.battle.scope==scope&&frame.objectiveRows.size()==1&&
                        frame.objectiveRows[0].counter==counter&&
                        frame.battle.allyMask==uint8_t(mask&~(1u<<(self-1)))&&
                        frame.battle.npcMask==(uint32_t(1)<<9)&&
                        frame.battle.replaceAll==(mode==Mode::Replace));
                }
            };
            auto loadSources=[&]{
                for(uint32_t tick=1;tick<=3;++tick){
                    now+=30;assert(publish(tick)==(tick==3));
                    assert(refresh()==(tick==3));
                }
                assert(presentation.ReadVisible(scope,key,scene,barrier,humans,npcs,now));
            };
            auto ready=[&](uint8_t peer){
                assert(guests[peer-2].MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
                assert(host.Ready(ticket,peer,ticket.scene_epoch,true));
            };
            auto finish=[&]{
                assert(host.Commit(commit)&&commit==ticket);
                for(uint8_t peer=2;peer<=count;++peer)
                    assert(guests[peer-2].AcceptCommit(commit,true));
            };
            assert(host.Prepare(ticket,true));
            for(uint8_t peer=2;peer<=count;++peer)
                assert(guests[peer-2].AcceptPrepare(ticket,peer,true));
            assert(host.Ready(ticket,1,ticket.scene_epoch,true));
            loadSources();poll(Mode::Hidden);
            ready(self);poll(Mode::Hidden);
            for(uint8_t peer=2;peer<=count;++peer)if(peer!=self)ready(peer);
            poll(Mode::Hidden);finish();poll(Mode::Replace);poll(Mode::Patch);
            const auto retained=frame;
            const auto previous=ticket;
            const MissionTicket next{97,90,0,2,904,mask};
            assert(host.PrepareNext(previous,next,true,true));
            for(uint8_t peer=2;peer<=count;++peer)
                assert(guests[peer-2].AcceptNextPrepare(previous,next,true));
            // Old values are still fresh; new prepare alone retires their
            // display. No source budget or validator is changed.
            assert(presentation.ReadVisible(scope,key,scene,barrier,humans,npcs,now));
            poll(Mode::Hidden);
            ticket=next;barrier.Reset();++scope.token;++scope.sceneEpoch;++scope.stage;
            ++key.tokenLo;++key.sceneEpoch;++key.stage;++key.originalEpisode;
            scene+=0x1000;counter=2;
            assert(host.Ready(ticket,1,ticket.scene_epoch,true));
            poll(Mode::Hidden);loadSources();poll(Mode::Hidden);
            ready(self);poll(Mode::Hidden);
            for(uint8_t peer=2;peer<=count;++peer)if(peer!=self)ready(peer);
            finish();poll(Mode::Replace);
            ++counter;++now;assert(refresh());poll(Mode::Patch);
            assert(retained.battle.scope.sceneEpoch==903&&retained.objectiveRows[0].counter==1);
            assert(guest.Reset());poll(Mode::Hidden);
        }
    }
    std::cout<<"ORIGINAL_GUEST_COMMITTED_DISPLAY_PASS staged prepare and READY hide, COMMIT reveals exact scoped display, next-stage retirement and resume; staged only\n";
}

// The ordinary staged host mission lifecycle fences the detached
// control cache, independently of the original inbox's own freshness.
static void OrdinaryHostCommittedControls(){
    using namespace blackcoop;
    using namespace bo_bridge;
    using Clock=std::chrono::steady_clock;
    using namespace std::chrono;
    for(uint8_t count=2;count<=4;++count){
        HostMissionBarrier host;
        std::array<GuestMissionBarrier,3> guests{};
        OriginalHostHumanInbox inbox;
        HostCommittedControlConsumer consumer;
        const uint8_t mask=uint8_t((1u<<count)-1);
        const uint8_t remotes=uint8_t(mask&~1u);
        MissionTicket ticket{98,91,0,1,905,mask},commit{};
        uint64_t generation=1;
        uint32_t episode=160;
        std::array<uint32_t,5> sequences{};
        auto now=Clock::time_point{milliseconds(3000)};
        auto publish=[&](uint8_t selected,bool release){
            std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> rows{};
            const int32_t prefix[]={int32_t(episode),int32_t(ticket.mission),
                int32_t(ticket.stage),13,0,int32_t(ticket.nonce),mask,
                98,22,33,44,int32_t(ticket.scene_epoch),0};
            size_t at=0;
            for(auto value:prefix)rows[at++]=value;
            int32_t n=0;
            for(uint8_t peer=2;peer<=count;++peer){
                if(!(selected&(1u<<(peer-1))))continue;
                const int32_t row[]={peer,int32_t(++sequences[peer]),
                    release?0:100*peer,release?0:-100*peer,1000*peer,
                    release?0:int32_t(peer%3+1),release?0:500*peer,
                    release?0:-500*peer,250};
                for(auto value:row)rows[at++]=value;
                ++n;
            }
            rows[12]=n;
            assert(inbox.IngestScoped(rows.data(),at,now,now,[&]{return now;})
                ==unsigned(n));
        };
        HostControlTransitionFrame frame{};
        auto poll=[&](const MissionTicket& selected,bool available,bool replace,
                      uint8_t fresh,uint8_t changed,uint8_t cleared){
            assert(consumer.Poll(host,selected,inbox,generation,now,frame));
            assert(frame.available==available&&frame.replaceAll==replace&&
                frame.current.freshMask==fresh&&frame.changedMask==changed&&
                frame.clearedMask==cleared);
            assert(frame.lifecycleGeneration==(available?generation:0)&&
                frame.current.epoch==(available?selected.scene_epoch:0)&&
                frame.current.participants==(available?mask:0));
            for(uint8_t peer=2;peer<=4;++peer){
                const auto& row=frame.current.remote[peer-2];
                if(fresh&(1u<<(peer-1)))
                    assert(row.peer==peer&&row.sceneEpoch==selected.scene_epoch&&row.sequence);
                else assert(!row.peer&&!row.sequence&&!row.sceneEpoch&&
                    !row.x&&!row.y&&!row.flags&&!row.lookX&&!row.lookY);
            }
        };
        auto hidden=[&](const MissionTicket& selected){
            poll(selected,false,true,0,0,0);
        };
        auto ready=[&]{
            assert(host.Ready(ticket,1,ticket.scene_epoch,true));
            hidden(ticket);
            for(uint8_t peer=2;peer<=count;++peer){
                assert(guests[peer-2].MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
                assert(host.Ready(ticket,peer,ticket.scene_epoch,true));
                hidden(ticket);
            }
        };
        auto finish=[&]{
            assert(host.Commit(commit)&&commit==ticket);
            for(uint8_t peer=2;peer<=count;++peer)
                assert(guests[peer-2].AcceptCommit(commit,true));
        };
        assert(host.Prepare(ticket,true));
        for(uint8_t peer=2;peer<=count;++peer)
            assert(guests[peer-2].AcceptPrepare(ticket,peer,true));
        ready();finish();
        // COMMIT without current input is unavailable until a valid
        // current-epoch source arrives. A scoped idle reply is then valid.
        hidden(ticket);
        publish(0,false);poll(ticket,true,true,0,0,0);
        publish(remotes,false);poll(ticket,true,false,remotes,remotes,0);
        const auto retained=frame;
        now+=milliseconds(25);
        publish(2,true);poll(ticket,true,false,remotes,2,0);
        assert(!frame.current.remote[0].flags&&!frame.current.remote[0].x&&
            frame.current.remote[0].sequence==2);
        for(uint8_t peer=3;peer<=count;++peer)
            assert(frame.current.remote[peer-2].x==100*peer);
        const auto previous=ticket;
        const MissionTicket next{98,92,0,2,906,mask};
        assert(host.PrepareNext(previous,next,true,true));
        for(uint8_t peer=2;peer<=count;++peer)
            assert(guests[peer-2].AcceptNextPrepare(previous,next,true));
        TrustedHumanCommand stillFresh{};
        assert(inbox.Fresh(2,stillFresh,now)&&stillFresh.sceneEpoch==previous.scene_epoch);
        hidden(previous);ticket=next;hidden(ticket);
        ready();finish();
        // Even after the new COMMIT, the old inbox has the old epoch.
        hidden(ticket);
        ++generation;++episode;sequences={};now+=milliseconds(10);
        publish(remotes,false);poll(ticket,true,true,remotes,remotes,0);
        assert(frame.current.remote[0].sequence==1&&frame.current.remote[0].x==200);
        now+=milliseconds(40);publish(2,true);
        poll(ticket,true,false,remotes,2,0);
        now+=milliseconds(36);
        poll(ticket,true,false,2,0,uint8_t(remotes&~2u));
        // A normal departure invalidates the staged committed barrier.
        // The remaining source values are not authority to keep controls.
        assert(inbox.Fresh(2,stillFresh,now));
        assert(host.RemovePeer(count));
        hidden(ticket);
        assert(retained.current.epoch==previous.scene_epoch&&
            retained.current.remote[0].x==200&&retained.current.remote[0].sequence==1);
    }
    std::cout<<"ORIGINAL_HOST_COMMITTED_CONTROLS_PASS staged READY and COMMIT, fresh old input retired during stage handoff, new epoch controls and departure clear; staged only\n";
}

// One staged authoritative objective snapshot feeds each independently
// committed guest display. No transport, source age or actual engine
// objective change is inferred from these detached values.
static void OrdinaryCommittedObjectivePublication(){
    using namespace blackcoop;
    using Mode=GuestObjectiveDisplayMode;
    constexpr OriginalObjectiveDescriptorId a{2,4,6,8,1,3,5,7};
    constexpr OriginalObjectiveDescriptorId b{7,5,3,1,8,6,4,2};
    for(uint8_t count=2;count<=4;++count){
        HostMissionBarrier host;
        std::array<GuestMissionBarrier,3> guests{};
        std::array<OriginalGuestHostWorldInbox,3> humans{};
        std::array<OriginalGuestHostNpcInbox,3> npcs{};
        std::array<OriginalGuestCanonicalSourceBarrier,3> barriers{};
        std::array<GuestTeamScenePresentation,3> presentations{};
        std::array<GuestCommittedSceneDisplayConsumer,3> displays{};
        std::array<GuestSceneDisplayFrame,3> frames{};
        std::array<OriginalGuestLaunchMatchKey,3> keys{};
        std::array<uint64_t,3> scenes{};
        const uint8_t mask=uint8_t((1u<<count)-1);
        MissionTicket ticket{99,93,0,1,907,mask},committed{};
        OriginalObjectiveStoryScope scope{};
        scope.session[0]=94;scope.token=93;scope.rosterRevision=14;
        scope.sceneEpoch=907;scope.stage=1;scope.participants=mask;
        uint64_t now=1000;
        std::vector<OriginalObjectiveDescriptorId> ids{a,b};
        std::vector<OriginalObjectiveValue> values{{a,1,1},{b,5,2}};
        for(uint8_t i=0;i<count-1;++i){
            auto& key=keys[i];
            key.originalEpisode=170+i;key.sceneEpoch=907;key.rosterRevision=14;
            key.tokenLo=93;key.stage=1;key.selfSlot=i+2;key.participants=mask;
            scenes[i]=0x900000u+uint64_t(i)*0x10000u;
        }
        auto capture=[&]{return CaptureCommittedHostObjectives(host,ticket,scope,values);};
        auto poll=[&](Mode mode){
            for(uint8_t i=0;i<count-1;++i){
                auto& frame=frames[i];const auto& key=keys[i];
                assert(displays[i].Poll(guests[i],ticket,presentations[i],scope,key,
                    scenes[i],barriers[i],humans[i],npcs[i],now,frame));
                assert(frame.objectives.mode==mode&&frame.battle.visible==(mode!=Mode::Hidden));
                if(mode==Mode::Hidden){
                    assert(frame.objectiveRows.empty()&&!frame.battle.allyMask&&!frame.battle.npcMask);
                }else{
                    assert(frame.objectiveRows==values&&frame.battle.scope==scope&&
                        frame.battle.allyMask==uint8_t(mask&~(1u<<(key.selfSlot-1)))&&
                        frame.battle.replaceAll==(mode==Mode::Replace)&&
                        frame.battle.humanTick==humans[i].Tick()&&
                        frame.battle.npcTick==npcs[i].Tick());
                }
            }
        };
        auto readyAndCommit=[&]{
            assert(host.Ready(ticket,1,ticket.scene_epoch,true));
            assert(!capture());
            for(uint8_t i=0;i<count-1;++i){
                assert(guests[i].MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
                assert(host.Ready(ticket,i+2,ticket.scene_epoch,true));
                assert(!capture());
            }
            assert(host.Commit(committed)&&committed==ticket);
            for(uint8_t i=0;i<count-1;++i)
                assert(guests[i].AcceptCommit(committed,true));
        };
        auto publishPair=[&](uint32_t tick,bool emptyNpc){
            now+=30;
            for(uint8_t i=0;i<count-1;++i){
                const auto& key=keys[i];
                std::array<int32_t,28> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                rows[2]=key.selfSlot;rows[3]=count;
                size_t at=4;
                for(uint8_t peer=1;peer<=count;++peer){
                    const int32_t row[]={peer,100*peer+int32_t(tick),
                        20*peer,-30*peer,1000*peer,0};
                    for(auto value:row)rows[at++]=value;
                }
                assert(humans[i].IngestScoped(key,rows.data(),at,now));
                const int32_t npc[]={int32_t(key.sceneEpoch),int32_t(tick),
                    emptyNpc?0:1,9,100,200,300,700,0};
                assert(npcs[i].IngestScoped(key,npc,emptyNpc?3u:9u,now));
                assert(barriers[i].Observe(key,scenes[i],humans[i],npcs[i],now)==(tick>=3));
            }
        };
        auto refresh=[&](const OriginalObjectiveStorySnapshot& snapshot,bool expected){
            for(uint8_t i=0;i<count-1;++i)
                assert(presentations[i].Refresh(snapshot,scope,ids,keys[i],scenes[i],
                    barriers[i],humans[i],npcs[i],[&]{return now;})==expected);
        };
        assert(host.Prepare(ticket,true));
        for(uint8_t i=0;i<count-1;++i)
            assert(guests[i].AcceptPrepare(ticket,i+2,true));
        assert(!capture());poll(Mode::Hidden);
        readyAndCommit();
        const auto first=capture();assert(first);
        for(uint32_t tick=1;tick<=3;++tick){
            publishPair(tick,false);refresh(*first,tick==3);
            poll(tick==3?Mode::Replace:Mode::Hidden);
        }
        // Independent objective-only progress at the same world pair.
        ++values[0].counter;++now;
        const auto progress=capture();assert(progress);
        refresh(*progress,true);poll(Mode::Patch);
        for(uint8_t i=0;i<count-1;++i)
            assert(frames[i].objectives.update.rows.size()==1&&
                frames[i].objectives.update.rows[0].row==0);
        const auto retained=frames[0];
        PreparedOriginalObjectiveStory old{};
        assert(PrepareOriginalObjectiveStorySnapshot(*first,scope,ids,old));
        assert(old.values[0].counter==1&&retained.objectiveRows[0].counter==2);
        const MissionTicket previous=ticket,next{99,94,0,2,908,mask};
        assert(host.PrepareNext(previous,next,true,true));
        for(uint8_t i=0;i<count-1;++i)
            assert(guests[i].AcceptNextPrepare(previous,next,true));
        assert(!capture());poll(Mode::Hidden);
        ticket=next;++scope.token;++scope.sceneEpoch;++scope.stage;
        ids.clear();values.clear();
        for(uint8_t i=0;i<count-1;++i){
            auto& key=keys[i];++key.originalEpisode;++key.tokenLo;
            ++key.sceneEpoch;++key.stage;scenes[i]+=0x1000;barriers[i].Reset();
        }
        readyAndCommit();
        const auto empty=capture();assert(empty);
        // A new stage may have a legitimate empty objective/NPC layout.
        for(uint32_t tick=1;tick<=3;++tick){
            publishPair(tick,true);refresh(*empty,tick==3);
            poll(tick==3?Mode::Replace:Mode::Hidden);
        }
        for(uint8_t i=0;i<count-1;++i)
            assert(frames[i].objectiveRows.empty()&&!frames[i].battle.npcMask);
        // An ordinary local descriptor becoming available is a layout
        // replacement, not a new engine stage or a network commit.
        ids.push_back(a);values.push_back({a,1,1});++now;
        const auto populated=capture();assert(populated);
        refresh(*populated,true);
        for(uint8_t i=0;i<count-1;++i){
            auto& frame=frames[i];
            assert(displays[i].Poll(guests[i],ticket,presentations[i],scope,keys[i],
                scenes[i],barriers[i],humans[i],npcs[i],now,frame));
            assert(frame.battle.visible&&!frame.battle.replaceAll&&
                frame.objectives.mode==Mode::Replace&&frame.objectiveRows==values);
        }
        assert(host.RemovePeer(count));assert(!capture());
        assert(retained.battle.scope.sceneEpoch==907&&retained.objectiveRows[0].counter==2);
    }
    std::cout<<"ORIGINAL_COMMITTED_OBJECTIVE_PUBLICATION_PASS one staged committed host snapshot, all guest displays, independent progress and next-stage empty layout; staged only\n";
}

// Ordinary owner-thread refresh and poll in one staged display loop.
// A missing selected objective record is different from a valid empty
// layout; recovery always rebuilds the complete detached display.
static void OrdinaryGuestCommittedDisplayLoop(){
    using namespace blackcoop;
    using Mode=GuestObjectiveDisplayMode;
    constexpr OriginalObjectiveDescriptorId id{3,6,1,8,4,2,7,5};
    for(uint8_t count=2;count<=4;++count){
        for(uint8_t self=2;self<=count;++self){
            HostMissionBarrier host;
            std::array<GuestMissionBarrier,3> guests{};
            auto& guest=guests[self-2];
            OriginalGuestHostWorldInbox humans;
            OriginalGuestHostNpcInbox npcs;
            OriginalGuestCanonicalSourceBarrier barrier;
            GuestCommittedDisplayLoop loop;
            const uint8_t mask=uint8_t((1u<<count)-1);
            MissionTicket ticket{100,95,0,1,909,mask},commit{};
            OriginalObjectiveStoryScope scope{};
            scope.session[0]=95;scope.token=95;scope.rosterRevision=15;
            scope.sceneEpoch=909;scope.stage=1;scope.participants=mask;
            OriginalGuestLaunchMatchKey key{};
            key.originalEpisode=180+self;key.sceneEpoch=909;key.rosterRevision=15;
            key.tokenLo=95;key.stage=1;key.selfSlot=self;key.participants=mask;
            uint64_t now=1000,scene=0xa00000u+uint64_t(self)*0x10000u;
            std::vector<OriginalObjectiveDescriptorId> ids{id};
            std::vector<OriginalObjectiveValue> values{{id,1,1}};
            auto capture=[&]{return CaptureCommittedHostObjectives(host,ticket,scope,values);};
            auto publish=[&](uint32_t tick,bool emptyNpc){
                std::array<int32_t,28> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                rows[2]=self;rows[3]=count;
                size_t at=4;
                for(uint8_t peer=1;peer<=count;++peer){
                    const int32_t row[]={peer,100*peer+int32_t(tick),
                        20*peer,-30*peer,1000*peer,0};
                    for(auto value:row)rows[at++]=value;
                }
                assert(humans.IngestScoped(key,rows.data(),at,now));
                const int32_t npc[]={int32_t(key.sceneEpoch),int32_t(tick),
                    emptyNpc?0:1,9,100,200,300,700,0};
                assert(npcs.IngestScoped(key,npc,emptyNpc?3u:9u,now));
                return barrier.Observe(key,scene,humans,npcs,now);
            };
            GuestSceneDisplayFrame frame{};
            auto poll=[&](const OriginalObjectiveStorySnapshot* snapshot,Mode mode,
                         size_t rows,bool replaceBattle,unsigned clockReads){
                unsigned reads=0;
                assert(loop.RefreshAndPoll(guest,ticket,snapshot,scope,ids,key,scene,
                    barrier,humans,npcs,[&]{++reads;return now;},frame));
                assert(reads==clockReads&&frame.objectives.mode==mode&&
                    frame.battle.visible==(mode!=Mode::Hidden)&&
                    frame.battle.replaceAll==replaceBattle&&
                    frame.objectives.update.rows.size()==rows);
                if(mode==Mode::Hidden){
                    assert(frame.objectiveRows.empty()&&!frame.battle.allyMask&&!frame.battle.npcMask);
                }else{
                    assert(frame.objectiveRows==values&&frame.battle.scope==scope&&
                        frame.battle.humanTick==humans.Tick()&&frame.battle.npcTick==npcs.Tick()&&
                        frame.battle.allyMask==uint8_t(mask&~(1u<<(self-1))));
                }
            };
            auto ready=[&]{
                assert(host.Ready(ticket,1,ticket.scene_epoch,true));
                for(uint8_t peer=2;peer<=count;++peer){
                    assert(guests[peer-2].MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
                    assert(host.Ready(ticket,peer,ticket.scene_epoch,true));
                }
            };
            auto finish=[&]{
                assert(host.Commit(commit)&&commit==ticket);
                for(uint8_t peer=2;peer<=count;++peer)
                    assert(guests[peer-2].AcceptCommit(commit,true));
            };
            assert(host.Prepare(ticket,true));
            for(uint8_t peer=2;peer<=count;++peer)
                assert(guests[peer-2].AcceptPrepare(ticket,peer,true));
            poll(nullptr,Mode::Hidden,0,false,0);
            ready();finish();
            const auto first=capture();assert(first);
            for(uint32_t tick=1;tick<=3;++tick){
                now+=30;assert(publish(tick,false)==(tick==3));
                poll(&*first,tick==3?Mode::Replace:Mode::Hidden,tick==3?1:0,tick==3,
                    tick==3?2:1);
            }
            poll(&*first,Mode::Patch,0,false,2);
            const auto retained=frame;
            ++values[0].counter;++now;
            const auto progress=capture();assert(progress);
            poll(&*progress,Mode::Patch,1,false,2);
            // Independent selection temporarily unavailable, even while
            // the exact human/NPC pair remains fresh. Skip applying Hidden.
            ++now;poll(nullptr,Mode::Hidden,0,false,0);
            assert(barrier.MatchesForApplication(key,scene,humans,npcs,now));
            poll(&*progress,Mode::Replace,1,true,2);
            poll(&*progress,Mode::Patch,0,false,2);
            // Ordinary source lull: a failed refresh retires both caches.
            now+=101;poll(&*progress,Mode::Hidden,0,false,1);
            for(uint32_t tick=4;tick<=6;++tick){
                now+=30;assert(publish(tick,false)==(tick==6));
                poll(&*progress,tick==6?Mode::Replace:Mode::Hidden,
                    tick==6?1:0,tick==6,tick==6?2:1);
            }
            const MissionTicket previous=ticket,next{100,96,0,2,910,mask};
            assert(host.PrepareNext(previous,next,true,true));
            for(uint8_t peer=2;peer<=count;++peer)
                assert(guests[peer-2].AcceptNextPrepare(previous,next,true));
            poll(&*progress,Mode::Hidden,0,false,0);
            ticket=next;++scope.token;++scope.sceneEpoch;++scope.stage;
            ++key.originalEpisode;++key.tokenLo;++key.sceneEpoch;++key.stage;
            scene+=0x1000;barrier.Reset();ids.clear();values.clear();
            ready();finish();
            const auto empty=capture();assert(empty);
            for(uint32_t tick=1;tick<=3;++tick){
                now+=30;assert(publish(tick,true)==(tick==3));
                poll(&*empty,tick==3?Mode::Replace:Mode::Hidden,0,tick==3,
                    tick==3?2:1);
            }
            assert(frame.battle.visible&&frame.objectiveRows.empty()&&!frame.battle.npcMask);
            poll(&*empty,Mode::Patch,0,false,2);
            assert(retained.objectiveRows[0].counter==1&&retained.battle.scope.sceneEpoch==909);
        }
    }
    std::cout<<"ORIGINAL_GUEST_COMMITTED_DISPLAY_LOOP_PASS owned refresh and poll, missing objective hides distinct from valid empty, normal lull and complete committed stage recovery; staged only\n";
}

// A detached UI may skip producer polls or be recreated between them.
// Install full absolute tables rather than replaying hints whose baseline
// belongs to another consumer; no engine or actual renderer is used.
static void OrdinaryGuestAbsoluteDisplayInstallation(){
    using namespace blackcoop;
    using Mode=GuestObjectiveDisplayMode;
    constexpr OriginalObjectiveDescriptorId a{3,4,5,6,7,8,1,2};
    constexpr OriginalObjectiveDescriptorId b{2,1,8,7,6,5,4,3};
    for(uint8_t count=2;count<=4;++count){
        for(uint8_t self=2;self<=count;++self){
            HostMissionBarrier host;
            std::array<GuestMissionBarrier,3> guests{};
            auto& guest=guests[self-2];
            OriginalGuestHostWorldInbox humans;
            OriginalGuestHostNpcInbox npcs;
            OriginalGuestCanonicalSourceBarrier barrier;
            GuestCommittedDisplayLoop loop;
            GuestSceneDisplayModel model;
            const uint8_t mask=uint8_t((1u<<count)-1);
            MissionTicket ticket{101,97,0,1,911,mask},commit{};
            OriginalObjectiveStoryScope scope{};
            scope.session[0]=96;scope.token=97;scope.rosterRevision=16;
            scope.sceneEpoch=911;scope.stage=1;scope.participants=mask;
            OriginalGuestLaunchMatchKey key{};
            key.originalEpisode=190+self;key.sceneEpoch=911;key.rosterRevision=16;
            key.tokenLo=97;key.stage=1;key.selfSlot=self;key.participants=mask;
            const uint8_t others=uint8_t(mask&~(1u<<(self-1)));
            const uint32_t npcBit=uint32_t(1)<<9;
            uint64_t now=1000,scene=0xb00000u+uint64_t(self)*0x10000u;
            std::vector<OriginalObjectiveDescriptorId> ids{a,b};
            std::vector<OriginalObjectiveValue> values{{a,1,1},{b,5,1}};
            auto publish=[&](uint32_t tick,int32_t hostShift,bool emptyNpc){
                std::array<int32_t,28> rows{};
                rows[0]=int32_t(key.sceneEpoch);rows[1]=int32_t(tick);
                rows[2]=self;rows[3]=count;
                size_t at=4;
                for(uint8_t peer=1;peer<=count;++peer){
                    const int32_t row[]={peer,100*peer+(peer==1?hostShift:0),
                        20*peer,-30*peer,1000*peer,0};
                    for(auto value:row)rows[at++]=value;
                }
                assert(humans.IngestScoped(key,rows.data(),at,now));
                const int32_t npc[]={int32_t(key.sceneEpoch),int32_t(tick),
                    emptyNpc?0:1,9,100,200,300,700,0};
                assert(npcs.IngestScoped(key,npc,emptyNpc?3u:9u,now));
                return barrier.Observe(key,scene,humans,npcs,now);
            };
            GuestSceneDisplayFrame frame{};
            auto poll=[&](bool available=true){
                const auto snapshot=CaptureCommittedHostObjectives(host,ticket,scope,values);
                assert(loop.RefreshAndPoll(guest,ticket,available&&snapshot?&*snapshot:nullptr,
                    scope,ids,key,scene,barrier,humans,npcs,[&]{return now;},frame));
            };
            auto install=[&]{
                assert(model.Install(frame));
                const auto installed=model.ReadInstalled();
                assert(installed&&installed->visible==frame.battle.visible);
                if(!installed->visible){
                    assert(installed->objectives.empty()&&!installed->allyMask&&
                        !installed->npcMask&&!installed->humanTick&&!installed->npcTick);
                }else{
                    assert(installed->scope==scope&&
                        SameOriginalGuestCanonicalScope(installed->launch,key)&&
                        installed->humanTick==frame.battle.humanTick&&
                        installed->npcTick==frame.battle.npcTick&&
                        installed->allies==frame.battle.allies&&
                        installed->npcs==frame.battle.npcs&&
                        installed->allyMask==others&&installed->npcMask==frame.battle.npcMask&&
                        installed->objectives==values);
                }
            };
            auto commitStage=[&]{
                assert(host.Ready(ticket,1,ticket.scene_epoch,true));
                for(uint8_t peer=2;peer<=count;++peer){
                    assert(guests[peer-2].MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
                    assert(host.Ready(ticket,peer,ticket.scene_epoch,true));
                }
                assert(host.Commit(commit)&&commit==ticket);
                for(uint8_t peer=2;peer<=count;++peer)
                    assert(guests[peer-2].AcceptCommit(commit,true));
            };
            assert(host.Prepare(ticket,true));
            for(uint8_t peer=2;peer<=count;++peer)
                assert(guests[peer-2].AcceptPrepare(ticket,peer,true));
            poll();install();commitStage();
            for(uint32_t tick=1;tick<=3;++tick){
                now+=30;assert(publish(tick,0,false)==(tick==3));
                poll();install();
            }
            const auto initial=model.ReadInstalled();
            assert(initial&&initial->visible&&initial->npcMask==npcBit&&
                initial->allies[1].x==100&&initial->objectives[0].counter==1);
            // Skip a movement, NPC removal, and first objective update.
            now+=20;++values[0].counter;
            assert(publish(4,50,true));poll();
            assert(frame.battle.allyChangedMask==1&&frame.battle.npcChangedMask==npcBit);
            assert(model.ReadInstalled()->npcMask==npcBit);
            // The next poll reports only the second objective change;
            // full absolute rows nevertheless recover all missed changes.
            ++now;++values[1].counter;poll();
            assert(frame.objectives.mode==Mode::Patch&&frame.objectives.update.rows.size()==1&&
                frame.objectives.update.rows[0].row==1&&!frame.battle.allyChangedMask&&
                !frame.battle.npcChangedMask);
            install();
            auto recovered=model.ReadInstalled();
            assert(recovered->allies[1].x==150&&!recovered->npcMask&&
                recovered->npcs[9].slot==255&&recovered->objectives[0].counter==2&&
                recovered->objectives[1].counter==6);
            // A recreated local UI can install a no-change patch as a full
            // table, not an empty table. The producer's baseline is unchanged.
            assert(model.Clear());poll();
            assert(frame.objectives.mode==Mode::Patch&&frame.objectives.update.rows.empty());
            install();
            // Missing objective selection hides; an independently valid
            // empty layout is visible and has no objectives.
            poll(false);install();ids.clear();values.clear();++now;
            poll();install();assert(model.ReadInstalled()->visible&&
                model.ReadInstalled()->objectives.empty());
            const MissionTicket previous=ticket,next{101,98,0,2,912,mask};
            assert(host.PrepareNext(previous,next,true,true));
            for(uint8_t peer=2;peer<=count;++peer)
                assert(guests[peer-2].AcceptNextPrepare(previous,next,true));
            // Skip the entire loading interval on the local model.
            poll();ticket=next;++scope.token;++scope.sceneEpoch;++scope.stage;
            ++key.originalEpisode;++key.tokenLo;++key.sceneEpoch;++key.stage;
            scene+=0x1000;barrier.Reset();ids={a};values={{a,9,1}};
            commitStage();
            for(uint32_t tick=1;tick<=3;++tick){
                now+=30;assert(publish(tick,75,false)==(tick==3));poll();
            }
            poll();assert(frame.objectives.mode==Mode::Patch);install();
            assert(model.ReadInstalled()->scope.sceneEpoch==912&&
                model.ReadInstalled()->allies[1].x==175&&
                model.ReadInstalled()->objectives[0].counter==9&&
                model.ReadInstalled()->npcMask==npcBit);
            assert(initial->scope.sceneEpoch==911&&initial->allies[1].x==100&&
                initial->objectives[0].counter==1&&recovered->objectives[1].counter==6);
        }
    }
    std::cout<<"ORIGINAL_GUEST_ABSOLUTE_DISPLAY_INSTALLATION_PASS skipped battle and objective hints, local recreation, hidden versus empty, stage replacement; staged only\n";
}

// Staggered ordinary guest COMMIT delivery and freshly captured controls
// flow into the existing scoped host inbox. JNI rows are fixture values;
// neither actual transport nor an original engine actor is exercised.
static void OrdinaryCommittedGuestPadRounds(){
    using namespace blackcoop;
    using namespace bo_bridge;
    using Clock=std::chrono::steady_clock;
    using namespace std::chrono;
    for(uint8_t count=2;count<=4;++count){
        HostMissionBarrier host;
        std::array<GuestMissionBarrier,3> guests{};
        std::array<GuestCommittedPadReader,3> readers{};
        std::array<OriginalLocalPadTap,3> taps{};
        std::array<OriginalGuestLaunchMatchKey,3> keys{};
        std::array<OriginalLocalPadFrame,3> samples{};
        std::array<uint32_t,3> sequence{};
        OriginalHostHumanInbox inbox;
        HostCommittedControlConsumer hostControls;
        HostControlTransitionFrame frame{};
        const uint8_t mask=uint8_t((1u<<count)-1);
        MissionTicket ticket{102,99,0,1,913,mask},committed{};
        uint64_t now=3000,generation=1;
        uint32_t episode=210;
        for(uint8_t i=0;i<count-1;++i){
            auto& key=keys[i];
            key.originalEpisode=200+i;key.sceneEpoch=913;key.rosterRevision=17;
            key.tokenLo=99;key.stage=1;key.selfSlot=i+2;key.participants=mask;
            auto& pad=samples[i];pad.connected=true;
            pad.lx=int16_t(9000+1000*i);pad.ly=int16_t(-10000-1000*i);
            pad.rx=int16_t(1200+100*i);pad.ry=int16_t(-1300-100*i);
            pad.a=i%2?255:0;pad.rightTrigger=i%2?0:255;
        }
        auto clock=[&]{return Clock::time_point{milliseconds(now)};};
        auto read=[&](uint8_t i){
            return readers[i].Read(guests[i],ticket,taps[i],true,keys[i],
                uint32_t(500+i),now);
        };
        auto captureAll=[&]{
            for(uint8_t i=0;i<count-1;++i)taps[i].Capture(samples[i],now);
        };
        auto publish=[&](uint8_t expected){
            std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> rows{};
            const int32_t prefix[]={int32_t(episode),int32_t(ticket.mission),
                int32_t(ticket.stage),17,0,int32_t(ticket.nonce),mask,
                102,22,33,44,int32_t(ticket.scene_epoch),0};
            size_t at=0;for(auto value:prefix)rows[at++]=value;
            int32_t n=0;uint8_t actual=0;
            for(uint8_t i=0;i<count-1;++i){
                const auto report=read(i);
                if(!report)continue;
                actual|=uint8_t(1u<<(i+1));
                assert(report->connected&&report->ageMs<=250);
                const auto cmd=QuantizeOriginalGuestPad(true,report->lx,report->ly,
                    report->a,report->rightTrigger);
                const int32_t row[]={i+2,int32_t(++sequence[i]),cmd.moveX,cmd.moveY,
                    int32_t(1000*(i+2)),(cmd.fire?1:0)|(cmd.jump?2:0),
                    report->rx,report->ry,250-int32_t(report->ageMs)};
                for(auto value:row)rows[at++]=value;
                ++n;
            }
            assert(actual==expected);rows[12]=n;
            const auto atHost=clock();
            assert(inbox.IngestScoped(rows.data(),at,atHost,atHost,[&]{return atHost;})
                ==unsigned(n));
            assert(hostControls.Poll(host,ticket,inbox,generation,clock(),frame));
            assert(frame.available&&frame.current.freshMask==expected);
            for(uint8_t i=0;i<count-1;++i){
                const auto& row=frame.current.remote[i];
                if(!(expected&(1u<<(i+1)))){assert(!row.sequence);continue;}
                const auto& pad=samples[i];
                const auto cmd=QuantizeOriginalGuestPad(true,pad.lx,pad.ly,pad.a,pad.rightTrigger);
                assert(row.peer==i+2&&row.sequence==sequence[i]&&
                    row.x==cmd.moveX&&row.y==cmd.moveY&&row.lookX==pad.rx&&
                    row.lookY==pad.ry&&row.flags==((cmd.fire?1:0)|(cmd.jump?2:0)));
            }
        };
        auto ready=[&]{
            assert(host.Ready(ticket,1,ticket.scene_epoch,true));
            for(uint8_t i=0;i<count-1;++i){
                assert(guests[i].MarkActuallyLoaded(ticket.mission,ticket.stage,ticket.scene_epoch));
                assert(host.Ready(ticket,i+2,ticket.scene_epoch,true));
            }
            assert(host.Commit(committed)&&committed==ticket);
        };
        assert(host.Prepare(ticket,true));
        for(uint8_t i=0;i<count-1;++i)
            assert(guests[i].AcceptPrepare(ticket,i+2,true));
        captureAll();
        for(uint8_t i=0;i<count-1;++i)assert(!read(i));
        ready();
        // Host has committed, but the guests receive COMMIT independently.
        publish(0);
        uint8_t active=0;
        for(uint8_t i=0;i<count-1;++i){
            assert(guests[i].AcceptCommit(committed,true));
            assert(!read(i)); // held pre-COMMIT capture is not reused
            now+=10;captureAll();active|=uint8_t(1u<<(i+1));
            publish(active);
        }
        assert(active==uint8_t(mask&~1u));
        const auto retained=frame;
        // All committed guests can independently release/resume. A fresh
        // connected neutral report is distinct from an absent report.
        now+=10;samples[0]={};samples[0].connected=true;captureAll();
        publish(active);assert(!frame.current.remote[0].flags&&!frame.current.remote[0].x);
        for(uint8_t i=1;i<count-1;++i)assert(frame.current.remote[i].x!=0);
        const auto previous=ticket;
        const MissionTicket next{102,100,0,2,914,mask};
        assert(host.PrepareNext(previous,next,true,true));
        for(uint8_t i=0;i<count-1;++i)
            assert(guests[i].AcceptNextPrepare(previous,next,true));
        assert(hostControls.Poll(host,ticket,inbox,generation,clock(),frame)&&!frame.available);
        ticket=next;++episode;++generation;sequence={};
        for(uint8_t i=0;i<count-1;++i){
            ++keys[i].originalEpisode;++keys[i].sceneEpoch;
            ++keys[i].tokenLo;++keys[i].stage;
        }
        // Deliberately skip loading reads; a new stage with fresh COMMIT
        // still needs a new original capture after qualification.
        now+=10;captureAll();ready();
        for(uint8_t i=0;i<count-1;++i){
            assert(guests[i].AcceptCommit(committed,true));assert(!read(i));
        }
        now+=10;samples[0].lx=-16000;samples[0].a=255;
        captureAll();publish(active);
        assert(frame.replaceAll&&frame.current.epoch==914&&
            frame.current.remote[0].sequence==1&&frame.current.remote[0].flags==2);
        // Preserve the original local 250ms capture budget exactly.
        now+=250;
        for(uint8_t i=0;i<count-1;++i){
            const auto report=read(i);assert(report&&report->ageMs==250);
        }
        ++now;for(uint8_t i=0;i<count-1;++i)assert(!read(i));
        assert(retained.current.epoch==913&&retained.current.remote[0].flags==1);
    }
    std::cout<<"ORIGINAL_COMMITTED_GUEST_PAD_ROUNDS_PASS staggered COMMIT, fresh post-qualification captures, independent releases, next-stage input and original capture age; staged only\n";
}

int main(){
    TestCommittedDisplaySupersededNpcBeforeApply();
    TestCommittedDisplayBeforeRefilledObjectApplication();
    TestCommittedDisplayObjectiveGapDuringObjectBacklog();
    TestCommittedDisplayObjectGenerationRecovery();
    TestCommittedDisplayNpcGenerationRecheckRecovery();
    TestCommittedDisplaySameNpcFrameIdentityRecovery();
    TestCommittedDisplaySkippedEmptyNpcFrame();
    TestCommittedDisplayDuringNpcTableReplacement();
    TestCanonicalRetirePendingStageTail();
    TestCanonicalApplyCommittedStageSuccessor();
    TestCanonicalPartReceiptBetweenBatches();
    TestCanonicalPartReceiptAgeContinuity();
    TestCanonicalPartReceiptBehindObject();
    TestCanonicalPartReceiptDuringNpcWait();
    TestCanonicalDistinctPropReceipts();
    TestCanonicalRepeatedObjectIdentity();
    TestCommittedDisplayWhileObjectWaits();
    TestCanonicalSameTickObjectFifo();
    OrdinaryCommittedHostScheduledPadRounds();
    OrdinaryCommittedHostPadBatch();
    OrdinaryCommittedHostGameplayInputObservation();
    OrdinaryCommittedBodyDisplayTransitions();
    OrdinaryCommittedBodyMotionThresholds();
    OrdinaryCommittedGuestPresentation();
    OrdinaryCommittedReciprocalPuppetValues();
    OrdinaryCommittedGuestPuppetValues();
    OrdinaryCommittedTeamRoundTrip();
    OrdinaryCommittedGuestPadRounds();
    OrdinaryGuestAbsoluteDisplayInstallation();
    OrdinaryGuestCommittedDisplayLoop();
    OrdinaryCommittedObjectivePublication();
    OrdinaryHostCommittedControls();
    OrdinaryGuestCommittedDisplay();
    OrdinaryGuestDisplayContinuity();
    OrdinaryUnifiedGuestDisplay();
    OrdinaryGuestBattleDisplayConsumer();
    OrdinaryGuestObjectiveDisplayConsumer();
    OrdinaryGuestScenePresentationLifecycle();
    OrdinaryGuestTeamSceneView();
    OrdinaryGuestBattleView();
    OrdinaryTeamContinuation();
    OrdinaryTeamProgress();
    OrdinaryObjectiveDisplayUpdates();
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
