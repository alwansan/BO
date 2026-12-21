#include "room_original_post_frame_contract.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <thread>
#include <vector>
using namespace blackcoop;

struct UnitFixture {
 std::vector<uint8_t> bytes=std::vector<uint8_t>(0x300000);
 bool Contains(uint32_t addr,uint32_t size)const noexcept{
   return addr>=0x10000u&&size&&uint64_t(addr)+size<=bytes.size();
 }
 uint8_t Read8(uint32_t addr)const noexcept{assert(Contains(addr,1));return bytes[addr];}
 uint16_t Read16(uint32_t addr)const noexcept{
   return uint16_t(Read8(addr))|(uint16_t(Read8(addr+1))<<8);
 }
 uint32_t Read32(uint32_t addr)const noexcept{
   return uint32_t(Read16(addr))|(uint32_t(Read16(addr+2))<<16);
 }
 void Write32(uint32_t addr,uint32_t value){
   assert(Contains(addr,4));
   std::memcpy(&bytes[addr],&value,sizeof(value));
 }
};

static void TestUnitMembership(){
 UnitFixture memory;
 constexpr uint32_t world=0x100000, unit=world+0x5250, objects=0x110000;
 constexpr uint32_t header=0x120000, records=header+0x100, head=world+0x5CB4;
 assert(!HasOriginalWorldUnitMembership(memory,world));
 memory.Write32(0x2D45D4,world);
 memory.Write32(world+0x5AE0,0x1C);
 memory.Write32(world+0x5AE4,0x1D);
 memory.Write32(unit,0x1C);
 memory.Write32(unit+4,7);
 memory.Write32(unit+8,7);
 memory.Write32(unit+0x38,1);
 memory.Write32(unit+0xC,header);
 memory.Write32(unit+0x14,objects);
 memory.Write32(header,24);
 memory.Write32(header+0x90,2);
 memory.Write32(header+0x1C,records);
 memory.Write32(objects,0x28EA60);
 memory.Write32(objects+0xF0,0x28EA60);
 memory.Write32(objects+0xD0,records);
 memory.Write32(objects+0xF0+0xD0,records+0x30);
 memory.Write32(head,objects);
 memory.Write32(objects+0xB0,objects+0xF0);
 const auto valid=memory.bytes;
 assert(HasOriginalWorldUnitMembership(memory,world));
 assert(memory.bytes==valid);
 const std::pair<uint32_t,uint32_t> exclusions[]={
   {world+0x5AE4,0x1E}, {unit+0x38,0}, {unit+8,8},
   {unit+0x14,0xFFFFFFF0}, {header+0x1C,0xFFFFFFF0},
   {objects+0xF0+0xD0,records}, {head,objects+4},
   {objects+0xB0,0}, {objects+0xF0+0xB0,objects}
 };
 for(const auto& [address,value]:exclusions){
   const uint32_t old=memory.Read32(address);
   memory.Write32(address,value);
   assert(!HasOriginalWorldUnitMembership(memory,world));
   memory.Write32(address,old);
 }
 assert(memory.bytes==valid);
 std::cout<<"ORIGINAL_UNIT_WORLD_LIST_MEMBERSHIP_FIXTURE_PASS\n";
}

