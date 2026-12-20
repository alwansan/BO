// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// ORIGINAL BLACK original-player thread: fail-closed extra-human readiness.
// Coarse diagnostic categories only. NO remote actors, AI, proxies or writes.
#pragma once
#include "coop/room_original_host_extra_actor_contract.hpp"
#include "coop/room_original_trusted_input_witness.hpp"
#include "coop/room_original_ai_target_witness.hpp"
#include "coop/room_original_host_physics_proxy_witness.hpp"
#include "coop/room_original_bot_pool_witness.hpp"
#include <SDL3/SDL.h>
#include <cstdint>
namespace blackcoop {
inline void ObserveOriginalHostExtraActorGate(uint32_t episode,uint32_t world,
 uint32_t localOriginalPlayer,uint8_t authenticatedMask,
 uint32_t signedHostSceneEpoch,bool verifiedOriginalSource)noexcept{
 static uint32_t lastEpisode=0,lastWorld=0;
 static uint8_t lastMask=0,reported=0,reportedControl=0;
 static uint64_t lastAt=0;
 static uint8_t resourceSeen=0;
 if(!episode||!world||!verifiedOriginalSource||!authenticatedMask){
  lastEpisode=lastWorld=0;lastMask=reported=reportedControl=resourceSeen=0;lastAt=0;return;
 }
 if(episode!=lastEpisode||world!=lastWorld||authenticatedMask!=lastMask){
  lastEpisode=episode;lastWorld=world;lastMask=authenticatedMask;
  reported=reportedControl=resourceSeen=0;lastAt=0;
 }
 const uint64_t now=static_cast<uint64_t>(SDL_GetTicks());
 if(lastAt&&now>=lastAt&&now-lastAt<1000u)return;
 lastAt=now;
 // Independent coarse events under the existing source gate and throttle.
 // Never override scripted input or change extra-actor gate eligibility.
 struct ControlMemory {
  bool Contains(uint32_t p,uint32_t n)const noexcept{return OriginalGuestSpanCommitted(p,n);}
  uint32_t Read32(uint32_t p)const noexcept{return kernel::R32(p);}
  uint8_t Read8(uint32_t p)const noexcept{return kernel::G<uint8_t>(p);}
 };
 const uint8_t control=ReadOriginalLocalControlHints(ControlMemory{},world,localOriginalPlayer);
 OriginalHostExtraActorPreconditions inputs{};
 inputs.originalEpisode=episode;inputs.originalWorld=world;
 inputs.sourceMatched=verifiedOriginalSource;
 inputs.authenticatedOtherMask=authenticatedMask;
 // This must be an INDEPENDENT HOST ticket validated by Java's original
 // stage and COMMIT gates; never equate two reads of the input epoch.
 inputs.signedStoryEpoch=signedHostSceneEpoch;
 if(OriginalHostHumanInputs().MatchesActorScope(episode,authenticatedMask,signedHostSceneEpoch))
  inputs.inputEpoch=OriginalHostHumanInputs().Epoch();
 inputs.physicsReadable=ReadOriginalHostPhysicsProxyCapacity(
    localOriginalPlayer,inputs.physical);
 inputs.aiReadable=ReadOriginalAiTargetPool(world,inputs.targets);
 inputs.botReadable=ReadOriginalBotPoolAvailability(inputs.appearances);
 // Test every command at the same instant after the pool reads.
 // Defer Android event delivery until the complete sample is classified.
 const auto checkedAt=std::chrono::steady_clock::now();
 // Peer IDs are assigned by signed TLS server host roster, never by
 // guest-provided packet fields. A live command must match current epoch.
 for(uint8_t peer=2;peer<=4;peer++){
  if(!(authenticatedMask&(1u<<(peer-1))))continue;
  TrustedHumanCommand command{};
  if(OriginalHostHumanInputs().Fresh(peer,command,checkedAt)&&
     command.peer==peer&&command.sceneEpoch==inputs.signedStoryEpoch)
   inputs.freshInputMask=static_cast<uint8_t>(
      inputs.freshInputMask|(1u<<(peer-1)));
 }
 const int code=inputs.coarseStatus();
 for(unsigned i=0;i<5u;++i){
  const uint8_t bit=static_cast<uint8_t>(1u<<i);
  if((control&bit)&&!(reportedControl&bit)){
   reportedControl=static_cast<uint8_t>(reportedControl|bit);
   SendSafeWorldCodeToAndroid(static_cast<int>(2152u+i));
  }
 }

 // Only reuse data already sampled above; no new reads or input polling.
 const int resources=inputs.resourceHints();
 if(resources>=0&&resources<=7&&!(resourceSeen&(1u<<resources))){
  resourceSeen=static_cast<uint8_t>(resourceSeen|(1u<<resources));
  SendSafeWorldCodeToAndroid(2171+resources);
 }
 const uint8_t bit=static_cast<uint8_t>(1u<<static_cast<unsigned>(code-2120));
 if(!(reported&bit)){
  reported=static_cast<uint8_t>(reported|bit);
  SendSafeWorldCodeToAndroid(code);
 }
}
} // namespace blackcoop
