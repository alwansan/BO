#include "room_nonfrontend_original_player.hpp"
#include <cassert>
#include <iostream>
int main(){
    blackcoop::NonFrontendOriginalPlayerWitness w{};
    constexpr unsigned game=0x100000,world=0x200000,offset=0x20220;
    for(int i=0;i<100;i++)
        assert(!w.Observe(game,game+offset,offset,world,true));
    for(int i=0;i<29;i++)
        assert(!w.Observe(game,game+0x2000,offset,world,true));
    assert(w.Observe(game,game+0x2000,offset,world,true));
    for(int i=0;i<200;i++)
        assert(!w.Observe(game,game+0x2000,offset,world,true));
    for(int i=0;i<29;i++)
        assert(!w.Observe(game,game+0x2000,offset,world+0x100,true));
    assert(w.Observe(game,game+0x2000,offset,world+0x100,true));
    assert(!w.Observe(game,game+0x2000,offset,world+0x100,false));
    for(int i=0;i<29;i++)
        assert(!w.Observe(game,game+0x3000,offset,world+0x100,true));
    assert(w.Observe(game,game+0x3000,offset,world+0x100,true));
    assert(!w.Observe(0,0,offset,world,true));
    assert(!w.Observe(game,0,offset,world,true));
    assert(!w.Observe(game,game+0x2000,offset,0,true));
    std::cout<<"ORIGINAL_NONFRONTEND_STABLE_WITNESS_PASS: 30 original-player samples with identical world/state, reset on transition, no mission/scene proof\n";
    // Exact source word reads with a synthetic commitment probe. A lost
    // root or state span must reset the existing 30-sample witness rather
    // than silently skip the observation while keeping it qualified.
    constexpr uint32_t gameAt=0x12000u,worldAt=0x13000u,stateOffset=0x202u;
    constexpr uint32_t frontOffset=0x20220u,normalGame=0x10dfcu,normalWorld=0x200000u;
    constexpr uint32_t normalState=0x103000u;
    uint32_t gameValue=normalGame,worldValue=normalWorld,blocked=0;
    unsigned reads=0,stateProbes=0;
    const auto contains=[&](uint32_t at,uint32_t size) noexcept {
        assert(size==4u);
        if(at==gameAt||at==worldAt)return at!=blocked;
        ++stateProbes;
        assert(uint64_t(at)==uint64_t(gameValue)+stateOffset);
        return at!=blocked;
    };
    const auto read32=[&](uint32_t at) noexcept -> uint32_t {
        ++reads;assert(at!=blocked);
        if(at==gameAt)return gameValue;
        if(at==worldAt)return worldValue;
        assert(at==normalGame+stateOffset);
        return normalState;
    };
    const auto capture=[&](uint32_t frontend) noexcept {
        return blackcoop::CaptureOriginalEyeSceneRoots(
            gameAt,worldAt,stateOffset,frontend,contains,read32);
    };
    blackcoop::NonFrontendOriginalPlayerWitness live{};
    const auto observe=[&](const blackcoop::OriginalEyeSceneRoots& roots) noexcept {
        return live.Observe(roots.game,roots.state,frontOffset,roots.world,true);
    };
    for(unsigned i=1;i<=30;++i){
        const auto roots=capture(frontOffset);
        assert(roots.game==normalGame&&roots.world==normalWorld&&roots.state==normalState);
        assert(observe(roots)==(i==30));
    }
    assert(live.IsStable()&&reads==90&&stateProbes==30);
    const auto reject=[&](unsigned expectedReads,unsigned expectedStateProbes,
                           uint32_t frontend) noexcept {
        const unsigned beforeReads=reads,beforeProbes=stateProbes;
        const auto roots=capture(frontend);
        assert(!roots.game&&!roots.world&&!roots.state);
        assert(reads-beforeReads==expectedReads&&stateProbes-beforeProbes==expectedStateProbes);
        assert(!observe(roots)&&!live.IsStable());
    };
    blocked=gameAt;reject(0,0,frontOffset);
    blocked=worldAt;reject(0,0,frontOffset);
    // State word crosses a page boundary: a failed span probe blocks it.
    blocked=normalGame+stateOffset;reject(2,1,frontOffset);
    blocked=0;
    gameValue=0;reject(2,0,frontOffset);
    gameValue=normalGame;worldValue=0;reject(2,0,frontOffset);
    worldValue=normalWorld;gameValue=0xffffff00u;reject(2,0,frontOffset);
    gameValue=0xfffe0000u;reject(2,0,frontOffset);
    gameValue=normalGame;
    for(unsigned i=1;i<=30;++i)assert(observe(capture(frontOffset))==(i==30));
    assert(live.IsStable());
    std::cout<<"ORIGINAL_EYE_SCENE_ROOT_SPAN_PASS root and state probes before reads, overflow and missing source reset qualification, 30 fresh samples recover; synthetic memory only\n";
}