static void TestAuthoredPropResolution(){
 UnitFixture memory;
 constexpr uint32_t world=0x100000, unit=world+0x5250, otherUnit=world+0x49D0;
 constexpr uint32_t objects=0x110000, header=0x120000, table=header+0x100;
 const auto publish=[&](uint32_t base){
   memory.Write32(unit+0x1C,base);
   memory.Write32(world+0x5CB4,base);
   for(uint32_t i=0;i<2;++i){
     const uint32_t object=base+i*0x200u;
     const uint32_t record=table+(i?4u:1u)*0x50u;
     memory.Write32(object,0x28ED98u);
     memory.Write32(object+0xC4u,4);
     memory.Write32(object+0x114u,record);
     memory.Write32(object+0xB0u,i?0:base+0x200u);
     // Identical selector pairs in the authored rows do not alias identity.
     memory.Write32(record+0x48u,9);
     memory.Write32(object+8u,9);
   }
 };
 memory.Write32(0x2D45D4,world);
 memory.Write32(world+0x5AE0,0x1C);
 memory.Write32(world+0x5AE4,0x1D);
 memory.Write32(world+0x5AEC,0x100);
 memory.Write32(unit,0x1C);
 memory.Write32(unit+4,7);
 memory.Write32(unit+8,7);
 memory.Write32(unit+0x38,1);
 memory.Write32(unit+0xC,header);
 memory.Write32(unit+0x34,2);
 memory.Write32(header,24);
 memory.Write32(header+0x90,5u<<16);
 memory.Write32(header+0x2C,table);
 publish(objects);
 uint64_t serial=10;
 const auto generation=[&](uint32_t currentWorld,uint32_t currentUnit) noexcept {
   return currentWorld==world&&currentUnit==unit?serial:0u;
 };
 constexpr OriginalUnitPropKey key{0,1,7,5,4};
 OriginalUnitPropHandle first;
 assert(ResolveOriginalUnitProp(memory,generation,world,key,first));
  assert(first.object==objects+0x200&&first.record==table+4*0x50&&first.generation==10);
  OriginalUnitPropKey reverse;
  assert(IdentifyOriginalUnitProp(memory,generation,world,first.object,reverse)&&reverse==key);
  assert(!IdentifyOriginalUnitProp(memory,generation,world,first.object+4,reverse));
 OriginalUnitPropHandle other;
 assert(ResolveOriginalUnitProp(memory,generation,world,{0,1,7,5,1},other));
 assert(other.object==objects);
 assert(!ResolveOriginalUnitProp(memory,generation,world,{0,1,7,5,0},other));
 assert(!ResolveOriginalUnitProp(memory,generation,world,{0,1,7,2,1},other));
 assert(!ResolveOriginalUnitProp(memory,generation,world,{1,1,7,5,4},other));
 memory.Write32(otherUnit,0x1C);
 memory.Write32(otherUnit+8u,7);
 memory.Write32(otherUnit+0x38u,1);
  assert(!ResolveOriginalUnitProp(memory,generation,world,key,other));
  assert(!IdentifyOriginalUnitProp(memory,generation,world,first.object,reverse));
  memory.Write32(otherUnit+0x38u,0);
 memory.Write32(first.object+0xB0u,first.object);
 assert(!ResolveOriginalUnitProp(memory,generation,world,key,other));
 memory.Write32(first.object+0xB0u,0);
 auto changingGeneration=[&](uint32_t,uint32_t) noexcept {return serial++;};
 assert(!ResolveOriginalUnitProp(memory,changingGeneration,world,key,other));
 assert(ResolveOriginalUnitProp(memory,generation,world,key,other)&&other!=first);
 assert(other.object==first.object); // same-address republication invalidates the old handle
 serial=0;
 assert(!ResolveOriginalUnitProp(memory,generation,world,key,other));
 serial=20;
 publish(objects+0x2000);
 assert(ResolveOriginalUnitProp(memory,generation,world,key,other)&&other!=first);
 assert(other.object==objects+0x2200&&other.record==first.record);
 OriginalUnitPublicationActivity activity;
 const auto live=[&](uint32_t,uint32_t) noexcept {return activity.Generation();};
 assert(ResolveOriginalUnitProp(memory,live,world,key,first));
 {
   const OriginalUnitPublicationActivity::Mutation unlink(activity);
   {
     const OriginalUnitPublicationActivity::Mutation nestedStream(activity);
     assert(!ResolveOriginalUnitProp(memory,live,world,key,other));
   }
   assert(!ResolveOriginalUnitProp(memory,live,world,key,other));
 }
 std::thread streamWorker([&]{
   const OriginalUnitPublicationActivity::Mutation link(activity);
   assert(!activity.Generation());
 });
 streamWorker.join();
 assert(ResolveOriginalUnitProp(memory,live,world,key,other)&&other!=first);
 assert(other.object==first.object&&other.generation>first.generation);
 constexpr uint32_t parts=0x140000;
 memory.Write32(other.object+0x1A0u,parts);
 memory.Write32(other.object+0x1F4u,2u<<8);
 memory.Write32(parts+0xCu,0x3F800000u);
 memory.Write32(parts+0x10u,3);
 OriginalUnitPropPartSample beforePart,afterPart;
 assert(SampleOriginalUnitPropPart(memory,live,world,key,1,beforePart));
 assert(beforePart.prop==other&&beforePart.part==parts+0xCu&&beforePart.definition==3);
 assert(!SampleOriginalUnitPropPart(memory,live,world,key,2,afterPart));
 memory.Write32(parts+0xCu,0);
 assert(SampleOriginalUnitPropPart(memory,live,world,key,1,afterPart));
 assert(!IsOriginalPartDepletion(beforePart,afterPart)); // health alone
 memory.Write32(parts+0x10u,UINT32_MAX);
 assert(SampleOriginalUnitPropPart(memory,live,world,key,1,afterPart));
 assert(IsOriginalPartDepletion(beforePart,afterPart));
 const OriginalHostPropSourceScope source{55,world,key.level,key.stage};
 OriginalHostPartDepletionPayload payload{};
 assert(BuildOriginalHostPartDepletionPayload(source,source,key,beforePart,afterPart,
     activity.Generation(),payload));
 assert(payload.stableKey==((uint64_t(7)<<32)|(uint64_t(5)<<16)|4)&&
     payload.episode==55&&payload.level==0&&payload.stage==1&&
     payload.partIndex==1&&payload.partCount==2&&payload.definition==3&&
     payload.previousHealthBits==0x3F800000u);
 const auto accepted=payload;
 // Same episode, world, part and publication generation are insufficient
 // when an observed launch, stream or unload boundary spans the callback.
 auto witnessed=source;
 witnessed.boundaries=ObserveOriginalBoundarySnapshot();
 assert(BuildOriginalHostPartDepletionPayload(witnessed,witnessed,key,beforePart,afterPart,
     activity.Generation(),payload)&&payload==accepted);
 for(const auto kind:{OriginalBoundaryKind::Launch,OriginalBoundaryKind::Stream,OriginalBoundaryKind::Unload}){
   witnessed.boundaries=ObserveOriginalBoundarySnapshot();
   std::thread worker([&]{
     const OriginalObservedBoundaryScope boundary(kind);
   });
   worker.join();
   auto next=witnessed;
   next.boundaries=ObserveOriginalBoundarySnapshot();
   assert(!BuildOriginalHostPartDepletionPayload(witnessed,next,key,beforePart,afterPart,
       activity.Generation(),payload)&&payload==accepted);
   {
     const OriginalObservedBoundaryScope boundary(kind);
     next.boundaries=ObserveOriginalBoundarySnapshot();
     assert(!BuildOriginalHostPartDepletionPayload(next,next,key,beforePart,afterPart,
         activity.Generation(),payload)&&payload==accepted);
   }
   next.boundaries=ObserveOriginalBoundarySnapshot();
   assert(BuildOriginalHostPartDepletionPayload(next,next,key,beforePart,afterPart,
       activity.Generation(),payload)&&payload==accepted);
 }
 auto poisoned=source;
 poisoned.boundaries[2]=UINT64_MAX;
 assert(!BuildOriginalHostPartDepletionPayload(poisoned,poisoned,key,beforePart,afterPart,
     activity.Generation(),payload)&&payload==accepted);
 std::cout<<"ORIGINAL_HOST_PROP_OBSERVED_BOUNDARY_PASS: reject observed transitions even with matching local endpoints; not lifetime proof\n";
 const OriginalHostPropSourceScope invalidScopes[]={
     {},{56,world,key.level,key.stage},{55,world+0x1000,key.level,key.stage},
     {55,world,1,key.stage},{55,world,key.level,2}};
 for(const auto& wrong:invalidScopes){
   assert(!BuildOriginalHostPartDepletionPayload(source,wrong,key,beforePart,afterPart,
       activity.Generation(),payload)&&payload==accepted);
 }
 // A later READY cannot qualify a callback that had no source witness before.
 assert(!BuildOriginalHostPartDepletionPayload({},source,key,beforePart,afterPart,
     activity.Generation(),payload)&&payload==accepted);
 assert(!BuildOriginalHostPartDepletionPayload(source,source,key,beforePart,beforePart,
     activity.Generation(),payload)&&payload==accepted);
 auto invalidKey=key;invalidKey.ordinal=invalidKey.recordCount;
 assert(!BuildOriginalHostPartDepletionPayload(source,source,invalidKey,beforePart,afterPart,
     activity.Generation(),payload)&&payload==accepted);
 assert(!BuildOriginalHostPartDepletionPayload(source,source,key,beforePart,afterPart,
     0,payload)&&payload==accepted);
 {
   const OriginalUnitPublicationActivity::Mutation republish(activity);
   assert(!SampleOriginalUnitPropPart(memory,live,world,key,1,afterPart));
 }
 assert(SampleOriginalUnitPropPart(memory,live,world,key,1,afterPart));
 assert(!IsOriginalPartDepletion(beforePart,afterPart)); // recycled identity
 assert(!BuildOriginalHostPartDepletionPayload(source,source,key,beforePart,afterPart,
     activity.Generation(),payload)&&payload==accepted);
 // Even if an old readback is retained, the current generation has changed.
 auto retainedAfter=beforePart;retainedAfter.healthBits=0;retainedAfter.definition=UINT32_MAX;
 assert(!BuildOriginalHostPartDepletionPayload(source,source,key,beforePart,retainedAfter,
     activity.Generation(),payload)&&payload==accepted);
 std::cout<<"ORIGINAL_HOST_PROP_SOURCE_SCOPE_PASS: before/after host values, reject reload and reused publication\n";
 std::cout<<"ORIGINAL_AUTHORED_PROP_RESOLUTION_PASS: packed ordinal, live membership, scene and publication scope\n";
}

