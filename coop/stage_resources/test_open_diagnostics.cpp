// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "level_file_open_contract.hpp"
#include <cassert>
int main(){
    using namespace blackcoop;
    OriginalStageFileOpenOnce plain,watched;
    OriginalStageResource a,b;
    OriginalStageOpenDiagnostic d;
    constexpr auto exact="D:\\levels\\level_00\\LevelDat.bin";
    assert(!watched.ObserveSuccessfulOpen(exact,b,1,&d,1));
    assert(d.emit&&!d.episodePresent&&d.reason==3&&d.classification==1);
    plain.BeginOriginalLaunchAttempt(100);
    watched.BeginOriginalLaunchAttempt(100);
    d=watched.ObserveDiagnosticLifecycle(4,100);
    assert(d.emit&&d.elapsedBucket==1&&d.episodePresent);
    assert(!watched.ObserveDiagnosticLifecycle(4,100).emit);
    assert(plain.ArmOriginalResourceCollection(1,100));
    assert(watched.ArmOriginalResourceCollection(1,100));
    for(unsigned i=0;i<1000;++i){
        assert(!watched.ObserveSuccessfulOpen("unrelated",b,101,&d,2));
        assert(d.emit==(i==0));
    }
    assert(!watched.ObserveSuccessfulOpen("levels/level_00/Unit_01.bin",b,102,&d,2));
    assert(d.emit&&d.classification==2&&d.reason==2);
    assert(!watched.ObserveSuccessfulOpen("X:\\Unit_01.bin",b,102,&d,2));
    assert(d.emit&&d.classification==3);
    for(auto at:{101u,102u,15102u,45101u,99u}){
        const bool x=plain.ObserveSuccessfulOpen(exact,a,at);
        const bool y=watched.ObserveSuccessfulOpen(exact,b,at,&d,1);
        assert(x==y&&plain.SeenMask()==watched.SeenMask());
        assert(plain.ResourcePairForEpisode(1,at).generation==
               watched.ResourcePairForEpisode(1,at).generation);
        if(at==102)assert(d.reason==7);
        if(at==15102)assert(d.reason==6&&d.elapsedBucket==3&&d.classification==4);
        if(at==45101)assert(d.reason==5&&d.elapsedBucket==4);
        if(at==99)assert(d.reason==4&&d.elapsedBucket==0);
    }
    constexpr auto unit="D:\\levels\\level_00\\Unit_01.bin";
    for(bool unitFirst:{false,true}){
        OriginalStageFileOpenOnce slow;
        const auto episode=slow.BeginOriginalLaunchAttempt(100);
        assert(slow.ArmOriginalResourceCollection(episode,100));
        assert(slow.ObserveSuccessfulOpen(unitFirst?unit:exact,b,101,&d,1));
        assert(!slow.ObserveSuccessfulOpen(unitFirst?unit:exact,b,15102,&d,1));
        assert(d.emit&&d.reason==6&&d.classification==(unitFirst?5u:4u));
        assert(!slow.ObserveSuccessfulOpen(unitFirst?exact:unit,b,15103,&d,1));
        assert(d.emit&&d.reason==6&&d.classification==(unitFirst?6u:7u));
        assert(!slow.ObserveSuccessfulOpen(unitFirst?exact:unit,b,15104,&d,1));
        assert(!d.emit);
        assert(!slow.ObserveSuccessfulOpen("D:\\levels\\level_01\\Unit_01.bin",b,15105,&d,1));
        assert(d.classification==5&&d.reason==6);
        assert(!slow.ResourcePairForEpisode(episode,15106).generation);
        assert(slow.SeenMask()==(unitFirst?2u:1u));
    }
    unsigned emitted=0;
    OriginalStageFileOpenOnce capped;
    for(unsigned i=0;i<100;++i){
        capped.BeginOriginalLaunchAttempt(100);
        emitted+=capped.ObserveDiagnosticLifecycle(4,100).emit;
        emitted+=capped.ObserveDiagnosticLifecycle(5,20000).emit;
    }
    assert(emitted==32);
    assert(OriginalStageOpenClassification(std::string(181,'x'),{})==0);
    assert(OriginalStageOpenClassification("LevelDat.bin\n",{})==0);
}
