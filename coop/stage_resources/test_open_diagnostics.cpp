// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "level_file_open_contract.hpp"
#include <cassert>
int main(){
    using namespace blackcoop;
    OriginalStageFileOpenOnce plain,watched;
    OriginalStageResource a,b;
    OriginalStageOpenDiagnostic d;
    constexpr auto exact="D:\\levels\\level_00\\LevelDat.bin";
    {
        OriginalStageFileOpenOnce outcomes;
        constexpr auto second="D:\\levels\\level_00\\Unit_01.bin";
        assert(outcomes.DiscOutcome(second,1)==-1);
        for(unsigned episode=1;episode<=2;++episode){
            assert(outcomes.BeginOriginalLaunchAttempt(100)==episode);
            assert(outcomes.ArmOriginalResourceCollection(episode,100));
            assert(outcomes.DiscOutcome(second,4)==-1);
            assert(outcomes.DiscOutcome("X:\\levels\\level_00\\Unit_01.bin",0)==-1);
            for(unsigned code=0;code<4;++code){
                assert(outcomes.DiscOutcome(exact,code)==0);
                assert(outcomes.DiscOutcome(second,code)==1);
                assert(outcomes.DiscOutcome(second,code)==-1);
                assert(outcomes.DiscOutcome(exact,code)==-1);
            }
            assert(outcomes.ObserveSuccessfulOpen(exact,b,101,&d,1));
            assert(outcomes.ObserveSuccessfulOpen(second,b,102,&d,1));
        }
    }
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
    for(unsigned gap:{15000u,15001u,16000u,16001u,18000u,18001u,20000u,20001u,25000u,25001u,44001u}){
        OriginalStageFileOpenOnce trial;
        const auto episode=trial.BeginOriginalLaunchAttempt(100);
        assert(trial.ArmOriginalResourceCollection(episode,100));
        assert(trial.ObserveSuccessfulOpen(exact,b,1100,&d,1)&&!d.overrunBucket);
        const bool accepted=trial.ObserveSuccessfulOpen(unit,b,1100+gap,&d,1);
        assert(accepted==(gap==15000)&&d.emit);
        assert(d.reason==(accepted?1u:gap>44000?5u:6u));
        assert(d.overrunBucket==(accepted||gap>44000?0u:gap<=16000?1u:gap<=18000?2u:
                                 gap<=20000?3u:gap<=25000?4u:5u));
        assert(bool(trial.ResourcePairForEpisode(episode,1100+gap).generation)==accepted);
    }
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
    {
        OriginalStageFileOpenOnce trace;
        const auto episode=trace.BeginOriginalLaunchAttempt(100);
        assert(trace.ArmOriginalResourceCollection(episode,100));
        assert(trace.ObserveSuccessfulOpen(exact,b,1100,&d,1));
        assert(trace.ObserveSuccessfulOpen(unit,b,16100,&d,1));
        assert(!trace.ObserveSuccessfulOpen(unit,b,16101,&d,1));
        assert(d.emit&&d.classification==1&&d.reason==7&&d.elapsedBucket==3);
        assert(!trace.ObserveSuccessfulOpen(unit,b,31101,&d,1));
        assert(d.emit&&d.classification==5&&d.reason==6&&d.elapsedBucket==3);
        assert(!trace.ObserveSuccessfulOpen(unit,b,31102,&d,1)&&!d.emit);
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