static void TestPublicationWriteScope(){
 OriginalUnitPublicationActivity readOnly,activity(true);
 const auto first=activity.Generation();
 unsigned calls=0;
 const auto operation=[&]{++calls;return true;};
 assert(!readOnly.TryWithGeneration(readOnly.Generation(),operation)&&!calls);
 assert(activity.TryWithGeneration(first,operation)&&calls==1);
 {
  const OriginalUnitPublicationActivity::Mutation inProgress(activity);
  std::thread writer([&]{assert(!activity.TryWithGeneration(first,operation));});
  writer.join();
 }
 assert(!activity.TryWithGeneration(first,operation)&&calls==1);
 const auto newer=activity.Generation();
 assert(!activity.TryWithGeneration(newer,[&]{
  const OriginalUnitPublicationActivity::Mutation reentrant(activity);
  return operation();
 }));
 assert(calls==2&&activity.Generation()>newer);
 const auto latest=activity.Generation();
 try{
  activity.TryWithGeneration(latest,[]()->bool{throw 1;});
  assert(false);
 }catch(int){}
 assert(activity.TryWithGeneration(latest,operation)&&calls==3);
 assert(!activity.TryWithGeneration(latest,[]{return false;}));
 // A second writer cannot enter an already-held transaction, even when it
 // presents the same generation. The callback must not wait for that writer.
 bool competingCalled=false;
 assert(activity.TryWithGeneration(latest,[&]{
  std::thread contender([&]{
   assert(!activity.TryWithGeneration(latest,[&]{competingCalled=true;return true;}));
  });
  contender.join();
  return true;
 }));
 assert(!competingCalled&&activity.Generation()==latest);
 assert(activity.TryWithGeneration(latest,[&]{
  assert(!activity.TryWithGeneration(latest,operation));
  return true;
 }));
 assert(calls==3);
 std::cout<<"ORIGINAL_UNIT_PUBLICATION_WRITE_SCOPE_PASS: stale, active and reentrant publication rejected\n";
}

