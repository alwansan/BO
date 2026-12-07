// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "room_original_objective_source.hpp"
#include <cassert>
#include <iostream>

struct ObjectiveMemory {
    static constexpr uint32_t world = 0x20000, levelData = 0x30000;
    static constexpr uint32_t descriptors = levelData + 0x3A0, rows = 0x31000;
    std::vector<uint8_t> bytes = std::vector<uint8_t>(0x300000);
    mutable unsigned worldReads = 0;
    bool replaceWorldOnReadback = false;
    unsigned replaceWorldAt = 2;
    uint32_t changedReadbackAt = 0, changedReadbackValue = 0;

    bool Contains(uint32_t at, uint32_t size) const {
        return at >= 0x10000 && size && uint64_t(at) + size <= bytes.size();
    }
    uint8_t Read8(uint32_t at) const {
        assert(Contains(at, 1));
        return bytes[at];
    }
    uint32_t Read32(uint32_t at) const {
        if (at == 0x2D45D4 && ++worldReads == replaceWorldAt && replaceWorldOnReadback) return 0;
        if (worldReads >= 2 && changedReadbackAt && at == changedReadbackAt)
            return changedReadbackValue;
        uint32_t value = 0;
        for (unsigned i = 0; i < 4; ++i) value |= uint32_t(Read8(at + i)) << (i * 8);
        return value;
    }
    void Write32(uint32_t at, uint32_t value) {
        assert(Contains(at, 4));
        for (unsigned i = 0; i < 4; ++i) bytes[at + i] = uint8_t(value >> (i * 8));
    }
};

