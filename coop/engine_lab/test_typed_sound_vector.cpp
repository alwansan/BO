// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "typed_sound_vector_audit.hpp"
#include <cassert>
#include <cstdio>
#include <unordered_map>
using namespace typed_sound_vector;
struct IO {
    std::unordered_map<uint32_t,uint32_t> data;
    bool Read32(uint32_t at,uint32_t& value) {
        auto i=data.find(at); if(i==data.end()) return false;
        value=i->second; return true;
    }
    bool Read8(uint32_t at,uint8_t& value) {
        uint32_t word=0; if(!Read32(at&~3u,word)) return false;
        value=uint8_t(word>>((at&3u)*8)); return true;
    }
};
int main() {
    constexpr uint32_t root=0x10000,manager=root+0xB308,slot=manager+0x1200;
    constexpr uint32_t owner=0x50000,pool=0x80000,record=owner+0x84,poolRecord=pool+0x284;
    IO io;
    for(unsigned i=0;i<37;++i) {
        io.data[slot+i*0x54+0x30]=0;
        for(unsigned role=0;role<3;++role)
            io.data[slot+i*0x54+0x38+role*4]=0x90000+role*0x1000+i*4;
    }
    io.data[record]=0; io.data[record+4]=0;
    io.data[pool+0x344]=4; io.data[poolRecord]=0;
    Audit audit; audit.Begin(1,root,manager); audit.Initialized(true,io);
    auto pair=[&](Event e,uint32_t before,uint32_t after) {
        const bool word=e.op==Op::Acquire||e.op==Op::WordClear||
            e.op==Op::FullWordClear||e.op==Op::TimedWordClear;
        const uint32_t at=word?e.slot+0x30:e.record;
        io.data[at]=before; audit.Observe(e,0,io);
        io.data[at]=after; audit.Observe(e,1,io);
    };
    auto vectorEvent=[&](Op op) { return Event{1,op,Kind::Vector84,root,owner,record,slot}; };
    auto poolEvent=[&](Op op) { return Event{2,op,Kind::Pool12,root,pool,poolRecord,slot}; };
    pair(vectorEvent(Op::Acquire),0,1);
    pair(vectorEvent(Op::Publish),0,slot);
    // A clear endpoint alone cannot drop the old typed owner.
    pair(poolEvent(Op::Acquire),0,1);
    assert(audit.Snapshot().lastReason==MissingRelease);
    assert(audit.Snapshot().retired[1]==0);
    pair(vectorEvent(Op::WordClear),1,0);
    // Word clear without original owner-record clear is not reusable.
    pair(poolEvent(Op::Acquire),0,1);
    assert(audit.Snapshot().lastReason==MissingRelease);
    io.data[slot+0x30]=0;
    pair(vectorEvent(Op::RecordClear),slot,0);
    pair(poolEvent(Op::Acquire),0,1);
    pair(poolEvent(Op::Publish),0,slot);
    auto s=audit.Snapshot();
    assert(s.acquired[1]==1 && s.published[1]==1 && s.wordCleared[1]==1 && s.retired[1]==1);
    assert(s.acquired[4]==1 && s.published[4]==1 && s.crossKindReuse==1);
    assert(s.releaseThenDifferentOwnerAddress==1 && !s.readFailures && !s.ambiguous);
    // Reusing a slot across kinds at the SAME owner address is not new-owner evidence.
    // Changing the address without changing kind counts independently.
    const uint32_t third=slot+2*0x54, secondOwner=0x60000;
    auto transact=[&](Kind kind,uint32_t address,uint32_t rec,bool retire) {
        auto ev=[&](Op op) { return Event{7,op,kind,root,address,rec,third}; };
        pair(ev(Op::Acquire),0,1);
        pair(ev(Op::Publish),0,third);
        if(retire) {
            pair(ev(Op::WordClear),1,0);
            pair(ev(Op::RecordClear),third,0);
        }
    };
    transact(Kind::Vector84,owner,record,true);
    transact(Kind::Vector144,owner,owner+0x144,true);
    s=audit.Snapshot();
    assert(s.releaseThenDifferentOwnerAddress==1 && s.crossKindReuse==2);
    transact(Kind::Vector144,secondOwner,secondOwner+0x144,false);
    s=audit.Snapshot();
    assert(s.releaseThenDifferentOwnerAddress==2 && s.crossKindReuse==2);
    // An unattributed helper reservation is never erased by a named vector clear.
    const uint32_t other=slot+0x54;
    pair({3,Op::Acquire,Kind::Unknown,root,0,0,other,0x123456,2},0,1);
    assert(audit.Snapshot().unknownByCaller[2]==1 && audit.Snapshot().heldByCaller[2]==1);
    io.data[record+4]=other;
    pair({4,Op::WordClear,Kind::Vector84,root,owner,record+4,other},1,0);
    assert(audit.Snapshot().lastReason==OwnerMismatch);
    pair({5,Op::Acquire,Kind::Pool12,root,pool,poolRecord+12,other},0,1);
    assert(audit.Snapshot().lastReason==MissingRelease);
    assert(audit.Snapshot().unknownHeld==1);
    // Exact ownerless clear is distinct from a missing observation, but cannot retire a record.
    const auto beforeClear=audit.Snapshot();
    pair({0xBA65D,Op::FullWordClear,Kind::Unknown,root,0,0,other},1,0);
    s=audit.Snapshot();
    assert(s.unknownHeld==0 && s.unknownWordCleared==1 && s.quarantinedSlots==1);
    assert(s.heldByCaller[2]==0 && s.quarantinedByCaller[2]==1 && s.unknownByCaller[2]==1);
    assert(s.modelFree==beforeClear.modelFree && s.retired==beforeClear.retired);
    pair({5,Op::Acquire,Kind::Pool12,root,pool,poolRecord+12,other},0,1);
    assert(audit.Snapshot().lastReason==UnprovenRetirement);
    // A timed original word clear on an attributed slot cannot masquerade as its owner release.
    pair({0xB9C4E,Op::TimedWordClear,Kind::Unknown,root,0,0,third},0xA7,0xA4);
    s=audit.Snapshot();
    assert(s.typedWordClearWithoutOwner==1 && s.quarantinedSlots==2);
    pair({7,Op::RecordClear,Kind::Vector144,root,secondOwner,secondOwner+0x144,third},third,0);
    assert(audit.Snapshot().lastReason==UnprovenRetirement);
    // A reserved word unknown to the model is never counted as an available slot.
    const uint32_t fourth=slot+3*0x54;
    pair({0xBBBCD,Op::FullWordClear,Kind::Unknown,root,0,0,fourth},1,1);
    assert(audit.Snapshot().lastReason==Flags && audit.Snapshot().quarantinedSlots==2);
    pair({0xBBBCD,Op::FullWordClear,Kind::Unknown,root,0,0,fourth},1,0);
    s=audit.Snapshot();
    assert(s.untrackedWordCleared==1 && s.quarantinedSlots==3);
    assert(s.retired==beforeClear.retired && s.crossKindReuse==beforeClear.crossKindReuse);
    // Different unknown caller addresses in the same unmapped group cannot pair.
    const uint32_t fifth=slot+4*0x54;
    Event missing{8,Op::Acquire,Kind::Unknown,root,0,0,fifth,0x111111,1};
    io.data[fifth+0x30]=0; audit.Observe(missing,0,io);
    missing.callerReturn=0x222222;
    io.data[fifth+0x30]=1; audit.Observe(missing,1,io);
    assert(audit.Snapshot().lastReason==Pair && audit.Snapshot().unknownByCaller[1]==0);
    pair(missing,0,1);
    assert(audit.Snapshot().unknownByCaller[1]==1 && audit.Snapshot().heldByCaller[1]==1);
    pair({9,Op::Acquire,Kind::Unknown,root,0,0,slot+5*0x54},0,1);
    assert(audit.Snapshot().unknownByCaller[0]==1 && audit.Snapshot().heldByCaller[0]==1);
    std::puts("TYPED_SOUND_UNKNOWN_CALLER_GROUPS_PASS");
    // +4 is a valid vector word but is not a 12-byte pool record.
    pair({6,Op::Publish,Kind::Pool12,root,pool,poolRecord+4,slot},0,slot);
    assert(audit.Snapshot().lastReason==OwnerRecordBound);
    // In-place resource identity change invalidates the epoch, never fabricates life.
    io.data[slot+0x38]++;
    pair(poolEvent(Op::WordClear),1,0);
    assert(audit.Snapshot().resourceChanges==1 && audit.Snapshot().modelFree==0);
    std::puts("TYPED_SOUND_VECTOR_AUDIT_PASS");
}
