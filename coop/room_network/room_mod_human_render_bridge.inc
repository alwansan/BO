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
#include "coop/room_original_frame_continuity_contract.hpp"
#ifdef __ANDROID__
#include <sys/system_properties.h>
#endif
namespace {
bool ModHostDeferredLab() noexcept {
#ifdef __ANDROID__
  static const bool emulator=[]{
    char value[PROP_VALUE_MAX]{};
    return __system_property_get("ro.kernel.qemu",value)==1 && value[0]=='1';
  }();
  return emulator;
#else
  return false;
#endif
}
}
void blackcoop::DrawOriginalModHumans(const ModHumanOriginalScene &scene,
                                      const ModHumanPresentation &packet,
                                      uint32_t grid,
                                      ModHumanClock clock, JNIEnv *env,
                                      jobject activity) noexcept {
  try {
    if (!clock || packet.originalEpisode != scene.episode ||
        packet.level != scene.level || packet.stage != scene.stage ||
        uint64_t(scene.world) + 0x4960u != grid)
      return;
    std::lock_guard<std::recursive_mutex> lock(d3d::Lock());
    // Lock acquisition may consume the current scene's remaining age
    // and the visual transition interval. Sample only after acquisition,
    // before inspecting the camera or consuming its attempted serial.
    const uint64_t renderAt=clock();
    if (!ModHumanCapturedSceneCurrent(scene, renderAt) || !d3d::g_backend)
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
    upload.CollectIdle(*d3d::g_backend);
    // Geometry for this frame only. Authority and name requests continue
    // using the exact original packet, never interpolated coordinates.
    static ModHumanVisualMotion motion;
    const auto rendered=motion.Render(packet,scene.world,camera.serial,renderAt);
    const auto scope = [&](uint32_t peer) {
      OriginalWorldCameraFrame current;
      ModHumanOriginalScene liveScene;
      ModHumanPresentation livePacket;
      // Room membership and COMMIT can be revoked by a network worker after
      // the initial JNI copy, including while Allocate or WaitFence runs.
      // Re-read the authoritative Java facade before every queued draw.
      if (!ReadOriginalModHumanPresentation(env, activity, grid, clock,
                                              liveScene, livePacket) ||
          !SameModHumanTicket(packet, livePacket) ||
          livePacket.tick < packet.tick ||
          !ModHumanCapturedSceneCurrent(scene, clock()) ||
          !ReadCurrentOriginalWorldCameraFrame(current) ||
          current.serial != camera.serial ||
          current.source.world != scene.world || !stageMatches()){
        motion.Reset();
        return ModHumanDrawScope::StopBatch;
      }
      // Only after the common scene/room/camera checks have succeeded
      // may a retired pose, obsolete tint or displaced visual position
      // skip just its own marker. Bound the actual interpolated geometry
      // against the latest qualified position, not only the raw endpoint.
      if (!ModHumanHasRecentOriginalPose(livePacket, peer) ||
          !ModHumanPadTintStillCurrent(packet, livePacket, peer) ||
          !ModHumanPositionStillCurrent(rendered,livePacket,peer) ||
          !ModHumanHeadingStillCurrent(rendered,livePacket,peer)){
        motion.BreakPeer(peer); // do not interrupt independently valid peers
        return ModHumanDrawScope::SkipPeer;
      }
      return ModHumanDrawScope::Current;
    };
    uint32_t completedPeers=0;
    bool bodyBatchFinished=false;
    static uint32_t clipEpisode=0,clipSeen=0;
    static uint64_t clipAt=0,sampleAt=0;
    static unsigned sampleCount=0;
    // Retain the synchronous path for every scheduled projection sample.
    // No delayed projection can enter a later input window.
    const bool betweenSamples=clipEpisode==scene.episode && sampleCount &&
        renderAt>=sampleAt && renderAt-sampleAt<2000u;
    bool deferred=false;
    const auto submitted=SubmitModHumanPresentation(*d3d::g_backend, upload, d3d::State(),
                                                     camera, rendered, scope,&completedPeers,
                                                     &bodyBatchFinished,
      {clock, [](uint64_t start,uint64_t end) noexcept {
        OriginalLocalFrameGapTrace().BodyWait(start,end);
      }},betweenSamples && ModHostDeferredLab()?&deferred:nullptr);
    if(deferred){
      OriginalLocalFrameGapTrace().BodyDeferred();
      return;
    }
    if(!packet.epoch){
      static uint32_t previewReported=0;
      if(submitted&&bodyBatchFinished&&completedPeers&&previewReported!=packet.revision){
        previewReported=packet.revision;
        SendSafeWorldCodeToAndroid(2192);
      }
      if(!bodyBatchFinished)motion.Reset();
      return; // no pair diagnostics or name lookup
    }
    static uint32_t reportedEpisode=0;
    if(submitted&&reportedEpisode!=scene.episode){
      reportedEpisode=scene.episode;
      SendSafeWorldCodeToAndroid(2145);
    }
    // Diagnostic only, after the paired body completed its upload and fence.
    // Same interpolated pose and camera. Clip bounds do not attest pixels.
    if(submitted==1&&rendered.count==1&&bodyBatchFinished&&completedPeers){
      if(clipEpisode!=scene.episode){
        clipEpisode=scene.episode;clipSeen=0;clipAt=0;sampleAt=0;sampleCount=0;
      }
      // Match the 360 two-second presentation windows. In Preview332
      // the guest exhausted 180 samples during the second measured move.
      const bool due=sampleCount<360u&&(!sampleCount||
          (renderAt>=sampleAt&&renderAt-sampleAt>=2000u));
      if(due||(clipSeen!=15u&&(!clipAt||renderAt<clipAt||renderAt-clipAt>=250u))){
        clipAt=renderAt;
        ModBodyDraw probe;
        if(PrepareModHumanMarkerDraw(d3d::State(),camera,rendered.bodies[0],0xffffffffu,probe)){
          ModHumanDepthInterval depth;
          ModBodyClip clip=ModBodyClip::Unknown;
          ModClipSample sample=ModClipSample::Unknown;
          ModHumanProjectedDepth(probe,camera,depth,nullptr,&clip,due?&sample:nullptr);
          if(due){
            ++sampleCount;sampleAt=renderAt;
            SendSafeWorldCodeToAndroid(2163+static_cast<int>(sample));
          }
          const unsigned index=static_cast<unsigned>(clip);
          if(!(clipSeen&(1u<<index))){
            clipSeen|=1u<<index;
            SendSafeWorldCodeToAndroid(static_cast<int>(2159u+index));
          }
        }
      }
    }
    // A harmless peer-local skip must not suppress names of the other
    // completed bodies. Never proceed after a terminal body-batch failure,
    // even if some earlier draws completed. Each label still revalidates
    // its own exact source, camera and texture/vertex lease.
    if(!bodyBatchFinished)motion.Reset();
    if(!bodyBatchFinished||!completedPeers)return;
    static ModNameVertexUploadKernel nameUpload(*d3d::g_backend);
    static bool nameQueueUncertain=false;
    if(nameQueueUncertain||!nameUpload.BackendIs(*d3d::g_backend))return;
    const auto order=ModHumanDrawOrder(d3d::State(),camera,rendered);
    for(size_t at=0;at<packet.count&&at<packet.bodies.size();++at){
      const size_t slot=order[at];
      const auto& b=rendered.bodies[slot];
      if(b.peer<1||b.peer>4||!(completedPeers&(1u<<(b.peer-1)))||
         !ModHumanValidLabel(b.name,b.nameLength))continue;
      const auto nameScope=[&]{
        OriginalWorldCameraFrame current;
        ModHumanOriginalScene liveScene;
        ModHumanPresentation livePacket;
        return ReadOriginalModHumanPresentation(env,activity,grid,clock,liveScene,livePacket)&&
               SameModNameSource(packet,livePacket,b.peer)&&
               ModHumanPositionStillCurrent(rendered,livePacket,b.peer)&&
               ModHumanCapturedSceneCurrent(scene,clock())&&
               ReadCurrentOriginalWorldCameraFrame(current)&&
               current.serial==camera.serial&&current.source.world==scene.world&&stageMatches();
      };
      ModNameTexture texture;
      ModNameQuad quad;
      if(!nameScope()||
         !ReadOriginalModNameTexture(env,activity,grid,clock,scene,packet,b.peer,texture)||
         !PrepareModNameQuad(d3d::State(),camera,b,texture,quad)||!nameScope())continue;
      uint32_t textureHeader=0;
      if(!OriginalModNameTextures().Acquire(*d3d::g_backend,slot,texture,textureHeader,
                                             packet.count==1))continue;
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
