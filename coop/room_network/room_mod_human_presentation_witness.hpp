// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "room_original_scene_scope_witness.hpp"
#include "room_mod_human_presentation.hpp"
#include <jni.h>
namespace blackcoop {
using ModHumanClock = uint64_t (*)() noexcept;
// A newer matching local witness does not renew a previously captured
// render packet. Both the captured age and live identity must qualify.
// Keep the general scene witness semantics for unrelated engine readers.
inline bool ModHumanCapturedSceneCurrent(const ModHumanOriginalScene& scene,
                                         uint64_t now) noexcept {
  return scene.atMs&&now>=scene.atMs&&now-scene.atMs<=350u&&
         OriginalModHumanSceneCurrent(scene,now);
}
// Every call owns and releases its JNI local refs. No JNI data survives the
// synchronous value copy. Java independently checks the full committed ticket
// and original local episode; no menu/room membership substitutes for either.
inline bool
ReadOriginalModHumanPresentation(JNIEnv *env, jobject activity, uint32_t grid,
                                 ModHumanClock clock, ModHumanOriginalScene &scene,
                                 ModHumanPresentation &packet) noexcept {
  if (!env || !activity || !clock) return false;
  const uint64_t now=clock();
  ModHumanOriginalScene s;
  if (!OriginalModHumanScenes().Read(now, s) ||
      !OriginalModHumanSceneCurrent(s, now) ||
      uint64_t(s.world) + 0x4960u != grid)
    return false;
  if (env->ExceptionCheck()) {
    env->ExceptionClear();
    return false;
  }
  jclass cls = env->GetObjectClass(activity);
  if (env->ExceptionCheck() || !cls) {
    if (env->ExceptionCheck())
      env->ExceptionClear();
    if (cls)
      env->DeleteLocalRef(cls);
    return false;
  }
  jmethodID method = env->GetMethodID(
      cls, "coopPollOtherHumanPresentationFromGameThread", "()[I");
  if (env->ExceptionCheck() || !method) {
    if (env->ExceptionCheck())
      env->ExceptionClear();
    env->DeleteLocalRef(cls);
    return false;
  }
  auto reply = static_cast<jintArray>(env->CallObjectMethod(activity, method));
  env->DeleteLocalRef(cls);
  if (env->ExceptionCheck() || !reply) {
    if (env->ExceptionCheck())
      env->ExceptionClear();
    if (reply)
      env->DeleteLocalRef(reply);
    return false;
  }
  const jsize n = env->GetArrayLength(reply);
  if (env->ExceptionCheck() || (n != 10 && n != 22 && n != 28 && n != 34 && n != 55 && n != 94 && n != 133)) {
    if (env->ExceptionCheck())
      env->ExceptionClear();
    env->DeleteLocalRef(reply);
    return false;
  }
  std::array<jint, 133> raw{};
  env->GetIntArrayRegion(reply, 0, n, raw.data());
  env->DeleteLocalRef(reply);
  if (env->ExceptionCheck()) {
    env->ExceptionClear();
    return false;
  }
  std::array<int32_t, 133> f{};
  for (jsize i = 0; i < n; i++)
    f[size_t(i)] = int32_t(raw[size_t(i)]);
  ModHumanPresentation p;
  if (n == 10) {
    // Renderer-only input: epoch zero cannot match a decoded room ticket.
    if (f[0]!=-1 || f[1]<=0 || uint32_t(f[1])!=s.episode ||
        uint32_t(f[2])!=s.level || uint32_t(f[3])!=s.stage ||
        f[4]<=0 || f[5]<=0 || f[9]<-18000 || f[9]>18000) return false;
    for(size_t i=6;i<=8;++i)
      if(f[i]<-20000000 || f[i]>20000000)return false;
    p.originalEpisode=s.episode;p.level=s.level;p.stage=s.stage;
    p.revision=uint32_t(f[4]);p.tick=uint32_t(f[5]);
    p.self=1;p.count=1;
    p.bodies[0]={2,f[6],f[7],f[8],f[9],kModHumanRecentOriginalPose};
  } else if (!DecodeModHumanPresentation(f.data(), size_t(n), s.episode, s.level,
                                  s.stage, p))
    return false;
  // JNI and value decoding can consume the captured scene's remaining
  // age. Even a newer matching witness must not renew this older read.
  const uint64_t checkedAt=clock();
  if (checkedAt<now || checkedAt-s.atMs>350u ||
      !OriginalModHumanSceneCurrent(s, checkedAt))
    return false;
  scene = s;
  packet = p;
  return true;
}
// Implemented in the ORIGINAL d3d8.cpp translation unit, where the pinned
// Android backend actually lives. This is a mod visual only, never P2 setup.
void DrawOriginalModHumans(const ModHumanOriginalScene &,
                           const ModHumanPresentation &, uint32_t grid,
                           ModHumanClock clock, JNIEnv *env, jobject activity) noexcept;
} // namespace blackcoop
