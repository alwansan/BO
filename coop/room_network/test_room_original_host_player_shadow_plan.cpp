#include "room_original_host_player_shadow_plan.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <map>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>
using namespace blackcoop;
struct ShadowIO; // C++20 access check needs only a type, not its implementation
template<class T,class IO>
concept CanWriteShadowDirectly = requires(T& stage,IO& io,
  const OriginalPlayerStorageScene& scene,const OriginalPlayerStorageView& view) {
  stage.CopyIntoOwned(io,scene,view);
};
static_assert(!CanWriteShadowDirectly<OriginalHostPlayerShadowPlan,ShadowIO>,
              "P2 memory must only be materialized via quarantined Stage");
struct ShadowIO {
 std::vector<uint8_t> memory=std::vector<uint8_t>(0x700000);
 std::map<uint32_t,uint32_t> owned;
 uint64_t scene=9;unsigned writes=0;bool copyFailure=false,cameraFails=false,modelCopyFailure=false,inputCopyFailure=false;
 unsigned allocs=0,frees=0,cameraCalls=0,ownedWrites=0,ownedAttempts=0,failOwnedAttempt=0;
 unsigned revokeAt=0,change=0;
 ShadowIO(){
  owned={{0x500000,0x16C0},{0x503000,0x900},{0x504000,0x40},{0x505000,0x40},{0x506000,0x630}};
  set(0x2D45D4,0x100000);set(0x2D12B8,0x120000);
  set(0x2D45F4,0x140000);set(0x2D1980,0x150000);
  set(0x100030,0x28CFE0);set(0x100030+0xC4,2);
  set(0x100030+0x34C,0x200000);set(0x100030+0x350,0x201000);
  set(0x100030+0xB4,0x141111);set(0x100030+0x250,0x120110);
  set(0x120004,0x120800);
 }
 bool Span(uint32_t p,uint32_t n)const{return p>=0x10000&&uint64_t(p)+n<=memory.size();}
 bool Read32(uint32_t p,uint32_t& out)const{if(!Span(p,4))return false;std::memcpy(&out,memory.data()+p,4);return true;}
 bool CopyGuest(uint32_t p,void* dst,uint32_t n)const{if(copyFailure||(modelCopyFailure&&p==0x210000&&n==0x200)||(inputCopyFailure&&p==0x230000&&n==0x40)||!dst||!Span(p,n))return false;std::memcpy(dst,memory.data()+p,n);return true;}
 bool Owns(uint32_t p,uint32_t n)const{auto i=owned.find(p);return i!=owned.end()&&i->second==n;}
 bool OwnsActor(uint32_t p,uint32_t n)const{return n==0x900u&&Owns(p,n);}
 uint32_t Alloc(uint32_t size){
  static constexpr uint32_t addresses[]={0x500000,0x503000,0x504000,0x505000,0x506000};
  static constexpr uint32_t sizes[]={0x16C0,0x900,0x40,0x40,0x630};
  if(allocs>=5||sizes[allocs]!=size)return 0;
  return addresses[allocs++];
 }
 bool WriteOwned(uint32_t address,const void* src,uint32_t size){
  ++ownedAttempts;
  if((failOwnedAttempt&&ownedAttempts==failOwnedAttempt)||!src||
     !Owns(address,size)||!Span(address,size))return false;
  std::memcpy(memory.data()+address,src,size);
  if(++ownedWrites==revokeAt){
   if(change==0)++scene;
   else if(change==1)owned.erase(0x506000);
   else if(change==2)set(0x105AE0,0);
   else if(change==3)set(0x2D45F4,0);
   else set(0x210000,1);
  }
  return true;
 }
 bool Free(uint32_t address){
  if(!owned.erase(address))return false;
  ++frees;return true;
 }
 bool Camera(uint32_t address,uint32_t& result){
  ++cameraCalls;
  if(cameraFails||!Owns(address,0x16C0))return false;
  set(address,0x28D12C);set(address+0x790,0x28C3B8);
  result=address;return true;
 }
 void set(uint32_t p,uint32_t w){assert(Span(p,4));std::memcpy(memory.data()+p,&w,4);++writes;}
 uint64_t Scene()const{return scene;}
};
int main(){
 const OriginalPlayerStorageScene b{9,0x100000,0x120000,0x140000,0x150000};
 const OriginalPlayerStorageView t{0x500000,0x503000,0x504000,0x505000,0x506000,0x630};
 {
  ShadowIO io;OriginalHostPlayerShadowPlan p;
  assert(p.Prepare(io,b,t));
  auto bad=b;bad.npcs=b.physics+0x2970u;io.set(0x2D1980,bad.npcs);
  assert(!p.Prepare(io,bad,t)&&!p.Ready());
  io.set(0x2D1980,b.npcs);
  auto unaligned=t;unaligned.parts+=4;io.owned[unaligned.parts]=0x630;
  assert(!p.Prepare(io,b,unaligned)&&!p.Ready());
  assert(!io.allocs&&!io.ownedAttempts&&!io.cameraCalls);
 }
 {
  ShadowIO io;const auto before=io.memory;const unsigned writes=io.writes;
  OriginalHostPlayerShadowPlan p;uint32_t w=0;
  assert(p.Prepare(io,b,t)&&p.Ready());
  assert(before==io.memory&&writes==io.writes); // no original RAM writes
  assert(p.PreviewActorWord(0x30,w)&&w==0);
  assert(p.PreviewActorWord(0x34,w)&&w==t.actor+0x34);
  assert(p.PreviewActorWord(0x38,w)&&w==t.actor+0x34);
  assert(p.PreviewActorWord(0xB4,w)&&w==0);
  assert(p.PreviewActorWord(0x298,w)&&w==t.weapons);
  assert(p.PreviewActorWord(0x29C,w)&&w==0);
  assert(p.PreviewActorWord(0x34C,w)&&w==t.parts);
  assert(p.PreviewActorWord(0x350,w)&&w==t.parts+0x70);
  assert(p.PreviewActorWord(0x250,w)&&w==t.owner+0x110);
  assert(p.PreviewOwnerWord(4,w)&&w==t.owner+0x800);
  assert(!p.PreviewActorWord(0x8FF,w));
  p.Reset();assert(!p.Ready()&&!p.PreviewActorWord(0,w));
 }
 {ShadowIO io;io.set(b.core+0x30+0x320,0x210000);
  io.set(0x210000,0x1234ABCD);io.set(0x210000+0x1FC,0xABCD1234);
  const auto source=io.memory;const unsigned writes=io.writes;
  OriginalHostPlayerShadowPlan p;uint32_t w=0;
  assert(p.Prepare(io,b,t)&&p.Ready()&&p.ModelIsolated());
  assert(p.PreviewActorWord(0x320,w)&&w==t.parts+0x430);
  assert(p.PreviewModelWord(0,w)&&w==0x1234ABCD);
  assert(p.PreviewModelWord(0x1FC,w)&&w==0xABCD1234);
  assert(!p.PreviewModelWord(0x200,w));
  assert(io.memory==source&&io.writes==writes);
  p.Reset();assert(!p.ModelIsolated()&&!p.PreviewModelWord(0,w));
 }
 {ShadowIO io;io.set(b.core+0x30+0x320,0x210000);io.modelCopyFailure=true;
  OriginalHostPlayerShadowPlan p;
  assert(!p.Prepare(io,b,t)&&!p.Ready()&&!p.ModelIsolated());
 }
 {ShadowIO io;io.set(b.core+0x30+0x320,t.parts+0x430u);
  OriginalHostPlayerShadowPlan p;assert(!p.Prepare(io,b,t));
 }
 {ShadowIO io;io.set(b.core+0x30+0x320,0xFFFFFFF0u);
  OriginalHostPlayerShadowPlan p;assert(!p.Prepare(io,b,t));
 }
 {ShadowIO io;io.set(b.core+0x30+0x320,0x210000);
  OriginalHostPlayerStage stage;uint32_t w=0;
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::Prepared);
  assert(stage.Ready()&&stage.ModelIsolated());
  assert(stage.PreviewActorWord(0x320,w)&&w==stage.View().parts+0x430u);
  assert(stage.ReleaseConstructorOnly(io)==OriginalStorageStatus::Released);
  assert(io.frees==5&&io.owned.empty());
 }
 {ShadowIO io;io.set(b.core+0x354u,0x220000);
  io.set(0x220000+0xA8,0x230000);io.set(0x230000+0x0C,0x1234ABCD);
  io.set(0x230000+0x3C,0xABCD1234);io.set(b.core+0x30+0x274,0x230000);
  const auto source=io.memory;const unsigned writes=io.writes;
  OriginalHostPlayerShadowPlan p;uint32_t w=0;
  assert(p.Prepare(io,b,t)&&p.Ready()&&p.InputIsolated());
  assert(p.PreviewInputWord(0x0C,w)&&w==0x1234ABCD);
  assert(p.PreviewInputWord(0x3C,w)&&w==0xABCD1234);
  assert(p.PreviewActorWord(0x274,w)&&w==t.input);
  assert(!p.PreviewInputWord(0x40,w));
  assert(io.memory==source&&io.writes==writes);
  p.Reset();assert(!p.InputIsolated()&&!p.PreviewInputWord(0,w));
 }
 {ShadowIO io;io.set(b.core+0x354u,0x220000);
  io.set(0x220000+0xA8,0x230000);io.inputCopyFailure=true;
  OriginalHostPlayerShadowPlan p;
  assert(!p.Prepare(io,b,t)&&!p.Ready()&&!p.InputIsolated());
 }
 {ShadowIO io;io.set(b.core+0x354u,0x220000);
  io.set(0x220000+0xA8,t.input);
  OriginalHostPlayerShadowPlan p;assert(!p.Prepare(io,b,t));
 }
 {ShadowIO io;io.set(b.core+0x354u,0x220000);
  io.set(0x220000+0xA8,0xFFFFFFE0u);
  OriginalHostPlayerShadowPlan p;assert(!p.Prepare(io,b,t));
 }
 {ShadowIO io;io.set(b.core+0x354u,0x220000);
  io.set(0x220000+0xA8,0x230000);
  OriginalHostPlayerStage stage;
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::Prepared);
  assert(stage.Ready()&&stage.InputIsolated());
  assert(stage.ReleaseConstructorOnly(io)==OriginalStorageStatus::Released);
  assert(io.frees==5&&io.owned.empty());
 }
 {ShadowIO io;OriginalHostPlayerShadowPlan p;auto wrong=b;wrong.scene++;assert(!p.Prepare(io,wrong,t));}
 {ShadowIO io;OriginalHostPlayerShadowPlan p;auto wrong=t;wrong.actor=t.weapons;assert(!p.Prepare(io,b,wrong));}
 {ShadowIO io;OriginalHostPlayerShadowPlan p;auto wrong=t;wrong.actor=b.core+0x20;assert(!p.Prepare(io,b,wrong));}
 {ShadowIO io;OriginalHostPlayerShadowPlan p;io.set(b.core+0x30+0xC4,1);assert(!p.Prepare(io,b,t));}
 {ShadowIO io;OriginalHostPlayerShadowPlan p;io.set(b.core+0x30+0x34C,0);assert(!p.Prepare(io,b,t));}
 {ShadowIO io;OriginalHostPlayerShadowPlan p;io.set(b.core+0x30+0x34C,t.parts);assert(!p.Prepare(io,b,t));}
 {ShadowIO io;OriginalHostPlayerShadowPlan p;io.copyFailure=true;assert(!p.Prepare(io,b,t));assert(!p.Ready());}
 {ShadowIO io;OriginalHostPlayerShadowPlan p;bool returned=true;
  std::thread t2([&]{returned=p.Prepare(io,b,t);});t2.join();assert(!returned&&!p.Ready());}
 {ShadowIO io;OriginalHostPlayerStage stage;const auto source=io.memory;
  const unsigned before=io.writes;
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::Prepared);
  assert(stage.Ready()&&stage.View().actor==t.actor&&io.cameraCalls==1);
  uint32_t w=0;
  assert(stage.PreviewActorWord(0x34C,w)&&w==t.parts);
  assert(stage.PreviewActorWord(0x298,w)&&w==t.weapons);
  assert(io.writes==before+2);
  assert(std::memcmp(source.data()+b.core+0x30,io.memory.data()+b.core+0x30,0x900)==0);
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::AlreadyOwned);
  assert(stage.ReleaseConstructorOnly(io)==OriginalStorageStatus::Released);
  assert(io.frees==5&&io.owned.empty()&&!stage.Ready());
 }
 {ShadowIO io;io.copyFailure=true;OriginalHostPlayerStage stage;
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::ShadowRejected);
  assert(!stage.Ready()&&io.cameraCalls==1&&io.frees==5&&io.owned.empty());
 }
 {ShadowIO io;io.cameraFails=true;OriginalHostPlayerStage stage;
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::StorageRejected);
  assert(io.cameraCalls==1&&io.frees==5&&io.owned.empty());
 }
 {ShadowIO io;OriginalHostPlayerStage stage;OriginalHostPlayerStageStatus result{};
  std::thread foreign([&]{result=stage.Prepare(io,b);});foreign.join();
  assert(result==OriginalHostPlayerStageStatus::WrongThread&&io.cameraCalls==0);
 }
 {struct RevokeDuringInspection:ShadowIO {
   bool revokeInput=false;
   bool CopyGuest(uint32_t p,void* dst,uint32_t n){
    if(revokeInput)owned.erase(0x504000);
    return ShadowIO::CopyGuest(p,dst,n);
   }
  } io;
  io.set(b.core+0x30+0x320,0x210000);
  io.set(0x210000,0xDEADBEEFu);io.set(b.core+0x354u,0x220000);
  io.set(0x220000+0xA8u,0x230000);io.set(0x230000+0x0Cu,0x0BADF00Du);
  io.set(b.core+0x30+0x274u,0x230000);io.set(b.core+0x5AE0u,0x1Cu);
  OriginalHostPlayerStage stage;
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::Prepared);
  OriginalPlayerLinkExchangePlan beforeLink;
  assert(!stage.PrepareReadOnlyOriginalLinks(io,beforeLink));
  const auto prior=io.memory;
  assert(stage.Ready()&&stage.ModelIsolated()&&stage.InputIsolated());
  auto replacement=io;
  assert(stage.MaterializeOwned(replacement)==OriginalHostPlayerStageStatus::StorageRejected);
  assert(!replacement.ownedAttempts&&stage.Ready());
  assert(stage.MaterializeOwned(io)==OriginalHostPlayerStageStatus::Materialized);
  assert(stage.Materialized()&&!stage.Ready()&&io.ownedWrites==5);
  assert(stage.MaterializedView(io).actor==t.actor);
  {
   replacement=io;
   OriginalPlayerLinkExchangePlan pending;
   assert(!stage.MaterializedView(replacement).actor);
   assert(!stage.PrepareReadOnlyOriginalLinks(replacement,pending));
   io.revokeInput=true;
   assert(!stage.PrepareReadOnlyOriginalLinks(io,pending));
   assert(!pending.Ready()&&!stage.MaterializedView(io).actor);
   io.revokeInput=false;
   io.owned[t.input]=0x40;
  }
  for(uint32_t root:{0x2D45D4u,0x2D12B8u,0x2D45F4u,0x2D1980u}){
   uint32_t value=0;
   assert(io.Read32(root,value));
   io.set(root,value+16u);
   assert(!stage.MaterializedView(io).actor);
   io.set(root,value);
  }
  for(uint32_t p:{t.actor,t.owner,t.input,t.weapons,t.parts}){
   const auto size=io.owned.at(p);
   io.owned.erase(p);
   OriginalPlayerLinkExchangePlan invalid;
   assert(!stage.MaterializedView(io).actor);
   assert(!stage.PrepareReadOnlyOriginalLinks(io,invalid)&&!invalid.Ready());
   io.owned[p]=size;
  }
  OriginalPlayerLinkExchangePlan afterLink;
  const unsigned priorLinkWrites=io.ownedWrites;
  assert(stage.PrepareReadOnlyOriginalLinks(io,afterLink));
  assert(afterLink.Ready()&&afterLink.WorldNodeWords()==14u&&
         afterLink.ProtectedWord(0x34u)&&afterLink.PreviewRoundTrip());
  assert(afterLink.SourceStillCurrent(io));
  assert(io.ownedWrites==priorLinkWrites); // read only
  uint32_t word=0;
  assert(io.Read32(t.actor+0x320u,word)&&word==t.parts+0x430u);
  assert(io.Read32(t.actor+0x274u,word)&&word==t.input);
  assert(io.Read32(t.parts+0x430u,word)&&word==0xDEADBEEFu);
  assert(io.Read32(t.input+0x0Cu,word)&&word==0x0BADF00Du);
  assert(io.Read32(t.weapons,word)&&word==0);
  io.set(t.actor+0x620u,0xABCDEF01u);
  assert(!afterLink.SourceStillCurrent(io));
  assert(std::memcmp(prior.data()+b.core,io.memory.data()+b.core,0x5CC0u)==0);
  assert(std::memcmp(prior.data()+b.owner,io.memory.data()+b.owner,0x16C0u)==0);
  assert(std::memcmp(prior.data()+b.physics,io.memory.data()+b.physics,0x2974u)==0);
  assert(std::memcmp(prior.data()+b.npcs,io.memory.data()+b.npcs,0x8540u)==0);
  assert(stage.MaterializeOwned(io)==OriginalHostPlayerStageStatus::CleanupRequired);
  assert(stage.ReleaseConstructorOnly(io)==OriginalStorageStatus::EngineCleanupRequired);
  assert(io.frees==0&&io.owned.size()==5);
 }
 // Even with identical roots/addresses, real P1 gameplay can modify
 // actor, grid links, owner, parts, model or input between staging and use.
 for(unsigned kind=0;kind<6;kind++){
  ShadowIO io;io.set(b.core+0x30+0x320,0x210000);
  io.set(b.core+0x354u,0x220000);io.set(0x220000+0xA8u,0x230000);
  io.set(b.core+0x5AE0u,0x1Cu);
  OriginalHostPlayerStage stage;
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::Prepared);
  const uint32_t changed[]={
   b.core+0x30u+0x50u, // P1 world-grid links
   b.core+0x30u+0xA0u, // original actor position
   b.owner+0x820u,     // camera/controller state
   0x200000u+0x20u,    // original partA
   0x210000u+0x20u,    // original model
   0x230000u+0x20u     // original input
  };
  io.set(changed[kind],0xABC00000u+kind);
  assert(stage.MaterializeOwned(io)==OriginalHostPlayerStageStatus::Incomplete);
  assert(io.ownedWrites==0&&io.ownedAttempts==0);
  assert(stage.ReleaseConstructorOnly(io)==OriginalStorageStatus::Released);
  assert(io.frees==5&&io.owned.empty());
 }
 {ShadowIO io;OriginalHostPlayerStage stage;
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::Prepared);
  assert(stage.MaterializeOwned(io)==OriginalHostPlayerStageStatus::Incomplete);
  assert(io.ownedWrites==0);
  assert(stage.ReleaseConstructorOnly(io)==OriginalStorageStatus::Released);
  assert(io.frees==5);
 }
 {ShadowIO io;io.set(b.core+0x30+0x320,0x210000);
  io.set(b.core+0x354u,0x220000);io.set(0x220000+0xA8u,0x230000);
  io.set(b.core+0x5AE0u,0x1Cu);io.failOwnedAttempt=3;
  OriginalHostPlayerStage stage;
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::Prepared);
  auto prior=io.memory;
  assert(stage.MaterializeOwned(io)==OriginalHostPlayerStageStatus::CleanupRequired);
  assert(!stage.Materialized()&&io.ownedWrites==2);
  assert(std::memcmp(prior.data()+b.core,io.memory.data()+b.core,0x5CC0u)==0);
  assert(stage.ReleaseConstructorOnly(io)==OriginalStorageStatus::EngineCleanupRequired);
  assert(io.frees==0&&io.owned.size()==5);
 }
 {ShadowIO io;io.set(b.core+0x30+0x320,0x210000);
  io.set(b.core+0x354u,0x220000);io.set(0x220000+0xA8u,0x230000);
  OriginalHostPlayerStage stage;
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::Prepared);
  assert(stage.MaterializeOwned(io)==OriginalHostPlayerStageStatus::Incomplete);
  assert(io.ownedWrites==0);
  assert(stage.ReleaseConstructorOnly(io)==OriginalStorageStatus::Released);
 }
 for(unsigned at=1;at<=5;++at)for(unsigned change=0;change<5;++change){
  ShadowIO io;io.set(b.core+0x30+0x320,0x210000);
  io.set(b.core+0x354u,0x220000);io.set(0x220000+0xA8u,0x230000);
  io.set(b.core+0x5AE0u,0x1Cu);io.revokeAt=at;io.change=change;
  OriginalHostPlayerStage stage;
  assert(stage.Prepare(io,b)==OriginalHostPlayerStageStatus::Prepared);
  assert(stage.MaterializeOwned(io)==OriginalHostPlayerStageStatus::CleanupRequired);
  assert(!stage.Materialized()&&!stage.MaterializedView(io).actor);
  assert(stage.MaterializeOwned(io)==OriginalHostPlayerStageStatus::CleanupRequired);
  assert(stage.ReleaseConstructorOnly(io)==OriginalStorageStatus::EngineCleanupRequired);
  assert(io.ownedAttempts==at&&io.ownedWrites==at&&!io.frees);
 }
 std::cout<<"ORIGINAL_HOST_PLAYER_SHADOW_PLAN_PASS: no original writes, isolated camera/actor/weapon/parts plan, safe scope/thread\n";
}
