// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Appended to pinned Android d3d8.cpp. Original g_backend has process lifetime:
// EnsureBackend constructs once, no reset/recreation in this pinned source.
#include "coop/room_mod_human_presentation_witness.hpp"
#include "coop/room_mod_name_mask_witness.hpp"
#include "coop/room_mod_name_texture_lifetime.hpp"
#include "coop/room_mod_name_submit.hpp"
#include "coop/room_mod_placeholder_upload_kernel.hpp"
#include "coop/room_original_world_camera_witness.hpp"
#include "coop/room_world_tick.hpp"
void blackcoop::DrawOriginalModHumans(const ModHumanOriginalScene &scene,
                                      const ModHumanPresentation &packet,
                                      uint32_t grid,
                                      ModHumanClock clock, JNIEnv *env,
                                      jobject activity) noexcept {
  try {
    if (!clock || !OriginalModHumanSceneCurrent(scene, clock()) ||
        packet.originalEpisode != scene.episode ||
        packet.level != scene.level || packet.stage != scene.stage ||
        uint64_t(scene.world) + 0x4960u != grid)
      return;
    std::lock_guard<std::recursive_mutex> lock(d3d::Lock());
    if (!d3d::g_backend)
      return;
    OriginalWorldCameraFrame camera;
    if (!ReadCurrentOriginalWorldCameraFrame(camera) ||
        camera.source.world != scene.world)
      return;
    const auto stageMatches = [&] {
      return kernel::G<uint8_t>(scene.world + 0x5AECu) == scene.level &&
             kernel::G<uint8_t>(scene.world + 0x5AEDu) == scene.stage;
    };
    if (!stageMatches())
      return;
    // One batch per actual original camera begin, including repeated grid
    // callbacks. Do not retry a possibly queued failed batch in this frame.
    static uint64_t attemptedSerial = 0;
    if (camera.serial == attemptedSerial)
      return;
    attemptedSerial = camera.serial;
    static ModPlaceholderUploadKernel upload(*d3d::g_backend);
    if (!upload.BackendIs(*d3d::g_backend))
      return;
    const auto scope = [&](uint32_t peer) {
      OriginalWorldCameraFrame current;
      ModHumanOriginalScene liveScene;
      ModHumanPresentation livePacket;
      // Room membership and COMMIT can be revoked by a network worker after
      // the initial JNI copy, including while Allocate or WaitFence runs.
      // Re-read the authoritative Java facade before every queued draw.
      if (!ReadOriginalModHumanPresentation(env, activity, grid, clock(),
                                              liveScene, livePacket) ||
          !SameModHumanTicket(packet, livePacket) ||
          livePacket.tick < packet.tick ||
          !OriginalModHumanSceneCurrent(scene, clock()) ||
          !ReadCurrentOriginalWorldCameraFrame(current) ||
          current.serial != camera.serial ||
          current.source.world != scene.world || !stageMatches())
        return ModHumanDrawScope::StopBatch;
      // Only after the common scene/room/camera checks have succeeded
      // may a retired pose or obsolete tint skip just its own marker.
      if (!ModHumanHasRecentOriginalPose(livePacket, peer) ||
          !ModHumanPadTintStillCurrent(packet, livePacket, peer))
        return ModHumanDrawScope::SkipPeer;
      return ModHumanDrawScope::Current;
    };
    uint32_t completedPeers=0;
    const auto submitted=SubmitModHumanPresentation(*d3d::g_backend, upload, d3d::State(),
                                                     camera, packet, scope,&completedPeers);
    static uint32_t reportedEpisode=0;
    if(submitted&&reportedEpisode!=scene.episode){
      reportedEpisode=scene.episode;
      SendSafeWorldCodeToAndroid(2145);
    }
    // Optional name batch only after every eligible body has completed.
    // A partially failed body queue must not be followed by optional draws.
    uint32_t wanted=0;
    for(size_t i=0;i<packet.count&&i<packet.bodies.size();++i){
      const auto& b=packet.bodies[i];
      if(b.peer>=1&&b.peer<=4&&b.peer!=packet.self&&
         (b.flags&kModHumanRecentOriginalPose))wanted|=1u<<(b.peer-1);
    }
    if(!wanted||completedPeers!=wanted)return;
    static ModNameVertexUploadKernel nameUpload(*d3d::g_backend);
    static bool nameQueueUncertain=false;
    if(nameQueueUncertain||!nameUpload.BackendIs(*d3d::g_backend))return;
    const auto order=ModHumanDrawOrder(d3d::State(),camera,packet);
    for(size_t at=0;at<packet.count&&at<packet.bodies.size();++at){
      const size_t slot=order[at];
      const auto& b=packet.bodies[slot];
      if(b.peer<1||b.peer>4||!(completedPeers&(1u<<(b.peer-1)))||
         !ModHumanValidLabel(b.name,b.nameLength))continue;
      const auto nameScope=[&]{
        OriginalWorldCameraFrame current;
        ModHumanOriginalScene liveScene;
        ModHumanPresentation livePacket;
        return ReadOriginalModHumanPresentation(env,activity,grid,clock(),liveScene,livePacket)&&
               SameModNameSource(packet,livePacket,b.peer)&&
               OriginalModHumanSceneCurrent(scene,clock())&&
               ReadCurrentOriginalWorldCameraFrame(current)&&
               current.serial==camera.serial&&current.source.world==scene.world&&stageMatches();
      };
      ModNameTexture texture;
      ModNameQuad quad;
      if(!nameScope()||
         !ReadOriginalModNameTexture(env,activity,grid,clock,scene,packet,b.peer,texture)||
         !PrepareModNameQuad(d3d::State(),camera,b,texture,quad)||!nameScope())continue;
      uint32_t textureHeader=0;
      if(!OriginalModNameTextures().Acquire(*d3d::g_backend,slot,texture,textureHeader))continue;
      if(SubmitModNameQuad(*d3d::g_backend,nameUpload,quad,textureHeader,nameScope)==
         ModPlaceholderSubmitResult::Quarantined){
        nameQueueUncertain=true;break;
      }
    }
    // Completed leases are freed by the real fence path. Quarantine remains
    // bounded inside upload; never free uncertain queued data on room leave.
  } catch (...) {
  } // no exception escapes into original guest execution
}
