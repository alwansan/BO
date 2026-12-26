#include "room_original_host_setup_tick.hpp"
#include <cassert>
#include <functional>
#include <iostream>
#include <map>
#include <thread>
using namespace blackcoop;
struct MockEngine {
 uint64_t scene=99;uint32_t corePhase=0x1Cu;
 std::map<uint32_t,uint32_t> words{{0x2D45D4u,0x300000u},
   {0x2D12B8u,0x400000u},{0x300030u,0x28CFE0u},
   {0x3000F4u,2u}};
 uint32_t actor=0,owner=0,completeAt=3u,completion=1u;unsigned calls=0,entered=0,left=0;
 bool enterOk=true,callOk=true,restoreOk=true,fullOk=true,throwing=false;
 bool enterThrows=false,restoreThrows=false;
 uint64_t OriginalScene()const{return scene;}
 uint32_t CorePhase(uint32_t)const{return corePhase;}
 bool OwnsMaterializedActor(uint32_t a,uint32_t n)const{
  return a==actor&&n==0x900u;
 }
 bool OwnsOriginalCamera(uint32_t a,uint32_t n)const{
  return a==owner&&n==0x16C0u;
 }
 bool Read32(uint32_t a,uint32_t& v)const{
  auto i=words.find(a);if(i==words.end())return false;
  v=i->second;return true;
 }
 bool EnterOwnedOriginalContext(const OriginalSetupScene& s){
  ++entered;if(enterThrows)throw 2;
  return enterOk&&s.ownedActor==actor&&s.ownedOwner==owner;
 }
 bool EnterOwnedOriginalHumanContext(const OriginalSetupScene& s){
  return EnterOwnedOriginalContext(s);
 }
 bool GuestSetup1E0E40(uint32_t world,uint32_t eax,uint32_t& out){
  assert(world==0x300000u&&eax==0);++calls;
  if(throwing)throw 1;
   out=calls>=completeAt?completion:0u;return callOk;
 }
 bool RestoreOriginalP1(const OriginalSetupScene&){
  ++left;if(restoreThrows)throw 3;return restoreOk;
 }
 bool FullP1Restored(const OriginalSetupScene&){return fullOk;}
};
static OriginalSetupScene scoped(uint8_t peer){
 const uint32_t a=0x500000u+peer*0x40000u;
 return {99,17,0x300000,0x300030,0x400000,a,a+0x10000u,peer};
}
int main(){
 for(unsigned stage=0;stage<6;++stage){
  struct Adapter:MockEngine {
   unsigned ready=0,updates=0;
   bool ReadyForOriginalHumanUpdate(const OriginalSetupScene&,uint32_t){++ready;return true;}
   bool CallOriginalHumanUpdate(const OriginalSetupScene&,uint32_t){++updates;return true;}
   Adapter* operator&(){return nullptr;}
  } e;
  auto s=scoped(2);e.actor=s.ownedActor;e.owner=s.ownedOwner;e.completeAt=1;
  auto substitute=e;
  OriginalHumanSetupTick lane;
  assert(lane.Bind(e,s));
  if(stage==0){
   assert(!lane.Bind(substitute,s)&&lane.Quarantined());
   assert(lane.AfterVerifiedEngineTeardown(true)&&lane.Bind(substitute,s));
  }else if(stage==1){
   assert(lane.Tick(substitute,1)==OriginalSetupState::Quarantined);
  }else if(stage==2){
   assert(lane.Tick(e,1)==OriginalSetupState::SetupFinished);
   assert(!lane.ReadyForPhysicsNow(substitute)&&lane.Quarantined());
  }else if(stage==3){
   OriginalHumanUpdateTick tick;
   assert(tick.Tick(e,s,1)==OriginalHumanUpdateStatus::Updated);
   assert(tick.Tick(substitute,s,2)==OriginalHumanUpdateStatus::Quarantined);
  }else{
   OriginalSetupFrameScheduler scheduler;
   assert(scheduler.Bind(e,s,3));
   std::array<Adapter*,3> io{std::addressof(substitute),nullptr,nullptr};
   if(stage==4)assert(scheduler.Tick(io,1)==OriginalSetupState::Quarantined);
   else{
    assert(scheduler.Tick<Adapter>({std::addressof(e),nullptr,nullptr},1)==OriginalSetupState::SetupFinished);
    assert(scheduler.TickHumans(io,2)==OriginalHumanUpdateStatus::Quarantined);
   }
   assert(scheduler.Quarantined());
  }
  assert(!substitute.entered&&!substitute.ready&&!substitute.updates&&!substitute.left);
 }
 std::cout<<"Adapter substitution: 6 synthetic cases passed\n";
 {
  struct Nested:MockEngine {
   std::function<void()> callback;
   unsigned updates=0;
   void fire(){auto fn=std::move(callback);callback=nullptr;if(fn)fn();}
   bool GuestSetup1E0E40(uint32_t world,uint32_t eax,uint32_t& out){
    fire();return MockEngine::GuestSetup1E0E40(world,eax,out);
   }
   bool ReadyForOriginalHumanUpdate(const OriginalSetupScene&,uint32_t){fire();return true;}
   bool CallOriginalHumanUpdate(const OriginalSetupScene&,uint32_t){++updates;fire();return true;}
  } e;
  auto s=scoped(2);e.actor=s.ownedActor;e.owner=s.ownedOwner;e.completeAt=1;
  OriginalSetupFrameScheduler scheduler;
  std::array<Nested*,3> io{&e,nullptr,nullptr};
  assert(scheduler.Bind(e,s,3));
  auto nested=[&]{
   assert(scheduler.Tick(io,10)==OriginalSetupState::Rejected);
   assert(scheduler.TickHumans(io,11)==OriginalHumanUpdateStatus::Rejected);
   io[0]=nullptr;
  };
  e.callback=nested;
  assert(scheduler.Tick(io,1)==OriginalSetupState::SetupFinished);
  io[0]=&e;
  e.callback=nested;
  assert(scheduler.TickHumans(io,2)==OriginalHumanUpdateStatus::Updated);
  assert(e.calls==1&&e.updates==1&&e.left==2);
  OriginalHumanSetupTick setup;
  assert(setup.Bind(e,s));
  e.callback=[&]{
   assert(!setup.AfterVerifiedEngineTeardown(true));
   assert(setup.Tick(e,10)==OriginalSetupState::Rejected);
   assert(!setup.Bind(e,s));
  };
  assert(setup.Tick(e,1)==OriginalSetupState::SetupFinished);
  assert(setup.AfterVerifiedEngineTeardown(true));
  OriginalHumanUpdateTick update;
  e.callback=[&]{
   e.callback=[&]{assert(update.Tick(e,s,10)==OriginalHumanUpdateStatus::Rejected);};
  };
  assert(update.Tick(e,s,2)==OriginalHumanUpdateStatus::Updated);
  assert(update.Tick(e,s,3)==OriginalHumanUpdateStatus::Updated);
  assert(e.calls==2&&e.updates==3&&e.left==5);
  struct ThrowReadback:MockEngine {
   bool FullP1Restored(const OriginalSetupScene&){throw 4;}
  } fault;
  fault.actor=s.ownedActor;fault.owner=s.ownedOwner;
  assert(setup.Bind(fault,s));
  assert(setup.Tick(fault,1)==OriginalSetupState::Quarantined);
  assert(setup.Tick(fault,2)==OriginalSetupState::Quarantined);
  assert(fault.left==1&&fault.calls==1);
 }
 OriginalHumanSetupLanes all;
 assert(!all.At(1)&&!all.At(5));
 for(uint8_t peer=2;peer<=4;peer++){
  auto *ticker=all.At(peer);MockEngine e;const auto s=scoped(peer);
  e.actor=s.ownedActor;e.owner=s.ownedOwner;
  assert(ticker->Bind(e,s));
  assert(ticker->Tick(e,1)==OriginalSetupState::Waiting);
  assert(ticker->Tick(e,1)==OriginalSetupState::Rejected);
  assert(ticker->Tick(e,2)==OriginalSetupState::Waiting);
  assert(ticker->Tick(e,3)==OriginalSetupState::SetupFinished);
  assert(ticker->ReadyForPhysics()&&ticker->ReadyForPhysicsNow(e)&&e.calls==3&&e.left==3);
  assert(ticker->Tick(e,4)==OriginalSetupState::SetupFinished&&e.calls==3);
  auto different=s;different.ownedActor+=16;
  assert(!ticker->Bind(e,different)&&ticker->Quarantined());
  assert(ticker->Tick(e,5)==OriginalSetupState::Quarantined);
  assert(!ticker->AfterVerifiedEngineTeardown(false));
  assert(ticker->AfterVerifiedEngineTeardown(true));
 }
  for(int mode=0;mode<8;mode++){
  MockEngine e;const auto s=scoped(2);e.actor=s.ownedActor;e.owner=s.ownedOwner;
  OriginalHumanSetupTick t;assert(t.Bind(e,s));
  if(mode==0)e.enterOk=false;
  if(mode==1)e.callOk=false;
  if(mode==2)e.restoreOk=false;
  if(mode==3)e.fullOk=false;
  if(mode==4)e.throwing=true;
  if(mode==5)e.enterThrows=true;
   if(mode==6)e.restoreThrows=true;
   if(mode==7){e.completeAt=1;e.completion=2;}
  assert(t.Tick(e,1)==OriginalSetupState::Quarantined);
  assert(e.left==1); // even after partial/throwing entry; no blind restore retry
  assert(t.Quarantined()&&!t.ReadyForPhysics());
 }
 {MockEngine e;const auto s=scoped(2);e.actor=s.ownedActor;e.owner=s.ownedOwner;
  e.completeAt=601;OriginalHumanSetupTick t;assert(t.Bind(e,s));
  for(uint32_t i=1;i<600;i++)assert(t.Tick(e,i)==OriginalSetupState::Waiting);
  assert(t.Tick(e,600)==OriginalSetupState::TimedOut);
  assert(t.Attempts()==600&&e.calls==600);
  assert(t.Tick(e,601)==OriginalSetupState::TimedOut&&e.calls==600);
 }
 {MockEngine e;const auto s=scoped(2);e.actor=s.ownedActor;e.owner=s.ownedOwner;
  OriginalHumanSetupTick t;assert(t.Bind(e,s));
  std::thread outsider([&]{assert(t.Tick(e,1)==OriginalSetupState::Rejected);});
  outsider.join();
  e.words[0x2D12B8]=0xA00000u;
  assert(t.Tick(e,1)==OriginalSetupState::Quarantined&&e.calls==0);
 }
 {MockEngine e;const auto s=scoped(2);e.actor=s.ownedActor;e.owner=s.ownedOwner;
  e.completeAt=1;OriginalHumanSetupTick t;assert(t.Bind(e,s));
  assert(t.Tick(e,1)==OriginalSetupState::SetupFinished&&t.ReadyForPhysicsNow(e));
  e.fullOk=false;assert(!t.ReadyForPhysicsNow(e)&&t.Quarantined());
 }
 {
  OriginalSetupFrameScheduler scheduler;
  std::array<MockEngine,3> engines{};
  std::array<MockEngine*,3> io{&engines[0],&engines[1],&engines[2]};
  for(uint8_t p=2;p<=4;p++){
   auto s=scoped(p);auto& e=engines[p-2];e.actor=s.ownedActor;e.owner=s.ownedOwner;
   e.completeAt=p;
   assert(scheduler.Bind(e,s,15));
  }
  for(uint32_t frame=1;frame<=4;frame++){
   auto result=scheduler.Tick(io,frame);
   assert(result==(frame==4?OriginalSetupState::SetupFinished:OriginalSetupState::Waiting));
  }
  assert(engines[0].calls==2&&engines[1].calls==3&&engines[2].calls==4);
  assert(scheduler.Tick(io,4)==OriginalSetupState::Rejected);
  engines[1].fullOk=false;
  assert(scheduler.Tick(io,5)==OriginalSetupState::Quarantined&&scheduler.Quarantined());
 }
 {
  OriginalSetupFrameScheduler scheduler;std::array<MockEngine,3> engines{};
  std::array<MockEngine*,3> io{&engines[0],&engines[1],&engines[2]};
  for(uint8_t p=2;p<=4;p++){
   auto s=scoped(p);auto& e=engines[p-2];e.actor=s.ownedActor;e.owner=s.ownedOwner;
   assert(scheduler.Bind(e,s,15));
  }
  engines[0].restoreOk=false;
  assert(scheduler.Tick(io,1)==OriginalSetupState::Quarantined);
  assert(engines[1].calls==0&&engines[2].calls==0);
 }
 {
  // All previously bound participants are checked before the next
  // setup round. A changed source scope of the last lane must not
  // cause another setup/restore round for the earlier two lanes.
  OriginalSetupFrameScheduler scheduler;
  std::array<MockEngine,3> engines{};
  std::array<MockEngine*,3> io{&engines[0],&engines[1],&engines[2]};
  for(uint8_t p=2;p<=4;p++){
   const auto s=scoped(p);auto& e=engines[p-2];
   e.actor=s.ownedActor;e.owner=s.ownedOwner;
   assert(scheduler.Bind(e,s,15));
  }
  assert(scheduler.Tick(io,1)==OriginalSetupState::Waiting);
  for(const auto& e:engines)assert(e.calls==1&&e.entered==1&&e.left==1);
  engines[2].scene=100;
  assert(scheduler.Tick(io,2)==OriginalSetupState::Quarantined);
  for(const auto& e:engines)assert(e.calls==1&&e.entered==1&&e.left==1);
  assert(scheduler.Quarantined());
  engines[2].scene=99;
  assert(scheduler.Tick(io,3)==OriginalSetupState::Quarantined);
  for(const auto& e:engines)assert(e.calls==1&&e.entered==1&&e.left==1);
  std::cout<<"ORIGINAL_SETUP_ALL_BINDINGS_PREFLIGHT_PASS: synthetic lanes; no additional entry on retired scope; NO_LIVE_GUEST_CALL\n";
 }
 {
  struct UpdateIO:MockEngine {
   bool ready=false;unsigned updates=0;
   bool ReadyForOriginalHumanUpdate(const OriginalSetupScene&,uint32_t){return ready;}
   bool CallOriginalHumanUpdate(const OriginalSetupScene&,uint32_t){++updates;return callOk;}
  } e;
  const auto s=scoped(2);e.actor=s.ownedActor;e.owner=s.ownedOwner;
  OriginalHumanUpdateTick tick;
  assert(tick.Tick(e,s,1)==OriginalHumanUpdateStatus::Rejected&&e.entered==0);
  e.ready=true;
  assert(tick.Tick(e,s,1)==OriginalHumanUpdateStatus::Updated&&e.updates==1&&e.left==1);
  assert(tick.Tick(e,s,1)==OriginalHumanUpdateStatus::Rejected);
  e.callOk=false;
  assert(tick.Tick(e,s,2)==OriginalHumanUpdateStatus::Quarantined&&e.left==2);
  assert(tick.Tick(e,s,3)==OriginalHumanUpdateStatus::Quarantined&&e.updates==2);
 }
 {
  struct UpdateIO:MockEngine {
   bool ready=true;unsigned updates=0;
   bool ReadyForOriginalHumanUpdate(const OriginalSetupScene&,uint32_t){return ready;}
   bool CallOriginalHumanUpdate(const OriginalSetupScene&,uint32_t){++updates;return callOk;}
  };
  OriginalSetupFrameScheduler scheduler;
  std::array<UpdateIO,3> engines{};
  std::array<UpdateIO*,3> io{&engines[0],&engines[1],&engines[2]};
  for(uint8_t p=2;p<=4;p++){
   const auto s=scoped(p);auto& e=engines[p-2];
   e.actor=s.ownedActor;e.owner=s.ownedOwner;e.completeAt=1;
   assert(scheduler.Bind(e,s,15));
  }
  assert(scheduler.TickHumans(io,1)==OriginalHumanUpdateStatus::Rejected);
  assert(scheduler.Tick(io,1)==OriginalSetupState::SetupFinished);
  assert(scheduler.TickHumans(io,1)==OriginalHumanUpdateStatus::Rejected);
  engines[2].ready=false;
  assert(scheduler.TickHumans(io,2)==OriginalHumanUpdateStatus::Rejected);
  for(const auto& e:engines)assert(e.updates==0);
  engines[2].ready=true;
  assert(scheduler.TickHumans(io,2)==OriginalHumanUpdateStatus::Rejected);
  assert(scheduler.TickHumans(io,3)==OriginalHumanUpdateStatus::Updated);
  for(const auto& e:engines)assert(e.updates==1&&e.left==2);
  assert(scheduler.TickHumans(io,3)==OriginalHumanUpdateStatus::Rejected);
  engines[1].callOk=false;
  assert(scheduler.TickHumans(io,4)==OriginalHumanUpdateStatus::Quarantined);
  assert(engines[0].updates==2&&engines[1].updates==2&&engines[2].updates==1);
  assert(engines[1].left==3);
  assert(scheduler.TickHumans(io,5)==OriginalHumanUpdateStatus::Quarantined);
 }
 {
  struct SourceIO {
   uint32_t source=0x600000u;
   uint64_t ctlGen=1,firstGen=2,extraGen=3;
   bool owned=true;
   unsigned reads=0,revokeAt=0,fault=0;
   bool Read32(uint32_t p,uint32_t& v){
    if(p!=0x7000A8u)return false;
    v=source;
    if(++reads==revokeAt){
     switch(fault){
      case 0:++ctlGen;break;
      case 1:++firstGen;break;
      case 2:++extraGen;break;
      case 3:owned=false;break;
      default:throw 1;
     }
    }
    return true;
   }
   uint64_t ControllerGeneration(uint32_t p){return p==0x700000u?ctlGen:0;}
   uint64_t InputGeneration(uint32_t p){return p==0x600000u?firstGen:p==0x800000u?extraGen:0;}
   bool OwnsHumanInput(uint32_t p){return owned&&p==0x800000u;}
   uint32_t* MapControllerSource(uint32_t p){return p==0x700000u?&source:nullptr;}
  } io;
  {
   struct Redirect:SourceIO {
    uint32_t unrelated=0x800000u;
    bool redirect=false;
    uint32_t* MapControllerSource(uint32_t p){
     return redirect?&unrelated:SourceIO::MapControllerSource(p);
    }
   } probe;
   OriginalHumanControllerSource test;
   assert(test.Enter(probe,0x700000u,0x800000u));
   assert(test.Active(probe,0x700000u,0x800000u,0x800000u));
   probe.redirect=true;
   assert(!test.Active(probe,0x700000u,0x800000u,0x800000u));
   assert(!test.Restore(probe)&&test.Quarantined());
   assert(probe.unrelated==0x800000u&&probe.source==0x800000u);
  }
  for(unsigned read=2;read<=6;++read)for(unsigned fault=0;fault<5;++fault){
   SourceIO probe;probe.revokeAt=read;probe.fault=fault;
   OriginalHumanControllerSource test;
   bool accepted=false;
   try{
    accepted=test.Enter(probe,0x700000u,0x800000u);
    if(read>=4){
     assert(accepted);
     accepted=false;
     accepted=test.Restore(probe);
    }
   }catch(int){assert(fault==4);}
   assert(probe.source==((read==2||read==6)?0x600000u:0x800000u));
   assert(!accepted&&test.Quarantined()==(read>=3));
  }
  OriginalHumanControllerSource scope;
  io.owned=false;
  assert(!scope.Enter(io,0x700000u,0x800000u)&&io.source==0x600000u);
  io.owned=true;
  assert(scope.Enter(io,0x700000u,0x800000u)&&io.source==0x800000u);
  assert(!scope.Enter(io,0x700000u,0x800000u));
  assert(scope.Restore(io)&&io.source==0x600000u);
  io.source=0;
  assert(scope.Enter(io,0x700000u,0x800000u)&&io.source==0);
  assert(scope.Active(io,0x700000u,0x800000u,0));
  assert(!scope.Active(io,0x700000u,0x800000u,0x800000u));
  assert(scope.Restore(io)&&io.source==0);
  io.source=0x600000u;
  assert(scope.Enter(io,0x700000u,0x800000u));
  ++io.firstGen;
  assert(!scope.Active(io,0x700000u,0x800000u,0x800000u));
  assert(!scope.Restore(io)&&scope.Quarantined()&&io.source==0x800000u);
 }
 {
  struct PadIO {
   std::map<uint32_t,uint32_t> words;
   uint32_t input=0x900000u;
    uint64_t generation=7;
    unsigned inputReads=0,revokeAt=0;
    bool owned=true,reuse=false,throws=false;
    bool Read32(uint32_t a,uint32_t& v){
     auto it=words.find(a);if(it==words.end())return false;v=it->second;
     if(a==input+0xCu&&++inputReads==revokeAt){
      if(throws)throw 1;
      if(reuse)++generation;else owned=false;
     }
     return true;
    }
    bool OwnsHumanInput(uint32_t p){return owned&&p==input;}
   uint64_t InputGeneration(uint32_t p){return p==input?generation:0;}
   uint32_t* MapOwnedPadWord(uint32_t p){return p==input?&words.at(p+0xCu):nullptr;}
  } io;
  const uint32_t manager=0x700000u,first=manager+0x98u,records=0x800000u;
  io.words[0x2D45E8u]=manager;
  for(uint32_t port=0;port<4;port++){
   const uint32_t pad=first+port*0x120u;
   io.words[pad]=0x28CE00u;io.words[pad+0x118u]=records;
   io.words[pad+0x11Cu]=port;io.words[records+port*32u]=2u;
  }
  for(uint8_t peer=2;peer<=4;peer++){
   OriginalHumanPadBinding bind;io.input=0x900000u+peer*0x100u;
   io.words[io.input+0xCu]=first;
   const uint32_t pad=first+(peer-1u)*0x120u;
   io.words[pad+0x11Cu]=0;
   assert(!bind.Bind(io,io.input,peer)&&io.words[io.input+0xCu]==first);
   io.words[pad+0x11Cu]=peer-1u;
   assert(bind.Bind(io,io.input,peer)&&bind.Active(io,io.input,peer));
   assert(io.words[io.input+0xCu]==pad);
   assert(bind.Bind(io,io.input,peer));
   io.words[pad+0x118u]=records+0x100u;
   assert(!bind.Active(io,io.input,peer));
    io.words[pad+0x118u]=records;
    uint32_t a=0,b=0;
    assert(bind.Resolve(io,io.input,peer,a,b)&&a==first&&b==pad);
    auto changed=io;
    changed.words[pad+0x118u]=changed.words[first+0x118u]=records+0x1000u;
    changed.words[records+0x1000u+(peer-1u)*32u]=2u;
    assert(!bind.Active(changed,io.input,peer)&&!bind.Bind(changed,io.input,peer));
   ++io.generation;
   assert(!bind.Bind(io,io.input,peer)&&bind.Quarantined());
  }
  for(bool reuse:{false,true})for(unsigned read=2;read<=5;++read){
   auto probe=io;probe.inputReads=0;probe.revokeAt=read;probe.reuse=reuse;
   auto& word=probe.words[probe.input+0xCu];word=first;
   OriginalHumanPadBinding binding;
   const bool bound=binding.Bind(probe,probe.input,4);
   if(read==2){assert(word==first&&!bound);continue;}
   if(read==3){assert(!bound&&binding.Quarantined());continue;}
   assert(bound);
   if(read==4){assert(!binding.Active(probe,probe.input,4));continue;}
   uint32_t a=0,b=0;
   assert(!binding.Resolve(probe,probe.input,4,a,b)&&!a&&!b);
  }
  auto failure=io;failure.inputReads=0;failure.revokeAt=3;failure.throws=true;
  failure.words[failure.input+0xCu]=first;
  OriginalHumanPadBinding uncertain;
  try{(void)uncertain.Bind(failure,failure.input,4);assert(false);}catch(int){}
  assert(uncertain.Quarantined()&&!uncertain.Bind(failure,failure.input,4));
  assert(io.words[first+0x11Cu]==0);
 }
 std::cout<<"ORIGINAL_BLACK_P2_P3_P4_MULTIFRAME_SETUP_CONTRACT_PASS_NO_LIVE_GUEST_CALL\n";
}
