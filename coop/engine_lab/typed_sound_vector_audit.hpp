// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <cstdint>
#include <mutex>
#include <thread>
namespace typed_sound_vector {
inline constexpr unsigned kUnknownCallerGroups=66; // 0 unreadable, 1 unmapped, 2..65 private census ordinals
enum class Kind : unsigned { Unknown=0, Vector84=1, Vector144=2, Vector14C=3, Pool12=4 };
enum class Op : unsigned { Acquire, Publish, WordClear, RecordClear, FullWordClear, TimedWordClear };
enum Reason : unsigned {
    Epoch=1, SlotBound=2, Resource=3, OwnerRecordBound=4, Read=5,
    Pair=6, Flags=7, MissingRelease=8, OwnerMismatch=9, RecordValue=10,
    MissingPublication=11, MissingWordClear=12, UnknownOwner=13, Bound=14,
    UnprovenRetirement=15
};
struct Event {
    unsigned site=0; Op op=Op::Acquire; Kind kind=Kind::Unknown;
    uint32_t root=0,owner=0,record=0,slot=0;
    uint32_t callerReturn=0; unsigned callerGroup=0; // local only, never owner identity
};
struct Stats {
    unsigned initialized=0,unknownAcquired=0,rejected=0,ambiguous=0;
    unsigned readFailures=0,resourceChanges=0,modelFree=0,unknownHeld=0;
    unsigned releaseThenDifferentOwnerAddress=0,crossKindReuse=0,lastSite=0,lastReason=0;
    unsigned unknownWordCleared=0,typedWordClearWithoutOwner=0,untrackedWordCleared=0,quarantinedSlots=0;
    std::array<unsigned,5> acquired{},published{},wordCleared{},retired{};
    std::array<unsigned,kUnknownCallerGroups> unknownByCaller{},heldByCaller{},quarantinedByCaller{};
};
class Audit {
    enum State : unsigned { Free, Reserved, Published, Clearing, Unattributed, Quarantined };
    struct Slot {
        State state=Free; Kind kind=Kind::Unknown,lastKind=Kind::Unknown;
        unsigned owner=0,lastOwner=0; uint32_t record=0;
        bool unknownReservation=false; unsigned callerGroup=0;
    };
    struct Owner { Kind kind=Kind::Unknown; uint32_t address=0; };
    struct Pending {
        bool active=false; Event event{}; uint32_t before=0;
        unsigned index=37,owner=0; std::thread::id thread{};
    };
    std::mutex mutex_;
    Stats stats_{};
    uint32_t root_=0,manager_=0;
    unsigned epoch_=0,ownersUsed_=0,events_=0;
    bool ready_=false;
    std::array<Slot,37> slots_{};
    std::array<std::array<uint32_t,3>,37> resources_{};
    std::array<Owner,16> owners_{};
    Pending pending_{};
    void Fail(unsigned site,Reason reason) {
        ++stats_.rejected; stats_.lastSite=site; stats_.lastReason=reason;
    }
    template<class IO> bool R32(IO& io,uint32_t at,uint32_t& value) {
        if(io.Read32(at,value)) return true;
        ++stats_.readFailures; return false;
    }
    template<class IO> bool Word(IO& io,uint32_t at,uint32_t& value) {
        uint8_t low=0,high=0;
        if(!io.Read8(at,low)||!io.Read8(at+1,high)) { ++stats_.readFailures; return false; }
        value=low|(uint32_t(high)<<8); return true;
    }
    unsigned OwnerId(Kind kind,uint32_t address) {
        for(unsigned i=0;i<ownersUsed_;++i)
            if(owners_[i].kind==kind && owners_[i].address==address) return i+1;
        if(ownersUsed_==owners_.size()) return 0;
        owners_[ownersUsed_++]={kind,address}; return ownersUsed_;
    }
    template<class IO> bool RecordBound(IO& io,const Event& e) {
        if(!e.owner || e.owner>UINT32_MAX-0x1330u || e.kind==Kind::Unknown) return false;
        uint32_t offset=0,count=0,stride=4;
        switch(e.kind) {
        case Kind::Vector84: offset=0x84; count=28; break;
        case Kind::Vector144: offset=0x144; count=2; break;
        case Kind::Vector14C: offset=0x14C; count=2; break;
        case Kind::Pool12:
            offset=0x284; stride=12;
            if(!R32(io,e.owner+0x344,count)||count>16) return false;
            break;
        default: return false;
        }
        if(e.record<e.owner+offset) return false;
        const uint32_t delta=e.record-e.owner-offset;
        return delta%stride==0 && delta/stride<count;
    }
public:
    void Begin(unsigned epoch,uint32_t root,uint32_t manager) {
        std::lock_guard<std::mutex> lock(mutex_);
        epoch_=epoch; root_=root; manager_=manager; ready_=false;
        slots_={}; owners_={}; ownersUsed_=0; pending_={};
    }
    template<class IO> void Initialized(bool valid,IO& io) {
        std::lock_guard<std::mutex> lock(mutex_);
        if(!valid || !epoch_ || !root_ || root_>UINT32_MAX-0xD3F8u ||
           manager_!=root_+0xB308u) { Fail(0,Epoch); return; }
        for(unsigned i=0;i<37;++i) {
            uint32_t flags=0;
            if(!Word(io,manager_+0x1230+i*0x54,flags) || flags) {
                Fail(0,Flags); return;
            }
            for(unsigned role=0;role<3;++role)
                if(!R32(io,manager_+0x1238+i*0x54+role*4,resources_[i][role]) ||
                   !resources_[i][role]) { Fail(0,Resource); return; }
        }
        ++stats_.initialized; ready_=true;
    }
    template<class IO> void Observe(Event e,unsigned phase,IO& io) {
        std::lock_guard<std::mutex> lock(mutex_);
        if(++events_>2048 || !ready_ || e.root!=root_) { Fail(e.site,Epoch); return; }
        const uint32_t first=manager_+0x1200;
        if(e.slot<first || (e.slot-first)%0x54 || (e.slot-first)/0x54>=37) {
            Fail(e.site,SlotBound); return;
        }
        const unsigned index=(e.slot-first)/0x54;
        for(unsigned role=0;role<3;++role) {
            uint32_t value=0;
            if(!R32(io,e.slot+0x38+role*4,value)) { Fail(e.site,Read); return; }
            if(value!=resources_[index][role]) {
                ++stats_.resourceChanges; ready_=false; Fail(e.site,Resource); return;
            }
        }
        const bool unknown=e.kind==Kind::Unknown;
        if(e.callerGroup>=kUnknownCallerGroups ||
           (e.callerReturn==0)!=(e.callerGroup==0) ||
           ((e.callerReturn||e.callerGroup)&&(!unknown||e.op!=Op::Acquire))) {
            Fail(e.site,UnknownOwner); return;
        }
        const bool ownerlessClear=e.op==Op::FullWordClear || e.op==Op::TimedWordClear;
        if(ownerlessClear && (!unknown || e.owner || e.record)) { Fail(e.site,UnknownOwner); return; }
        unsigned owner=0;
        if(!unknown) {
            if(!RecordBound(io,e)) { Fail(e.site,OwnerRecordBound); return; }
            owner=OwnerId(e.kind,e.owner);
            if(!owner) { Fail(e.site,Bound); return; }
        } else if(e.op!=Op::Acquire && !ownerlessClear) { Fail(e.site,UnknownOwner); return; }
        uint32_t value=0;
        if(e.op==Op::Acquire || e.op==Op::WordClear || ownerlessClear) {
            if(!Word(io,e.slot+0x30,value)) { Fail(e.site,Read); return; }
        } else if(!R32(io,e.record,value)) { Fail(e.site,Read); return; }
        if(!phase) {
            if(pending_.active) { ++stats_.ambiguous; pending_={}; Fail(e.site,Pair); return; }
            // A named vector clear is accepted only with its current slot record.
            if(e.op==Op::WordClear) {
                uint32_t target=0;
                if(!R32(io,e.record,target)||target!=e.slot) { Fail(e.site,RecordValue); return; }
            }
            pending_={true,e,value,index,owner,std::this_thread::get_id()};
            return;
        }
        const auto before=pending_; pending_={};
        if(!before.active || before.index!=index || before.owner!=owner ||
           before.event.site!=e.site || before.event.kind!=e.kind ||
           before.event.op!=e.op || before.event.record!=e.record ||
           before.event.callerReturn!=e.callerReturn || before.event.callerGroup!=e.callerGroup ||
           before.thread!=std::this_thread::get_id()) {
            ++stats_.ambiguous; Fail(e.site,Pair); return;
        }
        auto& slot=slots_[index];
        const unsigned kind=unsigned(e.kind);
        if(ownerlessClear) {
            const uint32_t expected=e.op==Op::FullWordClear?0u:(before.before&0xFFFCu);
            if(value!=expected) { Fail(e.site,Flags); return; }
            if(!(before.before&1u) || slot.state==Quarantined) return;
            // The original word changed, but no matching owner-record clear was
            // observed. Never turn this into Free or an attributed retirement.
            if(slot.state==Unattributed) ++stats_.unknownWordCleared;
            else if(slot.state==Free) ++stats_.untrackedWordCleared;
            else ++stats_.typedWordClearWithoutOwner;
            slot.state=Quarantined;
            return;
        }
        if(slot.state==Quarantined) { Fail(e.site,UnprovenRetirement); return; }
        if(e.op==Op::Acquire) {
            if((before.before&1u) || value!=(before.before|1u)) { Fail(e.site,Flags); return; }
            if(slot.state!=Free) { Fail(e.site,MissingRelease); return; }
            if(!unknown && slot.lastOwner) {
                // OwnerId includes the record kind for typed matching, not human identity.
                // A different kind at the same address is not a different owner address.
                if(owners_[slot.lastOwner-1].address!=e.owner)
                    ++stats_.releaseThenDifferentOwnerAddress;
                if(slot.lastKind!=e.kind) ++stats_.crossKindReuse;
            }
            slot.state=unknown?Unattributed:Reserved;
            slot.kind=e.kind; slot.owner=owner; slot.record=e.record;
            slot.unknownReservation=unknown; slot.callerGroup=e.callerGroup;
            if(unknown) { ++stats_.unknownAcquired; ++stats_.unknownByCaller[e.callerGroup]; }
            else ++stats_.acquired[kind];
            return;
        }
        if(slot.kind!=e.kind || slot.owner!=owner || slot.record!=e.record) {
            Fail(e.site,OwnerMismatch); return;
        }
        if(e.op==Op::Publish) {
            if(slot.state!=Reserved) { Fail(e.site,MissingPublication); return; }
            if(before.before || value!=e.slot) { Fail(e.site,RecordValue); return; }
            slot.state=Published; ++stats_.published[kind];
        } else if(e.op==Op::WordClear) {
            if(slot.state!=Published) { Fail(e.site,MissingPublication); return; }
            if(!(before.before&1u) || value) { Fail(e.site,Flags); return; }
            slot.state=Clearing; ++stats_.wordCleared[kind];
        } else if(e.op==Op::RecordClear) {
            if(slot.state!=Clearing) { Fail(e.site,MissingWordClear); return; }
            if(before.before!=e.slot || value) { Fail(e.site,RecordValue); return; }
            slot.state=Free; slot.lastOwner=owner; slot.lastKind=e.kind;
            ++stats_.retired[kind];
        }
    }
    Stats Snapshot() {
        std::lock_guard<std::mutex> lock(mutex_);
        auto result=stats_;
        for(const auto& slot:slots_) {
            result.modelFree+=ready_ && slot.state==Free;
            result.unknownHeld+=slot.state==Unattributed;
            result.quarantinedSlots+=slot.state==Quarantined;
            if(slot.unknownReservation) {
                result.heldByCaller[slot.callerGroup]+=slot.state==Unattributed;
                result.quarantinedByCaller[slot.callerGroup]+=slot.state==Quarantined;
            }
        }
        return result;
    }
};
}
