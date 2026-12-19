// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#include "room_original_host_extra_actor_contract.hpp"
#include <cassert>
#include <iostream>
#include <map>
namespace {
struct ControlMemory {
 static constexpr uint32_t world=0x100000u,player=world+0x30u,
     owner=0x200000u,pad=player+0x4F0u,scripted=player+0x800u,
     source=0x220000u;
 static_assert(world+0x354u==player+0x324u);
 std::map<uint32_t,uint32_t> values{
  {0x2D45D4u,world},{0x2D12B8u,owner},
  {world+0x5AE0u,0x1Cu},{world+0x5AE4u,0x1Du},
  {player,0x28CFE0u},{player+0xC4u,2u},
  {world+0x354u,pad},{owner+0x821u,0u},
  {pad+0xA8u,source},{scripted+0xA8u,source}};
 uint32_t unreadable=0;
 bool drift=false;
 mutable unsigned ownerReads=0;
 bool Contains(uint32_t p,uint32_t n)const noexcept{
  return p>=0x10000u&&uint64_t(p)+n<=0x300000u&&p!=unreadable;
 }
 uint32_t Read32(uint32_t p)const noexcept{
  if(p==0x2D12B8u&&drift&&++ownerReads==2u)return owner+0x4000u;
  const auto it=values.find(p);return it==values.end()?0u:it->second;
 }
 uint8_t Read8(uint32_t p)const noexcept{return static_cast<uint8_t>(Read32(p));}
};
void localControlHints(){
 using namespace blackcoop;
 ControlMemory m;
 auto read=[&]{return ReadOriginalLocalControlHints(m,m.world,m.player);};
 assert(read()==ControlPadShaped);
 m.values[m.owner+0x821u]=1;
 assert(read()==ControlOwnerHeld);
 m.values[m.player+0x324u]=m.player+0x800u;
 assert(read()==(ControlOwnerHeld|ControlScripted));
 m.values[m.scripted+0xA8u]=0;
 assert(read()==(ControlOwnerHeld|ControlScripted|ControlNoSource));
 m.values[m.owner+0x821u]=0;
 assert(read()==(ControlScripted|ControlNoSource));
 m.values[m.player+0x324u]=m.pad;
 assert(read()==ControlPadShaped); // pad's source was not cleared by the script
 m.values[m.pad+0xA8u]=0;
 assert(read()==ControlNoSource);
 m.values[m.pad+0xA8u]=m.source;
 m.values[m.player+0x324u]=0;
 assert(read()==ControlUnavailable);
 m.values[m.player+0x324u]=m.player+0x4F0u;
 m.unreadable=m.source;assert(read()==ControlUnavailable);
 m.unreadable=0;
 m.values[m.world+0x5AE4u]=0x1Eu;assert(read()==ControlUnavailable);
 m.values[m.world+0x5AE4u]=0x1Du;
 assert(ReadOriginalLocalControlHints(m,m.world,m.player+4u)==ControlUnavailable);
 m.drift=true;assert(read()==ControlUnavailable);
 m.drift=false;
 const auto before=m.values;
 assert(read()==ControlPadShaped&&m.values==before);
 std::cout<<"ORIGINAL_LOCAL_CONTROL_SHAPE_HINTS_PASS: independent hold/script/no-source/pad shape; read-only synthetic source"<<std::endl;
}
}
int main(){
 localControlHints();
 using namespace blackcoop;
 OriginalHostExtraActorPreconditions s{};
 assert(s.coarseStatus()==2120);
 s.originalEpisode=1;s.originalWorld=0x11000;s.sourceMatched=true;
 assert(s.coarseStatus()==2121);
 s.authenticatedOtherMask=2;assert(s.coarseStatus()==2122);
 s.signedStoryEpoch=7;s.inputEpoch=8;
 assert(s.coarseStatus()==2122);
 assert(s.resourceHints()==-1);
 s.inputEpoch=7;assert(s.coarseStatus()==2123&&s.resourceHints()==0);
 s.freshInputMask=2;assert(s.coarseStatus()==2124);
 s.physicsReadable=true;s.physical.localPlayerMotionValid=true;
 s.physical.free=5;assert(s.coarseStatus()==2125);
 s.aiReadable=true;s.targets.free=3;s.targets.localOriginalPlayerBound=true;
 assert(s.coarseStatus()==2126);
 s.botReadable=true;s.appearances.sourceLooks=1;s.appearances.emptyVisualSlots=3;
 assert(s.coarseStatus()==2127);
 for(int mask=0;mask<8;++mask){
  auto sample=s;
  sample.physicsReadable=(mask&1)!=0;
  sample.aiReadable=(mask&2)!=0;
  sample.botReadable=(mask&4)!=0;
  sample.freshInputMask=0;
  assert(sample.resourceHints()==mask&&sample.coarseStatus()==2123);
  sample.freshInputMask=2;
  assert(sample.coarseStatus()==(!(mask&1)?2124:!(mask&2)?2125:!(mask&4)?2126:2127));
 }
 // Signed 3- and 4-human room scopes require EVERY real authenticated
 // input and one spare original physics proxy for host-owned NPC AI.
 s.authenticatedOtherMask=6;s.freshInputMask=2;
 assert(s.extraHumans()==2&&s.coarseStatus()==2123);
 s.freshInputMask=6;assert(s.coarseStatus()==2127);
 s.authenticatedOtherMask=14;s.freshInputMask=14;
 assert(s.extraHumans()==3&&s.coarseStatus()==2127);
 s.physical.free=3;assert(s.coarseStatus()==2124&&s.resourceHints()==6);
 s.physical.free=4;s.targets.free=2;assert(s.coarseStatus()==2125&&s.resourceHints()==5);
 s.targets.free=3;s.appearances.emptyVisualSlots=2;assert(s.coarseStatus()==2126&&s.resourceHints()==3);
 s.appearances.emptyVisualSlots=3;s.freshInputMask=6;assert(s.coarseStatus()==2123);
 s.freshInputMask=15;assert(s.coarseStatus()==2123);
 s.freshInputMask=14;assert(s.coarseStatus()==2127);
 s.authenticatedOtherMask=10;assert(s.extraHumans()==0&&s.coarseStatus()==2121&&s.resourceHints()==-1);
 s.authenticatedOtherMask=14;s.sourceMatched=false;assert(s.coarseStatus()==2120&&s.resourceHints()==-1);
 std::cout<<"ORIGINAL_HOST_EXTRA_HUMAN_GATE_PASS: 2-4 real input coverage, original proxy reserve, AI targets, NPC body source and blanks; NO ORIGINAL GAME ACTOR CREATED"<<std::endl;
}
