// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <cstdint>
#include <mutex>
#include <thread>
namespace sound_transition {
constexpr unsigned Helper=0xBA6DC, Reserve=0x1525A3, Publish=0x1523C2;
constexpr unsigned Detach=0x14158C, Release=0x148197, Clear=0x14819E, Scan=0x152390;
constexpr unsigned ResetDetach=0x141800, FullClear=0xBBBCD, OtherFullClear=0xBA65D;
constexpr unsigned TimedClear=0xB9C4E;
enum Reason : unsigned {
    InvalidInitialization=1, EpochOrRoot=2, OwnerBound=3, RecordBound=4,
    ReadFailure=5, OutsideSlots=6, ResourceIdentity=7, MissingOwner=8,
    RowBound=9, RowRecordMissing=10, PendingOverlap=11, PairMismatch=12,
    StateGap=13, BeforeAlreadyReserved=14, MutationMismatch=15,
    BeforeRecordNonempty=16, OwnerMismatch=17
};
struct Counts {
    unsigned initialized=0, capacitySamples=0, requestedMax=0, unreservedHintMax=0;
    unsigned helperReserved=0, helperUnowned=0, ownedReserved=0, published=0;
    unsigned detached=0, released=0, recordCleared=0, chainComplete=0;
    unsigned rejected=0, ambiguous=0, readFailed=0, resourceChanged=0;
    unsigned fullWordClears=0, helperReservationClears=0, ownedUnattributedClears=0;
    unsigned timedClears=0,timedHelperClears=0,timedOwnedUnattributedClears=0;
    unsigned lastRejectedSite=0,lastRejectedReason=0;
};
class Audit {
    struct Slot { unsigned owner=0,state=0; uint32_t record=0; };
    struct Owner { uint32_t pool=0; };
    struct Pending {
        unsigned site=0,index=37,owner=0; uint32_t slot=0,record=0,before=0;
        std::thread::id thread{};
    };
    std::mutex mutex_;
    Counts counts_{};
    uint32_t root_=0,manager_=0;
    unsigned epoch_=0,ownerCount_=0,events_=0;
    bool ready_=false;
    std::array<std::array<uint32_t,3>,37> resources_{};
    std::array<Slot,37> slots_{};
    std::array<Owner,8> owners_{};
    Pending pending_{};
    void Reject(unsigned site,Reason reason) {
        ++counts_.rejected;
        counts_.lastRejectedSite=site; counts_.lastRejectedReason=reason;
    }
    unsigned OwnerFor(uint32_t pool) {
        if(!pool || pool>UINT32_MAX-0x1330u) return 0;
        for(unsigned i=0;i<ownerCount_;++i) if(owners_[i].pool==pool) return i+1;
        if(ownerCount_==owners_.size()) return 0;
        owners_[ownerCount_++].pool=pool; return ownerCount_;
    }
    template<class IO> bool Read(IO& io,uint32_t at,uint32_t& value) {
        if(io.Read32(at,value)) return true;
        ++counts_.readFailed; return false;
    }
    template<class IO> bool Word(IO& io,uint32_t at,uint32_t& value) {
        uint8_t low=0,high=0;
        if(!io.Read8(at,low)||!io.Read8(at+1,high)) { ++counts_.readFailed; return false; }
        value=low|(uint32_t(high)<<8); return true;
    }
    template<class IO> bool Resources(IO& io,unsigned index,uint32_t slot) {
        for(unsigned role=0;role<3;++role) {
            uint32_t value=0;
            if(!Read(io,slot+0x38+4*role,value)) return false;
            if(value!=resources_[index][role]) { ++counts_.resourceChanged; ready_=false; return false; }
        }
        return true;
    }
    template<class IO> bool Record(IO& io,uint32_t pool,uint32_t record) {
        uint32_t count=0;
        if(!Read(io,pool+0x344,count)||count>16 || record<pool+0x284) return false;
        const auto offset=record-(pool+0x284);
        return offset%12==0 && offset/12<count;
    }
public:
    void Begin(unsigned epoch,uint32_t root,uint32_t manager) {
        std::lock_guard<std::mutex> lock(mutex_);
        ready_=false; root_=root; manager_=manager; epoch_=epoch;
        ownerCount_=0; slots_={}; owners_={}; pending_={};
    }
    template<class IO> void Initialized(bool complete,IO& io) {
        std::lock_guard<std::mutex> lock(mutex_);
        if(!complete || !epoch_ || !root_ || root_>UINT32_MAX-0xD3F8u ||
           manager_!=root_+0xB308u) { Reject(0,InvalidInitialization); return; }
        for(unsigned i=0;i<37;++i)
            for(unsigned role=0;role<3;++role)
                if(!Read(io,manager_+0x1238+i*0x54+4*role,resources_[i][role]) ||
                   !resources_[i][role]) { Reject(0,InvalidInitialization); return; }
        ready_=true; ++counts_.initialized;
    }
    template<class IO> void Observe(unsigned site,unsigned phase,uint32_t root,
          uint32_t pool,uint32_t slot,uint32_t record,uint32_t row,IO& io) {
        std::lock_guard<std::mutex> lock(mutex_);
        if(++events_>1024 || !ready_ || root!=root_) {
            Reject(site,EpochOrRoot); ready_=false; return;
        }
        if(site==Scan) {
            if(phase) return;
            if(!OwnerFor(pool)) { Reject(site,OwnerBound); return; }
            uint32_t count=0,free=0;
            if(!Read(io,pool+0x344,count)||count>16) { Reject(site,RecordBound); return; }
            for(unsigned i=0;i<37;++i) {
                uint32_t flags=0;
                if(!Word(io,manager_+0x1230+i*0x54,flags)) { Reject(site,ReadFailure); return; }
                free+=(flags&1u)==0;
            }
            ++counts_.capacitySamples;
            if(count>counts_.requestedMax) counts_.requestedMax=count;
            if(free>counts_.unreservedHintMax) counts_.unreservedHintMax=free;
            return; // Unreserved hint, never availability/factory authorization.
        }
        const uint32_t first=manager_+0x1200;
        if(slot<first || (slot-first)%0x54 || (slot-first)/0x54>=37) {
            Reject(site,OutsideSlots); return;
        }
        const unsigned index=(slot-first)/0x54;
        if(!Resources(io,index,slot)) { Reject(site,ResourceIdentity); return; }
        auto& state=slots_[index];
        unsigned owner=0;
        if(site==Helper || site==FullClear || site==OtherFullClear || site==TimedClear) {
            /* No verified caller owner; never invent one. */
        }
        else if(site==Detach || site==ResetDetach) {
            owner=state.owner;
            if(!owner) { Reject(site,MissingOwner); return; }
            pool=owners_[owner-1].pool;
            if(row<pool+0x360 || (row-pool-0x360)%0x290 ||
               (row-pool-0x360)/0x290>=6) { Reject(site,RowBound); return; }
            uint32_t table=0,count=0; bool found=false;
            if(!Read(io,row+0x64,table)||!Read(io,row+0x68,count)||count>16 ||
               table>UINT32_MAX-16*12) { Reject(site,RowBound); return; }
            for(unsigned i=0;i<count;++i) {
                uint32_t target=0;
                if(!Read(io,table+i*12,target)) { Reject(site,ReadFailure); return; }
                if(table+i*12==state.record && target==slot) found=true;
            }
            if(!found) { Reject(site,RowRecordMissing); return; }
            record=state.record;
        } else {
            owner=OwnerFor(pool);
            if(!owner || !Record(io,pool,record)) { Reject(site,RecordBound); return; }
        }
        uint32_t value=0;
        if(site==Publish || site==Clear) {
            if(!Read(io,record,value)) { Reject(site,ReadFailure); return; }
        } else if(!Word(io,slot+0x30,value)) { Reject(site,ReadFailure); return; }
        if(!phase) {
            if(pending_.site) { ++counts_.ambiguous; Reject(site,PendingOverlap); pending_={}; return; }
            pending_={site,index,owner,slot,record,value,std::this_thread::get_id()};
            return;
        }
        const auto before=pending_; pending_={};
        if(before.site!=site || before.index!=index || before.owner!=owner ||
           before.record!=record || before.thread!=std::this_thread::get_id()) {
            ++counts_.ambiguous; Reject(site,PairMismatch); return;
        }
        bool accepted=false;
        if(site==Reserve || site==Helper) {
            if(before.before&1u) { Reject(site,BeforeAlreadyReserved); return; }
            if(value!=(before.before|1u)) { Reject(site,MutationMismatch); return; }
            if(state.state!=0 && state.state!=5) { Reject(site,StateGap); return; }
            accepted=!(before.before&1u) && value==(before.before|1u) &&
                     (state.state==0 || state.state==5);
            if(accepted) {
                state={owner,1,record};
                if(site==Helper) { ++counts_.helperReserved; ++counts_.helperUnowned; }
                else ++counts_.ownedReserved;
            }
        } else if(site==Publish) {
            if(before.before!=0) { Reject(site,BeforeRecordNonempty); return; }
            if(value!=slot) { Reject(site,MutationMismatch); return; }
            if(state.state!=1) { Reject(site,StateGap); return; }
            if(owner!=state.owner || record!=state.record) { Reject(site,OwnerMismatch); return; }
            accepted=before.before==0 && value==slot && state.state==1 &&
                     owner==state.owner && record==state.record;
            if(accepted) { state.state=2; ++counts_.published; }
        } else if(site==Detach || site==ResetDetach) {
            accepted=(before.before&1u) && value==(before.before&1u) &&
                     (state.state==2 || state.state==3);
            if(accepted) { state.state=3; ++counts_.detached; }
        } else if(site==Release) {
            accepted=(before.before&1u) && value==0 && owner==state.owner &&
                     record==state.record && (state.state==2 || state.state==3);
            if(accepted) {
                if(state.state==3) ++counts_.chainComplete;
                state.state=4; ++counts_.released;
            }
        } else if(site==Clear) {
            accepted=before.before==slot && value==0 && owner==state.owner &&
                     record==state.record && state.state==4;
            if(accepted) { state.state=5; ++counts_.recordCleared; }
        } else if(site==FullClear || site==OtherFullClear) {
            accepted=value==0;
            if(accepted) {
                ++counts_.fullWordClears;
                if((before.before&1u) && state.state==1 && !state.owner) {
                    ++counts_.helperReservationClears;
                    state={}; // Only an observed clear, never endpoint resync.
                } else if((before.before&1u) && state.owner) {
                    ++counts_.ownedUnattributedClears;
                    state.state=6; // No caller owner proof: do not claim retirement.
                }
            }
        } else if(site==TimedClear) {
            accepted=value==(before.before&0xFFFCu);
            if(accepted) {
                ++counts_.timedClears;
                if((before.before&1u) && state.state==1 && !state.owner) {
                    ++counts_.timedHelperClears; state={};
                } else if((before.before&1u) && state.owner) {
                    ++counts_.timedOwnedUnattributedClears; state.state=6;
                }
            }
        }
        if(!accepted) Reject(site,MutationMismatch);
    }
    Counts Snapshot() { std::lock_guard<std::mutex> lock(mutex_); return counts_; }
};
}