static void TestUnitLifecycle(){
 constexpr uint32_t oldWorld=0x100000,newWorld=0x180000,slotOffset=0x49D0;
 constexpr uint32_t stack=0x130000;
 UnitFixture memory;
 OriginalUnitLifecycle lifecycle;
 const auto prepare=[&](uint32_t world,uint32_t offset,uint32_t objects,uint32_t index,bool linked){
   const uint32_t unit=world+offset,header=objects+0x1000,records=header+0x100;
   memory.Write32(0x2D45D4,world);
   memory.Write32(world+0x5AE0,0x1C);
   memory.Write32(world+0x5AE4,0x1D);
   memory.Write32(world+0x5AEC,0x100);
   memory.Write32(world+0x5CB4,linked?objects:0);
   memory.Write32(unit,0x1C);
   memory.Write32(unit+4,index);
   memory.Write32(unit+8,index);
   memory.Write32(unit+0x38,linked?1:0);
   memory.Write32(unit+0xC,header);
   memory.Write32(unit+0x14,objects);
   memory.Write32(header,24);
   memory.Write32(header+0x90,1);
   memory.Write32(header+0x1C,records);
   memory.Write32(objects,0x28EA60);
   memory.Write32(objects+0xD0,records);
   memory.Write32(objects+0xB0,0);
   memory.Write32(stack+4,unit);
   return unit;
 };
 const auto remove=[&] {
   const uint32_t unit=prepare(oldWorld,slotOffset,0x110000,7,true);
   memory.Write32(stack,0x001EB6DC); // ordinary unlink path
   assert(lifecycle.BeforeUnlink(memory,stack).slot==-1);
   memory.Write32(stack,0x001EBB6E); // early path, wrong unit slot
   assert(lifecycle.BeforeUnlink(memory,stack).slot==-1);
   memory.Write32(stack,0x001EBB62);
   std::thread foreign([&] { assert(lifecycle.BeforeUnlink(memory,stack).slot==-1); });
   foreign.join();
   const auto before=lifecycle.BeforeUnlink(memory,stack);
   assert(before.slot==0);
   memory.Write32(unit+0x38,0);
   assert(!lifecycle.AfterUnlink(memory,before)); // object is still in the world list
   memory.Write32(oldWorld+0x5CB4,0);
   assert(lifecycle.AfterUnlink(memory,before));
   assert(!lifecycle.ObserveRunningFrame(memory,oldWorld));
   assert(lifecycle.BeforeUnlink(memory,stack).slot==-1); // redundant teardown call
 };
 const auto relink=[&](uint32_t index,uint32_t offset,uint32_t scene,bool publish=true){
   constexpr uint32_t objects=0x190000;
   const uint32_t unit=prepare(newWorld,offset,objects,index,false);
   memory.Write32(newWorld+0x5AE4,0);
   memory.Write32(newWorld+0x5AEC,scene);
   assert(!lifecycle.BeforeLink(memory,stack)); // mapped memory alone is not a publication
   if(publish){
     memory.Write32(unit,0);
     const auto loading=lifecycle.BeforePoll(memory,unit);
     assert(loading==(offset==slotOffset?unit:0));
     memory.Write32(unit,0x1C);
     lifecycle.AfterPoll(memory,loading,1);
   }
   const auto candidate=lifecycle.BeforeLink(memory,stack);
   assert(candidate==((publish&&offset==slotOffset&&scene==0x100&&index==7)?unit:0));
   memory.Write32(unit+0x38,1);
   memory.Write32(newWorld+0x5CB4,objects);
   lifecycle.AfterLink(memory,candidate);
   assert(!lifecycle.ObserveRunningFrame(memory,newWorld));
   memory.Write32(newWorld+0x5AE4,0x1D);
 };
 remove();
 relink(7,slotOffset,0x100,false);
 assert(!lifecycle.ObserveRunningFrame(memory,newWorld));
 remove();
 relink(8,slotOffset,0x100); // different authored index
 assert(!lifecycle.ObserveRunningFrame(memory,newWorld));
 remove();
 relink(7,0x5250,0x100); // same authored index, different role
 assert(!lifecycle.ObserveRunningFrame(memory,newWorld));
 remove();
 relink(7,slotOffset,0x200); // same role and index, different scene
 assert(!lifecycle.ObserveRunningFrame(memory,newWorld));
 remove();
 relink(7,slotOffset,0x100);
 memory.Write32(newWorld+0x5CB4,0);
 assert(!lifecycle.ObserveRunningFrame(memory,newWorld)); // lost membership after link
 remove();
 relink(7,slotOffset,0x100);
 assert(lifecycle.ObserveRunningFrame(memory,newWorld));
 assert(!lifecycle.ObserveRunningFrame(memory,newWorld));
 std::cout<<"ORIGINAL_EARLY_UNIT_UNLINK_AND_RELINK_FIXTURE_PASS\n";
}

