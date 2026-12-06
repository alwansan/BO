// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Existing qualified game-thread scene identity, independent of rendering.
#pragma once
#include "kernel/coop_stage_resource_contract.hpp"
#include <cstdint>
#include <mutex>
#include <thread>
namespace blackcoop {
struct ModHumanOriginalScene {
  uint32_t episode = 0, world = 0, level = 0, stage = 0;
  uint64_t atMs = 0;
};
class ModHumanOriginalScenes {
  std::mutex lock_;
  std::thread::id owner_{};
  bool bound_ = false;
  uint32_t retiredEpisode_ = 0;
  ModHumanOriginalScene scene_{};

public:
  void Observe(uint32_t episode, uint32_t world, uint32_t level, uint32_t stage,
               bool stable, uint64_t now) noexcept {
    try {
      std::lock_guard<std::mutex> lock(lock_);
      if (bound_ && owner_ != std::this_thread::get_id())
        return;
      if (episode && episode <= retiredEpisode_) return;
      if (!stable || !episode || world < 0x10000 ||
          uint64_t(world) + 0x5cc0 > 0x100000000ull || level > 7 ||
          stage > 15 || !now) {
        scene_ = {};
        return;
      }
      if (!bound_) {
        owner_ = std::this_thread::get_id();
        bound_ = true;
      }
      scene_ = {episode, world, level, stage, now};
    } catch (...) {
    }
  }
  // Only the same original owner may consume the positive before/after
  // unload witness. A newer scene or another live identity wins.
  bool Retire(uint32_t episode,uint32_t world,uint32_t level,uint32_t stage) noexcept {
    try {
      std::lock_guard<std::mutex> lock(lock_);
      if(!bound_||owner_!=std::this_thread::get_id()||!episode||
         episode<=retiredEpisode_||
         g_originalStageFileOpen.ActiveEpisode()!=episode||
         (scene_.episode&&(scene_.episode!=episode||scene_.world!=world||
                            scene_.level!=level||scene_.stage!=stage)))return false;
      retiredEpisode_=episode;scene_={};return true;
    } catch (...) {return false;}
  }
  bool Retired(uint32_t episode) noexcept {
    try {
      std::lock_guard<std::mutex> lock(lock_);
      return episode&&episode<=retiredEpisode_;
    } catch (...) {return true;}
  }
  bool Read(uint64_t now, ModHumanOriginalScene &out) noexcept {
    try {
      std::lock_guard<std::mutex> lock(lock_);
      if (!bound_ || owner_ != std::this_thread::get_id() || !scene_.episode ||
          now < scene_.atMs || now - scene_.atMs > 350)
        return false;
      out = scene_;
      return true;
    } catch (...) {
      return false;
    }
  }
  bool Matches(const ModHumanOriginalScene &expected, uint64_t now) noexcept {
    ModHumanOriginalScene s;
    return Read(now, s) && s.episode == expected.episode &&
           s.world == expected.world && s.level == expected.level &&
           s.stage == expected.stage;
  }
};
inline ModHumanOriginalScenes &OriginalModHumanScenes() {
  static ModHumanOriginalScenes source;
  return source;
}
inline bool OriginalModHumanSceneCurrent(const ModHumanOriginalScene &scene,
                                         uint64_t now) noexcept {
  return g_originalStageFileOpen.ActiveEpisode() == scene.episode &&
         OriginalModHumanScenes().Matches(scene, now);
}
} // namespace blackcoop
