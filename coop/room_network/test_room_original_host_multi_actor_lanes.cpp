#include "room_original_host_multi_actor_lanes.hpp"
#include <cassert>
#include <iostream>
#include <thread>
using namespace blackcoop;
static OriginalHumanProof make(uint8_t peer,uint32_t start){
 OriginalHumanProof p{};
 p.peer=peer;p.frame=1;p.phase=OriginalHumanPhase::ConstructorOwned;
 p.resources={start,start+0x1000,start+0x2700,start+0x3000,
 start+0x4000,start+0x5000,start+0x6000,start+0x7000,
 start+0x8000,start+0x9000};
 p.nativeOwned=p.setupDone=p.proxyOwned=p.aiBound=true;
 p.animationOwned=p.audioOwned=p.weaponOwned=p.bodyVisible=true;
 p.engineTeardownProven=p.hostWorldAuthoritative=true;return p;
}
int main(){
 OriginalHostHumanLanes lanes;
 OriginalHumanHostScene scene{55,42,0x300000,0x300030,0x3a0000,0x400000,0x500000,15};
 {
  OriginalHostHumanLanes spans;
  auto malformed=scene;
  malformed.world=0xfffff800u;malformed.p1Actor=malformed.world+0x30u;
  assert(!spans.Bind(malformed));
  malformed.world=0xfffff000u;malformed.p1Actor=malformed.world+0x30u;
  assert(!spans.Bind(malformed)); // P1 fits, full world wraps
  malformed=scene;malformed.physics=scene.p1Owner+0x16bcu;
  assert(!spans.Bind(malformed));
  malformed=scene;malformed.npcPool=scene.physics+0x2970u;
  assert(!spans.Bind(malformed));
  malformed=scene;malformed.p1Owner=scene.world+0x5cbcu;
  assert(!spans.Bind(malformed));
  assert(spans.Bind(scene));
  auto p=make(2,0x180000u);
  for(uint32_t actor:{scene.p1Actor-0x8fcu,scene.p1Actor+4u,
                      scene.p1Actor+0x8fcu,0xfffff800u,0x180001u}){
   p.resources.actor=actor;
   assert(!spans.Advance(p));
  }
  p.resources.actor=scene.p1Actor+0x900u;
  assert(!spans.Advance(p)); // still inside the core
  p.resources.actor=scene.world+0x5cc0u;
  assert(spans.Advance(p));
  auto q=make(3,0x1c0000u);
  q.resources.actor=p.resources.actor+0x8fcu;
  assert(!spans.Advance(q));
  q.resources.actor=p.resources.actor+0x900u;
  assert(spans.Advance(q));
 }
 {
  OriginalHostHumanLanes spans;
  assert(spans.Bind(scene));
  auto p=make(2,0x180000u);
  for(uint32_t input:{p.resources.owner+0x16b0u,p.resources.actor-0x30u,
      p.resources.weapons-0x30u,scene.physics+0x2970u,scene.npcPool+0x8530u,
      scene.p1Owner+0x16b0u,0xffffffe0u,0x180904u}){
   auto bad=p;bad.resources.input=input;
   assert(!spans.Advance(bad));
  }
  for(uint32_t model:{p.resources.input-0x1f0u,scene.world-0x1f0u,
                      scene.npcPool+0x8530u,0xffffff00u}){
   auto bad=p;bad.resources.model=model;
   assert(!spans.Advance(bad));
  }
  p.resources.weapons=0x1a0000u;
  p.resources.input=p.resources.owner+0x16c0u;
  assert(spans.Advance(p));
  auto q=make(3,0x1c0000u);
  q.resources.owner=p.resources.input+0x30u;
  assert(!spans.Advance(q));
  q.resources.owner=p.resources.input+0x40u;
  q.resources.weapons=p.resources.weapons+0x30u;
  assert(!spans.Advance(q));
  q.resources.weapons=p.resources.weapons+0x40u;
  for(uint32_t model:{p.resources.model-0x1f0u,p.resources.model+0x1f0u,
                      p.resources.weapons-0x1f0u}){
   auto bad=q;bad.resources.model=model;
   assert(!spans.Advance(bad));
  }
  auto bad=q;bad.resources.actor=p.resources.model+0x1f0u;
  assert(!spans.Advance(bad));
  q.resources.model=p.resources.model+0x200u;
  assert(spans.Advance(q));
 }
 assert(lanes.Bind(scene));
 for(uint8_t peer=2;peer<=4;peer++){
  auto p=make(peer,0x100000u+uint32_t(peer)*0x40000u);
  assert(lanes.Advance(p)&&!lanes.PadReady(peer,42));
  for(unsigned phase=2;phase<=5;phase++){
   p.phase=static_cast<OriginalHumanPhase>(phase);++p.frame;
   assert(lanes.Advance(p));
  }
  assert(lanes.PadReady(peer,42)&&!lanes.PadReady(peer,41));
 }
 assert(lanes.Progress(4)==5);
 assert(lanes.AllPadsReadyAtFrame(42,5));
 assert(!lanes.AllPadsReadyAtFrame(42,6)&&!lanes.AllPadsReadyAtFrame(41,5));
 auto refresh=make(4,0x200000u);
 refresh.phase=OriginalHumanPhase::Gameplay;refresh.frame=6;
 assert(lanes.Advance(refresh));
 assert(!lanes.AllPadsReadyAtFrame(42,5)&&!lanes.AllPadsReadyAtFrame(42,6));
 auto repeated=make(2,0x180000u);repeated.frame=4;
 assert(!lanes.Advance(repeated));
 auto changed=make(2,0x190000u);changed.frame=6;
 changed.phase=OriginalHumanPhase::Gameplay;
 assert(!lanes.Advance(changed)&&lanes.Quarantined());
 assert(!lanes.PadReady(2,42));
 assert(!lanes.ReleaseAfterEngineTeardown(false));
 bool foreign=true;std::thread worker([&]{
  foreign=lanes.ReleaseAfterEngineTeardown(true);
  assert(!lanes.PadReady(2,42));
 });worker.join();assert(!foreign);
 assert(lanes.ReleaseAfterEngineTeardown(true));
 scene.originalScene=56;scene.signedEpoch=43;scene.participants=3;
 for(unsigned fault=0;fault<11;fault++){
  auto bad=scene;
  switch(fault){
   case 0: bad.originalScene=0;break;
   case 1: bad.signedEpoch=0;break;
   case 2: bad.world=0;break;
   case 3: bad.p1Actor=0;break;
   case 4: bad.p1Owner=0;break;
   case 5: bad.physics=0;break;
   case 6: bad.npcPool=0;break;
   case 7: bad.participants=1;break;
   case 8: bad.p1Actor+=4;break;
   case 9: bad.physics=bad.npcPool;break;
   default: ++bad.p1Owner;break;
  }
  OriginalHostHumanLanes pair;
  assert(!pair.Bind(bad)&&!pair.Quarantined()&&pair.Bind(scene));
  auto p=make(2,0x180000u);
  for(unsigned phase=1;phase<=5;++phase){
   p.frame=phase;p.phase=static_cast<OriginalHumanPhase>(phase);
   assert(pair.Advance(p));
  }
  std::thread other([&]{assert(!pair.Bind(bad));});other.join();
  assert(pair.Bind(scene)&&pair.AllPadsReadyAtFrame(43,5));
  assert(!pair.Bind(bad)&&pair.Quarantined());
  assert(!pair.MatchesActorAtFrame(56,43,3,5,2,p.resources.actor));
  assert(!pair.AllPadsReadyAtFrame(43,5)&&!pair.Bind(scene));
  assert(pair.ReleaseAfterEngineTeardown(true)&&pair.Bind(scene));
  assert(!pair.PadReady(2,43));
 }
  assert(lanes.Bind(scene)&&!lanes.Advance(make(4,0x180000u)));
  // A current contradiction must retire the previous ready proof, even
  // when the new resource aliases P1 and fails basic validation first.
   constexpr bool OriginalHumanProof::*claims[]={
     &OriginalHumanProof::nativeOwned,&OriginalHumanProof::setupDone,
     &OriginalHumanProof::proxyOwned,&OriginalHumanProof::aiBound,
     &OriginalHumanProof::animationOwned,&OriginalHumanProof::audioOwned,
     &OriginalHumanProof::weaponOwned,&OriginalHumanProof::bodyVisible,
     &OriginalHumanProof::engineTeardownProven,&OriginalHumanProof::hostWorldAuthoritative};
   for(unsigned fault=0;fault<2u*(2u+std::size(claims));++fault){
    OriginalHostHumanLanes pair;
    assert(pair.Bind(scene));
    auto p=make(2,0x180000u);
    for(unsigned phase=1;phase<=5;++phase){
      p.frame=phase;p.phase=static_cast<OriginalHumanPhase>(phase);
      assert(pair.Advance(p));
    }
    assert(pair.AllPadsReadyAtFrame(43,5));
    auto bad=p;
    if(fault&1u)++bad.frame;
    if(fault<2)bad.resources.actor=scene.p1Actor;
     else if(fault<4)bad.phase=OriginalHumanPhase::PresentationIndependent;
     else bad.*claims[fault/2-2]=false;
    auto stale=bad;stale.frame=4;
    assert(!pair.Advance(stale)&&!pair.Advance(p));
    assert(pair.AllPadsReadyAtFrame(43,5)&&!pair.Quarantined());
    assert(!pair.Advance(bad)&&pair.Quarantined());
    assert(!pair.PadReady(2,43)&&!pair.AllPadsReadyAtFrame(43,5));
    p.frame=7;
    assert(!pair.Advance(p)&&!pair.ReleaseAfterEngineTeardown(false));
    assert(pair.ReleaseAfterEngineTeardown(true)&&pair.Bind(scene));
  }
 std::cout<<"ORIGINAL_HOST_P2_P3_P4_ENGINE_LANE_STATE_PASS_NO_GUEST_ACTOR_YET\n";
}