int main() {
    {
        using blackcoop::OriginalHostObjectiveSourceAgeMs;
        uint32_t age=99;
        assert(!OriginalHostObjectiveSourceAgeMs(0,0,age)&&age==99);
        assert(!OriginalHostObjectiveSourceAgeMs(1000,999,age)&&age==99);
        assert(OriginalHostObjectiveSourceAgeMs(1000,1000,age)&&age==0);
        assert(OriginalHostObjectiveSourceAgeMs(1000,15999,age)&&age==14999);
        assert(OriginalHostObjectiveSourceAgeMs(1000,16000,age)&&age==15000);
        assert(!OriginalHostObjectiveSourceAgeMs(1000,16001,age)&&age==15000);
        assert(!OriginalHostObjectiveSourceAgeMs(1000,998,age)&&age==15000);
        assert(OriginalHostObjectiveSourceAgeMs(1000,1001,age)&&age==1);
        assert(!OriginalHostObjectiveSourceAgeMs(1000,16001,age)&&age==1);
        std::cout<<"ORIGINAL_HOST_OBJECTIVE_NATIVE_SOURCE_AGE_PASS inclusive 15s, rollback, retained start; synthetic only\n";
    }
    {
        using namespace blackcoop;
        const OriginalGuestLaunchMatchKey key{9,7,5,3,9,1,2,2,3};
        constexpr uint32_t world=0x20000;
        OriginalGuestObjectiveCompletionWatermark completed;
        assert(!completed.Allows(key,world,0));
        assert(!completed.Allows(key,world,UINT64_MAX));
        assert(!completed.Allows(key,0,1));
        assert(!completed.Allows(key,world+1,1));
        assert(completed.Allows(key,world,17));
        assert(completed.Complete(key,world,17));
        assert(!completed.Allows(key,world,16));
        assert(!completed.Complete(key,world,17));
        assert(completed.Allows(key,world,18));
        // Same previous namespace, different revision/stage/membership or
        // native address: do not borrow the old completion or reset it.
        for(unsigned mode=0;mode<6;++mode){
            auto changed=key;
            uint32_t otherWorld=world;
            if(mode==0)++changed.rosterRevision;
            if(mode==1)++changed.level;
            if(mode==2)++changed.stage;
            if(mode==3)changed.participants=7;
            if(mode==4){changed.selfSlot=3;changed.participants=7;}
            if(mode==5)otherWorld+=0x10000;
            assert(!completed.Allows(changed,otherWorld,18));
            assert(!completed.Complete(changed,otherWorld,18));
            assert(!completed.Allows(key,world,17));
            assert(completed.Allows(key,world,18));
        }
        assert(completed.Complete(key,world,18));
        // These independent namespaces still need genuine live native/Java
        // authority in production; the watermark alone cannot grant it.
        for(unsigned mode=0;mode<4;++mode){
            OriginalGuestObjectiveCompletionWatermark next;
            assert(next.Complete(key,world,18));
            auto changed=key;
            if(mode==0)++changed.originalEpisode;
            if(mode==1)++changed.sceneEpoch;
            if(mode==2)++changed.tokenHi;
            if(mode==3)++changed.tokenLo;
            assert(next.Allows(changed,world,1));
            assert(next.Complete(changed,world,1));
            assert(!next.Allows(changed,world,1));
        }
        auto invalid=key;invalid.rosterRevision=0;
        assert(!completed.Complete(invalid,world,19));
        assert(completed.Complete(key,world,19));
        std::cout<<"ORIGINAL_GUEST_OBJECTIVE_COMPLETION_SCOPE_PASS full local identity, ambiguous namespace rejection, preserved replay floor; synthetic only\n";
    }
    {
        using blackcoop::ConfirmOriginalObjectiveReadback;
        // A simulated writer has already returned. A matching table is
        // insufficient if the local source changed before/during readback.
        for(unsigned mode=0;mode<4;++mode){
            bool localLive=mode!=0,quarantined=true;
            unsigned localReads=0,tableReads=0,appliedSequence=0;
            const auto current=[&](){++localReads;return localLive;};
            const auto readback=[&](){
                ++tableReads;
                if(mode==2)localLive=false;
                return mode!=1;
            };
            if(ConfirmOriginalObjectiveReadback(current,readback)){
                appliedSequence=17;quarantined=false;
            }
            assert(tableReads==(mode==0?0u:1u));
            assert(localReads==(mode<2?1u:2u));
            assert(quarantined==(mode!=3)&&appliedSequence==(mode==3?17u:0u));
        }
        std::cout<<"ORIGINAL_OBJECTIVE_LOCAL_READBACK_SCOPE_PASS local loss before/during readback, failed values, stable success; synthetic only\n";
    }
    // Same final gate used by the staged post-frame writer. Independent
    // synthetic authority probes; never invoke an original engine writer.
    {
        using blackcoop::ConfirmOriginalObjectiveFinalAuthority;
        bool javaLive=true,nativeLive=true,expireDuringJava=false;
        unsigned javaCalls=0,nativeCalls=0,dispatches=0;
        const auto javaCurrent=[&]() noexcept {
            ++javaCalls;
            if(expireDuringJava)nativeLive=false;
            return javaLive;
        };
        const auto nativeCurrent=[&]() noexcept {
            ++nativeCalls;return nativeLive;
        };
        const auto tryDispatch=[&]() {
            if(ConfirmOriginalObjectiveFinalAuthority(javaCurrent,nativeCurrent))++dispatches;
        };
        assert(javaCurrent()); // initial completion accepted before local preparation
        javaLive=false; // ABORT or newer completion during preparation
        tryDispatch();
        assert(javaCalls==2&&nativeCalls==0&&dispatches==0);
        javaLive=true;expireDuringJava=true; // expiry during final JNI check
        tryDispatch();
        assert(javaCalls==3&&nativeCalls==1&&dispatches==0);
        expireDuringJava=false;nativeLive=true;
        tryDispatch();
        assert(javaCalls==4&&nativeCalls==2&&dispatches==1);
        std::cout<<"ORIGINAL_OBJECTIVE_FINAL_AUTHORITY_ORDER_PASS retired completion, native expiry during final query, fresh recovery; SYNTHETIC ONLY\n";
    }
    ObjectiveMemory memory;
    constexpr auto world = ObjectiveMemory::world, data = ObjectiveMemory::levelData;
    constexpr auto descriptors = ObjectiveMemory::descriptors, rows = ObjectiveMemory::rows;
    memory.Write32(0x2D45D4, world);
    memory.Write32(world + 0x5AE0, 0x1C);
    memory.Write32(world + 0x5AE4, 0x1D);
    memory.Write32(world + 0x5AEC, 0x101);
    memory.Write32(world + 0x5B2C, data);
    memory.Write32(world + 0x930, rows);
    memory.Write32(world + 0x934, 2);
    memory.Write32(data, 17);
    memory.Write32(data + 4, 2);
    memory.Write32(data + 8, descriptors);
    memory.Write32(rows, descriptors);
    memory.Write32(rows + 4, 65535);
    memory.Write32(rows + 8, 1);
    memory.Write32(rows + 12, descriptors + 24);
    memory.Write32(rows + 20, 3);
    memory.Write32(descriptors, 0x04030201);
    memory.Write32(descriptors + 4, 0x88070605);
    memory.Write32(descriptors + 24, 0x14);

    std::vector<uint8_t> records;
    using blackcoop::CaptureOriginalObjectiveRecords;
    assert(CaptureOriginalObjectiveRecords(memory, world, 1, 1, records));
    const std::vector<uint8_t> expected{
        1,2,3,4,5,6,7,0x88,255,255,0,0,1,0,0,0,
        0x14,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,
    };
    assert(records == expected);
    {
        using blackcoop::objective_source::RecordsStillCurrent;
        using blackcoop::objective_source::Table;
        Table captured{};
        std::vector<uint8_t> detached;
        assert(CaptureOriginalObjectiveRecords(memory,world,1,1,detached,&captured));
        assert(detached==expected&&captured.rows==rows&&captured.count==2);
        assert(RecordsStillCurrent(memory,world,1,1,captured,detached));
        // Mutations after the first complete capture model array preparation.
        for(unsigned mode=0;mode<8;++mode){
            ObjectiveMemory live=memory;
            live.worldReads=0;
            if(mode==0)live.Write32(rows+4u,65534u);
            if(mode==1)live.Write32(rows+8u,3u);
            if(mode==2)live.Write32(descriptors+28u,1u);
            if(mode==3)live.Write32(rows,descriptors+24u);
            if(mode==4){
                constexpr uint32_t moved=0x32000u;
                for(unsigned i=0;i<6;++i)live.Write32(moved+4u*i,live.Read32(rows+4u*i));
                live.Write32(world+0x930u,moved);
                std::vector<uint8_t> same;
                assert(CaptureOriginalObjectiveRecords(live,world,1,1,same)&&same==detached);
            }
            if(mode==5)live.Write32(world+0x5AECu,0x100u);
            if(mode==6){live.replaceWorldAt=2;live.replaceWorldOnReadback=true;}
            if(mode==7){
                live.Write32(world+0x934u,0);
                live.Write32(data+4u,0);
            }
            assert(!RecordsStillCurrent(live,world,1,1,captured,detached));
            assert(detached==expected);
            // A rejected observation cannot overwrite the captured table.
            if(mode==3){
                Table retained=captured;
                assert(!CaptureOriginalObjectiveRecords(live,world,1,1,detached,&retained));
                assert(retained==captured&&detached==expected);
            }
        }
        assert(!RecordsStillCurrent(memory,world,1,1,captured,
            std::span<const uint8_t>(detached).first(detached.size()-1u)));
        assert(RecordsStillCurrent(memory,world,1,1,captured,detached));
        ObjectiveMemory empty=memory;
        empty.Write32(world+0x934u,0);empty.Write32(data+4u,0);
        assert(CaptureOriginalObjectiveRecords(empty,world,1,1,detached,&captured)&&detached.empty());
        assert(RecordsStillCurrent(empty,world,1,1,captured,detached));
        empty.Write32(world+0x930u,rows+0x100u);
        assert(!RecordsStillCurrent(empty,world,1,1,captured,detached));
        std::cout<<"ORIGINAL_HOST_OBJECTIVE_FINAL_RECORDS_PASS post-capture changes to bindings/IDs/counters/states/table/scene rejected, stable and empty accepted; synthetic only\n";
    }
    {
        using blackcoop::CaptureOriginalObjectiveBindingIds;
        std::vector<uint8_t> binding;
        const std::vector<uint8_t> expectedIds{
            1,2,3,4,5,6,7,0x88,0x14,0,0,0,0,0,0,0};
        assert(CaptureOriginalObjectiveBindingIds(memory,world,1,1,binding));
        assert(binding==expectedIds);
        // Same independently authored IDs, state changes during reread.
        // The strict state capture MUST still fail, the IDs need not.
        for(uint32_t changedAt:{rows+4u,rows+8u,rows+20u}){
            ObjectiveMemory changing=memory;
            changing.worldReads=0;
            changing.changedReadbackAt=changedAt;
            changing.changedReadbackValue=changedAt==rows+4u?65534u:2u;
            std::vector<uint8_t> state=expected;
            assert(!CaptureOriginalObjectiveRecords(changing,world,1,1,state));
            assert(state==expected);
            changing.worldReads=0;
            assert(CaptureOriginalObjectiveBindingIds(changing,world,1,1,binding));
            assert(binding==expectedIds);
        }
        for(uint32_t changedAt:{rows,descriptors+28u}){
            ObjectiveMemory changing=memory;
            changing.worldReads=0;
            changing.changedReadbackAt=changedAt;
            changing.changedReadbackValue=changedAt==rows?descriptors+24u:1u;
            assert(!CaptureOriginalObjectiveBindingIds(changing,world,1,1,binding));
            assert(binding==expectedIds);
        }
        ObjectiveMemory changing=memory;
        changing.Write32(descriptors+24u,0);
        assert(!CaptureOriginalObjectiveBindingIds(changing,world,1,1,binding));
        changing.Write32(descriptors+24u,0x04030201u);
        changing.Write32(descriptors+28u,0x88070605u);
        assert(!CaptureOriginalObjectiveBindingIds(changing,world,1,1,binding));
        changing=memory;changing.worldReads=0;
        changing.replaceWorldAt=3;changing.replaceWorldOnReadback=true;
        assert(!CaptureOriginalObjectiveBindingIds(changing,world,1,1,binding));
        assert(binding==expectedIds);
        assert(!CaptureOriginalObjectiveBindingIds(memory,world,1,0,binding));
        assert(binding==expectedIds);
        changing=memory;
        changing.Write32(world+0x934u,0);changing.Write32(data+4u,0);
        assert(CaptureOriginalObjectiveBindingIds(changing,world,1,1,binding)&&binding.empty());
        std::cout<<"ORIGINAL_OBJECTIVE_BINDING_IDS_INDEPENDENT_PASS stable IDs survive changing scalar readback; changed binding/ID/root, duplicate/zero rejected; synthetic only\n";
    }
    {
        using blackcoop::CaptureOriginalObjectiveBindingIds;
        using blackcoop::objective_source::BindingIdsStillCurrent;
        using blackcoop::objective_source::Table;
        Table captured{};
        std::vector<uint8_t> binding;
        assert(CaptureOriginalObjectiveBindingIds(memory,world,1,1,binding,&captured));
        const auto expectedIds=binding;
        assert(captured.rows==rows&&captured.count==2);
        for(unsigned mode=0;mode<9;++mode){
            ObjectiveMemory live=memory;
            live.worldReads=0;
            if(mode==0)live.Write32(rows+4u,123u);
            if(mode==1)live.Write32(rows+8u,0u);
            if(mode==2)live.Write32(descriptors+28u,1u);
            if(mode==3)live.Write32(rows,descriptors+24u);
            if(mode==4){
                constexpr uint32_t moved=0x32000u;
                for(unsigned i=0;i<6;++i)live.Write32(moved+4u*i,live.Read32(rows+4u*i));
                live.Write32(world+0x930u,moved);
                std::vector<uint8_t> same;
                assert(CaptureOriginalObjectiveBindingIds(live,world,1,1,same)&&same==binding);
            }
            if(mode==5)live.Write32(world+0x5AECu,0x100u);
            if(mode==6){live.replaceWorldAt=2;live.replaceWorldOnReadback=true;}
            if(mode==7){live.Write32(world+0x934u,0);live.Write32(data+4u,0);}
            if(mode==8){
                // A state value even outside its valid wire range is
                // irrelevant to this read-only authored identity path.
                live.Write32(rows+20u,UINT32_MAX);
            }
            assert(BindingIdsStillCurrent(live,world,1,1,captured,binding)==
                   (mode==0||mode==1||mode==8));
            assert(binding==expectedIds);
            if(mode==3){
                Table retained=captured;
                assert(!CaptureOriginalObjectiveBindingIds(live,world,1,1,binding,&retained));
                assert(retained==captured&&binding==expectedIds);
            }
        }
        assert(!BindingIdsStillCurrent(memory,world,1,1,captured,
            std::span<const uint8_t>(binding).first(binding.size()-1u)));
        assert(BindingIdsStillCurrent(memory,world,1,1,captured,binding));
        ObjectiveMemory empty=memory;
        empty.Write32(world+0x934u,0);empty.Write32(data+4u,0);
        assert(CaptureOriginalObjectiveBindingIds(empty,world,1,1,binding,&captured)&&binding.empty());
        assert(BindingIdsStillCurrent(empty,world,1,1,captured,binding));
        empty.Write32(world+0x930u,rows+0x100u);
        assert(!BindingIdsStillCurrent(empty,world,1,1,captured,binding));
        std::cout<<"ORIGINAL_GUEST_OBJECTIVE_FINAL_BINDING_IDS_PASS post-capture identity changes refused, scalar progress ignored, stable and empty accepted; synthetic only\n";
    }
    auto local = records;
    local[12] = 0;
    blackcoop::OriginalObjectiveActivation plan{};
    using blackcoop::SelectOriginalObjectiveActivation;
    assert(SelectOriginalObjectiveActivation(local, records, plan));
    assert(plan.ordinal == 0 && plan.selectorLow == 0x04030201 &&
           plan.selectorHigh == 0x88070605);
    assert(!SelectOriginalObjectiveActivation(records, records, plan));
    assert(!SelectOriginalObjectiveActivation(records, local, plan));
    local[16] ^= 1;
    assert(!SelectOriginalObjectiveActivation(local, records, plan));
    local[16] ^= 1;
    local[8] ^= 1;
    assert(!SelectOriginalObjectiveActivation(local, records, plan));
    local[8] ^= 1;
    auto unsupported = records;
    unsupported[28] = 1;
    local[28] = 0;
    assert(!SelectOriginalObjectiveActivation(local, unsupported, plan));

    using blackcoop::SelectOriginalSimpleObjectiveCompletion;
    blackcoop::objective_source::Table table{};
    assert(blackcoop::objective_source::ReadTable(memory, world, 1, 1, table));
    // The no-write branch must match every authored ID, counter and state
    // again after checking Java authority. Do not advance the watermark
    // on scope expiry, table replacement or a difference.
    {
        using blackcoop::ConfirmOriginalObjectiveConvergence;
        for(unsigned mode=0;mode<9;++mode){
            ObjectiveMemory live=memory;
            auto host=records;
            auto expectedTable=table;
            unsigned javaCalls=0,nativeCalls=0,sequence=0;
            if(mode==4)++expectedTable.rows;
            if(mode==5)host.pop_back();
            if(mode==7)host[8]^=1;
            if(mode==8)host[16]^=1;
            const auto javaCurrent=[&](){
                ++javaCalls;
                if(mode==3)live.Write32(rows+8,0);
                return mode!=1;
            };
            const auto nativeCurrent=[&](){
                ++nativeCalls;
                return mode!=2&&(mode!=6||nativeCalls==1);
            };
            if(ConfirmOriginalObjectiveConvergence(live,world,1,1,expectedTable,
                      host,javaCurrent,nativeCurrent))sequence=17;
            assert(sequence==(mode==0?17u:0u));
            assert(javaCalls==(mode==5?0u:1u));
            assert(nativeCalls==(mode==5||mode==1?0u:mode==0||mode==6?2u:1u));
        }
        // An independently captured empty objective table can also agree.
        ObjectiveMemory empty=memory;
        empty.Write32(world+0x934u,0);empty.Write32(data+4u,0);
        blackcoop::objective_source::Table emptyTable{};
        assert(blackcoop::objective_source::ReadTable(empty,world,1,1,emptyTable));
        const auto yes=[](){return true;};
        assert(ConfirmOriginalObjectiveConvergence(empty,world,1,1,emptyTable,
                    std::span<const uint8_t>{},yes,yes));
        std::cout<<"ORIGINAL_GUEST_OBJECTIVE_NATURAL_CONVERGENCE_PASS exact complete snapshot after Java and native authority; no writer; synthetic only\n";
    }
    auto completed = records;
    completed[12] = 3;
    assert(!SelectOriginalSimpleObjectiveCompletion(memory, table, records, completed, plan));
    memory.Write32(descriptors + 0x14, 1);
    assert(SelectOriginalSimpleObjectiveCompletion(memory, table, records, completed, plan));
    assert(plan.ordinal == 0 && plan.selectorLow == 0x04030201 && plan.selectorHigh == 0x88070605);
    assert(!SelectOriginalSimpleObjectiveCompletion(memory, table, local, completed, plan));
    completed[8] ^= 1;
    assert(!SelectOriginalSimpleObjectiveCompletion(memory, table, records, completed, plan));
    completed[8] ^= 1;
    completed[28] = 1;
    assert(!SelectOriginalSimpleObjectiveCompletion(memory, table, records, completed, plan));
    completed[28] = 3;
    memory.Write32(descriptors + 0x14, 0x101);
    assert(!SelectOriginalSimpleObjectiveCompletion(memory, table, records, completed, plan));
    memory.Write32(descriptors + 0x14, 2);
    assert(!SelectOriginalSimpleObjectiveCompletion(memory, table, records, completed, plan));

    // Revalidate the exact prepared target after the final authority query.
    // Mutations model data changed during JNI; no original writer is called.
    {
        using blackcoop::ConfirmOriginalObjectivePreparedState;
        ObjectiveMemory prepared=memory;
        constexpr uint32_t menu=0x40000u,parameter=17u;
        prepared.Write32(0x2D45F0u,menu);
        prepared.Write32(menu+0x21070u,menu+0x20F78u);
        prepared.Write32(descriptors+0x10u,parameter);
        prepared.Write32(descriptors+0x14u,1u);
        blackcoop::OriginalObjectiveActivation selected{};
        assert(SelectOriginalSimpleObjectiveCompletion(prepared,table,records,completed,selected));
        const auto current=[&](){
            return ConfirmOriginalObjectivePreparedState(prepared,world,1,1,table,
                       completed,selected,false,parameter,menu);
        };
        assert(current());
        // Each change independently invalidates the exact prepared call.
        for(const auto at:{rows+4u,rows+8u,rows+20u,descriptors+0x10u,
                           descriptors+0x14u,0x2D45F0u,menu+0x21070u,
                           world+0x5AE4u,world+0x930u}){
            const auto previous=prepared.Read32(at);
            prepared.Write32(at,previous^1u);
            assert(!current());
            prepared.Write32(at,previous);
            assert(current());
        }
        prepared.Write32(rows+8u,0u);
        assert(SelectOriginalObjectiveActivation(
            std::span<const uint8_t>(records),records,selected)==false);
        auto before=records;before[12]=0;
        assert(SelectOriginalObjectiveActivation(before,records,selected));
        assert(ConfirmOriginalObjectivePreparedState(prepared,world,1,1,table,
                   records,selected,true,1u,0u));
        prepared.Write32(descriptors+0x14u,0x201u);
        assert(!ConfirmOriginalObjectivePreparedState(prepared,world,1,1,table,
                   records,selected,true,1u,0u));
        std::cout<<"ORIGINAL_OBJECTIVE_PREPARED_STATE_RECHECK_PASS exact target, local values, writer flags/parameter/menu and scene revalidated; synthetic only\n";
    }

    // Source sampling can omit a legitimate intermediate state even before
    // any transport or guest application. Capture each ordinary synthetic
    // table state independently; do not relax the one-transition selector.
    {
        ObjectiveMemory progression = memory;
        progression.Write32(descriptors + 0x14, 1);
        progression.Write32(rows + 8, 0);
        progression.Write32(rows + 20, 0);
        std::vector<uint8_t> initial, activated, completedFirst, activatedSecond;
        assert(CaptureOriginalObjectiveRecords(progression, world, 1, 1, initial));
        progression.Write32(rows + 8, 1);
        assert(CaptureOriginalObjectiveRecords(progression, world, 1, 1, activated));
        progression.Write32(rows + 8, 3);
        assert(CaptureOriginalObjectiveRecords(progression, world, 1, 1, completedFirst));
        progression.Write32(rows + 20, 1);
        assert(CaptureOriginalObjectiveRecords(progression, world, 1, 1, activatedSecond));

        blackcoop::objective_source::Table progressionTable{};
        assert(blackcoop::objective_source::ReadTable(progression, world, 1, 1, progressionTable));
        blackcoop::OriginalObjectiveActivation step{};
        assert(SelectOriginalObjectiveActivation(initial, activated, step));
        assert(step.ordinal == 0);
        assert(SelectOriginalSimpleObjectiveCompletion(
            progression, progressionTable, activated, completedFirst, step));
        assert(step.ordinal == 0);
        assert(SelectOriginalObjectiveActivation(completedFirst, activatedSecond, step));
        assert(step.ordinal == 1);

        // A skipped capture is not a single authorized change. No writer
        // runs in this fixture, and rejected selections keep the prior plan.
        assert(!SelectOriginalObjectiveActivation(initial, completedFirst, step));
        assert(!SelectOriginalSimpleObjectiveCompletion(
            progression, progressionTable, initial, completedFirst, step));
        assert(!SelectOriginalObjectiveActivation(activated, activatedSecond, step));
        assert(!SelectOriginalSimpleObjectiveCompletion(
            progression, progressionTable, activated, activatedSecond, step));
        assert(step.ordinal == 1);
        std::cout << "ORIGINAL_OBJECTIVE_CAPTURE_SEQUENCE_PASS: ordered synthetic source samples; skipped states rejected; NO_ENGINE_OR_TLS\n";
    }

    assert(!CaptureOriginalObjectiveRecords(memory, world, 1, 0, records));
    memory.Write32(rows + 12, descriptors);
    assert(!CaptureOriginalObjectiveRecords(memory, world, 1, 1, records));
    memory.Write32(rows + 12, descriptors + 24);
    memory.Write32(descriptors + 24, 0x04030201);
    memory.Write32(descriptors + 28, 0x88070605);
    assert(!CaptureOriginalObjectiveRecords(memory, world, 1, 1, records));
    memory.Write32(descriptors + 24, 0x14);
    memory.Write32(descriptors + 28, 0);
    // Roots/addresses unchanged, but an independently re-observed row
    // binding, authored ID, counter or state differs from the first pass.
    // No hybrid record may replace the caller's last accepted snapshot.
    for (const auto at : {rows, descriptors + 28u, rows + 4u, rows + 20u}) {
        ObjectiveMemory changed = memory;
        changed.worldReads = 0;
        changed.changedReadbackAt = at;
        changed.changedReadbackValue = at == rows ? descriptors + 24u :
            at == descriptors + 28u ? 1u : at == rows + 4u ? 65534u : 1u;
        assert(!CaptureOriginalObjectiveRecords(changed, world, 1, 1, records));
        assert(records == expected);
    }
    // A table that really progressed and is consistent on both passes
    // remains eligible. A final root change is still refused.
    ObjectiveMemory progressed = memory;
    progressed.worldReads = 0;
    progressed.Write32(rows + 8, 3);
    auto updated = expected;
    updated[12] = 3;
    assert(CaptureOriginalObjectiveRecords(progressed, world, 1, 1, records));
    assert(records == updated);
    progressed.worldReads = 0;
    progressed.replaceWorldAt = 3;
    progressed.replaceWorldOnReadback = true;
    assert(!CaptureOriginalObjectiveRecords(progressed, world, 1, 1, records));
    assert(records == updated);
    assert(CaptureOriginalObjectiveRecords(memory, world, 1, 1, records));
    assert(records == expected);
    std::cout << "ORIGINAL_OBJECTIVE_ROW_READBACK_PASS: stable addresses with changed binding/ID/counter/state refused, stable progress accepted, final roots checked; synthetic only\n";

    memory.worldReads = 0;
    memory.replaceWorldOnReadback = true;
    assert(!CaptureOriginalObjectiveRecords(memory, world, 1, 1, records));
    assert(records == expected);
    // READY's independent timer can have just fired before COMMIT.
    // No objective attempt while uncommitted; the first signed sample
    // need not wait for the next one-second attestation.
    {
        blackcoop::OriginalHostObjectivePublishCadence cadence;
        assert(!cadence.Take(20,world,1,1,0,1000));
        assert(cadence.Take(20,world,1,1,7,1100));
        assert(!cadence.Take(20,world,1,1,7,1101));
        assert(!cadence.Take(20,world,1,1,0,1500));
        assert(!cadence.Take(20,world,1,1,7,1501)); // transient loss
        assert(!cadence.Take(20,world,1,1,7,2099));
        assert(cadence.Take(20,world,1,1,7,2100));
        assert(!cadence.Take(20,world,1,1,7,2099)); // same-scope rollback
        assert(!cadence.Take(20,world,1,1,7,2100));
        assert(cadence.Take(21,world,1,2,8,2200)); // new qualified stage
        assert(!cadence.Take(21,world,1,2,8,2201));
        assert(cadence.Take(21,world,1,2,9,2300)); // replacement signed epoch
        assert(!cadence.Take(21,world,1,2,0,2400));
        assert(!cadence.Take(21,world,1,2,9,2401));
        assert(cadence.Take(21,world,1,2,9,3300));
        assert(!cadence.Take(21,world,8,2,10,3400));
        std::cout << "ORIGINAL_HOST_OBJECTIVE_FIRST_COMMIT_SAMPLE_PASS: first committed sample independent of READY timer; 1Hz per scope, transient loss and rollback do not restart; synthetic only\n";
    }
    // A genuine local checkpoint observation is a scheduling hint only.
    // Keep the same bounded original-thread cadence and exact scope.
    {
        blackcoop::OriginalHostObjectivePublishCadence cadence;
        cadence.NoteCheckpointAdvance(20,world,1,1,900); // no committed attempt
        assert(!cadence.Take(20,world,1,1,0,950));
        assert(cadence.Take(20,world,1,1,7,1000));
        assert(!cadence.Take(20,world,1,1,7,1250));
        cadence.NoteCheckpointAdvance(20,world,1,1,1260);
        assert(cadence.Take(20,world,1,1,7,1260)); // early, not next 1Hz
        assert(!cadence.Take(20,world,1,1,7,1510)); // one-shot, even failed capture
        cadence.NoteCheckpointAdvance(20,world,1,1,1520);
        cadence.NoteCheckpointAdvance(20,world,1,1,1521);
        assert(cadence.Take(20,world,1,1,7,1521));
        cadence.NoteCheckpointAdvance(20,world,1,1,1522);
        assert(!cadence.Take(20,world,1,1,7,1770));
        assert(cadence.Take(20,world,1,1,7,1771)); // exact minimum
        assert(!cadence.Take(20,world,1,1,7,2021));
        // Scope mismatches and rollbacks cannot accelerate the read.
        cadence.NoteCheckpointAdvance(21,world,1,1,2030);
        cadence.NoteCheckpointAdvance(20,world+4,1,1,2031);
        cadence.NoteCheckpointAdvance(20,world,2,1,2032);
        cadence.NoteCheckpointAdvance(20,world,1,2,2033);
        cadence.NoteCheckpointAdvance(20,world,1,1,1770);
        assert(!cadence.Take(20,world,1,1,7,2034));
        cadence.NoteCheckpointAdvance(20,world,1,1,2040);
        assert(!cadence.Take(20,world,1,1,0,2041)); // observed COMMIT loss
        assert(!cadence.Take(20,world,1,1,7,2042));
        cadence.NoteCheckpointAdvance(20,world,1,1,2100);
        assert(!cadence.Take(20,world,1,1,7,2099)); // future hint discarded
        assert(!cadence.Take(20,world,1,1,7,2101));
        cadence.NoteCheckpointAdvance(20,world,1,1,2200);
        assert(!cadence.Take(20,world,1,1,7,1770)); // clock rollback
        assert(!cadence.Take(20,world,1,1,7,2201));
        assert(cadence.Take(20,world,1,1,7,2771)); // ordinary periodic recovery
        cadence.NoteCheckpointAdvance(20,world,1,1,2800);
        assert(cadence.Take(20,world,1,1,8,2801)); // replacement epoch first sample
        assert(!cadence.Take(20,world,1,1,8,3051)); // hint not carried
        assert(cadence.Take(20,world,1,1,8,3801));
        std::cout<<"ORIGINAL_HOST_OBJECTIVE_CHECKPOINT_REFRESH_PASS one-shot early capture, 250ms minimum, scope/clock/COMMIT loss isolation and ordinary periodic recovery; synthetic only\n";
    }
    // Combat and checkpoint hints share exactly one budget; ordinary
    // 1Hz refresh and source scope remain unchanged.
    {
        blackcoop::OriginalHostObjectivePublishCadence cadence;
        auto take=[&](uint64_t at){return cadence.Take(20,world,1,1,7,at);};
        auto defeat=[&](uint64_t at){cadence.NoteNpcDefeat(20,world,1,1,at);};
        defeat(950);assert(take(1000));
        assert(!take(1250)); // pre-commit hint was not retained
        defeat(1260);assert(take(1260));
        assert(!take(1510)); // consumed once
        defeat(1520);cadence.NoteCheckpointAdvance(20,world,1,1,1521);
        assert(take(1521));
        cadence.NoteCheckpointAdvance(20,world,1,1,1522);defeat(1523);
        assert(!take(1770));assert(take(1771));
        assert(!take(2021)); // no second queued hint
        cadence.NoteNpcDefeat(21,world,1,1,2030);
        cadence.NoteNpcDefeat(20,world+4,1,1,2031);
        cadence.NoteNpcDefeat(20,world,2,1,2032);
        cadence.NoteNpcDefeat(20,world,1,2,2033);
        defeat(1770);assert(!take(2034));
        defeat(2040);assert(!cadence.Take(20,world,1,1,0,2041));
        assert(!take(2042));
        defeat(2100);assert(!take(2099));assert(!take(2101));
        defeat(2200);assert(!take(1770));assert(!take(2201));
        assert(take(2771)); // ordinary periodic recovery
        defeat(2800);assert(cadence.Take(20,world,1,1,8,2801));
        assert(!cadence.Take(20,world,1,1,8,3051));
        assert(cadence.Take(20,world,1,1,8,3801));
        std::cout<<"ORIGINAL_HOST_OBJECTIVE_NPC_DEFEAT_REFRESH_PASS shared checkpoint/combat one-shot 250ms minimum, scope isolation and ordinary cadence; synthetic only\n";
    }
    // Accepted host part-depletion observations share the existing hint
    // and are additionally constrained to the event's captured signed epoch.
    {
        blackcoop::OriginalHostObjectivePublishCadence cadence;
        auto take=[&](uint64_t at){return cadence.Take(20,world,1,1,7,at);};
        auto prop=[&](uint64_t at){cadence.NotePropDepletion(20,world,1,1,7,at);};
        prop(950);assert(take(1000));
        assert(!take(1250)); // no committed attempt when the hint arrived
        cadence.NotePropDepletion(20,world,1,1,0,1251);
        cadence.NotePropDepletion(20,world,1,1,-1,1252);
        cadence.NotePropDepletion(20,world,1,1,6,1253);
        cadence.NotePropDepletion(20,world,1,1,8,1254);
        cadence.NotePropDepletion(21,world,1,1,7,1255);
        cadence.NotePropDepletion(20,world+4,1,1,7,1256);
        cadence.NotePropDepletion(20,world,2,1,7,1257);
        cadence.NotePropDepletion(20,world,1,2,7,1258);
        prop(999);assert(!take(1259));
        prop(1260);assert(take(1260));
        assert(!take(1510)); // single use, even after a failed read
        prop(1511);cadence.NoteNpcDefeat(20,world,1,1,1512);
        cadence.NoteCheckpointAdvance(20,world,1,1,1513);
        assert(take(1513));assert(!take(1763));
        prop(1764);prop(1765);
        assert(take(1765));assert(!take(2015));
        prop(2020);assert(!cadence.Take(20,world,1,1,0,2021));
        assert(!take(2022)); // observed COMMIT loss discards hint
        prop(2100);assert(!take(2099));assert(!take(2101)); // future hint
        prop(2200);assert(!take(1764));assert(!take(2201)); // rollback
        assert(take(2765));
        prop(2800);
        assert(cadence.Take(20,world,1,1,8,2801));
        cadence.NotePropDepletion(20,world,1,1,7,3051);
        assert(!cadence.Take(20,world,1,1,8,3051)); // retired event
        cadence.NotePropDepletion(20,world,1,1,8,3052);
        assert(cadence.Take(20,world,1,1,8,3052));
        assert(!cadence.Take(20,world,1,1,8,3302));
        assert(cadence.Take(20,world,1,1,8,4052));
        // Exact 249/250 boundary across all three hint kinds.
        cadence.NotePropDepletion(20,world,1,1,8,4053);
        assert(!cadence.Take(20,world,1,1,8,4301));
        assert(cadence.Take(20,world,1,1,8,4302));
        assert(!cadence.Take(20,world,1,1,8,4552));
        std::cout<<"ORIGINAL_HOST_OBJECTIVE_PROP_DEPLETION_REFRESH_PASS accepted event epoch, shared bounded hint and retired scope isolation; synthetic only\n";
    }
    // Final native record readback can detect a change during JNI array
    // setup. No Java offer occurred: permit exactly one fresh early read,
    // without changing the original hint's age or 250ms attempt floor.
    {
        using blackcoop::OriginalHostObjectivePublishCadence;
        OriginalHostObjectivePublishCadence cadence;
        auto take=[&](uint64_t now){return cadence.Take(20,world,1,1,7,now);};
        auto retry=[&](uint64_t at,uint64_t now){
            return cadence.ResampleAfterUnstableRead(20,world,1,1,7,at,now);
        };
        assert(take(1000));assert(!retry(1000,1001)); // periodic
        cadence.NoteCheckpointAdvance(20,world,1,1,1260);
        assert(take(1260));
        assert(!cadence.ResampleAfterUnstableRead(21,world,1,1,7,1260,1261));
        assert(!cadence.ResampleAfterUnstableRead(20,world,1,1,8,1260,1261));
        assert(!retry(1259,1261));
        assert(retry(1260,1261));assert(!retry(1260,1262));
        assert(!take(1509));assert(take(1510));assert(!retry(1510,1511));
        assert(!take(1760));assert(take(2510)); // normal periodic recovery
        // A later real gameplay hint can independently accelerate a read.
        cadence.NoteNpcDefeat(20,world,1,1,2760);assert(take(2760));
        cadence.NotePropDepletion(20,world,1,1,7,2761);
        assert(!retry(2760,2762));assert(take(3010));
        assert(retry(3010,3011));assert(take(3260));assert(!retry(3260,3261));
        // Replacement epoch or loss of COMMIT cannot inherit the retry.
        cadence.NoteNpcDefeat(20,world,1,1,3510);assert(take(3510));
        assert(retry(3510,3511));
        assert(!cadence.Take(20,world,1,1,0,3512));
        assert(!take(3760));
        assert(cadence.Take(20,world,1,1,8,3761));
        assert(!cadence.Take(20,world,1,1,8,4011));
        // Test exact original hint age, not a refreshed retry timestamp.
        for(uint64_t age:{1000u,1001u}){
            OriginalHostObjectivePublishCadence deadline;
            assert(deadline.Take(20,world,1,1,7,1000));
            deadline.NoteCheckpointAdvance(20,world,1,1,1001);
            assert(deadline.Take(20,world,1,1,7,1751));
            assert(deadline.ResampleAfterUnstableRead(20,world,1,1,7,1751,1001+age)==(age==1000));
            assert(deadline.Take(20,world,1,1,7,1001+age)==(age==1000));
        }
        OriginalHostObjectivePublishCadence rollback;
        assert(rollback.Take(20,world,1,1,7,1000));
        rollback.NoteNpcDefeat(20,world,1,1,1250);
        assert(rollback.Take(20,world,1,1,7,1250));
        assert(!rollback.ResampleAfterUnstableRead(20,world,1,1,7,1250,1249));
        assert(!rollback.Take(20,world,1,1,7,1500));
        std::cout<<"ORIGINAL_HOST_OBJECTIVE_UNSTABLE_READ_RESAMPLE_PASS one fresh early read only after native final mismatch, original 1000ms hint age and 250ms minimum, scope/clock/COMMIT loss and periodic recovery; synthetic only\n";
    }
    std::cout << "ORIGINAL_OBJECTIVE_SOURCE_PASS\n";
}