static void TestPostFrameApplicationScene(){
 constexpr OriginalFrameSceneScope first{17,0x100000,0,1};
 constexpr OriginalFrameSceneScope nextStage{17,0x100000,0,2};
 constexpr OriginalFrameSceneScope nextLaunch{18,0x100000,0,1};
 OriginalPostFrameSceneGate scene;
 for(unsigned i=0;i<29;++i){
  scene.Observe(first);assert(!scene.Matches(first));
 }
 scene.Observe(first);assert(scene.Matches(first));
 assert(!scene.Matches(nextStage)&&!scene.Matches(nextLaunch));
 // Same world address cannot retain the preceding stage's 30 samples.
 scene.Observe(nextStage);
 assert(!scene.Matches(first)&&!scene.Matches(nextStage));
 for(unsigned i=0;i<28;++i)scene.Observe(nextStage);
 assert(!scene.Matches(nextStage));
 scene.Observe(nextStage);assert(scene.Matches(nextStage));
 // A new launch with the same world address and later an absent source.
 for(unsigned i=0;i<30;++i)scene.Observe(nextLaunch);
 assert(scene.Matches(nextLaunch));
 scene.Observe({});
 assert(!scene.Matches(nextLaunch));
 for(unsigned i=0;i<29;++i)scene.Observe(nextLaunch);
 assert(!scene.Matches(nextLaunch));
 scene.Observe(nextLaunch);assert(scene.Matches(nextLaunch));
 std::thread foreign([&]{
  scene.Reset();scene.Observe(first);assert(!scene.Matches(nextLaunch));
 });
 foreign.join();assert(scene.Matches(nextLaunch));
 scene.Reset();assert(!scene.Matches(nextLaunch));
 std::cout<<"ORIGINAL_POST_FRAME_APPLICATION_SCENE_PASS: exact stage/episode at same address, 30 observations, absent source resets; synthetic only\n";
}

