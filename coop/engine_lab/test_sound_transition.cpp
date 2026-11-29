// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "sound_transition_audit.hpp"
#include <cassert>
#include <cstdio>
#include <unordered_map>
using namespace sound_transition;
struct IO {
    std::unordered_map<uint32_t,uint32_t> words;
    bool Read32(uint32_t at,uint32_t& value) {
        const auto i=words.find(at);
        if(i==words.end()) return false;
        value=i->second; return true;
    }
    bool Read8(uint32_t at,uint8_t& value) {
        uint32_t word=0;
        if(!Read32(at&~3u,word)) return false;
        value=uint8_t(word>>((at&3u)*8)); return true;
    }
};
int main() {
    constexpr uint32_t root=0x10000,manager=root+0xB308,first=manager+0x1200;
    constexpr uint32_t pool=0x50000,record=pool+0x284,row=pool+0x360;
    IO io; Audit audit;
    for(unsigned i=0;i<37;++i) {
        io.words[first+i*0x54+0x30]=0;
        for(unsigned role=0;role<3;++role)
            io.words[first+i*0x54+0x38+role*4]=0x70000+role*0x1000+i*4;
    }
    io.words[pool+0x344]=4; io.words[record]=0;
    io.words[row+0x64]=record; io.words[row+0x68]=1;
    audit.Begin(1,root,manager); audit.Initialized(true,io);
    audit.Observe(Scan,0,root,pool,0,0,0,io);
    auto pair=[&](unsigned site,uint32_t before,uint32_t after) {
        const uint32_t at=(site==Publish||site==Clear)?record:first+0x30;
        io.words[at]=before;
        audit.Observe(site,0,root,pool,first,record,row,io);
        io.words[at]=after;
        audit.Observe(site,1,root,pool,first,record,row,io);
    };
    pair(Reserve,0,1); pair(Publish,0,first);
    pair(Detach,9,1); pair(Release,1,0); pair(Clear,first,0);
    auto r=audit.Snapshot();
    assert(r.initialized==1 && r.ownedReserved==1 && r.published==1);
    assert(r.detached==1 && r.released==1 && r.recordCleared==1 && r.chainComplete==1);
    assert(r.capacitySamples==1 && r.requestedMax==4 && r.unreservedHintMax==37);
    assert(!r.rejected && !r.ambiguous);
    // Endpoints without a paired instruction event cannot create evidence.
    audit.Observe(Reserve,1,root,pool,first,record,row,io);
    assert(audit.Snapshot().ambiguous==1);
    // Helper reservation is deliberately unattributed; publication cannot
    // magically promote it to an owned builder reservation.
    const uint32_t second=first+0x54;
    audit.Observe(Helper,0,root,0,second,0,0,io);
    io.words[second+0x30]=1;
    audit.Observe(Helper,1,root,0,second,0,0,io);
    io.words[record+12]=0;
    audit.Observe(Publish,0,root,pool,second,record+12,0,io);
    io.words[record+12]=second;
    audit.Observe(Publish,1,root,pool,second,record+12,0,io);
    r=audit.Snapshot();
    assert(r.helperReserved==1 && r.helperUnowned==1 && r.published==1);
    // Resource identity loss quarantines this initialization epoch.
    io.words[first+0x38]++;
    pair(Reserve,0,1);
    assert(audit.Snapshot().resourceChanged==1);
    assert(audit.Snapshot().ownedReserved==1);
    // Reinitialization does not inherit slot owners/records.
    audit.Begin(2,root,manager); audit.Initialized(true,io);
    pair(Release,1,0);
    assert(audit.Snapshot().released==1);
    // A foreign thread cannot complete another thread's pending write pair.
    io.words[first+0x30]=0;
    audit.Observe(Reserve,0,root,pool,first,record,0,io);
    io.words[first+0x30]=1;
    std::thread foreign([&] {
        audit.Observe(Reserve,1,root,pool,first,record,0,io);
    });
    foreign.join();
    assert(audit.Snapshot().ambiguous==2);
    assert(audit.Snapshot().ownedReserved==1);
    // Missing resource fields cannot be replaced with zero/fabricated evidence.
    audit.Begin(3,root,manager);
    io.words.erase(first+0x3C);
    audit.Initialized(true,io);
    assert(audit.Snapshot().readFailed==1);
    pair(Reserve,0,1);
    assert(audit.Snapshot().ownedReserved==1);
    std::puts("SOUND_TRANSITION_AUDIT_PASS");
}
