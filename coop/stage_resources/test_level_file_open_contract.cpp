#include "level_file_open_contract.hpp"
#include <cassert>
#include <iostream>
#include <thread>
#include <vector>
#include <atomic>
using namespace blackcoop;
int main(){
    // Optional diagnostics are exact reason/bucket metadata only. Compare the
    // same schedule without diagnostics to prove no admission/state effects.
    {
        OriginalStageResourceSceneEvidence withDiagnostic,withoutDiagnostic;
        const OriginalStageResourceScene scene{1,0x10000,0,1};
        auto sample=[&](OriginalStageResourcePair pair,OriginalStageResourceScene live,
                        uint64_t at,bool accepted,unsigned reason,unsigned bucket){
            OriginalStageSceneContinuityDiagnostic diagnostic{99,99};
            assert(withDiagnostic.Observe(pair,live,at,&diagnostic)==accepted);
            assert(withoutDiagnostic.Observe(pair,live,at)==accepted);
            assert(diagnostic.reason==reason&&diagnostic.deltaBucket==bucket);
        };
        sample({1,false},scene,100,false,6,0); // no stale bootstrap
        sample({1,true},{},100,false,5,0); // fresh files without source identity
        sample({1,false},scene,200,false,6,0); // late first identity
        sample({0,true},scene,200,false,4,0);
        sample({1,true},scene,1000,true,0,0);
        sample({1,false},scene,1100,true,0,1);
        sample({1,false},scene,1450,true,0,2); // exact 350ms boundary
        sample({1,true},scene,1801,false,1,3); // fresh pair still revoked
        sample({1,true},scene,1900,true,0,0);
        sample({1,false},scene,2901,false,1,4);
        sample({1,false},scene,3000,false,6,0);
        sample({1,true},scene,3100,true,0,0);
        sample({1,true},scene,3099,false,2,0);
        sample({1,false},scene,3200,false,6,0);
        sample({1,true},scene,3300,true,0,0);
        sample({1,true},{1,0x20000,0,1},3401,false,3,2);
        sample({1,false},scene,3500,false,6,0);
        sample({1,true},scene,3600,true,0,0);
        sample({2,true},scene,3700,false,4,1);
        sample({2,true},scene,3800,true,0,0);
        sample({0,false},scene,3900,false,4,1); // missing pair/new launch
        sample({2,true},scene,4000,true,0,0);
        sample({2,true},{},4100,false,5,1); // live identity disappeared
        sample({2,false},scene,4200,false,6,0);
        sample({2,true},scene,4300,true,0,0);
        sample({3,true},{},0,false,5,0); // invalid wins over gen/clock
    }
    auto good=ClassifyOriginalStageResource("D:\\levels\\level_00\\LevelDat.bin");
    assert(good.folder==0&&good.resource==0);
    good=ClassifyOriginalStageResource("\\??\\D:\\LEVELS\\LEVEL_01\\Unit_01.bin");
    assert(good.folder==1&&good.resource==1);
    good=ClassifyOriginalStageResource("\\Device\\CdRom0\\levels\\level_08\\leveldat.bin");
    assert(good.folder==8&&good.resource==0);
    good=ClassifyOriginalStageResource("D:/levels/level_03/Unit_01.bin");
    assert(good.folder==3&&good.resource==1);
    for(const char* bad:{
        "C:\\levels\\level_00\\LevelDat.bin",
        "D:\\levels\\level_02\\LevelDat.bin",
        "D:\\levels\\level_09\\LevelDat.bin",
        "D:\\levels\\level_000\\LevelDat.bin",
        "D:\\levels\\level_00\\LevelDat.bin\\extra",
        "D:\\levels\\level_00\\..\\LevelDat.bin",
        "D:\\levels\\level_00\\Unit_02.bin",
        "D:\\levels\\level_00\\something.bin",
        "D:\\foo\\levels\\level_00\\LevelDat.bin",
        "\\\\server\\levels\\level_01\\LevelDat.bin"
    })assert(ClassifyOriginalStageResource(bad).folder==-1);
    assert(ClassifyOriginalStageResource(std::string_view("D:\\levels\\level_00\\LevelDat.bin\0TRAIL",33)).folder==-1);

    OriginalStageFileOpenOnce detector;
    OriginalStageResource row{};
    int folder=-1;uint32_t episode=0;
    // Successful resource OPEN without an original mission attempt cannot
    // silently create a claimed loaded game.
    assert(!detector.ObserveSuccessfulOpen("D:\\levels\\level_00\\LevelDat.bin",row,100));
    assert(detector.LastResourceFolderHint()==-1);
    assert(!detector.TakeCandidateFromOriginalPlayer(folder,episode,110));
    assert(detector.ActiveEpisode()==0);
    assert(detector.BeginOriginalLaunchAttempt(100)==1);
    assert(detector.ActiveEpisode()==1);
    assert(!detector.ObserveSuccessfulOpen("D:\\levels\\level_00\\LevelDat.bin",row,110));
    assert(detector.ArmOriginalResourceCollection(1,110));
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_00\\LevelDat.bin",row,120));
    assert(!detector.ObserveSuccessfulOpen("D:\\levels\\level_00\\LevelDat.bin",row,125));
    assert(!detector.BothEssentialFilesOpenedForCandidate(125));
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_00\\Unit_01.bin",row,130));
    assert(detector.BothEssentialFilesOpenedForCandidate(135));
    const auto firstPair=detector.ResourcePairForEpisode(1,135);
    assert(firstPair.generation&&firstPair.fresh);
    const auto expiredPair=detector.ResourcePairForEpisode(1,15131);
    assert(expiredPair.generation==firstPair.generation&&!expiredPair.fresh);
    OriginalStageResourceSceneEvidence evidence;
    const OriginalStageResourceScene firstScene{1,0x10000,0,1};
    assert(!evidence.Observe(expiredPair,firstScene,15131));
    assert(evidence.Observe(firstPair,firstScene,15100));
    // A fresh exact live identity (not downstream qualification) seeds continuity.
    assert(evidence.Observe(expiredPair,firstScene,15131));
    assert(!evidence.Observe(expiredPair,firstScene,15482)); // observation gap
    assert(!evidence.Observe(expiredPair,firstScene,15483));
    assert(evidence.Observe(firstPair,firstScene,15100));
    assert(!evidence.Observe(expiredPair,{1,0x10000,0,2},15131));
    assert(!evidence.Observe(expiredPair,firstScene,15132)); // no stale reacquisition
    // Missing/running-false/unreadable/mismatched core-stream samples are
    // represented by an empty scene by the real eye adapter. Never let a
    // fresh open alone reserve identity for a later, already expired sample.
    for(const OriginalStageResourceScene invalid:{
            OriginalStageResourceScene{}, {0,0x10000,0,1},
            {1,0,0,1}, {1,0x10000,-1,1}, {1,0x10000,0,16}}){
        OriginalStageResourceSceneEvidence chain;
        assert(!chain.Observe(firstPair,invalid,100));
        assert(!chain.Observe(expiredPair,firstScene,200));
        assert(chain.Observe(firstPair,firstScene,300));
        assert(!chain.Observe(expiredPair,invalid,400));
        assert(!chain.Observe(expiredPair,firstScene,500));
    }
    for(const OriginalStageResourceScene foreign:{
            OriginalStageResourceScene{2,0x10000,0,1},
            {1,0x20000,0,1}, {1,0x10000,1,1}, {1,0x10000,0,2}}){
        OriginalStageResourceSceneEvidence chain;
        assert(chain.Observe(firstPair,firstScene,100));
        assert(!chain.Observe(expiredPair,foreign,200));
        assert(!chain.Observe(expiredPair,foreign,300));
        assert(!chain.Observe(expiredPair,firstScene,400));
    }
    for(const uint64_t brokenAt:{99u,451u}){
        OriginalStageResourceSceneEvidence chain;
        assert(chain.Observe(firstPair,firstScene,100));
        assert(!chain.Observe(expiredPair,firstScene,brokenAt));
        assert(!chain.Observe(expiredPair,firstScene,500));
    }
    {
        OriginalStageResourceSceneEvidence chain;
        assert(chain.Observe(firstPair,firstScene,100));
        assert(chain.Observe(expiredPair,firstScene,450)); // exact gap boundary
        assert(!chain.Observe({firstPair.generation+1,false},firstScene,550));
        assert(!chain.Observe(expiredPair,firstScene,650));
        assert(!chain.Observe({0,false},firstScene,750));
    }
    assert(detector.TakeCandidateFromOriginalPlayer(folder,episode,136));
    assert(folder==0&&episode==1);
    assert(!detector.TakeCandidateFromOriginalPlayer(folder,episode,136));

    // Same mission restarted: OLD files from epoch 1 must not count.
    assert(detector.BeginOriginalLaunchAttempt(200)==2);
    assert(detector.ActiveEpisode()==2);
    assert(!detector.ArmOriginalResourceCollection(1,201));
    assert(detector.ArmOriginalResourceCollection(2,201));
    assert(!detector.ResourcePairForEpisode(1,201).generation);
    assert(!detector.BothEssentialFilesOpenedForCandidate(201));
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_00\\Unit_01.bin",row,205));
    assert(!detector.TakeCandidateFromOriginalPlayer(folder,episode,206));
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_00\\LevelDat.bin",row,210));
    const auto restartedPair=detector.ResourcePairForEpisode(2,211);
    const OriginalStageResourceScene restartedScene{2,0x10000,0,1};
    assert(evidence.Observe(firstPair,firstScene,135));
    assert(!evidence.Observe(restartedPair,restartedScene,211));
    assert(evidence.Observe(restartedPair,restartedScene,212));
    assert(detector.TakeCandidateFromOriginalPlayer(folder,episode,215));
    assert(folder==0&&episode==2);
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_01\\LevelDat.bin",row,216));
    assert(!detector.ResourcePairForEpisode(2,217).generation);
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_00\\LevelDat.bin",row,218));
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_00\\Unit_01.bin",row,219));
    assert(!evidence.Observe(detector.ResourcePairForEpisode(2,220),restartedScene,220));

    // No combination of different folders can fake a single loaded level.
    assert(detector.BeginOriginalLaunchAttempt(300)==3);
    assert(detector.ArmOriginalResourceCollection(3,300));
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_01\\LevelDat.bin",row,301));
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_03\\Unit_01.bin",row,302));
    assert(!detector.BothEssentialFilesOpenedForCandidate(303));
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_03\\LevelDat.bin",row,304));
    assert(detector.TakeCandidateFromOriginalPlayer(folder,episode,305));
    assert(folder==3&&episode==3);
    assert(!detector.TakeCandidateFromOriginalPlayer(folder,episode,306));

    // Delayed file I/O and old completed pairs expire.
    assert(detector.BeginOriginalLaunchAttempt(1000)==4);
    assert(detector.ArmOriginalResourceCollection(4,1000));
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_04\\LevelDat.bin",row,1010));
    assert(!detector.ObserveSuccessfulOpen("D:\\levels\\level_04\\Unit_01.bin",row,17020));
    assert(!detector.TakeCandidateFromOriginalPlayer(folder,episode,17021));
    assert(detector.BeginOriginalLaunchAttempt(20000)==5);
    assert(detector.ArmOriginalResourceCollection(5,20000));
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_05\\LevelDat.bin",row,20001));
    assert(detector.ObserveSuccessfulOpen("D:\\levels\\level_05\\Unit_01.bin",row,20002));
    assert(!detector.TakeCandidateFromOriginalPlayer(folder,episode,36003));
    assert(detector.BeginOriginalLaunchAttempt(40000)==6);
    assert(detector.ArmOriginalResourceCollection(6,40000));
    assert(!detector.ObserveSuccessfulOpen("D:\\levels\\level_05\\LevelDat.bin",row,85001));
    assert(!detector.TakeCandidateFromOriginalPlayer(folder,episode,85001));
    assert(!detector.TakeCandidateFromOriginalPlayer(folder,episode,39999));

    // Concurrent genuine Xbox file-opening workers => single claim per
    // original mission and exact resource, never per thread.
    OriginalStageFileOpenOnce concurrent;
    concurrent.BeginOriginalLaunchAttempt(10000);
    assert(concurrent.ArmOriginalResourceCollection(1,10000));
    std::vector<std::thread> workers;
    std::atomic<int> opened{0},reported{0};
    for(int i=0;i<16;i++)workers.emplace_back([&]{
        OriginalStageResource found{};
        if(concurrent.ObserveSuccessfulOpen("D:\\levels\\level_07\\LevelDat.bin",found,10020))opened++;
        if(concurrent.ObserveSuccessfulOpen("D:\\levels\\level_07\\Unit_01.bin",found,10021))opened++;
    });
    for(auto& th:workers)th.join();
    assert(opened==2);
    workers.clear();
    for(int i=0;i<16;i++)workers.emplace_back([&]{
        int found=-1;uint32_t epoch=0;
        if(concurrent.TakeCandidateFromOriginalPlayer(found,epoch,10030)){
            assert(found==7&&epoch==1);reported++;
        }
    });
    for(auto& th:workers)th.join();
    assert(reported==1);
    assert(concurrent.SeenMask()==(3u<<(7*2)));
    // A long frontend film consumes neither collection timeout nor open gap.
    OriginalStageFileOpenOnce delayed;
    assert(!delayed.ArmOriginalResourceCollection(1,1));
    assert(delayed.BeginOriginalLaunchAttempt(100)==1);
    assert(!delayed.ArmOriginalResourceCollection(1,99));
    assert(!delayed.ObserveSuccessfulOpen("D:\\levels\\level_00\\LevelDat.bin",row,60000));
    assert(delayed.ArmOriginalResourceCollection(1,60100));
    assert(delayed.ObserveSuccessfulOpen("D:\\levels\\level_00\\LevelDat.bin",row,60101));
    assert(!delayed.ArmOriginalResourceCollection(1,75000));
    assert(!delayed.ObserveSuccessfulOpen("D:\\levels\\level_00\\Unit_01.bin",row,75102));
    assert(!delayed.ArmOriginalResourceCollection(1,106000));
    assert(!delayed.ObserveSuccessfulOpen("D:\\levels\\level_00\\Unit_01.bin",row,106001));
    assert(delayed.BeginOriginalLaunchAttempt(107000)==2);
    assert(!delayed.BothEssentialFilesOpenedForCandidate(107000));
    assert(!delayed.ObserveSuccessfulOpen("D:\\levels\\level_00\\Unit_01.bin",row,107001));
    assert(!delayed.ArmOriginalResourceCollection(1,107002));
    assert(delayed.ArmOriginalResourceCollection(2,107003));
    assert(!delayed.ObserveSuccessfulOpen("D:\\levels\\level_00\\LevelDat.bin",row,107002));
    assert(delayed.ObserveSuccessfulOpen("D:\\levels\\level_00\\Unit_01.bin",row,107004));
    assert(!delayed.BothEssentialFilesOpenedForCandidate(107004));
    std::cout<<"ORIGINAL_LEVEL_RESOURCE_EPISODE_PASS: fresh launch proof, continuing scene retains its exact pair, folder and episode changes revoke it\n";
}
