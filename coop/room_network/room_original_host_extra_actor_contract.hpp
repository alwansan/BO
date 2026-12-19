// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Single original BLACK host-world extra-human actor prerequisite contract.
// No actor allocation, XBE function call, AI target insertion, physics proxy
// acquisition, scene loader, or client object mutation occurs here.
#pragma once
#include "room_original_bot_pool_contract.hpp"
#include "room_original_ai_target_contract.hpp"
#include "room_original_host_physics_proxy_contract.hpp"
#include "room_original_running_scene_source_gate.hpp"
#include <cstdint>
namespace blackcoop {
// Read-only local P1 control-shape diagnostics. Pinned MIT PC reference
// b2512fafd3e181e4febfb298f297245b845ef628, recomp_manual.c:2252-2291.
// Shapes only: no proof of input execution or permission to create P2.
enum OriginalLocalControlHint : uint8_t {
 ControlUnavailable=1u, ControlOwnerHeld=2u, ControlScripted=4u,
 ControlNoSource=8u, ControlPadShaped=16u
};
template<class Memory>
uint8_t ReadOriginalLocalControlHints(const Memory& m,uint32_t world,
                                      uint32_t player)noexcept{
 struct Sample {
  uint32_t owner=0,controller=0,source=0;
  uint8_t hold=0;
  bool operator==(const Sample&)const noexcept=default;
 };
 auto span=[&](uint32_t at,uint32_t n){
  return at>=0x10000u&&uint64_t(at)+n<=0x100000000ull&&m.Contains(at,n);
 };
 auto read=[&](Sample& a){
  if(!span(0x2D45D4u,4u)||!span(0x2D12B8u,4u)||
     (world&3u)||!span(world,0x5CC0u)||player!=world+0x30u||
     m.Read32(0x2D45D4u)!=world||
     !IsOriginalWorldRunning(m.Read32(world+0x5AE0u),m.Read32(world+0x5AE4u))||
     m.Read32(player)!=0x28CFE0u||m.Read32(player+0xC4u)!=2u)return false;
  a.owner=m.Read32(0x2D12B8u);
  // world+0x354 == player+0x324: one original controller pointer,
  // not two independently allocated managers. Read the alias only once.
  a.controller=m.Read32(world+0x354u);
  if((a.owner&3u)||(a.controller&3u)||
     !span(a.owner,0x16C0u)||!span(a.controller,0xB0u))return false;
  a.hold=m.Read8(a.owner+0x821u);
  a.source=m.Read32(a.controller+0xA8u);
  return !a.source||(!(a.source&3u)&&span(a.source,0x40u));
 };
 Sample first{},again{};
 if(!read(first)||!read(again)||first!=again)return ControlUnavailable;
 uint8_t hints=0;
 if(first.hold)hints|=ControlOwnerHeld;
 if(first.controller==player+0x800u)hints|=ControlScripted;
 else if(first.controller!=player+0x4F0u)hints|=ControlUnavailable;
 if(!first.source)hints|=ControlNoSource;
 if(!first.hold&&first.source&&first.controller==player+0x4F0u)
  hints|=ControlPadShaped;
 return hints;
}

struct OriginalHostExtraActorPreconditions {
 uint32_t originalEpisode=0,originalWorld=0;
 uint32_t signedStoryEpoch=0,inputEpoch=0;
 uint8_t authenticatedOtherMask=0,freshInputMask=0;
 bool sourceMatched=false,physicsReadable=false,aiReadable=false,botReadable=false;
 OriginalHostPhysicsProxySummary physical{};
 OriginalAiTargets targets{};
 OriginalBotPoolAvailability appearances{};
 unsigned extraHumans()const noexcept{
  return authenticatedOtherMask==0x02u?1u:
         authenticatedOtherMask==0x06u?2u:
         authenticatedOtherMask==0x0eu?3u:0u;
 }
 // One read-only sample of all three resource predicates. Missing bits
 // include unreadable resources. Never combine bits across observations.
 // -1 excludes uncommitted, mismatched and invalid roster scopes.
 int resourceHints()const noexcept{
  const unsigned n=extraHumans();
  if(!originalEpisode||!originalWorld||!sourceMatched||!n||
     !signedStoryEpoch||inputEpoch!=signedStoryEpoch)return -1;
  return (physicsReadable&&physical.canReserve(n)?1:0)|
         (aiReadable&&targets.localOriginalPlayerBound&&targets.free>=n?2:0)|
         (botReadable&&appearances.sourceLooks!=0&&appearances.emptyVisualSlots>=n?4:0);
 }
 int coarseStatus()const noexcept{
  if(!originalEpisode||!originalWorld||!sourceMatched)return 2120;
  const unsigned n=extraHumans();
  if(n==0)return 2121;
  if(!signedStoryEpoch||inputEpoch!=signedStoryEpoch)return 2122;
  if((freshInputMask&authenticatedOtherMask)!=authenticatedOtherMask||
     (freshInputMask&~authenticatedOtherMask)!=0u)return 2123;
  const int hints=resourceHints();
  if(hints<0||!(hints&1))return 2124;
  if(!(hints&2))return 2125;
  if(!(hints&4))return 2126;
  // Even 2127 only means SOURCE read-only prerequisites look ready.
  // A game-engine player context, owner camera, model buffers, weapon bank,
  // live physics proxy, AI target and collision integration DO NOT EXIST.
  return 2127;
 }
};
} // namespace blackcoop