static void TestOriginalCheckpointSource(){
 UnitFixture memory;
 constexpr uint32_t world=0x100000,header=0x120000;
 constexpr OriginalFrameSceneScope scope{17,world,0,1};
 memory.Write32(0x2D45D4u,world);
 memory.Write32(world+0x5AE0u,0x1Cu);
 memory.Write32(world+0x5AE4u,0x1Du);
 memory.Write32(world+0x5AECu,0x100u);
 memory.Write32(world+0x30u,0x28CFE0u);
 memory.Write32(world+0x30u+0xC4u,2u);
 memory.Write32(world+0x5AF4u,header);
 memory.bytes[header+0x11u]=7;
 OriginalCheckpointState absent{},first{},next{};
 assert(ReadOriginalCheckpointState(memory,scope,absent)&&!absent.live&&absent.unit==0);
 memory.bytes[0x2F3BF8u]=1;
 memory.Write32(0x2A7EDCu,2u);
 const auto before=memory.bytes;
 assert(ReadOriginalCheckpointState(memory,scope,first)&&first.live&&first.unit==2);
 assert(memory.bytes==before&&IsOriginalCheckpointAdvance(absent,first));
 assert(!IsOriginalCheckpointAdvance(first,first));
 memory.Write32(0x2A7EDCu,3u);
 assert(ReadOriginalCheckpointState(memory,scope,next)&&IsOriginalCheckpointAdvance(first,next));
 assert(!IsOriginalCheckpointAdvance(next,first));
 assert(!ReadOriginalCheckpointState(memory,{17,world,0,0},next));
 memory.Write32(0x2A7EDCu,8u);
 assert(!ReadOriginalCheckpointState(memory,scope,next));
 memory.Write32(0x2A7EDCu,3u);
 memory.bytes[0x2F3BF8u]=2;
 assert(!ReadOriginalCheckpointState(memory,scope,next));
 memory.bytes[0x2F3BF8u]=1;
 memory.Write32(world+0x5AF4u,0xFFFFFFF0u);
 assert(!ReadOriginalCheckpointState(memory,scope,next));
 memory.Write32(world+0x5AF4u,header);
 memory.Write32(world+0x5AE4u,0x1Eu);
 assert(!ReadOriginalCheckpointState(memory,scope,next));
 std::cout<<"ORIGINAL_CHECKPOINT_ADVANCE_SOURCE_PASS: new live unit and later advance, same-unit/rollback/unavailable rejected; synthetic only\n";
}

