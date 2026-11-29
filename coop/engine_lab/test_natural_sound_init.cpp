// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "natural_sound_init_audit.hpp"
#include <cassert>
#include <unordered_map>
#include <cstdio>
#include <cstdlib>
using natural_sound_init::Audit;
struct IO {
    std::unordered_map<uint32_t,uint32_t> data;
    bool Read32(uint32_t at,uint32_t& value) {
        auto i=data.find(at); if(i==data.end()) return false;
        value=i->second; return true;
    }
};
constexpr uint32_t root=0x10000, manager=root+0xB308;
void capture(Audit& audit,IO& io,unsigned index,bool alias=false) {
    const uint32_t first=manager+0x1238+index*0x54;
    const auto call=audit.Before({first,first+4,first+8},first+12);
    for(unsigned role=0;role<3;++role)
        io.data[first+4*role]=0x40000+role*0x1000+(alias?0:index)*4;
    audit.After(call,io);
}
int main() {
    IO io; Audit a;
    unsigned ticket=a.Begin(root,manager,0);
    for(unsigned i=0;i<37;++i) capture(a,io,i);
    auto report=a.End(ticket,root,0,true);
    assert(report.completed && report.helpers==37 && report.uniqueVoice==37);
    assert(report.uniqueParams==37 && report.uniqueMap==37 && !report.invalid);
    assert(!report.ledgerPresent && !report.ledgerSame && !report.rootLifetimeProven);
    ticket=a.Begin(root,manager,9);
    for(unsigned i=0;i<37;++i) capture(a,io,i);
    report=a.End(ticket,root,9,true);
    assert(report.priorEpochMatches==111 && report.ledgerSame);
    assert(!report.rootLifetimeProven); // Same witness still cannot prove lifetime.
    ticket=a.Begin(root,manager,9);
    capture(a,io,0); capture(a,io,0); capture(a,io,1,true);
    report=a.End(ticket,root,10,true);
    assert(report.duplicateSlots==1 && report.duplicateResources==3);
    assert(report.invalid && !report.ledgerSame);
    ticket=a.Begin(root,manager,0);
    const uint32_t first=manager+0x1238;
    auto call=a.Before({first,first+4,first+8},first+12);
    IO empty; a.After(call,empty);
    std::thread foreign([&] { a.Before({first,first+4,first+8},first+12); });
    foreign.join();
    assert(!a.Begin(root,manager,0)); // Nested/overlapping init poisons active epoch.
    report=a.End(ticket,root+4,0,false);
    assert(report.invalid>=3 && !report.completed && report.helpers==0);
    assert(!a.Begin(root,manager,0)); // Bounded four epochs, no eviction.
    Audit b;
    ticket=b.Begin(root,manager,0);
    assert(!b.Before({first+1,first+5,first+9},first+13).epoch);
    call=b.Before({first,first+4,first+8},first+12);
    for(unsigned role=0;role<3;++role) empty.data[first+4*role]=0;
    b.After(call,empty);
    report=b.End(ticket,root,0,true);
    assert(report.nullResources==3 && report.uniqueVoice==0 && report.invalid);
    std::puts("NATURAL_SOUND_INIT_AUDIT_PASS");
}
