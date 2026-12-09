// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Offline JVM JNI input fixture. No Android, TLS connection, or engine IO.
#include "../bridge/host_control_frame.hpp"
#include "guest_committed_pad.hpp"
#include "host_committed_control.hpp"
#include "sparse_host_pad_scheduler_fixture.hpp"
#include "guest_committed_pose_ingress.hpp"
#include "guest_committed_puppet_values.hpp"
#include "guest_committed_display_sampler.hpp"
#include "guest_committed_independent_presentation.hpp"
#include "committed_body_display_consumer.hpp"
#include "committed_body_motion_display.hpp"
#include "guest_team_battle_view.hpp"
#include "guest_committed_presentation.hpp"
#include "host_committed_objective.hpp"
#include "../room_network/room_original_eye_contract.hpp"
#include "../room_network/room_original_authorized_part_adapter.hpp"
#include <bit>
#include <jni.h>
#include <array>
#include <cassert>
#include <chrono>
#include <vector>

namespace {
using namespace blackcoop;
using namespace bo_bridge;
using Clock=std::chrono::steady_clock;
using std::chrono::milliseconds;
struct Stream {
    OriginalHostHumanInbox inbox;
    int stage=0,sequence=0;
};
// The owner thread and each room's inbox persist across both stages.
std::array<Stream,5> streams{};
struct GuestStream {
    bo_story::GuestMissionBarrier mission;
    bo_story::GuestCommittedPadReader reader;
    OriginalLocalPadTap tap;
    bo_story::MissionTicket ticket{};
    OriginalGuestLaunchMatchKey key{};
    uint32_t world=0;
    int sequence=0;
};
// Separate original-local capture and lifecycle state for each guest.
std::array<GuestStream,25> guests{};
struct SparseStream {
    bo_story::HostMissionBarrier mission;
    bo_story::HostCommittedControlConsumer controls;
    OriginalHostHumanInbox inbox;
    bo_story::SparseHostPadSchedulerFixture scheduler,successorScheduler,restartScheduler;
    int nextPoll=0;
    uint32_t successorInputPoll=0,restartInputPoll=0;
    std::array<unsigned,6> hostRetirement{};
    uint32_t objectiveCaptures=0,npcCaptures=0,successorNpcCaptures=0,restartNpcCaptures=0,propCaptures=0;
    bool restartObjectiveCaptured=false,restartObjectiveUpdateCaptured=false,restartPartCaptured=false,restartSecondPartCaptured=false,restartGapPartCaptured=false;
    unsigned restartRecoveryCapture=0,restartResumedInputPoll=0,restartOrdinaryInputPoll=0,restartStaggeredInputPoll=0,restartStationaryLookActionsPoll=0,restartOrthogonalPadSwitchPoll=0,restartIndependentActionReleasePoll=0,restartInterleavedFreshPadReportsPoll=0,restartHeldPadRefreshPoll=0,restartIndependentLookRecenterPoll=0,restartAnalogActionThresholdPoll=0,restartAxisBoundaryPoll=0,restartLookRangePoll=0,restartSameMillisecondPoll=0,restartQueuedPadPoll=0,restartMotionAgeSplitPoll=0,restartPollLimitPoll=0,restartControlSourceSwitchPoll=0,restartSchedulerSkipPoll=0,restartSchedulerHostObjectiveCaptures=0,restartSchedulerHostNpcCaptures=0,restartSchedulerAfterEventsPoll=0,restartSchedulerMotionNextPoll=0;
    bool restartGapObjectiveCaptured=false,restartFourthPartCaptured=false,restartLateObjectiveCaptured=false;
};
std::array<SparseStream,5> sparse{};
// Test-only local prop storage. The authored key, local generation,
// handles and before state are independent of the incoming wire frame.
// This is not an original engine provider or an authority from Java TLS.
// Bounded fixture-owned byte storage, not process/engine memory.
struct SparsePropMemory {
    std::vector<uint8_t> bytes;
    bool Contains(uint32_t address,uint32_t size)const noexcept{
        return address>=0x10000u&&size&&uint64_t(address)+size<=bytes.size();
    }
    uint8_t Read8(uint32_t address)const noexcept{
        assert(Contains(address,1));return bytes[address];
    }
    uint16_t Read16(uint32_t address)const noexcept{
        return uint16_t(Read8(address))|(uint16_t(Read8(address+1))<<8);
    }
    uint32_t Read32(uint32_t address)const noexcept{
        return uint32_t(Read16(address))|(uint32_t(Read16(address+2))<<16);
    }
    void Write32(uint32_t address,uint32_t value)noexcept{
        assert(Contains(address,4));
        for(unsigned i=0;i<4;++i)bytes[address+i]=uint8_t(value>>(8*i));
    }
};
struct SparsePartIO {
    OriginalGuestLaunchMatchKey scope{};
    OriginalUnitPropKey authored{},neighbor{};
    OriginalUnitPropPartSample sample{};
    OriginalGuestLocalPartReceipts receipts;
    OriginalHostPropSourceScope source{};
    SparsePropMemory memory;
    OriginalUnitPublicationActivity publication{true};
    uint32_t unit=0,objects=0;
    uint64_t scene=0,now=0;
    unsigned writes=0,observations=0,confirmations=0,publications=0,leasedWrites=0;
    bool available=false;
    unsigned secondWriteBaseline=0;
    void Begin(const OriginalGuestLaunchMatchKey& key,uint64_t nativeScene,
               bool next,uint32_t self){
        scope=key;scene=nativeScene;
        writes=observations=confirmations=publications=leasedWrites=0;available=false;
        secondWriteBaseline=0;
        const bool restart=key.level==1&&key.stage==0;
        const uint32_t world=(restart?0x200000u:next?0x180000u:0x100000u)+self*0x10000u;
        source={key.originalEpisode,world,key.level,key.stage,{}};
        authored={key.level,key.stage,restart?12u:next?9u:7u,20,restart?16u:14u};
        // Same authored identity may be in different local packed slots.
        const bool first=((self+key.stage)&1u)!=0;
        neighbor={authored.level,authored.stage,authored.unitIndex,20,first?17u:3u};
        unit=world+(next?0x49D0u:0x5250u);objects=world+0x8000u;
        const uint32_t header=world+0x9000u,table=header+0x100u;
        const auto previousGeneration=publication.Generation();
        {
        const OriginalUnitPublicationActivity::Mutation replacing(publication);
        assert(!publication.Generation());
        memory.bytes.assign(0x300000u,0);
        auto set=[&](uint32_t addr,uint32_t value){memory.Write32(addr,value);};
        set(unit_observation::kWorldRoot,world);
        set(world+0x5AE0u,0x1Cu);set(world+0x5AE4u,0x1Du);
        set(world+0x5AECu,uint32_t(key.level)|(uint32_t(key.stage)<<8));
        set(unit,0x1Cu);set(unit+4,authored.unitIndex);set(unit+8,authored.unitIndex);
        set(unit+0xCu,header);set(unit+0x1Cu,objects);set(unit+0x34u,2);
        // Unit remains unlinked until the later ordinary publication.
        set(header,24);set(header+0x90u,20u<<16);set(header+0x2Cu,table);
        set(world+0x5CB4u,objects);
        for(uint32_t i=0;i<2;++i){
            const bool target=i==(first?0u:1u);
            const uint32_t object=objects+i*0x200u;
            const uint32_t row=table+(target?authored.ordinal:neighbor.ordinal)*0x50u;
            const uint32_t parts=world+0xB000u+i*0x40u;
            const uint32_t count=target?(restart?4u:next?3u:2u):1u;
            const uint8_t index=uint8_t(target?(restart?2:next?0:1):0);
            const uint32_t hp=target?(restart?0x40400000u:next?0x40000000u:0x3f800000u):0x40400000u;
            const uint32_t definition=target?(restart?12u:next?8u:3u):77u;
            set(object,0x28ED98u);set(object+0xC4u,4);
            set(object+0x114u,row);set(object+0xB0u,i?0:objects+0x200u);
            // Deliberately equal selector pairs, not identity.
            set(row+0x48u,9);set(object+8u,9);
            set(row+0x4Cu,5);set(object+0xCu,5);
            set(object+0x1A0u,parts);set(object+0x1F4u,count<<8);
            set(parts+uint32_t(index)*0xCu,hp);
            set(parts+uint32_t(index)*0xCu+4u,definition);
            if(target&&restart){
                set(parts,0x40A00000u);set(parts+4u,21u);
                set(parts+0xCu,0x40800000u);set(parts+0xCu+4u,33u);
                // Independent fourth authored endpoint for the later mixed fixture.
                set(parts+3u*0xCu,0x40C00000u);set(parts+3u*0xCu+4u,44u);
            }
            if(target)sample={{unit,object,row,0},parts+uint32_t(index)*0xCu,
                definition,hp,index,uint8_t(count)};
        }
        }
        sample.prop.generation=publication.Generation();
        assert(previousGeneration&&sample.prop.generation==previousGeneration+1u);
    }
    uint64_t OriginalScene()const noexcept{return scene;}
    bool CurrentOriginalPartEvent(const OriginalGuestLaunchMatchKey& key,
                                  const OriginalHostObjectEvent& event)const noexcept{
        OriginalUnitPropKey identity{};
        const bool restart=scope.level==1&&scope.stage==0;
        return scene&&SameOriginalGuestCanonicalScope(scope,key)&&
            event.sequence==(restart?(sample.partIndex==1?6u:sample.partIndex==0?5u:4u):scope.stage==1?2u:1u)&&
            event.tick==(restart?(sample.partIndex==1?6u:5u):event.sequence)&&
            MatchOriginalHostPartDepletion(event,key,identity)&&identity==authored;
    }
    bool SampleOriginalPart(const OriginalUnitPropKey& key,uint8_t index,
                            OriginalUnitPropPartSample& out)const noexcept{
        const auto liveGeneration=[&](uint32_t world,uint32_t candidate)noexcept{
            return world==source.world&&candidate==unit?publication.Generation():0u;
        };
        return SampleOriginalUnitPropPart(memory,liveGeneration,source.world,key,index,out);
    }
    bool Publish()noexcept{
        if(available)return false;
        const auto previous=sample;
        {
            const OriginalUnitPublicationActivity::Mutation linking(publication);
            assert(!publication.Generation());
            memory.Write32(unit+0x38u,1);
            OriginalUnitPropPartSample blocked{};
            assert(!SampleOriginalPart(authored,previous.partIndex,blocked));
        }
        OriginalUnitPropPartSample resolved{};
        if(!SampleOriginalPart(authored,previous.partIndex,resolved)||
           resolved.prop.generation!=previous.prop.generation+1u)return false;
        auto expected=previous;expected.prop.generation=resolved.prop.generation;
        if(resolved!=expected)return false;
        sample=resolved;available=true;++publications;return true;
    }
    // Only fixture bytes are modified. Re-resolve and read back the actual
    // sampled endpoint rather than manufacturing the return value.
    void WriteEndpoint(const OriginalUnitPropPartSample& live)noexcept{
        assert(live==sample);
        memory.Write32(live.part,0);memory.Write32(live.part+4u,UINT32_MAX);
    }
    bool ObserveNatural()noexcept{
        if(!available||writes||observations||now<2)return false;
        OriginalUnitPropPartSample before{},after{};
        if(!SampleOriginalPart(authored,sample.partIndex,before)||before!=sample)return false;
        WriteEndpoint(before);
        if(!SampleOriginalPart(authored,before.partIndex,after)||
           !receipts.Record(scope,source,source,authored,before,after,
                            after.prop.generation,now-1u))return false;
        sample=after;++observations;return true;
    }
    bool ConfirmNaturallyDepletedPart(const OriginalGuestLaunchMatchKey& match,
        const OriginalHostObjectEvent& event,const OriginalUnitPropKey& key,
        const OriginalUnitPropPartSample& live)noexcept{
        if(!available||!receipts.Consume(match,source.world,source.boundaries,
            sample.prop.generation,now,event,key,live))return false;
        ++confirmations;return true;
    }
    bool DepleteOriginalPart(const OriginalUnitPropKey& key,
                            const OriginalUnitPropPartSample& before){
        // Same existing serialized publication lease covers only fixture
        // sample/write/readback; authority remains outside the lease.
        if(!publication.TryWithGeneration(before.prop.generation,[&]{
            const auto current=[&]()noexcept{return available&&scene&&key==authored&&
                publication.Generation()==before.prop.generation;};
            const auto read=[&](OriginalUnitPropPartSample& out)noexcept{
                return SampleOriginalPart(key,before.partIndex,out);};
            if(!RunOriginalPartDepletionWithLocalScope(before,current,read,
                [&](const OriginalUnitPropPartSample& live){
                    const unsigned expectedWrites=scope.level==1&&scope.stage==0&&sample.partIndex!=2?
                        secondWriteBaseline:0u;
                    assert(live==sample&&writes==expectedWrites);++writes;WriteEndpoint(live);
                }))return false;
            return read(sample)&&IsOriginalPartDepletion(before,sample);
        }))return false;
        ++leasedWrites;return true;
    }
};
// The two host observations use the same detached publication and bytes.
std::array<SparsePartIO,5> restartHostPartSources{};
// Independent, fixture-only local appearance lane. Its pool and pinned
// assignment are not shared with the baseline display.
struct SparseAppearanceLane {
    OriginalPuppetCanonicalPoseGate gate;
    bo_story::CommittedBodyMotionDisplay motion;
    bo_story::GuestCommittedDisplaySampler sampler;
    uint64_t previousReceipt=0;
    OriginalBotLookPlan plan{};
    std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
    std::array<uint64_t,5> generations{};
    OriginalBotSlotSource spare{};
    void Begin(const bo_story::MissionTicket& ticket,uint8_t self){
        pool={};plan={};previousReceipt=0;
        const bool next=ticket.stage==2;
        pool[8]={uint32_t((next?800:700)+self),201,202,203,204};
        for(uint8_t i=0;i<3;++i)
            pool[30-i]={0,0,uint32_t(50+i),uint32_t(60+i),uint32_t(70+i)};
        const uint64_t base=next?400u:300u;
        generations={0,base+1,base+2,base+3,base+4};
        OriginalBotPuppetPlanner planner;
        assert(planner.Bind(ticket.scene_epoch,self,ticket.participants,true,true));
        assert(planner.Plan(pool,generations,plan));
        assert(gate.Arm(ticket.scene_epoch,ticket.nonce,self,ticket.participants,true,true));
        spare=pool[plan.remotes[0].emptyOriginalCharacterSlot];
    }
};

 // Local synthetic identity and readback storage. Numeric handles never
 // address engine memory. Publication of an independent local identity
 // is separate from acceptance of the host NPC packet.
struct SparseNpcApplicationIO {
    struct Local {
        uint32_t actor=0;
        uint64_t generation=0;
        OriginalNpcValue value{};
        unsigned writes=0;
        bool operator==(const Local&)const noexcept=default;
    };
    uint64_t scene=0;
    std::array<Local,32> locals{};
    unsigned writes=0,verifications=0,objectCalls=0;
    void Publish(uint8_t slot,uint8_t self){
        assert(slot<locals.size()&&!locals[slot].actor);
        locals[slot]={0x700000u+uint32_t(self)*0x10000u+uint32_t(slot)*0x100u,
            uint64_t(100+slot+10*self),{slot,0,11*slot,-17*slot,23*slot,9000-slot},0};
    }
    uint64_t OriginalScene()const noexcept{return scene;}
    bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation)const noexcept{
        if(slot>=locals.size()||!locals[slot].actor)return false;
        actor=locals[slot].actor;generation=locals[slot].generation;return true;
    }
    bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const noexcept{
        return slot<locals.size()&&actor&&generation&&locals[slot].actor==actor&&
            locals[slot].generation==generation;
    }
    bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        if(value.slot>=locals.size()||!actor||locals[value.slot].actor!=actor)return false;
        auto& local=locals[value.slot];local.value=value;++local.writes;++writes;return true;
    }
    bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        ++verifications;
        return value.slot<locals.size()&&locals[value.slot].actor==actor&&
            locals[value.slot].value==value;
    }
    // This lane expects the already drained ordered object inbox. These
    // methods deliberately fail if any unexpected object callback occurs.
    bool ResolveOriginalObject(uint64_t,uint8_t,uint32_t&,uint64_t&)noexcept{++objectCalls;return false;}
    bool StillOwnsOriginalObject(uint64_t,uint8_t,uint32_t,uint64_t)noexcept{++objectCalls;return false;}
    bool ApplyOriginalHostState(uint32_t,uint8_t,uint8_t)noexcept{++objectCalls;return false;}
    bool VerifyOriginalHostState(uint32_t,uint8_t,uint8_t)noexcept{++objectCalls;return false;}
};

// Separate, independently published local object identities. All handles
// refer to fixture records only. The older NPC-only lane remains unchanged.
struct SparseCanonicalObjectState {
    struct Local {
        uint64_t key=0,generation=0;
        uint32_t actor=0;
        uint8_t kind=0,state=0;
        unsigned writes=0;
        bool operator==(const Local&)const noexcept=default;
    };
    std::array<Local,7> locals{};
    unsigned writes=0,verifications=0,resolves=0;
    static uint64_t Key(unsigned i)noexcept{return (uint64_t(14)<<32)|(0x80000100u+i);}
    static uint8_t Kind(unsigned i)noexcept{
        constexpr std::array<uint8_t,7> kinds{2,1,3,2,1,3,2};
        return kinds[i];
    }
    void Publish(unsigned i,uint8_t self){
        assert(i<locals.size()&&!locals[i].actor);
        locals[i]={Key(i),uint64_t(400+10*self+i),0x900000u+uint32_t(self)*0x10000u+i*0x100u,
            Kind(i),0,0};
    }
};
struct SparseCanonicalObjectIO {
    SparseNpcApplicationIO& npc;
    SparseCanonicalObjectState& objects;
    uint64_t OriginalScene()const noexcept{return npc.OriginalScene();}
    bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation)const noexcept{
        return npc.ResolveOriginalNpc(slot,actor,generation);
    }
    bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const noexcept{
        return npc.StillOwnsOriginalNpc(slot,actor,generation);
    }
    bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        return npc.ApplyOriginalNpc(actor,value);
    }
    bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        return npc.VerifyOriginalNpc(actor,value);
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        ++objects.resolves;
        assert(objects.writes<6&&key==objects.Key(objects.writes)&&kind==objects.Kind(objects.writes));
        for(const auto& row:objects.locals)if(row.actor&&row.key==key&&row.kind==kind){
            actor=row.actor;generation=row.generation;return true;
        }
        return false;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)if(actor&&generation&&row.key==key&&row.kind==kind&&
            row.actor==actor&&row.generation==generation)return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes<6);
        auto& row=objects.locals[objects.writes];
        if(!actor||row.actor!=actor||row.kind!=kind||row.writes)return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications<6);
        const auto& row=objects.locals[objects.verifications];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||row.writes!=1)return false;
        ++objects.verifications;return true;
    }
};

// Fourth part endpoint uses the existing sampled fixture and lease. Its
// separate event authority does not modify the older part lane's checks.
struct SparseFourthPartEndpoint {
    SparsePartIO& part;
    uint64_t OriginalScene()const noexcept{return part.OriginalScene();}
    bool CurrentOriginalPartEvent(const OriginalGuestLaunchMatchKey& key,
        const OriginalHostObjectEvent& event)const noexcept{
        OriginalUnitPropKey identity{};
        return part.available&&part.scene&&SameOriginalGuestCanonicalScope(part.scope,key)&&
            event.sequence==16&&event.tick==16&&event.partIndex==3&&event.partCount==4&&
            MatchOriginalHostPartDepletion(event,key,identity)&&identity==part.authored;
    }
    bool SampleOriginalPart(const OriginalUnitPropKey& key,uint8_t index,OriginalUnitPropPartSample& out)const noexcept{
        return part.SampleOriginalPart(key,index,out);
    }
    bool DepleteOriginalPart(const OriginalUnitPropKey& key,const OriginalUnitPropPartSample& before){
        return part.DepleteOriginalPart(key,before);
    }
    bool ConfirmNaturallyDepletedPart(const OriginalGuestLaunchMatchKey& key,
        const OriginalHostObjectEvent& event,const OriginalUnitPropKey& authored,
        const OriginalUnitPropPartSample& live)noexcept{
        return part.ConfirmNaturallyDepletedPart(key,event,authored,live);
    }
};
struct SparseMixedObjectState {
    std::array<SparseCanonicalObjectState::Local,5> locals{};
    unsigned writes=0,verifications=0;
    void Begin(uint8_t self){
        constexpr std::array<uint8_t,5> kinds{2,1,3,2,3};
        for(unsigned i=0;i<locals.size();++i){
            assert(!locals[i].actor);
            locals[i]={(uint64_t(15)<<32)|(0x80000200u+i),uint64_t(500+10*self+i),
                0xa00000u+uint32_t(self)*0x10000u+i*0x100u,kinds[i],0,0};
        }
    }
};
template<class PartAdapter>struct SparseMixedObjectIO {
    SparseNpcApplicationIO& npc;
    SparseMixedObjectState& objects;
    PartAdapter& part;
    uint64_t OriginalScene()const noexcept{return npc.OriginalScene();}
    bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation)const noexcept{
        return npc.ResolveOriginalNpc(slot,actor,generation);
    }
    bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const noexcept{
        return npc.StillOwnsOriginalNpc(slot,actor,generation);
    }
    bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        return npc.ApplyOriginalNpc(actor,value);
    }
    bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        return npc.VerifyOriginalNpc(actor,value);
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        assert(objects.writes<4);
        const auto& row=objects.locals[objects.writes];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)
            if(actor&&generation&&row.key==key&&row.kind==kind&&row.actor==actor&&row.generation==generation)
                return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes<4);
        auto& row=objects.locals[objects.writes];
        if(!actor||row.actor!=actor||row.kind!=kind||row.writes)return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications<4);
        const auto& row=objects.locals[objects.verifications];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||row.writes!=1)return false;
        ++objects.verifications;return true;
    }
    bool CurrentOriginalPartEvent(const OriginalGuestLaunchMatchKey& key,const OriginalHostObjectEvent& event){
        return part.CurrentOriginalPartEvent(key,event);
    }
    bool SampleOriginalPart(const OriginalUnitPropKey& key,uint8_t index,OriginalUnitPropPartSample& out){
        return part.SampleOriginalPart(key,index,out);
    }
    bool DepleteOriginalPart(const OriginalUnitPropKey& key,const OriginalUnitPropPartSample& before){
        return part.DepleteOriginalPart(key,before);
    }
    bool ConfirmNaturallyDepletedPart(const OriginalGuestLaunchMatchKey& key,
        const OriginalHostObjectEvent& event,const OriginalUnitPropKey& authored,const OriginalUnitPropPartSample& live){
        return part.ConfirmNaturallyDepletedPart(key,event,authored,live);
    }
};

// Independent ordinary object records for a later source lull. Reuse the
// existing fixture writer and verifier; check NPC completion at resolution.
struct SparseGapObjectIO : SparseCanonicalObjectIO {
    SparseGapObjectIO(SparseNpcApplicationIO& n,SparseCanonicalObjectState& o)
        :SparseCanonicalObjectIO{n,o}{}
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        ++objects.resolves;
        assert(objects.writes<5&&npc.writes==(objects.writes==4?16u:14u)&&
            npc.verifications==npc.writes);
        const auto& row=objects.locals[objects.writes];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
};

// Ordinary confirmed fixture object state followed by a new valid NPC
// receipt. Only source acceptance is modeled at the callback boundary;
// no recursive coordinator or FIFO call and no engine callback.
template<class Advance>struct SparseAdvancingObjectIO : SparseCanonicalObjectIO {
    Advance& advance;
    unsigned trigger,requiredNpcWrites;
    SparseAdvancingObjectIO(SparseNpcApplicationIO& n,SparseCanonicalObjectState& o,
        Advance& a,unsigned t,unsigned required)
        :SparseCanonicalObjectIO{n,o},advance(a),trigger(t),requiredNpcWrites(required){}
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        ++objects.resolves;
        assert(objects.writes<3&&npc.writes==requiredNpcWrites&&npc.verifications==npc.writes);
        const auto& row=objects.locals[objects.writes];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state){
        if(!SparseCanonicalObjectIO::VerifyOriginalHostState(actor,kind,state))return false;
        if(objects.verifications==trigger)advance();
        return true;
    }
};

// Observe the existing batch's full preflight and ordered callbacks.
// All local records and numeric actors are owned solely by this fixture.
struct SparseFullNpcIO {
    SparseNpcApplicationIO& npc;
    unsigned resolves=0,writes=0,verifications=0;
    uint64_t OriginalScene()const noexcept{return npc.OriginalScene();}
    bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation)noexcept{
        assert(resolves<32&&slot==resolves);
        ++resolves;return npc.ResolveOriginalNpc(slot,actor,generation);
    }
    bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const noexcept{
        return npc.StillOwnsOriginalNpc(slot,actor,generation);
    }
    bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        assert(resolves==32&&writes<32&&value.slot==writes&&verifications==writes);
        if(!npc.ApplyOriginalNpc(actor,value))return false;
        ++writes;return true;
    }
    bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        assert(verifications<32&&value.slot==verifications&&writes==verifications+1);
        if(!npc.VerifyOriginalNpc(actor,value))return false;
        ++verifications;return true;
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        return npc.ResolveOriginalObject(key,kind,actor,generation);
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)noexcept{
        return npc.StillOwnsOriginalObject(key,kind,actor,generation);
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        return npc.ApplyOriginalHostState(actor,kind,state);
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        return npc.VerifyOriginalHostState(actor,kind,state);
    }
};

// Independent stable local records. Repeated events on the same key are
// distinct ordered transitions, not a new identity or an idempotence key.
struct SparseObjectRingState {
    std::array<SparseCanonicalObjectState::Local,8> locals{};
    unsigned ingested=0,writes=0,verifications=0,resolves=0;
    void Begin(uint8_t self){
        for(unsigned i=0;i<locals.size();++i){
            assert(!locals[i].actor);
            locals[i]={(uint64_t(18)<<32)|(0x80000500u+i),uint64_t(800+10*self+i),
                0xd00000u+uint32_t(self)*0x10000u+i*0x100u,2,0,0};
        }
    }
};
struct SparseObjectRingIO : SparseFullNpcIO {
    SparseObjectRingState& objects;
    SparseObjectRingIO(SparseNpcApplicationIO& n,SparseObjectRingState& o)
        :SparseFullNpcIO{n},objects(o){}
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        assert(objects.resolves==objects.writes&&objects.writes==objects.verifications&&
            objects.writes<68&&npc.writes==84&&npc.verifications==84);
        ++objects.resolves;
        const auto& row=objects.locals[objects.writes%8];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)
            if(actor&&generation&&row.key==key&&row.kind==kind&&row.actor==actor&&row.generation==generation)
                return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes<68&&objects.verifications==objects.writes);
        auto& row=objects.locals[objects.writes%8];
        const unsigned round=objects.writes/8;
        if(!actor||row.actor!=actor||row.kind!=kind||state!=1+round%2||
            row.writes!=round||row.state!=(round?1+(round-1)%2:0))return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications<68&&objects.writes==objects.verifications+1);
        const auto& row=objects.locals[objects.verifications%8];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||
            row.writes!=1+objects.verifications/8)return false;
        ++objects.verifications;return true;
    }
};

// Independent fixture adapter for the later pending-objective phase.
// Keep the earlier full-ring and empty-NPC adapters' bounds unchanged.
struct SparsePendingProgressObjectIO : SparseFullNpcIO {
    SparseObjectRingState& objects;
    const unsigned expectedNpcWrites,first,limit;
    SparsePendingProgressObjectIO(SparseNpcApplicationIO& n,SparseObjectRingState& o,
        unsigned expected,unsigned from,unsigned until)
        :SparseFullNpcIO{n},objects(o),expectedNpcWrites(expected),first(from),limit(until){
        assert(first>=73&&first<=limit&&limit<=78&&objects.writes==first&&
            objects.verifications==first&&objects.resolves==first&&
            npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        assert(objects.resolves==objects.writes&&objects.writes==objects.verifications&&
            objects.writes>=first&&objects.writes<limit&&npc.writes==expectedNpcWrites&&
            npc.verifications==expectedNpcWrites);
        ++objects.resolves;
        const auto& row=objects.locals[objects.writes%8];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)
            if(actor&&generation&&row.key==key&&row.kind==kind&&row.actor==actor&&row.generation==generation)
                return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes>=first&&objects.writes<limit&&objects.verifications==objects.writes&&
            objects.resolves==objects.writes+1&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        auto& row=objects.locals[objects.writes%8];
        const unsigned round=objects.writes/8;
        if(!actor||row.actor!=actor||row.kind!=kind||state!=1+round%2||
            row.writes!=round||row.state!=(round?1+(round-1)%2:0))return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications>=first&&objects.verifications<limit&&objects.writes==objects.verifications+1&&
            objects.resolves==objects.writes&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        const auto& row=objects.locals[objects.verifications%8];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||
            row.writes!=1+objects.verifications/8)return false;
        ++objects.verifications;return true;
    }
};

struct SparsePendingDualWorldObjectIO : SparseFullNpcIO {
    SparseObjectRingState& objects;
    const unsigned expectedNpcWrites,first,limit;
    SparsePendingDualWorldObjectIO(SparseNpcApplicationIO& n,SparseObjectRingState& o,
        unsigned expected,unsigned from,unsigned until)
        :SparseFullNpcIO{n},objects(o),expectedNpcWrites(expected),first(from),limit(until){
        assert(first>=78&&first<=limit&&limit<=83&&objects.writes==first&&
            objects.verifications==first&&objects.resolves==first&&
            npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        assert(objects.resolves==objects.writes&&objects.writes==objects.verifications&&
            objects.writes>=first&&objects.writes<limit&&npc.writes==expectedNpcWrites&&
            npc.verifications==expectedNpcWrites);
        ++objects.resolves;
        const auto& row=objects.locals[objects.writes%8];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)
            if(actor&&generation&&row.key==key&&row.kind==kind&&row.actor==actor&&row.generation==generation)
                return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes>=first&&objects.writes<limit&&objects.verifications==objects.writes&&
            objects.resolves==objects.writes+1&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        auto& row=objects.locals[objects.writes%8];
        const unsigned round=objects.writes/8;
        if(!actor||row.actor!=actor||row.kind!=kind||state!=1+round%2||
            row.writes!=round||row.state!=(round?1+(round-1)%2:0))return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications>=first&&objects.verifications<limit&&objects.writes==objects.verifications+1&&
            objects.resolves==objects.writes&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        const auto& row=objects.locals[objects.verifications%8];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||
            row.writes!=1+objects.verifications/8)return false;
        ++objects.verifications;return true;
    }
};

struct SparseNpcMembershipSuffixIO : SparseFullNpcIO {
    SparseObjectRingState& objects;
    const unsigned expectedNpcWrites,first,limit;
    SparseNpcMembershipSuffixIO(SparseNpcApplicationIO& n,SparseObjectRingState& o,
        unsigned expected,unsigned from,unsigned until)
        :SparseFullNpcIO{n},objects(o),expectedNpcWrites(expected),first(from),limit(until){
        assert(first>=83&&first<=limit&&limit<=88&&objects.writes==first&&
            objects.verifications==first&&objects.resolves==first&&
            npc.writes==expectedNpcWrites-(first==87?3u:0u)&&npc.verifications==npc.writes);
    }
    bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation)noexcept{
        constexpr std::array<uint8_t,3> members{2,17,30};
        assert(first==87&&resolves<members.size()&&slot==members[resolves]);
        ++resolves;return npc.ResolveOriginalNpc(slot,actor,generation);
    }
    bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        constexpr std::array<uint8_t,3> members{2,17,30};
        assert(first==87&&resolves==3&&writes<3&&value.slot==members[writes]&&verifications==writes);
        if(!npc.ApplyOriginalNpc(actor,value))return false;
        ++writes;return true;
    }
    bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        constexpr std::array<uint8_t,3> members{2,17,30};
        assert(first==87&&verifications<3&&value.slot==members[verifications]&&writes==verifications+1);
        if(!npc.VerifyOriginalNpc(actor,value))return false;
        ++verifications;return true;
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        assert(objects.resolves==objects.writes&&objects.writes==objects.verifications&&
            objects.writes>=first&&objects.writes<limit&&npc.writes==expectedNpcWrites&&
            npc.verifications==expectedNpcWrites);
        ++objects.resolves;
        const auto& row=objects.locals[objects.writes%8];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)
            if(actor&&generation&&row.key==key&&row.kind==kind&&row.actor==actor&&row.generation==generation)
                return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes>=first&&objects.writes<limit&&objects.verifications==objects.writes&&
            objects.resolves==objects.writes+1&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        auto& row=objects.locals[objects.writes%8];
        const unsigned round=objects.writes/8;
        if(!actor||row.actor!=actor||row.kind!=kind||state!=1+round%2||
            row.writes!=round||row.state!=(round?1+(round-1)%2:0))return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications>=first&&objects.verifications<limit&&objects.writes==objects.verifications+1&&
            objects.resolves==objects.writes&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        const auto& row=objects.locals[objects.verifications%8];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||
            row.writes!=1+objects.verifications/8)return false;
        ++objects.verifications;return true;
    }
};

struct SparseHostTurnSuffixIO : SparseFullNpcIO {
    SparseObjectRingState& objects;
    const unsigned expectedNpcWrites,first,limit;
    SparseHostTurnSuffixIO(SparseNpcApplicationIO& n,SparseObjectRingState& o,
        unsigned expected,unsigned from,unsigned until)
        :SparseFullNpcIO{n},objects(o),expectedNpcWrites(expected),first(from),limit(until){
        assert(first>=88&&first<=limit&&limit<=93&&objects.writes==first&&
            objects.verifications==first&&objects.resolves==first&&
            npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        assert(objects.resolves==objects.writes&&objects.writes==objects.verifications&&
            objects.writes>=first&&objects.writes<limit&&npc.writes==expectedNpcWrites&&
            npc.verifications==expectedNpcWrites);
        ++objects.resolves;
        const auto& row=objects.locals[objects.writes%8];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)
            if(actor&&generation&&row.key==key&&row.kind==kind&&row.actor==actor&&row.generation==generation)
                return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes>=first&&objects.writes<limit&&objects.verifications==objects.writes&&
            objects.resolves==objects.writes+1&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        auto& row=objects.locals[objects.writes%8];
        const unsigned round=objects.writes/8;
        if(!actor||row.actor!=actor||row.kind!=kind||state!=1+round%2||
            row.writes!=round||row.state!=(round?1+(round-1)%2:0))return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications>=first&&objects.verifications<limit&&objects.writes==objects.verifications+1&&
            objects.resolves==objects.writes&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        const auto& row=objects.locals[objects.verifications%8];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||
            row.writes!=1+objects.verifications/8)return false;
        ++objects.verifications;return true;
    }
};

struct SparseObjectiveCompletionBacklogIO : SparseFullNpcIO {
    SparseObjectRingState& objects;
    const unsigned expectedNpcWrites,first,limit;
    SparseObjectiveCompletionBacklogIO(SparseNpcApplicationIO& n,SparseObjectRingState& o,
        unsigned expected,unsigned from,unsigned until)
        :SparseFullNpcIO{n},objects(o),expectedNpcWrites(expected),first(from),limit(until){
        assert(first>=93&&first<=limit&&limit<=102&&objects.writes==first&&
            objects.verifications==first&&objects.resolves==first&&
            npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        assert(objects.resolves==objects.writes&&objects.writes==objects.verifications&&
            objects.writes>=first&&objects.writes<limit&&npc.writes==expectedNpcWrites&&
            npc.verifications==expectedNpcWrites);
        ++objects.resolves;
        const auto& row=objects.locals[objects.writes%8];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)
            if(actor&&generation&&row.key==key&&row.kind==kind&&row.actor==actor&&row.generation==generation)
                return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes>=first&&objects.writes<limit&&objects.verifications==objects.writes&&
            objects.resolves==objects.writes+1&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        auto& row=objects.locals[objects.writes%8];
        const unsigned round=objects.writes/8;
        if(!actor||row.actor!=actor||row.kind!=kind||state!=1+round%2||
            row.writes!=round||row.state!=(round?1+(round-1)%2:0))return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications>=first&&objects.verifications<limit&&objects.writes==objects.verifications+1&&
            objects.resolves==objects.writes&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        const auto& row=objects.locals[objects.verifications%8];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||
            row.writes!=1+objects.verifications/8)return false;
        ++objects.verifications;return true;
    }
};

struct SparseFullNpcCompletionBacklogIO : SparseFullNpcIO {
    SparseObjectRingState& objects;
    const unsigned expectedNpcWrites,first,limit;
    SparseFullNpcCompletionBacklogIO(SparseNpcApplicationIO& n,SparseObjectRingState& o,
        unsigned expected,unsigned from,unsigned until)
        :SparseFullNpcIO{n},objects(o),expectedNpcWrites(expected),first(from),limit(until){
        assert(first>=102&&first<=limit&&limit<=111&&objects.writes==first&&
            objects.verifications==first&&objects.resolves==first&&
            npc.writes==expectedNpcWrites-(first==106?32u:0u)&&npc.verifications==npc.writes);
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        assert(objects.resolves==objects.writes&&objects.writes==objects.verifications&&
            objects.writes>=first&&objects.writes<limit&&npc.writes==expectedNpcWrites&&
            npc.verifications==expectedNpcWrites);
        ++objects.resolves;
        const auto& row=objects.locals[objects.writes%8];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)
            if(actor&&generation&&row.key==key&&row.kind==kind&&row.actor==actor&&row.generation==generation)
                return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes>=first&&objects.writes<limit&&objects.verifications==objects.writes&&
            objects.resolves==objects.writes+1&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        auto& row=objects.locals[objects.writes%8];
        const unsigned round=objects.writes/8;
        if(!actor||row.actor!=actor||row.kind!=kind||state!=1+round%2||
            row.writes!=round||row.state!=(round?1+(round-1)%2:0))return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications>=first&&objects.verifications<limit&&objects.writes==objects.verifications+1&&
            objects.resolves==objects.writes&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        const auto& row=objects.locals[objects.verifications%8];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||
            row.writes!=1+objects.verifications/8)return false;
        ++objects.verifications;return true;
    }
};

struct SparseSimultaneousGuestMotionBacklogIO : SparseFullNpcIO {
    SparseObjectRingState& objects;
    const unsigned expectedNpcWrites,first,limit;
    SparseSimultaneousGuestMotionBacklogIO(SparseNpcApplicationIO& n,SparseObjectRingState& o,
        unsigned expected,unsigned from,unsigned until)
        :SparseFullNpcIO{n},objects(o),expectedNpcWrites(expected),first(from),limit(until){
        assert(first>=111&&first<=limit&&limit<=120&&objects.writes==first&&
            objects.verifications==first&&objects.resolves==first&&
            npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        assert(objects.resolves==objects.writes&&objects.writes==objects.verifications&&
            objects.writes>=first&&objects.writes<limit&&npc.writes==expectedNpcWrites&&
            npc.verifications==expectedNpcWrites);
        ++objects.resolves;
        const auto& row=objects.locals[objects.writes%8];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)
            if(actor&&generation&&row.key==key&&row.kind==kind&&row.actor==actor&&row.generation==generation)
                return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes>=first&&objects.writes<limit&&objects.verifications==objects.writes&&
            objects.resolves==objects.writes+1&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        auto& row=objects.locals[objects.writes%8];
        const unsigned round=objects.writes/8;
        if(!actor||row.actor!=actor||row.kind!=kind||state!=1+round%2||
            row.writes!=round||row.state!=(round?1+(round-1)%2:0))return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications>=first&&objects.verifications<limit&&objects.writes==objects.verifications+1&&
            objects.resolves==objects.writes&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        const auto& row=objects.locals[objects.verifications%8];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||
            row.writes!=1+objects.verifications/8)return false;
        ++objects.verifications;return true;
    }
};

// Independent fixture adapter; previous event bounds remain unchanged.
struct SparseSchedulerObjectSuffixIO : SparseFullNpcIO {
    SparseObjectRingState& objects;
    const unsigned expectedNpcWrites,first,limit;
    SparseSchedulerObjectSuffixIO(SparseNpcApplicationIO& n,SparseObjectRingState& o,
        unsigned expected,unsigned from,unsigned until)
        :SparseFullNpcIO{n},objects(o),expectedNpcWrites(expected),first(from),limit(until){
        assert(first>=120&&first<=limit&&limit<=125&&objects.writes==first&&
            objects.verifications==first&&objects.resolves==first&&
            npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        assert(objects.resolves==objects.writes&&objects.writes==objects.verifications&&
            objects.writes>=first&&objects.writes<limit&&npc.writes==expectedNpcWrites&&
            npc.verifications==expectedNpcWrites);
        ++objects.resolves;
        const auto& row=objects.locals[objects.writes%8];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)
            if(actor&&generation&&row.key==key&&row.kind==kind&&row.actor==actor&&row.generation==generation)
                return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes>=first&&objects.writes<limit&&objects.verifications==objects.writes&&
            objects.resolves==objects.writes+1&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        auto& row=objects.locals[objects.writes%8];
        const unsigned round=objects.writes/8;
        if(!actor||row.actor!=actor||row.kind!=kind||state!=1+round%2||
            row.writes!=round||row.state!=(round?1+(round-1)%2:0))return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications>=first&&objects.verifications<limit&&objects.writes==objects.verifications+1&&
            objects.resolves==objects.writes&&npc.writes==expectedNpcWrites&&npc.verifications==expectedNpcWrites);
        const auto& row=objects.locals[objects.verifications%8];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||
            row.writes!=1+objects.verifications/8)return false;
        ++objects.verifications;return true;
    }
};

// The same local object records continue across an empty/sparse NPC
// transition. Unlike the full-pool adapter, resolve only actual members.
struct SparseEmptyNpcObjectIO {
    SparseNpcApplicationIO& current;
    SparseObjectRingState& objects;
    unsigned expectedNpcWrites;
    SparseEmptyNpcObjectIO(SparseNpcApplicationIO& n,SparseObjectRingState& o,unsigned expected)
        :current(n),objects(o),expectedNpcWrites(expected){}
    uint64_t OriginalScene()const noexcept{return current.OriginalScene();}
    bool ResolveOriginalNpc(uint8_t slot,uint32_t& actor,uint64_t& generation)noexcept{
        assert(slot==0||slot==17||slot==31);return current.ResolveOriginalNpc(slot,actor,generation);
    }
    bool StillOwnsOriginalNpc(uint8_t slot,uint32_t actor,uint64_t generation)const noexcept{
        return current.StillOwnsOriginalNpc(slot,actor,generation);
    }
    bool ApplyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        return current.ApplyOriginalNpc(actor,value);
    }
    bool VerifyOriginalNpc(uint32_t actor,const OriginalNpcValue& value)noexcept{
        return current.VerifyOriginalNpc(actor,value);
    }
    bool ResolveOriginalObject(uint64_t key,uint8_t kind,uint32_t& actor,uint64_t& generation)noexcept{
        assert(objects.writes>=68&&objects.writes<73&&objects.resolves==objects.writes&&
            objects.verifications==objects.writes&&current.writes==expectedNpcWrites&&
            current.verifications==expectedNpcWrites);
        ++objects.resolves;
        const auto& row=objects.locals[objects.writes%8];
        if(row.key!=key||row.kind!=kind||!row.actor)return false;
        actor=row.actor;generation=row.generation;return true;
    }
    bool StillOwnsOriginalObject(uint64_t key,uint8_t kind,uint32_t actor,uint64_t generation)const noexcept{
        for(const auto& row:objects.locals)
            if(actor&&generation&&row.key==key&&row.kind==kind&&row.actor==actor&&row.generation==generation)
                return true;
        return false;
    }
    bool ApplyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.writes<73&&objects.verifications==objects.writes);
        auto& row=objects.locals[objects.writes%8];
        const unsigned round=objects.writes/8;
        if(!actor||row.actor!=actor||row.kind!=kind||state!=1+round%2||
            row.writes!=round||row.state!=1+(round-1)%2)return false;
        row.state=state;++row.writes;++objects.writes;return true;
    }
    bool VerifyOriginalHostState(uint32_t actor,uint8_t kind,uint8_t state)noexcept{
        assert(objects.verifications<73&&objects.writes==objects.verifications+1);
        const auto& row=objects.locals[objects.verifications%8];
        if(!actor||row.actor!=actor||row.kind!=kind||row.state!=state||
            row.writes!=1+objects.verifications/8)return false;
        ++objects.verifications;return true;
    }
};

// Each guest has an independent fixture receive lifetime and clock.
struct SparseGuestView {
    bo_story::GuestMissionBarrier mission;
    bo_story::GuestCommittedPadReader padReader;
    OriginalLocalPadTap padTap;
    uint32_t padPoll=0;
    uint64_t padReadAt=0;
    bo_story::GuestCommittedPresentation presentation;
    OriginalObjectiveStorySnapshot objective{};
    uint64_t objectiveSerial=0;
    uint32_t successorTick=0;
    std::array<unsigned,4> primaryRetirement{};
    std::optional<OriginalObjectiveStorySnapshot> successorObjective;
    bool successorAborted=false;
    unsigned restartPadPoll=0,restartWorldPoll=0,restartProgressPoll=0;
    unsigned restartObjectPoll=0,restartPartPoll=0,restartSecondPartPoll=0,restartRecoveryPoll=0,restartResumedPadPoll=0,restartOrdinaryPadPoll=0,restartStaggeredPadPoll=0,restartStationaryLookActionsPoll=0,restartOrthogonalPadSwitchPoll=0,restartIndependentActionReleasePoll=0,restartInterleavedFreshPadReportsPoll=0,restartHeldPadRefreshPoll=0,restartIndependentLookRecenterPoll=0,restartAnalogActionThresholdPoll=0,restartAxisBoundaryPoll=0,restartLookRangePoll=0,restartSameMillisecondPoll=0,restartQueuedPadPoll=0,restartMotionAgeSplitPoll=0,restartPollLimitPoll=0,restartControlSourceSwitchPoll=0,restartSchedulerGuestReadbackPoll=0,restartSchedulerObjectiveCompletionPoll=0,restartSchedulerSkipCapturePoll=0,restartSchedulerSkipReadbackPoll=0,restartSchedulerHostObjectiveFanoutPoll=0,restartSchedulerHostNpcFanoutPoll=0,restartSchedulerObjectSuffixPoll=0,restartSchedulerAfterEventsCapturePoll=0,restartSchedulerAfterEventsReadbackPoll=0,restartSchedulerDisplayPoll=0,restartSchedulerMotionNextCapturePoll=0,restartSchedulerMotionNextReadbackPoll=0,restartSchedulerMotionDisplayPoll=0,restartSchedulerMotionGapPoll=0,restartSchedulerNpcRolloverPoll=0,restartSchedulerDeadlinePoll=0,restartSchedulerRequalificationPoll=0;
    bo_story::GuestCommittedIndependentPresentationState restartSchedulerDeadlineSplit{};
    bo_story::GuestCommittedPresentationState restartSchedulerDeadlineUnified{};
    bool restartResumedWorld=false;
    unsigned restartGapProgressPoll=0,restartNpcOnlyPoll=0,restartNpcApplicationPoll=0,restartNpcRecoveryPoll=0;
    OriginalGuestCanonicalApplyFrame restartNpcApplication;
    SparseNpcApplicationIO restartNpcIO;
    SparseCanonicalObjectState restartCanonicalObjects;
    unsigned restartCanonicalObjectPoll=0,restartMixedObjectPoll=0;
    SparseMixedObjectState restartMixedObjects;
    unsigned restartNpcRebindPoll=0;
    std::array<SparseNpcApplicationIO::Local,2> restartRetiredNpc{};
    SparseCanonicalObjectState restartGapObjects;
    unsigned restartObjectGapPoll=0;
    SparseCanonicalObjectState restartAdvancingObjects;
    unsigned restartObjectSourceAdvancePoll=0,restartObjectSourceAdvances=0;
    unsigned restartFullNpcPoolPoll=0,restartObjectRingPoll=0;
    SparseObjectRingState restartObjectRing;
    unsigned restartEmptyNpcObjectsPoll=0,restartLateProgressPoll=0,restartLateMotionPoll=0,restartNpcGapPoll=0,restartPreviousPoseExpiryPoll=0,restartTurnInPlacePoll=0,restartSameReceiptPoll=0,restartIndividualMotionPoll=0,restartNpcAssemblyPoll=0,restartNpcConvergencePoll=0,restartObjectiveConvergencePoll=0,restartCrossSourceOrderPoll=0,restartPendingProgressEventsPoll=0,restartObjectiveStateOnlyPoll=0,restartNpcHealthOnlyPoll=0,restartStationaryHumanRefreshPoll=0,restartHumanFlagsOnlyPoll=0,restartNpcPositionOnlyPoll=0,restartStationaryNpcRefreshPoll=0,restartObjectiveCounterOnlyPoll=0,restartPendingProgressHumanPoll=0,restartPendingProgressNpcPoll=0,restartOverlappingAssembliesPoll=0,restartTripleSourceOverlapPoll=0,restartPendingDualWorldEventsPoll=0,restartNpcMembershipEventSuffixPoll=0,restartHostTurnEventSuffixPoll=0,restartObjectiveCompletionEventBacklogPoll=0,restartFullNpcCompletionEventBacklogPoll=0,restartSimultaneousGuestMotionEventBacklogPoll=0;
    bo_story::CommittedBodyDisplayConsumer restartIndividualDisplay;
    OriginalGuestHostWorldInbox restartPreviousPoseSource;
    OriginalGuestHostWorldInbox restartSchedulerDisplayPrevious;
    bo_story::GuestCommittedDisplaySampler restartSchedulerDisplaySampler;
    bo_story::CommittedBodyMotionDisplay restartSchedulerMotionDisplay;
    bo_story::BodyDisplayState restartBeforeGap{},restartAfterGap{};
    bool restartObjectRetained=false;
    std::optional<bo_story::MissionTicket> successorPrepared;
    OriginalGuestHostObjectInbox objects;
    SparsePartIO partIO;
    SparseAppearanceLane appearance;
    uint32_t objectPollStage=0,objectPollTick=0,retiredObjects=0;
    OriginalGuestHostWorldInbox players;
    OriginalGuestHostNpcInbox npcs;
    OriginalGuestCanonicalSourceBarrier barrier;
    OriginalPuppetCanonicalPoseGate gate;
    bo_story::CommittedBodyDisplayConsumer display; // separate intermittent stream
    bo_story::CommittedBodyMotionDisplay motion; // normal sparse stream
    uint64_t previousPoseReceipt=0;
    bo_story::GuestCommittedDisplaySampler sampler;
    OriginalBotLookPlan plan{};
    std::array<OriginalBotSlotSource,kOriginalBotPoolSlots> pool{};
    std::array<uint64_t,5> generations{0,11,22,33,44};
};
// A normal local resource can become occupied independently of the
// valid human/NPC/objective sources. Never rebind a poisoned gate on the
// same committed stage. The actual next PREPARE retires this test lane.
std::array<jint,15> PollSparseAppearance(SparseGuestView& stream,
    const bo_story::MissionTicket& ticket,const OriginalGuestLaunchMatchKey& key,
    uint64_t scene,const CanonicalHumanFrame& pose,uint64_t now,bool coherent,
    const OriginalObjectiveStorySnapshot* objective,const OriginalObjectiveStoryScope& scope,
    std::span<const OriginalObjectiveDescriptorId> ids,
    const bo_story::GuestCommittedIndependentPresentationState& baseline){
    auto& local=stream.appearance;
    const bool next=ticket.stage==2;
    if(pose.tick==1)local.Begin(ticket,key.selfSlot);
    const auto slot=local.plan.remotes[0].emptyOriginalCharacterSlot;
    const auto others=uint8_t(key.participants&~(1u<<(key.selfSlot-1)));
    const uint64_t lifetime=next?2u:1u;
    const uint64_t target=local.previousReceipt?
        (local.previousReceipt+pose.receiptMs)/2u:pose.receiptMs;
    bool sameSourceRetired=false;
    if(coherent){
        PuppetPoseBatch accepted{};
        if(pose.tick==3)
            assert(local.gate.Accept(local.plan,local.pool,local.generations,pose,now,accepted));
        else if(next||pose.tick<=6)
            assert(local.gate.AcceptContinuing(local.pool,local.generations,pose,now,accepted));
        else{
            if(pose.tick==7)local.pool[slot]=local.spare;
            assert(!local.gate.AcceptContinuing(local.pool,local.generations,pose,now,accepted));
        }
        if(!next&&pose.tick==6){
            // First consume the current valid presentation. The local
            // resource changes on a display poll, without a new wire tick.
            const auto before=bo_story::ReadCommittedGuestPuppetValues(stream.mission,
                ticket,key,scene,stream.barrier,stream.players,stream.npcs,
                local.gate,local.pool,local.generations,true,true,now);
            bo_story::CommittedBodyMotionDisplayState current{};
            PuppetDisplaySample sampled{};
            assert(before&&before->sourceTick==pose.tick&&
                local.motion.Poll(ticket,key.selfSlot,lifetime,key.rosterRevision,before,current)&&
                current.display.current.visibleMask==others&&!current.display.retiredMask&&
                local.sampler.Poll(stream.mission,ticket,key,scene,lifetime,stream.barrier,
                    stream.players,stream.npcs,local.gate,local.pool,local.generations,
                    true,true,target,now,sampled)&&sampled.count==before->count&&
                sampled.toTick==pose.tick);
            // Ordinary local occupation, not a malformed network frame.
            local.pool[slot].model=921;local.pool[slot].controller=922;
            sameSourceRetired=true;
        }
    }
    bo_story::GuestCommittedIndependentPresentationState observed{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,
        objective,scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,
        local.gate,local.pool,local.generations,true,true,[now]{return now;},observed));
    const bool retired=!next&&pose.tick>=6;
    assert(local.gate.Invalidated()==retired&&bool(observed.bodies)==(coherent&&!retired));
    assert(bool(observed.battle)==bool(baseline.battle)&&
        bool(observed.progress)==bool(baseline.progress));
    if(observed.battle)assert(observed.battle->humanTick==baseline.battle->humanTick&&
        observed.battle->npcTick==baseline.battle->npcTick&&
        observed.battle->allies==baseline.battle->allies&&observed.battle->npcs==baseline.battle->npcs);
    if(observed.progress)assert(observed.progress->objectives.scope==baseline.progress->objectives.scope&&
        observed.progress->objectives.values==baseline.progress->objectives.values);
    if(observed.bodies){
        assert(baseline.bodies&&observed.bodies->sourceTick==pose.tick&&
            observed.bodies->receiptMs==pose.receiptMs&&
            observed.bodies->count==baseline.bodies->count);
        for(uint8_t i=0;i<observed.bodies->count;++i){
            const auto& row=observed.bodies->humans[i];
            assert(row.id!=key.selfSlot&&row.lookSlot==8&&
                row.opaqueModel==uint32_t((next?800:700)+key.selfSlot)&&
                row.humanGeneration==(next?400u:300u)+row.id&&
                bo_story::SameBodyDisplayPose(row,baseline.bodies->humans[i]));
        }
    }
    bo_story::CommittedBodyMotionDisplayState motion{};
    PuppetDisplaySample sampled{};
    assert(local.motion.Poll(ticket,key.selfSlot,lifetime,key.rosterRevision,observed.bodies,motion));
    assert(local.sampler.Poll(stream.mission,ticket,key,scene,lifetime,stream.barrier,
        stream.players,stream.npcs,local.gate,local.pool,local.generations,true,true,target,now,sampled));
    const auto& change=motion.display;
    const bool visible=bool(observed.bodies);
    assert(change.current.visibleMask==(visible?others:0)&&
        change.retiredMask==(sameSourceRetired?others:0)&&
        change.addedMask==(pose.tick==3?others:0));
    unsigned clipRows=0,idleRows=0;
    for(uint8_t id=1;id<=4;++id){
        const bool expected=visible&&(others&(1u<<(id-1)));
        assert(bool(motion.desiredClip[id])==expected);
        if(expected){++clipRows;if(motion.desiredClip[id]==1)++idleRows;}
    }
    if(visible){
        assert(sampled.count==observed.bodies->count&&sampled.toTick==pose.tick&&
            sampled.toReceiptMs==pose.receiptMs&&sampled.story==ticket.nonce&&
            sampled.sceneEpoch==ticket.scene_epoch);
        assert(sampled.fromTick==(pose.tick==3?3u:pose.tick-1u));
        if(pose.tick==3)assert(sampled.fromReceiptMs==pose.receiptMs&&
            sampled.sampleMs==pose.receiptMs&&idleRows==clipRows);
        local.previousReceipt=pose.receiptMs;
    }else{
        assert(!sampled.count&&!sampled.fromTick&&!sampled.toTick&&!sampled.fromReceiptMs&&
            !sampled.toReceiptMs&&!sampled.sampleMs&&!clipRows);
        local.previousReceipt=0;
    }
    // Duplicate display poll: retire once and keep history hidden.
    if(sameSourceRetired){
        bo_story::CommittedBodyMotionDisplayState again{};
        PuppetDisplaySample hidden{};
        assert(local.motion.Poll(ticket,key.selfSlot,lifetime,key.rosterRevision,observed.bodies,again)&&
            !again.display.retiredMask&&!again.display.addedMask&&!again.display.current.visibleMask);
        assert(local.sampler.Poll(stream.mission,ticket,key,scene,lifetime,stream.barrier,
            stream.players,stream.npcs,local.gate,local.pool,local.generations,true,true,target,now,hidden)&&
            !hidden.count&&!hidden.fromTick&&!hidden.toTick);
    }
    return {observed.battle?observed.battle->allyCount:0,
        observed.bodies?observed.bodies->count:0,
        observed.progress?jint(observed.progress->objectives.values.size()):0,
        retired?1:0,observed.bodies?jint(observed.bodies->humans[0].humanGeneration):0,
        observed.bodies?jint(observed.bodies->sourceTick):0,
        change.current.visibleMask,change.retiredMask,change.addedMask,jint(clipRows),
        sampled.count,jint(sampled.fromTick),jint(sampled.toTick),
        pose.tick==3?jint(idleRows):0,sameSourceRetired?1:0};
}
std::array<SparseGuestView,25> sparseGuestWorlds{};
struct IntermittentGuest {
    SparseGuestView stream;
    bo_story::BodyDisplayState beforeGap{};
    uint64_t lastReceipt=0;
    unsigned step=0;
};
std::array<IntermittentGuest,5> intermittentGuests{};
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollSparseInputs(
    JNIEnv* env,jclass,jint count,jint poll,jintArray envelope,jlong queryStarted){
    if(!env||!envelope||count<2||count>4||poll<0||poll>10||
       queryStarted<=0)return nullptr;
    const jsize n=env->GetArrayLength(envelope);
    if(env->ExceptionCheck()||n<13||n>13+9*(count-1)||(n-13)%9)return nullptr;
    std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> received{};
    env->GetIntArrayRegion(envelope,0,n,received.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
    for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(received[std::size_t(i)]);
    const auto mask=uint8_t((1u<<count)-1u);
    const auto epoch=uint32_t(2310+count);
    const bo_story::MissionTicket ticket{uint64_t(301+count),uint64_t(2300+count),
        0,1,epoch,mask};
    const std::array<int32_t,13> expected{170+count,0,1,43,0,2300+count,
        mask,301+count,72,83,94,int32_t(epoch),(n-13)/9};
    for(std::size_t i=0;i<expected.size();++i)
        if(words[i]!=expected[i])return nullptr;
    auto& stream=sparse[std::size_t(count)];
    if(poll!=stream.nextPoll)return nullptr;
    if(!poll){
        // Independently supplied positive fixture mission scope.
        bo_story::MissionTicket committed{};
        assert(stream.mission.Prepare(ticket,true));
        for(uint8_t id=1;id<=uint8_t(count);++id)
            assert(stream.mission.Ready(ticket,id,epoch,true));
        assert(stream.mission.Commit(committed)&&committed==ticket);
        stream.scheduler.Initialize(ticket,uint8_t(count));
    }
    const auto at=Clock::time_point{milliseconds(queryStarted)};
    const auto acceptedAt=at+milliseconds(2);
    const auto checkedAt=at+milliseconds(3);
    const auto accepted=stream.inbox.IngestScoped(words.data(),std::size_t(n),
        acceptedAt,at,[checkedAt]()noexcept{return checkedAt;});
    if(accepted!=unsigned((n-13)/9))return nullptr;
    HostControlTransitionFrame view{};
    if(!stream.controls.Poll(stream.mission,ticket,stream.inbox,1,checkedAt,view)||
       !view.available||view.lifecycleGeneration!=1)return nullptr;
    // Exactly the accepted JNI inbox, without a separate fixture input
    // reconstruction or second ingest. Both views use the same read clock.
    const auto scheduled=stream.scheduler.Advance(stream.mission,ticket,stream.inbox,
        uint32_t(6+poll),checkedAt);
    assert(scheduled.batch.freshPeerMask==view.current.freshMask);
    ++stream.nextPoll;
    std::array<jint,247> result{};
    result[0]=view.available?1:0;result[1]=view.replaceAll?1:0;
    result[2]=view.changedMask;result[3]=view.clearedMask;
    result[4]=view.current.freshMask;result[5]=jint(view.current.epoch);
    result[6]=view.current.participants;
    std::size_t used=7;
    for(uint8_t peer=2;peer<=uint8_t(count);++peer){
        const auto& row=view.current.remote[peer-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint value:fields)result[used++]=value;
    }
    result[used++]=jint(scheduled.batch.originalFrame);
    result[used++]=scheduled.batch.reservedPeerMask;
    for(uint8_t peer=2;peer<=uint8_t(count);++peer){
        const auto& pad=scheduled.batch.ports[peer-2];
        const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),
            pad.lx,pad.ly,pad.rx,pad.ry,pad.analog[0],pad.analog[7],
            pad.yawCentiDegrees,jint(pad.epoch),scheduled.updates[peer],
            scheduled.x[peer],scheduled.y[peer],scheduled.connected[peer]};
        assert(!pad.buttons);
        for(std::size_t i=1;i<7;++i)assert(!pad.analog[i]);
        for(jint value:fields)result[used++]=value;
    }
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& projection=scheduled.views.guests[self-2];
        assert(projection.count==std::size_t(4+6*count)&&
            projection.words[2]==self&&used+projection.count<=result.size());
        for(std::size_t i=0;i<projection.count;++i)result[used++]=projection.words[i];
    }
    assert(used+scheduled.actorEvidence.size()<=result.size());
    for(unsigned value:scheduled.actorEvidence)result[used++]=jint(value);
    const auto& display=scheduled.hostDisplay;
    const auto& host=display.current;
    assert(used+12u+10u*std::size_t(count-1)<=result.size());
    const jint hostHeader[]={host.visibleMask,display.addedMask,display.retiredMask,
        display.movedMask,display.replaceAll?1:0,jint(host.sourceTick),
        jint(host.receiptMs),jint(host.localLifetime)};
    for(jint value:hostHeader)result[used++]=value;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=host.bodies[id];
        const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,
            row.blankSlot,row.lookSlot,jint(row.opaqueModel),jint(row.humanGeneration)};
        for(jint value:fields)result[used++]=value;
    }
    for(uint8_t id=1;id<=4;++id)result[used++]=jint(scheduled.hostClips[id]);
    const auto& sample=scheduled.hostSample;
    assert(used+6u+6u*sample.count<=result.size());
    const jint sampleHeader[]={jint(sample.fromTick),jint(sample.toTick),
        jint(sample.fromReceiptMs),jint(sample.toReceiptMs),jint(sample.sampleMs),sample.count};
    for(jint value:sampleHeader)result[used++]=value;
    for(uint8_t i=0;i<sample.count;++i){
        const auto& row=sample.humans[i];
        const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags};
        for(jint value:fields)result[used++]=value;
    }
    // Preserve the accepted detached publication's own source clock and
    // scope across JNI, rather than deriving them from display receipts.
    const auto& publication=scheduled.publication;
    const auto& scope=publication.views.ticket;
    assert(used+12u<=result.size());
    const jint offerHeader[]={jint(publication.views.wireTick),
        jint(publication.views.originalFrame),jint(publication.nativeScene),
        jint(publication.rosterRevision),jint(publication.capturedAtMs),
        jint(scope.session),jint(scope.nonce),jint(scope.mission),jint(scope.stage),
        jint(scope.scene_epoch),scope.participants,jint(scheduled.acceptedPublicationTick)};
    for(auto value:offerHeader)result[used++]=value;
    auto out=env->NewIntArray(static_cast<jsize>(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,static_cast<jsize>(used),result.data());
    return env->ExceptionCheck()?nullptr:out;
}

// Test-only model of a read-only NPC source. Addresses are synthetic
// keys into this fixture, never dereferenced, mapped or used as engine IO.
// Run the existing checked quantizer and full membership/value reread.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureSparseHostNpcs(
    JNIEnv* env,jclass,jint count,jint frame,jint serial,jint stage){
    const bool restart=stage==0;
    if(!env||count<2||count>4||stage<0||stage>2||serial<1||
       (restart?(!((serial==1&&frame==3)||(serial==2&&frame==6)||
           ((serial==3||serial==4)&&frame==9))):(serial>(stage==1?3:2)||
           frame!=1+(stage==1?4:3)*(serial-1))))return nullptr;
    auto& host=sparse[std::size_t(count)];
    const bool successor=stage==2;
    auto& captures=restart?host.restartNpcCaptures:successor?host.successorNpcCaptures:host.npcCaptures;
    const auto boundaryCurrent=[&]()noexcept{
        if(restart){
            if(serial>=3){
                if(host.restartInputPoll!=5||host.restartRecoveryCapture!=3||
                    host.restartResumedInputPoll!=3)return false;
                for(uint8_t self=2;self<=uint8_t(count);++self){
                    const auto& guest=sparseGuestWorlds[std::size_t(count)*5u+self];
                    if(!guest.restartResumedWorld||guest.restartGapProgressPoll!=6||
                        guest.restartNpcOnlyPoll!=unsigned(serial-3))return false;
                }
                return true;
            }
            if(serial==2){
                if(host.restartInputPoll!=5||host.restartRecoveryCapture!=1)return false;
                for(uint8_t self=2;self<=uint8_t(count);++self)
                    if(sparseGuestWorlds[std::size_t(count)*5u+self].restartRecoveryPoll!=1)return false;
                return true;
            }
            if(host.restartInputPoll!=uint32_t(frame))return false;
            for(uint8_t self=2;self<=uint8_t(count);++self)
                if(sparseGuestWorlds[std::size_t(count)*5u+self].restartWorldPoll!=uint32_t(frame-1))
                    return false;
            return true;
        }
        if(!successor)return host.nextPoll==frame;
        if(host.nextPoll!=11)return false;
        for(uint8_t self=2;self<=uint8_t(count);++self)
            if(sparseGuestWorlds[std::size_t(count)*5u+self].successorTick!=uint32_t(frame-1))
                return false;
        return true;
    };
    if(!boundaryCurrent()||captures+1u!=uint32_t(serial))return nullptr;
    const auto mask=uint8_t((1u<<count)-1u);
    const auto epoch=uint32_t((restart?2610:successor?2410:2310)+count);
    const bo_story::MissionTicket ticket{uint64_t(301+count),
        uint64_t((restart?2600:successor?2400:2300)+count),restart?1u:0u,uint32_t(stage),epoch,mask};
    if(!host.mission.MatchesCommitted(ticket))return nullptr;
    constexpr uint32_t root=0x100000u,base=root+0xA0u,stride=0x3C0u;
    struct Row{
        uint32_t model=0,controller=0;
        float x=0,y=0,z=0,hp=0;
        uint32_t dying=0;
        uint8_t dead=0;
    };
    std::array<Row,32> rows{};
    for(uint32_t i=0;i<rows.size();++i){
        const bool active=restart?(serial==3?(i==5||i==17):
            serial==4?(i==17||i==29):(i==5||i==22)):successor?
            (i==19||(serial==1&&i==3)):
            ((serial==1&&i<25)||(serial==2&&(i==0||i==24)));
        if(active){
            auto& row=rows[i];
            row.model=0x200000u+i*0x100u;
            row.controller=0x300000u+i*0x100u;
            row.x=(restart?(serial==4?8.5f:serial==3?8.f:serial==2?7.5f:7.f):successor?4.f:1.f)+float(i)/100.f;
            row.y=(restart?-8.f:successor?-5.f:-2.f)-float(i)/100.f;
            row.z=(restart?9.f:successor?6.f:3.f)+float(i)/100.f;
            row.hp=restart?(serial==3&&i==5?0.f:
                (serial==4?38.f:serial==3?42.f:serial==2?55.f:60.f)-float(i)/100.f):successor?(serial==1?80.f-float(i)/100.f:0.f):
                (serial==1?100.f-float(i)/100.f:i==0?95.f:0.f);
            row.dead=uint8_t((restart&&serial==3&&i==5)||
                (!restart&&serial==2&&i==(successor?19u:24u)));
        }
    }
    // A model-only row remains omitted even for a valid empty AI frame.
    rows[31].model=0x200000u+31u*0x100u;
    const auto read32=[&](uint32_t key,uint32_t& value)noexcept{
        if(key==0x002D1980u){value=root;return true;}
        if(key<base||key>=base+32u*stride)return false;
        const auto& row=rows[(key-base)/stride];
        switch((key-base)%stride){
        case 0x320u:value=row.model;return true;
        case 0x324u:value=row.controller;return true;
        case 0xA0u:value=std::bit_cast<uint32_t>(row.x);return true;
        case 0xA4u:value=std::bit_cast<uint32_t>(row.y);return true;
        case 0xA8u:value=std::bit_cast<uint32_t>(row.z);return true;
        case 0x2F0u:value=std::bit_cast<uint32_t>(row.hp);return true;
        case 0x384u:value=row.dying;return true;
        default:return false;
        }
    };
    const auto read8=[&](uint32_t key,uint8_t& value)noexcept{
        if(key<base||key>=base+32u*stride||(key-base)%stride!=0x3ADu)
            return false;
        value=rows[(key-base)/stride].dead;return true;
    };
    const auto contains=[&](uint32_t model,uint32_t size)noexcept{
        if(!model||size!=0x60u)return false;
        for(const auto& row:rows)if(row.model==model)return true;
        return false;
    };
    const auto readValue=[&](uint32_t slot,uint32_t model,
        OriginalHostNpcWireValue& value)noexcept{
        return ReadOriginalHostNpcWireValue(slot,model,read32,read8,contains,value);
    };
    std::array<OriginalHostNpcSlotMembership,32> membership{};
    std::array<OriginalHostNpcWireValue,32> values{};
    // Full independently selected fixture scope plus source serial/count.
    std::array<jint,206> result{};
    result[0]=301+count;result[1]=72;result[2]=83;result[3]=94;
    result[4]=0;result[5]=jint(ticket.nonce);result[6]=43;
    result[7]=jint(ticket.mission);result[8]=stage;result[9]=jint(epoch);result[10]=mask;
    result[11]=serial;
    std::size_t used=14;
    for(uint32_t i=0;i<rows.size();++i){
        const uint32_t slot=base+i*stride;
        auto& member=membership[i];
        if(!read32(slot+0x320u,member.model)||!read32(slot+0x324u,member.controller))
            return nullptr;
        if(!member.model||!member.controller)continue;
        auto& value=values[i];
        if(!readValue(slot,member.model,value))return nullptr;
        const jint fields[]={jint(i),value.x,value.y,value.z,value.health,value.dead};
        for(auto field:fields)result[used++]=field;
    }
    result[12]=jint((used-14)/6);
    assert(result[12]==(restart?2:successor?(serial==1?2:1):(serial==1?25:serial==2?2:0)));
    // Recheck all 32 memberships and each captured value after JNI
    // allocation. Synthetic monotonic clock, no claim of runtime latency.
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    const uint64_t sampled=(restart?1000000u:successor?900000u:800000u)+200u*uint64_t(serial);
    unsigned clockReads=0;
    uint32_t age=0;
    const auto current=[&]()noexcept{
        return boundaryCurrent()&&host.mission.MatchesCommitted(ticket);
    };
    if(!ConfirmOriginalHostNpcTimedPublication(sampled,
        [&]()noexcept{return sampled+(++clockReads==1?5u:7u);},current,
        [&]()noexcept{return OriginalHostNpcSnapshotStillCurrent(
            root,membership,values,read32,readValue);},age))return nullptr;
    assert(clockReads==2&&age==7);
    result[13]=jint(age);
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++captures;
    return out;
}

// Capture a detached objective snapshot from the SAME committed host
// lifetime that just produced the sparse scheduled readback. The values
// and full session binding are synthetic fixture premises, not live
// engine observations. No real publisher or native objective writer.
extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureSparseHostObjectives(
    JNIEnv* env,jclass,jint count,jint frame,jint sequence){
    if(!env||count<2||count>4||sequence<1||sequence>3||
       frame!=1+4*(sequence-1))return nullptr;
    auto& host=sparse[std::size_t(count)];
    if(host.nextPoll!=frame||host.objectiveCaptures+1u!=uint32_t(sequence))
        return nullptr;
    const auto mask=uint8_t((1u<<count)-1u);
    const auto epoch=uint32_t(2310+count);
    const bo_story::MissionTicket ticket{uint64_t(301+count),uint64_t(2300+count),
        0,1,epoch,mask};
    OriginalObjectiveStoryScope scope{};
    const std::array<uint32_t,4> sessionWords{uint32_t(301+count),72,83,94};
    for(std::size_t i=0;i<sessionWords.size();++i)
        for(unsigned b=0;b<4;++b)
            scope.session[4*i+b]=uint8_t(sessionWords[i]>>(24u-8u*b));
    scope.token=int64_t(ticket.nonce);scope.rosterRevision=43;
    scope.mission=0;scope.stage=1;scope.sceneEpoch=int32_t(epoch);
    scope.participants=mask;
    // Independent synthetic source rows, unrelated to controller activity,
    // NPC health, or any real game memory. Java's oracle is independent.
    std::array<OriginalObjectiveValue,27> values{};
    for(std::size_t i=0;i<values.size();++i){
        values[i]={{uint8_t(128+i),7,2,5,3,9,1,4},
            uint32_t(100*i)+uint32_t(sequence),(uint32_t(i)+uint32_t(sequence))%4u};
    }
    const auto captured=bo_story::CaptureCommittedHostObjectives(
        host.mission,ticket,scope,values);
    if(!captured||captured->scope!=scope||
       captured->records.size()!=27u*16u)return nullptr;
    // Serialize the captured scope, not the request ticket. This is an
    // offline fixture envelope, not a new RoomWire packet or protocol.
    std::array<jbyte,36+27*16> result{};
    std::size_t at=0;
    const auto put=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            result[at++]=static_cast<jbyte>(uint8_t(value>>(8u*(i-1))));
    };
    for(uint8_t byte:captured->scope.session)put(byte,1);
    put(uint64_t(captured->scope.token),8);
    put(uint64_t(captured->scope.rosterRevision),4);
    put(uint64_t(captured->scope.mission),1);
    put(uint64_t(captured->scope.stage),2);
    put(uint64_t(captured->scope.sceneEpoch),4);
    put(uint64_t(captured->scope.participants),1);
    assert(at==36);
    for(uint8_t byte:captured->records)put(byte,1);
    assert(at==result.size());
    auto out=env->NewByteArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetByteArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.objectiveCaptures;
    return out;
}

// Same guest mission instance is used by the outgoing local capture and
// the later canonical readback. The clocks are independent fixture inputs.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureSparseGuestPad(
    JNIEnv* env,jclass,jint count,jint self,jint poll,jintArray raw,jlong readAt){
    if(!env||count<2||count>4||self<2||self>count||poll<0||poll>10||readAt<=4)
        return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const uint64_t at=uint64_t(readAt);
    if(stream.padPoll!=uint32_t(poll)||at<=stream.padReadAt)return nullptr;
    const auto mask=uint8_t((1u<<count)-1u);
    const bo_story::MissionTicket ticket{uint64_t(301+count),uint64_t(2300+count),
        0,1,uint32_t(2310+count),mask};
    const OriginalGuestLaunchMatchKey key{uint32_t(5000+10*count+self),
        ticket.scene_epoch,43,0,uint32_t(ticket.nonce),0,1,uint8_t(self),mask};
    const uint32_t world=uint32_t(6000+10*count+self);
    if(!poll){
        assert(stream.mission.AcceptPrepare(ticket,uint8_t(self),true));
        assert(stream.mission.MarkActuallyLoaded(0,1,ticket.scene_epoch));
        assert(stream.mission.AcceptCommit(ticket,true));
        assert(!stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,world,at-3));
    }
    if(!stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(std::size_t i=0;i<4;++i)
            if(words[i]<-32768||words[i]>32767)return nullptr;
        for(std::size_t i=4;i<6;++i)
            if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1u);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,world,at);
    const auto after=stream.padTap.CaptureSerial();
    assert(after==serial+(raw?1u:0u));
    if(raw&&(!report||report->ageMs!=1))return nullptr;
    // A quiet fixture turn may read a still-fresh cached report but never
    // offers a new wire event. Its capture serial and age are not renewed.
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,
        report->ly,report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{raw?1:0,jint(after),
        report?jint(report->ageMs):-1,command.moveX,command.moveY,
        report?report->rx:0,report?report->ry:0,command.fire?1:0,command.jump?1:0,
        report&&report->fromTouch?1:0};
    ++stream.padPoll;stream.padReadAt=at;
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    return env->ExceptionCheck()?nullptr:out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_consumeSparseGuestWorld(
    JNIEnv* env,jclass,jint count,jint self,jint tick,jintArray envelope,
    jintArray npcFrame,jbyteArray objectiveFrame,jlong objectiveSerial,
    jbyteArray independentObjectiveFrame,jlong independentSerial,jlong queryStarted){
    if(!env||!envelope||count<2||count>4||self<2||self>count||
       tick<1||tick>11||queryStarted<=0)return nullptr;
    const jsize n=env->GetArrayLength(envelope);
    if(env->ExceptionCheck()||n!=13+6*count)return nullptr;
    std::array<jint,37> received{};
    env->GetIntArrayRegion(envelope,0,n,received.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,37> words{};
    for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(received[std::size_t(i)]);
    const auto mask=uint8_t((1u<<count)-1u);
    const auto epoch=uint32_t(2310+count);
    const OriginalGuestLaunchMatchKey expected{uint32_t(5000+10*count+self),
        epoch,43,0,uint32_t(2300+count),0,1,uint8_t(self),mask};
    OriginalGuestLaunchMatchKey decoded{};
    if(!DecodeOriginalGuestCanonicalScope(words.data(),std::size_t(n),decoded)||
       !SameOriginalGuestCanonicalScope(expected,decoded)||words[9]!=tick||
       words[11]!=count||words[std::size_t(n)-1]!=60+10*self)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& inbox=stream.players;
    if(inbox.Tick()+1u!=uint32_t(tick))return nullptr;
    const uint64_t at=uint64_t(queryStarted),checkedAt=at+3;
    const auto budget=uint32_t(words[std::size_t(n)-1]);
    const bo_story::MissionTicket ticket{uint64_t(301+count),uint64_t(2300+count),
        0,1,epoch,mask};
    const uint64_t scene=6000u+10u*uint64_t(count)+uint64_t(self);
    assert(stream.padPoll==uint32_t(tick)&&
        stream.mission.MatchesCommitted(ticket,uint8_t(self)));
    if(tick==1){
        // Mission already independently committed by the local pad lane.
        // Appearance lifetime is not inferred from the outgoing input.
        stream.pool[7]={111u+uint32_t(self),222,333,444,555};
        for(uint8_t i=0;i<3;++i)
            stream.pool[31-i]={0,0,uint32_t(10+i),uint32_t(20+i),uint32_t(30+i)};
        OriginalBotPuppetPlanner planner;
        assert(planner.Bind(epoch,uint8_t(self),mask,true,true));
        assert(planner.Plan(stream.pool,stream.generations,stream.plan));
        assert(stream.gate.Arm(epoch,ticket.nonce,uint8_t(self),mask,true,true));
    }
    // Accept actual Java-decoded NPC words only at independently
    // scheduled receipt times. Human ticks cannot renew this source.
    const bool npcRefresh=tick==1||tick==5||tick==9;
    if(bool(npcFrame)!=npcRefresh)return nullptr;
    if(npcRefresh){
        const jsize size=env->GetArrayLength(npcFrame);
        if(env->ExceptionCheck()||size<3||size>195||(size-3)%6)return nullptr;
        std::array<jint,195> raw{};
        env->GetIntArrayRegion(npcFrame,0,size,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,195> npcWords{};
        for(jsize i=0;i<size;++i)npcWords[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const int32_t wantedTick=tick==1?1:tick==5?2:3;
        const int32_t wantedCount=tick==1?25:tick==5?2:0;
        if(npcWords[0]!=int32_t(epoch)||npcWords[1]!=wantedTick||
           npcWords[2]!=wantedCount||size!=3+6*wantedCount)return nullptr;
        if(!stream.npcs.IngestScoped(expected,npcWords.data(),std::size_t(size),
            at+1,100,[checkedAt]()noexcept{return checkedAt;}))return nullptr;
        assert(stream.npcs.Fresh(at+101)&&!stream.npcs.Fresh(at+102));
    }
    const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,
        expected,true,inbox,std::span<const int32_t>(words.data()+kOriginalCanonicalScopeWords,
            std::size_t(n)-kOriginalCanonicalScopeWords-1u),at,budget,
        [checkedAt]()noexcept{return checkedAt;});
    if(!pose||pose->tick!=uint32_t(tick)||pose->receiptMs!=at)return nullptr;
    assert(inbox.MatchesSourceScope(expected)&&inbox.PlayerMask(checkedAt)==mask&&
        inbox.Tick()==uint32_t(tick)&&inbox.Fresh(at+budget)&&!inbox.Fresh(at+budget+1));
    const bool coherent=stream.barrier.Observe(expected,scene,inbox,stream.npcs,checkedAt);
    assert(coherent==(tick>=3));
    if(coherent){
        PuppetPoseBatch accepted{};
        assert(tick==3?stream.gate.Accept(stream.plan,stream.pool,stream.generations,
            *pose,checkedAt,accepted):stream.gate.AcceptContinuing(stream.pool,
            stream.generations,*pose,checkedAt,accepted));
    }
    const auto bodies=bo_story::ReadCommittedGuestPuppetValues(stream.mission,ticket,
        expected,scene,stream.barrier,inbox,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,checkedAt);
    assert(bool(bodies)==coherent);
    bo_story::CommittedBodyMotionDisplayState motion{};
    assert(stream.motion.Poll(ticket,uint8_t(self),1,expected.rosterRevision,bodies,motion));
    const auto& display=motion.display;
    assert(!motion.desiredClip[0]&&!motion.desiredClip[self]);
    const auto others=uint8_t(mask&~(1u<<(self-1)));
    assert(display.current.visibleMask==(coherent?others:0)&&!display.retiredMask&&
        display.addedMask==(tick==3?others:0));
    // Independently selected full session and descriptor layout. Do not
    // derive these premises from the Java assembly or the human/NPC data.
    OriginalObjectiveStoryScope objectiveScope{};
    const std::array<uint32_t,4> sessionWords{uint32_t(301+count),72,83,94};
    for(std::size_t i=0;i<sessionWords.size();++i)
        for(unsigned b=0;b<4;++b)
            objectiveScope.session[4*i+b]=uint8_t(sessionWords[i]>>(24u-8u*b));
    objectiveScope.token=int64_t(ticket.nonce);objectiveScope.rosterRevision=43;
    objectiveScope.mission=0;objectiveScope.stage=1;
    objectiveScope.sceneEpoch=int32_t(epoch);objectiveScope.participants=mask;
    std::array<OriginalObjectiveDescriptorId,27> objectiveIds{};
    for(std::size_t i=0;i<objectiveIds.size();++i)
        objectiveIds[i]={uint8_t(128+i),7,2,5,3,9,1,4};
    const bool objectiveRefresh=tick==1||tick==6||tick==10;
    const uint64_t selectedSerial=tick<6?1u:tick<10?2u:3u;
    if(bool(objectiveFrame)!=objectiveRefresh||
       objectiveSerial!=(objectiveRefresh?jlong(selectedSerial):0))return nullptr;
    if(objectiveRefresh){
        // Java completed snapshot supplies its full ticket and records.
        // The known fixture ticket below is the independent comparison,
        // not an attestation of a real authenticated network session.
        constexpr std::size_t header=36,recordBytes=27*16;
        std::array<jbyte,header+recordBytes> bytes{};
        if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||
           env->ExceptionCheck())return nullptr;
        env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<uint8_t,header> expectedHeader{};
        std::size_t pos=0;
        for(auto value:objectiveScope.session)expectedHeader[pos++]=value;
        const auto bigEndian=[&](uint64_t value,unsigned width){
            for(unsigned i=width;i>0;--i)
                expectedHeader[pos++]=uint8_t(value>>(8u*(i-1)));
        };
        bigEndian(uint64_t(objectiveScope.token),8);
        bigEndian(uint64_t(objectiveScope.rosterRevision),4);
        bigEndian(uint64_t(objectiveScope.mission),1);
        bigEndian(uint64_t(objectiveScope.stage),2);
        bigEndian(uint64_t(objectiveScope.sceneEpoch),4);
        bigEndian(uint64_t(objectiveScope.participants),1);
        assert(pos==header);
        for(std::size_t i=0;i<header;++i)
            if(uint8_t(bytes[i])!=expectedHeader[i])return nullptr;
        OriginalObjectiveStorySnapshot snapshot{};
        snapshot.scope=objectiveScope;snapshot.records.resize(recordBytes);
        for(std::size_t i=0;i<recordBytes;++i)snapshot.records[i]=uint8_t(bytes[header+i]);
        PreparedOriginalObjectiveStory checked{};
        if(!PrepareOriginalObjectiveStorySnapshot(snapshot,objectiveScope,objectiveIds,checked)||
           selectedSerial!=stream.objectiveSerial+1u)return nullptr;
        stream.objective=std::move(snapshot);stream.objectiveSerial=selectedSerial;
    }
    assert(stream.objectiveSerial==selectedSerial);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&stream.objective,objectiveScope,
        objectiveIds,expected,scene,stream.barrier,inbox,stream.npcs,stream.gate,
        stream.pool,stream.generations,true,true,[checkedAt]()noexcept{return checkedAt;},unified));
    assert(unified.scene.visible==coherent&&bool(unified.bodies)==coherent);
    if(!coherent)assert(unified.scene.objectives.empty()&&!unified.scene.allyMask&&!unified.scene.npcMask);
    // Same accepted human/NPC pair feeds the existing detached battle
    // builder. It has no engine application or draw authority.
    bo_story::GuestTeamBattleView battle{};
    const bool battleReady=bo_story::PrepareGuestTeamBattleView(expected,scene,
        stream.barrier,inbox,stream.npcs,[checkedAt]()noexcept{return checkedAt;},battle);
    assert(battleReady==coherent);
    // The independent Java reader misses the first objective publication,
    // obtains a complete second one, retains it during the third pending
    // publication and finally revokes its local descriptor source.
    // No retained native objective is eligible merely because it exists.
    const uint64_t independentExpected=tick<6||tick==11?0u:tick<10?2u:3u;
    if(independentSerial!=jlong(independentExpected)||
       bool(independentObjectiveFrame)!=(independentExpected!=0))return nullptr;
    std::optional<OriginalObjectiveStorySnapshot> independentlySelected;
    if(independentObjectiveFrame){
        constexpr std::size_t header=36,recordBytes=27*16;
        std::array<jbyte,header+recordBytes> bytes{};
        if(env->GetArrayLength(independentObjectiveFrame)!=jsize(bytes.size())||
           env->ExceptionCheck())return nullptr;
        env->GetByteArrayRegion(independentObjectiveFrame,0,jsize(bytes.size()),bytes.data());
        if(env->ExceptionCheck())return nullptr;
        std::size_t pos=0;
        auto matches=[&](uint64_t value,unsigned width){
            for(unsigned i=width;i>0;--i)
                if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
            return true;
        };
        for(auto value:objectiveScope.session)if(!matches(value,1))return nullptr;
        if(!matches(uint64_t(objectiveScope.token),8)||
           !matches(uint64_t(objectiveScope.rosterRevision),4)||
           !matches(uint64_t(objectiveScope.mission),1)||
           !matches(uint64_t(objectiveScope.stage),2)||
           !matches(uint64_t(objectiveScope.sceneEpoch),4)||
           !matches(uint64_t(objectiveScope.participants),1))return nullptr;
        assert(pos==header);
        independentlySelected.emplace();
        independentlySelected->scope=objectiveScope;
        independentlySelected->records.resize(recordBytes);
        for(std::size_t i=0;i<recordBytes;++i)
            independentlySelected->records[i]=uint8_t(bytes[header+i]);
        // Both branches consume actual assembled bytes from independent
        // receivers of the same valid publication, not invented records.
        assert(independentExpected==stream.objectiveSerial&&
            *independentlySelected==stream.objective);
    }
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,
        independentlySelected?&*independentlySelected:nullptr,objectiveScope,objectiveIds,
        expected,scene,stream.barrier,inbox,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,[checkedAt]()noexcept{return checkedAt;},split));
    assert(bool(split.battle)==coherent&&bool(split.bodies)==coherent&&
        bool(split.progress)==(coherent&&independentExpected!=0));
    if(split.battle){
        assert(split.battle->humanTick==battle.humanTick&&split.battle->npcTick==battle.npcTick&&
            split.battle->allyCount==battle.allyCount&&split.battle->npcCount==battle.npcCount&&
            split.battle->allies==battle.allies&&split.battle->npcs==battle.npcs);
        assert(split.bodies->sourceTick==bodies->sourceTick&&
            split.bodies->receiptMs==bodies->receiptMs&&split.bodies->count==bodies->count);
        for(uint8_t i=0;i<bodies->count;++i){
            assert(bo_story::SameBodyDisplayAssignment(split.bodies->humans[i],bodies->humans[i])&&
                bo_story::SameBodyDisplayPose(split.bodies->humans[i],bodies->humans[i]));
        }
    }
    if(split.progress)assert(split.progress->objectives.scope==objectiveScope&&
        split.progress->objectives.values==unified.scene.objectives&&
        split.progress->humanTick==battle.humanTick&&split.progress->npcTick==battle.npcTick);
    std::array<jint,560> result{};
    result[0]=jint(epoch);result[1]=tick;result[2]=self;result[3]=count-1;
    std::size_t used=4;
    for(uint8_t id=1;id<=4;++id){
        OriginalHostAvatar row{};
        const bool visible=inbox.ReadRemote(id,checkedAt,row);
        assert(visible==(id<=uint8_t(count)&&id!=uint8_t(self)));
        if(visible){
            const jint fields[]={row.id,row.x,row.y,row.z,row.yaw,row.flags};
            for(jint value:fields)result[used++]=value;
        }
    }
    result[used++]=display.current.visibleMask;
    result[used++]=display.addedMask;result[used++]=display.retiredMask;
    result[used++]=display.movedMask;result[used++]=display.replaceAll?1:0;
    result[used++]=jint(display.current.sourceTick);
    if(coherent){
        assert(bodies->receiptMs==at&&display.current.receiptMs==at&&
            display.current.sourceTick==uint32_t(tick)&&display.current.localLifetime==1);
        for(uint8_t id=1;id<=uint8_t(count);++id){
            if(id==self)continue;
            const auto& row=display.current.bodies[id];
            const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags};
            for(jint value:fields)result[used++]=value;
        }
    }
    result[used++]=battleReady?jint(battle.npcTick):0;
    result[used++]=battleReady?battle.npcCount:0;
    if(battleReady){
        assert(battle.humanTick==uint32_t(tick)&&battle.allyCount==count-1&&
            battle.npcTick==uint32_t(tick<5?1:tick<9?2:3)&&
            battle.npcCount==(tick<5?25:tick<9?2:0));
        for(uint8_t i=0;i<battle.allyCount;++i){
            const auto& ally=battle.allies[i];
            assert(ally.id!=self&&ally.id==display.current.bodies[ally.id].id&&
                ally.x==display.current.bodies[ally.id].xCm&&
                ally.y==display.current.bodies[ally.id].yCm&&
                ally.z==display.current.bodies[ally.id].zCm&&
                ally.yaw==display.current.bodies[ally.id].yawCentiDeg&&
                ally.flags==display.current.bodies[ally.id].flags);
        }
        for(uint8_t i=0;i<battle.npcCount;++i){
            const auto& row=battle.npcs[i];
            const jint fields[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
            for(jint value:fields)result[used++]=value;
        }
    }
    result[used++]=coherent?jint(stream.objectiveSerial):0;
    result[used++]=jint(unified.scene.objectives.size());
    if(coherent){
        const auto& model=unified.scene;
        assert(model.scope==objectiveScope&&model.humanTick==battle.humanTick&&
            model.npcTick==battle.npcTick&&model.allyMask==others&&
            model.objectives.size()==objectiveIds.size()&&
            unified.bodies->sourceTick==bodies->sourceTick&&
            unified.bodies->receiptMs==bodies->receiptMs&&unified.bodies->count==bodies->count);
        uint32_t npcMask=0;
        for(uint8_t i=0;i<battle.npcCount;++i){
            const auto& npc=battle.npcs[i];
            npcMask|=uint32_t(1)<<npc.slot;
            assert(model.npcs[npc.slot]==npc);
        }
        assert(model.npcMask==npcMask);
        for(uint8_t i=0;i<battle.allyCount;++i)
            assert(model.allies[battle.allies[i].id]==battle.allies[i]);
        for(const auto& row:model.objectives){
            for(uint8_t value:row.descriptorId)result[used++]=value;
            result[used++]=jint(row.counter);result[used++]=jint(row.state);
        }
    }
    assert(used+4u<=result.size());
    for(uint8_t id=1;id<=4;++id)result[used++]=jint(motion.desiredClip[id]);
    PuppetDisplaySample sample{};
    const uint64_t previous=stream.previousPoseReceipt;
    const uint64_t target=!coherent||!previous?at:tick==11?at+1:(previous+at)/2;
    assert(stream.sampler.Poll(stream.mission,ticket,expected,scene,1,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
        true,true,target,checkedAt,sample));
    if(coherent){
        assert((tick==3)==(previous==0));
        assert(!previous||(at>previous&&checkedAt-previous<=budget));
        assert(sample.toTick==display.current.sourceTick&&
            sample.toReceiptMs==display.current.receiptMs&&sample.count==count-1);
        stream.previousPoseReceipt=at;
    }else assert(!sample.count);
    assert(used+6u+6u*sample.count<=result.size());
    const jint sampleHeader[]={jint(sample.fromTick),jint(sample.toTick),
        jint(sample.fromReceiptMs),jint(sample.toReceiptMs),jint(sample.sampleMs),sample.count};
    for(jint value:sampleHeader)result[used++]=value;
    for(uint8_t i=0;i<sample.count;++i){
        const auto& row=sample.humans[i];
        const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags};
        for(jint value:fields)result[used++]=value;
    }
    assert(used+8u<=result.size());
    const jint splitHeader[]={split.battle?1:0,split.bodies?1:0,split.progress?1:0,
        split.battle?jint(split.battle->humanTick):0,split.battle?jint(split.battle->npcTick):0,
        split.battle?split.battle->allyCount:0,split.battle?split.battle->npcCount:0,
        split.progress?jint(split.progress->objectives.values.size()):0};
    for(jint value:splitHeader)result[used++]=value;
    const auto appearance=PollSparseAppearance(stream,ticket,expected,scene,*pose,checkedAt,
        coherent,independentlySelected?&*independentlySelected:nullptr,
        objectiveScope,objectiveIds,split);
    assert(used+appearance.size()<=result.size());
    for(jint value:appearance)result[used++]=value;
    auto out=env->NewIntArray(static_cast<jsize>(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,static_cast<jsize>(used),result.data());
    return env->ExceptionCheck()?nullptr:out;
}


namespace {
// The same previously committed sparse host/guest instances continue.
// New values and original load observations are explicitly synthetic.
bo_story::MissionTicket successorTicket(jint count)noexcept{
    return {uint64_t(301+count),uint64_t(2400+count),0,2,
        uint32_t(2410+count),uint8_t((1u<<count)-1u)};
}
OriginalObjectiveStoryScope successorScope(jint count){
    const auto next=successorTicket(count);
    OriginalObjectiveStoryScope scope{};
    const std::array<uint32_t,4> session{uint32_t(301+count),72,83,94};
    for(std::size_t i=0;i<session.size();++i)
        for(unsigned b=0;b<4;++b)
            scope.session[4*i+b]=uint8_t(session[i]>>(24u-8u*b));
    scope.token=int64_t(next.nonce);scope.rosterRevision=43;
    scope.mission=0;scope.stage=2;scope.sceneEpoch=int32_t(next.scene_epoch);
    scope.participants=next.participants;
    return scope;
}
std::array<OriginalObjectiveDescriptorId,27> stageObjectiveIds(bool next)noexcept{
    std::array<OriginalObjectiveDescriptorId,27> ids{};
    for(std::size_t i=0;i<ids.size();++i)
        ids[i]={uint8_t((next?160:128)+i),7,2,5,3,9,1,4};
    return ids;
}
// Full fixture session128/revision compared independently at every JNI
// boundary. The staged room64 token is NOT evidence of TLS authentication.
std::array<jint,11> successorStoryWords(jint count,const bo_story::MissionTicket& ticket){
    assert(ticket==successorTicket(count));
    return {jint(ticket.session),72,83,94,jint(ticket.nonce>>32),jint(ticket.nonce),
        43,jint(ticket.mission),jint(ticket.stage),jint(ticket.scene_epoch),ticket.participants};
}
std::optional<bo_story::MissionTicket> decodeSuccessorStoryWords(JNIEnv* env,jint count,jintArray words){
    if(!env||!words||count<2||count>4||env->GetArrayLength(words)!=11||env->ExceptionCheck())
        return std::nullopt;
    std::array<jint,11> raw{};
    env->GetIntArrayRegion(words,0,jsize(raw.size()),raw.data());
    if(env->ExceptionCheck()||raw!=successorStoryWords(count,successorTicket(count)))return std::nullopt;
    return bo_story::MissionTicket{uint64_t(raw[0]),(uint64_t(uint32_t(raw[4]))<<32)|uint32_t(raw[5]),
        uint32_t(raw[7]),uint32_t(raw[8]),uint32_t(raw[9]),uint8_t(raw[10])};
}
jintArray successorStoryArray(JNIEnv* env,jint count,const bo_story::MissionTicket& ticket){
    const auto words=successorStoryWords(count,ticket);
    auto out=env->NewIntArray(jsize(words.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(words.size()),words.data());
    return env->ExceptionCheck()?nullptr:out;
}
}

extern "C" JNIEXPORT jint JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_prepareSparseSuccessor(
    JNIEnv* env,jclass,jint count,jint self,jintArray prepareScope,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||localAt<=0)return -1;
    const auto decoded=decodeSuccessorStoryWords(env,count,prepareScope);
    if(!decoded)return -1;
    const auto next=*decoded;
    const bo_story::MissionTicket previous{uint64_t(301+count),uint64_t(2300+count),
        0,1,uint32_t(2310+count),next.participants};
    auto& host=sparse[std::size_t(count)].mission;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const OriginalGuestLaunchMatchKey oldKey{uint32_t(5000+10*count+self),
        previous.scene_epoch,43,0,uint32_t(previous.nonce),0,1,uint8_t(self),next.participants};
    const auto oldScene=6000u+10u*uint64_t(count)+uint64_t(self);
    const auto now=uint64_t(localAt);
    const auto oldScope=stream.objective.scope;
    const auto oldIds=stageObjectiveIds(false);
    assert(!stream.successorTick&&stream.objectiveSerial==3&&stream.players.Tick()==11&&
        stream.players.Fresh(now)&&stream.npcs.Fresh(now));
    // A valid ordered event may still be pending when the stage retires.
    // Keep the inbox itself, revoke its old signed scope before accepting
    // the new scene's events. No event is applied to native objects.
    assert(stream.objectPollStage==1&&stream.objectPollTick==11&&stream.objects.Pending()==1);
    assert(stream.partIO.writes+stream.partIO.observations==1&&
        stream.partIO.confirmations==stream.partIO.observations&&
        !stream.partIO.sample.healthBits&&stream.partIO.sample.definition==UINT32_MAX);
    const OriginalGuestLaunchMatchKey nextObjectKey{uint32_t(5500+10*count+self),
        next.scene_epoch,43,0,uint32_t(next.nonce),0,2,uint8_t(self),next.participants};
    bo_story::GuestCommittedPresentationState old{};
    assert(stream.presentation.Poll(stream.mission,previous,&stream.objective,oldScope,
        oldIds,oldKey,oldScene,stream.barrier,stream.players,stream.npcs,
        stream.gate,stream.pool,stream.generations,true,true,[now]{return now;},old));
    assert(old.scene.visible&&old.bodies&&old.scene.objectives.size()==oldIds.size());
    const auto oldMask=uint8_t(old.bodies->rosterMask&~(1u<<(self-1)));
    assert(old.bodies->sourceTick==11&&stream.previousPoseReceipt==old.bodies->receiptMs);
    if(self==2){
        auto& hostStream=sparse[std::size_t(count)];
        const auto hostAt=Clock::time_point{milliseconds(400000+1000*count+130)};
        HostControlFrame prior{};
        assert(ReadHostControlFrame(hostStream.inbox,previous.scene_epoch,
            previous.participants,hostAt,prior)&&prior.freshMask==2);
        const uint64_t appearanceAt=7000000u+1000u*uint64_t(count)+115u;
        hostStream.hostRetirement[0]=hostStream.scheduler.CheckCurrentHostAppearance(host,appearanceAt);
        assert(host.PrepareNext(previous,next,true,true));
        const auto appearance=hostStream.scheduler.RetireHostAppearance(host,appearanceAt);
        for(std::size_t i=0;i<appearance.size();++i)hostStream.hostRetirement[i+1]=appearance[i];
        HostControlTransitionFrame retired{};
        assert(hostStream.controls.Poll(host,previous,hostStream.inbox,1,hostAt,retired)&&
            !retired.available&&retired.replaceAll);
        assert(host.Ready(next,1,next.scene_epoch,true));
        bo_story::MissionTicket premature{};
        assert(host.ReadyMask()==1&&!host.Commit(premature)&&!host.Committed());
        const std::array<OriginalObjectiveValue,1> example{{{oldIds[0],1,1}}};
        assert(!bo_story::CaptureCommittedHostObjectives(host,previous,oldScope,example));
    }
    // The prior independently captured input is still within its local
    // capture budget. PREPARE, not expiry, retires its eligibility.
    const uint64_t padAt=stream.padReadAt+5u;
    assert(stream.padPoll==11&&stream.padTap.Read(padAt).connected&&
        stream.padReader.Read(stream.mission,previous,stream.padTap,true,oldKey,
            uint32_t(oldScene),padAt));
    assert(stream.mission.AcceptNextPrepare(previous,next,true));
    assert(!stream.padReader.Read(stream.mission,previous,stream.padTap,true,
        oldKey,uint32_t(oldScene),padAt));
    stream.retiredObjects=uint32_t(stream.objects.Pending());
    assert(stream.objects.CheckLocalLaunch(nextObjectKey)&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    // Same old values are still fresh: PREPARE retires them, not a timeout.
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,
        previous,&stream.objective,oldScope,oldIds,oldKey,oldScene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
        true,true,[now]{return now;},split));
    assert(!split.battle&&!split.progress&&!split.bodies);
    assert(stream.presentation.Poll(stream.mission,previous,&stream.objective,oldScope,
        oldIds,oldKey,oldScene,stream.barrier,stream.players,stream.npcs,
        stream.gate,stream.pool,stream.generations,true,true,[now]{return now;},old));
    assert(!old.scene.visible&&!old.bodies&&old.scene.objectives.empty());
    // Use the same primary motion consumer as the ordinary stage-one
    // display. No source timeout is required for the PREPARE retirement.
    bo_story::CommittedBodyMotionDisplayState retired{},again{};
    assert(stream.motion.Poll(previous,uint8_t(self),1,oldKey.rosterRevision,old.bodies,retired)&&
        retired.display.retiredMask==oldMask&&!retired.display.current.visibleMask&&
        !retired.display.current.sourceTick&&!retired.display.current.receiptMs&&
        !retired.display.addedMask);
    assert(stream.motion.Poll(previous,uint8_t(self),1,oldKey.rosterRevision,old.bodies,again)&&
        !again.display.retiredMask&&!again.display.addedMask&&!again.display.current.visibleMask);
    unsigned clips=0;
    for(uint8_t id=1;id<=4;++id){
        assert(!retired.desiredClip[id]&&!again.desiredClip[id]);
        clips+=retired.desiredClip[id];
    }
    stream.primaryRetirement={oldMask,retired.display.retiredMask,again.display.retiredMask,clips};
    PuppetDisplaySample hidden{};
    assert(stream.sampler.Poll(stream.mission,previous,oldKey,oldScene,1,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
        true,true,now,now,hidden)&&!hidden.count);
    // Independent new local scene and descriptor table. Leave old objective
    // bytes in native storage until the new completed snapshot is selected.
    stream.players.InvalidateValues();stream.npcs.InvalidateValues();
    stream.barrier.Reset();assert(stream.gate.Reset());
    assert(stream.appearance.gate.Invalidated()&&stream.appearance.gate.Reset());
    stream.generations={0,111,122,133,144};
    OriginalBotPuppetPlanner planner;
    assert(planner.Bind(next.scene_epoch,uint8_t(self),next.participants,true,true));
    assert(planner.Plan(stream.pool,stream.generations,stream.plan));
    assert(stream.gate.Arm(next.scene_epoch,next.nonce,uint8_t(self),next.participants,true,true));
    assert(!stream.mission.Ready()&&!stream.mission.Committed()&&!stream.successorPrepared);
    stream.successorPrepared=next;
    return jint(oldIds.size());
}

// Independent synthetic local load observation; merely decoding PREPARE
// never sets READY. Return the prepared ticket only after local load.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_loadSparseSuccessor(
    JNIEnv* env,jclass,jint count,jint self){
    if(!env||count<2||count>4||self<2||self>count)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)].mission;
    if(!stream.successorPrepared||stream.mission.Ready()||host.Committed())return nullptr;
    const auto ticket=*stream.successorPrepared;
    assert(host.Ticket()==ticket&&host.Prepared()&&!stream.mission.Committed());
    const uint32_t observedEpoch=2410u+uint32_t(count);
    assert(stream.mission.MarkActuallyLoaded(0,2,observedEpoch));
    assert(stream.mission.Ready()&&!stream.mission.MatchesCommitted(ticket,uint8_t(self)));
    const OriginalGuestLaunchMatchKey key{uint32_t(5500+10*count+self),
        ticket.scene_epoch,43,0,uint32_t(ticket.nonce),0,2,uint8_t(self),ticket.participants};
    const uint64_t now=stream.padReadAt+5;
    assert(stream.padTap.Read(now).connected&&
        !stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
            uint32_t(6500+10*count+self),now));
    return successorStoryArray(env,count,ticket);
}

// The sender slot is independently selected by the fixture, not supplied
// by the READY payload. No socket or transport authentication is claimed.
extern "C" JNIEXPORT jint JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_acceptSparseSuccessorReady(
    JNIEnv* env,jclass,jint count,jint self,jintArray readyScope){
    if(self<2||self>count)return -1;
    const auto ready=decodeSuccessorStoryWords(env,count,readyScope);
    if(!ready)return -1;
    auto& host=sparse[std::size_t(count)].mission;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    if(!stream.successorPrepared||*stream.successorPrepared!=*ready||!stream.mission.Ready()||
       stream.mission.Committed()||!host.Ready(*ready,uint8_t(self),ready->scene_epoch,true))return -1;
    if(host.ReadyMask()!=ready->participants){
        bo_story::MissionTicket premature{};
        assert(!host.Commit(premature)&&!host.Committed());
    }
    assert(!host.Committed());
    return jint(host.ReadyMask());
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_issueSparseSuccessorCommit(
    JNIEnv* env,jclass,jint count){
    if(!env||count<2||count>4)return nullptr;
    auto& host=sparse[std::size_t(count)].mission;
    bo_story::MissionTicket committed{};
    if(!host.Commit(committed)||committed!=successorTicket(count))return nullptr;
    assert(host.MatchesCommitted(committed));
    return successorStoryArray(env,count,committed);
}

extern "C" JNIEXPORT jint JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_acceptSparseSuccessorCommit(
    JNIEnv* env,jclass,jint count,jint self,jintArray commitScope){
    if(self<2||self>count)return -1;
    const auto commit=decodeSuccessorStoryWords(env,count,commitScope);
    if(!commit)return -1;
    auto& host=sparse[std::size_t(count)].mission;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    if(!stream.successorPrepared||*stream.successorPrepared!=*commit||
       !host.MatchesCommitted(*commit)||!stream.mission.AcceptCommit(*commit,true))return -1;
    assert(stream.mission.MatchesCommitted(*commit,uint8_t(self)));
    return jint(1u<<(self-1));
}

// Reuse the exact previous local capture/reader and host scoped inbox.
// All observations remain synthetic and owner-thread synchronous.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureSuccessorPad(
    JNIEnv* env,jclass,jint count,jint self,jint tick,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||tick<1||tick>4||localAt<=0)
        return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const auto ticket=successorTicket(count);
    const OriginalGuestLaunchMatchKey key{uint32_t(5500+10*count+self),
        ticket.scene_epoch,43,0,uint32_t(ticket.nonce),0,2,uint8_t(self),ticket.participants};
    const uint32_t world=uint32_t(6500+10*count+self);
    const uint64_t at=uint64_t(localAt);
    if(stream.padPoll!=uint32_t(10+tick)||at<=stream.padReadAt||
       stream.successorTick!=uint32_t(tick-1)||
       !sparse[std::size_t(count)].mission.MatchesCommitted(ticket))return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    const bool offered=tick==2||(tick==4&&self==2);
    if(bool(raw)!=offered)return nullptr;
    if(tick==1){
        assert(stream.padTap.Read(at).connected);
        assert(stream.mission.MatchesCommitted(ticket,uint8_t(self)));
        assert(!stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,world,at));
    }
    if(!stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(std::size_t n=0;n<4;++n)if(words[n]<-32768||words[n]>32767)return nullptr;
        for(std::size_t n=4;n<6;++n)if(words[n]<0||words[n]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,world,at);
    const auto after=stream.padTap.CaptureSerial();
    assert(after==serial+(offered?1u:0u)&&bool(report)==(tick!=1));
    if(offered)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,
        report->ly,report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{offered?1:0,jint(after),
        report?jint(report->ageMs):-1,command.moveX,command.moveY,
        report?report->rx:0,report?report->ry:0,command.fire?1:0,command.jump?1:0,
        report&&report->fromTouch?1:0};
    ++stream.padPoll;stream.padReadAt=at;
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    return env->ExceptionCheck()?nullptr:out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollSuccessorInputs(
    JNIEnv* env,jclass,jint count,jint tick,jintArray envelope,jlong localAt){
    if(!env||!envelope||count<2||count>4||tick<1||tick>4||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=successorTicket(count);
    const auto mask=ticket.participants;
    const int rows=tick==2?count-1:tick==4?1:0;
    const jsize n=env->GetArrayLength(envelope);
    if(env->ExceptionCheck()||n!=13+9*rows||host.nextPoll!=11||
       host.successorInputPoll+1u!=uint32_t(tick)||!host.mission.MatchesCommitted(ticket))
        return nullptr;
    std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
    env->GetIntArrayRegion(envelope,0,n,raw.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
    for(jsize k=0;k<n;++k)words[std::size_t(k)]=int32_t(raw[std::size_t(k)]);
    const std::array<int32_t,13> prefix{270+count,0,2,43,0,2400+count,
        mask,301+count,72,83,94,int32_t(ticket.scene_epoch),rows};
    for(std::size_t k=0;k<prefix.size();++k)if(words[k]!=prefix[k])return nullptr;
    const auto at=Clock::time_point{milliseconds(localAt)},received=at+milliseconds(2),
        now=at+milliseconds(3);
    const auto oldEpoch=uint32_t(2310+count);
    HostControlFrame old{};
    if(tick==1)assert(ReadHostControlFrame(host.inbox,oldEpoch,mask,at,old)&&old.freshMask==2);
    const auto accepted=host.inbox.IngestScoped(words.data(),std::size_t(n),received,at,
        [now]()noexcept{return now;});
    if(accepted!=unsigned(rows))return nullptr;
    assert(!ReadHostControlFrame(host.inbox,oldEpoch,mask,now,old));
    HostControlTransitionFrame current{};
    if(!host.controls.Poll(host.mission,ticket,host.inbox,2,now,current)||
       !current.available||current.lifecycleGeneration!=2)return nullptr;
    const auto& frame=current.current;
    // Fresh, independently owned synthetic successor lanes. Never reuse
    // the old stage's fixture accumulators or publication history.
    if(tick==1)host.successorScheduler.Initialize(ticket,uint8_t(count),
        1901u+uint64_t(count),2,&host.scheduler);
    const auto scheduled=host.successorScheduler.Advance(host.mission,ticket,
        host.inbox,uint32_t(5+tick),now);
    assert(scheduled.batch.freshPeerMask==frame.freshMask&&
        scheduled.batch.lifecycleGeneration==current.lifecycleGeneration);
    std::array<jint,7+9*3+3+15*3+3*(4+6*4)+4+12+6+13+3*3> result{};
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,
        current.clearedMask,frame.freshMask,jint(frame.epoch),frame.participants};
    std::size_t used=0;
    for(auto field:header)result[used++]=field;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=frame.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(auto field:fields)result[used++]=field;
    }
    result[used++]=jint(scheduled.batch.originalFrame);
    result[used++]=scheduled.batch.reservedPeerMask;
    result[used++]=jint(scheduled.batch.lifecycleGeneration);
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& pad=scheduled.batch.ports[id-2];
        const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),
            pad.lx,pad.ly,pad.rx,pad.ry,pad.analog[0],pad.analog[7],
            pad.yawCentiDegrees,jint(pad.epoch),scheduled.updates[id],
            scheduled.x[id],scheduled.y[id],scheduled.connected[id]};
        assert(!pad.buttons);
        for(std::size_t i=1;i<7;++i)assert(!pad.analog[i]);
        for(jint field:fields)result[used++]=field;
    }
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& projection=scheduled.views.guests[self-2];
        assert(projection.count==std::size_t(4+6*count)&&
            projection.words[2]==self&&used+projection.count<=result.size());
        for(std::size_t i=0;i<projection.count;++i)result[used++]=projection.words[i];
    }
    for(unsigned field:scheduled.actorEvidence)result[used++]=jint(field);
    const auto& publication=scheduled.publication;
    const auto& scope=publication.views.ticket;
    const jint offer[]={jint(publication.views.wireTick),jint(publication.views.originalFrame),
        jint(publication.nativeScene),jint(publication.rosterRevision),jint(publication.capturedAtMs),
        jint(scope.session),jint(scope.nonce),jint(scope.mission),jint(scope.stage),
        jint(scope.scene_epoch),scope.participants,jint(scheduled.acceptedPublicationTick)};
    for(jint field:offer)result[used++]=field;
    if(tick==1)for(unsigned field:host.hostRetirement)result[used++]=jint(field);
    const auto& display=scheduled.hostDisplay;
    const auto& appearance=display.current;
    const auto& sample=scheduled.hostSample;
    const jint appearanceHeader[]={appearance.visibleMask,display.addedMask,display.retiredMask,
        display.replaceAll?1:0,jint(appearance.sourceTick),jint(appearance.receiptMs),
        jint(appearance.localLifetime),jint(sample.fromTick),jint(sample.toTick),
        jint(sample.fromReceiptMs),jint(sample.toReceiptMs),jint(sample.sampleMs),sample.count};
    for(jint field:appearanceHeader)result[used++]=field;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=appearance.bodies[id];
        result[used++]=row.id;result[used++]=jint(row.humanGeneration);
        result[used++]=jint(scheduled.hostClips[id]);
    }
    assert(used<=result.size());
    ++host.successorInputPoll;
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    return env->ExceptionCheck()?nullptr:out;
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureSparseSuccessorObjectives(
    JNIEnv* env,jclass,jint count){
    if(!env||count<2||count>4)return nullptr;
    const auto ticket=successorTicket(count);
    const auto scope=successorScope(count);
    const auto ids=stageObjectiveIds(true);
    std::array<OriginalObjectiveValue,27> rows{};
    for(std::size_t i=0;i<rows.size();++i)
        rows[i]={ids[i],uint32_t(1000+i),uint32_t((i+2)%4)};
    const auto snapshot=bo_story::CaptureCommittedHostObjectives(
        sparse[std::size_t(count)].mission,ticket,scope,rows);
    if(!snapshot)return nullptr;
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    std::size_t pos=0;
    const auto put=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)bytes[pos++]=jbyte(uint8_t(value>>(8u*(i-1))));
    };
    for(auto value:scope.session)put(value,1);
    put(uint64_t(scope.token),8);put(uint64_t(scope.rosterRevision),4);
    put(uint64_t(scope.mission),1);put(uint64_t(scope.stage),2);
    put(uint64_t(scope.sceneEpoch),4);put(uint64_t(scope.participants),1);
    assert(pos==header&&snapshot->records.size()==27*16);
    for(auto value:snapshot->records)put(value,1);
    auto out=env->NewByteArray(jsize(bytes.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetByteArrayRegion(out,0,jsize(bytes.size()),bytes.data());
    return env->ExceptionCheck()?nullptr:out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_consumeSparseSuccessor(
    JNIEnv* env,jclass,jint count,jint self,jint tick,jintArray packed,
    jintArray npcFrame,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!packed||count<2||count>4||self<2||self>count||
       tick<1||tick>4||localAt<=0||bool(objectiveFrame)!=(tick==4)||
       bool(npcFrame)!=(tick==1||tick==4))return nullptr;
    const auto ticket=successorTicket(count);
    const auto scope=successorScope(count);
    const auto ids=stageObjectiveIds(true);
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    if(stream.successorTick+1u!=uint32_t(tick)||
       !sparse[std::size_t(count)].mission.MatchesCommitted(ticket))return nullptr;
    const OriginalGuestLaunchMatchKey key{uint32_t(5500+10*count+self),
        ticket.scene_epoch,43,0,uint32_t(ticket.nonce),0,2,uint8_t(self),ticket.participants};
    const uint64_t scene=6500u+10u*uint64_t(count)+uint64_t(self);
    const auto at=uint64_t(localAt),now=at+3;
    const jsize n=env->GetArrayLength(packed);
    if(env->ExceptionCheck()||n!=4+6*count)return nullptr;
    std::array<jint,28> raw{};
    env->GetIntArrayRegion(packed,0,n,raw.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,28> words{};
    for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
    if(words[0]!=int32_t(ticket.scene_epoch)||words[1]!=tick||
       words[2]!=self||words[3]!=count)return nullptr;
    assert(stream.padPoll==uint32_t(11+tick)&&
        stream.mission.MatchesCommitted(ticket,uint8_t(self))&&
        sparse[std::size_t(count)].successorInputPoll==uint32_t(tick));
    // Actual independent host capture/Java codec supplies both successor
    // NPC frames, rather than inserting an artificial empty inbox.
    if(npcFrame){
        const jsize size=env->GetArrayLength(npcFrame);
        const int32_t wanted=tick==1?2:1;
        if(env->ExceptionCheck()||size!=3+6*wanted)return nullptr;
        std::array<jint,15> receivedNpc{};
        env->GetIntArrayRegion(npcFrame,0,size,receivedNpc.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,15> npcWords{};
        for(jsize i=0;i<size;++i)npcWords[std::size_t(i)]=int32_t(receivedNpc[std::size_t(i)]);
        if(npcWords[0]!=int32_t(ticket.scene_epoch)||
           npcWords[1]!=(tick==1?1:2)||npcWords[2]!=wanted)return nullptr;
        if(!stream.npcs.IngestScoped(key,npcWords.data(),std::size_t(size),
            at+1,100,[now]{return now;}))return nullptr;
    }
    const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
        stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),at,80,
        [now]{return now;});
    assert(pose&&pose->tick==uint32_t(tick)&&pose->receiptMs==at);
    const bool visible=stream.barrier.Observe(key,scene,stream.players,stream.npcs,now);
    assert(visible==(tick>=3));
    if(visible){
        PuppetPoseBatch accepted{};
        assert(tick==3?stream.gate.Accept(stream.plan,stream.pool,stream.generations,
            *pose,now,accepted):stream.gate.AcceptContinuing(stream.pool,stream.generations,
            *pose,now,accepted));
    }
    // The old stage's records remain intact in native storage but cannot
    // enter the new display. Only Java's new complete assembly is eligible.
    std::optional<OriginalObjectiveStorySnapshot> selected;
    if(objectiveFrame){
        constexpr std::size_t header=36;
        std::array<jbyte,header+27*16> bytes{};
        if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())
            return nullptr;
        env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
        if(env->ExceptionCheck())return nullptr;
        std::size_t pos=0;
        const auto match=[&](uint64_t value,unsigned width){
            for(unsigned i=width;i>0;--i)
                if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
            return true;
        };
        for(auto value:scope.session)if(!match(value,1))return nullptr;
        if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
           !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
           !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))
            return nullptr;
        assert(pos==header);
        selected.emplace();selected->scope=scope;
        for(std::size_t i=header;i<bytes.size();++i)
            selected->records.push_back(uint8_t(bytes[i]));
        stream.successorObjective=selected;
    }
    assert(stream.objectiveSerial==3&&stream.objective.scope.stage==1);
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,
        selected?&*selected:nullptr,scope,ids,key,scene,stream.barrier,stream.players,
        stream.npcs,stream.gate,stream.pool,stream.generations,true,true,[now]{return now;},split));
    assert(bool(split.battle)==visible&&bool(split.bodies)==visible&&
        bool(split.progress)==(tick==4));
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,selected?&*selected:nullptr,scope,
        ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,
        stream.pool,stream.generations,true,true,[now]{return now;},unified));
    assert(unified.scene.visible==(tick==4)&&bool(unified.bodies)==(tick==4));
    if(split.progress)assert(split.progress->objectives.values==unified.scene.objectives&&
        split.progress->objectives.scope==scope);
    if(split.battle){
        assert(split.battle->npcTick==uint32_t(tick==3?1:2)&&
            split.battle->npcCount==(tick==3?2:1));
        OriginalNpcValue removed{},current{};
        assert(stream.npcs.Read(3,now,removed)==(tick==3)&&
            stream.npcs.Read(19,now,current));
        assert(current.healthCenti==(tick==3?7981:0)&&current.flags==(tick==3?0:1));
        if(tick==4)assert(unified.scene.npcMask==(uint32_t(1)<<19)&&
            unified.scene.npcs[19]==current);
    }
    std::array<jint,10+18+12+270+15+3+18+4+16+18> result{};
    const jint header[]={jint(ticket.scene_epoch),tick,self,visible?count-1:0,
        split.battle?1:0,split.progress?1:0,unified.scene.visible?1:0,
        split.progress?jint(split.progress->objectives.values.size()):0,
        split.battle?jint(split.battle->npcTick):0,split.battle?split.battle->npcCount:0};
    std::size_t used=0;
    for(auto value:header)result[used++]=value;
    if(split.bodies)for(uint8_t i=0;i<split.bodies->count;++i){
        const auto& row=split.bodies->humans[i];
        assert(row.id!=self&&row.humanGeneration==100u+11u*row.id);
        const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags};
        for(auto value:fields)result[used++]=value;
    }
    if(split.battle)for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const jint fields[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(auto value:fields)result[used++]=value;
    }
    if(split.progress)for(const auto& row:split.progress->objectives.values){
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    const auto appearance=PollSparseAppearance(stream,ticket,key,scene,*pose,now,
        visible,selected?&*selected:nullptr,scope,ids,split);
    assert(used+appearance.size()<=result.size());
    for(jint value:appearance)result[used++]=value;
    // Detached accepted native rows, independently read from the current
    // inbox even on hidden ticks. Coherence still controls presentation.
    assert(stream.players.Tick()==uint32_t(tick)&&
        stream.players.PlayerMask(now)==ticket.participants);
    OriginalHostAvatar selfRow{};
    assert(!stream.players.ReadRemote(uint8_t(self),now,selfRow));
    result[used++]=jint(stream.players.Tick());
    result[used++]=jint(pose->receiptMs);
    result[used++]=count-1;
    uint8_t ally=0;
    for(uint8_t id=1;id<=uint8_t(count);++id){
        if(id==uint8_t(self))continue;
        OriginalHostAvatar row{};
        assert(stream.players.ReadRemote(id,now,row));
        if(split.battle)assert(ally<split.battle->allyCount&&split.battle->allies[ally]==row);
        ++ally;
        const jint fields[]={id,row.x,row.y,row.z,row.yaw,row.flags};
        for(jint field:fields)result[used++]=field;
    }
    assert(ally==uint8_t(count-1)&&used<=result.size());
    // Continue the same primary motion and source-budget-aware sampler,
    // now with a new independently selected local appearance lifetime.
    if(tick==1)for(unsigned field:stream.primaryRetirement)result[used++]=jint(field);
    bo_story::CommittedBodyMotionDisplayState motion{};
    assert(stream.motion.Poll(ticket,uint8_t(self),2,key.rosterRevision,split.bodies,motion));
    const auto& display=motion.display;
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    assert(display.current.visibleMask==(visible?others:0)&&!display.retiredMask&&
        display.addedMask==(tick==3?others:0));
    // Ask for the old-stage receipt at the first coherent tick. Only a
    // new endpoint may be returned, never interpolation across PREPARE.
    const auto target=tick==3?stream.previousPoseReceipt:tick==4?at-5:at;
    PuppetDisplaySample sampled{};
    assert(stream.sampler.Poll(stream.mission,ticket,key,scene,2,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
        true,true,target,now,sampled));
    assert(sampled.count==(visible?count-1:0));
    if(visible){
        assert(display.current.sourceTick==uint32_t(tick)&&display.current.localLifetime==2&&
            display.current.receiptMs==at&&sampled.sceneEpoch==ticket.scene_epoch&&
            sampled.story==ticket.nonce&&sampled.toTick==uint32_t(tick)&&sampled.toReceiptMs==at&&
            sampled.fromTick==3u);
        if(tick==3)assert(target<at&&sampled.fromReceiptMs==at&&sampled.sampleMs==at);
        else assert(sampled.fromReceiptMs==at-10&&sampled.sampleMs==at-5);
        stream.previousPoseReceipt=at;
    }
    const jint displayHeader[]={display.current.visibleMask,display.addedMask,display.retiredMask,
        display.replaceAll?1:0,jint(display.current.sourceTick),jint(display.current.localLifetime)};
    for(jint field:displayHeader)result[used++]=field;
    for(uint8_t id=1;id<=4;++id){
        const bool show=visible&&(others&(1u<<(id-1)));
        assert(motion.desiredClip[id]==(show?1u:0u));
        result[used++]=jint(motion.desiredClip[id]);
    }
    const jint sampleHeader[]={jint(sampled.fromTick),jint(sampled.toTick),
        jint(sampled.fromReceiptMs),jint(sampled.toReceiptMs),jint(sampled.sampleMs),sampled.count};
    for(jint field:sampleHeader)result[used++]=field;
    for(uint8_t i=0;i<sampled.count;++i){
        const auto& row=sampled.humans[i];
        assert(row.id!=self&&row.humanGeneration==100u+11u*row.id&&
            bo_story::SameBodyDisplayAssignment(row,display.current.bodies[row.id]));
        const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags};
        for(jint field:fields)result[used++]=field;
    }
    assert(used<=result.size());
    stream.successorTick=uint32_t(tick);
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    return env->ExceptionCheck()?nullptr:out;
}



 // Valid ABORT decoded by Java; local reset is a staged fixture premise,
 // not a TLS disconnect or actual original engine destruction.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_abortSparseSuccessor(
    JNIEnv* env,jclass,jint count,jint self,jintArray abortScope,jlong localAt){
    if(!env||!abortScope||count<2||count>4||self<2||self>count||localAt<=0||
        env->GetArrayLength(abortScope)!=11||env->ExceptionCheck())return nullptr;
    std::array<jint,11> raw{};
    env->GetIntArrayRegion(abortScope,0,jsize(raw.size()),raw.data());
    if(env->ExceptionCheck())return nullptr;
    const auto ticket=successorTicket(count);
    const auto scope=successorScope(count);
    const auto ids=stageObjectiveIds(true);
    const std::array<jint,11> expected{301+count,72,83,94,0,2400+count,43,0,2,
        jint(ticket.scene_epoch),ticket.participants};
    if(raw!=expected)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const OriginalGuestLaunchMatchKey key{uint32_t(5500+10*count+self),
        ticket.scene_epoch,43,0,uint32_t(ticket.nonce),0,2,uint8_t(self),ticket.participants};
    const uint64_t scene=6500u+10u*uint64_t(count)+uint64_t(self);
    const auto now=uint64_t(localAt),padAt=stream.padReadAt+5;
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    assert(host.successorInputPoll==4&&stream.successorTick==4&&!stream.successorAborted&&
        stream.successorObjective&&stream.players.Tick()==4&&stream.npcs.Tick()==2&&
        stream.players.Fresh(now)&&stream.npcs.Fresh(now));
    const auto& snapshot=*stream.successorObjective;
    bo_story::GuestCommittedIndependentPresentationState split{};
    const auto poll=[&]{
        return bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,
            &snapshot,scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,
            stream.gate,stream.pool,stream.generations,true,true,[now]{return now;},split);
    };
    assert(poll()&&split.bodies&&split.battle&&split.progress&&
        split.bodies->count==count-1&&split.progress->objectives.values.size()==ids.size());
    bo_story::GuestCommittedPresentationState unified{};
    const auto unifiedPoll=[&]{
        return stream.presentation.Poll(stream.mission,ticket,&snapshot,scope,ids,key,scene,
            stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
            true,true,[now]{return now;},unified);
    };
    assert(unifiedPoll()&&unified.scene.visible&&unified.bodies);
    assert(stream.padTap.Read(padAt).connected&&
        stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,uint32_t(scene),padAt));
    std::array<jint,6> hostRows{};
    if(self==2){
        const auto at=Clock::time_point{milliseconds(400000+1000*count+185)};
        HostControlFrame controls{};
        assert(ReadHostControlFrame(host.inbox,ticket.scene_epoch,ticket.participants,at,controls)&&
            controls.freshMask==uint8_t(ticket.participants&~1u));
        const uint64_t appearanceAt=7100000u+1000u*uint64_t(count)+45u;
        hostRows[0]=jint(host.successorScheduler.CheckCurrentHostAppearance(host.mission,appearanceAt));
        assert(host.mission.Reset()&&!host.mission.MatchesCommitted(ticket));
        HostControlTransitionFrame revoked{};
        assert(host.controls.Poll(host.mission,ticket,host.inbox,2,at,revoked)&&
            !revoked.available&&revoked.replaceAll);
        assert(ReadHostControlFrame(host.inbox,ticket.scene_epoch,ticket.participants,at,controls)&&
            controls.freshMask==uint8_t(ticket.participants&~1u));
        const auto retired=host.successorScheduler.RetireHostAppearance(host.mission,appearanceAt);
        for(std::size_t i=0;i<retired.size();++i)hostRows[i+1]=jint(retired[i]);
        const std::array<OriginalObjectiveValue,1> example{{{ids[0],1,1}}};
        assert(!bo_story::CaptureCommittedHostObjectives(host.mission,ticket,scope,example));
    }else assert(!host.mission.MatchesCommitted(ticket));
    assert(stream.mission.Reset()&&!stream.mission.MatchesCommitted(ticket,uint8_t(self)));
    assert(poll()&&!split.bodies&&!split.battle&&!split.progress);
    assert(unifiedPoll()&&!unified.scene.visible&&!unified.bodies&&
        unified.scene.objectives.empty()&&!unified.scene.allyMask&&!unified.scene.npcMask);
    assert(stream.players.Fresh(now)&&stream.npcs.Fresh(now)&&stream.padTap.Read(padAt).connected&&
        !stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,uint32_t(scene),padAt));
    bo_story::CommittedBodyMotionDisplayState retired{},again{};
    assert(stream.motion.Poll(ticket,uint8_t(self),2,43,split.bodies,retired)&&
        retired.display.retiredMask==others&&!retired.display.current.visibleMask);
    assert(stream.motion.Poll(ticket,uint8_t(self),2,43,split.bodies,again)&&
        !again.display.retiredMask&&!again.display.current.visibleMask);
    for(uint8_t id=1;id<=4;++id)assert(!retired.desiredClip[id]&&!again.desiredClip[id]);
    PuppetDisplaySample sampled{};
    assert(stream.sampler.Poll(stream.mission,ticket,key,scene,2,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
        true,true,now,now,sampled)&&!sampled.count&&!sampled.fromTick&&!sampled.toTick);
    stream.successorAborted=true;
    const std::array<jint,9> guestRows{others,retired.display.retiredMask,again.display.retiredMask,
        stream.players.Fresh(now)?1:0,stream.npcs.Fresh(now)?1:0,
        stream.padTap.Read(padAt).connected?1:0,jint(ids.size()),sampled.count,
        unified.scene.visible?1:0};
    std::array<jint,15> result{};
    for(std::size_t i=0;i<hostRows.size();++i)result[i]=hostRows[i];
    for(std::size_t i=0;i<guestRows.size();++i)result[hostRows.size()+i]=guestRows[i];
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    return env->ExceptionCheck()?nullptr:out;
}


namespace {
bo_story::MissionTicket restartTicket(jint count)noexcept{
    return {uint64_t(301+count),uint64_t(2600+count),1,0,
        uint32_t(2610+count),uint8_t((1u<<count)-1u)};
}
OriginalGuestLaunchMatchKey restartKey(jint count,jint self){
    const auto t=restartTicket(count);
    return {uint32_t(5800+10*count+self),t.scene_epoch,43,0,uint32_t(t.nonce),
        1,0,uint8_t(self),t.participants};
}
}

// Ordinary new mission after ABORT in the same fixture room, not another
// stage continuation. Consume the existing uncommitted inbox tombstone,
// then independently modeled local loading of the new mission.
extern "C" JNIEXPORT jint JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_prepareSparseRestart(
    JNIEnv* env,jclass,jint count,jintArray prepareScope){
    if(!env||!prepareScope||count<2||count>4||
       env->GetArrayLength(prepareScope)!=11||env->ExceptionCheck())return -1;
    const auto ticket=restartTicket(count),old=successorTicket(count);
    std::array<jint,11> raw{};
    env->GetIntArrayRegion(prepareScope,0,jsize(raw.size()),raw.data());
    const std::array<jint,11> expected{301+count,72,83,94,0,2600+count,43,1,0,
        jint(ticket.scene_epoch),ticket.participants};
    if(env->ExceptionCheck()||raw!=expected)return -1;
    auto& host=sparse[std::size_t(count)];
    assert(!host.mission.Prepared()&&!host.mission.Committed()&&host.successorInputPoll==4&&
        !host.restartInputPoll);
    const auto at=Clock::time_point{milliseconds(400000+1000*count+190)};
    HostControlFrame oldRows{};
    assert(ReadHostControlFrame(host.inbox,old.scene_epoch,old.participants,at,oldRows)&&
        oldRows.freshMask==uint8_t(old.participants&~1u));
    const std::array<int32_t,2> tombstone{0,0};
    assert(!host.inbox.IngestScoped(tombstone.data(),tombstone.size(),at,at,[at]{return at;})&&
        !host.inbox.Epoch()&&!ReadHostControlFrame(host.inbox,old.scene_epoch,old.participants,at,oldRows));
    HostControlTransitionFrame frame{};
    assert(host.controls.Poll(host.mission,old,host.inbox,2,at,frame)&&!frame.available&&frame.replaceAll);
    assert(host.mission.Prepare(ticket,true)&&host.mission.Ready(ticket,1,ticket.scene_epoch,true));
    for(uint8_t self=2;self<=uint8_t(count);++self){
        auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        assert(stream.successorAborted&&stream.padPoll==15&&!stream.restartPadPoll&&
            !stream.mission.Ready()&&!stream.mission.Committed());
        assert(stream.mission.AcceptPrepare(ticket,self,true)&&
            stream.mission.MarkActuallyLoaded(1,0,ticket.scene_epoch)&&
            host.mission.Ready(ticket,self,ticket.scene_epoch,true));
    }
    bo_story::MissionTicket committed{};
    assert(host.mission.Commit(committed)&&committed==ticket);
    for(uint8_t self=2;self<=uint8_t(count);++self){
        auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        assert(stream.mission.AcceptCommit(committed,true)&&stream.mission.MatchesCommitted(ticket,self));
    }
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,at,frame)&&!frame.available&&frame.replaceAll);
    return jint(ticket.participants);
}

// Reuse exactly the same physical source and scoped guest reader across
// the abort/restart. First poll qualifies a baseline; no cached report.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartPad(
    JNIEnv* env,jclass,jint count,jint self,jint poll,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||poll<1||poll>5||
       localAt<=0||bool(raw)!=(poll==2))return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const auto ticket=restartTicket(count);
    const auto key=restartKey(count,self);
    const auto world=uint32_t(6800+10*count+self);
    const auto at=uint64_t(localAt);
    if(!stream.successorAborted||stream.restartPadPoll+1u!=uint32_t(poll)||
        !stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        !sparse[std::size_t(count)].mission.MatchesCommitted(ticket)||at<=stream.padReadAt)return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(poll==1)assert(stream.padTap.Read(at).connected);
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(std::size_t i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(std::size_t i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,world,at);
    const auto after=stream.padTap.CaptureSerial();
    assert(after==serial+(raw?1u:0u)&&bool(report)==(poll>=2));
    if(report)assert(report->ageMs==uint64_t(1+10*(poll-2)));
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,
        report->ly,report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{raw?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    ++stream.restartPadPoll;stream.padReadAt=at;
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    return env->ExceptionCheck()?nullptr:out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartInputs(
    JNIEnv* env,jclass,jint count,jint poll,jintArray envelope,jlong localAt){
    if(!env||!envelope||count<2||count>4||poll<1||poll>5||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count),old=successorTicket(count);
    const int rows=poll==2?count-1:0;
    const jsize n=env->GetArrayLength(envelope);
    if(env->ExceptionCheck()||n!=13+9*rows||host.restartInputPoll+1u!=uint32_t(poll)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
    env->GetIntArrayRegion(envelope,0,n,raw.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
    for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
    const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
        ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),rows};
    for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
    const auto at=Clock::time_point{milliseconds(localAt)},received=at+milliseconds(2),now=at+milliseconds(3);
    if(host.inbox.IngestScoped(words.data(),std::size_t(n),received,at,[now]{return now;})!=unsigned(rows))
        return nullptr;
    HostControlFrame retired{};
    assert(!ReadHostControlFrame(host.inbox,old.scene_epoch,old.participants,now,retired));
    HostControlTransitionFrame current{};
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&current.lifecycleGeneration==3);
    const auto& frame=current.current;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,
        current.clearedMask,frame.freshMask,jint(frame.epoch),frame.participants,
        jint(current.lifecycleGeneration)};
    if(poll==1)host.restartScheduler.Initialize(ticket,uint8_t(count),
        2901u+uint64_t(count),3,&host.successorScheduler);
    const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,
        host.inbox,uint32_t(5+poll),now);
    assert(scheduled.batch.freshPeerMask==frame.freshMask&&
        scheduled.batch.lifecycleGeneration==current.lifecycleGeneration);
    std::array<jint,8+9*3+3+5*3+3*(4+6*4)+4+12+7+8*3> result{};
    std::size_t used=0;
    for(jint field:header)result[used++]=field;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=frame.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint field:fields)result[used++]=field;
    }
    result[used++]=jint(scheduled.batch.originalFrame);
    result[used++]=scheduled.batch.reservedPeerMask;
    result[used++]=jint(scheduled.batch.lifecycleGeneration);
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& pad=scheduled.batch.ports[id-2];
        const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),
            scheduled.x[id],scheduled.y[id]};
        for(jint field:fields)result[used++]=field;
    }
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& projection=scheduled.views.guests[self-2];
        assert(projection.count==std::size_t(4+6*count));
        for(std::size_t i=0;i<projection.count;++i)result[used++]=projection.words[i];
    }
    for(unsigned field:scheduled.actorEvidence)result[used++]=jint(field);
    const auto& publication=scheduled.publication;
    const auto& scope=publication.views.ticket;
    const jint offer[]={jint(publication.views.wireTick),jint(publication.views.originalFrame),
        jint(publication.nativeScene),jint(publication.rosterRevision),jint(publication.capturedAtMs),
        jint(scope.session),jint(scope.nonce),jint(scope.mission),jint(scope.stage),
        jint(scope.scene_epoch),scope.participants,jint(scheduled.acceptedPublicationTick)};
    for(jint field:offer)result[used++]=field;
    const auto& display=scheduled.hostDisplay;
    const auto& appearance=display.current;
    const jint hostHeader[]={appearance.visibleMask,display.addedMask,display.retiredMask,
        display.replaceAll?1:0,jint(appearance.sourceTick),jint(appearance.receiptMs),
        jint(appearance.localLifetime)};
    for(jint field:hostHeader)result[used++]=field;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=appearance.bodies[id];
        const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,
            jint(row.humanGeneration),jint(scheduled.hostClips[id])};
        for(jint field:fields)result[used++]=field;
    }
    assert(used<=result.size());
    ++host.restartInputPoll;
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    return env->ExceptionCheck()?nullptr:out;
}


// Transfer the accepted new host readback through the same guest human
// inbox. An old NPC sample remains fresh but belongs to a retired scope;
// the new NPC publication needs three distinct current pairs before display.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_consumeRestartWorld(
    JNIEnv* env,jclass,jint count,jint self,jint poll,jintArray packed,jintArray npcFrame,jlong localAt){
    if(!env||!packed||count<2||count>4||self<2||self>count||poll<1||poll>5||localAt<=0||
       bool(npcFrame)!=(poll==3))
        return nullptr;
    const auto ticket=restartTicket(count),old=successorTicket(count);
    const auto key=restartKey(count,self);
    const auto scene=uint64_t(6800+10*count+self);
    const auto at=uint64_t(localAt),now=at+3;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    if(host.restartInputPoll!=uint32_t(poll)||stream.restartPadPoll!=uint32_t(poll)||
       stream.restartWorldPoll+1u!=uint32_t(poll)||!stream.successorAborted||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const jsize n=env->GetArrayLength(packed);
    if(env->ExceptionCheck()||n!=4+6*count)return nullptr;
    std::array<jint,28> raw{};
    env->GetIntArrayRegion(packed,0,n,raw.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,28> words{};
    for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
    if(words[0]!=int32_t(ticket.scene_epoch)||words[1]!=poll||words[2]!=self||words[3]!=count)
        return nullptr;
    if(poll==1){
        assert(stream.players.Fresh(now)&&stream.players.Scene()==old.scene_epoch&&
            stream.players.Tick()==4&&!stream.players.MatchesSourceScope(key));
        stream.players.InvalidateValues();
        assert(!stream.players.Fresh(now)&&stream.players.Tick()==4);
        stream.barrier.Reset();
        // New independently modeled local appearance lifetime; never
        // reuse a pose endpoint or generation from the aborted mission.
        assert(stream.gate.Reset());
        stream.generations={0,211,222,233,244};
        OriginalBotPuppetPlanner planner;
        assert(planner.Bind(ticket.scene_epoch,uint8_t(self),ticket.participants,true,true)&&
            planner.Plan(stream.pool,stream.generations,stream.plan));
        assert(stream.gate.Arm(ticket.scene_epoch,ticket.nonce,uint8_t(self),ticket.participants,true,true));
    }
    if(poll<=3)assert(stream.npcs.Fresh(now)&&stream.npcs.Epoch()==old.scene_epoch&&
        stream.npcs.Tick()==2&&!stream.npcs.MatchesSourceScope(key));
    if(npcFrame){
        constexpr jsize size=15;
        if(env->GetArrayLength(npcFrame)!=size||env->ExceptionCheck())return nullptr;
        std::array<jint,size> rawNpc{};
        env->GetIntArrayRegion(npcFrame,0,size,rawNpc.data());
        if(env->ExceptionCheck()||rawNpc[0]!=jint(ticket.scene_epoch)||rawNpc[1]!=1||rawNpc[2]!=2)
            return nullptr;
        std::array<int32_t,size> npcWords{};
        for(jsize i=0;i<size;++i)npcWords[std::size_t(i)]=int32_t(rawNpc[std::size_t(i)]);
        assert(stream.npcs.IngestScoped(key,npcWords.data(),npcWords.size(),at+1,100,[now]{return now;}));
    }
    if(poll>=3){
        OriginalNpcValue obsolete{};
        assert(stream.npcs.MatchesSourceScope(key)&&stream.npcs.Tick()==1&&stream.npcs.Fresh(now)&&
            !stream.npcs.Read(19,now,obsolete));
    }
    const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
        stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),at,80,[now]{return now;});
    assert(pose&&pose->tick==uint32_t(poll)&&pose->receiptMs==at&&
        stream.players.MatchesSourceScope(key)&&stream.players.PlayerMask(now)==ticket.participants);
    const bool visible=stream.barrier.Observe(key,scene,stream.players,stream.npcs,now);
    assert(visible==(poll==5));
    if(visible){
        PuppetPoseBatch accepted{};
        assert(stream.gate.Accept(stream.plan,stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto bodies=bo_story::ReadCommittedGuestPuppetValues(stream.mission,ticket,key,scene,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,now);
    assert(bool(bodies)==visible);
    bo_story::CommittedBodyMotionDisplayState display{};
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    assert(stream.motion.Poll(ticket,uint8_t(self),3,43,bodies,display)&&
        display.display.current.visibleMask==(visible?others:0)&&
        display.display.addedMask==(visible?others:0)&&!display.display.retiredMask);
    bo_story::GuestTeamBattleView battle{};
    assert(bo_story::PrepareGuestTeamBattleView(key,scene,stream.barrier,stream.players,
        stream.npcs,[now]{return now;},battle)==visible);
    PuppetDisplaySample sample{};
    assert(stream.sampler.Poll(stream.mission,ticket,key,scene,3,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,
        stream.previousPoseReceipt,now,sample));
    assert(sample.count==(visible?count-1:0));
    if(visible){
        assert(sample.fromTick==5&&sample.toTick==5&&sample.sampleMs==at&&
            sample.fromReceiptMs==at&&sample.toReceiptMs==at&&sample.sceneEpoch==ticket.scene_epoch);
        stream.restartBeforeGap=display.display.current;
    }
    std::array<jint,5+6*3+7+8*3+6*2> result{};
    std::size_t used=0;
    result[used++]=jint(stream.players.Tick());result[used++]=jint(pose->receiptMs);
    result[used++]=count-1;result[used++]=stream.npcs.Fresh(now)?1:0;
    result[used++]=bodies?1:0;
    OriginalHostAvatar excluded{};
    assert(!stream.players.ReadRemote(uint8_t(self),now,excluded));
    for(uint8_t id=1;id<=uint8_t(count);++id){
        if(id==self)continue;
        OriginalHostAvatar row{};
        assert(stream.players.ReadRemote(id,now,row));
        const jint fields[]={id,row.x,row.y,row.z,row.yaw,row.flags};
        for(jint field:fields)result[used++]=field;
    }
    if(poll>=3){
        const jint header[]={jint(stream.npcs.Tick()),stream.npcs.MatchesSourceScope(key)?1:0,
            visible?1:0,visible?battle.allyCount:0,visible?battle.npcCount:0,
            jint(sample.fromTick),jint(sample.toTick)};
        for(jint field:header)result[used++]=field;
        if(visible){
            assert(battle.humanTick==5&&battle.npcTick==1&&battle.allyCount==count-1&&battle.npcCount==2);
            for(uint8_t i=0;i<battle.allyCount;++i){
                const auto& row=battle.allies[i];
                const auto& shown=display.display.current.bodies[row.id];
                assert(shown.id==row.id&&shown.humanGeneration==200u+11u*row.id&&
                    shown.xCm==row.x&&shown.yCm==row.y&&shown.zCm==row.z&&
                    shown.yawCentiDeg==row.yaw&&shown.flags==row.flags&&
                    display.desiredClip[row.id]==1);
                const jint fields[]={row.id,row.x,row.y,row.z,row.yaw,row.flags,
                    jint(shown.humanGeneration),jint(display.desiredClip[row.id])};
                for(jint field:fields)result[used++]=field;
            }
            for(uint8_t i=0;i<battle.npcCount;++i){
                const auto& row=battle.npcs[i];
                const jint fields[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
                for(jint field:fields)result[used++]=field;
            }
        }
    }
    assert(used<=result.size());
    ++stream.restartWorldPoll;
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    return env->ExceptionCheck()?nullptr:out;
}



 // A valid old mission event is left pending immediately before ABORT.
 // The same native object inbox is then checked against the new local launch.
 // Only inspect opaque event rows after the new canonical pair is coherent;
 // no object identity, engine callback, application or TLS authority is modeled.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartObjects(
    JNIEnv* env,jclass,jint count,jint self,jint poll,jintArray eventFrame,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||poll<0||poll>6||localAt<=0||
       bool(eventFrame)!=(poll==0||poll==1||poll==3||poll==5))return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const auto ticket=poll==0?successorTicket(count):restartTicket(count);
    const auto key=poll==0?OriginalGuestLaunchMatchKey{uint32_t(5500+10*count+self),
        ticket.scene_epoch,43,0,uint32_t(ticket.nonce),0,2,uint8_t(self),ticket.participants}:
        restartKey(count,self);
    const uint64_t scene=uint64_t((poll==0?6500:6800)+10*count+self);
    const uint64_t now=uint64_t(localAt)+3;
    if(!host.mission.MatchesCommitted(ticket)||
       !stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    if(poll==0){
        if(stream.restartObjectRetained||stream.successorAborted||
           stream.objectPollStage!=2||stream.objectPollTick!=4||
           stream.objects.Pending()!=0)return nullptr;
    }else{
        const unsigned worldPoll=unsigned(poll==6?5:poll);
        if(!stream.successorAborted||!stream.restartObjectRetained||
           stream.restartObjectPoll+1u!=unsigned(poll)||
           stream.restartWorldPoll!=worldPoll||host.restartInputPoll!=worldPoll)return nullptr;
    }
    unsigned retired=0;
    if(poll==1){
        assert(stream.objects.Pending()==1);
        retired=unsigned(stream.objects.Pending());
    }
    assert(stream.objects.CheckLocalLaunch(key)&&!stream.objects.Poisoned());
    if(poll==1){
        OriginalHostObjectEvent obsolete{};
        assert(!stream.objects.Pending()&&!stream.objects.Take(obsolete));
    }
    if(eventFrame){
        constexpr jsize size=10;
        if(env->GetArrayLength(eventFrame)!=size||env->ExceptionCheck())return nullptr;
        std::array<jint,size> raw{};
        env->GetIntArrayRegion(eventFrame,0,size,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,size> words{};
        for(jsize i=0;i<size;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        assert(stream.objects.CanAcceptPolledEvent());
        if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
    }
    const bool coherent=stream.barrier.MatchesForApplication(key,scene,
        stream.players,stream.npcs,now);
    assert(coherent==(poll==0||poll>=5));
    std::array<jint,4+3*10> result{};
    std::size_t used=4;
    unsigned read=0;
    // Retain the old event even though the old source is coherent.
    // The new mission's valid prefix is held until the new source qualifies.
    if(poll>=5)while(stream.objects.Pending()){
        assert(read<3);
        OriginalHostObjectEvent row{};
        assert(stream.objects.Take(row)&&row.kind!=OriginalHostObjectEvent::PartDepleted);
        const jint fields[]={jint(row.sceneEpoch),jint(row.revision),
            jint(row.token>>32),jint(row.token&0xffffffffu),jint(row.sequence),
            jint(row.tick),jint(row.objectKey>>32),jint(row.objectKey&0xffffffffu),
            row.kind,row.state};
        for(jint word:fields)result[used++]=word;
        ++read;
    }
    assert(!stream.objects.Poisoned());
    result[0]=jint(stream.objects.Pending());result[1]=jint(read);
    result[2]=jint(retired);result[3]=coherent?1:0;
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    if(poll==0)stream.restartObjectRetained=true;
    else ++stream.restartObjectPoll;
    return out;
}


// Detached HOST storage only, independent of every guest's part instance.
// Obtain the authored key and before/after values from the source reader.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartPart(
    JNIEnv* env,jclass,jint count){
    if(!env||count<2||count>4)return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartInputPoll!=5||host.restartPartCaptured||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    // Use a distinct fixture-owned world and source episode, not a guest
    // capture or a live native hook. The shared builder only sets test bytes.
    auto& source=restartHostPartSources[std::size_t(count)];
    auto local=restartKey(count,2);
    local.originalEpisode=uint32_t(370+count);
    source.Begin(local,7700u+uint32_t(count),true,1);
    assert(source.Publish());
    const auto generation=[&](uint32_t world,uint32_t unit)noexcept{
        return world==source.source.world&&unit==source.unit?source.publication.Generation():0u;
    };
    OriginalUnitPropKey authored{};
    OriginalUnitPropPartSample before{},after{},neighborBefore{},neighborAfter{};
    if(!IdentifyOriginalUnitProp(source.memory,generation,source.source.world,
            source.sample.prop.object,authored)||authored!=source.authored||
       !source.SampleOriginalPart(authored,2,before)||before!=source.sample||
       !source.SampleOriginalPart(source.neighbor,0,neighborBefore))return nullptr;
    source.WriteEndpoint(before);
    const auto current=OriginalHostPropSourceScope{source.source.episode,
        unit_observation::World(source.memory),unit_observation::Scene(source.memory,source.source.world)>>8,
        unit_observation::Scene(source.memory,source.source.world)&255u,{}};
    OriginalHostPartDepletionPayload payload{};
    if(!source.SampleOriginalPart(authored,2,after)||
       !source.SampleOriginalPart(source.neighbor,0,neighborAfter)||neighborBefore!=neighborAfter||
       !BuildOriginalHostPartDepletionPayload(source.source,current,authored,before,after,
            generation(source.source.world,source.unit),payload)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    const std::array<jint,19> result{
        jint(payload.episode),jint(payload.level),jint(payload.stage),jint(ticket.scene_epoch),
        43,jint(ticket.nonce>>32),jint(ticket.nonce&0xffffffffu),jint(ticket.participants),
        jint(payload.stableKey>>32),jint(payload.stableKey&0xffffffffu),
        payload.partIndex,payload.partCount,jint(payload.definition),jint(payload.previousHealthBits),
        4,5,jint(1u+(before.prop.object-source.objects)/0x200u),
        jint(neighborAfter.healthBits),jint(neighborAfter.definition)};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    host.restartPartCaptured=true;
    return out;
}

// Continue the same drained native object FIFO at sequence four. The
// already qualified canonical source is not refreshed for these three polls.
// Application is only to independently published fixture-owned byte storage.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartPart(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frame,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>3||localAt<=0||
       bool(frame)!=(phase==1))return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const auto ticket=restartTicket(count);
    const auto key=restartKey(count,self);
    const auto scene=uint64_t(6800+10*count+self),now=uint64_t(localAt);
    auto& io=stream.partIO;
    if(!host.restartPartCaptured||host.restartInputPoll!=5||
       stream.restartWorldPoll!=5||stream.restartObjectPoll!=6||
       stream.restartProgressPoll!=2||stream.restartPartPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket)||
       !stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    assert(stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.players.Tick()==5&&stream.npcs.Tick()==1&&
        stream.objects.CheckLocalLaunch(key)&&!stream.objects.Poisoned());
    const auto players=stream.players;
    const auto npcs=stream.npcs;
    if(phase==1){
        assert(!stream.objects.Pending()&&io.publication.Generation()==5&&
            io.sample.healthBits==0&&io.sample.definition==UINT32_MAX);
        io.Begin(key,scene,true,uint32_t(self));
        assert(io.publication.Generation()==6&&!io.available);
        constexpr jsize size=14;
        if(env->GetArrayLength(frame)!=size||env->ExceptionCheck())return nullptr;
        std::array<jint,size> raw{};
        env->GetIntArrayRegion(frame,0,size,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,size> words{};
        for(jsize i=0;i<size;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        assert(stream.objects.CanAcceptPolledEvent());
        if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
    }
    io.now=now;
    const bool natural=((count+self)&1)!=0;
    if(phase==2){
        assert(io.Publish()&&io.publication.Generation()==7);
        if(natural)assert(io.ObserveNatural());
    }
    auto authority=[&](const OriginalGuestLaunchMatchKey& current,uint32_t seq)noexcept{
        return SameOriginalGuestCanonicalScope(key,current)&&seq==4&&
            host.mission.MatchesCommitted(ticket)&&stream.mission.MatchesCommitted(ticket,uint8_t(self))&&
            stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now);
    };
    OriginalAuthorizedPartAdapter adapter(io,authority);
    OriginalHostObjectEvent row{};
    OriginalUnitPropKey authored{};
    if(phase<=2)assert(stream.objects.Pending()==1&&stream.objects.PeekPart(key,row,authored)&&
        authored==io.authored&&row.sequence==4&&row.tick==5);
    else assert(!stream.objects.Pending()&&!stream.objects.PeekPart(key,row,authored));
    const auto outcome=stream.objects.ApplyNext(adapter,key,scene);
    unsigned status=0;
    if(phase==1){
        assert(outcome==OriginalObjectApplyResult::WaitingForIdentity&&stream.objects.Pending()==1&&
            !io.writes&&!io.observations&&!io.confirmations&&!io.publications);
        status=1;
    }else if(phase==2){
        assert(!stream.objects.Pending());
        if(natural){
            assert(outcome==OriginalObjectApplyResult::AlreadyConverged&&!io.writes&&
                io.observations==1&&io.confirmations==1&&!io.leasedWrites);
            status=3;
        }else{
            assert(outcome==OriginalObjectApplyResult::Applied&&io.writes==1&&
                !io.observations&&!io.confirmations&&io.leasedWrites==1);
            status=2;
        }
    }else assert(outcome==OriginalObjectApplyResult::Empty);
    assert(!stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(players,now)&&
        stream.npcs.SameAcceptedFrame(npcs,now));
    std::array<jint,16+14> result{};
    result[0]=jint(stream.objects.Pending());result[1]=jint(status);
    result[2]=jint(io.writes);result[3]=jint(io.observations);result[4]=jint(io.confirmations);
    result[5]=jint(io.publication.Generation());result[6]=jint(io.publications);
    result[7]=jint(io.leasedWrites);result[8]=jint(io.sample.healthBits);
    result[9]=jint(io.sample.definition);result[13]=phase==2?1:0;
    result[14]=jint(stream.players.Tick());result[15]=jint(stream.npcs.Tick());
    if(phase>=2){
        OriginalUnitPropPartSample target{},neighbor{};
        assert(io.SampleOriginalPart(io.authored,2,target)&&target==io.sample&&
            !target.healthBits&&target.definition==UINT32_MAX&&
            io.SampleOriginalPart(io.neighbor,0,neighbor)&&neighbor.prop.object!=target.prop.object&&
            neighbor.part!=target.part&&neighbor.prop.generation==target.prop.generation);
        result[10]=jint(1u+(target.prop.object-io.objects)/0x200u);
        result[11]=jint(neighbor.healthBits);result[12]=jint(neighbor.definition);
    }
    std::size_t used=16;
    if(phase==2){
        const jint fields[]={jint(row.sceneEpoch),jint(row.revision),jint(row.token>>32),
            jint(row.token&0xffffffffu),jint(row.sequence),jint(row.tick),jint(row.objectKey>>32),
            jint(row.objectKey&0xffffffffu),row.kind,row.state,row.partIndex,row.partCount,
            jint(row.partDefinition),jint(row.previousHealthBits)};
        for(jint word:fields)result[used++]=word;
    }
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartPartPoll;
    return out;
}


// A second distinct part of the SAME independently observed host object.
// Preserve the first endpoint, an untouched third part, and the neighbor.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartSecondPart(
    JNIEnv* env,jclass,jint count){
    if(!env||count<2||count>4)return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    auto& source=restartHostPartSources[std::size_t(count)];
    if(host.restartInputPoll!=5||!host.restartPartCaptured||host.restartSecondPartCaptured||
       !host.mission.MatchesCommitted(ticket)||!source.available)return nullptr;
    const auto generation=source.publication.Generation();
    OriginalUnitPropPartSample first{},before{},after{},untouched{},untouchedAfter{},neighbor{},neighborAfter{},firstAfter{};
    assert(source.SampleOriginalPart(source.authored,2,first)&&!first.healthBits&&first.definition==UINT32_MAX&&
        source.SampleOriginalPart(source.authored,0,before)&&before.healthBits==0x40A00000u&&before.definition==21&&
        source.SampleOriginalPart(source.authored,1,untouched)&&untouched.healthBits==0x40800000u&&untouched.definition==33&&
        source.SampleOriginalPart(source.neighbor,0,neighbor)&&before.prop==first.prop&&before.part!=first.part);
    source.sample=before;
    source.WriteEndpoint(before);
    const auto current=OriginalHostPropSourceScope{source.source.episode,
        unit_observation::World(source.memory),unit_observation::Scene(source.memory,source.source.world)>>8,
        unit_observation::Scene(source.memory,source.source.world)&255u,{}};
    OriginalHostPartDepletionPayload payload{};
    if(!source.SampleOriginalPart(source.authored,0,after)||
       !source.SampleOriginalPart(source.authored,2,firstAfter)||firstAfter!=first||
       !source.SampleOriginalPart(source.authored,1,untouchedAfter)||untouchedAfter!=untouched||
       !source.SampleOriginalPart(source.neighbor,0,neighborAfter)||neighborAfter!=neighbor||
       !BuildOriginalHostPartDepletionPayload(source.source,current,source.authored,before,after,
            source.publication.Generation(),payload)||source.publication.Generation()!=generation||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    const std::array<jint,20> result{
        jint(payload.episode),jint(payload.level),jint(payload.stage),jint(ticket.scene_epoch),
        43,jint(ticket.nonce>>32),jint(ticket.nonce&0xffffffffu),jint(ticket.participants),
        jint(payload.stableKey>>32),jint(payload.stableKey&0xffffffffu),
        payload.partIndex,payload.partCount,jint(payload.definition),jint(payload.previousHealthBits),
        5,5,jint(firstAfter.healthBits),jint(firstAfter.definition),
        jint(untouchedAfter.healthBits),jint(untouchedAfter.definition)};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    host.restartSecondPartCaptured=true;
    return out;
}

// After the first consumption, apply the next valid part event to the
// existing guest publication; no replacement or renewal of the source pair.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSecondPart(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frame,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>2||localAt<=0||
       bool(frame)!=(phase==1))return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const auto ticket=restartTicket(count);
    const auto key=restartKey(count,self);
    const uint64_t scene=uint64_t(6800+10*count+self),now=uint64_t(localAt);
    auto& io=stream.partIO;
    if(!host.restartSecondPartCaptured||host.restartInputPoll!=5||
       stream.restartPartPoll!=3||stream.restartSecondPartPoll+1u!=unsigned(phase)||
       stream.restartWorldPoll!=5||!host.mission.MatchesCommitted(ticket)||
       !stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    assert(stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.players.Tick()==5&&stream.npcs.Tick()==1&&
        stream.objects.CheckLocalLaunch(key)&&!stream.objects.Pending()&&!stream.objects.Poisoned()&&
        io.available&&io.publication.Generation()==7&&io.publications==1);
    const auto players=stream.players;
    const auto npcs=stream.npcs;
    const unsigned natural=((count+self)&1)!=0?1u:0u;
    OriginalUnitPropPartSample first{},second{},untouched{},neighbor{};
    assert(io.SampleOriginalPart(io.authored,2,first)&&!first.healthBits&&first.definition==UINT32_MAX&&
        io.SampleOriginalPart(io.authored,0,second)&&first.prop==second.prop&&first.part!=second.part&&
        io.SampleOriginalPart(io.authored,1,untouched)&&untouched.healthBits==0x40800000u&&untouched.definition==33&&
        io.SampleOriginalPart(io.neighbor,0,neighbor)&&neighbor.prop.object!=second.prop.object&&
        neighbor.healthBits==0x40400000u&&neighbor.definition==77&&
        io.writes==1u-natural+unsigned(phase==2)&&io.leasedWrites==io.writes&&
        io.observations==natural&&io.confirmations==natural);
    io.now=now;
    if(phase==1){
        assert(first==io.sample&&second.healthBits==0x40A00000u&&second.definition==21);
        io.secondWriteBaseline=io.writes;
        io.sample=second;
        constexpr jsize size=14;
        if(env->GetArrayLength(frame)!=size||env->ExceptionCheck())return nullptr;
        std::array<jint,size> raw{};
        env->GetIntArrayRegion(frame,0,size,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,size> words{};
        for(jsize i=0;i<size;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
    }
    auto authority=[&](const OriginalGuestLaunchMatchKey& current,uint32_t seq)noexcept{
        return SameOriginalGuestCanonicalScope(key,current)&&seq==5&&
            host.mission.MatchesCommitted(ticket)&&stream.mission.MatchesCommitted(ticket,uint8_t(self))&&
            stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now);
    };
    OriginalAuthorizedPartAdapter adapter(io,authority);
    OriginalHostObjectEvent row{};
    OriginalUnitPropKey authored{};
    if(phase==1)assert(stream.objects.PeekPart(key,row,authored)&&authored==io.authored&&
        row.sequence==5&&row.tick==5&&row.partIndex==0);
    const auto outcome=stream.objects.ApplyNext(adapter,key,scene);
    assert(outcome==(phase==1?OriginalObjectApplyResult::Applied:OriginalObjectApplyResult::Empty)&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&io.writes==2u-natural&&
        io.leasedWrites==io.writes&&io.observations==natural&&io.confirmations==natural);
    OriginalUnitPropPartSample firstAfter{},secondAfter{},untouchedAfter{},neighborAfter{};
    assert(io.SampleOriginalPart(io.authored,2,firstAfter)&&firstAfter==first&&
        io.SampleOriginalPart(io.authored,0,secondAfter)&&secondAfter==io.sample&&
        !secondAfter.healthBits&&secondAfter.definition==UINT32_MAX&&
        io.SampleOriginalPart(io.authored,1,untouchedAfter)&&untouchedAfter==untouched&&
        io.SampleOriginalPart(io.neighbor,0,neighborAfter)&&neighborAfter==neighbor&&
        io.publication.Generation()==7&&io.publications==1&&
        stream.players.SameAcceptedFrame(players,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    if(phase==1)assert(IsOriginalPartDepletion(second,secondAfter));
    else assert(second==secondAfter);
    const std::array<jint,18> header{
        jint(stream.objects.Pending()),phase==1?1:0,jint(io.writes),jint(io.leasedWrites),
        jint(io.observations),jint(io.confirmations),jint(io.publication.Generation()),jint(io.publications),
        jint(firstAfter.healthBits),jint(firstAfter.definition),jint(secondAfter.healthBits),jint(secondAfter.definition),
        jint(untouchedAfter.healthBits),jint(untouchedAfter.definition),jint(neighborAfter.healthBits),
        jint(neighborAfter.definition),jint(stream.players.Tick()),jint(stream.npcs.Tick())};
    std::array<jint,18+14> result{};
    std::size_t used=0;
    for(jint word:header)result[used++]=word;
    if(phase==1){
        const jint fields[]={jint(row.sceneEpoch),jint(row.revision),jint(row.token>>32),
            jint(row.token&0xffffffffu),jint(row.sequence),jint(row.tick),jint(row.objectKey>>32),
            jint(row.objectKey&0xffffffffu),row.kind,row.state,row.partIndex,row.partCount,
            jint(row.partDefinition),jint(row.previousHealthBits)};
        for(jint word:fields)result[used++]=word;
    }
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartSecondPartPoll;
    return out;
}


 // Independent observation of the remaining live third part. No claim
 // about a real host damage hook, source socket or engine memory.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartGapPart(
    JNIEnv* env,jclass,jint count){
    if(!env||count<2||count>4)return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    auto& io=restartHostPartSources[std::size_t(count)];
    if(host.restartInputPoll!=5||!host.restartSecondPartCaptured||host.restartGapPartCaptured||
       !host.mission.MatchesCommitted(ticket)||!io.available)return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self)
        if(sparseGuestWorlds[std::size_t(count)*5u+self].restartProgressPoll!=4)return nullptr;
    OriginalUnitPropPartSample first{},second{},before{},after{},neighbor{},check{};
    assert(io.SampleOriginalPart(io.authored,2,first)&&!first.healthBits&&first.definition==UINT32_MAX&&
        io.SampleOriginalPart(io.authored,0,second)&&!second.healthBits&&second.definition==UINT32_MAX&&
        io.SampleOriginalPart(io.authored,1,before)&&before.healthBits==0x40800000u&&before.definition==33&&
        io.SampleOriginalPart(io.neighbor,0,neighbor));
    io.sample=before;io.WriteEndpoint(before);
    OriginalHostPartDepletionPayload payload{};
    assert(io.SampleOriginalPart(io.authored,1,after)&&
        BuildOriginalHostPartDepletionPayload(io.source,io.source,io.authored,before,after,
            io.publication.Generation(),payload)&&
        io.SampleOriginalPart(io.authored,2,check)&&check==first&&
        io.SampleOriginalPart(io.authored,0,check)&&check==second&&
        io.SampleOriginalPart(io.neighbor,0,check)&&check==neighbor);
    const std::array<jint,14> result{jint(ticket.scene_epoch),43,jint(ticket.nonce>>32),
        jint(ticket.nonce&0xffffffffu),6,6,jint(payload.stableKey>>32),
        jint(payload.stableKey&0xffffffffu),4,1,payload.partIndex,payload.partCount,
        jint(payload.definition),jint(payload.previousHealthBits)};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    host.restartGapPartCaptured=true;
    return out;
}

// Continue the real detached host scheduler at ordinary later frames.
// The previous input report has aged out; no new control is fabricated.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartRecovery(
    JNIEnv* env,jclass,jint count,jint tick){
    if(!env||count<2||count>4||tick<6||tick>8)return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartInputPoll!=5||!host.restartGapPartCaptured||
       host.restartRecoveryCapture+6u!=unsigned(tick)||!host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self)
        if(sparseGuestWorlds[std::size_t(count)*5u+self].restartRecoveryPoll!=unsigned(tick-5))return nullptr;
    const auto now=Clock::time_point{milliseconds(400000L+1000L*count+600+10*tick)};
    const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(5+tick),now);
    assert(!scheduled.batch.freshPeerMask&&scheduled.acceptedPublicationTick==unsigned(tick));
    std::array<jint,3+3*28> result{};
    std::size_t used=0;
    result[used++]=jint(scheduled.batch.freshPeerMask);
    result[used++]=jint(scheduled.acceptedPublicationTick);
    result[used++]=jint(scheduled.publication.capturedAtMs);
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& p=scheduled.views.guests[self-2];
        assert(p.count==std::size_t(4+6*count));
        for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
    }
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartRecoveryCapture;
    return out;
}

// Same ticket, same FIFO, same local publication. The initial pause is
// elapsed receipt time, not a malformed frame or an artificial reset.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartRecovery(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray eventFrame,
    jintArray worldFrame,jintArray npcFrame,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>5||localAt<=0||
       bool(eventFrame)!=(phase==1)||bool(worldFrame)!=(phase>=2&&phase<=4)||
       bool(npcFrame)!=(phase==2))return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t scene=uint64_t(6800+10*count+self),at=uint64_t(localAt),now=at+3;
    auto& io=stream.partIO;
    if(!host.restartGapPartCaptured||host.restartRecoveryCapture!=unsigned(phase==5?3:phase-1)||
       stream.restartProgressPoll!=4||stream.restartSecondPartPoll!=2||
       stream.restartRecoveryPoll+1u!=unsigned(phase)||!host.mission.MatchesCommitted(ticket)||
       !stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    const unsigned natural=((count+self)&1)!=0?1u:0u;
    OriginalUnitPropPartSample first{},second{},third{},neighbor{};
    assert(io.SampleOriginalPart(io.authored,2,first)&&!first.healthBits&&first.definition==UINT32_MAX&&
        io.SampleOriginalPart(io.authored,0,second)&&!second.healthBits&&second.definition==UINT32_MAX&&
        io.SampleOriginalPart(io.authored,1,third)&&third.healthBits==(phase==5?0u:0x40800000u)&&
        third.definition==(phase==5?UINT32_MAX:33u)&&io.SampleOriginalPart(io.neighbor,0,neighbor)&&
        neighbor.healthBits==0x40400000u&&neighbor.definition==77&&
        io.writes==2u-natural+unsigned(phase==5)&&io.publication.Generation()==7&&io.publications==1&&
        stream.objects.CheckLocalLaunch(key)&&!stream.objects.Poisoned());
    const auto read=[&](jintArray arr,int expected,auto& words){
        if(!arr||env->GetArrayLength(arr)!=expected||env->ExceptionCheck())return false;
        std::array<jint,28> raw{};
        env->GetIntArrayRegion(arr,0,expected,raw.data());
        if(env->ExceptionCheck())return false;
        for(int i=0;i<expected;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        return true;
    };
    if(phase==1){
        assert(!stream.objects.Pending()&&!stream.players.Fresh(now)&&!stream.npcs.Fresh(now)&&
            !stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
        io.sample=third;io.secondWriteBaseline=io.writes;
        std::array<int32_t,14> words{};
        if(!read(eventFrame,14,words)||!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
    }
    if(npcFrame){
        std::array<int32_t,15> words{};
        if(!read(npcFrame,15,words)||words[1]!=2||
           !stream.npcs.IngestScoped(key,words.data(),words.size(),at+1,100,[now]{return now;}))return nullptr;
    }
    std::optional<CanonicalHumanFrame> pose;
    if(worldFrame){
        std::array<int32_t,28> words{};
        if(!read(worldFrame,4+6*count,words)||words[1]!=phase+4)return nullptr;
        pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(4+6*count)),at,80,[now]{return now;});
        if(!pose)return nullptr;
    }
    const bool coherent=stream.barrier.Observe(key,scene,stream.players,stream.npcs,now);
    assert(coherent==(phase>=4)&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)==coherent);
    // Preserve the same pinned appearance and consumer. Hide through the
    // ordinary loss of freshness, not an invented engine teardown.
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    const auto& beforeGap=stream.restartBeforeGap;
    assert(beforeGap.visibleMask==others&&beforeGap.sourceTick==5&&beforeGap.localLifetime==3);
    if(phase==4){
        PuppetPoseBatch accepted{};
        assert(pose&&stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto bodies=bo_story::ReadCommittedGuestPuppetValues(stream.mission,ticket,key,scene,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,now);
    assert(bool(bodies)==coherent);
    bo_story::CommittedBodyMotionDisplayState motion{};
    assert(stream.motion.Poll(ticket,uint8_t(self),3,43,bodies,motion));
    const auto& change=motion.display;
    assert(change.current.visibleMask==(coherent?others:0)&&
        change.retiredMask==(phase==1?others:0)&&change.addedMask==(phase==4?others:0)&&
        !change.movedMask&&change.replaceAll==(phase!=5));
    unsigned oldHistory=0;
    if(coherent){
        if(phase==4)stream.restartAfterGap=change.current;
        const auto& endpoint=stream.restartAfterGap;
        assert(endpoint.sourceTick==8&&change.current.sourceTick==8&&
            endpoint.receiptMs==change.current.receiptMs&&endpoint.localLifetime==3);
        PuppetPoseWindow window{};
        assert(stream.gate.ReadPinnedPoseWindow(ticket.scene_epoch,ticket.nonce,uint8_t(self),
            ticket.participants,true,true,stream.pool,stream.generations,now,window)&&
            window.hasPrevious&&window.previous.sourceTick==5&&window.previous.receiptMs==beforeGap.receiptMs&&
            now-window.previous.receiptMs>80&&now-window.previous.receiptMs<=350);
        oldHistory=1;
    }
    for(uint8_t id=1;id<=4;++id){
        const bool shown=coherent&&bool(others&(1u<<(id-1)));
        assert(motion.desiredClip[id]==(shown?1u:0u));
        if(shown)assert(bo_story::SameBodyDisplayAssignment(beforeGap.bodies[id],change.current.bodies[id]));
    }
    const uint64_t target=coherent?(beforeGap.receiptMs+stream.restartAfterGap.receiptMs)/2:at;
    PuppetDisplaySample sample{};
    assert(stream.sampler.Poll(stream.mission,ticket,key,scene,3,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,target,now,sample)&&
        sample.count==(coherent?count-1:0));
    if(coherent)assert(sample.fromTick==8&&sample.toTick==8&&
        sample.fromReceiptMs==stream.restartAfterGap.receiptMs&&
        sample.toReceiptMs==sample.fromReceiptMs&&sample.sampleMs==sample.fromReceiptMs);
    else assert(!sample.fromTick&&!sample.toTick&&!sample.sampleMs);
    const auto players=stream.players;const auto npcs=stream.npcs;
    io.now=now;
    unsigned authorityChecks=0;
    auto authority=[&](const OriginalGuestLaunchMatchKey& current,uint32_t seq)noexcept{
        ++authorityChecks;
        return SameOriginalGuestCanonicalScope(key,current)&&seq==6&&
            host.mission.MatchesCommitted(ticket)&&stream.mission.MatchesCommitted(ticket,uint8_t(self))&&
            stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now);
    };
    OriginalAuthorizedPartAdapter adapter(io,authority);
    OriginalHostObjectEvent row{};OriginalUnitPropKey authored{};
    if(phase<=4)assert(stream.objects.Pending()==1&&stream.objects.PeekPart(key,row,authored)&&
        authored==io.authored&&row.sequence==6&&row.tick==6&&row.partIndex==1);
    else assert(!stream.objects.Pending());
    const auto outcome=stream.objects.ApplyNext(adapter,key,scene);
    assert(outcome==(phase<=3?OriginalObjectApplyResult::Rejected:
        phase==4?OriginalObjectApplyResult::Applied:OriginalObjectApplyResult::Empty)&&
        stream.objects.Pending()==(phase<=3?1u:0u)&&!stream.objects.Poisoned()&&
        io.writes==2u-natural+unsigned(phase>=4)&&io.leasedWrites==io.writes&&
        io.observations==natural&&io.confirmations==natural&&
        (phase<=3?authorityChecks==1:phase==4?authorityChecks>1:authorityChecks==0));
    OriginalUnitPropPartSample after{};
    assert(io.SampleOriginalPart(io.authored,2,after)&&after==first&&
        io.SampleOriginalPart(io.authored,0,after)&&after==second&&
        io.SampleOriginalPart(io.neighbor,0,after)&&after==neighbor&&
        io.SampleOriginalPart(io.authored,1,after)&&after==io.sample&&
        (phase==4?IsOriginalPartDepletion(third,after):after==third)&&
        io.publication.Generation()==7&&io.publications==1);
    if(phase>=2)assert(stream.players.SameAcceptedFrame(players,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    std::array<jint,16+14+12+10*3> result{};
    const jint header[]={jint(stream.objects.Pending()),coherent?1:0,phase<=3?1:phase==4?2:0,
        jint(stream.players.Tick()),jint(stream.npcs.Tick()),stream.players.Fresh(now)?1:0,
        stream.npcs.Fresh(now)?1:0,jint(io.writes),jint(io.publication.Generation()),jint(after.healthBits),
        jint(after.definition),jint(first.healthBits),jint(second.healthBits),jint(neighbor.healthBits),
        jint(neighbor.definition),jint(io.publications)};
    std::size_t used=0;
    for(jint word:header)result[used++]=word;
    if(phase==4){
        const jint fields[]={jint(row.sceneEpoch),jint(row.revision),jint(row.token>>32),
            jint(row.token&0xffffffffu),jint(row.sequence),jint(row.tick),jint(row.objectKey>>32),
            jint(row.objectKey&0xffffffffu),row.kind,row.state,row.partIndex,row.partCount,
            jint(row.partDefinition),jint(row.previousHealthBits)};
        for(jint word:fields)result[used++]=word;
    }
    const jint appearance[]={change.current.visibleMask,change.retiredMask,change.addedMask,
        change.movedMask,change.replaceAll?1:0,jint(change.current.sourceTick),
        jint(sample.fromTick),jint(sample.toTick),jint(sample.sampleMs),sample.count,jint(oldHistory),
        jint(change.current.receiptMs)};
    for(jint word:appearance)result[used++]=word;
    for(uint8_t i=0;i<sample.count;++i){
        const auto& row=sample.humans[i];
        assert(bo_story::SameBodyDisplayAssignment(row,change.current.bodies[row.id])&&
            bo_story::SameBodyDisplayPose(row,change.current.bodies[row.id]));
        const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,
            jint(row.humanGeneration),jint(row.blankSlot),jint(row.lookSlot),jint(motion.desiredClip[row.id])};
        for(jint word:fields)result[used++]=word;
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartRecoveryPoll;
    return out;
}


 // Same guest reader after the gap. Missing capture is not a report;
 // the next independent physical sample may be a connected neutral.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartResumedPad(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>2||
       bool(raw)!=(phase==2)||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll+1u!=unsigned(phase)||host.restartRecoveryCapture!=3||
       host.restartResumedInputPoll!=2||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(bool(report)==(phase==2)&&after==serial+unsigned(phase==2));
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartResumedPadPoll;stream.padReadAt=at;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartOrdinaryPad(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<2||phase>3||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll+2u!=unsigned(phase)||host.restartRecoveryCapture!=3||
       host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartOrdinaryPadPoll;stream.padReadAt=at;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartStaggeredPad(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase!=1&&phase!=3)||(phase==3&&self!=2)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(phase==1?0:1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartStaggeredPadPoll;stream.padReadAt=at;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartStationaryLookActions(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>2)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartStationaryLookActionsPoll;stream.padReadAt=at;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartOrthogonalPadSwitch(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>2)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartOrthogonalPadSwitchPoll;stream.padReadAt=at;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartIndependentActionRelease(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>3)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartIndependentActionReleasePoll;stream.padReadAt=at;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartInterleavedFreshPadReports(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>2)||self!=phase+1||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=0||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartInterleavedFreshPadReportsPoll;stream.padReadAt=at;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartHeldPadRefresh(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase!=1||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=0||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=0||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartHeldPadRefreshPoll;stream.padReadAt=at;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartIndependentLookRecenter(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>2)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartIndependentLookRecenterPoll;stream.padReadAt=at;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartAnalogActionThreshold(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>3)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=2||
       stream.restartAnalogActionThresholdPoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartAnalogActionThresholdPoll;stream.padReadAt=at;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartAxisBoundary(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>3)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=2||
       stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartAxisBoundaryPoll;stream.padReadAt=at;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartLookRange(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>3)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=2||
       stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartLookRangePoll;stream.padReadAt=at;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartSameMillisecond(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>2)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=2||
       stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=12||env->ExceptionCheck())return nullptr;
        std::array<jint,12> words{};
        env->GetIntArrayRegion(raw,0,12,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<12;++i){
            if(i%6<4){if(words[i]<-32768||words[i]>32767)return nullptr;}
            else if(words[i]<0||words[i]>255)return nullptr;
        }
        // Two real fixture captures in lock/serial order with the same
        // clock. No reader or sequence allocation between them.
        for(unsigned base=0;base<12;base+=6){
            OriginalLocalPadFrame sample{};
            sample.connected=true;sample.fromTouch=(self&1)!=0;
            sample.lx=int16_t(words[base]);sample.ly=int16_t(words[base+1]);
            sample.rx=int16_t(words[base+2]);sample.ry=int16_t(words[base+3]);
            sample.a=uint8_t(words[base+4]);sample.rightTrigger=uint8_t(words[base+5]);
            stream.padTap.Capture(sample,at-1);
            assert(stream.padTap.CaptureSerial()==serial+1u+base/6u);
        }
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+2u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartSameMillisecondPoll;stream.padReadAt=at;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartQueuedPad(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>2)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=2||
       stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(!raw||at<5||at-3<=stream.padReadAt||env->GetArrayLength(raw)!=12||env->ExceptionCheck())return nullptr;
    std::array<jint,12> words{};
    env->GetIntArrayRegion(raw,0,12,words.data());
    if(env->ExceptionCheck())return nullptr;
    for(unsigned i=0;i<12;++i){
        if(i%6<4){if(words[i]<-32768||words[i]>32767)return nullptr;}
        else if(words[i]<0||words[i]>255)return nullptr;
    }
    std::array<jint,20> result{};
    for(unsigned k=0;k<2;++k){
        const unsigned base=6*k;
        const uint64_t readAt=at-(k==0?3u:0u);
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[base]);sample.ly=int16_t(words[base+1]);
        sample.rx=int16_t(words[base+2]);sample.ry=int16_t(words[base+3]);
        sample.a=uint8_t(words[base+4]);sample.rightTrigger=uint8_t(words[base+5]);
        stream.padTap.Capture(sample,readAt-1);
        const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
            uint32_t(6800+10*count+self),readAt);
        const auto after=stream.padTap.CaptureSerial();
        assert(report&&report->ageMs==1&&after==serial+k+1u);
        const auto command=QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
            report->a,report->rightTrigger);
        const jint fields[]={1,jint(after),jint(report->ageMs),command.moveX,command.moveY,
            report->rx,report->ry,command.fire?1:0,command.jump?1:0,report->fromTouch?1:0};
        for(unsigned i=0;i<10;++i)result[10*k+i]=fields[i];
    }
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartQueuedPadPoll;stream.padReadAt=at;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartMotionAgeSplit(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>2)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=2||
       stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartMotionAgeSplitPoll;stream.padReadAt=at;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartPollLimit(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>6)||(self==2&&phase!=1&&phase!=6)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=2||
       stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=2||stream.restartPollLimitPoll!=unsigned(self==2?(phase==6?1:0):phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll!=2||host.restartPollLimitPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=(self&1)!=0;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1);
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartPollLimitPoll;stream.padReadAt=at;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartControlSourceSwitch(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jboolean fromTouch,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>2)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=2||
       stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=2||stream.restartPollLimitPoll!=unsigned(self==2?2:6)||stream.restartControlSourceSwitchPoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll!=2||host.restartPollLimitPoll!=6||host.restartControlSourceSwitchPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=fromTouch==JNI_TRUE;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1&&report->fromTouch==(fromTouch==JNI_TRUE));
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartControlSourceSwitchPoll;stream.padReadAt=at;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartSchedulerSkip(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jboolean fromTouch,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>2)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=2||
       stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=2||stream.restartPollLimitPoll!=unsigned(self==2?2:6)||stream.restartControlSourceSwitchPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||stream.restartSchedulerSkipCapturePoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll!=2||host.restartPollLimitPoll!=6||host.restartControlSourceSwitchPoll!=2||host.restartSchedulerSkipPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=fromTouch==JNI_TRUE;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1&&report->fromTouch==(fromTouch==JNI_TRUE));
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerSkipCapturePoll;stream.padReadAt=at;
    return out;
}


// Same host control consumer, inbox and scheduler. Observe expiry before
// accepting the later sequence; one clear, then a quiet poll, then new input.
// No scene rebind, forged release, or real input/actor write.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartResumedInput(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>3||bool(envelope)!=(phase==3)||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=(phase==3?2u:0u))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*(count-1)||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),count-1};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(count-1))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==(phase==3?remote:0)&&current.clearedMask==(phase==1?remote:0)&&
        current.current.freshMask==(phase==3?remote:0));
    std::array<jint,8+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    if(phase==3){
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,14,now);
        assert(scheduled.batch.freshPeerMask==remote&&scheduled.acceptedPublicationTick==9&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            assert(pad.connected&&pad.port==id-1&&pad.sequence==2);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartResumedInputPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartOrdinaryPad(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>3||bool(envelope)!=(phase>=2)||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=unsigned(phase-1))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*(count-1)||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),count-1};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(count-1))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==(phase>=2?remote:0)&&current.clearedMask==(phase==1?remote:0)&&
        current.current.freshMask==(phase>=2?remote:0));
    std::array<jint,8+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(14+phase),now);
        assert(scheduled.batch.freshPeerMask==(phase==1?0:remote)&&scheduled.acceptedPublicationTick==uint32_t(9+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            assert(pad.connected==(phase>=2)&&pad.port==(phase>=2?id-1:0)&&pad.sequence==(phase>=2?uint32_t(phase+1):0u));
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartOrdinaryInputPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartStaggeredPad(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>3||bool(envelope)!=(phase!=2)||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(phase==3&&self==2?2:1))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=phase==1?count-1:phase==3?1:0;
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    unsigned deadlineChecks=0;
    if(phase==1){
        TrustedHumanCommand row{};
        assert(host.inbox.Fresh(2,row,at+milliseconds(40))&&row.sequence==5&&
            !host.inbox.Fresh(2,row,at+milliseconds(41)));
        for(uint8_t id=3;id<=uint8_t(count);++id)
            assert(host.inbox.Fresh(id,row,at+milliseconds(41))&&row.sequence==5);
        deadlineChecks=1;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=uint8_t(phase==2?remote&~2u:remote);
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==(phase==1?remote:phase==3?2u:0u)&&current.clearedMask==(phase==2?2u:0u)&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(deadlineChecks)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(17+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(12+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const bool present=(fresh&(1u<<(id-1)))!=0;
            assert(pad.connected==present&&pad.port==(present?id-1:0)&&pad.sequence==(present?(id==2&&phase==3?6u:5u):0u));
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartStaggeredInputPoll;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartStationaryLookActions(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>2||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==remote&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(20+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(15+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const bool fire=phase==2&&id!=3,jump=phase==2&&id!=2;
            const uint32_t sequence=uint32_t((id==2?6:5)+phase);
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                !pad.lx&&!pad.ly&&pad.rx==1000*id&&pad.ry==-1200*id&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==-700*id);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartStationaryLookActionsPoll;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartOrthogonalPadSwitch(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>2||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==remote&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(22+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(17+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const bool fire=id!=3,jump=id!=2;
            const uint32_t sequence=uint32_t((id==2?8:7)+phase);
            const int lx=id==2&&phase==1?8192:id==3&&phase==2?-8192:0;
            const int ly=id==2&&phase==2?8192:id==3&&phase==1?-8192:0;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==1000*id&&pad.ry==-1200*id&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==-700*id);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartOrthogonalPadSwitchPoll;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartIndependentActionRelease(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>3||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==remote&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(24+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(19+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const bool fire=phase==1||(phase==2&&id!=2)||(phase==3&&id==2);
            const bool jump=phase==1||(phase==2&&id!=3)||(phase==3&&id==3);
            const uint32_t sequence=uint32_t((id==2?10:9)+phase);
            const int lx=id==2?8192:id==3?-8192:0;
            const int ly=id==2?-8192:id==3?8192:0;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==1000*id&&pad.ry==-1200*id&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==-700*id);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartIndependentActionReleasePoll;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartInterleavedFreshPadReports(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>3||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||(self==3&&phase>=2)))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const uint8_t sender=phase==1?2:phase==2&&count>=3?3:0;
    const unsigned offered=sender?1u:0u;
    const uint8_t changed=sender?uint8_t(1u<<(sender-1)):0;
    if(bool(envelope)!=(offered!=0))return nullptr;
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=jsize(13+9*offered)||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),int32_t(offered)};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==changed&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(27+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(22+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const bool updated=id==2||(id==3&&phase>=2);
            const bool fire=id==3&&updated,jump=id==2||(id==3&&!updated);
            const uint32_t sequence=id==2?14u:updated?13u:12u;
            const int lx=id==3?(updated?8192:-8192):0;
            const int ly=id==2?8192:id==3&&!updated?8192:0;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==(updated?-1000*id:1000*id)&&
                pad.ry==(updated?1200*id:-1200*id)&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==(updated?700*id:-700*id));
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartInterleavedFreshPadReportsPoll;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartHeldPadRefresh(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>2||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1)
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const unsigned offered=phase==1?unsigned(count-1):0u;
    const uint8_t changed=phase==1?uint8_t(ticket.participants&~1u):0;
    if(bool(envelope)!=(offered!=0))return nullptr;
    const auto base=Clock::time_point{milliseconds(400000+1000*count)};
    std::array<TrustedHumanCommand,5> previous{};
    unsigned proof=0;
    if(phase==1){
        for(uint8_t id=2;id<=uint8_t(count);++id){
            assert(host.inbox.Fresh(id,previous[id],now)&&
                previous[id].sequence==(id==2?14u:id==3?13u:12u));
        }
    }
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=jsize(13+9*offered)||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),int32_t(offered)};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    for(uint8_t id=2;id<=uint8_t(count);++id){
        TrustedHumanCommand row{};
        assert(host.inbox.Fresh(id,row,now)&&row.sequence==(id==2?15u:id==3?14u:13u));
        if(phase==1){
            auto prior=previous[id];
            assert(row.sequence==prior.sequence+1u);
            prior.sequence=row.sequence;
            assert(SameHostControlCommand(prior,row));
        }else{
            const auto oldDeadline=base+milliseconds((id==2?1392:id==3?1412:1372)+75);
            const auto renewedDeadline=base+milliseconds(1442+75);
            assert(now>oldDeadline&&now<renewedDeadline);
            TrustedHumanCommand edge{};
            assert(host.inbox.Fresh(id,edge,renewedDeadline)&&SameHostControlCommand(row,edge)&&
                !host.inbox.Fresh(id,edge,renewedDeadline+milliseconds(1)));
        }
        ++proof;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==changed&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(proof)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(30+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(25+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const bool a=id==2,b=id==3,moving=a||b;
            const uint32_t sequence=a?15u:b?14u:13u;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==(b?8192:0)&&pad.ly==(a?8192:0)&&
                pad.rx==(moving?-1000*id:1000*id)&&pad.ry==(moving?1200*id:-1200*id)&&
                pad.analog[0]==(a?255:0)&&pad.analog[7]==(b?255:0)&&
                pad.yawCentiDegrees==(moving?700*id:-700*id));
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartHeldPadRefreshPoll;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartIndependentLookRecenter(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>2||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==remote&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(32+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(27+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const bool fire=id==3,jump=id==2;
            const uint32_t sequence=uint32_t((id==2?15:id==3?14:13)+phase);
            const int lx=id==3?8192:0,ly=id==2?8192:0;
            const int rx=id==4?4000:id==3&&phase==1?-3000:0;
            const int ry=id==4?-4800:id==2&&phase==1?2400:0;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==(id==4?-700*id:700*id));
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartIndependentLookRecenterPoll;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartAnalogActionThreshold(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>3||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=2||stream.restartAnalogActionThresholdPoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==remote&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(34+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(29+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const bool fire=id==2?phase!=2:phase==2;
            const bool jump=id==2?phase>=2:id==3?phase==1:phase==2;
            const uint32_t sequence=uint32_t((id==2?17:id==3?16:15)+phase);
            const int lx=id==3?8192:0,ly=id==2?8192:0;
            const int rx=id==4?4000:0,ry=id==4?-4800:0;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==(id==4?-700*id:700*id));
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartAnalogActionThresholdPoll;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartAxisBoundary(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>3||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=2||stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==remote&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(37+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(32+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const bool fire=id!=2,jump=id!=3;
            const uint32_t sequence=uint32_t((id==2?20:id==3?19:18)+phase);
            // Independently fixed expected host representatives (not an
            // invocation of the converter being exercised).
            constexpr int axes[3][3][2]={
                {{0,0},{4097,-4097},{-32768,32767}},
                {{4097,-4097},{-32768,32767},{0,0}},
                {{32767,-32768},{0,0},{-4097,4097}}
            };
            const int lx=axes[id-2][phase-1][0],ly=axes[id-2][phase-1][1];
            const int rx=1000*id,ry=-1200*id;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==(id==4?-700*id:700*id));
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartAxisBoundaryPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartLookRange(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>3||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=2||stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==remote&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(40+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(35+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const bool fire=id!=2,jump=id!=3;
            const uint32_t sequence=uint32_t((id==2?23:id==3?22:21)+phase);
            // Literal signed look endpoints and separate absolute yaw.
            constexpr int look[3][3][3]={
                {{1,-1,18000},{32767,-32768,-18000},{-32768,32767,0}},
                {{32767,-32768,-18000},{-32768,32767,0},{1,-1,18000}},
                {{-32768,32767,0},{1,-1,18000},{32767,-32768,-18000}}
            };
            const int lx=id==2?8192:0,ly=id==3?-8192:0;
            const int rx=look[id-2][phase-1][0],ry=look[id-2][phase-1][1];
            const int yaw=look[id-2][phase-1][2];
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==yaw);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartLookRangePoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSameMillisecond(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>2||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=2||stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==remote&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(43+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(38+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const uint32_t sequence=uint32_t((id==2?26:id==3?25:24)+phase);
            // Independently fixed latest reports, never the superseded ones.
            constexpr int latest[3][2][6]={
                {{0,0,0,-600,0,0},{-8192,0,-500,600,255,0}},
                {{0,-8192,0,0,0,0},{0,8192,0,0,0,255}},
                {{0,8192,-900,1000,255,255},{0,0,0,0,0,0}}
            };
            const auto& want=latest[id-2][phase-1];
            const int lx=want[0],ly=want[1],rx=want[2],ry=want[3];
            const bool jump=want[4]==255,fire=want[5]==255;
            const int yaw=id==4?-700*id:700*id;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==yaw);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartSameMillisecondPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartQueuedPad(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>2||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=2||stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==remote&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(45+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(40+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const uint32_t sequence=uint32_t((id==2?28:id==3?27:26)+2*phase);
            // Independently fixed latest reports, never the superseded ones.
            constexpr int latest[3][2][6]={
                {{0,8192,123,-456,255,0},{-8192,0,-123,456,0,255}},
                {{8192,0,-789,987,0,255},{0,-8192,789,-987,0,0}},
                {{0,0,-111,222,0,0},{8192,-8192,111,-222,255,255}}
            };
            const auto& want=latest[id-2][phase-1];
            const int lx=want[0],ly=want[1],rx=want[2],ry=want[3];
            const bool jump=want[4]==255,fire=want[5]==255;
            const int yaw=id==4?-700*id:700*id;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==yaw);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartQueuedPadPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartMotionAgeSplit(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>2||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=2||stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1-(phase==1?1:0);
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=uint8_t(phase==1?remote&~2u:remote);
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==fresh&&current.clearedMask==(phase==1?2u:0u)&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(47+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(42+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const uint32_t sequence=uint32_t((id==2?32:id==3?31:30)+phase);
            const bool absent=phase==1&&id==2;
            if(absent){
                assert(!pad.connected&&!pad.sequence&&!pad.lx&&!pad.ly&&!pad.rx&&!pad.ry&&
                    !pad.analog[0]&&!pad.analog[7]&&!pad.yawCentiDegrees);
                for(unsigned i=0;i<10;++i)result[used++]=0;
                continue;
            }
            // Literal expected eligible reports. Phase1 peer2 never enters JNI.
            constexpr int latest[3][2][6]={
                {{8192,8192,111,-222,255,255},{0,-8192,333,-444,0,0}},
                {{-8192,0,555,-666,0,255},{8192,0,-555,666,255,0}},
                {{0,8192,777,-888,255,0},{-8192,0,-777,888,0,255}}
            };
            const auto& want=latest[id-2][phase-1];
            const int lx=want[0],ly=want[1],rx=want[2],ry=want[3];
            const bool jump=want[4]==255,fire=want[5]==255;
            const int yaw=id==4?-700*id:700*id;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==yaw);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartMotionAgeSplitPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartPollLimit(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>6||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll!=2||host.restartPollLimitPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=2||stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=2||stream.restartPollLimitPoll!=unsigned(self==2?(phase==6?2:1):phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const bool newPeer2=phase==1||phase==6;
    const auto offered=count-2+(newPeer2?1:0);
    // The fourth subsequent ingest happens at +40ms, below both
    // clock budgets. The retained command must still be fresh immediately
    // before that ingest (three previous valid scoped replies).
    assert(localAt==400000+1000*count+2813+10*phase);
    if(phase==5){
        TrustedHumanCommand before{};
        assert(host.inbox.Fresh(2,before,now)&&before.sequence==35&&
            before.x==250&&before.flags==1);
    }
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=uint8_t(phase==5?remote&~2u:remote);
    const auto changed=uint8_t(newPeer2?remote:remote&~2u);
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==changed&&current.clearedMask==(phase==5?2u:0u)&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(49+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(44+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const uint32_t sequence=uint32_t(id==2?(phase==6?36:35):(id==3?33:32)+phase);
            const bool absent=phase==5&&id==2;
            if(absent){
                assert(!pad.connected&&!pad.sequence&&!pad.lx&&!pad.ly&&!pad.rx&&!pad.ry&&
                    !pad.analog[0]&&!pad.analog[7]&&!pad.yawCentiDegrees);
                for(unsigned i=0;i<10;++i)result[used++]=0;
                continue;
            }
            // Literal retained values before the independent poll limit,
            // then a new peer2 report. Other peers renew every reply.
            constexpr int latest[3][2][6]={
                {{8192,0,111,-222,0,255},{-8192,8192,-111,222,255,0}},
                {{0,-8192,333,-444,255,0},{0,-8192,333,-444,255,0}},
                {{-8192,0,-555,666,255,255},{-8192,0,-555,666,255,255}}
            };
            const auto& want=latest[id-2][phase==6?1:0];
            const int lx=want[0],ly=want[1],rx=want[2],ry=want[3];
            const bool jump=want[4]==255,fire=want[5]==255;
            const int yaw=id==4?-700*id:700*id;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==yaw);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartPollLimitPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartControlSourceSwitch(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>2||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll!=2||host.restartPollLimitPoll!=6||host.restartControlSourceSwitchPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=2||stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=2||stream.restartPollLimitPoll!=unsigned(self==2?2:6)||stream.restartControlSourceSwitchPoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    assert(localAt==400000+1000*count+2900+10*phase);
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    const auto changed=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==changed&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(55+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(50+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const uint32_t sequence=uint32_t((id==2?36:id==3?39:38)+phase);
            // Same held inputs across source provenance change, then valid
            // independent new input including a connected neutral peer2.
            constexpr int latest[3][2][6]={
                {{-8192,8192,-111,222,255,0},{0,0,0,0,0,0}},
                {{0,-8192,333,-444,255,0},{8192,0,-333,444,0,255}},
                {{-8192,0,-555,666,255,255},{0,8192,555,-666,0,255}}
            };
            const auto& want=latest[id-2][phase-1];
            const int lx=want[0],ly=want[1],rx=want[2],ry=want[3];
            const bool jump=want[4]==255,fire=want[5]==255;
            const int yaw=id==4?-700*id:700*id;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==yaw);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartControlSourceSwitchPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSchedulerSkip(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase<1||phase>2||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll!=2||host.restartPollLimitPoll!=6||host.restartControlSourceSwitchPoll!=2||host.restartSchedulerSkipPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=2||stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=2||stream.restartPollLimitPoll!=unsigned(self==2?2:6)||stream.restartControlSourceSwitchPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||stream.restartSchedulerSkipCapturePoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    assert(localAt==400000+1000*count+2920+20*phase);
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    const auto changed=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==changed&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(57+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(52+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const uint32_t sequence=uint32_t((id==2?38:id==3?41:40)+phase);
            // Independent ordinary reports continue for every guest,
            // even when a receiver misses one world publication.
            constexpr int latest[3][2][6]={
                {{8192,0,222,-111,0,255},{8192,-8192,-222,111,255,0}},
                {{0,8192,-444,333,255,0},{-8192,0,444,-333,0,255}},
                {{8192,-8192,666,-555,0,255},{0,8192,-666,555,255,255}}
            };
            const auto& want=latest[id-2][phase-1];
            const int lx=want[0],ly=want[1],rx=want[2],ry=want[3];
            const bool jump=want[4]==255,fire=want[5]==255;
            const int yaw=id==4?-700*id:700*id;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==yaw);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartSchedulerSkipPoll;
    return out;
}


// Consume the actual scheduler-backed Java world projection through the
// existing receiver inbox and fixed appearance assignment. Detached only.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_consumeRestartSchedulerGuestReadback(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray packed,jlong receipt){
    if(!env||!packed||count<2||count>4||self<2||self>count||phase<1||phase>2||receipt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(receipt),now=at+2,scene=uint64_t(6800+10*count+self);
    const auto tick=uint32_t(50+phase);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    if(host.restartControlSourceSwitchPoll!=unsigned(phase)||
        stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
        stream.restartControlSourceSwitchPoll!=unsigned(phase)||
        stream.restartSchedulerGuestReadbackPoll+1u!=unsigned(phase)||
        at!=base+918u+10u*unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto length=env->GetArrayLength(packed);
    if(length!=4+6*count||env->ExceptionCheck())return nullptr;
    std::array<jint,28> raw{};env->GetIntArrayRegion(packed,0,length,raw.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,28> words{};
    for(jsize i=0;i<length;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
    const auto oldNpcs=stream.npcs;
    const auto generations=stream.generations;
    const auto npcWrites=stream.restartNpcIO.writes,objectWrites=stream.restartObjectRing.writes;
    assert(stream.players.Tick()==uint32_t(phase==1?35+count:51)&&
        stream.players.Fresh(now)&&stream.npcs.Tick()==36&&stream.npcs.Fresh(now)&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&objectWrites==120);
    const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
        stream.players,std::span<const int32_t>(words.data(),std::size_t(length)),at,80,[now]{return now;});
    if(!pose||pose->tick!=tick||pose->receiptMs!=at)return nullptr;
    assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    OriginalHostAvatar excluded{};
    assert(!stream.players.ReadRemote(uint8_t(self),now,excluded)&&
        stream.players.HasPlayer(uint8_t(self),now));
    bo_story::GuestTeamBattleView battle{};
    assert(bo_story::PrepareGuestTeamBattleView(key,scene,stream.barrier,stream.players,stream.npcs,
        [now]{return now;},battle)&&battle.humanTick==tick&&battle.npcTick==36&&
        battle.allyCount==count-1&&battle.npcCount==32);
    PuppetPoseBatch accepted{};
    assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    const auto bodies=bo_story::ReadCommittedGuestPuppetValues(stream.mission,ticket,key,scene,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,now);
    assert(bodies&&bodies->sourceTick==tick&&bodies->receiptMs==at&&bodies->count==count-1&&
        stream.npcs.SameAcceptedFrame(oldNpcs,now)&&stream.generations==generations&&
        stream.restartNpcIO.writes==npcWrites&&stream.restartObjectRing.writes==objectWrites);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    std::array<jint,8+12*3+6*32> result{};
    std::size_t used=0;
    const jint header[]={jint(battle.humanTick),jint(battle.npcTick),jint(bodies->receiptMs),
        jint(others),battle.allyCount,battle.npcCount,1,0};
    for(jint word:header)result[used++]=word;
    for(uint8_t i=0;i<battle.allyCount;++i){
        const auto& row=battle.allies[i];
        assert(row.id!=self);
        const jint fields[]={row.id,row.x,row.y,row.z,row.yaw,row.flags};
        for(jint word:fields)result[used++]=word;
    }
    // Output in stable peer order independently of the gate's internal order.
    for(uint8_t id=1;id<=uint8_t(count);++id)if(id!=self){
        unsigned matched=0;
        for(uint8_t i=0;i<bodies->count;++i){
            const auto& row=bodies->humans[i];
            if(row.id!=id)continue;
            const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags};
            for(jint word:fields)result[used++]=word;
            ++matched;
        }
        assert(matched==1);
    }
    for(uint8_t i=0;i<battle.npcCount;++i){
        const auto& row=battle.npcs[i];
        const jint fields[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:fields)result[used++]=word;
    }
    assert(used==8u+12u*unsigned(count-1)+6u*32u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerGuestReadbackPoll;
    return out;
}

// Observe the resumed host pose through the same qualified guest inbox,
// alongside the still-current independent NPC frame. No local prediction.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_consumeRestartResumedWorld(
    JNIEnv* env,jclass,jint count,jint self,jintArray frame,jlong localAt){
    if(!env||!frame||count<2||count>4||self<2||self>count||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt),now=at+3,scene=uint64_t(6800+10*count+self);
    if(host.restartResumedInputPoll!=3||stream.restartRecoveryPoll!=5||stream.restartResumedWorld||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto n=env->GetArrayLength(frame);
    if(n!=4+6*count||env->ExceptionCheck())return nullptr;
    std::array<jint,28> raw{};
    env->GetIntArrayRegion(frame,0,n,raw.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,28> words{};
    for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
    const auto oldNpcs=stream.npcs;
    const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
        stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),at,80,[now]{return now;});
    if(!pose||pose->tick!=9)return nullptr;
    assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.npcs.Tick()==2&&stream.npcs.SameAcceptedFrame(oldNpcs,now)&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    auto& io=stream.partIO;
    const unsigned natural=((count+self)&1)!=0?1u:0u;
    OriginalUnitPropPartSample endpoint{},neighbor{};
    for(uint8_t part=0;part<3;++part)
        assert(io.SampleOriginalPart(io.authored,part,endpoint)&&!endpoint.healthBits&&endpoint.definition==UINT32_MAX);
    assert(io.SampleOriginalPart(io.neighbor,0,neighbor)&&neighbor.healthBits==0x40400000u&&neighbor.definition==77&&
        io.publication.Generation()==7&&io.writes==3u-natural&&io.leasedWrites==io.writes);
    bo_story::GuestTeamBattleView battle{};
    assert(bo_story::PrepareGuestTeamBattleView(key,scene,stream.barrier,stream.players,stream.npcs,
        [now]{return now;},battle)&&battle.humanTick==9&&battle.npcTick==2&&
        battle.allyCount==count-1&&battle.npcCount==2);
    // Resume interpolation only BETWEEN the two current post-gap endpoints.
    PuppetPoseBatch accepted{};
    assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    const auto bodies=bo_story::ReadCommittedGuestPuppetValues(stream.mission,ticket,key,scene,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,now);
    assert(bodies&&bodies->sourceTick==9&&bodies->receiptMs==at);
    bo_story::CommittedBodyMotionDisplayState motion{};
    assert(stream.motion.Poll(ticket,uint8_t(self),3,43,bodies,motion));
    const auto& change=motion.display;
    const auto& prior=stream.restartAfterGap;
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    const auto moved=uint8_t(others&4u); // only peer 3 moved in the fixture
    assert(prior.sourceTick==8&&prior.receiptMs+20==at&&prior.visibleMask==others&&
        change.current.visibleMask==others&&!change.retiredMask&&!change.addedMask&&
        change.movedMask==moved&&!change.replaceAll&&change.current.sourceTick==9);
    const uint64_t midpoint=prior.receiptMs+10;
    PuppetDisplaySample sample{};
    assert(stream.sampler.Poll(stream.mission,ticket,key,scene,3,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,midpoint,now,sample)&&
        sample.count==count-1&&sample.fromTick==8&&sample.toTick==9&&
        sample.fromReceiptMs==prior.receiptMs&&sample.toReceiptMs==at&&sample.sampleMs==midpoint);
    for(uint8_t i=0;i<sample.count;++i){
        const auto& row=sample.humans[i];
        const auto& current=change.current.bodies[row.id];
        assert(bo_story::SameBodyDisplayAssignment(row,current)&&
            bo_story::SameBodyDisplayAssignment(prior.bodies[row.id],current)&&
            bo_story::SameBodyDisplayAssignment(stream.restartBeforeGap.bodies[row.id],current)&&
            motion.desiredClip[row.id]==1);
    }
    std::array<jint,9+3*6+2*6+12+3*10> result{};
    std::size_t used=0;
    const jint header[]={9,2,jint(pose->receiptMs),battle.allyCount,battle.npcCount,
        jint(io.writes),jint(io.publication.Generation()),jint(stream.objects.Pending()),3};
    for(jint word:header)result[used++]=word;
    for(uint8_t i=0;i<battle.allyCount;++i){
        const auto& row=battle.allies[i];
        const jint fields[]={row.id,row.x,row.y,row.z,row.yaw,row.flags};
        for(jint word:fields)result[used++]=word;
    }
    for(uint8_t i=0;i<battle.npcCount;++i){
        const auto& row=battle.npcs[i];
        const jint fields[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:fields)result[used++]=word;
    }
    const jint appearance[]={change.current.visibleMask,change.retiredMask,change.addedMask,
        change.movedMask,change.replaceAll?1:0,jint(change.current.sourceTick),
        jint(sample.fromTick),jint(sample.toTick),jint(sample.fromReceiptMs),jint(sample.toReceiptMs),
        jint(sample.sampleMs),sample.count};
    for(jint word:appearance)result[used++]=word;
    for(uint8_t i=0;i<sample.count;++i){
        const auto& row=sample.humans[i];
        const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,
            jint(row.humanGeneration),jint(row.blankSlot),jint(row.lookSlot),jint(motion.desiredClip[row.id])};
        for(jint word:fields)result[used++]=word;
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    stream.restartResumedWorld=true;
    return out;
}


 // Independently arriving complete NPC frames must not accept another
 // human pose, advance its history, or renew its earlier receive budget.
 // All rows and clocks remain synthetic; no engine callback is involved.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartNpcOnly(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray npcFrame,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>3||
        bool(npcFrame)!=(phase<=2)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t humanAt=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(host.restartNpcCaptures!=unsigned(phase==1?3:4)||!stream.restartResumedWorld||
        stream.restartGapProgressPoll!=6||stream.restartNpcOnlyPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=humanAt+(phase==1?25u:phase==2?70u:81u))return nullptr;
    const bool shown=phase<=2;
    const auto priorPlayers=stream.players;
    assert(priorPlayers.Tick()==9&&priorPlayers.Fresh(now)==shown&&
        priorPlayers.Fresh(humanAt+80)&&!priorPlayers.Fresh(humanAt+81));
    if(npcFrame){
        std::array<jint,15> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,15> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(words[1]!=phase+2||words[2]!=2||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,100,[now]{return now;}))
            return nullptr;
    }
    const auto npcTick=uint32_t(phase==1?3:4);
    assert(stream.npcs.Tick()==npcTick&&stream.npcs.Fresh(now)&&stream.npcs.MatchesSourceScope(key));
    OriginalNpcValue removed{},added{};
    const uint8_t removedSlot=phase==1?22:5,addedSlot=phase==1?17:29;
    assert(!stream.npcs.Read(removedSlot,now,removed)&&stream.npcs.Read(addedSlot,now,added)&&
        added.healthCenti>0&&!added.flags);
    if(phase==1){
        OriginalNpcValue dead{};
        assert(stream.npcs.Read(5,now,dead)&&dead.healthCenti==0&&dead.flags==1);
    }
    const bool coherent=stream.barrier.Observe(key,scene,stream.players,stream.npcs,now);
    assert(coherent==shown&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)==shown);
    const auto clock=[now]{return now;};
    bo_story::GuestTeamBattleView battle{};
    assert(bo_story::PrepareGuestTeamBattleView(key,scene,stream.barrier,stream.players,
        stream.npcs,clock,battle)==shown);
    const auto bodies=bo_story::ReadCommittedGuestPuppetValues(stream.mission,ticket,key,scene,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
        true,true,now);
    assert(bool(bodies)==shown);
    // Even the wider raw pose window still owns tick9; it never makes
    // the expired, shorter canonical human source eligible for display.
    PuppetPoseWindow rawWindow{};
    assert(stream.gate.ReadPinnedPoseWindow(ticket.scene_epoch,ticket.nonce,uint8_t(self),
        ticket.participants,true,true,stream.pool,stream.generations,now,rawWindow)&&
        rawWindow.current.sourceTick==9&&rawWindow.current.receiptMs==humanAt&&
        rawWindow.hasPrevious&&rawWindow.previous.sourceTick==8&&
        rawWindow.previous.receiptMs==humanAt-20);
    bo_story::CommittedBodyMotionDisplayState motion{};
    assert(stream.motion.Poll(ticket,uint8_t(self),3,43,bodies,motion));
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    const auto& change=motion.display;
    assert(change.current.visibleMask==(shown?others:0)&&!change.addedMask&&!change.movedMask&&
        change.retiredMask==(shown?0:others)&&change.replaceAll==!shown);
    if(shown){
        assert(bodies->sourceTick==9&&bodies->receiptMs==humanAt&&
            change.current.sourceTick==9&&change.current.receiptMs==humanAt&&
            battle.humanTick==9&&battle.npcTick==npcTick&&battle.allyCount==count-1&&battle.npcCount==2);
        for(uint8_t i=0;i<bodies->count;++i){
            const auto& row=bodies->humans[i];
            assert(bo_story::SameBodyDisplayAssignment(row,stream.restartBeforeGap.bodies[row.id])&&
                motion.desiredClip[row.id]==1);
        }
    }else{
        assert(!battle.allyCount&&!battle.npcCount&&!change.current.sourceTick&&!change.current.receiptMs);
        for(auto clip:motion.desiredClip)assert(!clip);
    }
    PuppetDisplaySample sample{};
    assert(stream.sampler.Poll(stream.mission,ticket,key,scene,3,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,
        humanAt,now,sample)&&sample.count==(shown?count-1:0));
    if(shown)assert(sample.toTick==9&&sample.toReceiptMs==humanAt&&sample.sampleMs==humanAt);
    else assert(!sample.fromTick&&!sample.toTick&&!sample.sampleMs);
    auto& io=stream.partIO;
    OriginalUnitPropPartSample endpoint{},neighbor{};
    for(uint8_t part=0;part<3;++part)
        assert(io.SampleOriginalPart(io.authored,part,endpoint)&&!endpoint.healthBits&&endpoint.definition==UINT32_MAX);
    const unsigned natural=((count+self)&1)!=0?1u:0u;
    assert(io.SampleOriginalPart(io.neighbor,0,neighbor)&&neighbor.healthBits==0x40400000u&&neighbor.definition==77&&
        io.publication.Generation()==7&&io.writes==3u-natural&&io.leasedWrites==io.writes&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&
        stream.players.Tick()==9&&stream.players.Fresh(now)==shown);
    if(shown)assert(stream.players.SameAcceptedFrame(priorPlayers,now));
    std::array<jint,19+12+7*3> result{};
    std::size_t used=0;
    const jint header[]={9,jint(npcTick),shown?1:0,1,coherent?1:0,
        battle.allyCount,battle.npcCount,bodies?bodies->count:0,
        jint(change.current.sourceTick),jint(change.current.receiptMs),change.current.visibleMask,
        change.retiredMask,change.addedMask,change.movedMask,jint(rawWindow.current.receiptMs),
        jint(sample.count),removedSlot,addedSlot,7};
    for(jint word:header)result[used++]=word;
    for(uint8_t i=0;i<battle.npcCount;++i){
        const auto& row=battle.npcs[i];
        const jint fields[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:fields)result[used++]=word;
    }
    for(uint8_t i=0;i<sample.count;++i){
        const auto& row=sample.humans[i];
        const auto& current=change.current.bodies[row.id];
        assert(bo_story::SameBodyDisplayAssignment(row,current)&&bo_story::SameBodyDisplayPose(row,current));
        const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,
            jint(motion.desiredClip[row.id])};
        for(jint word:fields)result[used++]=word;
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartNpcOnlyPoll;
    return out;
}


 // Exercise the existing canonical application coordinator with the
 // SAME Java-decoded NPC inbox. Missing local identities delay a complete
 // batch without changing even its earlier resolvable row. The local
 // fixture owns the independent identity and exact readback values.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartNpcApplication(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>4||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t humanAt=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(!stream.restartResumedWorld||stream.restartGapProgressPoll!=6||
        stream.restartNpcOnlyPoll!=unsigned(phase-1)||
        stream.restartNpcApplicationPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=humanAt+(phase==1?5u:phase==2?26u:phase==3?71u:82u))return nullptr;
    const bool eligible=phase<=3;
    assert(stream.players.Tick()==9&&stream.npcs.Tick()==unsigned(phase==4?4:phase+1)&&
        stream.npcs.Fresh(now)&&stream.players.Fresh(now)==eligible&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)==eligible&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    auto& io=stream.restartNpcIO;
    if(phase==1){
        assert(!io.scene&&!io.writes);io.scene=scene;
        io.Publish(5,uint8_t(self));io.Publish(22,uint8_t(self));io.Publish(11,uint8_t(self));
    }
    const auto before=io.locals;
    const unsigned writes=io.writes,verified=io.verifications;
    const auto players=stream.players;const auto npcs=stream.npcs;
    auto& part=stream.partIO;
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto partGeneration=part.publication.Generation();
    std::array<OriginalUnitPropPartSample,4> beforeParts{},afterParts{};
    const auto readParts=[&](auto& samples){
        for(uint8_t i=0;i<3;++i)assert(part.SampleOriginalPart(part.authored,i,samples[i]));
        assert(part.SampleOriginalPart(part.neighbor,0,samples[3]));
    };
    readParts(beforeParts);
    const auto apply=[&](){
        return stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
            stream.players,stream.npcs,stream.objects,now);
    };
    unsigned waited=0,applied=0,quiet=0,rejected=0;
    uint8_t published=255;
    if(phase==2||phase==3){
        published=phase==2?17:29;
        assert(!before[published].actor&&apply()==OriginalCanonicalApplyStatus::Waiting&&
            io.locals==before&&io.writes==writes&&io.verifications==verified&&!io.objectCalls);
        ++waited;
        io.Publish(published,uint8_t(self));
    }
    const auto ready=io.locals;
    if(eligible){
        assert(apply()==OriginalCanonicalApplyStatus::Applied&&io.writes==writes+2&&
            io.verifications==verified+2&&!io.objectCalls);
        ++applied;
        const auto after=io.locals;
        assert(apply()==OriginalCanonicalApplyStatus::Applied&&io.locals==after&&
            io.writes==writes+2&&io.verifications==verified+2&&!io.objectCalls);
        ++quiet;
    }else{
        assert(apply()==OriginalCanonicalApplyStatus::Rejected&&io.locals==before&&
            io.writes==writes&&io.verifications==verified&&!io.objectCalls);
        ++rejected;
    }
    std::array<jint,14+2*9> result{};
    std::size_t used=0;
    const jint header[]={waited?1:0,applied?1:0,quiet?1:0,rejected?1:0,
        jint(io.writes),jint(io.verifications),jint(io.objectCalls),
        jint(stream.players.Tick()),jint(stream.npcs.Tick()),jint(published),
        jint(io.locals[11].writes),jint(io.locals[11].value.healthCenti),
        jint(partGeneration),jint(stream.objects.Pending())};
    for(jint word:header)result[used++]=word;
    unsigned rows=0;
    for(uint8_t slot=0;slot<32;++slot){
        OriginalNpcValue value{};
        if(!eligible||!stream.npcs.Read(slot,now,value)){
            assert(io.locals[slot]==ready[slot]);continue;
        }
        const auto& local=io.locals[slot];
        assert(local.actor==ready[slot].actor&&local.generation==ready[slot].generation&&
            local.writes==ready[slot].writes+1&&local.value==value);
        const jint fields[]={slot,local.value.x,local.value.y,local.value.z,local.value.healthCenti,
            local.value.flags,jint(local.actor),jint(local.generation),jint(local.writes)};
        for(jint word:fields)result[used++]=word;
        ++rows;
    }
    assert(rows==(eligible?2u:0u)&&io.locals[11]==before[11]&&!io.locals[11].writes);
    // An absent host slot is not proof of a native despawn. In particular
    // previously sampled local slots 22 and 5 receive no fabricated write.
    if(phase>=2)assert(io.locals[22]==before[22]);
    if(phase>=3)assert(io.locals[5]==before[5]);
    readParts(afterParts);
    assert(afterParts==beforeParts&&part.writes==partWrites&&part.leasedWrites==partLeased&&
        part.publication.Generation()==partGeneration&&partGeneration==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&
        stream.npcs.SameAcceptedFrame(npcs,now)&&stream.players.Tick()==9);
    if(eligible)assert(stream.players.SameAcceptedFrame(players,now));
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartNpcApplicationPoll;
    return out;
}

// Same owner-thread source barrier, accepted inboxes and canonical application
// coordinator after the previous human source expires. The new valid frames
// come from the actual Java codecs, but all values and local IO are synthetic.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartNpcRecovery(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray source,jlong localAt){
    if(!env||!source||count<2||count>4||self<2||self>count||phase<1||phase>5||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(stream.restartNpcApplicationPoll!=4||stream.restartNpcOnlyPoll!=3||
        stream.restartNpcRecoveryPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+uint64_t(phase<=3?80+10*phase:phase==4?115:125))return nullptr;
    auto& io=stream.restartNpcIO;
    auto& part=stream.partIO;
    const auto before=io.locals;
    const auto oldNpcs=stream.npcs;
    const auto oldPlayers=stream.players;
    const auto writes=io.writes,verified=io.verifications;
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto partGeneration=part.publication.Generation();
    std::array<OriginalUnitPropPartSample,4> beforeParts{},afterParts{};
    const auto readParts=[&](auto& samples){
        for(uint8_t i=0;i<3;++i)assert(part.SampleOriginalPart(part.authored,i,samples[i]));
        assert(part.SampleOriginalPart(part.neighbor,0,samples[3]));
    };
    readParts(beforeParts);
    assert(io.scene==scene&&writes==6&&verified==6&&!io.objectCalls&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    const auto n=env->GetArrayLength(source);
    const auto wanted=phase<=3?4+6*count:phase==4?3:15;
    if(n!=wanted||env->ExceptionCheck())return nullptr;
    std::array<jint,28> raw{};
    env->GetIntArrayRegion(source,0,n,raw.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,28> words{};
    for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
    if(phase<=3){
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=uint32_t(9+phase))return nullptr;
        assert(stream.npcs.SameAcceptedFrame(oldNpcs,now));
    }else{
        if(words[1]!=phase+1||words[2]!=(phase==4?0:2)||
            !stream.npcs.IngestScoped(key,words.data(),std::size_t(n),now-2,100,[now]{return now;}))
            return nullptr;
        assert(stream.players.SameAcceptedFrame(oldPlayers,now));
    }
    const bool coherent=phase>=3,returned=phase==5;
    assert(stream.players.Fresh(now)&&stream.npcs.Fresh(now)&&
        stream.players.PlayerMask(now)==ticket.participants&&
        stream.players.Tick()==uint32_t(phase<=3?9+phase:12)&&
        stream.npcs.Tick()==uint32_t(phase<=3?4:phase+1)&&
        stream.barrier.Observe(key,scene,stream.players,stream.npcs,now)==coherent&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)==coherent);
    const auto players=stream.players;
    const auto npcs=stream.npcs;
    const auto apply=[&](){return stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
        stream.players,stream.npcs,stream.objects,now);};
    const auto expected=coherent?OriginalCanonicalApplyStatus::Applied:OriginalCanonicalApplyStatus::Rejected;
    assert(apply()==expected&&io.writes==writes+(returned?2u:0u)&&
        io.verifications==verified+(returned?2u:0u)&&!io.objectCalls);
    const auto after=io.locals;
    assert(apply()==expected&&io.locals==after&&io.writes==writes+(returned?2u:0u)&&
        io.verifications==verified+(returned?2u:0u)&&!io.objectCalls);
    std::array<jint,10+18> result{};
    std::size_t used=0;
    const jint header[]={jint(stream.players.Tick()),jint(stream.npcs.Tick()),
        coherent?1:0,coherent?1:0,jint(io.writes),jint(io.verifications),
        jint(io.objectCalls),jint(partGeneration),jint(stream.objects.Pending()),returned?2:0};
    for(jint word:header)result[used++]=word;
    unsigned rows=0,sourceRows=0;
    for(uint8_t slot=0;slot<32;++slot){
        OriginalNpcValue value{};
        const bool present=stream.npcs.Read(slot,now,value);
        if(present)++sourceRows;
        if(!returned||!present){assert(io.locals[slot]==before[slot]);continue;}
        assert(slot==17||slot==29);
        const auto& row=io.locals[slot];
        assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&
            row.writes==before[slot].writes+1&&row.value==value);
        const jint fields[]={slot,row.value.x,row.value.y,row.value.z,row.value.healthCenti,
            row.value.flags,jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:fields)result[used++]=word;
        ++rows;
    }
    assert(sourceRows==(phase==4?0u:2u)&&rows==(returned?2u:0u));
    readParts(afterParts);
    assert(afterParts==beforeParts&&part.writes==partWrites&&part.leasedWrites==partLeased&&
        part.publication.Generation()==partGeneration&&partGeneration==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&
        stream.players.SameAcceptedFrame(players,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartNpcRecoveryPoll;
    return out;
}

// New valid ordinary object events use the same native FIFO after seq6.
// The same coordinator must complete its NPC phase before inspecting the
// ordered head, then consume no more than four verified events per call.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartCanonicalObjects(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray npcFrame,jintArray eventFrames,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>5||
        bool(npcFrame)!=(phase==1)||bool(eventFrames)!=(phase==1)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(stream.restartNpcRecoveryPoll!=5||stream.restartCanonicalObjectPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+125u+uint64_t(phase))return nullptr;
    auto& npc=stream.restartNpcIO;
    auto& objects=stream.restartCanonicalObjects;
    auto& part=stream.partIO;
    const auto human=stream.players;
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto partGeneration=part.publication.Generation();
    std::array<OriginalUnitPropPartSample,4> beforeParts{},afterParts{};
    const auto readParts=[&](auto& samples){
        for(uint8_t i=0;i<3;++i)assert(part.SampleOriginalPart(part.authored,i,samples[i]));
        assert(part.SampleOriginalPart(part.neighbor,0,samples[3]));
    };
    readParts(beforeParts);
    assert(npc.scene==scene&&!npc.objectCalls&&!stream.objects.Poisoned()&&
        npc.writes==(phase<=2?8u:10u)&&npc.verifications==npc.writes&&
        objects.writes==(phase<=3?0u:phase==4?4u:6u)&&objects.verifications==objects.writes);
    if(phase==1){
        assert(!stream.objects.Pending()&&!objects.resolves&&!npc.locals[30].actor);
        for(unsigned i=1;i<objects.locals.size();++i)objects.Publish(i,uint8_t(self));
        if(env->GetArrayLength(npcFrame)!=15||env->GetArrayLength(eventFrames)!=60||env->ExceptionCheck())
            return nullptr;
        std::array<jint,15> rawNpc{};
        std::array<jint,60> rawObjects{};
        env->GetIntArrayRegion(npcFrame,0,15,rawNpc.data());
        env->GetIntArrayRegion(eventFrames,0,60,rawObjects.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,15> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(rawNpc[i]);
        if(words[1]!=7||words[2]!=2||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,100,[now]{return now;}))
            return nullptr;
        for(unsigned i=0;i<6;++i){
            std::array<int32_t,10> event{};
            for(unsigned j=0;j<event.size();++j)event[j]=int32_t(rawObjects[10*i+j]);
            if(!stream.objects.Ingest(event.data(),event.size(),key))return nullptr;
        }
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    if(phase==2)npc.Publish(30,uint8_t(self));
    if(phase==3)objects.Publish(0,uint8_t(self));
    const auto beforeNpc=npc.locals;
    const auto beforeObjects=objects.locals;
    const auto npcs=stream.npcs;
    const unsigned start=objects.writes;
    assert(stream.objects.Pending()==(phase<=3?6u:phase==4?2u:0u)&&
        stream.players.Tick()==12&&stream.npcs.Tick()==7&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    SparseCanonicalObjectIO io{npc,objects};
    const auto result=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
        stream.players,stream.npcs,stream.objects,now);
    const unsigned applied=phase<=2?0u:phase==3?4u:6u;
    const unsigned probes=phase==1?0u:phase==2?1u:phase==3?5u:7u;
    assert(result==(phase<=3?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
        npc.writes==(phase==1?8u:10u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.writes==applied&&objects.verifications==applied&&objects.resolves==probes&&
        stream.objects.Pending()==6u-applied&&!stream.objects.Poisoned());
    std::array<jint,12+6*8+2*9> outWords{};
    std::size_t used=0;
    const jint header[]={12,7,phase<=3?1:0,jint(stream.objects.Pending()),
        jint(npc.writes),jint(npc.verifications),jint(objects.writes),jint(objects.verifications),
        jint(objects.resolves),jint(partGeneration),jint(applied-start),phase==2?2:0};
    for(jint word:header)outWords[used++]=word;
    unsigned npcRows=0;
    for(uint8_t slot=0;slot<32;++slot){
        if(phase!=2||(slot!=17&&slot!=30)){
            assert(npc.locals[slot]==beforeNpc[slot]);continue;
        }
        OriginalNpcValue value{};
        const auto& row=npc.locals[slot];
        assert(stream.npcs.Read(slot,now,value)&&row.value==value&&
            row.actor==beforeNpc[slot].actor&&row.generation==beforeNpc[slot].generation&&
            row.writes==beforeNpc[slot].writes+1);
        const jint fields[]={slot,row.value.x,row.value.y,row.value.z,row.value.healthCenti,
            row.value.flags,jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:fields)outWords[used++]=word;
        ++npcRows;
    }
    assert(npcRows==(phase==2?2u:0u));
    constexpr std::array<uint8_t,6> states{2,1,3,1,1,2};
    for(unsigned i=0;i<objects.locals.size();++i){
        const auto& row=objects.locals[i];
        if(i<start||i>=applied){assert(row==beforeObjects[i]);continue;}
        assert(row.key==beforeObjects[i].key&&row.actor==beforeObjects[i].actor&&
            row.generation==beforeObjects[i].generation&&row.kind==beforeObjects[i].kind&&
            row.state==states[i]&&row.writes==1);
        const jint fields[]={jint(i),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:fields)outWords[used++]=word;
    }
    readParts(afterParts);
    assert(afterParts==beforeParts&&part.writes==partWrites&&part.leasedWrites==partLeased&&
        part.publication.Generation()==partGeneration&&partGeneration==7&&
        stream.players.SameAcceptedFrame(human,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used<=outWords.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),outWords.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartCanonicalObjectPoll;
    return out;
}

// Independent fourth host fixture endpoint after the preceding three
// confirmed depletions. No engine or actual host damage callback.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartFourthPart(
    JNIEnv* env,jclass,jint count){
    if(!env||count<2||count>4)return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    auto& source=restartHostPartSources[std::size_t(count)];
    if(!host.restartGapPartCaptured||host.restartFourthPartCaptured||
        !host.mission.MatchesCommitted(ticket)||!source.available)return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self)
        if(sparseGuestWorlds[std::size_t(count)*5u+self].restartCanonicalObjectPoll!=5)return nullptr;
    std::array<OriginalUnitPropPartSample,4> unchanged{},again{};
    const auto readUnchanged=[&](auto& rows){
        for(uint8_t i=0;i<3;++i)assert(source.SampleOriginalPart(source.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(source.SampleOriginalPart(source.neighbor,0,rows[3]));
    };
    readUnchanged(unchanged);
    OriginalUnitPropPartSample before{},after{};
    assert(source.SampleOriginalPart(source.authored,3,before)&&before.healthBits==0x40C00000u&&
        before.definition==44&&before.partCount==4&&before.prop==unchanged[0].prop);
    source.sample=before;
    source.WriteEndpoint(before);
    OriginalHostPartDepletionPayload payload{};
    assert(source.SampleOriginalPart(source.authored,3,after)&&
        BuildOriginalHostPartDepletionPayload(source.source,source.source,source.authored,before,after,
            source.publication.Generation(),payload));
    readUnchanged(again);
    assert(unchanged==again);
    const std::array<jint,14> words{jint(ticket.scene_epoch),43,jint(ticket.nonce>>32),
        jint(ticket.nonce&0xffffffffu),16,16,jint(payload.stableKey>>32),jint(payload.stableKey&0xffffffffu),
        4,1,payload.partIndex,payload.partCount,jint(payload.definition),jint(payload.previousHealthBits)};
    auto out=env->NewIntArray(jsize(words.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(words.size()),words.data());
    if(env->ExceptionCheck())return nullptr;
    host.restartFourthPartCaptured=true;
    return out;
}

// Same canonical coordinator and FIFO after seq12. Three ordinary
// completions + a verified fourth part spend the four-event slice, even
// when a guest independently observed that part before the wire event.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartMixedObjects(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frames,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>3||
        bool(frames)!=(phase==1)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(!host.restartFourthPartCaptured||stream.restartCanonicalObjectPoll!=5||
        stream.restartMixedObjectPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+130u+uint64_t(phase))return nullptr;
    auto& npc=stream.restartNpcIO;
    auto& part=stream.partIO;
    auto& objects=stream.restartMixedObjects;
    const auto humans=stream.players;
    const auto npcs=stream.npcs;
    const auto npcBefore=npc.locals;
    const auto oldObjects=stream.restartCanonicalObjects.locals;
    const auto natural=((count+self)&1)!=0;
    const unsigned oldNatural=natural?1u:0u;
    const unsigned finalWrites=4u-2u*oldNatural,finalReceipts=2u*oldNatural;
    const auto generation=part.publication.Generation();
    std::array<OriginalUnitPropPartSample,4> unchanged{},again{};
    const auto readUnchanged=[&](auto& rows){
        for(uint8_t i=0;i<3;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[3]));
    };
    readUnchanged(unchanged);
    assert(part.available&&generation==7&&npc.writes==10&&npc.verifications==10&&
        stream.restartCanonicalObjects.writes==6&&stream.restartCanonicalObjects.verifications==6&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.players.Tick()==12&&stream.npcs.Tick()==7&&!stream.objects.Poisoned());
    part.now=now;
    if(phase==1){
        assert(!stream.objects.Pending()&&part.writes==3u-oldNatural&&part.leasedWrites==part.writes&&
            part.observations==oldNatural&&part.confirmations==oldNatural);
        objects.Begin(uint8_t(self));
        OriginalUnitPropPartSample before{},after{};
        assert(part.SampleOriginalPart(part.authored,3,before)&&before.healthBits==0x40C00000u&&
            before.definition==44&&before.partCount==4&&before.prop==unchanged[0].prop);
        part.sample=before;part.secondWriteBaseline=part.writes;
        // Independent local observation occurs BEFORE receiving the event.
        if(natural){
            part.WriteEndpoint(before);
            assert(part.SampleOriginalPart(part.authored,3,after)&&
                part.receipts.Record(key,part.source,part.source,part.authored,before,after,
                    after.prop.generation,now-1u));
            part.sample=after;++part.observations;
        }
        if(env->GetArrayLength(frames)!=54||env->ExceptionCheck())return nullptr;
        std::array<jint,54> raw{};
        env->GetIntArrayRegion(frames,0,54,raw.data());
        if(env->ExceptionCheck())return nullptr;
        constexpr std::array<unsigned,5> starts{0,10,20,30,44};
        for(unsigned i=0;i<starts.size();++i){
            std::array<int32_t,14> words{};
            const unsigned n=i==3?14u:10u;
            for(unsigned j=0;j<n;++j)words[j]=int32_t(raw[starts[i]+j]);
            if(!stream.objects.Ingest(words.data(),n,key))return nullptr;
        }
    }
    const auto beforeObjects=objects.locals;
    const unsigned start=objects.writes;
    assert(start==(phase==1?0u:phase==2?3u:4u)&&
        stream.objects.Pending()==(phase==1?5u:phase==2?1u:0u));
    SparseFourthPartEndpoint endpoint{part};
    auto authority=[&](const OriginalGuestLaunchMatchKey& current,uint32_t sequence)noexcept{
        return sequence==16&&objects.writes==3&&SameOriginalGuestCanonicalScope(key,current)&&
            host.mission.MatchesCommitted(ticket)&&stream.mission.MatchesCommitted(ticket,uint8_t(self))&&
            stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now);
    };
    OriginalAuthorizedPartAdapter authorized(endpoint,authority);
    SparseMixedObjectIO<decltype(authorized)> io{npc,objects,authorized};
    const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
        stream.players,stream.npcs,stream.objects,now);
    const unsigned applied=phase==1?3u:4u;
    OriginalUnitPropPartSample fourth{};
    assert(status==(phase==1?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
        stream.objects.Pending()==(phase==1?1u:0u)&&!stream.objects.Poisoned()&&
        objects.writes==applied&&objects.verifications==applied&&
        part.writes==finalWrites&&part.leasedWrites==finalWrites&&
        part.observations==finalReceipts&&part.confirmations==finalReceipts&&
        part.SampleOriginalPart(part.authored,3,fourth)&&fourth==part.sample&&
        !fourth.healthBits&&fourth.definition==UINT32_MAX&&part.publication.Generation()==generation&&
        npc.locals==npcBefore&&npc.writes==10&&npc.verifications==10&&!npc.objectCalls&&
        stream.restartCanonicalObjects.locals==oldObjects&&stream.restartCanonicalObjects.writes==6&&
        stream.restartCanonicalObjects.verifications==6&&stream.players.SameAcceptedFrame(humans,now)&&
        stream.npcs.SameAcceptedFrame(npcs,now));
    readUnchanged(again);
    assert(unchanged==again);
    std::array<jint,16+4*8> result{};
    std::size_t used=0;
    const jint header[]={12,7,phase==1?1:0,jint(stream.objects.Pending()),jint(npc.writes),jint(npc.verifications),
        jint(objects.writes),jint(objects.verifications),jint(part.writes),jint(part.leasedWrites),
        jint(part.observations),jint(part.confirmations),jint(generation),jint(fourth.healthBits),
        jint(fourth.definition),jint(applied-start)};
    for(jint word:header)result[used++]=word;
    constexpr std::array<uint8_t,4> states{2,1,3,1};
    for(unsigned i=0;i<objects.locals.size();++i){
        const auto& row=objects.locals[i];
        if(i<start||i>=applied){assert(row==beforeObjects[i]);continue;}
        assert(row.key==beforeObjects[i].key&&row.actor==beforeObjects[i].actor&&
            row.generation==beforeObjects[i].generation&&row.kind==beforeObjects[i].kind&&
            row.state==states[i]&&row.writes==1);
        const jint fields[]={jint(i),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:fields)result[used++]=word;
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartMixedObjectPoll;
    return out;
}

// Local identity replacement in the same scene and scope is separate
// from a new host value. Keep retired fixture records, never reapply
// a consumed tick to a replacement, and resolve each new tick afresh.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartNpcRebind(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frame,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>5||
        bool(frame)!=(phase==2||phase==4)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(stream.restartMixedObjectPoll!=3||stream.restartNpcRebindPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+134u+5u*uint64_t(phase))return nullptr;
    auto& io=stream.restartNpcIO;
    auto& retired=stream.restartRetiredNpc;
    auto& part=stream.partIO;
    const auto humans=stream.players;
    const auto oldNpcs=stream.npcs;
    const auto oldObjects=stream.restartCanonicalObjects.locals;
    const auto mixedObjects=stream.restartMixedObjects.locals;
    const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    const unsigned writes=io.writes;
    assert(io.scene==scene&&writes==(phase<=2?10u:phase<=4?12u:14u)&&
        io.verifications==writes&&!io.objectCalls&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&
        stream.players.Tick()==12&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase==1||phase==3){
        const uint8_t slot=phase==1?17:30;
        auto& local=io.locals[slot];
        auto& previous=retired[phase==1?0:1];
        assert(!previous.actor&&local.actor&&local.generation&&local.writes==(phase==1?4u:2u));
        previous=local;
        // Same host slot, but an independently published new local lifetime.
        // In the second case the numeric actor is reused with a new generation.
        local={previous.actor+(phase==1?0x100000u:0u),
            previous.generation+(phase==1?1000u:2000u),
            {slot,0,100+slot,-200-slot,300+slot,4000+slot},0};
    }
    const auto before=io.locals;
    const auto retiredBefore=retired;
    const bool updated=phase==2||phase==4;
    if(updated){
        if(env->GetArrayLength(frame)!=15||env->ExceptionCheck())return nullptr;
        std::array<jint,15> raw{};
        env->GetIntArrayRegion(frame,0,15,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,15> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(words[1]!=(phase==2?8:9)||words[2]!=2||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,100,[now]{return now;}))return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }else assert(stream.npcs.SameAcceptedFrame(oldNpcs,now));
    const auto npcs=stream.npcs;
    const auto tick=uint32_t(phase==1?7:phase<=3?8:9);
    assert(stream.npcs.Tick()==tick&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    const auto apply=[&](){return stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
        stream.players,stream.npcs,stream.objects,now);};
    const unsigned expectedWrites=writes+(updated?2u:0u);
    assert(apply()==OriginalCanonicalApplyStatus::Applied&&io.writes==expectedWrites&&
        io.verifications==expectedWrites&&!io.objectCalls);
    const auto after=io.locals;
    assert(apply()==OriginalCanonicalApplyStatus::Applied&&io.locals==after&&
        io.writes==expectedWrites&&io.verifications==expectedWrites&&retired==retiredBefore);
    for(uint8_t slot=0;slot<32;++slot){
        const auto& current=io.locals[slot];
        if(!updated||(slot!=17&&slot!=30)){assert(current==before[slot]);continue;}
        OriginalNpcValue expected{};
        assert(stream.npcs.Read(slot,now,expected)&&current.value==expected&&
            current.actor==before[slot].actor&&current.generation==before[slot].generation&&
            current.writes==before[slot].writes+1);
    }
    assert(io.locals[17].actor!=retired[0].actor&&io.locals[17].generation!=retired[0].generation);
    if(phase>=3)assert(io.locals[30].actor==retired[1].actor&&
        io.locals[30].generation!=retired[1].generation);
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&
        part.writes==partWrites&&part.leasedWrites==partLeased&&part.observations==observations&&
        part.confirmations==confirmations&&stream.restartCanonicalObjects.locals==oldObjects&&
        stream.restartMixedObjects.locals==mixedObjects&&
        stream.restartCanonicalObjects.writes==6&&stream.restartCanonicalObjects.verifications==6&&
        stream.restartMixedObjects.writes==4&&stream.restartMixedObjects.verifications==4&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    std::array<jint,9+4*9> result{};
    std::size_t used=0;
    const unsigned retiredCount=phase<=2?1u:2u;
    const jint header[]={12,jint(tick),jint(io.writes),jint(io.verifications),jint(stream.objects.Pending()),
        jint(generation),updated?0:1,jint(retiredCount),2};
    for(jint word:header)result[used++]=word;
    const auto append=[&](const SparseNpcApplicationIO::Local& row){
        const jint fields[]={row.value.slot,row.value.x,row.value.y,row.value.z,row.value.healthCenti,
            row.value.flags,jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:fields)result[used++]=word;
    };
    append(io.locals[17]);append(io.locals[30]);
    for(unsigned i=0;i<retiredCount;++i)append(retired[i]);
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartNpcRebindPoll;
    return out;
}

// Same committed scope and FIFO after seq17. Leave a valid suffix in
// the inbox, let the existing human receipt expire, and requalify via
// three distinct valid frames. The prefix cannot be replayed.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartObjectGap(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frame,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>6||
        bool(frame)!=(phase==1||phase==3||phase==4||phase==5)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<unsigned,6> times{160,189,190,191,192,193};
    if(stream.restartNpcRebindPoll!=5||stream.restartObjectGapPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[unsigned(phase-1)])return nullptr;
    auto& npc=stream.restartNpcIO;
    auto& objects=stream.restartGapObjects;
    auto& part=stream.partIO;
    const auto retired=stream.restartRetiredNpc;
    const auto previousObjects=stream.restartCanonicalObjects.locals;
    const auto mixedObjects=stream.restartMixedObjects.locals;
    const auto npcBefore=npc.locals;
    const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.scene==scene&&npc.writes==(phase<=5?14u:16u)&&npc.verifications==npc.writes&&
        !npc.objectCalls&&!stream.objects.Poisoned()&&generation==7&&stream.npcs.Fresh(now)&&
        objects.writes==(phase==1?0u:phase<=5?4u:5u)&&objects.verifications==objects.writes&&
        objects.resolves==objects.writes);
    if(phase==1){
        assert(!stream.objects.Pending());
        constexpr std::array<uint8_t,6> kinds{2,1,3,2,3,1};
        for(unsigned i=0;i<kinds.size();++i){
            assert(!objects.locals[i].actor);
            objects.locals[i]={(uint64_t(16)<<32)|(0x80000300u+i),uint64_t(600+10*self+i),
                0xb00000u+uint32_t(self)*0x10000u+i*0x100u,kinds[i],0,0};
        }
        if(env->GetArrayLength(frame)!=50||env->ExceptionCheck())return nullptr;
        std::array<jint,50> raw{};
        env->GetIntArrayRegion(frame,0,50,raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<5;++i){
            std::array<int32_t,10> words{};
            for(unsigned j=0;j<words.size();++j)words[j]=int32_t(raw[10*i+j]);
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
        }
    }else if(phase==2){
        // Existing receipt is +108, budget 80, so +189 is expired.
        assert(!stream.players.Fresh(now)&&stream.players.Tick()==12);
        assert(!stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }else if(phase<=5){
        const auto n=env->GetArrayLength(frame);
        if(n!=(phase==4?15:4+6*count)||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};
        env->GetIntArrayRegion(frame,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        if(phase==4){
            if(words[1]!=10||words[2]!=2||
                !stream.npcs.IngestScoped(key,words.data(),std::size_t(n),now-2,100,[now]{return now;}))
                return nullptr;
        }else{
            const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
                stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
            if(!pose||pose->tick!=uint32_t(phase==3?13:14))return nullptr;
        }
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now)==(phase==5));
    }
    const auto players=stream.players;
    const auto npcs=stream.npcs;
    const auto objectsBefore=objects.locals;
    const bool coherent=phase==1||phase>=5;
    const unsigned start=objects.writes,applied=phase<=4?4u:5u;
    assert(stream.players.Tick()==uint32_t(phase<=2?12:phase<=4?13:14)&&
        stream.npcs.Tick()==uint32_t(phase<=3?9:10)&&stream.players.Fresh(now)==(phase!=2)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)==coherent&&
        stream.objects.Pending()==(phase==1?5u:phase<=5?1u:0u));
    SparseGapObjectIO io(npc,objects);
    const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
        stream.players,stream.npcs,stream.objects,now);
    assert(status==(phase==1?OriginalCanonicalApplyStatus::Waiting:
        coherent?OriginalCanonicalApplyStatus::Applied:OriginalCanonicalApplyStatus::Rejected)&&
        stream.objects.Pending()==(phase<=4?1u:0u)&&!stream.objects.Poisoned()&&
        objects.writes==applied&&objects.verifications==applied&&objects.resolves==applied&&
        npc.writes==(phase<=4?14u:16u)&&npc.verifications==npc.writes&&!npc.objectCalls);
    std::array<jint,14+5*8+2*9> result{};
    std::size_t used=0;
    const jint header[]={jint(stream.players.Tick()),jint(stream.npcs.Tick()),phase==2?0:1,coherent?1:0,
        phase==1?1:phase<=4?0:2,jint(stream.objects.Pending()),jint(npc.writes),jint(npc.verifications),
        jint(objects.writes),jint(objects.verifications),jint(objects.resolves),jint(generation),
        jint(applied-start),phase==5?2:0};
    for(jint word:header)result[used++]=word;
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(phase!=5||(slot!=17&&slot!=30)){assert(row==npcBefore[slot]);continue;}
        OriginalNpcValue expected{};
        assert(stream.npcs.Read(slot,now,expected)&&row.value==expected&&
            row.actor==npcBefore[slot].actor&&row.generation==npcBefore[slot].generation&&
            row.writes==npcBefore[slot].writes+1);
        const jint fields[]={slot,row.value.x,row.value.y,row.value.z,row.value.healthCenti,
            row.value.flags,jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:fields)result[used++]=word;
    }
    constexpr std::array<uint8_t,5> states{2,1,3,1,2};
    for(unsigned i=0;i<objects.locals.size();++i){
        const auto& row=objects.locals[i];
        if(i<start||i>=applied){assert(row==objectsBefore[i]);continue;}
        assert(row.key==objectsBefore[i].key&&row.actor==objectsBefore[i].actor&&
            row.generation==objectsBefore[i].generation&&row.kind==objectsBefore[i].kind&&
            row.state==states[i]&&row.writes==1);
        const jint fields[]={jint(i),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:fields)result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&
        part.writes==partWrites&&part.leasedWrites==partLeased&&part.observations==observations&&
        part.confirmations==confirmations&&stream.restartRetiredNpc==retired&&
        stream.restartCanonicalObjects.locals==previousObjects&&stream.restartMixedObjects.locals==mixedObjects&&
        stream.restartCanonicalObjects.writes==6&&stream.restartMixedObjects.writes==4&&
        stream.npcs.SameAcceptedFrame(npcs,now)&&
        (phase==2?!stream.players.Fresh(now):stream.players.SameAcceptedFrame(players,now)));
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartObjectGapPoll;
    return out;
}

// Same FIFO after seq22. At the first and last confirmed event, accept
// a distinct valid source through the existing scoped NPC inbox and
// barrier. The outer coordinator must stop at the captured pair.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartObjectSourceAdvance(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frames,jintArray npcFrame,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>4||
        bool(frames)!=(phase==1)||bool(npcFrame)!=(phase<=2)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(stream.restartObjectGapPoll!=6||stream.restartObjectSourceAdvancePoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+193u+uint64_t(phase))return nullptr;
    auto& npc=stream.restartNpcIO;
    auto& objects=stream.restartAdvancingObjects;
    auto& part=stream.partIO;
    const auto humans=stream.players;
    const auto oldNpcs=stream.npcs;
    const auto npcBefore=npc.locals;
    const auto retired=stream.restartRetiredNpc;
    const auto previousObjects=stream.restartCanonicalObjects.locals;
    const auto mixedObjects=stream.restartMixedObjects.locals;
    const auto gapObjects=stream.restartGapObjects.locals;
    const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    const unsigned priorWrites=phase<=2?16u:phase==3?18u:20u;
    assert(npc.scene==scene&&npc.writes==priorWrites&&npc.verifications==priorWrites&&
        !npc.objectCalls&&generation==7&&!stream.objects.Poisoned()&&
        stream.players.Tick()==14&&stream.npcs.Tick()==uint32_t(phase==1?10:phase==2?11:12)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        objects.writes==(phase==1?0u:phase==2?1u:3u)&&objects.verifications==objects.writes&&
        objects.resolves==objects.writes&&stream.restartObjectSourceAdvances==unsigned(phase==1?0:phase==2?1:2));
    if(phase==1){
        assert(!stream.objects.Pending());
        constexpr std::array<uint8_t,4> kinds{2,3,1,2};
        for(unsigned i=0;i<kinds.size();++i){
            assert(!objects.locals[i].actor);
            objects.locals[i]={(uint64_t(17)<<32)|(0x80000400u+i),uint64_t(700+10*self+i),
                0xc00000u+uint32_t(self)*0x10000u+i*0x100u,kinds[i],0,0};
        }
        if(env->GetArrayLength(frames)!=30||env->ExceptionCheck())return nullptr;
        std::array<jint,30> raw{};
        env->GetIntArrayRegion(frames,0,30,raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<3;++i){
            std::array<int32_t,10> words{};
            for(unsigned j=0;j<words.size();++j)words[j]=int32_t(raw[10*i+j]);
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
        }
    }
    std::array<int32_t,15> incoming{};
    if(phase<=2){
        if(env->GetArrayLength(npcFrame)!=15||env->ExceptionCheck())return nullptr;
        std::array<jint,15> raw{};
        env->GetIntArrayRegion(npcFrame,0,15,raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<incoming.size();++i)incoming[i]=int32_t(raw[i]);
        if(incoming[1]!=10+phase||incoming[2]!=2)return nullptr;
    }
    const auto objectsBefore=objects.locals;
    const unsigned start=objects.writes,applied=phase==1?1u:3u;
    const unsigned writes=phase==1?16u:phase==2?18u:20u;
    assert(stream.objects.Pending()==(phase==1?3u:phase==2?2u:0u));
    auto advance=[&](){
        assert(phase<=2&&objects.verifications==(phase==1?1u:3u)&&
            npc.writes==writes&&npc.verifications==writes&&
            stream.npcs.SameAcceptedFrame(oldNpcs,now)&&
            stream.objects.Pending()==(phase==1?3u:1u));
        assert(stream.npcs.IngestScoped(key,incoming.data(),incoming.size(),now-1,100,[now]{return now;})&&
            stream.barrier.Observe(key,scene,stream.players,stream.npcs,now)&&
            stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
            !stream.npcs.SameAcceptedFrame(oldNpcs,now));
        ++stream.restartObjectSourceAdvances;
    };
    SparseAdvancingObjectIO<decltype(advance)> io(npc,objects,advance,phase==1?1u:phase==2?3u:0u,writes);
    const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
        stream.players,stream.npcs,stream.objects,now);
    assert(status==(phase<=2?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
        stream.objects.Pending()==(phase==1?2u:0u)&&!stream.objects.Poisoned()&&
        objects.writes==applied&&objects.verifications==applied&&objects.resolves==applied&&
        npc.writes==writes&&npc.verifications==writes&&!npc.objectCalls&&
        stream.restartObjectSourceAdvances==unsigned(phase==1?1:2)&&
        stream.npcs.Tick()==uint32_t(phase==1?11:12)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.npcs.SameAcceptedFrame(oldNpcs,now)==(phase>=3));
    std::array<jint,13+3*8+2*9> result{};
    std::size_t used=0;
    const jint header[]={14,jint(stream.npcs.Tick()),phase<=2?1:2,jint(stream.objects.Pending()),
        jint(npc.writes),jint(npc.verifications),jint(objects.writes),jint(objects.verifications),
        jint(objects.resolves),jint(stream.restartObjectSourceAdvances),jint(generation),
        jint(applied-start),phase==2||phase==3?2:0};
    for(jint word:header)result[used++]=word;
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if((phase!=2&&phase!=3)||(slot!=17&&slot!=30)){assert(row==npcBefore[slot]);continue;}
        OriginalNpcValue expected{};
        assert(oldNpcs.Read(slot,now,expected)&&row.value==expected&&
            row.actor==npcBefore[slot].actor&&row.generation==npcBefore[slot].generation&&
            row.writes==npcBefore[slot].writes+1);
        const jint fields[]={slot,row.value.x,row.value.y,row.value.z,row.value.healthCenti,
            row.value.flags,jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:fields)result[used++]=word;
    }
    constexpr std::array<uint8_t,3> states{2,3,1};
    for(unsigned i=0;i<objects.locals.size();++i){
        const auto& row=objects.locals[i];
        if(i<start||i>=applied){assert(row==objectsBefore[i]);continue;}
        assert(row.key==objectsBefore[i].key&&row.actor==objectsBefore[i].actor&&
            row.generation==objectsBefore[i].generation&&row.kind==objectsBefore[i].kind&&
            row.state==states[i]&&row.writes==1);
        const jint fields[]={jint(i),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:fields)result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&
        part.writes==partWrites&&part.leasedWrites==partLeased&&part.observations==observations&&
        part.confirmations==confirmations&&stream.restartRetiredNpc==retired&&
        stream.restartCanonicalObjects.locals==previousObjects&&stream.restartMixedObjects.locals==mixedObjects&&
        stream.restartGapObjects.locals==gapObjects&&stream.restartCanonicalObjects.writes==6&&
        stream.restartMixedObjects.writes==4&&stream.restartGapObjects.writes==5&&
        stream.players.SameAcceptedFrame(humans,now));
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartObjectSourceAdvancePoll;
    return out;
}

// Valid full 32-row NPC sources use the same scoped inbox and
// coordinator. Missing the final local identity must not write the
// preceding 31 rows; once published, verify every live/dead row.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartFullNpcPool(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frame,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>4||
        bool(frame)!=(phase==1||phase==3)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(stream.restartObjectSourceAdvancePoll!=4||stream.restartFullNpcPoolPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+197u+uint64_t(phase))return nullptr;
    auto& npc=stream.restartNpcIO;
    auto& part=stream.partIO;
    const auto humans=stream.players;
    const auto oldNpcs=stream.npcs;
    const auto retired=stream.restartRetiredNpc;
    const auto previousObjects=stream.restartCanonicalObjects.locals;
    const auto mixedObjects=stream.restartMixedObjects.locals;
    const auto gapObjects=stream.restartGapObjects.locals;
    const auto advancingObjects=stream.restartAdvancingObjects.locals;
    const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    const unsigned priorWrites=phase<=2?20u:phase==3?52u:84u;
    assert(npc.scene==scene&&npc.writes==priorWrites&&npc.verifications==priorWrites&&
        !npc.objectCalls&&generation==7&&!stream.objects.Pending()&&!stream.objects.Poisoned()&&
        stream.players.Tick()==14&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase==1){
        assert(!npc.locals[31].actor);
        for(uint8_t slot=0;slot<31;++slot)if(!npc.locals[slot].actor)npc.Publish(slot,uint8_t(self));
    }else if(phase==2)npc.Publish(31,uint8_t(self));
    const auto before=npc.locals;
    if(phase==1||phase==3){
        if(env->GetArrayLength(frame)!=195||env->ExceptionCheck())return nullptr;
        std::array<jint,195> raw{};
        env->GetIntArrayRegion(frame,0,195,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,195> words{};
        for(unsigned i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(words[1]!=(phase==1?13:14)||words[2]!=32||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,100,[now]{return now;}))
            return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }else assert(stream.npcs.SameAcceptedFrame(oldNpcs,now));
    const auto accepted=stream.npcs;
    const bool updated=phase==2||phase==3;
    const unsigned tick=phase<=2?13u:14u;
    assert(stream.npcs.Tick()==tick&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    SparseFullNpcIO io{npc};
    const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
        stream.players,stream.npcs,stream.objects,now);
    const unsigned writes=priorWrites+(updated?32u:0u);
    assert(status==(phase==1?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
        io.resolves==(phase==4?0u:32u)&&io.writes==(updated?32u:0u)&&io.verifications==io.writes&&
        npc.writes==writes&&npc.verifications==writes&&!npc.objectCalls);
    const auto after=npc.locals;
    if(updated){
        // A second poll of the same accepted frame cannot renew or replay it.
        SparseFullNpcIO quiet{npc};
        assert(stream.restartNpcApplication.Tick(quiet,stream.barrier,key,scene,
            stream.players,stream.npcs,stream.objects,now)==OriginalCanonicalApplyStatus::Applied&&
            !quiet.resolves&&!quiet.writes&&!quiet.verifications&&npc.locals==after&&
            npc.writes==writes&&npc.verifications==writes&&!npc.objectCalls);
    }
    std::array<jint,11+32*9> result{};
    std::size_t used=0;
    const jint header[]={14,jint(tick),phase==1?1:2,32,jint(io.resolves),jint(io.writes),
        jint(npc.writes),jint(npc.verifications),jint(stream.objects.Pending()),jint(generation),
        updated?32:0};
    for(jint word:header)result[used++]=word;
    unsigned live=0,dead=0;
    for(uint8_t slot=0;slot<32;++slot){
        OriginalNpcValue expected{};
        assert(stream.npcs.Read(slot,now,expected)&&expected.slot==slot);
        if(expected.flags==1)++dead;else ++live;
        const auto& row=npc.locals[slot];
        if(!updated){assert(row==before[slot]);continue;}
        assert(row.value==expected&&row.actor==before[slot].actor&&
            row.generation==before[slot].generation&&row.writes==before[slot].writes+1);
        const jint fields[]={slot,row.value.x,row.value.y,row.value.z,row.value.healthCenti,
            row.value.flags,jint(row.actor),jint(row.generation),jint(row.writes-before[slot].writes)};
        for(jint word:fields)result[used++]=word;
    }
    assert(dead==(tick==13?5u:7u)&&live+dead==32u);
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&
        part.writes==partWrites&&part.leasedWrites==partLeased&&part.observations==observations&&
        part.confirmations==confirmations&&stream.restartRetiredNpc==retired&&
        stream.restartCanonicalObjects.locals==previousObjects&&stream.restartMixedObjects.locals==mixedObjects&&
        stream.restartGapObjects.locals==gapObjects&&stream.restartAdvancingObjects.locals==advancingObjects&&
        stream.restartCanonicalObjects.writes==6&&stream.restartMixedObjects.writes==4&&
        stream.restartGapObjects.writes==5&&stream.restartAdvancingObjects.writes==3&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(accepted,now));
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartFullNpcPoolPoll;
    return out;
}

// Same qualified canonical scope and FIFO after seq25. Fill without
// overflow, then refill exactly the four released slots. At no point
// can the queue admit a 65th pending event. Verify normal ordered
// transitions of repeated stable identities, with no NPC replay.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartObjectRing(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frames,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>18||
        bool(frames)!=(phase<=2)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(stream.restartFullNpcPoolPoll!=4||stream.restartObjectRingPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+201u+uint64_t(phase))return nullptr;
    auto& npc=stream.restartNpcIO;
    auto& objects=stream.restartObjectRing;
    auto& part=stream.partIO;
    const auto humans=stream.players;
    const auto npcs=stream.npcs;
    const auto npcBefore=npc.locals;
    const auto retired=stream.restartRetiredNpc;
    const auto previousObjects=stream.restartCanonicalObjects.locals;
    const auto mixedObjects=stream.restartMixedObjects.locals;
    const auto gapObjects=stream.restartGapObjects.locals;
    const auto advancingObjects=stream.restartAdvancingObjects.locals;
    const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    const unsigned start=phase==18?68u:4u*unsigned(phase-1);
    const unsigned priorIngested=phase==1?0u:phase==2?64u:68u;
    assert(npc.scene==scene&&npc.writes==84&&npc.verifications==84&&!npc.objectCalls&&
        generation==7&&!stream.objects.Poisoned()&&stream.players.Tick()==14&&stream.npcs.Tick()==14&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        objects.ingested==priorIngested&&objects.writes==start&&objects.verifications==start&&
        objects.resolves==start&&stream.objects.Pending()==priorIngested-start);
    if(phase==1)objects.Begin(uint8_t(self));
    if(phase<=2){
        const unsigned offered=phase==1?64u:4u;
        const auto n=jsize(offered*10);
        if(env->GetArrayLength(frames)!=n||env->ExceptionCheck())return nullptr;
        std::array<jint,640> raw{};
        env->GetIntArrayRegion(frames,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<offered;++i){
            std::array<int32_t,10> words{};
            for(unsigned j=0;j<words.size();++j)words[j]=int32_t(raw[10*i+j]);
            assert(stream.objects.CanAcceptPolledEvent());
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
            ++objects.ingested;
        }
        assert(stream.objects.Pending()==64&&!stream.objects.CanAcceptPolledEvent()&&!stream.objects.Poisoned());
    }
    const auto beforeObjects=objects.locals;
    const unsigned rows=phase<=17?4u:0u,applied=start+rows;
    SparseObjectRingIO io(npc,objects);
    const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
        stream.players,stream.npcs,stream.objects,now);
    assert(status==(phase<17?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
        stream.objects.Pending()==objects.ingested-applied&&stream.objects.CanAcceptPolledEvent()&&
        !stream.objects.Poisoned()&&objects.writes==applied&&objects.verifications==applied&&
        objects.resolves==applied&&!io.resolves&&!io.writes&&!io.verifications&&
        npc.locals==npcBefore&&npc.writes==84&&npc.verifications==84&&!npc.objectCalls);
    std::array<jint,12+4*9> result{};
    std::size_t used=0;
    const jint header[]={14,14,phase<17?1:2,jint(stream.objects.Pending()),jint(objects.ingested),
        jint(objects.writes),jint(objects.verifications),jint(npc.writes),jint(npc.verifications),
        jint(generation),phase<=2?1:0,jint(rows)};
    for(jint word:header)result[used++]=word;
    for(unsigned i=start;i<applied;++i){
        const auto slot=i%8;
        const auto& row=objects.locals[slot];
        assert(row.key==beforeObjects[slot].key&&row.actor==beforeObjects[slot].actor&&
            row.generation==beforeObjects[slot].generation&&row.kind==beforeObjects[slot].kind&&
            row.writes==beforeObjects[slot].writes+1&&row.writes==1+i/8&&row.state==1+(i/8)%2);
        const jint fields[]={jint(26+i),jint(slot),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:fields)result[used++]=word;
    }
    for(unsigned i=0;i<objects.locals.size();++i){
        bool changed=false;
        for(unsigned j=start;j<applied;++j)changed|=(j%8==i);
        if(!changed)assert(objects.locals[i]==beforeObjects[i]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&
        part.writes==partWrites&&part.leasedWrites==partLeased&&part.observations==observations&&
        part.confirmations==confirmations&&stream.restartRetiredNpc==retired&&
        stream.restartCanonicalObjects.locals==previousObjects&&stream.restartMixedObjects.locals==mixedObjects&&
        stream.restartGapObjects.locals==gapObjects&&stream.restartAdvancingObjects.locals==advancingObjects&&
        stream.restartCanonicalObjects.writes==6&&stream.restartMixedObjects.writes==4&&
        stream.restartGapObjects.writes==5&&stream.restartAdvancingObjects.writes==3&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartObjectRingPoll;
    return out;
}

// Same applied full pool and FIFO after seq93. Complete empty source
// permits object progress without fabricated NPC mutations; only three
// actual sparse members are updated before the final ordered event.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartEmptyNpcObjects(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray npcFrame,jintArray frames,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>3||
        bool(npcFrame)!=(phase<=2)||bool(frames)!=(phase==1)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(stream.restartObjectRingPoll!=18||stream.restartEmptyNpcObjectsPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+219u+uint64_t(phase))return nullptr;
    auto& npc=stream.restartNpcIO;
    auto& objects=stream.restartObjectRing;
    auto& part=stream.partIO;
    const auto humans=stream.players;
    const auto oldNpcs=stream.npcs;
    const auto before=npc.locals;
    const auto retired=stream.restartRetiredNpc;
    const auto previousObjects=stream.restartCanonicalObjects.locals;
    const auto mixedObjects=stream.restartMixedObjects.locals;
    const auto gapObjects=stream.restartGapObjects.locals;
    const auto advancingObjects=stream.restartAdvancingObjects.locals;
    const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    const unsigned start=phase==1?68u:phase==2?72u:73u;
    assert(npc.scene==scene&&npc.writes==(phase<=2?84u:87u)&&npc.verifications==npc.writes&&
        !npc.objectCalls&&generation==7&&!stream.objects.Poisoned()&&
        stream.players.Tick()==14&&stream.npcs.Tick()==uint32_t(13+phase)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        objects.ingested==(phase==1?68u:73u)&&objects.writes==start&&
        objects.verifications==start&&objects.resolves==start&&
        stream.objects.Pending()==(phase==2?1u:0u));
    if(phase<=2){
        const auto n=env->GetArrayLength(npcFrame);
        if(n!=(phase==1?3:21)||env->ExceptionCheck())return nullptr;
        std::array<jint,21> raw{};
        env->GetIntArrayRegion(npcFrame,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,21> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[i]);
        if(words[1]!=14+phase||words[2]!=(phase==1?0:3)||
            !stream.npcs.IngestScoped(key,words.data(),std::size_t(n),now-2,100,[now]{return now;}))return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }else assert(stream.npcs.SameAcceptedFrame(oldNpcs,now));
    if(phase==1){
        if(env->GetArrayLength(frames)!=50||env->ExceptionCheck())return nullptr;
        std::array<jint,50> raw{};
        env->GetIntArrayRegion(frames,0,50,raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<5;++i){
            std::array<int32_t,10> words{};
            for(unsigned j=0;j<words.size();++j)words[j]=int32_t(raw[10*i+j]);
            assert(stream.objects.CanAcceptPolledEvent());
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
            ++objects.ingested;
        }
    }
    const auto accepted=stream.npcs;
    const auto beforeObjects=objects.locals;
    const unsigned writes=phase==1?84u:87u,applied=phase==1?72u:73u;
    assert(stream.npcs.Tick()==uint32_t(phase==1?15:16)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.objects.Pending()==(phase==1?5u:phase==2?1u:0u));
    SparseEmptyNpcObjectIO io(npc,objects,writes);
    const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
        stream.players,stream.npcs,stream.objects,now);
    assert(status==(phase==1?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
        npc.writes==writes&&npc.verifications==writes&&!npc.objectCalls&&
        objects.ingested==73&&objects.writes==applied&&objects.verifications==applied&&
        objects.resolves==applied&&stream.objects.Pending()==(phase==1?1u:0u)&&!stream.objects.Poisoned());
    std::array<jint,13+9*7> result{};
    std::size_t used=0;
    const jint header[]={14,jint(stream.npcs.Tick()),phase==1?1:2,phase==1?0:3,jint(stream.objects.Pending()),
        jint(npc.writes),jint(npc.verifications),jint(objects.writes),jint(objects.verifications),
        jint(generation),phase==2?3:0,jint(applied-start),phase==2?29:32};
    for(jint word:header)result[used++]=word;
    unsigned members=0,untouched=0;
    for(uint8_t slot=0;slot<32;++slot){
        OriginalNpcValue expected{};
        const bool present=stream.npcs.Read(slot,now,expected);
        assert(present==(phase!=1&&(slot==0||slot==17||slot==31)));
        if(present)++members;
        const auto& row=npc.locals[slot];
        if(phase!=2||!present){assert(row==before[slot]);++untouched;continue;}
        assert(row.value==expected&&row.actor==before[slot].actor&&row.generation==before[slot].generation&&
            row.writes==before[slot].writes+1);
        const jint fields[]={slot,row.value.x,row.value.y,row.value.z,row.value.healthCenti,row.value.flags,
            jint(row.actor),jint(row.generation),jint(row.writes-before[slot].writes)};
        for(jint word:fields)result[used++]=word;
    }
    assert(members==(phase==1?0u:3u)&&untouched==(phase==2?29u:32u));
    for(unsigned i=start;i<applied;++i){
        const auto slot=i%8;
        const auto& row=objects.locals[slot];
        assert(row.key==beforeObjects[slot].key&&row.actor==beforeObjects[slot].actor&&
            row.generation==beforeObjects[slot].generation&&row.kind==beforeObjects[slot].kind&&
            row.writes==beforeObjects[slot].writes+1&&row.state==1+(i/8)%2&&row.writes==1+i/8);
        const jint fields[]={jint(26+i),jint(slot),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:fields)result[used++]=word;
    }
    for(unsigned i=0;i<objects.locals.size();++i){
        bool changed=false;
        for(unsigned j=start;j<applied;++j)changed|=(j%8==i);
        if(!changed)assert(objects.locals[i]==beforeObjects[i]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&
        part.writes==partWrites&&part.leasedWrites==partLeased&&part.observations==observations&&
        part.confirmations==confirmations&&stream.restartRetiredNpc==retired&&
        stream.restartCanonicalObjects.locals==previousObjects&&stream.restartMixedObjects.locals==mixedObjects&&
        stream.restartGapObjects.locals==gapObjects&&stream.restartAdvancingObjects.locals==advancingObjects&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(accepted,now));
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartEmptyNpcObjectsPoll;
    return out;
}

namespace {
OriginalObjectiveStoryScope restartObjectiveScope(jint count){
    auto scope=successorScope(count);
    const auto ticket=restartTicket(count);
    scope.token=int64_t(ticket.nonce);scope.mission=int32_t(ticket.mission);
    scope.stage=int32_t(ticket.stage);scope.sceneEpoch=int32_t(ticket.scene_epoch);
    return scope;
}
std::array<OriginalObjectiveDescriptorId,27> restartObjectiveIds()noexcept{
    std::array<OriginalObjectiveDescriptorId,27> ids{};
    for(std::size_t i=0;i<ids.size();++i)ids[i]={uint8_t(192+i),4,3,2,1,9,8,7};
    return ids;
}
}

// Independent new mission objective descriptor observation; not actual
// native mission memory or a combat outcome derived from input.
extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartObjectives(
    JNIEnv* env,jclass,jint count,jint sequence){
    if(!env||count<2||count>4||sequence<1||sequence>4)return nullptr;
    auto& host=sparse[std::size_t(count)];
    const bool update=sequence>=2,gap=sequence>=3,late=sequence==4;
    if(!update){
        if(host.restartInputPoll!=4||host.restartObjectiveCaptured)return nullptr;
    }else if(!gap){
        if(host.restartInputPoll!=5||!host.restartObjectiveCaptured||host.restartObjectiveUpdateCaptured)
            return nullptr;
    }else if(late){
        if(!host.restartGapObjectiveCaptured||host.restartLateObjectiveCaptured)return nullptr;
    }else if(host.restartInputPoll!=5||!host.restartObjectiveUpdateCaptured||
        !host.restartGapPartCaptured||host.restartGapObjectiveCaptured||host.restartRecoveryCapture!=1)
        return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(late){
            if(stream.restartEmptyNpcObjectsPoll!=3)return nullptr;
        }else if(gap){
            if(stream.restartRecoveryPoll!=1||stream.restartGapProgressPoll!=1)return nullptr;
        }else if(stream.restartWorldPoll!=(update?4u:3u))return nullptr;
    }
    const auto ticket=restartTicket(count);
    const auto scope=restartObjectiveScope(count);
    const auto ids=restartObjectiveIds();
    std::array<OriginalObjectiveValue,27> rows{};
    for(std::size_t i=0;i<rows.size();++i){
        const bool changed=update&&i%3u==0,changedAgain=gap&&i%3u==1,changedLate=late&&i%3u==2;
        const uint32_t previous=uint32_t((i+1)%4);
        rows[i]={ids[i],uint32_t(2000+2*i+(changed?7:0)+(changedAgain?11:0)+(changedLate?13:0)),
            (changed||changedAgain||changedLate)&&previous<3?previous+1:previous};
    }
    const auto captured=bo_story::CaptureCommittedHostObjectives(host.mission,ticket,scope,rows);
    if(!captured||captured->scope!=scope||captured->records.size()!=27u*16u)return nullptr;
    std::array<jbyte,36+27*16> bytes{};
    std::size_t pos=0;
    const auto put=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)bytes[pos++]=jbyte(uint8_t(value>>(8u*(i-1))));
    };
    for(auto value:captured->scope.session)put(value,1);
    put(uint64_t(captured->scope.token),8);put(uint64_t(captured->scope.rosterRevision),4);
    put(uint64_t(captured->scope.mission),1);put(uint64_t(captured->scope.stage),2);
    put(uint64_t(captured->scope.sceneEpoch),4);put(uint64_t(captured->scope.participants),1);
    for(auto value:captured->records)put(value,1);
    assert(pos==bytes.size());
    auto out=env->NewByteArray(jsize(bytes.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetByteArrayRegion(out,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    if(late)host.restartLateObjectiveCaptured=true;
    else if(gap)host.restartGapObjectiveCaptured=true;
    else if(update)host.restartObjectiveUpdateCaptured=true;
    else host.restartObjectiveCaptured=true;
    return out;
}


// Capture the next independently authored descriptor observation through
// the actual committed host objective contract, not Java-built records.
extern "C" JNIEXPORT jbyteArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartSchedulerHostObjectives(
    JNIEnv* env,jclass,jint count){
    if(!env||count<2||count>4)return nullptr;
    auto& host=sparse[std::size_t(count)];
    if(host.restartSchedulerSkipPoll!=2||host.restartSchedulerHostObjectiveCaptures)return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartSchedulerSkipReadbackPoll!=2)return nullptr;
    }
    const auto ticket=restartTicket(count);
    const auto scope=restartObjectiveScope(count);
    const auto ids=restartObjectiveIds();
    std::array<OriginalObjectiveValue,27> rows{};
    for(std::size_t i=0;i<rows.size();++i){
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
            (i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0)+(i==2?9:0)+(i==24?11:0);
        rows[i]={ids[i],uint32_t(counter),3u};
    }
    const auto captured=bo_story::CaptureCommittedHostObjectives(host.mission,ticket,scope,rows);
    if(!captured||captured->scope!=scope||captured->records.size()!=27u*16u)return nullptr;
    std::array<jbyte,36+27*16> bytes{};
    std::size_t pos=0;
    const auto put=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)bytes[pos++]=jbyte(uint8_t(value>>(8u*(i-1))));
    };
    for(auto value:captured->scope.session)put(value,1);
    put(uint64_t(captured->scope.token),8);put(uint64_t(captured->scope.rosterRevision),4);
    put(uint64_t(captured->scope.mission),1);put(uint64_t(captured->scope.stage),2);
    put(uint64_t(captured->scope.sceneEpoch),4);put(uint64_t(captured->scope.participants),1);
    for(auto value:captured->records)put(value,1);
    assert(pos==bytes.size());
    auto out=env->NewByteArray(jsize(bytes.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetByteArrayRegion(out,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartSchedulerHostObjectiveCaptures;
    return out;
}

// After the sparse return, refresh the independently valid human pose
// and read the existing absolute presentation consumer. Objective
// fragments are assembled by Java; no application callbacks are inferred
// from their values and the completed object/NPC state stays unchanged.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartLateProgress(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||
        bool(human)!=(phase==1)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(!host.restartLateObjectiveCaptured||stream.restartEmptyNpcObjectsPoll!=3||
        stream.restartLateProgressPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+222u+uint64_t(phase))return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const auto retired=stream.restartRetiredNpc;
    const auto npcs=stream.npcs;
    const auto generations=stream.generations;
    const auto partGeneration=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==87&&npc.verifications==87&&!npc.objectCalls&&objects.ingested==73&&
        objects.writes==73&&objects.verifications==73&&objects.resolves==73&&
        partGeneration==7&&!stream.objects.Pending()&&!stream.objects.Poisoned()&&
        stream.npcs.Tick()==16&&stream.players.Tick()==uint32_t(phase==1?14:15)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase==1){
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};
        env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=15)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto humans=stream.players;
    assert(stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<0)|(1u<<17)|(1u<<31);
    assert(unified.scene.scope==scope&&unified.scene.humanTick==15&&unified.scene.npcTick==16&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&
        unified.scene.objectives==checked.values&&split.progress->objectives.values==checked.values&&
        split.battle->npcCount==3&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==15&&unified.bodies->count==count-1&&
        unified.bodies->receiptMs==base+221&&split.bodies->receiptMs==unified.bodies->receiptMs);
    for(uint8_t i=0;i<unified.bodies->count;++i){
        const auto& row=unified.bodies->humans[i];
        assert(bo_story::SameBodyDisplayAssignment(row,stream.restartBeforeGap.bodies[row.id]));
    }
    for(uint8_t i=0;i<split.battle->allyCount;++i){
        const auto& row=split.battle->allies[i];
        assert(unified.scene.allies[row.id]==row);
    }
    std::array<jint,10+27*10+3*6> result{};
    std::size_t used=0;
    const jint fields[]={15,16,others,jint(npcMask),27,count-1,jint(npc.writes),
        jint(objects.writes),jint(partGeneration),phase==1?3:4};
    for(jint word:fields)result[used++]=word;
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const bool changed=i%3!=2||phase>=2;
        const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:phase>=2?13:0)&&
            row.state==(changed&&previous<3?previous+1:previous));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        const jint values[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:values)result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==partGeneration&&
        part.writes==partWrites&&part.leasedWrites==partLeased&&part.observations==observations&&
        part.confirmations==confirmations&&npc.locals==npcBefore&&npc.writes==87&&npc.verifications==87&&
        !npc.objectCalls&&objects.locals==objectBefore&&objects.writes==73&&objects.verifications==73&&
        objects.resolves==73&&stream.restartRetiredNpc==retired&&stream.generations==generations&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartLateProgressPoll;
    return out;
}


 // Late human-only motion: the exact fourth objective selection and
 // sparse NPC values remain visible while a fresh pose pair is sampled.
 // No original engine memory, drawing, or application authority is added.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartLateMotion(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||
        bool(human)!=(phase==2)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(stream.restartLateProgressPoll!=3||stream.restartLateMotionPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+(phase==1?226u:phase==2?243u:244u))return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const auto retired=stream.restartRetiredNpc;const auto npcs=stream.npcs;
    const auto generations=stream.generations;const auto partGeneration=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==87&&npc.verifications==87&&!npc.objectCalls&&objects.ingested==73&&
        objects.writes==73&&objects.verifications==73&&objects.resolves==73&&
        partGeneration==7&&!stream.objects.Pending()&&!stream.objects.Poisoned()&&
        stream.npcs.Tick()==16&&stream.players.Tick()==uint32_t(phase<=2?15:16)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase==2){
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=16)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto humans=stream.players;
    const auto clock=[now]{return now;};
    assert(stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto tick=uint32_t(phase==1?15:16);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<0)|(1u<<17)|(1u<<31);
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==16&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&
        unified.scene.objectives==checked.values&&split.progress->objectives.values==checked.values&&
        split.battle->npcCount==3&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->count==count-1&&
        unified.bodies->receiptMs==base+(phase==1?221u:241u)&&
        split.bodies->receiptMs==unified.bodies->receiptMs);
    const uint64_t target=base+(phase==1?221u:phase==2?231u:241u);
    PuppetDisplaySample sample{};
    assert(stream.sampler.Poll(stream.mission,ticket,key,scene,3,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,target,now,sample)&&
        sample.count==count-1&&sample.fromTick==15&&sample.toTick==tick&&
        sample.fromReceiptMs==base+221u&&sample.toReceiptMs==base+(phase==1?221u:241u)&&
        sample.sampleMs==target);
    std::array<jint,14+6*3+27*10+3*6> result{};
    std::size_t used=0;
    const jint fields[]={jint(tick),16,others,27,jint(npc.writes),jint(objects.writes),
        jint(partGeneration),jint(sample.fromTick),jint(sample.toTick),jint(unified.bodies->sourceTick),
        jint(sample.fromReceiptMs),jint(sample.toReceiptMs),jint(sample.sampleMs),sample.count};
    for(jint word:fields)result[used++]=word;
    uint8_t seen=0;
    for(uint8_t i=0;i<sample.count;++i){
        const auto& row=sample.humans[i];const auto id=row.id;
        assert(id>=1&&id<=count&&id!=self&&!(seen&(1u<<(id-1))));
        seen=uint8_t(seen|(1u<<(id-1)));
        assert(bo_story::SameBodyDisplayAssignment(row,stream.restartBeforeGap.bodies[id]));
        const int step=phase-1;
        assert(row.xCm==1700+(10+20*step)*id&&row.yCm==-1900-(10+10*step)*id&&
            row.zCm==500+(1+10*step)*id&&row.yawCentiDeg==(400+100*step)*id&&!row.flags);
        const jint values[]={id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags};
        for(jint word:values)result[used++]=word;
    }
    assert(seen==others);
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
            row.state==(previous<3?previous+1:previous));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        const jint values[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:values)result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==partGeneration&&
        part.writes==partWrites&&part.leasedWrites==partLeased&&part.observations==observations&&
        part.confirmations==confirmations&&npc.locals==npcBefore&&npc.writes==87&&npc.verifications==87&&
        !npc.objectCalls&&objects.locals==objectBefore&&objects.writes==73&&objects.verifications==73&&
        objects.resolves==73&&stream.restartRetiredNpc==retired&&stream.generations==generations&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==14u+6u*unsigned(count-1)+27u*10u+3u*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartLateMotionPoll;
    return out;
}


 // The NPC clock expires independently while valid human motion continues.
 // Observe three distinct current pairs before applying the newest NPC frame.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartNpcGap(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jintArray npcFrame,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>6||
        bool(human)!=(phase==1||phase==4)||bool(npcFrame)!=(phase==3||phase==5)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,6> times{300,320,323,325,327,328};
    if(stream.restartLateMotionPoll!=3||stream.restartNpcGapPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==(phase==6?90u:87u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==73&&objects.writes==73&&objects.resolves==73&&objects.verifications==73&&
        generation==7&&!stream.objects.Pending()&&!stream.objects.Poisoned());
    const auto humanTick=uint32_t(phase<=3?17:18),npcTick=uint32_t(phase<=2?16:phase<=4?17:18);
    const bool visible=phase==1||phase>=5;
    if(human){
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=humanTick)return nullptr;
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    if(npcFrame){
        std::array<jint,21> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,21> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(words[1]!=int32_t(npcTick)||words[2]!=3||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,100,[now]{return now;}))return nullptr;
    }
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.players.Tick()==humanTick&&stream.players.Fresh(now)&&stream.npcs.Tick()==npcTick&&
        stream.npcs.Fresh(now)==(phase!=2));
    if(phase==2)assert(stream.npcs.Fresh(now-1)&&!stream.npcs.Fresh(now));
    assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now)==visible&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)==visible);
    const auto applied=stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
        stream.objects,now);
    assert(applied==(visible?OriginalCanonicalApplyStatus::Applied:OriginalCanonicalApplyStatus::Rejected)&&
        npc.writes==(phase>=5?90u:87u)&&npc.verifications==npc.writes&&!npc.objectCalls);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);

    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&bool(split.battle)==visible&&
        bool(split.progress)==visible&&bool(split.bodies)==visible);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible==visible&&bool(unified.bodies)==visible);
    const uint64_t target=base+(phase<=3?298u:323u);
    PuppetDisplaySample sample{};
    assert(stream.sampler.Poll(stream.mission,ticket,key,scene,3,stream.barrier,stream.players,stream.npcs,
        stream.gate,stream.pool,stream.generations,true,true,target,now,sample)&&
        sample.count==(visible?count-1:0));
    std::array<jint,12+6*3+27*10+3*6> result{};std::size_t used=0;
    const jint fields[]={jint(humanTick),jint(npcTick),1,phase==2?0:1,visible?1:0,unified.scene.visible?1:0,
        jint(npc.writes),jint(objects.writes),jint(generation),sample.count,visible?27:0,visible?3:0};
    for(jint word:fields)result[used++]=word;
    if(visible){
        assert(unified.scene.scope==scope&&unified.scene.humanTick==humanTick&&unified.scene.npcTick==npcTick&&
            unified.scene.objectives==checked.values&&split.progress->objectives.values==checked.values&&
            split.battle->npcCount==3&&split.battle->allyCount==count-1&&sample.toTick==humanTick&&
            sample.toReceiptMs==target&&sample.sampleMs==target);
        if(phase>=5)assert(sample.fromTick==humanTick&&sample.fromReceiptMs==target);
        uint8_t seen=0;
        for(uint8_t i=0;i<sample.count;++i){
            const auto& row=sample.humans[i];const auto id=row.id;
            assert(id>=1&&id<=count&&id!=self&&!(seen&(1u<<(id-1))));
            seen=uint8_t(seen|(1u<<(id-1)));
            assert(bo_story::SameBodyDisplayAssignment(row,stream.restartBeforeGap.bodies[id])&&
                row.xCm==1800+int32_t(humanTick)*id&&row.yCm==-2000-int32_t(humanTick)*id&&
                row.zCm==600+id&&row.yawCentiDeg==700*id&&!row.flags);
            for(jint word:std::array<jint,6>{id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags})result[used++]=word;
        }
        assert(seen==uint8_t(ticket.participants&~(1u<<(self-1))));
        for(std::size_t i=0;i<unified.scene.objectives.size();++i){
            const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
            assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
                row.state==(previous<3?previous+1:previous));
            for(auto value:row.descriptorId)result[used++]=jint(value);
            result[used++]=jint(row.counter);result[used++]=jint(row.state);
        }
        for(uint8_t i=0;i<split.battle->npcCount;++i){
            const auto& row=split.battle->npcs[i];
            const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
            assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
            for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
        }
    }else assert(!sample.fromTick&&!sample.toTick&&!sample.sampleMs&&!unified.scene.visible);
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(phase==5&&(slot==0||slot==17||slot==31))
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&row.writes==before[slot].writes+1);
        else assert(row==before[slot]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        objects.locals==objectBefore&&objects.writes==73&&objects.resolves==73&&objects.verifications==73&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&
        (phase==2?!stream.npcs.Fresh(now):stream.npcs.SameAcceptedFrame(npcs,now)));
    assert(used==12u+(visible?6u*unsigned(count-1)+27u*10u+3u*6u:0u)&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartNpcGapPoll;return out;
}


 // Expiry of only the previous accepted endpoint must not hide or age
 // the independently current body, or allow the wider raw gate history
 // to lend freshness to an expired JNI source.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartPreviousPoseExpiry(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||
        bool(human)!=(phase==1)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(stream.restartNpcGapPoll!=6||stream.restartPreviousPoseExpiryPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+(phase==1?382u:phase==2?403u:404u))return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto npcs=stream.npcs;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==90&&npc.verifications==90&&!npc.objectCalls&&objects.ingested==73&&
        objects.writes==73&&objects.resolves==73&&objects.verifications==73&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==18&&stream.npcs.Fresh(now)&&
        stream.players.Tick()==uint32_t(phase==1?18:19)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase==1){
        stream.restartPreviousPoseSource=stream.players;
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=19)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto humans=stream.players;const bool past=phase==3;
    assert(stream.restartPreviousPoseSource.Tick()==18&&stream.restartPreviousPoseSource.Fresh(base+403u)&&
        !stream.restartPreviousPoseSource.Fresh(base+404u)&&stream.restartPreviousPoseSource.Fresh(now)==!past&&
        stream.players.Tick()==19&&stream.players.Fresh(now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);

    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<0)|(1u<<17)|(1u<<31);
    assert(unified.scene.scope==scope&&unified.scene.humanTick==19&&unified.scene.npcTick==18&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==3&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==19&&unified.bodies->receiptMs==base+380u&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==unified.bodies->receiptMs);
    PuppetPoseWindow rawWindow{};
    assert(stream.gate.ReadPinnedPoseWindow(ticket.scene_epoch,ticket.nonce,uint8_t(self),
        ticket.participants,true,true,stream.pool,stream.generations,now,rawWindow)&&
        rawWindow.hasPrevious&&rawWindow.previous.sourceTick==18&&rawWindow.previous.receiptMs==base+323u&&
        rawWindow.current.sourceTick==19&&rawWindow.current.receiptMs==base+380u);
    PuppetDisplaySample sample{};
    assert(stream.sampler.Poll(stream.mission,ticket,key,scene,3,stream.barrier,stream.players,stream.npcs,
        stream.gate,stream.pool,stream.generations,true,true,base+350u,now,sample)&&sample.count==count-1&&
        sample.fromTick==(past?19u:18u)&&sample.toTick==19&&sample.fromReceiptMs==base+(past?380u:323u)&&
        sample.toReceiptMs==base+380u&&sample.sampleMs==base+(past?380u:350u));
    std::array<jint,17+12*3+27*10+3*6> result{};std::size_t used=0;
    const jint fields[]={19,18,others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        jint(sample.fromTick),jint(sample.toTick),jint(unified.bodies->sourceTick),jint(sample.fromReceiptMs),
        jint(sample.toReceiptMs),jint(sample.sampleMs),sample.count,stream.restartPreviousPoseSource.Fresh(now)?1:0,
        stream.players.Fresh(now)?1:0,stream.npcs.Fresh(now)?1:0};
    for(jint word:fields)result[used++]=word;
    uint8_t seen=0;
    for(uint8_t i=0;i<sample.count;++i){
        const auto& row=sample.humans[i];const auto id=row.id;
        assert(id>=1&&id<=count&&id!=self&&!(seen&(1u<<(id-1))));
        seen=uint8_t(seen|(1u<<(id-1)));
        const auto& current=unified.bodies->humans[i];
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(row,current)&&
            bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            row.xCm==1800+(past?75:45)*id&&row.yCm==-2000-(past?75:45)*id&&
            row.zCm==600+(past?58:28)*id&&row.yawCentiDeg==(past?757:727)*id&&row.flags==(past?id%4:0)&&
            current.xCm==1800+75*id&&current.yCm==-2000-75*id&&current.zCm==600+58*id&&
            current.yawCentiDeg==757*id&&current.flags==id%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,
            id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    assert(seen==others);
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
            row.state==(previous<3?previous+1:previous));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.locals==before&&npc.writes==90&&npc.verifications==90&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.writes==73&&objects.resolves==73&&objects.verifications==73&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==17u+12u*unsigned(count-1)+27u*10u+3u*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartPreviousPoseExpiryPoll;return out;
}


 // Both signs of a valid stationary yaw wrap use the current gate and
 // independent receive clock; a later flag must not appear at midpoint.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartTurnInPlace(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||
        bool(human)!=(phase<=2)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    if(stream.restartPreviousPoseExpiryPoll!=3||stream.restartTurnInPlacePoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+(phase==1?410u:phase==2?420u:421u))return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto npcs=stream.npcs;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==90&&npc.verifications==90&&!npc.objectCalls&&objects.ingested==73&&
        objects.writes==73&&objects.resolves==73&&objects.verifications==73&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==18&&stream.npcs.Fresh(now)&&
        stream.players.Tick()==uint32_t(18+phase)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    const auto tick=uint32_t(phase==1?20:21);
    if(human){
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=tick)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto humans=stream.players;
    assert(stream.players.Tick()==tick&&stream.players.Fresh(now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<0)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+(phase==1?408u:418u),target=base+(phase==1?408u:phase==2?413u:418u);
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==18&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==3&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    PuppetDisplaySample sample{};
    assert(stream.sampler.Poll(stream.mission,ticket,key,scene,3,stream.barrier,stream.players,stream.npcs,
        stream.gate,stream.pool,stream.generations,true,true,target,now,sample)&&sample.count==count-1&&
        sample.fromTick==uint32_t(phase==1?19:20)&&sample.toTick==tick&&
        sample.fromReceiptMs==base+(phase==1?380u:408u)&&sample.toReceiptMs==currentAt&&sample.sampleMs==target);
    std::array<jint,14+12*3+27*10+3*6> result{};std::size_t used=0;
    const jint fields[]={jint(tick),18,others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        jint(sample.fromTick),jint(sample.toTick),jint(unified.bodies->sourceTick),jint(sample.fromReceiptMs),
        jint(sample.toReceiptMs),jint(sample.sampleMs),sample.count};
    for(jint word:fields)result[used++]=word;
    uint8_t seen=0;
    for(uint8_t i=0;i<sample.count;++i){
        const auto& row=sample.humans[i];const auto id=row.id;
        assert(id>=1&&id<=count&&id!=self&&!(seen&(1u<<(id-1))));
        seen=uint8_t(seen|(1u<<(id-1)));
        const auto& current=unified.bodies->humans[i];const int sign=id%2==1?1:-1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(row,current)&&
            bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            row.xCm==1800+75*id&&row.yCm==-2000-75*id&&row.zCm==600+58*id&&
            row.yawCentiDeg==sign*(phase==1?17900:phase==2?18000:-17900)&&row.flags==(phase==3?id+1:id)%4&&
            current.xCm==row.xCm&&current.yCm==row.yCm&&current.zCm==row.zCm&&
            current.yawCentiDeg==sign*(phase==1?17900:-17900)&&current.flags==(phase==1?id:id+1)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,
            id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    assert(seen==others);
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
            row.state==(previous<3?previous+1:previous));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.locals==before&&npc.writes==90&&npc.verifications==90&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.writes==73&&objects.resolves==73&&objects.verifications==73&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==14u+12u*unsigned(count-1)+27u*10u+3u*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartTurnInPlacePoll;return out;
}

 // Distinct authenticated ticks with one receipt millisecond never form
 // a zero-duration interval; later positive time resumes from the latest.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSameReceipt(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>5||
        bool(human)!=(phase==1||phase==2||phase==4)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,5> times{422,422,423,424,425};
    constexpr std::array<uint32_t,5> beforeTicks{21,22,23,23,24},ticks{22,23,23,24,24};
    constexpr std::array<uint32_t,5> fromTicks{21,23,23,23,23};
    constexpr std::array<uint64_t,5> fromAts{418,420,420,420,420},toAts{420,420,420,422,422},chosenAts{420,420,420,421,422};
    if(stream.restartTurnInPlacePoll!=3||stream.restartSameReceiptPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto npcs=stream.npcs;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==90&&npc.verifications==90&&!npc.objectCalls&&objects.ingested==73&&
        objects.writes==73&&objects.resolves==73&&objects.verifications==73&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==18&&stream.npcs.Fresh(now)&&
        stream.players.Tick()==beforeTicks[phase-1]&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    const auto tick=ticks[phase-1];
    if(human){
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=tick)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto humans=stream.players;
    assert(stream.players.Tick()==tick&&stream.players.Fresh(now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<0)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+toAts[phase-1],target=base+(phase==2||phase==3?419u:chosenAts[phase-1]);
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==18&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==3&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    PuppetPoseWindow rawWindow{};
    assert(stream.gate.ReadPinnedPoseWindow(ticket.scene_epoch,ticket.nonce,uint8_t(self),
        ticket.participants,true,true,stream.pool,stream.generations,now,rawWindow)&&
        rawWindow.current.sourceTick==tick&&rawWindow.current.receiptMs==currentAt&&
        rawWindow.hasPrevious==(phase!=2&&phase!=3));
    if(rawWindow.hasPrevious)assert(rawWindow.previous.sourceTick==fromTicks[phase-1]&&
        rawWindow.previous.receiptMs==base+fromAts[phase-1]);
    PuppetDisplaySample sample{};
    assert(stream.sampler.Poll(stream.mission,ticket,key,scene,3,stream.barrier,stream.players,stream.npcs,
        stream.gate,stream.pool,stream.generations,true,true,target,now,sample)&&sample.count==count-1&&
        sample.fromTick==fromTicks[phase-1]&&sample.toTick==tick&&
        sample.fromReceiptMs==base+fromAts[phase-1]&&sample.toReceiptMs==currentAt&&sample.sampleMs==base+chosenAts[phase-1]);
    std::array<jint,14+12*3+27*10+3*6> result{};std::size_t used=0;
    const jint fields[]={jint(tick),18,others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        jint(sample.fromTick),jint(sample.toTick),jint(unified.bodies->sourceTick),jint(sample.fromReceiptMs),
        jint(sample.toReceiptMs),jint(sample.sampleMs),sample.count};
    for(jint word:fields)result[used++]=word;
    uint8_t seen=0;
    for(uint8_t i=0;i<sample.count;++i){
        const auto& row=sample.humans[i];const auto id=row.id;
        assert(id>=1&&id<=count&&id!=self&&!(seen&(1u<<(id-1))));
        seen=uint8_t(seen|(1u<<(id-1)));
        const auto& current=unified.bodies->humans[i];
        constexpr std::array<int,5> steps{0,2,2,3,4};
        const int step=steps[phase-1],absolute=phase==1?0:phase<=3?2:4;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(row,current)&&
            bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            row.xCm==2100+(30+10*step)*id&&row.yCm==-2200-(40+10*step)*id&&
            row.zCm==700+(5+2*step)*id&&row.yawCentiDeg==(500+10*step)*id&&
            row.flags==(id+(phase==4?2:step))%4&&
            current.xCm==2100+(30+10*absolute)*id&&current.yCm==-2200-(40+10*absolute)*id&&
            current.zCm==700+(5+2*absolute)*id&&current.yawCentiDeg==(500+10*absolute)*id&&
            current.flags==(id+absolute)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,
            id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    assert(seen==others);
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
            row.state==(previous<3?previous+1:previous));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.locals==before&&npc.writes==90&&npc.verifications==90&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.writes==73&&objects.resolves==73&&objects.verifications==73&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==14u+12u*unsigned(count-1)+27u*10u+3u*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSameReceiptPoll;return out;
}


 // One changing human per complete shared frame. The receiver's own
 // movement must not become a remote-body reconciliation or replace all.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartIndividualMotion(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jintArray npcFrame,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>count+2||
        bool(human)!=(phase>=2&&phase<=count+1)||bool(npcFrame)!=(phase==1)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    const bool moving=phase>=2&&phase<=count+1;
    const int advanced=phase<=count+1?phase-1:count;
    const auto tick=uint32_t(24+advanced);
    const auto oldTick=uint32_t(24+(moving?advanced-1:advanced));
    if(stream.restartSameReceiptPoll!=5||stream.restartIndividualMotionPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+426u+2u*unsigned(phase))return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==(phase==1?90u:93u)&&npc.verifications==npc.writes&&!npc.objectCalls&&objects.ingested==73&&
        objects.writes==73&&objects.resolves==73&&objects.verifications==73&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==uint32_t(phase==1?18:19)&&
        stream.players.Tick()==oldTick&&stream.players.Fresh(now));
    if(phase==1){
        assert(!stream.npcs.Fresh(now)&&npcFrame);
        std::array<jint,21> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,21> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(words[1]!=19||words[2]!=3||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,100,[now]{return now;}))return nullptr;
        // No poll of the expired pair occurred. A new distinct pair
        // remains within the barrier's existing observation interval.
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    if(human){
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=tick)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.players.Tick()==tick&&stream.players.Fresh(now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<0)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+(phase==1?422u:moving?424u+2u*unsigned(phase):424u+2u*unsigned(count+1));
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==19&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==3&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    const uint8_t changed=moving&&advanced!=self?uint8_t(1u<<(advanced-1)):0;
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        change.replaceAll==(phase==1)&&change.addedMask==(phase==1?others:0)&&
        !change.retiredMask&&change.movedMask==changed&&!change.current.bodies[self].id);
    std::array<jint,13+6*3+27*10+3*6> result{};std::size_t used=0;
    const jint fields[]={jint(tick),19,others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];const int moved=id<=advanced?1:0;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2100+70*id+30*moved&&current.yCm==-2200-80*id-20*moved&&
            current.zCm==700+13*id+10*moved&&current.yawCentiDeg==540*id+100*moved&&current.flags==(id+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
            row.state==(previous<3?previous+1:previous));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(phase==1&&(slot==0||slot==17||slot==31))
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&row.writes==before[slot].writes+1);
        else assert(row==before[slot]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==93&&npc.verifications==93&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.writes==73&&objects.resolves==73&&objects.verifications==73&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==13u+6u*unsigned(count-1)+27u*10u+3u*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartIndividualMotionPoll;return out;
}


 // The actual Java NPC receiver assembles a complete publication before
 // handing it to JNI. The preceding publication remains current while pending.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartNpcAssembly(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jintArray npcFrame,jint remaining,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||
        bool(human)!=(phase==1)||bool(npcFrame)!=(phase==2)||remaining!=(phase==2?330:-1)||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    const auto tick=uint32_t(25+count),oldTick=uint32_t(phase==1?24+count:25+count);
    if(stream.restartIndividualMotionPoll!=unsigned(count+2)||stream.restartNpcAssemblyPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+(phase==1?442u:phase==2?462u:463u))return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==(phase<=2?93u:118u)&&npc.verifications==npc.writes&&!npc.objectCalls&&objects.ingested==73&&
        objects.writes==73&&objects.resolves==73&&objects.verifications==73&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==uint32_t(phase<=2?19:20)&&
        stream.players.Tick()==oldTick&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;
    assert(stream.npcs.Fresh(now)&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase==2){
        std::array<jint,3+6*25> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,3+6*25> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(words[1]!=20||words[2]!=25||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,uint32_t(remaining),[now]{return now;}))return nullptr;
        assert(stream.npcs.Fresh(base+790u)&&!stream.npcs.Fresh(base+791u)&&
            stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    if(human){
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=tick)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.npcs.SameAcceptedFrame(oldNpcs,now)==(phase!=2));
    assert(stream.players.Tick()==tick&&stream.players.Fresh(now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    const uint32_t npcMask=phase==1?((1u<<0)|(1u<<17)|(1u<<31)):0x01ffffffu;
    const uint64_t currentAt=base+440u;
    const unsigned members=phase==1?3u:25u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==uint32_t(phase==1?19:20)&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&change.movedMask==(phase==1?1:0)&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+6*25> result{};std::size_t used=0;
    const jint fields[]={jint(tick),phase==1?19:20,others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),phase==1?-1:330};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)&&current.yCm==-2220-80*id&&
            current.zCm==710+13*id&&current.yawCentiDeg==540*id+100&&current.flags==(id+1)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
            row.state==(previous<3?previous+1:previous));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(phase==2&&slot<25)
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&row.writes==before[slot].writes+1);
        else assert(row==before[slot]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==(phase==1?93u:118u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.writes==73&&objects.resolves==73&&objects.verifications==73&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartNpcAssemblyPoll;return out;
}


 // Independently completed NPC publications converge without mixing
 // partially received rows or reapplying unchanged accepted ticks.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartNpcConvergence(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray npcFrame,jint remaining,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>6||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,6> times{466,472,476,482,492,493};
    const bool early=self!=2,publish=(phase==2&&early)||phase==3||phase==5;
    const uint32_t tick=uint32_t(25+count);
    const uint32_t oldNpcTick=phase<=2?20u:phase==3?(early?21u:20u):phase<=5?22u:23u;
    const uint32_t npcTick=phase==1?20u:phase==2?(early?21u:20u):phase<=4?22u:23u;
    const unsigned previousWrites=118u+(phase>=3&&early?32u:0u)+(phase>=4?3u:0u)+(phase>=6?26u:0u);
    const unsigned expectedWrites=118u+(phase>=2&&early?32u:0u)+(phase>=3?3u:0u)+(phase>=5?26u:0u);
    const unsigned members=npcTick==20?25u:npcTick==21?32u:npcTick==22?3u:26u;
    const int expectedRemaining=publish?(phase==2?344:phase==3?350:340):-1;
    if(stream.restartNpcAssemblyPoll!=3||stream.restartNpcConvergencePoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1]||bool(npcFrame)!=publish||remaining!=expectedRemaining)return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==previousWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&objects.ingested==73&&
        objects.writes==73&&objects.resolves==73&&objects.verifications==73&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==oldNpcTick&&
        stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;
    assert(stream.npcs.Fresh(now)&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(publish){
        const jsize length=jsize(3u+6u*members);
        std::array<jint,3+6*32> raw{};
        if(env->GetArrayLength(npcFrame)!=length||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,length,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,3+6*32> words{};
        for(jsize i=0;i<length;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        if(words[1]!=int32_t(npcTick)||words[2]!=int32_t(members)||
            !stream.npcs.IngestScoped(key,words.data(),std::size_t(length),now-2,uint32_t(remaining),[now]{return now;}))return nullptr;
        const uint64_t expiry=base+(phase==2?814u:phase==3?824u:830u);
        assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u)&&
            stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.npcs.SameAcceptedFrame(oldNpcs,now)==!publish);
    assert(stream.players.Tick()==tick&&stream.players.Fresh(now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    const uint32_t npcMask=npcTick==20?0x01ffffffu:npcTick==21?0xffffffffu:
        npcTick==22?((1u<<2)|(1u<<24)|(1u<<31)):0xffffffc0u;
    const uint64_t currentAt=base+440u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&!change.movedMask&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+6*32> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),remaining};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)&&current.yCm==-2220-80*id&&
            current.zCm==710+13*id&&current.yawCentiDeg==540*id+100&&current.flags==(id+1)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)&&
            row.state==(previous<3?previous+1:previous));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(publish&&(npcMask&(1u<<slot)))
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&row.writes==before[slot].writes+1);
        else assert(row==before[slot]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.writes==73&&objects.resolves==73&&objects.verifications==73&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartNpcConvergencePoll;return out;
}


 // Complete, independently observed objective selection can advance
 // during a receipt gap. It cannot authorize stale battle presentation.
 // Check the same absolute presentation consumer after each existing
 // recovery step, without ingesting or renewing either canonical source.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartObjectiveConvergence(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>5||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,5> times{497,501,505,509,510};
    const bool early=self!=2;
    const int sequence=phase==1?4:phase<=3?(early?5:4):6;
    const uint32_t tick=uint32_t(25+count);
    constexpr uint32_t npcTick=23u;
    constexpr unsigned members=26u;
    const unsigned expectedWrites=147u+(early?32u:0u);
    if(stream.restartNpcConvergencePoll!=6||stream.restartObjectiveConvergencePoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&objects.ingested==73&&
        objects.writes==73&&objects.resolves==73&&objects.verifications==73&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=0xffffffc0u;
    const uint64_t currentAt=base+440u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&!change.movedMask&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+6*32> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)&&current.yCm==-2220-80*id&&
            current.zCm==710+13*id&&current.yawCentiDeg==540*id+100&&current.flags==(id+1)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)+
            (sequence>=5&&i%3==0?17:sequence==6&&i%3==1?19:0)&&
            row.state==(previous<3?previous+1:previous));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.locals==before&&npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.writes==73&&objects.resolves==73&&objects.verifications==73&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartObjectiveConvergencePoll;return out;
}


 // Complete, independently observed objective selection can advance
 // during a receipt gap. It cannot authorize stale battle presentation.
 // Check the same absolute presentation consumer after each existing
 // recovery step, without ingesting or renewing either canonical source.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartCrossSourceOrder(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jintArray npcFrame,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,3> times{512,516,518};
    const bool humanFirst=self==2,sendHuman=phase==(humanFirst?1:2),sendNpc=phase==(humanFirst?2:1);
    const bool newHuman=humanFirst||phase>=2,newNpc=!humanFirst||phase>=2;
    constexpr int sequence=6;
    const auto tick=uint32_t((newHuman?26:25)+count),npcTick=uint32_t(newNpc?24:23);
    const unsigned members=newNpc?3u:26u;
    const unsigned expectedWrites=147u+(humanFirst?0u:32u)+(newNpc?3u:0u);
    if(stream.restartObjectiveConvergencePoll!=5||stream.restartCrossSourceOrderPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1]||bool(human)!=sendHuman||bool(npcFrame)!=sendNpc)return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites-(sendNpc?3u:0u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==73&&objects.writes==73&&objects.resolves==73&&objects.verifications==73&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick-(sendNpc?1u:0u)&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick-(sendHuman?1u:0u)&&stream.players.Fresh(now));
    const auto oldHumans=stream.players;const auto oldNpcs=stream.npcs;
    if(sendHuman){
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=tick)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    if(sendNpc){
        std::array<jint,21> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,21> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(words[1]!=24||words[2]!=3||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,350,[now]{return now;}))return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.players.SameAcceptedFrame(oldHumans,now)==!sendHuman&&
        stream.npcs.SameAcceptedFrame(oldNpcs,now)==!sendNpc&&
        stream.players.Tick()==tick&&stream.npcs.Tick()==npcTick&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    const uint32_t npcMask=newNpc?((1u<<2)|(1u<<17)|(1u<<31)):0xffffffc0u;
    const uint64_t currentAt=base+(newHuman?(humanFirst?510u:514u):440u);
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&change.movedMask==(sendHuman?others:0)&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+6*32> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];const int moved=newHuman?1:0;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)+
            (sequence>=5&&i%3==0?17:sequence==6&&i%3==1?19:0)&&
            row.state==(previous<3?previous+1:previous));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(sendNpc&&(npcMask&(1u<<slot)))
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&row.writes==before[slot].writes+1);
        else assert(row==before[slot]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.writes==73&&objects.resolves==73&&objects.verifications==73&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartCrossSourceOrderPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartPendingProgressEvents(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frames,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>4||localAt<=0||
        bool(frames)!=(phase==1))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,4> times{522,526,530,532};
    const int sequence=phase<=2?6:7;
    const auto tick=uint32_t(26+count);
    constexpr uint32_t npcTick=24;
    constexpr unsigned members=3;
    const unsigned expectedWrites=150u+(self==2?0u:32u);
    const unsigned previous=phase==1?73u:phase==2?77u:78u,rows=phase==1?4u:phase==2?1u:0u,applied=previous+rows;
    if(stream.restartCrossSourceOrderPoll!=3||stream.restartPendingProgressEventsPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==(phase==1?73u:78u)&&objects.writes==previous&&objects.resolves==previous&&
        objects.verifications==previous&&generation==7&&stream.objects.Pending()==(phase==2?1u:0u)&&
        !stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick&&stream.npcs.Fresh(now)&&
        stream.players.Tick()==tick&&stream.players.Fresh(now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase==1){
        std::array<jint,50> raw{};
        if(env->GetArrayLength(frames)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(frames,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<5;++i){
            std::array<int32_t,10> words{};
            for(unsigned j=0;j<words.size();++j)words[j]=int32_t(raw[10*i+j]);
            assert(stream.objects.CanAcceptPolledEvent());
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
            ++objects.ingested;
        }
    }
    const auto humans=stream.players;const auto npcs=stream.npcs;
    SparsePendingProgressObjectIO io(npc,objects,expectedWrites,previous,applied);
    const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
        stream.players,stream.npcs,stream.objects,now);
    assert(status==(phase==1?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
        stream.objects.Pending()==(phase==1?1u:0u)&&!stream.objects.Poisoned()&&
        objects.ingested==78&&objects.writes==applied&&objects.verifications==applied&&objects.resolves==applied&&
        !io.resolves&&!io.writes&&!io.verifications&&npc.locals==before&&npc.writes==expectedWrites);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+(self==2?510u:514u);
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&!change.movedMask&&
        !change.current.bodies[self].id);
    std::array<jint,17+6*3+27*10+18+9*4> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence),jint(stream.objects.Pending()),jint(rows)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)+
            (i%3==0?17:i%3==1?19:sequence==7?23:0)&&
            row.state==(previous<3?previous+1:previous));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(unsigned i=previous;i<applied;++i){
        const auto slot=i%8;
        const auto& row=objects.locals[slot];
        assert(row.key==objectBefore[slot].key&&row.actor==objectBefore[slot].actor&&
            row.generation==objectBefore[slot].generation&&row.kind==objectBefore[slot].kind&&
            row.writes==objectBefore[slot].writes+1&&row.writes==1+i/8&&row.state==1+(i/8)%2);
        const jint values[]={jint(26+i),jint(slot),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:values)result[used++]=word;
    }
    for(unsigned i=0;i<objects.locals.size();++i){
        bool changed=false;
        for(unsigned j=previous;j<applied;++j)changed|=(j%8==i);
        if(!changed)assert(objects.locals[i]==objectBefore[i]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        npc.locals==before&&objects.writes==applied&&objects.resolves==applied&&objects.verifications==applied&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&stream.objects.Pending()==(phase==1?1u:0u)&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==17u+6u*unsigned(count-1)+27u*10u+members*6u+rows*9u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartPendingProgressEventsPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartObjectiveStateOnly(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>5||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,5> times{536,540,544,548,550};
    const int sequence=7+std::min(2,int(phase)/2);
    const auto tick=uint32_t(26+count);
    constexpr uint32_t npcTick=24;
    constexpr unsigned members=3;
    const unsigned expectedWrites=150u+(self==2?0u:32u);
    if(stream.restartPendingProgressEventsPoll!=4||stream.restartObjectiveStateOnlyPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==78&&objects.writes==78&&objects.resolves==78&&objects.verifications==78&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick&&stream.npcs.Fresh(now)&&
        stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+(self==2?510u:514u);
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&!change.movedMask&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+18> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)+
            (i%3==0?17:i%3==1?19:23)&&
            row.state==std::min(3u,previous+1u+uint32_t(sequence-7)));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        npc.locals==before&&objects.locals==objectBefore&&objects.ingested==78&&objects.writes==78&&
        objects.resolves==78&&objects.verifications==78&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartObjectiveStateOnlyPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartNpcHealthOnly(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray npcFrame,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||localAt<=0||
        bool(npcFrame)!=(phase<=2))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,3> times{554,558,560};
    constexpr int sequence=9;
    const unsigned step=std::min(2u,unsigned(phase));
    const auto tick=uint32_t(26+count),npcTick=uint32_t(24+step);
    constexpr unsigned members=3;
    const unsigned expectedWrites=150u+(self==2?0u:32u)+3u*step;
    if(stream.restartObjectiveStateOnlyPoll!=5||stream.restartNpcHealthOnlyPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites-(phase<=2?3u:0u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==78&&objects.writes==78&&objects.resolves==78&&objects.verifications==78&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick-(phase<=2?1u:0u)&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;
    if(phase<=2){
        std::array<jint,21> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,21> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(uint32_t(words[1])!=npcTick||words[2]!=3||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,350,[now]{return now;}))return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)==(phase==3)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+(self==2?510u:514u);
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&!change.movedMask&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+18> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)+
            (i%3==0?17:i%3==1?19:23)&&
            row.state==std::min(3u,previous+1u+uint32_t(sequence-7)));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(phase<=2&&(npcMask&(1u<<slot))){
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&
                row.writes==before[slot].writes+1&&row.value.x==before[slot].value.x&&
                row.value.y==before[slot].value.y&&row.value.z==before[slot].value.z);
            if(slot==31)assert(row.value==before[slot].value);
            else assert(row.value.healthCenti<before[slot].value.healthCenti);
        }else assert(row==before[slot]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.ingested==78&&objects.writes==78&&
        objects.resolves==78&&objects.verifications==78&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartNpcHealthOnlyPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartStationaryHumanRefresh(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>5||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,5> times{580,595,650,660,675};
    constexpr int sequence=9;
    const bool refresh=phase==1||phase==3;
    const auto tick=uint32_t((phase<=2?27:28)+count),npcTick=uint32_t(26);
    constexpr unsigned members=3;
    const unsigned expectedWrites=156u+(self==2?0u:32u);
    if(stream.restartNpcHealthOnlyPoll!=3||stream.restartStationaryHumanRefreshPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1]||bool(human)!=refresh)return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==78&&objects.writes==78&&objects.resolves==78&&objects.verifications==78&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick&&stream.npcs.Fresh(now)&&
        stream.players.Tick()==tick-(refresh?1u:0u)&&stream.players.Fresh(now));
    const auto oldHumans=stream.players;const auto npcs=stream.npcs;
    if(refresh){
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=tick)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto humans=stream.players;
    const uint64_t oldReceipt=base+(phase<=2?(self==2?510u:514u):578u);
    if(phase==2||phase>=4)assert(now-oldReceipt>80u);
    assert(stream.players.Tick()==tick&&stream.players.SameAcceptedFrame(oldHumans,now)==!refresh&&
        stream.players.Fresh(now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+(phase<=2?578u:648u);
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&!change.movedMask&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+18> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)+
            (i%3==0?17:i%3==1?19:23)&&
            row.state==std::min(3u,previous+1u+uint32_t(sequence-7)));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        npc.locals==before&&objects.locals==objectBefore&&objects.ingested==78&&objects.writes==78&&
        objects.resolves==78&&objects.verifications==78&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartStationaryHumanRefreshPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartHumanFlagsOnly(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>4||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,4> times{680,684,688,690};
    constexpr int sequence=9;
    const bool refresh=phase<=3;
    const auto tick=uint32_t(28+count+std::min(3,int(phase))),npcTick=uint32_t(26);
    constexpr unsigned members=3;
    const unsigned expectedWrites=156u+(self==2?0u:32u);
    if(stream.restartStationaryHumanRefreshPoll!=5||stream.restartHumanFlagsOnlyPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1]||bool(human)!=refresh)return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==78&&objects.writes==78&&objects.resolves==78&&objects.verifications==78&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick&&stream.npcs.Fresh(now)&&
        stream.players.Tick()==tick-(refresh?1u:0u)&&stream.players.Fresh(now));
    const auto oldHumans=stream.players;const auto npcs=stream.npcs;
    if(refresh){
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=tick)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto humans=stream.players;
    assert(stream.players.Tick()==tick&&stream.players.SameAcceptedFrame(oldHumans,now)==!refresh&&
        stream.players.Fresh(now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+times[std::min(3,int(phase))-1]-2u;
    uint8_t changed=0;
    for(uint8_t id=1;id<=count;++id)if(id!=self){
        const int flags=phase==1?0:phase==2?3:(id+2)%4;
        const int previous=phase==1?(id+2)%4:phase==2?0:phase==3?3:flags;
        if(flags!=previous)changed|=uint8_t(1u<<(id-1));
    }
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&change.movedMask==changed&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+18> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(phase==1?0:phase==2?3:(id+2)%4));
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)+
            (i%3==0?17:i%3==1?19:23)&&
            row.state==std::min(3u,previous+1u+uint32_t(sequence-7)));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        npc.locals==before&&objects.locals==objectBefore&&objects.ingested==78&&objects.writes==78&&
        objects.resolves==78&&objects.verifications==78&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartHumanFlagsOnlyPoll;return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartNpcPositionOnly(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray npcFrame,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||localAt<=0||
        bool(npcFrame)!=(phase<=2))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,3> times{694,698,700};
    constexpr int sequence=9;
    const unsigned step=std::min(2u,unsigned(phase));
    const auto tick=uint32_t(31+count),npcTick=uint32_t(26+step);
    constexpr unsigned members=3;
    const unsigned expectedWrites=156u+(self==2?0u:32u)+3u*step;
    if(stream.restartHumanFlagsOnlyPoll!=4||stream.restartNpcPositionOnlyPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites-(phase<=2?3u:0u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==78&&objects.writes==78&&objects.resolves==78&&objects.verifications==78&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick-(phase<=2?1u:0u)&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;
    if(phase<=2){
        std::array<jint,21> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,21> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(uint32_t(words[1])!=npcTick||words[2]!=3||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,350,[now]{return now;}))return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)==(phase==3)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+686u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&!change.movedMask&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+18> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)+
            (i%3==0?17:i%3==1?19:23)&&
            row.state==std::min(3u,previous+1u+uint32_t(sequence-7)));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(phase<=2&&(npcMask&(1u<<slot))){
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&
                row.writes==before[slot].writes+1&&row.value.z==before[slot].value.z&&
                row.value.healthCenti==before[slot].value.healthCenti&&row.value.flags==before[slot].value.flags);
            if(slot!=17)assert(row.value==before[slot].value);
            else assert(row.value.x==before[slot].value.x+(phase==1?60:0)&&
                row.value.y==before[slot].value.y-(phase==2?45:0)&&row.value.healthCenti==1500&&row.value.flags==0);
        }else assert(row==before[slot]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.ingested==78&&objects.writes==78&&
        objects.resolves==78&&objects.verifications==78&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartNpcPositionOnlyPoll;return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartStationaryNpcRefresh(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray npcFrame,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||localAt<=0||
        bool(npcFrame)!=(phase<=2))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,3> times{704,720,725};
    constexpr int sequence=9;
    const unsigned step=std::min(2u,unsigned(phase));
    const auto tick=uint32_t(31+count),npcTick=uint32_t(28+step);
    constexpr unsigned members=3;
    const unsigned expectedWrites=162u+(self==2?0u:32u)+3u*step;
    if(stream.restartNpcPositionOnlyPoll!=3||stream.restartStationaryNpcRefreshPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites-(phase<=2?3u:0u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==78&&objects.writes==78&&objects.resolves==78&&objects.verifications==78&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick-(phase<=2?1u:0u)&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;
    // Read-only future freshness queries: no artificial renewal or scene polling.
    const uint64_t oldExpiry=base+(phase==1?1046u:phase==2?1052u:1068u);
    const uint64_t newExpiry=base+(phase==1?1052u:1068u);
    assert(oldNpcs.Fresh(oldExpiry)&&!oldNpcs.Fresh(oldExpiry+1u));
    if(phase<=2){
        std::array<jint,21> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,21> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(uint32_t(words[1])!=npcTick||words[2]!=3||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,350,[now]{return now;}))return nullptr;
        assert(stream.npcs.Fresh(oldExpiry+1u)&&
            stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    assert(stream.npcs.Fresh(newExpiry)&&!stream.npcs.Fresh(newExpiry+1u));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)==(phase==3)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+686u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&!change.movedMask&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+18> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];const uint32_t previous=uint32_t((i+1)%4);
        assert(row.descriptorId==ids[i]&&row.counter==2000+2*i+(i%3==0?7:i%3==1?11:13)+
            (i%3==0?17:i%3==1?19:23)&&
            row.state==std::min(3u,previous+1u+uint32_t(sequence-7)));
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(phase<=2&&(npcMask&(1u<<slot))){
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&
                row.writes==before[slot].writes+1&&row.value==before[slot].value);
        }else assert(row==before[slot]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.ingested==78&&objects.writes==78&&
        objects.resolves==78&&objects.verifications==78&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(stream.npcs.Fresh(newExpiry)&&!stream.npcs.Fresh(newExpiry+1u));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartStationaryNpcRefreshPoll;return out;
}

// Independent objective completion over a previously accepted scheduler
// source; no new human or NPC frame and no extension of source freshness.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSchedulerObjectiveCompletion(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>2||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self),receipt=base+938u;
    if(host.restartControlSourceSwitchPoll!=2||stream.restartSchedulerGuestReadbackPoll!=2||
        stream.restartSchedulerObjectiveCompletionPoll+1u!=unsigned(phase)||
        now!=base+942u+4u*unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto humans=stream.players;const auto npcs=stream.npcs;
    const auto generations=stream.generations;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes;
    const auto partGeneration=stream.partIO.publication.Generation();
    const auto partWrites=stream.partIO.writes;
    assert(stream.players.Tick()==52&&stream.players.Fresh(now)&&stream.npcs.Tick()==36&&
        stream.npcs.Fresh(now)&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&objectWrites==120);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    assert(unified.scene.scope==scope&&unified.scene.humanTick==52&&unified.scene.npcTick==36&&
        unified.scene.allyMask==others&&unified.scene.npcMask==UINT32_MAX&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==32&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==52&&unified.bodies->receiptMs==receipt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==receipt&&split.bodies->sourceTick==52);
    std::array<jint,8+6*3+27*10+32*6> result{};
    std::size_t used=0;
    const jint fields[]={jint(unified.scene.humanTick),jint(unified.scene.npcTick),others,
        jint(unified.scene.objectives.size()),split.battle->npcCount,jint(unified.bodies->receiptMs),1,0};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=uint8_t(count);++id)if(id!=self){
        const auto& ally=unified.scene.allies[id];
        unsigned matched=0;
        for(uint8_t i=0;i<unified.bodies->count;++i){
            const auto& body=unified.bodies->humans[i];
            if(body.id!=id)continue;
            assert(ally.id==id&&ally.x==body.xCm&&ally.y==body.yCm&&ally.z==body.zCm&&
                ally.yaw==body.yawCentiDeg&&ally.flags==body.flags&&
                bo_story::SameBodyDisplayAssignment(body,stream.restartBeforeGap.bodies[id]));
            const jint values[]={id,body.xCm,body.yCm,body.zCm,body.yawCentiDeg,body.flags};
            for(jint word:values)result[used++]=word;
            ++matched;
        }
        assert(matched==1);
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
            (i==9?8:0)+(i==22?12:0)+(phase==2?(i==1?4:i==25?6:0):0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        assert(unified.scene.npcs[row.slot]==row);
        const jint values[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:values)result[used++]=word;
    }
    // Check the exact existing receipt budget without advancing a poll clock.
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.generations==generations&&npc.locals==npcBefore&&objects.locals==objectBefore&&
        npc.writes==npcWrites&&objects.writes==objectWrites&&
        stream.partIO.publication.Generation()==partGeneration&&stream.partIO.writes==partWrites&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    assert(used==8u+6u*unsigned(count-1)+27u*10u+32u*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerObjectiveCompletionPoll;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_consumeRestartSchedulerSkip(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray packed,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>2||localAt<=0||
        bool(packed)!=(phase!=1||self!=2))
        return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t at=uint64_t(localAt),now=at+2u,scene=uint64_t(6800+10*count+self);
    const bool held=phase==1&&self==2;
    const auto tick=uint32_t(held?52:52+phase);
    const uint64_t receipt=held?base+938u:at;
    if(host.restartControlSourceSwitchPoll!=2||host.restartSchedulerSkipPoll!=unsigned(phase)||
        stream.restartSchedulerGuestReadbackPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||
        stream.restartSchedulerSkipCapturePoll!=unsigned(phase)||
        stream.restartSchedulerSkipReadbackPoll+1u!=unsigned(phase)||
        at!=base+958u+20u*unsigned(phase-1)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto oldHumans=stream.players;const auto npcs=stream.npcs;
    const auto previousTick=uint32_t(phase==1||self==2?52:53);
    assert(stream.players.Tick()==previousTick&&stream.players.Fresh(now));
    if(packed){
        const auto n=env->GetArrayLength(packed);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(packed,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),at,80,[now]{return now;});
        if(!pose||pose->tick!=tick||pose->receiptMs!=at)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    assert(stream.players.SameAcceptedFrame(oldHumans,now)==held);
    const auto humans=stream.players;
    const auto generations=stream.generations;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes;
    const auto partGeneration=stream.partIO.publication.Generation();
    const auto partWrites=stream.partIO.writes;
    assert(stream.players.Tick()==tick&&stream.players.Fresh(now)&&stream.npcs.Tick()==36&&
        stream.npcs.Fresh(now)&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&objectWrites==120);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==36&&
        unified.scene.allyMask==others&&unified.scene.npcMask==UINT32_MAX&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==32&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==receipt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==receipt&&split.bodies->sourceTick==tick);
    std::array<jint,8+6*3+27*10+32*6> result{};
    std::size_t used=0;
    const jint fields[]={jint(unified.scene.humanTick),jint(unified.scene.npcTick),others,
        jint(unified.scene.objectives.size()),split.battle->npcCount,jint(unified.bodies->receiptMs),held?0:1,0};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=uint8_t(count);++id)if(id!=self){
        const auto& ally=unified.scene.allies[id];
        unsigned matched=0;
        for(uint8_t i=0;i<unified.bodies->count;++i){
            const auto& body=unified.bodies->humans[i];
            if(body.id!=id)continue;
            assert(ally.id==id&&ally.x==body.xCm&&ally.y==body.yCm&&ally.z==body.zCm&&
                ally.yaw==body.yawCentiDeg&&ally.flags==body.flags&&
                bo_story::SameBodyDisplayAssignment(body,stream.restartBeforeGap.bodies[id]));
            const jint values[]={id,body.xCm,body.yCm,body.zCm,body.yawCentiDeg,body.flags};
            for(jint word:values)result[used++]=word;
            ++matched;
        }
        assert(matched==1);
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
            (i==9?8:0)+(i==22?12:0)+(i==1?4:i==25?6:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        assert(unified.scene.npcs[row.slot]==row);
        const jint values[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:values)result[used++]=word;
    }
    // Check the exact existing receipt budget without advancing a poll clock.
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.generations==generations&&npc.locals==npcBefore&&objects.locals==objectBefore&&
        npc.writes==npcWrites&&objects.writes==objectWrites&&
        stream.partIO.publication.Generation()==partGeneration&&stream.partIO.writes==partWrites&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    assert(used==8u+6u*unsigned(count-1)+27u*10u+32u*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerSkipReadbackPoll;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSchedulerHostObjectiveFanout(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>2||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self),receipt=base+978u;
    const bool newer=phase==2||self==2;
    if(host.restartSchedulerSkipPoll!=2||host.restartSchedulerHostObjectiveCaptures!=1||
        stream.restartSchedulerSkipReadbackPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||
        stream.restartSchedulerHostObjectiveFanoutPoll+1u!=unsigned(phase)||
        now!=base+978u+8u*unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto humans=stream.players;const auto npcs=stream.npcs;
    const auto generations=stream.generations;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes;
    const auto partGeneration=stream.partIO.publication.Generation();
    const auto partWrites=stream.partIO.writes;
    assert(stream.players.Tick()==54&&stream.players.Fresh(now)&&stream.npcs.Tick()==36&&
        stream.npcs.Fresh(now)&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&objectWrites==120);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    assert(unified.scene.scope==scope&&unified.scene.humanTick==54&&unified.scene.npcTick==36&&
        unified.scene.allyMask==others&&unified.scene.npcMask==UINT32_MAX&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==32&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==54&&unified.bodies->receiptMs==receipt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==receipt&&split.bodies->sourceTick==54);
    std::array<jint,8+6*3+27*10+32*6> result{};
    std::size_t used=0;
    const jint fields[]={jint(unified.scene.humanTick),jint(unified.scene.npcTick),others,
        jint(unified.scene.objectives.size()),split.battle->npcCount,jint(unified.bodies->receiptMs),newer?19:18,0};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=uint8_t(count);++id)if(id!=self){
        const auto& ally=unified.scene.allies[id];
        unsigned matched=0;
        for(uint8_t i=0;i<unified.bodies->count;++i){
            const auto& body=unified.bodies->humans[i];
            if(body.id!=id)continue;
            assert(ally.id==id&&ally.x==body.xCm&&ally.y==body.yCm&&ally.z==body.zCm&&
                ally.yaw==body.yawCentiDeg&&ally.flags==body.flags&&
                bo_story::SameBodyDisplayAssignment(body,stream.restartBeforeGap.bodies[id]));
            const jint values[]={id,body.xCm,body.yCm,body.zCm,body.yawCentiDeg,body.flags};
            for(jint word:values)result[used++]=word;
            ++matched;
        }
        assert(matched==1);
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
            (i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0)+(newer?(i==2?9:i==24?11:0):0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        assert(unified.scene.npcs[row.slot]==row);
        const jint values[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:values)result[used++]=word;
    }
    // Check the exact existing receipt budget without advancing a poll clock.
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.generations==generations&&npc.locals==npcBefore&&objects.locals==objectBefore&&
        npc.writes==npcWrites&&objects.writes==objectWrites&&
        stream.partIO.publication.Generation()==partGeneration&&stream.partIO.writes==partWrites&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    assert(used==8u+6u*unsigned(count-1)+27u*10u+32u*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerHostObjectiveFanoutPoll;
    return out;
}

// Positive fixture observation of all NPC slots after the scheduler/objective fanout.
// Synthetic memory keys and clock only; not a live engine capture.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartSchedulerHostNpcs(
    JNIEnv* env,jclass,jint count){
    if(!env||count<2||count>4)return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    const auto mask=uint8_t((1u<<count)-1u);
    const auto boundaryCurrent=[&]()noexcept{
        if(host.restartSchedulerSkipPoll!=2||host.restartSchedulerHostObjectiveCaptures!=1||
            host.restartSchedulerHostNpcCaptures||!host.mission.MatchesCommitted(ticket))return false;
        for(uint8_t self=2;self<=uint8_t(count);++self)
            if(sparseGuestWorlds[std::size_t(count)*5u+self].restartSchedulerHostObjectiveFanoutPoll!=2)
                return false;
        return true;
    };
    if(!boundaryCurrent())return nullptr;
    constexpr uint32_t root=0x100000u,base=root+0xA0u,stride=0x3C0u;
    struct Row{
        uint32_t model=0,controller=0;
        float x=0,y=0,z=0,hp=0;
        uint32_t dying=0;
        uint8_t dead=0;
    };
    std::array<Row,32> rows{};
    for(uint32_t i=0;i<rows.size();++i){
        auto& row=rows[i];
        row.model=0x200000u+i*0x100u;
        row.controller=0x300000u+i*0x100u;
        row.x=88.f+float(i)/100.f+(i==3?0.5f:0.f);
        row.y=-89.f-float(i)/100.f;
        row.z=90.f+float(i)/100.f;
        row.hp=i%7u==0?0.f:23.f-float(i)/100.f-(i==17?1.f:0.f);
        row.dead=uint8_t(i%7u==0);
    }
    const auto read32=[&](uint32_t key,uint32_t& value)noexcept{
        if(key==0x002D1980u){value=root;return true;}
        if(key<base||key>=base+32u*stride)return false;
        const auto& row=rows[(key-base)/stride];
        switch((key-base)%stride){
        case 0x320u:value=row.model;return true;
        case 0x324u:value=row.controller;return true;
        case 0xA0u:value=std::bit_cast<uint32_t>(row.x);return true;
        case 0xA4u:value=std::bit_cast<uint32_t>(row.y);return true;
        case 0xA8u:value=std::bit_cast<uint32_t>(row.z);return true;
        case 0x2F0u:value=std::bit_cast<uint32_t>(row.hp);return true;
        case 0x384u:value=row.dying;return true;
        default:return false;
        }
    };
    const auto read8=[&](uint32_t key,uint8_t& value)noexcept{
        if(key<base||key>=base+32u*stride||(key-base)%stride!=0x3ADu)
            return false;
        value=rows[(key-base)/stride].dead;return true;
    };
    const auto contains=[&](uint32_t model,uint32_t size)noexcept{
        if(!model||size!=0x60u)return false;
        for(const auto& row:rows)if(row.model==model)return true;
        return false;
    };
    const auto readValue=[&](uint32_t slot,uint32_t model,
        OriginalHostNpcWireValue& value)noexcept{
        return ReadOriginalHostNpcWireValue(slot,model,read32,read8,contains,value);
    };
    std::array<OriginalHostNpcSlotMembership,32> membership{};
    std::array<OriginalHostNpcWireValue,32> values{};
    // Full independently selected fixture scope plus source serial/count.
    std::array<jint,206> result{};
    result[0]=301+count;result[1]=72;result[2]=83;result[3]=94;
    result[4]=0;result[5]=jint(ticket.nonce);result[6]=43;
    result[7]=jint(ticket.mission);result[8]=0;result[9]=jint(ticket.scene_epoch);result[10]=mask;
    result[11]=37;
    std::size_t used=14;
    for(uint32_t i=0;i<rows.size();++i){
        const uint32_t slot=base+i*stride;
        auto& member=membership[i];
        if(!read32(slot+0x320u,member.model)||!read32(slot+0x324u,member.controller))
            return nullptr;
        if(!member.model||!member.controller)continue;
        auto& value=values[i];
        if(!readValue(slot,member.model,value))return nullptr;
        const jint fields[]={jint(i),value.x,value.y,value.z,value.health,value.dead};
        for(auto field:fields)result[used++]=field;
    }
    result[12]=jint((used-14)/6);
    assert(result[12]==32);
    // Recheck all 32 memberships and each captured value after JNI
    // allocation. Synthetic monotonic clock, no claim of runtime latency.
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    const uint64_t sampled=1200000u+100u*uint64_t(count);
    unsigned clockReads=0;
    uint32_t age=0;
    const auto current=[&]()noexcept{
        return boundaryCurrent()&&host.mission.MatchesCommitted(ticket);
    };
    if(!ConfirmOriginalHostNpcTimedPublication(sampled,
        [&]()noexcept{return sampled+(++clockReads==1?5u:7u);},current,
        [&]()noexcept{return OriginalHostNpcSnapshotStillCurrent(
            root,membership,values,read32,readValue);},age))return nullptr;
    assert(clockReads==2&&age==7);
    result[13]=jint(age);
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartSchedulerHostNpcCaptures;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSchedulerHostNpcFanout(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray npcFrame,jint remaining,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||localAt<=0||bool(npcFrame)!=(phase==2)||remaining!=(phase==2?342:-1))
        return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self),receipt=base+978u;
    const bool newer=phase!=1;
    const uint32_t npcTick=newer?37u:36u;
    if(host.restartSchedulerSkipPoll!=2||host.restartSchedulerHostObjectiveCaptures!=1||
        stream.restartSchedulerSkipReadbackPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||
        stream.restartSchedulerHostObjectiveFanoutPoll!=2||host.restartSchedulerHostNpcCaptures!=1||
        stream.restartSchedulerHostNpcFanoutPoll+1u!=unsigned(phase)||
        now!=base+(phase==1?1002u:phase==2?1010u:1014u)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto humans=stream.players;const auto oldNpcs=stream.npcs;
    const auto generations=stream.generations;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes;
    const auto partGeneration=stream.partIO.publication.Generation();
    const auto partWrites=stream.partIO.writes;
    assert(stream.players.Tick()==54&&stream.players.Fresh(now)&&stream.npcs.Tick()==(phase==3?37u:36u)&&
        stream.npcs.Fresh(now)&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&objectWrites==120);
    if(phase==2){
        std::array<jint,3+32*6> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,3+32*6> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(words[1]!=37||words[2]!=32||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,uint32_t(remaining),[now]{return now;}))
            return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    assert(stream.npcs.Tick()==npcTick&&
        stream.npcs.SameAcceptedFrame(oldNpcs,now)==(phase!=2)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    const auto npcs=stream.npcs;
    const uint64_t npcExpiry=base+(newer?1350u:1240u);
    assert(stream.npcs.Fresh(npcExpiry)&&!stream.npcs.Fresh(npcExpiry+1u)&&
        npc.writes==npcWrites+(phase==2?32u:0u)&&npc.verifications==npc.writes);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    assert(unified.scene.scope==scope&&unified.scene.humanTick==54&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==UINT32_MAX&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==32&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==54&&unified.bodies->receiptMs==receipt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==receipt&&split.bodies->sourceTick==54);
    std::array<jint,8+6*3+27*10+32*6> result{};
    std::size_t used=0;
    const jint fields[]={jint(unified.scene.humanTick),jint(unified.scene.npcTick),others,
        jint(unified.scene.objectives.size()),split.battle->npcCount,jint(unified.bodies->receiptMs),19,jint(npc.writes-npcWrites)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=uint8_t(count);++id)if(id!=self){
        const auto& ally=unified.scene.allies[id];
        unsigned matched=0;
        for(uint8_t i=0;i<unified.bodies->count;++i){
            const auto& body=unified.bodies->humans[i];
            if(body.id!=id)continue;
            assert(ally.id==id&&ally.x==body.xCm&&ally.y==body.yCm&&ally.z==body.zCm&&
                ally.yaw==body.yawCentiDeg&&ally.flags==body.flags&&
                bo_story::SameBodyDisplayAssignment(body,stream.restartBeforeGap.bodies[id]));
            const jint values[]={id,body.xCm,body.yCm,body.zCm,body.yawCentiDeg,body.flags};
            for(jint word:values)result[used++]=word;
            ++matched;
        }
        assert(matched==1);
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
            (i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0)+(i==2?9:i==24?11:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        assert(row.x==8800+row.slot+(newer&&row.slot==3?50:0)&&row.y==-8900-row.slot&&
            row.z==9000+row.slot&&row.healthCenti==(row.slot%7u==0?0:2300-row.slot-(newer&&row.slot==17?100:0))&&
            row.flags==(row.slot%7u==0?1:0));
        const jint values[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:values)result[used++]=word;
    }
    // Check the exact existing receipt budget without advancing a poll clock.
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.generations==generations&&(phase==2||npc.locals==npcBefore)&&objects.locals==objectBefore&&
        npc.writes==npcWrites+(phase==2?32u:0u)&&objects.writes==objectWrites&&
        stream.partIO.publication.Generation()==partGeneration&&stream.partIO.writes==partWrites&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    assert(used==8u+6u*unsigned(count-1)+27u*10u+32u*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerHostNpcFanoutPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSchedulerObjectSuffix(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frames,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self),receipt=base+978u;
    constexpr uint32_t npcTick=37;
    const bool newer=true;
    const unsigned delivered=phase==1?(self==2?5u:2u):phase==2?(self==2?0u:3u):0u;
    const unsigned previous=phase==1?120u:phase==2?(self==2?124u:122u):125u;
    const unsigned applied=phase==1?(self==2?124u:122u):125u;
    const unsigned ingestedBefore=phase==1?120u:phase==2?(self==2?125u:122u):125u;
    const unsigned ingested=ingestedBefore+delivered,pending=ingested-applied;
    if(bool(frames)!=(delivered!=0))return nullptr;
    if(host.restartSchedulerSkipPoll!=2||host.restartSchedulerHostObjectiveCaptures!=1||
        stream.restartSchedulerSkipReadbackPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||
        stream.restartSchedulerHostObjectiveFanoutPoll!=2||host.restartSchedulerHostNpcCaptures!=1||
        stream.restartSchedulerHostNpcFanoutPoll!=3||stream.restartSchedulerObjectSuffixPoll+1u!=unsigned(phase)||
        now!=base+1014u+4u*unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto humans=stream.players;const auto oldNpcs=stream.npcs;
    const auto generations=stream.generations;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes;
    const auto partGeneration=stream.partIO.publication.Generation();
    const auto partWrites=stream.partIO.writes;
    assert(stream.players.Tick()==54&&stream.players.Fresh(now)&&stream.npcs.Tick()==37u&&
        stream.npcs.Fresh(now)&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.objects.Pending()==ingestedBefore-previous&&!stream.objects.Poisoned()&&objectWrites==previous&&
        objects.ingested==ingestedBefore&&objects.resolves==previous&&objects.verifications==previous);
    if(delivered){
        std::array<jint,50> raw{};
        if(env->GetArrayLength(frames)!=jsize(10u*delivered)||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(frames,0,jsize(10u*delivered),raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<delivered;++i){
            std::array<int32_t,10> words{};
            for(unsigned k=0;k<words.size();++k)words[k]=int32_t(raw[10*i+k]);
            assert(stream.objects.CanAcceptPolledEvent());
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
            ++objects.ingested;
        }
    }
    SparseSchedulerObjectSuffixIO io(npc,objects,npcWrites,previous,applied);
    const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,stream.players,stream.npcs,
        stream.objects,now);
    assert(status==(pending?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
        stream.objects.Pending()==pending&&!stream.objects.Poisoned()&&
        objects.ingested==ingested&&objects.writes==applied&&objects.resolves==applied&&objects.verifications==applied&&
        !io.resolves&&!io.writes&&!io.verifications&&npc.locals==npcBefore&&npc.writes==npcWrites&&npc.verifications==npcWrites);
    const auto npcs=stream.npcs;
    assert(stream.npcs.SameAcceptedFrame(oldNpcs,now)&&stream.npcs.Fresh(base+1350u)&&
        !stream.npcs.Fresh(base+1351u));
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    assert(unified.scene.scope==scope&&unified.scene.humanTick==54&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==UINT32_MAX&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==32&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==54&&unified.bodies->receiptMs==receipt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==receipt&&split.bodies->sourceTick==54);
    std::array<jint,11+6*3+27*10+32*6+9*4> result{};
    std::size_t used=0;
    const jint fields[]={jint(unified.scene.humanTick),jint(unified.scene.npcTick),others,
        jint(unified.scene.objectives.size()),split.battle->npcCount,jint(unified.bodies->receiptMs),19,jint(applied-previous),jint(applied),jint(pending),jint(ingested)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=uint8_t(count);++id)if(id!=self){
        const auto& ally=unified.scene.allies[id];
        unsigned matched=0;
        for(uint8_t i=0;i<unified.bodies->count;++i){
            const auto& body=unified.bodies->humans[i];
            if(body.id!=id)continue;
            assert(ally.id==id&&ally.x==body.xCm&&ally.y==body.yCm&&ally.z==body.zCm&&
                ally.yaw==body.yawCentiDeg&&ally.flags==body.flags&&
                bo_story::SameBodyDisplayAssignment(body,stream.restartBeforeGap.bodies[id]));
            const jint values[]={id,body.xCm,body.yCm,body.zCm,body.yawCentiDeg,body.flags};
            for(jint word:values)result[used++]=word;
            ++matched;
        }
        assert(matched==1);
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
            (i==9?8:0)+(i==22?12:0)+(i==1?4:0)+(i==25?6:0)+(i==2?9:i==24?11:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        assert(row.x==8800+row.slot+(newer&&row.slot==3?50:0)&&row.y==-8900-row.slot&&
            row.z==9000+row.slot&&row.healthCenti==(row.slot%7u==0?0:2300-row.slot-(newer&&row.slot==17?100:0))&&
            row.flags==(row.slot%7u==0?1:0));
        const jint values[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:values)result[used++]=word;
    }
    for(unsigned i=previous;i<applied;++i){
        const auto slot=i%8u;const auto& row=objects.locals[slot];
        assert(row.key==objectBefore[slot].key&&row.actor==objectBefore[slot].actor&&
            row.generation==objectBefore[slot].generation&&row.kind==objectBefore[slot].kind&&
            row.writes==objectBefore[slot].writes+1&&row.writes==16&&row.state==2);
        const jint values[]={jint(26+i),jint(slot),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:values)result[used++]=word;
    }
    for(unsigned slot=0;slot<objects.locals.size();++slot){
        bool changed=false;
        for(unsigned i=previous;i<applied;++i)changed|=(i%8u==slot);
        if(!changed)assert(objects.locals[slot]==objectBefore[slot]);
    }
    // Check the exact existing receipt budget without advancing a poll clock.
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.generations==generations&&npc.locals==npcBefore&&
        npc.writes==npcWrites&&objects.writes==applied&&
        stream.partIO.publication.Generation()==partGeneration&&stream.partIO.writes==partWrites&&
        stream.objects.Pending()==pending&&!stream.objects.Poisoned());
    assert(used==11u+6u*unsigned(count-1)+27u*10u+32u*6u+9u*(applied-previous)&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerObjectSuffixPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartSchedulerAfterEvents(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jboolean fromTouch,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase!=1||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=2||
       stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=2||stream.restartPollLimitPoll!=unsigned(self==2?2:6)||stream.restartControlSourceSwitchPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||stream.restartSchedulerSkipCapturePoll!=2||stream.restartSchedulerObjectSuffixPoll!=3||stream.restartSchedulerAfterEventsCapturePoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll!=2||host.restartPollLimitPoll!=6||host.restartControlSourceSwitchPoll!=2||host.restartSchedulerSkipPoll!=2||host.restartSchedulerAfterEventsPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=fromTouch==JNI_TRUE;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1&&report->fromTouch==(fromTouch==JNI_TRUE));
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerAfterEventsCapturePoll;stream.padReadAt=at;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSchedulerAfterEvents(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||phase!=1||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll!=2||host.restartPollLimitPoll!=6||host.restartControlSourceSwitchPoll!=2||host.restartSchedulerSkipPoll!=2||host.restartSchedulerAfterEventsPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=2||stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=2||stream.restartPollLimitPoll!=unsigned(self==2?2:6)||stream.restartControlSourceSwitchPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||stream.restartSchedulerSkipCapturePoll!=2||stream.restartSchedulerObjectSuffixPoll!=3||stream.restartSchedulerAfterEventsCapturePoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    assert(localAt==400000+1000*count+2960+20*phase);
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    const auto changed=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==changed&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(59+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(54+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const uint32_t sequence=uint32_t((id==2?40:id==3?43:42)+phase);
            // Independent ordinary reports continue for every guest,
            // even when a receiver misses one world publication.
            constexpr int latest[3][1][6]={
                {{-8192,8192,320,-160,0,255}},
                {{8192,0,-640,480,255,0}},
                {{-8192,-8192,960,-800,255,255}}
            };
            const auto& want=latest[id-2][phase-1];
            const int lx=want[0],ly=want[1],rx=want[2],ry=want[3];
            const bool jump=want[4]==255,fire=want[5]==255;
            const int yaw=id==4?-700*id:700*id;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==yaw);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartSchedulerAfterEventsPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_consumeRestartSchedulerAfterEvents(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray packed,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase!=1||localAt<=0||!packed)
        return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t at=uint64_t(localAt),now=at+2u,scene=uint64_t(6800+10*count+self);
    constexpr uint32_t tick=55;
    const uint64_t receipt=at;
    if(host.restartControlSourceSwitchPoll!=2||host.restartSchedulerSkipPoll!=2||host.restartSchedulerAfterEventsPoll!=unsigned(phase)||
        stream.restartSchedulerGuestReadbackPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||
        stream.restartSchedulerSkipCapturePoll!=2||stream.restartSchedulerSkipReadbackPoll!=2||
        stream.restartSchedulerObjectSuffixPoll!=3||stream.restartSchedulerAfterEventsCapturePoll!=unsigned(phase)||
        stream.restartSchedulerAfterEventsReadbackPoll+1u!=unsigned(phase)||at!=base+1040u||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto oldHumans=stream.players;const auto npcs=stream.npcs;
    constexpr uint32_t previousTick=54;
    assert(stream.players.Tick()==previousTick&&stream.players.Fresh(now));
    if(packed){
        const auto n=env->GetArrayLength(packed);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(packed,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),at,80,[now]{return now;});
        if(!pose||pose->tick!=tick||pose->receiptMs!=at)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    assert(!stream.players.SameAcceptedFrame(oldHumans,now));
    const auto humans=stream.players;
    const auto generations=stream.generations;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes;
    const auto partGeneration=stream.partIO.publication.Generation();
    const auto partWrites=stream.partIO.writes;
    assert(stream.players.Tick()==tick&&stream.players.Fresh(now)&&stream.npcs.Tick()==37&&
        stream.npcs.Fresh(now)&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&objectWrites==125&&objects.ingested==125&&objects.resolves==125&&objects.verifications==125);
    for(unsigned slot=0;slot<objects.locals.size();++slot){
        const auto& row=objects.locals[slot];
        assert(row.key==((uint64_t(18)<<32)|(0x80000500u+slot))&&row.kind==2&&
            row.state==(slot<5?2:1)&&row.writes==(slot<5?16u:15u));
    }
    assert(stream.npcs.Fresh(base+1350u)&&!stream.npcs.Fresh(base+1351u));
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==37&&
        unified.scene.allyMask==others&&unified.scene.npcMask==UINT32_MAX&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==32&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==receipt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==receipt&&split.bodies->sourceTick==tick);
    std::array<jint,8+6*3+27*10+32*6> result{};
    std::size_t used=0;
    const jint fields[]={jint(unified.scene.humanTick),jint(unified.scene.npcTick),others,
        jint(unified.scene.objectives.size()),split.battle->npcCount,jint(unified.bodies->receiptMs),19,jint(objects.writes)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=uint8_t(count);++id)if(id!=self){
        const auto& ally=unified.scene.allies[id];
        unsigned matched=0;
        for(uint8_t i=0;i<unified.bodies->count;++i){
            const auto& body=unified.bodies->humans[i];
            if(body.id!=id)continue;
            assert(ally.id==id&&ally.x==body.xCm&&ally.y==body.yCm&&ally.z==body.zCm&&
                ally.yaw==body.yawCentiDeg&&ally.flags==body.flags&&
                bo_story::SameBodyDisplayAssignment(body,stream.restartBeforeGap.bodies[id]));
            const jint values[]={id,body.xCm,body.yCm,body.zCm,body.yawCentiDeg,body.flags};
            for(jint word:values)result[used++]=word;
            ++matched;
        }
        assert(matched==1);
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
            (i==9?8:0)+(i==22?12:0)+(i==1?4:i==25?6:0)+(i==2?9:i==24?11:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        const jint values[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:values)result[used++]=word;
    }
    // Check the exact existing receipt budget without advancing a poll clock.
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.generations==generations&&npc.locals==npcBefore&&objects.locals==objectBefore&&
        npc.writes==npcWrites&&objects.writes==objectWrites&&
        stream.partIO.publication.Generation()==partGeneration&&stream.partIO.writes==partWrites&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    assert(used==8u+6u*unsigned(count-1)+27u*10u+32u*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerAfterEventsReadbackPoll;
    return out;
}


// Cosmetic reads of the actual scheduler-backed receiver state, no new ingress.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_sampleRestartSchedulerDisplay(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jlong requested,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>4||requested<=0||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),target=uint64_t(requested),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,4> times{1030,1044,1058,1059};
    if(host.restartSchedulerSkipPoll!=2||host.restartSchedulerHostObjectiveCaptures!=1||
        host.restartSchedulerHostNpcCaptures!=1||host.restartSchedulerAfterEventsPoll!=unsigned(phase!=1)||
        stream.restartSchedulerObjectSuffixPoll!=3||stream.restartSchedulerAfterEventsReadbackPoll!=unsigned(phase!=1)||
        stream.restartSchedulerDisplayPoll+1u!=unsigned(phase)||now!=base+times[phase-1]||
        target!=base+(phase==1?978u:1009u)||!host.mission.MatchesCommitted(ticket)||
        !stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    const auto humans=stream.players;const auto npcs=stream.npcs;
    const auto generations=stream.generations;
    const auto& npc=stream.restartNpcIO;const auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes;
    const auto partGeneration=stream.partIO.publication.Generation();
    const auto partWrites=stream.partIO.writes;
    const uint32_t currentTick=phase==1?54u:55u;
    const uint64_t receipt=base+(phase==1?978u:1040u);
    assert(stream.players.Tick()==currentTick&&stream.players.Fresh(now)&&
        stream.npcs.Tick()==37&&stream.npcs.Fresh(now)&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&objectWrites==125&&objects.ingested==125&&
        objects.resolves==125&&objects.verifications==125&&npc.verifications==npcWrites);
    if(phase==1)stream.restartSchedulerDisplayPrevious=stream.players;
    assert(stream.restartSchedulerDisplayPrevious.Tick()==54&&
        stream.restartSchedulerDisplayPrevious.Fresh(now)==(phase<=3)&&
        stream.restartSchedulerDisplayPrevious.Fresh(base+1058u)&&
        !stream.restartSchedulerDisplayPrevious.Fresh(base+1059u));
    const auto current=bo_story::ReadCommittedGuestPuppetValues(stream.mission,ticket,key,scene,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,now);
    assert(current&&current->sourceTick==currentTick&&current->receiptMs==receipt);
    PuppetDisplaySample sample{};
    assert(stream.restartSchedulerDisplaySampler.Poll(stream.mission,ticket,key,scene,3,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
        true,true,target,now,sample));
    const bool midpoint=phase==2||phase==3;
    assert(sample.count==count-1&&sample.sceneEpoch==ticket.scene_epoch&&sample.story==ticket.nonce&&
        sample.fromTick==(phase<=3?54u:55u)&&sample.toTick==currentTick&&
        sample.fromReceiptMs==base+(phase<=3?978u:1040u)&&sample.toReceiptMs==receipt&&
        sample.sampleMs==base+(phase==1?978u:midpoint?1009u:1040u));
    std::array<jint,10+6*3> result{};std::size_t used=0;
    const jint fields[]={jint(sample.fromTick),jint(sample.toTick),jint(sample.fromReceiptMs),jint(sample.toReceiptMs),
        jint(sample.sampleMs),sample.count,jint(sample.sceneEpoch),jint(sample.story),jint(stream.npcs.Tick()),jint(objects.writes)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=uint8_t(count);++id)if(id!=self){
        unsigned found=0;
        for(uint8_t i=0;i<sample.count;++i){
            const auto& row=sample.humans[i];if(row.id!=id)continue;
            assert(bo_story::SameBodyDisplayAssignment(row,stream.restartBeforeGap.bodies[id]));
            const PuppetPoseValue* endpoint=nullptr;
            for(uint8_t k=0;k<current->count;++k)if(current->humans[k].id==id)endpoint=&current->humans[k];
            assert(endpoint&&bo_story::SameBodyDisplayAssignment(row,*endpoint));
            if(!midpoint)assert(row.xCm==endpoint->xCm&&row.yCm==endpoint->yCm&&row.zCm==endpoint->zCm&&
                row.yawCentiDeg==endpoint->yawCentiDeg&&row.flags==endpoint->flags);
            const jint values[]={id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags};
            for(jint word:values)result[used++]=word;
            ++found;
        }
        assert(found==1);
    }
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.npcs.Fresh(base+1350u)&&!stream.npcs.Fresh(base+1351u)&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.generations==generations&&npc.locals==npcBefore&&objects.locals==objectBefore&&
        npc.writes==npcWrites&&objects.writes==objectWrites&&stream.partIO.publication.Generation()==partGeneration&&
        stream.partIO.writes==partWrites&&!stream.objects.Pending()&&!stream.objects.Poisoned());
    assert(used==10u+6u*unsigned(count-1)&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerDisplayPoll;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureRestartSchedulerMotionNext(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray raw,jboolean fromTouch,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||(phase<1||phase>9)||
       !raw||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t at=uint64_t(localAt);
    if(stream.restartRecoveryPoll!=5||stream.restartPadPoll!=5||
       stream.restartResumedPadPoll!=2||stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||
       stream.restartOrdinaryPadPoll!=2||stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
       stream.restartStationaryLookActionsPoll!=2||
       stream.restartOrthogonalPadSwitchPoll!=2||
       stream.restartIndependentActionReleasePoll!=3||
       stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||
       stream.restartHeldPadRefreshPoll!=1||
       stream.restartIndependentLookRecenterPoll!=2||
       stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=2||stream.restartPollLimitPoll!=unsigned(self==2?2:6)||stream.restartControlSourceSwitchPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||stream.restartSchedulerSkipCapturePoll!=2||stream.restartSchedulerObjectSuffixPoll!=3||stream.restartSchedulerAfterEventsCapturePoll!=1||stream.restartSchedulerDisplayPoll!=4||stream.restartSchedulerMotionDisplayPoll!=unsigned(phase==1?2:phase>=4?6:phase+2)||stream.restartSchedulerMotionGapPoll!=unsigned(phase==4?3:phase==5?4:phase==6?6:phase>=7?7:0)||(phase>=7&&(stream.restartSchedulerNpcRolloverPoll!=5||stream.restartSchedulerDeadlinePoll!=3||stream.restartSchedulerRequalificationPoll!=unsigned(phase-7)))||stream.restartSchedulerMotionNextCapturePoll!=unsigned(phase-1)||
       host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||
       host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll!=2||host.restartPollLimitPoll!=6||host.restartControlSourceSwitchPoll!=2||host.restartSchedulerSkipPoll!=2||host.restartSchedulerAfterEventsPoll!=1||host.restartSchedulerMotionNextPoll!=unsigned(phase-1)||at<=stream.padReadAt||
       !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto serial=stream.padTap.CaptureSerial();
    if(raw){
        if(env->GetArrayLength(raw)!=6||env->ExceptionCheck())return nullptr;
        std::array<jint,6> words{};
        env->GetIntArrayRegion(raw,0,6,words.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<4;++i)if(words[i]<-32768||words[i]>32767)return nullptr;
        for(unsigned i=4;i<6;++i)if(words[i]<0||words[i]>255)return nullptr;
        OriginalLocalPadFrame sample{};
        sample.connected=true;sample.fromTouch=fromTouch==JNI_TRUE;
        sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
        sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
        sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
        stream.padTap.Capture(sample,at-1);
    }
    const auto report=stream.padReader.Read(stream.mission,ticket,stream.padTap,true,key,
        uint32_t(6800+10*count+self),at);
    const auto after=stream.padTap.CaptureSerial();
    assert(report&&after==serial+1u);
    if(report)assert(report->ageMs==1&&report->fromTouch==(fromTouch==JNI_TRUE));
    const auto command=report?QuantizeOriginalGuestPad(report->connected,report->lx,report->ly,
        report->a,report->rightTrigger):OriginalGuestPadCommand{};
    const std::array<jint,10> result{report?1:0,jint(after),report?jint(report->ageMs):-1,
        command.moveX,command.moveY,report?report->rx:0,report?report->ry:0,
        command.fire?1:0,command.jump?1:0,report&&report->fromTouch?1:0};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerMotionNextCapturePoll;stream.padReadAt=at;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSchedulerMotionNext(
    JNIEnv* env,jclass,jint count,jint phase,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||(phase<1||phase>9)||!envelope||localAt<=0)
        return nullptr;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=restartTicket(count);
    if(host.restartRecoveryCapture!=3||host.restartResumedInputPoll!=3||host.restartOrdinaryInputPoll!=3||host.restartStaggeredInputPoll!=3||host.restartStationaryLookActionsPoll!=2||host.restartOrthogonalPadSwitchPoll!=2||host.restartIndependentActionReleasePoll!=3||host.restartInterleavedFreshPadReportsPoll!=3||host.restartHeldPadRefreshPoll!=2||host.restartIndependentLookRecenterPoll!=2||host.restartAnalogActionThresholdPoll!=3||host.restartAxisBoundaryPoll!=3||host.restartLookRangePoll!=3||host.restartSameMillisecondPoll!=2||host.restartQueuedPadPoll!=2||host.restartMotionAgeSplitPoll!=2||host.restartPollLimitPoll!=6||host.restartControlSourceSwitchPoll!=2||host.restartSchedulerSkipPoll!=2||host.restartSchedulerAfterEventsPoll!=1||host.restartSchedulerMotionNextPoll+1u!=unsigned(phase)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    for(uint8_t self=2;self<=uint8_t(count);++self){
        const auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
        if(stream.restartRecoveryPoll!=5||stream.restartResumedPadPoll!=2||
            stream.restartSimultaneousGuestMotionEventBacklogPoll!=4||stream.restartOrdinaryPadPoll!=2||
            stream.restartStaggeredPadPoll!=unsigned(self==2?2:1)||
            stream.restartStationaryLookActionsPoll!=2||stream.restartOrthogonalPadSwitchPoll!=2||stream.restartIndependentActionReleasePoll!=3||stream.restartInterleavedFreshPadReportsPoll!=unsigned(self==2||self==3)||stream.restartHeldPadRefreshPoll!=1||stream.restartIndependentLookRecenterPoll!=2||stream.restartAnalogActionThresholdPoll!=3||stream.restartAxisBoundaryPoll!=3||stream.restartLookRangePoll!=3||stream.restartSameMillisecondPoll!=2||stream.restartQueuedPadPoll!=2||stream.restartMotionAgeSplitPoll!=2||stream.restartPollLimitPoll!=unsigned(self==2?2:6)||stream.restartControlSourceSwitchPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||stream.restartSchedulerSkipCapturePoll!=2||stream.restartSchedulerObjectSuffixPoll!=3||stream.restartSchedulerAfterEventsCapturePoll!=1||stream.restartSchedulerDisplayPoll!=4||stream.restartSchedulerMotionDisplayPoll!=unsigned(phase==1?2:phase>=4?6:phase+2)||stream.restartSchedulerMotionGapPoll!=unsigned(phase==4?3:phase==5?4:phase==6?6:phase>=7?7:0)||(phase>=7&&(stream.restartSchedulerNpcRolloverPoll!=5||stream.restartSchedulerDeadlinePoll!=3||stream.restartSchedulerRequalificationPoll!=unsigned(phase-7)))||stream.restartSchedulerMotionNextCapturePoll!=unsigned(phase))
            return nullptr;
    }
    const auto at=Clock::time_point{milliseconds(localAt)},now=at+milliseconds(3);
    const auto offered=count-1;
    assert(localAt==400000+1000*count+2980+20*phase);
    if(envelope){
        const auto n=env->GetArrayLength(envelope);
        if(n!=13+9*offered||env->ExceptionCheck())return nullptr;
        std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> raw{};
        env->GetIntArrayRegion(envelope,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const std::array<int32_t,13> prefix{370+count,1,0,43,0,2600+count,
            ticket.participants,301+count,72,83,94,int32_t(ticket.scene_epoch),offered};
        for(std::size_t i=0;i<prefix.size();++i)if(words[i]!=prefix[i])return nullptr;
        if(host.inbox.IngestScoped(words.data(),std::size_t(n),at+milliseconds(2),at,[now]{return now;})
                !=unsigned(offered))return nullptr;
    }
    HostControlTransitionFrame current{};
    const auto remote=uint8_t(ticket.participants&~1u);
    const auto fresh=remote;
    const auto changed=remote;
    assert(host.controls.Poll(host.mission,ticket,host.inbox,3,now,current)&&
        current.available&&!current.replaceAll&&current.lifecycleGeneration==3&&
        current.changedMask==changed&&!current.clearedMask&&
        current.current.freshMask==fresh);
    std::array<jint,9+3*19+2+3*28+3> result{};
    std::size_t used=0;
    const jint header[]={current.available?1:0,current.replaceAll?1:0,current.changedMask,current.clearedMask,
        current.current.freshMask,jint(current.current.epoch),current.current.participants,
        jint(current.lifecycleGeneration),jint(offered)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=2;id<=uint8_t(count);++id){
        const auto& row=current.current.remote[id-2];
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint word:fields)result[used++]=word;
    }
    {
        const auto scheduled=host.restartScheduler.Advance(host.mission,ticket,host.inbox,uint32_t(60+phase),now);
        assert(scheduled.batch.freshPeerMask==fresh&&scheduled.acceptedPublicationTick==uint32_t(55+phase)&&
            scheduled.batch.lifecycleGeneration==3);
        for(uint8_t id=2;id<=uint8_t(count);++id){
            const auto& pad=scheduled.batch.ports[id-2];
            const uint32_t sequence=uint32_t((id==2?41:id==3?44:43)+phase);
            // Independent ordinary reports continue for every guest,
            // even when a receiver misses one world publication.
            constexpr int latest[3][9][6]={
                {{8192,0,-320,160,255,0},{0,8192,111,-222,0,255},{0,-8192,-333,444,255,0},{8192,0,200,-300,0,255},{8192,0,-210,310,255,0},{-8192,8192,220,-320,0,255},{8192,0,230,-330,255,0},{8192,0,-240,340,0,255},{-8192,8192,250,-350,255,0}},
                {{0,-8192,640,-480,0,255},{8192,0,-555,666,255,0},{-8192,0,777,-888,0,255},{-8192,8192,-400,500,255,0},{-8192,0,410,-510,0,255},{8192,-8192,-420,520,255,0},{-8192,0,430,-530,0,255},{-8192,8192,-440,540,255,0},{8192,0,450,-550,0,255}},
                {{8192,8192,-960,800,0,255},{8192,0,999,-1100,0,255},{-8192,8192,-1222,1333,255,0},{8192,-8192,600,-700,0,255},{0,8192,-610,710,255,0},{0,-8192,620,-720,0,255},{0,8192,-630,730,255,0},{0,-8192,640,-740,0,255},{0,8192,-650,750,255,0}}
            };
            const auto& want=latest[id-2][phase-1];
            const int lx=want[0],ly=want[1],rx=want[2],ry=want[3];
            const bool jump=want[4]==255,fire=want[5]==255;
            const int yaw=id==4?-700*id:700*id;
            assert(pad.connected&&pad.port==id-1&&pad.sequence==sequence&&
                pad.lx==lx&&pad.ly==ly&&pad.rx==rx&&pad.ry==ry&&
                pad.analog[0]==(jump?255:0)&&pad.analog[7]==(fire?255:0)&&
                pad.yawCentiDegrees==yaw);
            const jint fields[]={pad.connected?1:0,pad.port,jint(pad.sequence),pad.lx,pad.ly,
                pad.rx,pad.ry,pad.analog[0],pad.analog[7],pad.yawCentiDegrees};
            for(jint word:fields)result[used++]=word;
        }
        result[used++]=jint(scheduled.acceptedPublicationTick);
        result[used++]=jint(scheduled.publication.capturedAtMs);
        for(uint8_t self=2;self<=uint8_t(count);++self){
            const auto& p=scheduled.views.guests[self-2];
            assert(p.count==std::size_t(4+6*count));
            for(std::size_t i=0;i<p.count;++i)result[used++]=p.words[i];
        }
        if(phase>=5)for(uint8_t id=2;id<=uint8_t(count);++id){
            const unsigned clip=phase>=6&&id==4?1u:2u;
            assert(scheduled.hostClips[id]==clip);
            result[used++]=jint(scheduled.hostClips[id]);
        }
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.restartSchedulerMotionNextPoll;
    return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_consumeRestartSchedulerMotionNext(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray packed,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||(phase<1||phase>6)||localAt<=0||!packed)
        return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t at=uint64_t(localAt),now=at+2u,scene=uint64_t(6800+10*count+self);
    const uint32_t tick=uint32_t(55+phase);
    const uint64_t receipt=at;
    if(host.restartControlSourceSwitchPoll!=2||host.restartSchedulerSkipPoll!=2||host.restartSchedulerAfterEventsPoll!=1||host.restartSchedulerMotionNextPoll!=unsigned(phase)||
        stream.restartSchedulerGuestReadbackPoll!=2||stream.restartSchedulerObjectiveCompletionPoll!=2||
        stream.restartSchedulerSkipCapturePoll!=2||stream.restartSchedulerSkipReadbackPoll!=2||
        stream.restartSchedulerObjectSuffixPoll!=3||stream.restartSchedulerAfterEventsCapturePoll!=1||stream.restartSchedulerAfterEventsReadbackPoll!=1||
        stream.restartSchedulerMotionDisplayPoll!=unsigned(phase==1?2:phase>=4?6:phase+2)||stream.restartSchedulerMotionGapPoll!=unsigned(phase==4?3:phase==5?4:phase==6?6:0)||stream.restartSchedulerMotionNextCapturePoll!=unsigned(phase)||
        stream.restartSchedulerMotionNextReadbackPoll+1u!=unsigned(phase)||at!=base+(phase>=4?1260u+30u*unsigned(phase-4):1084u+44u*unsigned(phase-1))||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    const auto oldHumans=stream.players;const auto npcs=stream.npcs;
    const uint32_t previousTick=tick-1u;
    assert(stream.players.Tick()==previousTick&&stream.players.Fresh(now)==(phase!=4));
    if(phase==4)assert(stream.barrier.SourceCoherent(now)&&!stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(packed){
        const auto n=env->GetArrayLength(packed);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(packed,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),at,80,[now]{return now;});
        if(!pose||pose->tick!=tick||pose->receiptMs!=at)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    assert(!stream.players.SameAcceptedFrame(oldHumans,now));
    const auto humans=stream.players;
    const auto generations=stream.generations;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes;
    const auto partGeneration=stream.partIO.publication.Generation();
    const auto partWrites=stream.partIO.writes;
    assert(stream.players.Tick()==tick&&stream.players.Fresh(now)&&stream.npcs.Tick()==37&&
        stream.npcs.Fresh(now)&&stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&objectWrites==125&&objects.ingested==125&&objects.resolves==125&&objects.verifications==125);
    for(unsigned slot=0;slot<objects.locals.size();++slot){
        const auto& row=objects.locals[slot];
        assert(row.key==((uint64_t(18)<<32)|(0x80000500u+slot))&&row.kind==2&&
            row.state==(slot<5?2:1)&&row.writes==(slot<5?16u:15u));
    }
    assert(stream.npcs.Fresh(base+1350u)&&!stream.npcs.Fresh(base+1351u));
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==37&&
        unified.scene.allyMask==others&&unified.scene.npcMask==UINT32_MAX&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==32&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==receipt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==receipt&&split.bodies->sourceTick==tick);
    std::array<jint,8+6*3+27*10+32*6> result{};
    std::size_t used=0;
    const jint fields[]={jint(unified.scene.humanTick),jint(unified.scene.npcTick),others,
        jint(unified.scene.objectives.size()),split.battle->npcCount,jint(unified.bodies->receiptMs),19,jint(objects.writes)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=uint8_t(count);++id)if(id!=self){
        const auto& ally=unified.scene.allies[id];
        unsigned matched=0;
        for(uint8_t i=0;i<unified.bodies->count;++i){
            const auto& body=unified.bodies->humans[i];
            if(body.id!=id)continue;
            assert(ally.id==id&&ally.x==body.xCm&&ally.y==body.yCm&&ally.z==body.zCm&&
                ally.yaw==body.yawCentiDeg&&ally.flags==body.flags&&
                bo_story::SameBodyDisplayAssignment(body,stream.restartBeforeGap.bodies[id]));
            const jint values[]={id,body.xCm,body.yCm,body.zCm,body.yawCentiDeg,body.flags};
            for(jint word:values)result[used++]=word;
            ++matched;
        }
        assert(matched==1);
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+
            (i==9?8:0)+(i==22?12:0)+(i==1?4:i==25?6:0)+(i==2?9:i==24?11:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        const jint values[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
        for(jint word:values)result[used++]=word;
    }
    // Check the exact existing receipt budget without advancing a poll clock.
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.generations==generations&&npc.locals==npcBefore&&objects.locals==objectBefore&&
        npc.writes==npcWrites&&objects.writes==objectWrites&&
        stream.partIO.publication.Generation()==partGeneration&&stream.partIO.writes==partWrites&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    assert(used==8u+6u*unsigned(count-1)+27u*10u+32u*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerMotionNextReadbackPoll;
    return out;
}


// Absolute body presentation and per-human cosmetic clip decisions.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_readRestartSchedulerMotion(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>6||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,6> offsets{1030,1060,1086,1090,1130,1174};
    const uint32_t tick=phase==1?54u:phase==2?55u:phase<=4?56u:uint32_t(phase+52);
    const uint64_t receipt=base+(phase==1?978u:phase==2?1040u:phase<=4?1084u:1084u+44u*unsigned(phase-4));
    if(host.restartSchedulerAfterEventsPoll!=unsigned(phase>=2)||host.restartSchedulerMotionNextPoll!=unsigned(phase>=5?phase-3:phase>=3?1:0)||
        stream.restartSchedulerObjectSuffixPoll!=3||stream.restartSchedulerAfterEventsReadbackPoll!=unsigned(phase>=2)||
        stream.restartSchedulerDisplayPoll!=(phase==1?1u:4u)||
        stream.restartSchedulerMotionNextReadbackPoll!=unsigned(phase>=5?phase-3:phase>=3?1:0)||
        stream.restartSchedulerMotionDisplayPoll+1u!=unsigned(phase)||now!=base+offsets[phase-1]||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    const auto humans=stream.players;const auto npcs=stream.npcs;
    const auto generations=stream.generations;
    const auto& npc=stream.restartNpcIO;const auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes;
    const auto partGeneration=stream.partIO.publication.Generation();const auto partWrites=stream.partIO.writes;
    assert(stream.players.Tick()==tick&&stream.players.Fresh(now)&&stream.npcs.Tick()==37&&stream.npcs.Fresh(now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&objectWrites==125&&
        objects.ingested==125&&objects.resolves==125&&objects.verifications==125&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    const auto selected=bo_story::ReadCommittedGuestPuppetValues(stream.mission,ticket,key,scene,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,now);
    assert(selected&&selected->sourceTick==tick&&selected->receiptMs==receipt);
    bo_story::CommittedBodyMotionDisplayState shown{};
    assert(stream.restartSchedulerMotionDisplay.Poll(ticket,uint8_t(self),3,43,selected,shown));
    const auto mask=uint8_t(ticket.participants&~(1u<<(self-1)));
    const auto moved=uint8_t((phase==2||phase==3||phase>=5)?mask&~1u:0u);
    const auto& display=shown.display;
    assert(display.current.ticket==ticket&&display.current.sourceTick==tick&&display.current.receiptMs==receipt&&
        display.current.visibleMask==mask&&display.addedMask==(phase==1?mask:0u)&&!display.retiredMask&&
        display.movedMask==moved&&display.replaceAll==(phase==1));
    std::array<jint,9+7*3> result{};std::size_t used=0;
    const jint header[]={jint(tick),jint(receipt),mask,display.addedMask,display.retiredMask,display.movedMask,
        display.replaceAll?1:0,jint(stream.npcs.Tick()),jint(objectWrites)};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=1;id<=4;++id){
        if(!(mask&(1u<<(id-1)))){assert(!shown.desiredClip[id]);continue;}
        const auto& row=display.current.bodies[id];
        assert(row.id==id&&bo_story::SameBodyDisplayAssignment(row,stream.restartBeforeGap.bodies[id]));
        const unsigned clip=(phase==6?(id==3||id==4):phase>=3&&(id==2||id==4))?2u:1u;
        assert(shown.desiredClip[id]==clip);
        const jint words[]={id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,jint(shown.desiredClip[id])};
        for(jint word:words)result[used++]=word;
    }
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.npcs.Fresh(base+1350u)&&!stream.npcs.Fresh(base+1351u)&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.generations==generations&&npc.locals==npcBefore&&objects.locals==objectBefore&&
        npc.writes==npcWrites&&objects.writes==objectWrites&&stream.partIO.publication.Generation()==partGeneration&&
        stream.partIO.writes==partWrites&&!stream.objects.Pending()&&!stream.objects.Poisoned());
    assert(used==9u+7u*unsigned(count-1));
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerMotionDisplayPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_readRestartSchedulerMotionGap(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>7||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,7> offsets{1252,1253,1254,1262,1292,1293,1322};
    const bool visible=phase==1||phase>=4;
    const uint32_t tick=phase==7?61u:phase>=5?60u:phase==4?59u:58u;
    const uint64_t receipt=base+(phase==7?1320u:phase>=5?1290u:phase==4?1260u:1172u);
    const unsigned sourcePoll=phase==7?6u:phase>=5?5u:phase==4?4u:3u;
    if(host.restartSchedulerMotionNextPoll!=sourcePoll||stream.restartSchedulerMotionNextReadbackPoll!=sourcePoll||
        stream.restartSchedulerMotionDisplayPoll!=6||stream.restartSchedulerMotionGapPoll+1u!=unsigned(phase)||
        now!=base+offsets[phase-1]||!host.mission.MatchesCommitted(ticket)||
        !stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    const auto humans=stream.players;const auto npcs=stream.npcs;const auto generations=stream.generations;
    const auto& npc=stream.restartNpcIO;const auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes;
    const auto partGeneration=stream.partIO.publication.Generation();const auto partWrites=stream.partIO.writes;
    // Read-only display checks. Do not call Observe on the expired pair:
    // that would intentionally reset quorum and require three new frames.
    const bool coherent=stream.barrier.SourceCoherent(now);
    const bool current=stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now);
    assert(stream.players.Tick()==tick&&stream.players.Fresh(now)==visible&&coherent&&current==visible&&
        stream.npcs.Tick()==37&&stream.npcs.Fresh(now)&&objectWrites==125&&
        objects.ingested==125&&objects.resolves==125&&objects.verifications==125&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    const auto selected=bo_story::ReadCommittedGuestPuppetValues(stream.mission,ticket,key,scene,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,now);
    assert(bool(selected)==visible);
    if(selected)assert(selected->sourceTick==tick&&selected->receiptMs==receipt);
    bo_story::CommittedBodyMotionDisplayState shown{};
    assert(stream.restartSchedulerMotionDisplay.Poll(ticket,uint8_t(self),3,43,selected,shown));
    const auto mask=uint8_t(ticket.participants&~(1u<<(self-1)));
    const auto& display=shown.display;
    assert(display.current.visibleMask==(visible?mask:0u)&&display.current.sourceTick==(visible?tick:0u)&&
        display.current.receiptMs==(visible?receipt:0u)&&display.addedMask==(phase==4?mask:0u)&&
        display.retiredMask==(phase==2?mask:0u)&&display.movedMask==((phase==5||phase==7)?(mask&~1u):0u)&&display.replaceAll==(phase>=2&&phase<=4));
    if(visible)assert(display.current.ticket==ticket&&display.current.self==self);
    std::array<jint,12+7*3> result{};std::size_t used=0;
    const jint header[]={jint(display.current.sourceTick),jint(display.current.receiptMs),display.current.visibleMask,
        display.addedMask,display.retiredMask,display.movedMask,display.replaceAll?1:0,
        jint(stream.npcs.Tick()),jint(objectWrites),current?1:0,jint(stream.players.Tick()),coherent?1:0};
    for(jint word:header)result[used++]=word;
    for(uint8_t id=1;id<=4;++id){
        if(!(display.current.visibleMask&(1u<<(id-1)))){assert(!shown.desiredClip[id]);continue;}
        const auto& row=display.current.bodies[id];
        assert(row.id==id&&bo_story::SameBodyDisplayAssignment(row,stream.restartBeforeGap.bodies[id]));
        const unsigned clip=((phase==1&&(id==3||id==4))||(phase==7&&(id==2||id==3)))?2u:1u;
        assert(shown.desiredClip[id]==clip);
        const jint words[]={id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,jint(shown.desiredClip[id])};
        for(jint word:words)result[used++]=word;
    }
    // Compare old snapshots at their original valid boundary without
    // changing the clock in the live display or gate.
    const uint64_t comparisonAt=phase>=4?now:base+1252u;
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.players.SameAcceptedFrame(humans,comparisonAt)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.npcs.Fresh(base+1350u)&&!stream.npcs.Fresh(base+1351u)&&
        stream.generations==generations&&npc.locals==npcBefore&&objects.locals==objectBefore&&
        npc.writes==npcWrites&&objects.writes==objectWrites&&
        stream.partIO.publication.Generation()==partGeneration&&stream.partIO.writes==partWrites&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    assert(used==12u+(visible?7u*unsigned(count-1):0u));
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerMotionGapPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSchedulerNpcRollover(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray packed,jint remaining,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>5||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self),receipt=base+1320u;
    constexpr std::array<uint64_t,5> offsets{1342,1350,1351,1356,1360};
    const bool early=self==2,complete=phase==(early?2:4);
    const bool newer=phase>=(early?2:4),visible=early||phase!=3;
    if(bool(packed)!=complete||remaining!=(complete?(early?342:336):-1)||
        host.restartSchedulerMotionNextPoll!=6||stream.restartSchedulerMotionNextReadbackPoll!=6||
        stream.restartSchedulerMotionGapPoll!=7||stream.restartSchedulerNpcRolloverPoll+1u!=unsigned(phase)||
        now!=base+offsets[phase-1]||!host.mission.MatchesCommitted(ticket)||
        !stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    const auto humans=stream.players;const auto oldNpcs=stream.npcs;const auto generations=stream.generations;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes,objectCalls=npc.objectCalls;
    const auto partGeneration=stream.partIO.publication.Generation();const auto partWrites=stream.partIO.writes;
    assert(stream.players.Tick()==61&&stream.players.Fresh(now)&&stream.barrier.SourceCoherent(now)&&
        stream.npcs.Tick()==(phase>(early?2:4)?38u:37u)&&objectWrites==125&&objects.ingested==125&&
        objects.resolves==125&&objects.verifications==125&&!stream.objects.Pending()&&!stream.objects.Poisoned());
    if(complete){
        std::array<jint,3+32*6> raw{};
        if(env->GetArrayLength(packed)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(packed,0,jsize(raw.size()),raw.data());if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,3+32*6> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(words[1]!=38||words[2]!=32||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,uint32_t(remaining),[now]{return now;}))
            return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    const uint64_t npcExpiry=base+(newer?1690u:1350u);
    assert(stream.npcs.Tick()==(newer?38u:37u)&&stream.npcs.Fresh(now)==visible&&
        stream.npcs.Fresh(npcExpiry)&&!stream.npcs.Fresh(npcExpiry+1u)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)==visible);
    // Read-only presentation on the old expired pair; canonical application
    // must decline it without mutating either inbox or local object records.
    const auto applied=stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,stream.objects,now);
    assert(applied==(visible?OriginalCanonicalApplyStatus::Applied:OriginalCanonicalApplyStatus::Rejected));
    const auto npcs=stream.npcs;
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||!match(uint64_t(scope.mission),1)||
        !match(uint64_t(scope.stage),2)||!match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split));
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified));
    assert(bool(split.battle)==visible&&bool(split.progress)==visible&&bool(split.bodies)==visible&&
        unified.scene.visible==visible&&bool(unified.bodies)==visible);
    bo_story::CommittedBodyMotionDisplayState shown{};
    assert(stream.restartSchedulerMotionDisplay.Poll(ticket,uint8_t(self),3,43,split.bodies,shown));
    const auto mask=uint8_t(ticket.participants&~(1u<<(self-1)));
    const auto& display=shown.display;
    assert(display.current.visibleMask==(visible?mask:0u)&&display.current.sourceTick==(visible?61u:0u)&&
        display.current.receiptMs==(visible?receipt:0u)&&display.addedMask==(!early&&phase==4?mask:0u)&&
        display.retiredMask==(!early&&phase==3?mask:0u)&&!display.movedMask&&display.replaceAll==(!early&&(phase==3||phase==4)));
    std::array<jint,12+7*3+27*10+32*6> result{};std::size_t used=0;
    const jint fields[]={visible?1:0,jint(stream.npcs.Tick()),jint(npc.writes-npcWrites),display.current.visibleMask,
        display.addedMask,display.retiredMask,display.replaceAll?1:0,jint(display.current.receiptMs),
        jint(stream.players.Tick()),jint(objects.writes),stream.players.Fresh(now)?1:0,stream.npcs.Fresh(now)?1:0};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=4;++id){
        if(!(display.current.visibleMask&(1u<<(id-1)))){assert(!shown.desiredClip[id]);continue;}
        const auto& row=display.current.bodies[id];
        assert(row.id==id&&bo_story::SameBodyDisplayAssignment(row,stream.restartBeforeGap.bodies[id]));
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==row.xCm&&ally.y==row.yCm&&ally.z==row.zCm&&ally.yaw==row.yawCentiDeg&&ally.flags==row.flags);
        const unsigned clip=(early||phase<=2)&&(id==2||id==3)?2u:1u;
        assert(shown.desiredClip[id]==clip);
        const jint words[]={id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,jint(shown.desiredClip[id])};
        for(jint word:words)result[used++]=word;
    }
    if(visible){
        assert(unified.scene.scope==scope&&unified.scene.humanTick==61&&unified.scene.npcTick==stream.npcs.Tick()&&
            unified.scene.allyMask==mask&&unified.scene.npcMask==UINT32_MAX&&unified.scene.objectives==checked.values&&
            split.progress->objectives.values==checked.values&&split.battle->npcCount==32&&split.battle->allyCount==count-1&&
            unified.bodies->sourceTick==61&&unified.bodies->receiptMs==receipt&&split.bodies->receiptMs==receipt);
        for(const auto& row:unified.scene.objectives){
            for(auto value:row.descriptorId)result[used++]=jint(value);
            result[used++]=jint(row.counter);result[used++]=jint(row.state);
        }
        for(uint8_t i=0;i<split.battle->npcCount;++i){
            const auto& row=split.battle->npcs[i];
            const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
            assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
            const jint words[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
            for(jint word:words)result[used++]=word;
        }
    }
    const uint64_t compareAt=visible?now:base+1350u;
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,compareAt)&&
        (complete||stream.npcs.SameAcceptedFrame(oldNpcs,compareAt))&&stream.generations==generations&&
        (complete||npc.locals==npcBefore)&&npc.writes==npcWrites+(complete?32u:0u)&&npc.verifications==npc.writes&&
        npc.objectCalls==objectCalls&&objects.locals==objectBefore&&objects.writes==objectWrites&&
        stream.partIO.publication.Generation()==partGeneration&&stream.partIO.writes==partWrites&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    for(unsigned slot=0;slot<npc.locals.size();++slot){
        assert(npc.locals[slot].actor==npcBefore[slot].actor&&npc.locals[slot].generation==npcBefore[slot].generation&&
            npc.locals[slot].writes==npcBefore[slot].writes+(complete?1u:0u));
    }
    assert(used==12u+(visible?7u*unsigned(count-1)+27u*10u+32u*6u:0u));
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerNpcRolloverPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSchedulerPresentationDeadline(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self),receipt=base+1320u;
    const bool visible=phase==1,unifiedFirst=self==2;
    if(host.restartSchedulerMotionNextPoll!=6||stream.restartSchedulerMotionNextReadbackPoll!=6||
        stream.restartSchedulerMotionGapPoll!=7||stream.restartSchedulerNpcRolloverPoll!=5||
        stream.restartSchedulerDeadlinePoll+1u!=unsigned(phase)||now!=base+(phase==1?1398u:phase==2?1400u:1402u)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    const auto humans=stream.players;const auto npcs=stream.npcs;const auto generations=stream.generations;
    const auto& npc=stream.restartNpcIO;const auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes,objectCalls=npc.objectCalls;
    const auto partGeneration=stream.partIO.publication.Generation();const auto partWrites=stream.partIO.writes;
    assert(stream.players.Tick()==61&&stream.players.Fresh(now)==(phase!=3)&&
        stream.npcs.Tick()==38&&stream.npcs.Fresh(now)&&stream.barrier.SourceCoherent(now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)==(phase!=3)&&
        objectWrites==125&&objects.ingested==125&&objects.resolves==125&&objects.verifications==125&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||!match(uint64_t(scope.mission),1)||
        !match(uint64_t(scope.stage),2)||!match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    auto& split=stream.restartSchedulerDeadlineSplit;
    auto& unified=stream.restartSchedulerDeadlineUnified;
    if(phase==2)assert(split.battle&&split.progress&&split.bodies&&unified.scene.visible&&unified.bodies);
    if(phase!=2)assert(!split.battle&&!split.progress&&!split.bodies&&!unified.scene.visible&&!unified.bodies);
    unsigned splitReads=0,unifiedReads=0;
    uint64_t finalAt=now;
    // Use one monotonic synthetic clock. Only the first path crosses the
    // deadline during its final check; the second begins already expired.
    const auto splitClock=[&]()noexcept{
        ++splitReads;
        if(phase==2&&!unifiedFirst&&splitReads==6)finalAt=now+1u;
        return finalAt;
    };
    const auto unifiedClock=[&]()noexcept{
        ++unifiedReads;
        if(phase==2&&unifiedFirst&&unifiedReads==3)finalAt=now+1u;
        return finalAt;
    };
    const auto pollSplit=[&]{
        return bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
            scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
            stream.generations,true,true,splitClock,split);
    };
    const auto pollUnified=[&]{
        return stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,
            stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
            true,true,unifiedClock,unified);
    };
    if(unifiedFirst){assert(pollUnified());assert(pollSplit());}
    else {assert(pollSplit());assert(pollUnified());}
    assert(splitReads==unsigned(phase==2?(unifiedFirst?2:6):visible?6:2)&&
        unifiedReads==unsigned(phase==2?(unifiedFirst?3:1):visible?3:1)&&finalAt==now+(phase==2?1u:0u)&&
        bool(split.battle)==visible&&bool(split.progress)==visible&&bool(split.bodies)==visible&&
        unified.scene.visible==visible&&bool(unified.bodies)==visible&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,finalAt)==visible);
    if(!visible)assert(!unified.scene.allyMask&&!unified.scene.npcMask&&unified.scene.objectives.empty());
    bo_story::CommittedBodyMotionDisplayState shown{};
    assert(stream.restartSchedulerMotionDisplay.Poll(ticket,uint8_t(self),3,43,split.bodies,shown));
    const auto mask=uint8_t(ticket.participants&~(1u<<(self-1)));
    const auto& display=shown.display;
    assert(display.current.visibleMask==(visible?mask:0u)&&display.current.sourceTick==(visible?61u:0u)&&
        display.current.receiptMs==(visible?receipt:0u)&&!display.addedMask&&
        display.retiredMask==(phase==2?mask:0u)&&!display.movedMask&&display.replaceAll==!visible);
    std::array<jint,17+7*3+27*10+32*6> result{};std::size_t used=0;
    const jint fields[]={split.battle?1:0,split.progress?1:0,split.bodies?1:0,unified.scene.visible?1:0,
        display.current.visibleMask,display.retiredMask,display.addedMask,display.movedMask,display.replaceAll?1:0,
        jint(stream.players.Tick()),jint(stream.npcs.Tick()),jint(objectWrites),jint(splitReads),jint(unifiedReads),
        jint(finalAt),stream.npcs.Fresh(finalAt)?1:0,stream.barrier.SourceCoherent(finalAt)?1:0};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=4;++id){
        if(!(display.current.visibleMask&(1u<<(id-1)))){assert(!shown.desiredClip[id]);continue;}
        const auto& row=display.current.bodies[id];
        assert(row.id==id&&bo_story::SameBodyDisplayAssignment(row,stream.restartBeforeGap.bodies[id]));
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==row.xCm&&ally.y==row.yCm&&ally.z==row.zCm&&ally.yaw==row.yawCentiDeg&&ally.flags==row.flags);
        const unsigned clip=unifiedFirst&&(id==2||id==3)?2u:1u;
        assert(shown.desiredClip[id]==clip);
        const jint words[]={id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,jint(shown.desiredClip[id])};
        for(jint word:words)result[used++]=word;
    }
    if(visible){
        assert(unified.scene.scope==scope&&unified.scene.humanTick==61&&unified.scene.npcTick==38&&
            unified.scene.allyMask==mask&&unified.scene.npcMask==UINT32_MAX&&unified.scene.objectives==checked.values&&
            split.progress->objectives.values==checked.values&&split.battle->npcCount==32&&split.battle->allyCount==count-1&&
            unified.bodies->sourceTick==61&&unified.bodies->receiptMs==receipt&&split.bodies->receiptMs==receipt);
        for(const auto& row:unified.scene.objectives){
            for(auto value:row.descriptorId)result[used++]=jint(value);
            result[used++]=jint(row.counter);result[used++]=jint(row.state);
        }
        for(uint8_t i=0;i<split.battle->npcCount;++i){
            const auto& row=split.battle->npcs[i];
            const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
            assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
            const jint words[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
            for(jint word:words)result[used++]=word;
        }
    }
    // The display expiry never mutates or renews the selected sources.
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.players.SameAcceptedFrame(humans,base+1400u)&&stream.npcs.SameAcceptedFrame(npcs,finalAt)&&
        stream.npcs.Fresh(base+1690u)&&!stream.npcs.Fresh(base+1691u)&&stream.generations==generations&&
        npc.locals==npcBefore&&npc.writes==npcWrites&&npc.verifications==npcWrites&&npc.objectCalls==objectCalls&&
        objects.locals==objectBefore&&objects.writes==objectWrites&&stream.partIO.publication.Generation()==partGeneration&&
        stream.partIO.writes==partWrites&&!stream.objects.Pending()&&!stream.objects.Poisoned());
    assert(used==17u+(visible?7u*unsigned(count-1)+27u*10u+32u*6u:0u));
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerDeadlinePoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_consumeRestartSchedulerRequalification(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray packed,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!packed||!objectiveFrame||count<2||count>4||self<2||self>count||phase<7||phase>9||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t receipt=uint64_t(localAt),now=receipt+2u,scene=uint64_t(6800+10*count+self);
    const uint32_t tick=uint32_t(55+phase);
    const bool visible=phase==9;
    if(host.restartSchedulerMotionNextPoll!=unsigned(phase)||stream.restartSchedulerMotionNextCapturePoll!=unsigned(phase)||
        stream.restartSchedulerMotionNextReadbackPoll!=6||stream.restartSchedulerMotionGapPoll!=7||
        stream.restartSchedulerNpcRolloverPoll!=5||stream.restartSchedulerDeadlinePoll!=3||
        stream.restartSchedulerRequalificationPoll!=unsigned(phase-7)||receipt!=base+1465u+30u*unsigned(phase-7)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    const auto oldHumans=stream.players;const auto npcs=stream.npcs;const auto generations=stream.generations;
    const auto& npc=stream.restartNpcIO;const auto& objects=stream.restartObjectRing;
    const auto npcBefore=npc.locals;const auto objectBefore=objects.locals;
    const unsigned npcWrites=npc.writes,objectWrites=objects.writes,objectCalls=npc.objectCalls;
    const auto partGeneration=stream.partIO.publication.Generation();const auto partWrites=stream.partIO.writes;
    assert(stream.players.Tick()==tick-1u&&stream.players.Fresh(now)==(phase!=7)&&
        !stream.barrier.SourceCoherent(now)&&stream.npcs.Tick()==38&&stream.npcs.Fresh(now)&&
        objectWrites==125&&objects.ingested==125&&objects.resolves==125&&objects.verifications==125&&
        !stream.objects.Pending()&&!stream.objects.Poisoned());
    std::array<jint,28> raw{};const auto n=env->GetArrayLength(packed);
    if(n!=4+6*count||env->ExceptionCheck())return nullptr;
    env->GetIntArrayRegion(packed,0,n,raw.data());if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,28> words{};
    for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
    const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
        stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),receipt,80,[now]{return now;});
    assert(pose&&pose->tick==tick&&pose->receiptMs==receipt&&!stream.players.SameAcceptedFrame(oldHumans,now));
    const bool observed=stream.barrier.Observe(key,scene,stream.players,stream.npcs,now);
    const bool repeated=stream.barrier.Observe(key,scene,stream.players,stream.npcs,now+1u);
    assert(observed==visible&&repeated==visible&&stream.barrier.SourceCoherent(now+1u)==visible&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now+1u)==visible);
    // Ingested pose remains a detached value; it cannot authorize display
    // until the canonical pair requalifies. Retain its real receipt.
    PuppetPoseBatch accepted{};
    assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now+1u,accepted)&&
        accepted.sourceTick==tick&&accepted.receiptMs==receipt);
    const auto humans=stream.players;
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||!match(uint64_t(scope.mission),1)||
        !match(uint64_t(scope.stage),2)||!match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);
    const auto clock=[now]{return now+1u;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split));
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified));
    assert(bool(split.battle)==visible&&bool(split.progress)==visible&&bool(split.bodies)==visible&&
        unified.scene.visible==visible&&bool(unified.bodies)==visible);
    bo_story::CommittedBodyMotionDisplayState shown{};
    assert(stream.restartSchedulerMotionDisplay.Poll(ticket,uint8_t(self),3,43,split.bodies,shown));
    const auto mask=uint8_t(ticket.participants&~(1u<<(self-1)));
    const auto& display=shown.display;
    assert(display.current.visibleMask==(visible?mask:0u)&&display.addedMask==(visible?mask:0u)&&
        display.current.sourceTick==(visible?tick:0u)&&display.current.receiptMs==(visible?receipt:0u)&&
        !display.retiredMask&&!display.movedMask&&display.replaceAll);
    std::array<jint,14+7*3+27*10+32*6> result{};std::size_t used=0;
    const jint fields[]={jint(stream.players.Tick()),jint(stream.npcs.Tick()),observed?1:0,repeated?1:0,
        unified.scene.visible?1:0,display.current.visibleMask,display.addedMask,display.retiredMask,display.movedMask,
        display.replaceAll?1:0,jint(receipt),jint(objectWrites),stream.players.Fresh(now+1u)?1:0,stream.npcs.Fresh(now+1u)?1:0};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=4;++id){
        if(!(display.current.visibleMask&(1u<<(id-1)))){assert(!shown.desiredClip[id]);continue;}
        const auto& row=display.current.bodies[id];const auto& ally=unified.scene.allies[id];
        assert(row.id==id&&bo_story::SameBodyDisplayAssignment(row,stream.restartBeforeGap.bodies[id])&&
            ally.id==id&&ally.x==row.xCm&&ally.y==row.yCm&&ally.z==row.zCm&&ally.yaw==row.yawCentiDeg&&ally.flags==row.flags&&
            shown.desiredClip[id]==1u);
        const jint fields[]={id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags,jint(shown.desiredClip[id])};
        for(jint word:fields)result[used++]=word;
    }
    if(visible){
        assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==38&&
            unified.scene.allyMask==mask&&unified.scene.npcMask==UINT32_MAX&&unified.scene.objectives==checked.values&&
            split.progress->objectives.values==checked.values&&split.battle->npcCount==32&&split.battle->allyCount==count-1&&
            unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==receipt&&split.bodies->receiptMs==receipt);
        for(const auto& row:unified.scene.objectives){
            for(auto value:row.descriptorId)result[used++]=jint(value);
            result[used++]=jint(row.counter);result[used++]=jint(row.state);
        }
        for(uint8_t i=0;i<split.battle->npcCount;++i){
            const auto& row=split.battle->npcs[i];
            const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
            assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
            const jint words[]={row.slot,row.x,row.y,row.z,row.healthCenti,row.flags};
            for(jint word:words)result[used++]=word;
        }
    }
    assert(stream.players.Fresh(receipt+80u)&&!stream.players.Fresh(receipt+81u)&&
        stream.players.SameAcceptedFrame(humans,now+1u)&&stream.npcs.SameAcceptedFrame(npcs,now+1u)&&
        stream.npcs.Fresh(base+1690u)&&!stream.npcs.Fresh(base+1691u)&&stream.generations==generations&&
        npc.locals==npcBefore&&npc.writes==npcWrites&&npc.verifications==npcWrites&&npc.objectCalls==objectCalls&&
        objects.locals==objectBefore&&objects.writes==objectWrites&&stream.partIO.publication.Generation()==partGeneration&&
        stream.partIO.writes==partWrites&&!stream.objects.Pending()&&!stream.objects.Poisoned());
    assert(used==14u+(visible?7u*unsigned(count-1)+27u*10u+32u*6u:0u));
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSchedulerRequalificationPoll;return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartObjectiveCounterOnly(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>5||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,5> times{730,734,738,742,744};
    const int sequence=9+std::min(2,int(phase)/2);
    const auto tick=uint32_t(31+count);
    constexpr uint32_t npcTick=30;
    constexpr unsigned members=3;
    const unsigned expectedWrites=168u+(self==2?0u:32u);
    if(stream.restartStationaryNpcRefreshPoll!=3||stream.restartObjectiveCounterOnlyPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==78&&objects.writes==78&&objects.resolves==78&&objects.verifications==78&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick&&stream.npcs.Fresh(now)&&
        stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+686u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&!change.movedMask&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+18> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?45:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0&&sequence>=10?7:0)+(i==26&&sequence==11?13:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        npc.locals==before&&objects.locals==objectBefore&&objects.ingested==78&&objects.writes==78&&
        objects.resolves==78&&objects.verifications==78&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartObjectiveCounterOnlyPoll;return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartPendingProgressHuman(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>4||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,4> times{748,752,756,760};
    const int sequence=phase<3?11:12;
    const bool refresh=phase==2;
    const auto tick=uint32_t((phase==1?31:32)+count),npcTick=uint32_t(30);
    constexpr unsigned members=3;
    const unsigned expectedWrites=168u+(self==2?0u:32u);
    if(stream.restartObjectiveCounterOnlyPoll!=5||stream.restartPendingProgressHumanPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1]||bool(human)!=refresh)return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==78&&objects.writes==78&&objects.resolves==78&&objects.verifications==78&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick&&stream.npcs.Fresh(now)&&
        stream.players.Tick()==tick-(refresh?1u:0u)&&stream.players.Fresh(now));
    const auto oldHumans=stream.players;const auto npcs=stream.npcs;
    if(refresh){
        const auto n=env->GetArrayLength(human);
        if(n!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(n)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=tick)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const auto humans=stream.players;
    assert(stream.players.Tick()==tick&&stream.players.SameAcceptedFrame(oldHumans,now)==!refresh&&
        stream.players.Fresh(now)&&stream.npcs.SameAcceptedFrame(npcs,now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+(phase==1?686u:750u);
    const uint8_t changed=refresh?1u:0u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&change.movedMask==changed&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+18> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?(phase==1?45:80):0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+2)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13&&sequence==12?5:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        npc.locals==before&&objects.locals==objectBefore&&objects.ingested==78&&objects.writes==78&&
        objects.resolves==78&&objects.verifications==78&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartPendingProgressHumanPoll;return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartPendingProgressNpc(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray npcFrame,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>4||localAt<=0||
        bool(npcFrame)!=(phase==2))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,4> times{764,768,772,776};
    const int sequence=phase<3?12:13;
    const bool refresh=phase==2;
    const auto tick=uint32_t(32+count),npcTick=uint32_t(phase==1?30:31);
    constexpr unsigned members=3;
    const unsigned expectedWrites=168u+(self==2?0u:32u)+(phase==1?0u:3u);
    if(stream.restartPendingProgressHumanPoll!=4||stream.restartPendingProgressNpcPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites-(refresh?3u:0u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==78&&objects.writes==78&&objects.resolves==78&&objects.verifications==78&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick-(refresh?1u:0u)&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;
    if(refresh){
        std::array<jint,21> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,21> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(uint32_t(words[1])!=npcTick||words[2]!=3||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,350,[now]{return now;}))return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)==!refresh&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<31);
    const uint64_t currentAt=base+750u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&!change.movedMask&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+18> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?80:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6&&sequence==13?9:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(refresh&&(npcMask&(1u<<slot))){
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&
                row.writes==before[slot].writes+1&&row.value.x==before[slot].value.x&&
                row.value.y==before[slot].value.y&&row.value.z==before[slot].value.z&&
                row.value.flags==before[slot].value.flags);
            if(slot!=17)assert(row.value==before[slot].value);
            else assert(before[slot].value.healthCenti==1500&&row.value.healthCenti==900&&row.value.flags==0);
        }else assert(row==before[slot]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.ingested==78&&objects.writes==78&&
        objects.resolves==78&&objects.verifications==78&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartPendingProgressNpcPoll;return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartOverlappingAssemblies(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray npcFrame,jint remaining,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>5||localAt<=0||
        bool(npcFrame)!=(phase==4)||remaining!=(phase==4?338:-1))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,5> times{780,784,788,792,796};
    const int sequence=phase<3?13:14;
    const bool refresh=phase==4;
    const auto tick=uint32_t(32+count),npcTick=uint32_t(phase<4?31:32);
    const unsigned members=phase<4?3u:25u;
    const unsigned expectedWrites=171u+(self==2?0u:32u)+(phase<4?0u:25u);
    if(stream.restartPendingProgressNpcPoll!=4||stream.restartOverlappingAssembliesPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites-(refresh?25u:0u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==78&&objects.writes==78&&objects.resolves==78&&objects.verifications==78&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick-(refresh?1u:0u)&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;
    if(refresh){
        std::array<jint,3+6*25> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,3+6*25> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(uint32_t(words[1])!=npcTick||words[2]!=25||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,uint32_t(remaining),[now]{return now;}))return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    const uint64_t expiry=base+(phase<4?1116u:1128u);
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)==!refresh&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    const uint32_t npcMask=phase<4?((1u<<2)|(1u<<17)|(1u<<31)):0x80ffffffu;
    const uint64_t currentAt=base+750u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&!change.movedMask&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+6*25> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?80:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20&&sequence==14?11:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(refresh&&(npcMask&(1u<<slot))){
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&
                row.writes==before[slot].writes+1);
        }else assert(row==before[slot]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.ingested==78&&objects.writes==78&&
        objects.resolves==78&&objects.verifications==78&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartOverlappingAssembliesPoll;return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartTripleSourceOverlap(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray human,jintArray npcFrame,jint remaining,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>6||localAt<=0||
        bool(human)!=(phase==3)||bool(npcFrame)!=(phase==4)||remaining!=(phase==4?338:-1))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,6> times{800,804,808,812,816,820};
    const int sequence=phase<5?14:15;
    const bool refresh=phase==4,move=phase==3;
    const auto tick=uint32_t((phase<3?32:33)+count),npcTick=uint32_t(phase<4?32:33);
    constexpr unsigned members=25;
    const unsigned expectedWrites=196u+(self==2?0u:32u)+(phase<4?0u:25u);
    if(stream.restartOverlappingAssembliesPoll!=5||stream.restartTripleSourceOverlapPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites-(refresh?25u:0u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==78&&objects.writes==78&&objects.resolves==78&&objects.verifications==78&&generation==7&&
        !stream.objects.Pending()&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick-(refresh?1u:0u)&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick-(move?1u:0u)&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;const auto oldHumans=stream.players;
    if(move){
        const auto length=env->GetArrayLength(human);
        if(length!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,length,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<length;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(length)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=tick)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    if(refresh){
        std::array<jint,3+6*25> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,3+6*25> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(uint32_t(words[1])!=npcTick||words[2]!=25||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,uint32_t(remaining),[now]{return now;}))return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    const uint64_t expiry=base+(phase<4?1128u:1148u);
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.players.Tick()==tick&&stream.players.SameAcceptedFrame(oldHumans,now)==!move&&
        stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)==!refresh&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
            stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=0x80ffffffu;
    const uint64_t currentAt=base+(phase<3?750u:806u);
    const uint8_t changed=move&&self!=2?2u:0u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&change.movedMask==changed&&
        !change.current.bodies[self].id);
    std::array<jint,15+6*3+27*10+6*25> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?80:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved-(phase>=3&&id==2?30:0)&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4&&sequence==15?6:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(refresh&&(npcMask&(1u<<slot))){
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&
                row.writes==before[slot].writes+1&&row.value.x==before[slot].value.x&&
                row.value.y==before[slot].value.y&&row.value.z==before[slot].value.z&&row.value.flags==before[slot].value.flags);
            if(slot==17)assert(before[slot].value.healthCenti==800&&row.value.healthCenti==500);
            else assert(row.value==before[slot].value);
        }else assert(row==before[slot]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.locals==objectBefore&&objects.ingested==78&&objects.writes==78&&
        objects.resolves==78&&objects.verifications==78&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&!stream.objects.Pending()&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    assert(used==15u+6u*unsigned(count-1)+27u*10u+members*6u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartTripleSourceOverlapPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartPendingDualWorldEvents(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frames,jintArray npcFrame,jint remaining,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>7||localAt<=0||
        bool(frames)!=(phase==3)||bool(npcFrame)!=(phase==6)||remaining!=(phase==6?330:-1))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,7> times{824,828,832,836,840,844,848};
    const int sequence=phase<5?15:16;
    const bool refresh=phase==6;
    const auto tick=uint32_t(33+count),npcTick=uint32_t(phase<6?33:34);
    constexpr unsigned members=25;
    const unsigned expectedWrites=221u+(self==2?0u:32u)+(phase<6?0u:25u);
    const unsigned previous=phase<=3?78u:phase==4?82u:83u,rows=phase==3?4u:phase==4?1u:0u,applied=previous+rows;
    if(stream.restartTripleSourceOverlapPoll!=6||stream.restartPendingDualWorldEventsPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites-(refresh?25u:0u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==(phase<=3?78u:83u)&&objects.writes==previous&&objects.resolves==previous&&objects.verifications==previous&&generation==7&&
        stream.objects.Pending()==(phase==4?1u:0u)&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick-(refresh?1u:0u)&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;const auto oldHumans=stream.players;
    if(phase==3){
        std::array<jint,50> raw{};
        if(env->GetArrayLength(frames)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(frames,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<5;++i){
            std::array<int32_t,10> words{};
            for(unsigned k=0;k<words.size();++k)words[k]=int32_t(raw[10*i+k]);
            assert(stream.objects.CanAcceptPolledEvent());
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
            ++objects.ingested;
        }
    }
    if(refresh){
        std::array<jint,3+6*25> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,3+6*25> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(uint32_t(words[1])!=npcTick||words[2]!=25||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,uint32_t(remaining),[now]{return now;}))return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    const uint64_t expiry=base+(phase<6?1148u:1172u);
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.players.Tick()==tick&&stream.players.SameAcceptedFrame(oldHumans,now)&&
        stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)==!refresh&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase==3||phase==4){
        SparsePendingDualWorldObjectIO io(npc,objects,expectedWrites,previous,applied);
        const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
            stream.players,stream.npcs,stream.objects,now);
        assert(status==(phase==3?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
            !io.resolves&&!io.writes&&!io.verifications&&npc.locals==before);
    }else assert(stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
        stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    assert(stream.objects.Pending()==(phase==3?1u:0u)&&!stream.objects.Poisoned()&&
        objects.ingested==(phase<3?78u:83u)&&objects.writes==applied&&objects.resolves==applied&&objects.verifications==applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=0x80ffffffu;
    const uint64_t currentAt=base+806u;
    const uint8_t changed=0;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&change.movedMask==changed&&
        !change.current.bodies[self].id);
    std::array<jint,17+6*3+27*10+6*25+9*4> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence),jint(stream.objects.Pending()),jint(rows)};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?80:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved-(id==2?30:0)&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+(i==9&&sequence==16?8:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        const auto& row=npc.locals[slot];
        if(refresh&&(npcMask&(1u<<slot))){
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&
                row.writes==before[slot].writes+1&&row.value.healthCenti==before[slot].value.healthCenti&&
                row.value.y==before[slot].value.y&&row.value.z==before[slot].value.z&&row.value.flags==before[slot].value.flags);
            if(slot==17)assert(row.value.x==before[slot].value.x+20);
            else assert(row.value==before[slot].value);
        }else assert(row==before[slot]);
    }
    for(unsigned i=previous;i<applied;++i){
        const auto slot=i%8;
        const auto& row=objects.locals[slot];
        assert(row.key==objectBefore[slot].key&&row.actor==objectBefore[slot].actor&&
            row.generation==objectBefore[slot].generation&&row.kind==objectBefore[slot].kind&&
            row.writes==objectBefore[slot].writes+1&&row.writes==1+i/8&&row.state==1+(i/8)%2);
        const jint values[]={jint(26+i),jint(slot),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:values)result[used++]=word;
    }
    for(unsigned i=0;i<objects.locals.size();++i){
        bool changedObject=false;
        for(unsigned k=previous;k<applied;++k)changedObject|=(k%8==i);
        if(!changedObject)assert(objects.locals[i]==objectBefore[i]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==(phase<3?78u:83u)&&objects.writes==applied&&
        objects.resolves==applied&&objects.verifications==applied&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&stream.objects.Pending()==(phase==3?1u:0u)&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    assert(used==17u+6u*unsigned(count-1)+27u*10u+members*6u+rows*9u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartPendingDualWorldEventsPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartNpcMembershipEventSuffix(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frames,jintArray npcFrame,jint remaining,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||localAt<=0||
        bool(frames)!=(phase==1)||bool(npcFrame)!=(phase==2)||remaining!=(phase==2?350:-1))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,3> times{852,856,860};
    constexpr int sequence=16;
    const bool refresh=phase==2;
    const auto tick=uint32_t(33+count),npcTick=uint32_t(phase==1?34:35);
    const unsigned members=phase==1?25u:3u;
    const unsigned expectedWrites=246u+(self==2?0u:32u)+(phase==1?0u:3u);
    const unsigned previous=phase==1?83u:phase==2?87u:88u,rows=phase==1?4u:phase==2?1u:0u,applied=previous+rows;
    if(stream.restartPendingDualWorldEventsPoll!=7||stream.restartNpcMembershipEventSuffixPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites-(refresh?3u:0u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==(phase==1?83u:88u)&&objects.writes==previous&&objects.resolves==previous&&objects.verifications==previous&&generation==7&&
        stream.objects.Pending()==(phase==2?1u:0u)&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick-(refresh?1u:0u)&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;const auto oldHumans=stream.players;
    if(phase==1){
        std::array<jint,50> raw{};
        if(env->GetArrayLength(frames)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(frames,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<5;++i){
            std::array<int32_t,10> words{};
            for(unsigned k=0;k<words.size();++k)words[k]=int32_t(raw[10*i+k]);
            assert(stream.objects.CanAcceptPolledEvent());
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
            ++objects.ingested;
        }
    }
    if(refresh){
        std::array<jint,3+6*3> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,3+6*3> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(uint32_t(words[1])!=npcTick||words[2]!=3||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,uint32_t(remaining),[now]{return now;}))return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    const uint64_t expiry=base+(phase==1?1172u:1204u);
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.players.Tick()==tick&&stream.players.SameAcceptedFrame(oldHumans,now)&&
        stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)==!refresh&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase<=2){
        SparseNpcMembershipSuffixIO io(npc,objects,expectedWrites,previous,applied);
        const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
            stream.players,stream.npcs,stream.objects,now);
        assert(status==(phase==1?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
            io.resolves==(refresh?3u:0u)&&io.writes==io.resolves&&io.verifications==io.writes);
    }else assert(stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
        stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    assert(stream.objects.Pending()==(phase==1?1u:0u)&&!stream.objects.Poisoned()&&
        objects.ingested==88&&objects.writes==applied&&objects.resolves==applied&&objects.verifications==applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    const uint32_t npcMask=phase==1?0x80ffffffu:((1u<<2)|(1u<<17)|(1u<<30));
    const uint64_t currentAt=base+806u;
    const uint8_t changed=0;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&change.movedMask==changed&&
        !change.current.bodies[self].id);
    std::array<jint,18+6*3+27*10+6*25+9*4> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence),jint(stream.objects.Pending()),jint(rows),refresh?29:32};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?80:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved-(id==2?30:0)&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+(i==9&&sequence==16?8:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    unsigned unchanged=0;
    for(uint8_t slot=0;slot<32;++slot){
        OriginalNpcValue accepted{};
        const bool present=stream.npcs.Read(slot,now,accepted);
        assert(present==bool(npcMask&(1u<<slot)));
        const auto& row=npc.locals[slot];
        if(refresh&&present){
            assert(row.actor==before[slot].actor&&row.generation==before[slot].generation&&
                row.writes==before[slot].writes+1&&row.value==accepted);
        }else{assert(row==before[slot]);++unchanged;}
    }
    assert(unchanged==(refresh?29u:32u));
    for(unsigned i=previous;i<applied;++i){
        const auto slot=i%8;
        const auto& row=objects.locals[slot];
        assert(row.key==objectBefore[slot].key&&row.actor==objectBefore[slot].actor&&
            row.generation==objectBefore[slot].generation&&row.kind==objectBefore[slot].kind&&
            row.writes==objectBefore[slot].writes+1&&row.writes==1+i/8&&row.state==1+(i/8)%2);
        const jint values[]={jint(26+i),jint(slot),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:values)result[used++]=word;
    }
    for(unsigned i=0;i<objects.locals.size();++i){
        bool changedObject=false;
        for(unsigned k=previous;k<applied;++k)changedObject|=(k%8==i);
        if(!changedObject)assert(objects.locals[i]==objectBefore[i]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==88&&objects.writes==applied&&
        objects.resolves==applied&&objects.verifications==applied&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&stream.objects.Pending()==(phase==1?1u:0u)&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    assert(used==18u+6u*unsigned(count-1)+27u*10u+members*6u+rows*9u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartNpcMembershipEventSuffixPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartHostTurnEventSuffix(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frames,jintArray human,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>3||localAt<=0||
        bool(frames)!=(phase==1)||bool(human)!=(phase==2))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,3> times{864,868,872};
    constexpr int sequence=16;
    const bool turn=phase==2;
    const auto tick=uint32_t((phase==1?33:34)+count),npcTick=uint32_t(35);
    constexpr unsigned members=3;
    const unsigned expectedWrites=249u+(self==2?0u:32u);
    const unsigned previous=phase==1?88u:phase==2?92u:93u,rows=phase==1?4u:phase==2?1u:0u,applied=previous+rows;
    if(stream.restartNpcMembershipEventSuffixPoll!=3||stream.restartHostTurnEventSuffixPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==(phase==1?88u:93u)&&objects.writes==previous&&objects.resolves==previous&&objects.verifications==previous&&generation==7&&
        stream.objects.Pending()==(phase==2?1u:0u)&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick-(turn?1u:0u)&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;const auto oldHumans=stream.players;
    if(phase==1){
        std::array<jint,50> raw{};
        if(env->GetArrayLength(frames)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(frames,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<5;++i){
            std::array<int32_t,10> words{};
            for(unsigned k=0;k<words.size();++k)words[k]=int32_t(raw[10*i+k]);
            assert(stream.objects.CanAcceptPolledEvent());
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
            ++objects.ingested;
        }
    }
    if(turn){
        const auto length=env->GetArrayLength(human);
        if(length!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,length,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<length;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(length)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=tick)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const uint64_t expiry=base+1204u;
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.players.Tick()==tick&&stream.players.SameAcceptedFrame(oldHumans,now)==!turn&&
        stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase<=2){
        SparseHostTurnSuffixIO io(npc,objects,expectedWrites,previous,applied);
        const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
            stream.players,stream.npcs,stream.objects,now);
        assert(status==(phase==1?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
            !io.resolves&&!io.writes&&!io.verifications&&npc.locals==before);
    }else assert(stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
        stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    assert(stream.objects.Pending()==(phase==1?1u:0u)&&!stream.objects.Poisoned()&&
        objects.ingested==93&&objects.writes==applied&&objects.resolves==applied&&objects.verifications==applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<30);
    const uint64_t currentAt=base+(phase==1?806u:866u);
    const uint8_t changed=turn?1u:0u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&change.movedMask==changed&&
        !change.current.bodies[self].id);
    std::array<jint,18+6*3+27*10+6*3+9*4> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence),jint(stream.objects.Pending()),jint(rows),32};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?80:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved-(id==2?30:0)&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved+(phase>=2&&id==1?90:0)&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+(i==9&&sequence==16?8:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        OriginalNpcValue accepted{};
        const bool present=stream.npcs.Read(slot,now,accepted);
        assert(present==bool(npcMask&(1u<<slot))&&npc.locals[slot]==before[slot]);
        if(present)assert(npc.locals[slot].value==accepted);
    }
    for(unsigned i=previous;i<applied;++i){
        const auto slot=i%8;
        const auto& row=objects.locals[slot];
        assert(row.key==objectBefore[slot].key&&row.actor==objectBefore[slot].actor&&
            row.generation==objectBefore[slot].generation&&row.kind==objectBefore[slot].kind&&
            row.writes==objectBefore[slot].writes+1&&row.writes==1+i/8&&row.state==1+(i/8)%2);
        const jint values[]={jint(26+i),jint(slot),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:values)result[used++]=word;
    }
    for(unsigned i=0;i<objects.locals.size();++i){
        bool changedObject=false;
        for(unsigned k=previous;k<applied;++k)changedObject|=(k%8==i);
        if(!changedObject)assert(objects.locals[i]==objectBefore[i]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==93&&objects.writes==applied&&
        objects.resolves==applied&&objects.verifications==applied&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&stream.objects.Pending()==(phase==1?1u:0u)&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    assert(used==18u+6u*unsigned(count-1)+27u*10u+members*6u+rows*9u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartHostTurnEventSuffixPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartSimultaneousGuestMotionEventBacklog(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frames,jintArray human,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>4||localAt<=0||
        bool(frames)!=(phase==1)||bool(human)!=(phase==2))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,4> times{912,916,920,924};
    constexpr int sequence=17;
    const bool motion=phase==2;
    const auto tick=uint32_t((phase==1?34:35)+count),npcTick=uint32_t(36);
    constexpr unsigned members=32;
    const unsigned expectedWrites=281u+(self==2?0u:32u);
    const unsigned previous=phase==1?111u:phase==2?115u:phase==3?119u:120u,rows=phase<=2?4u:phase==3?1u:0u,applied=previous+rows;
    const unsigned pendingBefore=phase==1?0u:120u-previous,pendingAfter=120u-applied;
    if(stream.restartFullNpcCompletionEventBacklogPoll!=4||stream.restartSimultaneousGuestMotionEventBacklogPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==(phase==1?111u:120u)&&objects.writes==previous&&objects.resolves==previous&&objects.verifications==previous&&generation==7&&
        stream.objects.Pending()==pendingBefore&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick-(motion?1u:0u)&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;const auto oldHumans=stream.players;
    if(phase==1){
        std::array<jint,90> raw{};
        if(env->GetArrayLength(frames)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(frames,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<9;++i){
            std::array<int32_t,10> words{};
            for(unsigned k=0;k<words.size();++k)words[k]=int32_t(raw[10*i+k]);
            assert(stream.objects.CanAcceptPolledEvent());
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
            ++objects.ingested;
        }
    }
    if(motion){
        const auto length=env->GetArrayLength(human);
        if(length!=4+6*count||env->ExceptionCheck())return nullptr;
        std::array<jint,28> raw{};env->GetIntArrayRegion(human,0,length,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,28> words{};
        for(jsize i=0;i<length;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        const auto pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,key,true,
            stream.players,std::span<const int32_t>(words.data(),std::size_t(length)),now-2,80,[now]{return now;});
        if(!pose||pose->tick!=tick)return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
        PuppetPoseBatch accepted{};
        assert(stream.gate.AcceptContinuing(stream.pool,stream.generations,*pose,now,accepted));
    }
    const uint64_t expiry=base+1240u;
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.players.Tick()==tick&&stream.players.SameAcceptedFrame(oldHumans,now)==!motion&&
        stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase<=3){
        SparseSimultaneousGuestMotionBacklogIO io(npc,objects,expectedWrites,previous,applied);
        const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
            stream.players,stream.npcs,stream.objects,now);
        assert(status==(phase<=2?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
            !io.resolves&&!io.writes&&!io.verifications&&npc.locals==before);
    }else assert(stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
        stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    assert(stream.objects.Pending()==pendingAfter&&!stream.objects.Poisoned()&&
        objects.ingested==120&&objects.writes==applied&&objects.resolves==applied&&objects.verifications==applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=UINT32_MAX;
    const uint64_t currentAt=base+(phase==1?866u:914u);
    const uint8_t changed=motion?uint8_t(others&6u):0u;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&change.movedMask==changed&&
        !change.current.bodies[self].id);
    std::array<jint,18+6*3+27*10+6*32+9*4> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence),jint(stream.objects.Pending()),jint(rows),32};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?80:0)+40*id*moved+(phase>=2?(id==2?120:id==3?-140:0):0)&&
            current.yCm==-2220-80*id-12*id*moved-(id==2?30:0)+(phase>=2?(id==2?-65:id==3?95:0):0)&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved+(id==1?90:0)&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+(i==9?8:0)+(i==22?12:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        OriginalNpcValue accepted{};
        const bool present=stream.npcs.Read(slot,now,accepted);
        assert(present==bool(npcMask&(1u<<slot))&&npc.locals[slot]==before[slot]);
        if(present)assert(npc.locals[slot].value==accepted);
    }
    for(unsigned i=previous;i<applied;++i){
        const auto slot=i%8;
        const auto& row=objects.locals[slot];
        assert(row.key==objectBefore[slot].key&&row.actor==objectBefore[slot].actor&&
            row.generation==objectBefore[slot].generation&&row.kind==objectBefore[slot].kind&&
            row.writes==objectBefore[slot].writes+1&&row.writes==1+i/8&&row.state==1+(i/8)%2);
        const jint values[]={jint(26+i),jint(slot),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:values)result[used++]=word;
    }
    for(unsigned i=0;i<objects.locals.size();++i){
        bool changedObject=false;
        for(unsigned k=previous;k<applied;++k)changedObject|=(k%8==i);
        if(!changedObject)assert(objects.locals[i]==objectBefore[i]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==120&&objects.writes==applied&&
        objects.resolves==applied&&objects.verifications==applied&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&stream.objects.Pending()==pendingAfter&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    assert(used==18u+6u*unsigned(count-1)+27u*10u+members*6u+rows*9u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartSimultaneousGuestMotionEventBacklogPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartObjectiveCompletionEventBacklog(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frames,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>4||localAt<=0||
        bool(frames)!=(phase==1))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,4> times{876,880,884,888};
    const int sequence=phase==1?16:17;
    const auto tick=uint32_t(34+count),npcTick=uint32_t(35);
    constexpr unsigned members=3;
    const unsigned expectedWrites=249u+(self==2?0u:32u);
    const unsigned previous=phase==1?93u:phase==2?97u:phase==3?101u:102u,rows=phase<=2?4u:phase==3?1u:0u,applied=previous+rows;
    const unsigned pendingBefore=phase==1?0u:102u-previous,pendingAfter=102u-applied;
    if(stream.restartHostTurnEventSuffixPoll!=3||stream.restartObjectiveCompletionEventBacklogPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==(phase==1?93u:102u)&&objects.writes==previous&&objects.resolves==previous&&objects.verifications==previous&&generation==7&&
        stream.objects.Pending()==pendingBefore&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;const auto oldHumans=stream.players;
    if(phase==1){
        std::array<jint,90> raw{};
        if(env->GetArrayLength(frames)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(frames,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<9;++i){
            std::array<int32_t,10> words{};
            for(unsigned k=0;k<words.size();++k)words[k]=int32_t(raw[10*i+k]);
            assert(stream.objects.CanAcceptPolledEvent());
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
            ++objects.ingested;
        }
    }
    const uint64_t expiry=base+1204u;
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.players.Tick()==tick&&stream.players.SameAcceptedFrame(oldHumans,now)&&
        stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase<=3){
        SparseObjectiveCompletionBacklogIO io(npc,objects,expectedWrites,previous,applied);
        const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
            stream.players,stream.npcs,stream.objects,now);
        assert(status==(phase<=2?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
            !io.resolves&&!io.writes&&!io.verifications&&npc.locals==before);
    }else assert(stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
        stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    assert(stream.objects.Pending()==pendingAfter&&!stream.objects.Poisoned()&&
        objects.ingested==102&&objects.writes==applied&&objects.resolves==applied&&objects.verifications==applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    constexpr uint32_t npcMask=(1u<<2)|(1u<<17)|(1u<<30);
    const uint64_t currentAt=base+866u;
    constexpr uint8_t changed=0;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&change.movedMask==changed&&
        !change.current.bodies[self].id);
    std::array<jint,18+6*3+27*10+6*3+9*4> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence),jint(stream.objects.Pending()),jint(rows),32};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?80:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved-(id==2?30:0)&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved+(id==1?90:0)&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+(i==9?8:0)+(i==22&&sequence==17?12:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    for(uint8_t slot=0;slot<32;++slot){
        OriginalNpcValue accepted{};
        const bool present=stream.npcs.Read(slot,now,accepted);
        assert(present==bool(npcMask&(1u<<slot))&&npc.locals[slot]==before[slot]);
        if(present)assert(npc.locals[slot].value==accepted);
    }
    for(unsigned i=previous;i<applied;++i){
        const auto slot=i%8;
        const auto& row=objects.locals[slot];
        assert(row.key==objectBefore[slot].key&&row.actor==objectBefore[slot].actor&&
            row.generation==objectBefore[slot].generation&&row.kind==objectBefore[slot].kind&&
            row.writes==objectBefore[slot].writes+1&&row.writes==1+i/8&&row.state==1+(i/8)%2);
        const jint values[]={jint(26+i),jint(slot),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:values)result[used++]=word;
    }
    for(unsigned i=0;i<objects.locals.size();++i){
        bool changedObject=false;
        for(unsigned k=previous;k<applied;++k)changedObject|=(k%8==i);
        if(!changedObject)assert(objects.locals[i]==objectBefore[i]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==102&&objects.writes==applied&&
        objects.resolves==applied&&objects.verifications==applied&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&stream.objects.Pending()==pendingAfter&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    assert(used==18u+6u*unsigned(count-1)+27u*10u+members*6u+rows*9u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartObjectiveCompletionEventBacklogPoll;return out;
}


extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartFullNpcCompletionEventBacklog(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jintArray frames,jintArray npcFrame,jint remaining,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||phase<1||phase>4||localAt<=0||
        bool(frames)!=(phase==1)||bool(npcFrame)!=(phase==2)||remaining!=(phase==2?342:-1))return nullptr;
    auto& host=sparse[std::size_t(count)];auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t base=900000u+10000u*count+1000u*self+410u;
    const uint64_t now=uint64_t(localAt),scene=uint64_t(6800+10*count+self);
    constexpr std::array<uint64_t,4> times{892,900,904,908};
    constexpr int sequence=17;
    const bool refresh=phase==2;
    const auto tick=uint32_t(34+count),npcTick=uint32_t(phase==1?35:36);
    const unsigned members=phase==1?3u:32u;
    const unsigned expectedWrites=249u+(self==2?0u:32u)+(phase==1?0u:32u);
    const unsigned previous=phase==1?102u:phase==2?106u:phase==3?110u:111u,rows=phase<=2?4u:phase==3?1u:0u,applied=previous+rows;
    const unsigned pendingBefore=phase==1?0u:111u-previous,pendingAfter=111u-applied;
    if(stream.restartObjectiveCompletionEventBacklogPoll!=4||stream.restartFullNpcCompletionEventBacklogPoll+1u!=unsigned(phase)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
        now!=base+times[phase-1])return nullptr;
    auto& npc=stream.restartNpcIO;auto& objects=stream.restartObjectRing;auto& part=stream.partIO;
    const auto before=npc.locals;const auto objectBefore=objects.locals;const auto retired=stream.restartRetiredNpc;
    const auto generations=stream.generations;const auto generation=part.publication.Generation();
    const auto partWrites=part.writes,partLeased=part.leasedWrites;
    const auto observations=part.observations,confirmations=part.confirmations;
    std::array<OriginalUnitPropPartSample,5> beforeParts{},afterParts{};
    const auto readParts=[&](auto& rows){
        for(uint8_t i=0;i<4;++i)assert(part.SampleOriginalPart(part.authored,i,rows[i])&&
            !rows[i].healthBits&&rows[i].definition==UINT32_MAX);
        assert(part.SampleOriginalPart(part.neighbor,0,rows[4]));
    };
    readParts(beforeParts);
    assert(npc.writes==expectedWrites-(refresh?32u:0u)&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==(phase==1?102u:111u)&&objects.writes==previous&&objects.resolves==previous&&objects.verifications==previous&&generation==7&&
        stream.objects.Pending()==pendingBefore&&!stream.objects.Poisoned()&&stream.npcs.Tick()==npcTick-(refresh?1u:0u)&&
        stream.npcs.Fresh(now)&&stream.players.Tick()==tick&&stream.players.Fresh(now));
    const auto oldNpcs=stream.npcs;const auto oldHumans=stream.players;
    if(phase==1){
        std::array<jint,90> raw{};
        if(env->GetArrayLength(frames)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(frames,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        for(unsigned i=0;i<9;++i){
            std::array<int32_t,10> words{};
            for(unsigned k=0;k<words.size();++k)words[k]=int32_t(raw[10*i+k]);
            assert(stream.objects.CanAcceptPolledEvent());
            if(!stream.objects.Ingest(words.data(),words.size(),key))return nullptr;
            ++objects.ingested;
        }
    }
    if(refresh){
        std::array<jint,3+6*32> raw{};
        if(env->GetArrayLength(npcFrame)!=jsize(raw.size())||env->ExceptionCheck())return nullptr;
        env->GetIntArrayRegion(npcFrame,0,jsize(raw.size()),raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,3+6*32> words{};
        for(std::size_t i=0;i<words.size();++i)words[i]=int32_t(raw[i]);
        if(uint32_t(words[1])!=npcTick||words[2]!=32||
            !stream.npcs.IngestScoped(key,words.data(),words.size(),now-2,uint32_t(remaining),[now]{return now;}))return nullptr;
        assert(stream.barrier.Observe(key,scene,stream.players,stream.npcs,now));
    }
    const uint64_t expiry=base+(phase==1?1204u:1240u);
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    const auto humans=stream.players;const auto npcs=stream.npcs;
    assert(stream.players.Tick()==tick&&stream.players.SameAcceptedFrame(oldHumans,now)&&
        stream.npcs.Tick()==npcTick&&stream.npcs.SameAcceptedFrame(oldNpcs,now)==!refresh&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now));
    if(phase<=3){
        SparseFullNpcCompletionBacklogIO io(npc,objects,expectedWrites,previous,applied);
        const auto status=stream.restartNpcApplication.Tick(io,stream.barrier,key,scene,
            stream.players,stream.npcs,stream.objects,now);
        assert(status==(phase<=2?OriginalCanonicalApplyStatus::Waiting:OriginalCanonicalApplyStatus::Applied)&&
            io.resolves==(refresh?32u:0u)&&io.writes==io.resolves&&io.verifications==io.writes);
    }else assert(stream.restartNpcApplication.Tick(npc,stream.barrier,key,scene,stream.players,stream.npcs,
        stream.objects,now)==OriginalCanonicalApplyStatus::Applied);
    assert(stream.objects.Pending()==pendingAfter&&!stream.objects.Poisoned()&&
        objects.ingested==111&&objects.writes==applied&&objects.resolves==applied&&objects.verifications==applied);
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&checked.values.size()==27);


    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,&selected,
        scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,
        stream.generations,true,true,clock,split)&&split.battle&&split.progress&&split.bodies);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,unified)&&
        unified.scene.visible&&unified.bodies);
    const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
    const uint32_t npcMask=phase==1?((1u<<2)|(1u<<17)|(1u<<30)):UINT32_MAX;
    const uint64_t currentAt=base+866u;
    constexpr uint8_t changed=0;
    assert(unified.scene.scope==scope&&unified.scene.humanTick==tick&&unified.scene.npcTick==npcTick&&
        unified.scene.allyMask==others&&unified.scene.npcMask==npcMask&&unified.scene.objectives==checked.values&&
        split.progress->objectives.values==checked.values&&split.battle->npcCount==members&&split.battle->allyCount==count-1&&
        unified.bodies->sourceTick==tick&&unified.bodies->receiptMs==currentAt&&unified.bodies->count==count-1&&
        split.bodies->receiptMs==currentAt);
    bo_story::BodyDisplayChange change{};
    assert(stream.restartIndividualDisplay.Poll(ticket,uint8_t(self),3,unified.bodies,change)&&
        change.current.sourceTick==tick&&change.current.receiptMs==currentAt&&change.current.visibleMask==others&&
        !change.replaceAll&&!change.addedMask&&!change.retiredMask&&change.movedMask==changed&&
        !change.current.bodies[self].id);
    std::array<jint,18+6*3+27*10+6*32+9*4> result{};std::size_t used=0;
    const jint fields[]={jint(tick),jint(npcTick),others,27,jint(npc.writes),jint(objects.writes),jint(generation),
        change.replaceAll?1:0,change.addedMask,change.retiredMask,change.movedMask,count-1,jint(change.current.receiptMs),
        jint(members),jint(sequence),jint(stream.objects.Pending()),jint(rows),refresh?0:32};
    for(jint word:fields)result[used++]=word;
    for(uint8_t id=1;id<=count;++id){
        if(id==self)continue;
        const auto& current=change.current.bodies[id];constexpr int moved=1;
        assert(current.id==id&&bo_story::SameBodyDisplayAssignment(current,stream.restartBeforeGap.bodies[id])&&
            current.xCm==2130+70*id+(id==1?80:0)+40*id*moved&&current.yCm==-2220-80*id-12*id*moved-(id==2?30:0)&&
            current.zCm==710+13*id+3*id*moved&&current.yawCentiDeg==540*id+100+20*id*moved+(id==1?90:0)&&current.flags==(id+1+moved)%4);
        const auto& ally=unified.scene.allies[id];
        assert(ally.id==id&&ally.x==current.xCm&&ally.y==current.yCm&&ally.z==current.zCm&&
            ally.yaw==current.yawCentiDeg&&ally.flags==current.flags);
        const jint values[]={id,current.xCm,current.yCm,current.zCm,current.yawCentiDeg,current.flags};
        for(jint word:values)result[used++]=word;
    }
    for(std::size_t i=0;i<unified.scene.objectives.size();++i){
        const auto& row=unified.scene.objectives[i];
        const auto counter=2000+2*i+(i%3==0?7:i%3==1?11:13)+(i%3==0?17:i%3==1?19:23)+
            (i==0?7:0)+(i==26?13:0)+(i==13?5:0)+(i==6?9:0)+(i==20?11:0)+(i==4?6:0)+(i==9?8:0)+(i==22?12:0);
        assert(row.descriptorId==ids[i]&&row.counter==counter&&row.state==3u);
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    for(uint8_t i=0;i<split.battle->npcCount;++i){
        const auto& row=split.battle->npcs[i];
        const OriginalNpcValue expected{row.slot,row.flags,row.x,row.y,row.z,row.healthCenti};
        assert(unified.scene.npcs[row.slot]==row&&npc.locals[row.slot].value==expected);
        for(jint word:std::array<jint,6>{row.slot,row.x,row.y,row.z,row.healthCenti,row.flags})result[used++]=word;
    }
    unsigned unchanged=0;
    for(uint8_t slot=0;slot<32;++slot){
        OriginalNpcValue accepted{};
        const bool present=stream.npcs.Read(slot,now,accepted);
        assert(present==bool(npcMask&(1u<<slot)));
        const auto& row=npc.locals[slot];
        if(refresh){
            assert(present&&row.actor==before[slot].actor&&row.generation==before[slot].generation&&
                row.writes==before[slot].writes+1&&row.value==accepted);
        }else{
            assert(row==before[slot]);++unchanged;
            if(present)assert(row.value==accepted);
        }
    }
    assert(unchanged==(refresh?0u:32u));
    for(unsigned i=previous;i<applied;++i){
        const auto slot=i%8;
        const auto& row=objects.locals[slot];
        assert(row.key==objectBefore[slot].key&&row.actor==objectBefore[slot].actor&&
            row.generation==objectBefore[slot].generation&&row.kind==objectBefore[slot].kind&&
            row.writes==objectBefore[slot].writes+1&&row.writes==1+i/8&&row.state==1+(i/8)%2);
        const jint values[]={jint(26+i),jint(slot),jint(row.key>>32),jint(uint32_t(row.key)),row.kind,row.state,
            jint(row.actor),jint(row.generation),jint(row.writes)};
        for(jint word:values)result[used++]=word;
    }
    for(unsigned i=0;i<objects.locals.size();++i){
        bool changedObject=false;
        for(unsigned k=previous;k<applied;++k)changedObject|=(k%8==i);
        if(!changedObject)assert(objects.locals[i]==objectBefore[i]);
    }
    readParts(afterParts);
    assert(beforeParts==afterParts&&part.publication.Generation()==generation&&part.writes==partWrites&&
        part.leasedWrites==partLeased&&part.observations==observations&&part.confirmations==confirmations&&
        npc.writes==expectedWrites&&npc.verifications==npc.writes&&!npc.objectCalls&&
        objects.ingested==111&&objects.writes==applied&&
        objects.resolves==applied&&objects.verifications==applied&&
        stream.restartRetiredNpc==retired&&stream.generations==generations&&stream.objects.Pending()==pendingAfter&&
        !stream.objects.Poisoned()&&stream.players.SameAcceptedFrame(humans,now)&&stream.npcs.SameAcceptedFrame(npcs,now));
    assert(stream.npcs.Fresh(expiry)&&!stream.npcs.Fresh(expiry+1u));
    assert(used==18u+6u*unsigned(count-1)+27u*10u+members*6u+rows*9u&&used<=result.size());
    auto out=env->NewIntArray(jsize(used));if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());if(env->ExceptionCheck())return nullptr;
    ++stream.restartFullNpcCompletionEventBacklogPoll;return out;
}







 // Complete, independently observed objective selection can advance
 // during a receipt gap. It cannot authorize stale battle presentation.
 // Check the same absolute presentation consumer after each existing
 // recovery step, without ingesting or renewing either canonical source.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartGapProgress(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jbyteArray objectiveFrame,jlong localAt){
    if(!env||!objectiveFrame||count<2||count>4||self<2||self>count||
        phase<1||phase>6||localAt<=0)return nullptr;
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+self];
    const auto ticket=restartTicket(count);const auto key=restartKey(count,self);
    const auto scope=restartObjectiveScope(count);const auto ids=restartObjectiveIds();
    const uint64_t scene=uint64_t(6800+10*count+self),now=uint64_t(localAt);
    if(!host.restartObjectiveUpdateCaptured||
        (phase>=2&&!host.restartGapObjectiveCaptured)||
        stream.restartRecoveryPoll!=unsigned(phase==6?5:phase)||
        stream.restartGapProgressPoll+1u!=unsigned(phase)||
        stream.restartResumedWorld!=(phase==6)||
        !host.mission.MatchesCommitted(ticket)||!stream.mission.MatchesCommitted(ticket,uint8_t(self)))
        return nullptr;
    constexpr std::size_t header=36;
    std::array<jbyte,header+27*16> bytes{};
    if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
    env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
    if(env->ExceptionCheck())return nullptr;
    std::size_t pos=0;
    const auto match=[&](uint64_t value,unsigned width){
        for(unsigned i=width;i>0;--i)
            if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
        return true;
    };
    for(auto value:scope.session)if(!match(value,1))return nullptr;
    if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
        !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
        !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
    assert(pos==header);
    OriginalObjectiveStorySnapshot selected{};selected.scope=scope;
    for(std::size_t i=header;i<bytes.size();++i)selected.records.push_back(uint8_t(bytes[i]));
    // Independently prove this is a complete and applicable objective
    // layout, even when the separate battle source is ineligible.
    PreparedOriginalObjectiveStory checked{};
    assert(PrepareOriginalObjectiveStorySnapshot(selected,scope,ids,checked)&&
        checked.values.size()==ids.size());
    const bool visible=phase>=4;
    const auto players=stream.players;const auto npcs=stream.npcs;
    const auto humanTick=players.Tick(),npcTick=npcs.Tick();
    const bool humanFresh=players.Fresh(now),npcFresh=npcs.Fresh(now);
    assert(humanTick==uint32_t(phase==1?5:phase==5?8:phase==6?9:phase+4)&&
        npcTick==(phase==1?1u:2u)&&humanFresh==(phase!=1)&&npcFresh==(phase!=1)&&
        stream.barrier.MatchesForApplication(key,scene,players,npcs,now)==visible);
    auto& io=stream.partIO;
    std::array<OriginalUnitPropPartSample,4> before{},after{};
    const auto readParts=[&](auto& out){
        assert(io.SampleOriginalPart(io.authored,0,out[0])&&
            io.SampleOriginalPart(io.authored,1,out[1])&&
            io.SampleOriginalPart(io.authored,2,out[2])&&
            io.SampleOriginalPart(io.neighbor,0,out[3]));
    };
    readParts(before);
    assert(!before[0].healthBits&&before[0].definition==UINT32_MAX&&
        !before[2].healthBits&&before[2].definition==UINT32_MAX&&
        before[1].healthBits==(visible?0u:0x40800000u)&&
        before[1].definition==(visible?UINT32_MAX:33u)&&
        before[3].healthBits==0x40400000u&&before[3].definition==77);
    const auto writes=io.writes,leased=io.leasedWrites,observations=io.observations,
        confirmations=io.confirmations;
    const auto generation=io.publication.Generation(),pending=stream.objects.Pending();
    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,
        &selected,scope,ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,
        stream.pool,stream.generations,true,true,clock,split)&&
        bool(split.battle)==visible&&bool(split.progress)==visible&&bool(split.bodies)==visible);
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,&selected,scope,ids,key,scene,
        stream.barrier,stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
        true,true,clock,unified)&&unified.scene.visible==visible&&bool(unified.bodies)==visible);
    if(!visible){
        assert(unified.scene.objectives.empty()&&!unified.scene.allyMask&&!unified.scene.npcMask&&
            !unified.scene.humanTick&&!unified.scene.npcTick);
    }else{
        const auto others=uint8_t(ticket.participants&~(1u<<(self-1)));
        assert(split.progress->objectives.values==checked.values&&unified.scene.objectives==checked.values&&
            unified.scene.humanTick==humanTick&&unified.scene.npcTick==npcTick&&
            unified.scene.scope==scope&&unified.scene.allyMask==others&&
            unified.scene.npcMask==((1u<<5)|(1u<<22))&&
            split.progress->humanTick==humanTick&&split.progress->npcTick==npcTick&&
            unified.bodies->sourceTick==humanTick&&unified.bodies->count==count-1&&
            unified.bodies->receiptMs==split.bodies->receiptMs&&split.battle->npcCount==2);
        for(uint8_t i=0;i<split.battle->allyCount;++i){
            const auto& row=split.battle->allies[i];
            assert(unified.scene.allies[row.id]==row);
        }
        for(uint8_t i=0;i<split.battle->npcCount;++i){
            const auto& row=split.battle->npcs[i];
            assert(unified.scene.npcs[row.slot]==row);
        }
    }
    readParts(after);
    assert(after==before&&io.writes==writes&&io.leasedWrites==leased&&
        io.observations==observations&&io.confirmations==confirmations&&
        io.publication.Generation()==generation&&generation==7&&stream.objects.Pending()==pending&&
        pending==(visible?0u:1u)&&!stream.objects.Poisoned()&&
        stream.players.Tick()==humanTick&&stream.npcs.Tick()==npcTick&&
        stream.players.Fresh(now)==humanFresh&&stream.npcs.Fresh(now)==npcFresh);
    if(humanFresh)assert(stream.players.SameAcceptedFrame(players,now));
    if(npcFresh)assert(stream.npcs.SameAcceptedFrame(npcs,now));
    std::array<jint,14+27*10> result{};
    std::size_t used=0;
    const jint fields[]={split.battle?1:0,split.progress?1:0,split.bodies?1:0,
        unified.scene.visible?1:0,unified.bodies?1:0,jint(unified.scene.objectives.size()),
        jint(humanTick),jint(npcTick),jint(unified.scene.humanTick),jint(unified.scene.npcTick),
        unified.scene.allyMask,jint(unified.scene.npcMask),jint(pending),jint(generation)};
    for(jint word:fields)result[used++]=word;
    for(const auto& row:unified.scene.objectives){
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    assert(used<=result.size());
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++stream.restartGapProgressPoll;
    return out;
}

// The same tick-5 pair qualifies all four polls. A pending second objective
// assembly retains the previous complete selection during ordinary part
// consumption; neither stream is evidence that one caused the other.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollRestartProgress(
    JNIEnv* env,jclass,jint count,jint self,jint phase,jbyteArray objectiveFrame,jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||phase<1||phase>4||
       localAt<=0||bool(objectiveFrame)!=(phase>=2))return nullptr;
    const auto ticket=restartTicket(count);
    const auto scope=restartObjectiveScope(count);
    const auto ids=restartObjectiveIds();
    const auto key=restartKey(count,self);
    const uint64_t scene=uint64_t(6800+10*count+self),now=uint64_t(localAt);
    auto& host=sparse[std::size_t(count)];
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    if(host.restartInputPoll!=5||!host.restartObjectiveCaptured||stream.restartWorldPoll!=5||
       stream.restartProgressPoll+1u!=uint32_t(phase)||!host.mission.MatchesCommitted(ticket)||
       !stream.mission.MatchesCommitted(ticket,uint8_t(self)))return nullptr;
    assert(stream.successorObjective&&stream.successorObjective->scope==successorScope(count)&&
        stream.objective.scope.stage==1&&stream.objectiveSerial==3&&
        stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now)&&
        stream.players.Tick()==5&&stream.npcs.Tick()==1);
    // Later polls interleave with the separately verified part stream.
    // No new publication or canonical source confirmation is supplied.
    auto& io=stream.partIO;
    std::array<OriginalUnitPropPartSample,4> partBefore{};
    const auto checkParts=[&](std::array<OriginalUnitPropPartSample,4>& values){
        assert(io.SampleOriginalPart(io.authored,2,values[0])&&
            io.SampleOriginalPart(io.authored,0,values[1])&&
            io.SampleOriginalPart(io.authored,1,values[2])&&
            io.SampleOriginalPart(io.neighbor,0,values[3]));
        assert(!values[0].healthBits&&values[0].definition==UINT32_MAX&&
            values[1].healthBits==(phase==3?0x40A00000u:0u)&&
            values[1].definition==(phase==3?21u:UINT32_MAX)&&
            values[2].healthBits==0x40800000u&&values[2].definition==33&&
            values[3].healthBits==0x40400000u&&values[3].definition==77&&
            io.publication.Generation()==7&&io.publications==1&&
            !stream.objects.Pending()&&!stream.objects.Poisoned());
    };
    unsigned writes=0,observations=0,confirmations=0,leased=0;
    if(phase>=3){
        assert(host.restartObjectiveUpdateCaptured&&stream.restartPartPoll==3&&
            stream.restartSecondPartPoll==(phase==3?0u:2u));
        checkParts(partBefore);
        writes=io.writes;observations=io.observations;confirmations=io.confirmations;leased=io.leasedWrites;
    }
    // Retained prior mission records are never selected into the new
    // mission. Only a complete Java assembly enters the presentation.
    std::optional<OriginalObjectiveStorySnapshot> selected;
    if(objectiveFrame){
        constexpr std::size_t header=36;
        std::array<jbyte,header+27*16> bytes{};
        if(env->GetArrayLength(objectiveFrame)!=jsize(bytes.size())||env->ExceptionCheck())return nullptr;
        env->GetByteArrayRegion(objectiveFrame,0,jsize(bytes.size()),bytes.data());
        if(env->ExceptionCheck())return nullptr;
        std::size_t pos=0;
        const auto match=[&](uint64_t value,unsigned width){
            for(unsigned i=width;i>0;--i)
                if(uint8_t(bytes[pos++])!=uint8_t(value>>(8u*(i-1))))return false;
            return true;
        };
        for(auto value:scope.session)if(!match(value,1))return nullptr;
        if(!match(uint64_t(scope.token),8)||!match(uint64_t(scope.rosterRevision),4)||
           !match(uint64_t(scope.mission),1)||!match(uint64_t(scope.stage),2)||
           !match(uint64_t(scope.sceneEpoch),4)||!match(uint64_t(scope.participants),1))return nullptr;
        assert(pos==header);
        selected.emplace();selected->scope=scope;
        for(std::size_t i=header;i<bytes.size();++i)selected->records.push_back(uint8_t(bytes[i]));
    }
    const auto capturedPlayers=stream.players;
    const auto capturedNpcs=stream.npcs;
    const auto clock=[now]{return now;};
    bo_story::GuestCommittedIndependentPresentationState split{};
    assert(bo_story::PrepareGuestCommittedIndependentPresentation(stream.mission,ticket,
        selected?&*selected:nullptr,scope,ids,key,scene,stream.barrier,stream.players,
        stream.npcs,stream.gate,stream.pool,stream.generations,true,true,clock,split));
    assert(split.battle&&split.bodies&&split.battle->humanTick==5&&split.battle->npcTick==1&&
        split.battle->allyCount==count-1&&split.battle->npcCount==2&&
        bool(split.progress)==(phase>=2));
    bo_story::GuestCommittedPresentationState unified{};
    assert(stream.presentation.Poll(stream.mission,ticket,selected?&*selected:nullptr,scope,
        ids,key,scene,stream.barrier,stream.players,stream.npcs,stream.gate,
        stream.pool,stream.generations,true,true,clock,unified));
    const auto remote=uint8_t(ticket.participants&~(1u<<(self-1)));
    assert(unified.scene.visible==(phase>=2)&&bool(unified.bodies)==(phase>=2));
    if(phase==1)assert(unified.scene.objectives.empty()&&!unified.scene.allyMask&&!unified.scene.npcMask);
    else{
        assert(split.progress->objectives.scope==scope&&split.progress->humanTick==5&&
            split.progress->npcTick==1&&split.progress->objectives.values.size()==ids.size()&&
            unified.scene.objectives==split.progress->objectives.values&&
            unified.scene.humanTick==5&&unified.scene.npcTick==1&&
            unified.scene.allyMask==remote&&unified.scene.npcMask==((1u<<5)|(1u<<22)));
        for(uint8_t i=0;i<split.battle->npcCount;++i){
            const auto& npc=split.battle->npcs[i];
            assert(unified.scene.npcs[npc.slot]==npc);
        }
        assert(unified.bodies->sourceTick==split.bodies->sourceTick&&
            unified.bodies->receiptMs==split.bodies->receiptMs&&
            unified.bodies->count==split.bodies->count);
        for(uint8_t i=0;i<split.bodies->count;++i)
            assert(bo_story::SameBodyDisplayAssignment(unified.bodies->humans[i],split.bodies->humans[i]));
    }
    assert(stream.players.SameAcceptedFrame(capturedPlayers,now)&&
        stream.npcs.SameAcceptedFrame(capturedNpcs,now));
    if(phase>=3){
        std::array<OriginalUnitPropPartSample,4> partAfter{};
        checkParts(partAfter);
        assert(partAfter==partBefore&&io.writes==writes&&io.observations==observations&&
            io.confirmations==confirmations&&io.leasedWrites==leased);
    }
    std::array<jint,10+27*10> result{};
    const jint header[]={split.battle?1:0,split.bodies?1:0,split.progress?1:0,
        unified.scene.visible?1:0,unified.bodies?1:0,split.progress?jint(ids.size()):0,
        jint(split.battle->humanTick),jint(split.battle->npcTick),
        jint(split.bodies->receiptMs),split.battle->allyCount};
    std::size_t used=0;
    for(jint word:header)result[used++]=word;
    if(split.progress)for(const auto& row:split.progress->objectives.values){
        for(auto value:row.descriptorId)result[used++]=jint(value);
        result[used++]=jint(row.counter);result[used++]=jint(row.state);
    }
    assert(used<=result.size());
    ++stream.restartProgressPoll;
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    return env->ExceptionCheck()?nullptr:out;
}

// Host source values are deliberately independent of the guest inbox.
// Synthetic original before/after samples only; no engine call, writer,
// Java publication acceptance, or live prop identity is claimed.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureSparseHostPart(
    JNIEnv* env,jclass,jint count,jint stage,jint tick){
    if(!env||count<2||count>4||stage<1||stage>2||tick!=(stage==1?2:1))
        return nullptr;
    const bool next=stage==2;
    auto& host=sparse[std::size_t(count)];
    const auto ticket=next?successorTicket(count):bo_story::MissionTicket{
        uint64_t(301+count),uint64_t(2300+count),0,1,uint32_t(2310+count),
        uint8_t((1u<<count)-1u)};
    if(host.propCaptures+1u!=uint32_t(stage)||host.nextPoll!=(next?11:tick)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    // Independent host-side fixture publication. The callback premise
    // supplies only its local object address and part index. The authored
    // key and both sampled endpoints are obtained by the existing readers.
    SparsePropMemory memory;
    memory.bytes.assign(0x300000u,0);
    const uint32_t world=(next?0x210000u:0x100000u)+uint32_t(count)*0x10000u;
    const uint32_t unit=world+(next?0x5250u:0x49D0u);
    const uint32_t objects=world+0x7000u,header=world+0x9000u,table=header+0x100u;
    const uint32_t unitIndex=next?9u:7u;
    const bool first=((count+stage)&1)!=0;
    const uint32_t targetSlot=first?0u:1u;
    const uint32_t callbackObject=objects+targetSlot*0x200u;
    const uint8_t callbackPart=uint8_t(next?0:1);
    const uint64_t generation=uint64_t((next?30:10)+count);
    const auto liveGeneration=[&](uint32_t w,uint32_t u)noexcept{
        return w==world&&u==unit?generation:0u;
    };
    auto set=[&](uint32_t address,uint32_t value){memory.Write32(address,value);};
    set(unit_observation::kWorldRoot,world);
    set(world+0x5AE0u,0x1Cu);set(world+0x5AE4u,0x1Du);
    set(world+0x5AECu,uint32_t(stage)<<8);
    set(unit,0x1Cu);set(unit+4,unitIndex);set(unit+8,unitIndex);
    set(unit+0x38u,1);set(unit+0xCu,header);set(unit+0x1Cu,objects);
    set(unit+0x34u,2);set(header,24);set(header+0x90u,20u<<16);
    set(header+0x2Cu,table);set(world+0x5CB4u,objects);
    for(uint32_t i=0;i<2;++i){
        const bool target=i==targetSlot;
        const uint32_t object=objects+i*0x200u;
        const uint32_t row=table+(target?14u:first?18u:2u)*0x50u;
        const uint32_t parts=world+0xA000u+i*0x40u;
        const uint32_t part=parts+uint32_t(target?callbackPart:0)*0xCu;
        set(object,0x28ED98u);set(object+0xC4u,4);
        set(object+0x114u,row);set(object+0xB0u,i?0:objects+0x200u);
        set(row+0x48u,11);set(object+8u,11);
        set(row+0x4Cu,6);set(object+0xCu,6);
        set(object+0x1A0u,parts);
        set(object+0x1F4u,(target?(next?3u:2u):1u)<<8);
        set(part,target?(next?0x40000000u:0x3f800000u):0x40800000u);
        set(part+4u,target?(next?8u:3u):91u);
    }
    const OriginalHostPropSourceScope beforeScope{
        uint32_t((next?270:170)+count),world,0,uint32_t(stage),{}};
    OriginalUnitPropKey authored{},neighbor{},afterKey{};
    OriginalUnitPropPartSample before{},after{},neighborBefore{},neighborAfter{};
    const uint32_t otherObject=objects+(1u-targetSlot)*0x200u;
    if(!IdentifyOriginalUnitProp(memory,liveGeneration,world,callbackObject,authored)||
       !IdentifyOriginalUnitProp(memory,liveGeneration,world,otherObject,neighbor)||
       authored==neighbor||
       !SampleOriginalUnitPropPart(memory,liveGeneration,world,authored,callbackPart,before)||
       !SampleOriginalUnitPropPart(memory,liveGeneration,world,neighbor,0,neighborBefore)||
       before.prop.object!=callbackObject||neighborBefore.prop.object!=otherObject)return nullptr;
    // Simulate one local transition in fixture-owned bytes only. This
    // does not call an original engine callback or establish its ABI.
    const uint32_t endpoint=memory.Read32(callbackObject+0x1A0u)+uint32_t(callbackPart)*0xCu;
    if(endpoint!=before.part)return nullptr;
    set(endpoint,0);set(endpoint+4u,UINT32_MAX);
    const OriginalHostPropSourceScope afterScope{
        beforeScope.episode,unit_observation::World(memory),
        unit_observation::Scene(memory,world)>>8u,
        unit_observation::Scene(memory,world)&255u,{}};
    if(!IdentifyOriginalUnitProp(memory,liveGeneration,world,callbackObject,afterKey)||
       afterKey!=authored||
       !SampleOriginalUnitPropPart(memory,liveGeneration,world,afterKey,callbackPart,after)||
       !SampleOriginalUnitPropPart(memory,liveGeneration,world,neighbor,0,neighborAfter)||
       neighborBefore!=neighborAfter)return nullptr;
    OriginalHostPartDepletionPayload payload{};
    if(!BuildOriginalHostPartDepletionPayload(beforeScope,afterScope,authored,
        before,after,liveGeneration(world,unit),payload)||
       !host.mission.MatchesCommitted(ticket))return nullptr;
    const std::array<jint,19> result{
        jint(payload.episode),jint(payload.level),jint(payload.stage),
        jint(ticket.scene_epoch),43,jint(ticket.nonce>>32),jint(ticket.nonce&0xffffffffu),
        jint(ticket.participants),jint(payload.stableKey>>32),jint(payload.stableKey&0xffffffffu),
        jint(payload.partIndex),jint(payload.partCount),jint(payload.definition),
        jint(payload.previousHealthBits),next?1:2,tick,
        jint(1u+(before.prop.object-objects)/0x200u),
        jint(neighborAfter.healthBits),jint(neighborAfter.definition)};
    auto out=env->NewIntArray(jsize(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(result.size()),result.data());
    if(env->ExceptionCheck())return nullptr;
    ++host.propCaptures;
    return out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_pollSparseObjectValues(
    JNIEnv* env,jclass,jint count,jint self,jint stage,jint tick,jintArray eventFrame,
    jlong localAt){
    if(!env||count<2||count>4||self<2||self>count||stage<1||stage>2||
       tick<1||tick>(stage==1?11:4)||localAt<=0)return nullptr;
    auto& stream=sparseGuestWorlds[std::size_t(count)*5u+std::size_t(self)];
    const bool successor=stage==2;
    const bo_story::MissionTicket ticket=successor?successorTicket(count):
        bo_story::MissionTicket{uint64_t(301+count),uint64_t(2300+count),
            0,1,uint32_t(2310+count),uint8_t((1u<<count)-1u)};
    const OriginalGuestLaunchMatchKey key{uint32_t((successor?5500:5000)+10*count+self),
        ticket.scene_epoch,43,0,uint32_t(ticket.nonce),0,uint8_t(stage),uint8_t(self),
        ticket.participants};
    const uint64_t scene=(successor?6500u:6000u)+10u*uint64_t(count)+uint64_t(self);
    const uint64_t now=uint64_t(localAt)+3u;
    if(!stream.mission.MatchesCommitted(ticket,uint8_t(self))||
       !stream.players.MatchesSourceScope(key)||stream.players.Tick()!=uint32_t(tick)||
       !stream.players.Fresh(now)||!stream.npcs.MatchesSourceScope(key)||
       !stream.npcs.Fresh(now))return nullptr;
    if(stream.objectPollStage==uint32_t(stage)){
        if(stream.objectPollTick+1u!=uint32_t(tick))return nullptr;
    }else{
        if(tick!=1||stream.objectPollStage+1u!=uint32_t(stage))return nullptr;
        if(successor)assert(stream.objectPollTick==11&&stream.retiredObjects==1&&
            !stream.objects.Pending());
    }
    const bool incoming=tick==1||tick==2||tick==4||(!successor&&tick==11);
    if(bool(eventFrame)!=incoming)return nullptr;
    assert(stream.objects.CheckLocalLaunch(key)&&!stream.objects.Poisoned());
    if(eventFrame){
        const jsize n=env->GetArrayLength(eventFrame);
        if(env->ExceptionCheck()||(n!=10&&n!=14))return nullptr;
        std::array<jint,14> raw{};
        env->GetIntArrayRegion(eventFrame,0,n,raw.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,14> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(raw[std::size_t(i)]);
        if(!stream.objects.Ingest(words.data(),std::size_t(n),key))return nullptr;
    }
    const bool coherent=stream.barrier.MatchesForApplication(key,scene,
        stream.players,stream.npcs,now);
    assert(coherent==(tick>=3));
    // Synthetic local part storage becomes resolvable on the next
    // ordinary frame after coherence. Do not apply non-part events:
    // their identities/engine callbacks remain unproven.
    if(tick==1)stream.partIO.Begin(key,scene,successor,uint32_t(self));
    auto& partIO=stream.partIO;
    partIO.now=now;
    if(tick==4)assert(partIO.Publish());
    assert(partIO.available==(tick>=4));
    const bool natural=((count+self+stage)&1)!=0;
    if(tick==4&&natural)assert(partIO.ObserveNatural());
    // Independent fixture authority; this is not a real Java TLS check.
    auto authority=[&](const OriginalGuestLaunchMatchKey& current,uint32_t seq)noexcept{
        return SameOriginalGuestCanonicalScope(key,current)&&
            seq==(successor?1u:2u)&&stream.mission.MatchesCommitted(ticket,uint8_t(self))&&
            stream.barrier.MatchesForApplication(key,scene,stream.players,stream.npcs,now);
    };
    OriginalAuthorizedPartAdapter adapter(partIO,authority);
    // Do not poll the last old-stage event: PREPARE must retire it.
    const bool inspect=coherent&&!(stage==1&&tick==11);
    std::array<jint,17+3*14> result{};
    std::size_t used=17;
    unsigned read=0,waiting=0,applied=0,converged=0;
    if(inspect)while(stream.objects.Pending()){
        assert(read<3);
        OriginalHostObjectEvent part{},value{};
        OriginalUnitPropKey authored{};
        const bool isPart=stream.objects.PeekPart(key,part,authored);
        if(isPart){
            const auto pending=stream.objects.Pending();
            const auto outcome=stream.objects.ApplyNext(adapter,key,scene);
            if(tick==3){
                assert(outcome==OriginalObjectApplyResult::WaitingForIdentity&&
                    stream.objects.Pending()==pending&&!stream.objects.Poisoned()&&
                    partIO.writes==0);
                ++waiting;break;
            }
            assert(tick==4&&stream.objects.Pending()+1==pending);
            if(natural){
                assert(outcome==OriginalObjectApplyResult::AlreadyConverged&&
                    partIO.writes==0&&partIO.observations==1&&partIO.confirmations==1);
                ++converged;
            }else{
                assert(outcome==OriginalObjectApplyResult::Applied&&
                    partIO.writes==1&&!partIO.observations&&!partIO.confirmations);
                ++applied;
            }
            value=part;
        }else assert(stream.objects.Take(value));
        assert(isPart==(value.kind==OriginalHostObjectEvent::PartDepleted));
        if(isPart)assert(part.sequence==value.sequence&&
            authored.level==key.level&&authored.stage==key.stage&&
            authored.unitIndex==uint32_t(value.objectKey>>32)&&
            authored.recordCount==uint32_t((value.objectKey>>16)&65535u)&&
            authored.ordinal==uint32_t(value.objectKey&65535u));
        const jint fields[]={jint(value.sceneEpoch),jint(value.revision),
            jint(value.token>>32),jint(value.token&0xffffffffu),jint(value.sequence),
            jint(value.tick),jint(value.objectKey>>32),jint(value.objectKey&0xffffffffu),
            value.kind,value.state,value.partIndex,value.partCount,
            jint(value.partDefinition),jint(value.previousHealthBits)};
        for(auto field:fields)result[used++]=field;
        ++read;
    }
    assert(!stream.objects.Poisoned());
    result[0]=jint(stream.objects.Pending());result[1]=jint(read);
    result[2]=successor&&tick==1?jint(stream.retiredObjects):0;
    result[3]=jint(waiting);result[4]=jint(applied);result[5]=jint(partIO.writes);
    result[6]=jint(partIO.sample.healthBits);result[7]=jint(partIO.sample.definition);
    result[8]=jint(partIO.observations);result[9]=jint(converged);
    result[10]=jint(partIO.confirmations);
    if(partIO.available){
        OriginalUnitPropPartSample target{},neighbor{};
        assert(partIO.SampleOriginalPart(partIO.authored,partIO.sample.partIndex,target)&&
            target==partIO.sample&&partIO.SampleOriginalPart(partIO.neighbor,0,neighbor)&&
            neighbor.prop.object!=target.prop.object&&neighbor.part!=target.part&&
            neighbor.prop.generation==target.prop.generation);
        result[11]=jint(1u+(target.prop.object-partIO.objects)/0x200u);
        result[12]=jint(neighbor.healthBits);result[13]=jint(neighbor.definition);
    }
    result[14]=jint(partIO.publication.Generation());
    result[15]=jint(partIO.publications);result[16]=jint(partIO.leasedWrites);
    assert(partIO.sample.prop.generation==partIO.publication.Generation());
    stream.objectPollStage=uint32_t(stage);stream.objectPollTick=uint32_t(tick);
    auto out=env->NewIntArray(jsize(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,jsize(used),result.data());
    return env->ExceptionCheck()?nullptr:out;
}

// Separate P2 receive stream. No packet is supplied on two ordinary
// display polls between the third and ninth host world publications.
// No sockets, packet corruption, or runtime actor operations.
extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_intermittentGuestWorld(
    JNIEnv* env,jclass,jint count,jint tick,jintArray envelope,jlong localAt){
    if(!env||count<2||count>4||localAt<=0)return nullptr;
    auto& test=intermittentGuests[std::size_t(count)];
    auto& stream=test.stream;
    constexpr std::array<int,8> steps{1,2,3,0,0,9,10,11};
    if(test.step>=steps.size()||tick!=steps[test.step]||
       bool(envelope)!=(tick!=0))return nullptr;
    const auto mask=uint8_t((1u<<count)-1u);
    const auto epoch=uint32_t(2310+count);
    const bo_story::MissionTicket ticket{uint64_t(301+count),uint64_t(2300+count),
        0,1,epoch,mask};
    const OriginalGuestLaunchMatchKey expected{uint32_t(5000+10*count+2),
        epoch,43,0,uint32_t(2300+count),0,1,2,mask};
    const uint64_t scene=7000u+uint64_t(count);
    const uint64_t at=uint64_t(localAt),now=at+(tick?3u:0u);
    std::optional<CanonicalHumanFrame> pose;
    if(tick){
        const jsize n=env->GetArrayLength(envelope);
        if(env->ExceptionCheck()||n!=13+6*count)return nullptr;
        std::array<jint,37> received{};
        env->GetIntArrayRegion(envelope,0,n,received.data());
        if(env->ExceptionCheck())return nullptr;
        std::array<int32_t,37> words{};
        for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(received[std::size_t(i)]);
        OriginalGuestLaunchMatchKey decoded{};
        if(!DecodeOriginalGuestCanonicalScope(words.data(),std::size_t(n),decoded)||
           !SameOriginalGuestCanonicalScope(expected,decoded)||words[9]!=tick||
           words[11]!=count||words[std::size_t(n)-1]!=80)return nullptr;
        if(tick==1){
            assert(stream.mission.AcceptPrepare(ticket,2,true));
            assert(stream.mission.MarkActuallyLoaded(0,1,epoch));
            assert(stream.mission.AcceptCommit(ticket,true));
            stream.pool[7]={211,222,333,444,555};
            for(uint8_t i=0;i<3;++i)
                stream.pool[31-i]={0,0,uint32_t(10+i),uint32_t(20+i),uint32_t(30+i)};
            OriginalBotPuppetPlanner planner;
            assert(planner.Bind(epoch,2,mask,true,true));
            assert(planner.Plan(stream.pool,stream.generations,stream.plan));
            assert(stream.gate.Arm(epoch,ticket.nonce,2,mask,true,true));
        }
        if(tick==1||tick==9){
            const int32_t emptyNpc[]={int32_t(epoch),tick==1?1:2,0};
            assert(stream.npcs.IngestScoped(expected,emptyNpc,3,at+1,100));
        }
        // Every offered sample is valid, with gaps in delivery only.
        // No second ingest or synthesized missing frame.
        pose=bo_story::IngestCommittedGuestPoseFrame(stream.mission,ticket,
            expected,true,stream.players,
            std::span<const int32_t>(words.data()+kOriginalCanonicalScopeWords,
                std::size_t(n)-kOriginalCanonicalScopeWords-1u),at,80,
            [now]()noexcept{return now;});
        if(!pose||pose->tick!=uint32_t(tick)||pose->receiptMs!=at)return nullptr;
        test.lastReceipt=at;
    }else{
        assert(stream.players.Tick()==3&&test.lastReceipt&&
            at==test.lastReceipt+(test.step==3?80u:81u));
        assert(stream.npcs.Fresh(now)); // human expiry is independent
    }
    const bool coherent=stream.barrier.Observe(expected,scene,
        stream.players,stream.npcs,now);
    const bool shown=test.step==2||test.step==3||test.step==7;
    assert(coherent==shown);
    if(shown&&pose){
        PuppetPoseBatch accepted{};
        assert(tick==3?stream.gate.Accept(stream.plan,stream.pool,stream.generations,
            *pose,now,accepted):stream.gate.AcceptContinuing(stream.pool,
            stream.generations,*pose,now,accepted));
    }
    const auto bodies=bo_story::ReadCommittedGuestPuppetValues(stream.mission,ticket,
        expected,scene,stream.barrier,stream.players,stream.npcs,stream.gate,
        stream.pool,stream.generations,true,true,now);
    assert(bool(bodies)==shown);
    bo_story::BodyDisplayChange change{};
    assert(stream.display.Poll(ticket,2,1,bodies,change));
    const auto others=uint8_t(mask&~2u);
    assert(change.current.visibleMask==(shown?others:0)&&
        change.addedMask==((test.step==2||test.step==7)?others:0)&&
        change.retiredMask==(test.step==4?others:0)&&!change.movedMask);
    if(shown){
        assert(bodies->receiptMs==test.lastReceipt&&
            change.current.receiptMs==test.lastReceipt&&
            change.current.sourceTick==stream.players.Tick());
        if(test.step==2)test.beforeGap=change.current;
        else for(uint8_t id=1;id<=uint8_t(count);++id){
            if(id==2)continue;
            assert(bo_story::SameBodyDisplayAssignment(
                test.beforeGap.bodies[id],change.current.bodies[id]));
            if(test.step==3)assert(bo_story::SameBodyDisplayPose(
                test.beforeGap.bodies[id],change.current.bodies[id]));
        }
    }
    // The missing packet polls did not consume ticks, extend age or
    // reassign appearance. Three new distinct frames restore visibility.
    const bool fresh=stream.players.Fresh(now);
    assert(fresh==(test.step!=4)&&stream.players.Tick()==uint32_t(tick?tick:3));
    // At recovery, the raw gate still owns a pre-gap endpoint inside
    // its wider history window. It must not lend it to this presentation.
    bool expiredHistory=false;
    if(test.step==7){
        PuppetPoseWindow window{};
        assert(stream.gate.ReadPinnedPoseWindow(epoch,ticket.nonce,2,mask,true,true,
            stream.pool,stream.generations,now,window));
        expiredHistory=window.hasPrevious&&window.previous.sourceTick==3&&
            window.previous.receiptMs==test.beforeGap.receiptMs&&
            now-window.previous.receiptMs>80&&now-window.previous.receiptMs<=350;
        assert(expiredHistory);
    }
    const uint64_t target=test.step==7?(test.beforeGap.receiptMs+at)/2:at;
    PuppetDisplaySample sample{};
    assert(stream.sampler.Poll(stream.mission,ticket,expected,scene,1,stream.barrier,
        stream.players,stream.npcs,stream.gate,stream.pool,stream.generations,
        true,true,target,now,sample));
    assert(bool(sample.count)==shown);
    if(shown)assert(sample.fromTick==sample.toTick&&
        sample.toTick==change.current.sourceTick&&
        sample.fromReceiptMs==sample.toReceiptMs&&sample.sampleMs==test.lastReceipt);
    std::array<jint,53> result{};
    result[0]=jint(stream.players.Tick());result[1]=fresh?1:0;
    result[2]=change.current.visibleMask;result[3]=change.addedMask;
    result[4]=change.retiredMask;result[5]=change.movedMask;
    result[6]=change.replaceAll?1:0;result[7]=jint(change.current.sourceTick);
    result[8]=jint(stream.npcs.Tick());result[9]=shown?count-1:0;
    std::size_t used=10;
    if(shown)for(uint8_t id=1;id<=uint8_t(count);++id){
        if(id==2)continue;
        const auto& row=change.current.bodies[id];
        const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags};
        for(jint value:fields)result[used++]=value;
    }
    assert(used+7u+6u*sample.count<=result.size());
    const jint sampleHeader[]={jint(sample.fromTick),jint(sample.toTick),
        jint(sample.fromReceiptMs),jint(sample.toReceiptMs),jint(sample.sampleMs),
        sample.count,expiredHistory?1:0};
    for(jint value:sampleHeader)result[used++]=value;
    for(uint8_t i=0;i<sample.count;++i){
        const auto& row=sample.humans[i];
        const jint fields[]={row.id,row.xCm,row.yCm,row.zCm,row.yawCentiDeg,row.flags};
        for(jint value:fields)result[used++]=value;
    }
    ++test.step;
    auto out=env->NewIntArray(static_cast<jsize>(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,static_cast<jsize>(used),result.data());
    return env->ExceptionCheck()?nullptr:out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_captureGuestInput(
    JNIEnv* env,jclass,jint count,jint stage,jint sequence,jint peer,
    jintArray raw,jlong readAt){
    if(!env||!raw||count<2||count>4||stage<1||stage>2||
       peer<2||peer>count||sequence<1||sequence>count+1||readAt<=4)return nullptr;
    const jsize n=env->GetArrayLength(raw);
    if(env->ExceptionCheck()||n!=6)return nullptr;
    std::array<jint,6> words{};
    env->GetIntArrayRegion(raw,0,n,words.data());
    if(env->ExceptionCheck())return nullptr;
    for(std::size_t i=0;i<4;++i)
        if(words[i]<-32768||words[i]>32767)return nullptr;
    for(std::size_t i=4;i<6;++i)
        if(words[i]<0||words[i]>255)return nullptr;
    auto& guest=guests[std::size_t(count)*5u+std::size_t(peer)];
    const auto self=uint8_t(peer),mask=uint8_t((1u<<count)-1u);
    const uint64_t at=uint64_t(readAt);
    const bo_story::MissionTicket next{201,uint64_t(1299+stage),0,
        uint32_t(stage),uint32_t(1309+stage),mask};
    if(guest.ticket!=next){
        if(sequence!=1)return nullptr;
        if(stage==1){
            assert(!guest.ticket.session&&!guest.sequence);
            assert(guest.mission.AcceptPrepare(next,self,true));
        }else{
            assert(guest.ticket.stage==1&&guest.sequence==count+1);
            // Old report is still fresh on the guest's independent clock.
            // PREPARE, rather than elapsed age, removes eligibility.
            const auto previous=guest.reader.Read(guest.mission,guest.ticket,guest.tap,
                true,guest.key,guest.world,at-4);
            assert(previous&&previous->connected&&previous->ageMs<250);
            assert(guest.mission.AcceptNextPrepare(guest.ticket,next,true));
            assert(!guest.reader.Read(guest.mission,guest.ticket,guest.tap,
                true,guest.key,guest.world,at-4));
        }
        guest.ticket=next;guest.sequence=0;
        // Independent synthetic original-scene evidence. This is not a
        // runtime launch witness or an authenticated transport.
        guest.key={uint32_t(2000+10*stage+peer),next.scene_epoch,42,0,
            uint32_t(next.nonce),0,uint8_t(stage),self,mask};
        guest.world=uint32_t(3000+10*stage+peer);
        assert(guest.mission.MarkActuallyLoaded(next.mission,next.stage,next.scene_epoch));
        assert(guest.mission.AcceptCommit(next,true));
        // A newly qualified stage must not reuse the cached prior report.
        assert(!guest.reader.Read(guest.mission,next,guest.tap,true,guest.key,
            guest.world,at-3));
    }
    if(sequence!=guest.sequence+1)return nullptr;
    OriginalLocalPadFrame sample{};
    sample.connected=true;sample.fromTouch=(peer&1)!=0;
    sample.lx=int16_t(words[0]);sample.ly=int16_t(words[1]);
    sample.rx=int16_t(words[2]);sample.ry=int16_t(words[3]);
    sample.a=uint8_t(words[4]);sample.rightTrigger=uint8_t(words[5]);
    guest.tap.Capture(sample,at-1);
    const auto report=guest.reader.Read(guest.mission,next,guest.tap,true,guest.key,
        guest.world,at);
    if(!report||!report->connected||report->ageMs!=1)return nullptr;
    guest.sequence=sequence;
    const auto command=QuantizeOriginalGuestPad(report->connected,report->lx,
        report->ly,report->a,report->rightTrigger);
    const std::array<jint,8> result{command.moveX,command.moveY,report->rx,report->ry,
        command.fire?1:0,command.jump?1:0,jint(report->ageMs),report->fromTouch?1:0};
    auto out=env->NewIntArray(static_cast<jsize>(result.size()));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,static_cast<jsize>(result.size()),result.data());
    return env->ExceptionCheck()?nullptr:out;
}

extern "C" JNIEXPORT jintArray JNICALL
Java_com_racas_black_coop_CommittedHostInputWireFixture_consumeInputBatch(
    JNIEnv* env,jclass,jint count,jint stage,jint sequence,jintArray envelope,jlong queryStarted){
    if(!env||!envelope||count<2||count>4||stage<1||stage>2||
       sequence<1||sequence>count+1||queryStarted<=0)return nullptr;
    const jsize n=env->GetArrayLength(envelope);
    if(env->ExceptionCheck()||n!=13+9*(count-1))return nullptr;
    std::array<jint,OriginalHostHumanInbox::kMaxScopedFrame> received{};
    env->GetIntArrayRegion(envelope,0,n,received.data());
    if(env->ExceptionCheck())return nullptr;
    std::array<int32_t,OriginalHostHumanInbox::kMaxScopedFrame> words{};
    for(jsize i=0;i<n;++i)words[std::size_t(i)]=int32_t(received[std::size_t(i)]);
    const auto mask=uint8_t((1u<<count)-1u);
    const auto remote=uint8_t(mask&~1u);
    const auto epoch=uint32_t(1309+stage);
    // Independent positive fixture scope. Not transport authentication.
    const std::array<int32_t,13> expected{90+stage,0,stage,42,0,
        1299+stage,mask,201,22,33,44,int32_t(epoch),count-1};
    for(std::size_t i=0;i<expected.size();++i)
        if(words[i]!=expected[i])return nullptr;
    auto& stream=streams[std::size_t(count)];
    const auto at=Clock::time_point{milliseconds(queryStarted)};
    const auto acceptedAt=at+milliseconds(2);
    const auto checkedAt=at+milliseconds(3);
    const bool newStage=stream.stage!=stage;
    if(newStage){
        if(sequence!=1||stream.stage!=stage-1)return nullptr;
        if(stage==2){
            // Old stage remains fresh at the new query clock. Retirement
            // must be due to the new scope, not elapsed input hold.
            HostControlFrame old{};
            assert(stream.sequence==count+1&&
                ReadHostControlFrame(stream.inbox,epoch-1,mask,at,old)&&
                old.freshMask==remote);
        }
    }else if(sequence!=stream.sequence+1)return nullptr;
    if(stream.inbox.IngestScoped(words.data(),std::size_t(n),acceptedAt,at,
        [checkedAt]()noexcept{return checkedAt;})!=unsigned(count-1))return nullptr;
    if(newStage&&stage==2){
        HostControlFrame old{};
        assert(!ReadHostControlFrame(stream.inbox,epoch-1,mask,checkedAt,old));
    }
    stream.stage=stage;stream.sequence=sequence;
    HostControlFrame current{};
    if(!ReadHostControlFrame(stream.inbox,epoch,mask,checkedAt,current)||
       current.freshMask!=remote)return nullptr;
    auto freshAt=[&](Clock::time_point time)noexcept -> uint8_t{
        HostControlFrame frame{};
        assert(ReadHostControlFrame(stream.inbox,epoch,mask,time,frame));
        return frame.freshMask;
    };
    // The 20ms receive budget includes JNI transfer time. The independent
    // 75ms native hold ends relative to acceptance, not query start.
    std::array<jint,34> result{};
    result[0]=jint(current.epoch);result[1]=current.participants;
    result[2]=current.freshMask;
    result[3]=freshAt(at+milliseconds(20));
    result[4]=freshAt(at+milliseconds(21));
    result[5]=freshAt(acceptedAt+milliseconds(75));
    result[6]=freshAt(acceptedAt+milliseconds(76));
    std::size_t used=7;
    for(uint8_t peer=2;peer<=uint8_t(count);++peer){
        const auto& row=current.remote[peer-2];
        assert(row.peer==peer&&row.sequence==uint32_t(sequence)&&row.sceneEpoch==epoch);
        const jint fields[]={row.peer,jint(row.sequence),jint(row.sceneEpoch),
            row.x,row.y,row.yaw,row.flags,row.lookX,row.lookY};
        for(jint value:fields)result[used++]=value;
    }
    auto out=env->NewIntArray(static_cast<jsize>(used));
    if(!out||env->ExceptionCheck())return nullptr;
    env->SetIntArrayRegion(out,0,static_cast<jsize>(used),result.data());
    return env->ExceptionCheck()?nullptr:out;
}