static void TestOriginalLocalNpcHitSource(){
 UnitFixture memory;
 constexpr uint32_t world=0x100000u,pool=0x130000u,victim=pool+0xA0u+3u*0x3C0u;
 constexpr uint32_t model=0x150000u,controller=0x160000u,attacker=world+0x30u;
 constexpr OriginalFrameSceneScope scope{18,world,0,1};
 memory.Write32(0x2D45D4u,world);
 memory.Write32(world+0x5AE0u,0x1Cu);
 memory.Write32(world+0x5AE4u,0x1Du);
 memory.Write32(world+0x5AECu,0x100u);
 memory.Write32(attacker,0x28CFE0u);
 memory.Write32(attacker+0xC4u,2u);
 memory.Write32(0x2D1980u,pool);
 memory.Write32(victim,0x28C000u);
 memory.Write32(victim+0x320u,model);
 memory.Write32(victim+0x324u,controller);
 memory.Write32(victim+0x2F0u,0x42C80000u); // 100
 OriginalLocalNpcHitSample before{},after{};
 const auto unchanged=memory.bytes;
 assert(ReadOriginalLocalNpcHitSample(memory,scope,victim,attacker,before));
 assert(memory.bytes==unchanged&&!IsOriginalLocalNpcHealthDecrease(before,before));
 assert(!ReadOriginalLocalNpcHitSample(memory,scope,victim,attacker+4,after));
 assert(!ReadOriginalLocalNpcHitSample(memory,scope,victim+4,attacker,after));
 assert(!ReadOriginalLocalNpcHitSample(memory,scope,pool+0xA0u+32u*0x3C0u,attacker,after));
 assert(!ReadOriginalLocalNpcHitSample(memory,{18,world,1,1},victim,attacker,after));
 memory.Write32(victim+0x2F0u,0x42480000u); // 50
 assert(ReadOriginalLocalNpcHitSample(memory,scope,victim,attacker,after));
 assert(IsOriginalLocalNpcHealthDecrease(before,after));
 assert(!IsOriginalLocalNpcDefeat(before,after));
 const auto nonterminal=after;
 memory.Write32(victim+0x324u,controller+4u);
 assert(ReadOriginalLocalNpcHitSample(memory,scope,victim,attacker,after));
 assert(!IsOriginalLocalNpcHealthDecrease(before,after));
 memory.Write32(victim+0x324u,0);
 assert(!ReadOriginalLocalNpcHitSample(memory,scope,victim,attacker,after));
 memory.Write32(victim+0x324u,controller);
 memory.Write32(victim+0x2F0u,0x7F800001u);
 assert(!ReadOriginalLocalNpcHitSample(memory,scope,victim,attacker,after));
 memory.Write32(victim+0x2F0u,0xBF800000u); // negative finite after native hit
 assert(ReadOriginalLocalNpcHitSample(memory,scope,victim,attacker,after));
 assert(IsOriginalLocalNpcHealthDecrease(before,after));
 assert(IsOriginalLocalNpcDefeat(before,after));
 const auto terminal=after;
 // Match the existing NPC source's terminal-health definition, but
 // require a real health decrease and unchanged source membership.
 for(uint32_t hp:{0u,0x80000000u,0xbf800000u}){
  auto candidate=nonterminal;candidate.healthBits=hp;
  assert(IsOriginalLocalNpcDefeat(before,candidate));
 }
 for(bool dying:{false,true}){
  auto candidate=nonterminal;
  candidate.dying=dying;candidate.dead=!dying;
  assert(IsOriginalLocalNpcDefeat(before,candidate));
  candidate.healthBits=before.healthBits;
  assert(!IsOriginalLocalNpcDefeat(before,candidate));
 }
 auto wrongMember=terminal;++wrongMember.controller;
 assert(!IsOriginalLocalNpcDefeat(before,wrongMember));
 auto wrongValue=terminal;wrongValue.healthBits=0x7f800001u;
 assert(!IsOriginalLocalNpcDefeat(before,wrongValue));
 OriginalNpcHitPending pending{};
 OriginalBoundarySnapshot idle{},changed{0x20000u,0,0},busy{1u,0,0};
 assert(pending.Record(scope,idle,100,before,terminal));
 assert(pending.observedAt==100&&pending.defeatAt==100);
 assert(pending.Record(scope,idle,101,before,nonterminal));
 assert(pending.observedAt==101&&pending.defeatAt==100);
 assert(!pending.Record(scope,idle,102,before,before));
 assert(pending.defeatAt==100);
 assert(pending.Record(scope,changed,103,before,nonterminal));
 assert(pending.observedAt==103&&!pending.defeatAt);
 assert(!pending.Record(scope,busy,104,before,terminal));
 assert(pending.Record(scope,changed,105,before,terminal));
 auto other=scope;++other.episode;
 assert(pending.Record(other,changed,106,before,nonterminal));
 assert(!pending.defeatAt);
 assert(pending.Record(other,changed,107,before,terminal));
 assert(!pending.Record(other,changed,106,before,nonterminal));
 assert(!pending.observedAt&&!pending.defeatAt);
 std::cout<<"ORIGINAL_LOCAL_NPC_DEFEAT_REFRESH_SOURCE_PASS terminal source and one-frame coalescing, independent membership, boundary and rollback; synthetic only\n";
 auto alreadyDying=before;alreadyDying.dying=true;
 assert(!IsOriginalLocalNpcHealthDecrease(alreadyDying,after));
 assert(!IsOriginalLocalNpcDefeat(alreadyDying,after));
 memory.Write32(world+0x5AE4u,0x1Eu);
 assert(!ReadOriginalLocalNpcHitSample(memory,scope,victim,attacker,after));
 std::cout<<"ORIGINAL_LOCAL_NPC_HIT_SOURCE_PASS: local attacker, same AI pool member, health decrease, no writes; synthetic only\n";
}

