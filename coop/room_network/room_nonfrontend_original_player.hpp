// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Source-known frontend test: original Black-Android exit_menu.cpp
// InFrontEnd(): game && R32(game+kGameState)==game+kFrontEnd.
// Differing game state is merely a NON-FRONTEND CANDIDATE, NOT mission
// identity, fully loaded stage, safely spawnable actor or shared simulation.
#pragma once
#include <cstdint>

namespace blackcoop {
// Capture only the three original source words needed by the eye-side
// scene predicate. Missing input must flow through the existing negative
// observations, not preserve a previously qualified scene by early return.
struct OriginalEyeSceneRoots {
    uint32_t game=0,world=0,state=0;
};
template<class Contains,class Read32>
inline OriginalEyeSceneRoots CaptureOriginalEyeSceneRoots(
    uint32_t gameAt,uint32_t worldAt,uint32_t stateOffset,uint32_t frontEndOffset,
    Contains&& contains,Read32&& read32) noexcept {
    if(!contains(gameAt,4u)||!contains(worldAt,4u))return {};
    const uint32_t game=read32(gameAt),world=read32(worldAt);
    if(game<0x10000u||world<0x10000u)return {};
    const uint64_t stateAt=uint64_t(game)+stateOffset;
    if(stateAt+4u>0x100000000ull||
       uint64_t(game)+frontEndOffset>UINT32_MAX||
       !contains(static_cast<uint32_t>(stateAt),4u))return {};
    return {game,world,read32(static_cast<uint32_t>(stateAt))};
}
class NonFrontendOriginalPlayerWitness final {
    uint32_t world_=0,state_=0;
    uint8_t consecutive_=0;
    bool reported_=false;
public:
    bool IsStable()const noexcept{
        return consecutive_>=30&&world_!=0&&state_!=0;
    }
    bool Observe(uint32_t game,uint32_t gameState,uint32_t frontEndOffset,
                 uint32_t world,bool knownOriginalLocalPlayer)noexcept{
        const bool candidate=knownOriginalLocalPlayer&&game!=0&&world!=0&&
                             gameState!=0&&gameState!=game+frontEndOffset;
        if(!candidate){
            world_=0;state_=0;consecutive_=0;reported_=false;
            return false;
        }
        if(world_!=world||state_!=gameState){
            world_=world;state_=gameState;consecutive_=0;reported_=false;
        }
        if(consecutive_<30)consecutive_++;
        if(consecutive_<30||reported_)return false;
        reported_=true;return true;
    }
};
} // namespace blackcoop