int main(){
 TestOriginalLocalNpcHitSource();
 TestOriginalCheckpointSource();
 TestPostFrameApplicationScene();
 TestUnitMembership();
 TestAuthoredPropResolution();
 TestUnitLifecycle();
 TestPublicationWriteScope();
 OriginalPostFrameGate gate;
 {
  const OriginalPostFrameGate::Dispatch outer(gate);
  assert(outer);
  gate.Reset();
  {const OriginalPostFrameGate::Dispatch nested(gate);assert(!nested);}
  const OriginalPostFrameGate::Dispatch again(gate);
  assert(!again);
 }
 std::thread foreignDispatch([&]{
  const OriginalPostFrameGate::Dispatch foreign(gate);
  assert(!foreign);
 });
 foreignDispatch.join();
 {const OriginalPostFrameGate::Dispatch next(gate);assert(next);}
 const OriginalPostFrameSample valid{0x100000,0x120000,0x140000,0x150000,0x1C,0x1D,2,0x28CFE0};
 assert(!gate.Observe(valid,false));
 for(unsigned n=0;n<29;n++)assert(!gate.Observe(valid,true));
 assert(gate.StableOriginalFrames()==29u);
 assert(gate.Observe(valid,true));
 for(unsigned n=0;n<500;n++)assert(!gate.Observe(valid,true));
 assert(!gate.OriginalPlayer2Ready());
 bool foreignSaw=false;
 std::thread wrongThread([&]{
  foreignSaw=gate.Observe(valid,true);
  assert(gate.StableOriginalFrames()==0u);
  gate.Reset(); // foreign caller cannot reset the real game-thread state
 });wrongThread.join();
 assert(!foreignSaw&&gate.StableOriginalFrames()==30u);
 auto unloading=valid;unloading.unloadPhase=0x1E;
 assert(!gate.Observe(unloading,true)&&gate.StableOriginalFrames()==0u);
 for(unsigned n=0;n<29;n++)assert(!gate.Observe(valid,true));
 assert(gate.Observe(valid,true));
 auto bad=valid;bad.localKind=1;
 assert(!gate.Observe(bad,true)&&gate.StableOriginalFrames()==0);
 for(unsigned n=0;n<29;n++)assert(!gate.Observe(valid,true));
 assert(gate.Observe(valid,true));
 bad=valid;bad.world++;
 assert(!gate.Observe(bad,true));
 assert(gate.StableOriginalFrames()==1);
 for(unsigned n=0;n<28;n++)assert(!gate.Observe(bad,true));
 assert(gate.Observe(bad,true));
 bad=valid;bad.localVtable=0x28CFD0;
 assert(!gate.Observe(bad,true)&&gate.StableOriginalFrames()==0);
 bad=valid;bad.corePhase=0x1B;
 assert(!gate.Observe(bad,true)&&gate.StableOriginalFrames()==0);
 bad=valid;bad.physics=0;
 assert(!gate.Observe(bad,true));
 bad=valid;bad.owner=0;
 assert(!gate.Observe(bad,true));
 bad=valid;bad.npcPool=0;
 assert(!gate.Observe(bad,true));
 gate.Reset();assert(gate.StableOriginalFrames()==0);
 std::cout<<"ORIGINAL_POST_1F1080_FRAME_SOURCE_GATE_PASS\n";
}
