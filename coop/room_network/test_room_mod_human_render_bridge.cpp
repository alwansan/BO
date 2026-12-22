// Production draw bridge + actual SDK ABI, synthetic memory/JNI/deferred
// backend.
#include "room_mod_human_presentation_witness.hpp"
#include "room_original_world_camera_witness.hpp"
#include "room_mod_name_texture.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cassert>
#include <cstdarg>
#include <cstring>
#include <iostream>
#include <type_traits>
#include <vector>
static std::vector<uint8_t> memory(0x300000);
static unsigned allocations = 0, frees = 0, draws = 0;
static bool pending = false, vertexBusy = false, allowEmptyFence = false;
static unsigned nameDraws=0,nameAllocations=0,nameFrees=0,textureReservations=0,dirtyMarks=0;
static uint32_t nextHeader=0;
static bool nameFenceFailure=false;
static void (*afterNameAllocation)()=nullptr;
static std::array<blackcoop::ModNameVertex,6> completedNameVertices{};
static void (*afterAllocation)() = nullptr;
static unsigned clockCalls = 0, expireAfter = 0;
static uint64_t visualClock=101;
static void (*afterPresentationRegion)()=nullptr;
static uint64_t FixedClock101() noexcept {return 101;}
static uint64_t FixedClock451() noexcept {return 451;}
static JNIEnv *diagnosticEnv = nullptr;
static jobject diagnosticActivity = nullptr;
static unsigned renderDiagnostics = 0, clipDiagnostics = 0, sampleDiagnostics = 0, diagnosticRefs = 0;
static std::array<blackcoop::ModPlaceholderVertex, 360> completedVertices{};
void *SDL_GetAndroidJNIEnv() { return diagnosticEnv; }
void *SDL_GetAndroidActivity() { return diagnosticActivity; }
static uint64_t TestClock() noexcept {
  ++clockCalls;
  return expireAfter && clockCalls >= expireAfter ? 451 : visualClock;
}
namespace kernel {
uint8_t *g_base = memory.data();
}
namespace mem {
bool IsCommitted(uint32_t p) {
  return p >= 0x10000 && uint64_t(p) + 4096 <= memory.size();
}
uint32_t AllocContiguous(uint32_t n, uint32_t, uint32_t, uint32_t) {
  assert(!pending);
  if(n==768u*64u*4u){
    assert(textureReservations<3);
    nextHeader=0x130000+32*textureReservations;
    return 0x180000+0x30000*textureReservations++;
  }
  if(n==sizeof(completedNameVertices)){
    ++nameAllocations;nextHeader=0x131000;
    if(afterNameAllocation)afterNameAllocation();
    return 0x120000;
  }
  assert(n == sizeof(completedVertices));nextHeader=0x110000;
  ++allocations;
  if (afterAllocation) afterAllocation();
  return 0x100000;
}
uint32_t AllocSystem(uint32_t n, uint32_t) {
  assert(n == 20&&nextHeader);
  const auto h=nextHeader;nextHeader=0;return h;
}
void FreeContiguous(uint32_t p) {
  assert(!pending);
  if(p==0x120000){++nameFrees;return;}
  assert(p == 0x100000 && !vertexBusy);
  ++frees;
}
void FreeSystem(uint32_t p) {
  assert((p == 0x110000||p==0x131000) && !pending);
  if(p==0x110000)assert(!vertexBusy);
}
uint32_t PhysicalFromVirtual(uint32_t p) { return p; }
} // namespace mem
namespace gpu {
void MarkDirty(uint32_t header){assert(header>=0x130000&&header<=0x130040);++dirtyMarks;}
}
struct DeferredBackend : gpu::Backend {
  gpu::State queued{};
  unsigned emptyWaits=0;
  bool Init(uint32_t, uint32_t) override { return true; }
  void Clear(const gpu::State &, uint32_t, const uint8_t *, uint32_t, uint32_t,
             float, uint32_t) override {}
  void Copy(const gpu::Surface &, const gpu::Surface &, uint32_t, uint32_t,
            uint32_t) override {}
  void Present(const gpu::Surface &) override {}
  void Sync(uint32_t, uint32_t) override {}
  void SyncLate(uint32_t) override {}
  void Flush() override {}
  void SetGamma(const uint8_t *) override {}
  void Draw(const gpu::State &s, uint32_t p, uint32_t start, uint32_t n,
            const uint8_t *ix) override {
    assert(!pending && p == 5 && start == 0 && !ix);
    if(n==6){
      assert(s.vs_handle==0x142&&s.streams[0].stride==24&&s.textures[0]);
      assert(s.simple[gpu::kMZWriteEnable/4]==0&&s.simple[gpu::kMBlendEnable/4]==1);
      ++nameDraws;
    }else{
      assert(n==completedVertices.size()&&s.vs_handle==0x42&&s.streams[0].stride==16);
      ++draws;
    }
    queued = s;
    pending = true;
  }
  uint32_t Fence() override {
    assert(pending||allowEmptyFence);
    return nameFenceFailure&&queued.vs_handle==0x142?0:draws+nameDraws;
  }
  void WaitFence(uint32_t f) override {
    assert(f == draws+nameDraws);
    if(!pending){assert(allowEmptyFence);++emptyWaits;return;}
    const auto data = kernel::R32(queued.streams[0].vb + 4);
    if(queued.vs_handle==0x142){
      const auto texture=kernel::R32(queued.textures[0]+4);
      assert(data==0x120000&&(texture==0x180000||texture==0x1b0000||texture==0x1e0000));
      std::memcpy(completedNameVertices.data(),kernel::HostPtr(data),sizeof(completedNameVertices));
      assert(kernel::G<uint8_t>(texture+64+2*4+3)==255);
      pending=false;return;
    }
    std::memcpy(completedVertices.data(), kernel::HostPtr(data),
                sizeof(completedVertices));
    const auto &v = completedVertices.front();
    assert(v.argb != 0 && v.x > -200000 && v.x < 200000);
    pending = false;
  }
  bool FencePending(uint32_t) override { return pending; }
  bool Busy(uint32_t resource) override { return resource==0x110000&&vertexBusy; }
};
namespace d3d {
static gpu::State state;
static std::recursive_mutex mutex;
static void (*beforeLock)()=nullptr;
std::unique_ptr<gpu::Backend> g_backend = std::make_unique<DeferredBackend>();
gpu::State &State() { return state; }
std::recursive_mutex &Lock() {
  if(beforeLock)beforeLock(); // synthetic elapsed time at lock boundary
  return mutex;
}
} // namespace d3d
#include "room_mod_human_render_bridge.inc"
static std::array<jint, 133> values{
    2,   1,   2,   0,    1, 1, 0,   123, 15,  1, 7, 3, 0,   1,   2,   3, 2,
    100, 200, 300, 4500, 4, 3, 400, 500, 600, 0, 4, 4, 700, 800, 900, 0, 4};
static jsize length = 34;
static bool exception = false, missingMethod = false;
static unsigned deleted = 0, regions = 0;
int main() {
  using namespace blackcoop;
  constexpr uint32_t world = 0x10000, renderer = 0x30000, rw = 0x80000;
  auto &source = OriginalModHumanScenes();
  const auto episode = g_originalStageFileOpen.BeginOriginalLaunchAttempt();
  assert(episode == 1);
  assert(g_originalStageFileOpen.ArmOriginalResourceCollection(episode));
  source.Observe(episode, world, 2, 0, true, 100);
  using Table =
      std::remove_cv_t<std::remove_pointer_t<decltype(JNIEnv{}.functions)>>;
  Table table{};
  table.GetObjectClass = [](JNIEnv *, jobject) -> jclass {
    return reinterpret_cast<jclass>(1);
  };
  table.GetMethodID = [](JNIEnv *, jclass, const char *name,
                         const char *signature) -> jmethodID {
    if (std::strcmp(name, "coopRecordWorldTick") == 0) {
      assert(std::strcmp(signature, "(I)V") == 0);
      return reinterpret_cast<jmethodID>(5);
    }
    assert(std::strcmp(name, "coopPollOtherHumanPresentationFromGameThread") ==
               0 &&
           std::strcmp(signature, "()[I") == 0);
    return missingMethod ? nullptr : reinterpret_cast<jmethodID>(2);
  };
  table.CallObjectMethodV = [](JNIEnv *, jobject, jmethodID,
                               va_list) -> jobject {
    return reinterpret_cast<jobject>(3);
  };
  table.CallVoidMethodV = [](JNIEnv *, jobject, jmethodID method, va_list args) {
    assert(method == reinterpret_cast<jmethodID>(5));
    const int code=va_arg(args, int);
    if(code>=2163&&code<=2170){++sampleDiagnostics;return;}
    if(code>=2159&&code<=2162){++clipDiagnostics;return;}
    if(code==2192)return;
    assert(code==2145);
    ++renderDiagnostics;
  };
  table.ExceptionCheck = [](JNIEnv *) -> jboolean { return exception; };
  table.ExceptionClear = [](JNIEnv *) { exception = false; };
  table.DeleteLocalRef = [](JNIEnv *, jobject ref) {
    if(ref==diagnosticActivity)++diagnosticRefs;
    ++deleted;
  };
  table.GetArrayLength = [](JNIEnv *, jarray) -> jsize { return length; };
  table.GetIntArrayRegion = [](JNIEnv *, jintArray, jsize first, jsize n,
                               jint *out) {
    assert(first == 0 && n == length && (n == 22 || n == 34 || n == 133));
    ++regions;
    std::copy_n(values.begin(), n, out);
    if(afterPresentationRegion)afterPresentationRegion();
  };
  JNIEnv env{};
  env.functions = &table;
  auto activity = reinterpret_cast<jobject>(4);
  diagnosticEnv = &env;
  diagnosticActivity = activity;
  ModHumanOriginalScene scene;
  ModHumanPresentation packet;
  values[0]=3;length=133;
  values[34]=1;values[35]='A';
  values[67]=2;values[68]=0xd8;values[69]=0xb9;
  values[100]=1;values[101]='C';
  assert(ReadOriginalModHumanPresentation(&env, activity, world + 0x4960, FixedClock101,
                                          scene, packet));
  assert(deleted == 2 && regions == 1 && packet.count == 3);
  assert(packet.bodies[1].peer==3&&packet.bodies[1].nameLength==2&&
         packet.bodies[1].name[0]==0xd8&&packet.bodies[1].name[1]==0xb9);
  std::cout<<"MOD_HUMAN_ROSTER_LABEL_JNI_PASS bounded schema 3 copy; synthetic only\n";
  values[0]=2;
  length = 16;
  assert(!ReadOriginalModHumanPresentation(&env, activity, world + 0x4960, FixedClock101,
                                           scene, packet));
  assert(deleted == 4 && regions == 1);
  length = 34;
  missingMethod = true;
  assert(!ReadOriginalModHumanPresentation(&env, activity, world + 0x4960, FixedClock101,
                                           scene, packet));
  assert(deleted == 5);
  missingMethod = false;
  exception = true;
  assert(!ReadOriginalModHumanPresentation(&env, activity, world + 0x4960, FixedClock101,
                                           scene, packet));
  assert(!exception && deleted == 5);
  assert(!ReadOriginalModHumanPresentation(&env, activity, world + 0x4960, FixedClock451,
                                           scene, packet));
  assert(!ReadOriginalModHumanPresentation(&env, activity, world, FixedClock101, scene,
                                           packet));
  // Real witness/JNI copy with controlled elapsed time. At the inclusive
  // age boundary return the original scene; at expiry or rollback preserve
  // outputs and release both local references. A matching refreshed source
  // during JNI must not lend its newer age to the earlier capture.
  for(unsigned mode=0;mode<5;++mode){
    visualClock=101;
    ModHumanOriginalScene captured{99,0x20000,3,1,42};
    ModHumanPresentation decoded{};decoded.tick=99;
    const auto refs=deleted,copies=regions;
    switch(mode){
    case 0: afterPresentationRegion=[] {visualClock=450;};break;
    case 1: afterPresentationRegion=[] {visualClock=451;};break;
    case 2: afterPresentationRegion=[] {visualClock=100;};break;
    case 3: afterPresentationRegion=[] {visualClock=0;};break;
    default: afterPresentationRegion=[] {
      visualClock=451;
      OriginalModHumanScenes().Observe(1,0x10000,2,0,true,451);
    };break;
    }
    const bool ok=ReadOriginalModHumanPresentation(&env,activity,world+0x4960,
                                                   TestClock,captured,decoded);
    assert(ok==(mode==0)&&deleted==refs+2&&regions==copies+1);
    if(ok)assert(captured.episode==1&&captured.atMs==100&&decoded.tick==7);
    else assert(captured.episode==99&&captured.atMs==42&&decoded.tick==99);
    afterPresentationRegion=nullptr;
    visualClock=101;
    source.Observe(episode,world,2,0,true,100); // restore fixture only
  }
  std::cout<<"MOD_HUMAN_JNI_SCENE_CLOCK_PASS elapsed copy, inclusive age, rollback and no renewal from newer local witness; synthetic only\n";
  kernel::W32(0x2D45D4, world);
  kernel::W32(0x2D67F4, renderer);
  kernel::W32(world + 0x5AE0, 0x1C);
  kernel::W32(world + 0x5AE4, 0x1D);
  kernel::G<uint8_t>(world + 0x5AEC) = 2;
  kernel::W32(renderer + 0xD4A8, rw);
  kernel::W32(renderer + 0xD590, renderer + 0xD450);
  auto &s = d3d::State();
  s.rt = {1, 2, 3, 4};
  s.zs = {5, 6, 7, 8};
  s.viewport = {0, 0, 640, 480, 0, 1};
  s.zscale = 1;
  s.transforms[2] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  s.transforms[3] = s.transforms[2];
  const gpu::State before = s;
  assert(OriginalModNameTextures().ReserveAtBackendInit(*d3d::g_backend)&&textureReservations==3);
  const auto original = memory;
  ObserveOriginalWorldCameraAfterBegin(rw, 1);
  DrawOriginalModHumans(scene, packet, world + 0x4960, TestClock, &env, activity);
  assert(draws == 3 && allocations == 3 && frees == 3 && !pending &&
         renderDiagnostics == 1);
  assert(s.transforms == before.transforms &&
         s.streams[0].vb == before.streams[0].vb);
  DrawOriginalModHumans(scene, packet, world + 0x4960, TestClock, &env, activity);
  assert(draws == 3);
  ObserveOriginalWorldCameraAfterBegin(rw, 1);
  DrawOriginalModHumans(scene, packet, world, TestClock, &env, activity);
  assert(draws == 3);
  kernel::G<uint8_t>(world + 0x5AED) = 1;
  DrawOriginalModHumans(scene, packet, world + 0x4960, TestClock, &env, activity);
  assert(draws == 3);
  kernel::G<uint8_t>(world + 0x5AED) = 0;
  // The real wall clock is re-read before upload/draw, not frozen before
  // JNI or a long fence wait. Expiration AFTER allocation frees safely.
  ObserveOriginalWorldCameraAfterBegin(rw, 1);
  clockCalls = 0;
  expireAfter = 5;
  DrawOriginalModHumans(scene, packet, world + 0x4960, TestClock, &env, activity);
  assert(draws == 3 && allocations == 4 && frees == 4 && !pending);
  expireAfter = 0;
  // An ABORT/roster change after JNI succeeds must revoke the batch before
  // upload can reach Draw. A replacement committed ticket also cannot borrow
  // the old packet even if the episode and native world remain unchanged.
  ObserveOriginalWorldCameraAfterBegin(rw, 1);
  afterAllocation = [] { ++values[5]; };
  DrawOriginalModHumans(scene, packet, world + 0x4960, TestClock, &env, activity);
  afterAllocation = nullptr;
  assert(draws == 3 && allocations == 5 && frees == 5 && !pending);
  --values[5];
  ObserveOriginalWorldCameraAfterBegin(rw, 1);
  afterAllocation = [] { length = 16; };
  DrawOriginalModHumans(scene, packet, world + 0x4960, TestClock, &env, activity);
  afterAllocation = nullptr;
  length = 34;
  assert(draws == 3 && allocations == 6 && frees == 6 && !pending);
  assert(g_originalStageFileOpen.BeginOriginalLaunchAttempt() == 2);
  DrawOriginalModHumans(scene, packet, world + 0x4960, TestClock, &env, activity);
  assert(draws == 3);
  std::thread foreign([&] {
    ModHumanOriginalScene reject;
    assert(!source.Read(101, reject));
  });
  foreign.join();
  assert(renderDiagnostics == 1);
  // Two independent local-role fixtures of one signed two-human scene.
  // Exercise the existing JNI -> actual bridge -> deferred upload path.
  // These are value fixtures, not two engines or a GPU pixel readback.
  assert(g_originalStageFileOpen.ArmOriginalResourceCollection(2));
  source.Observe(2, world, 2, 0, true, 100);
  length = 22;
  values = {2, 2, 2, 0, 2, 1, 0, 124, 3, 1, 1, 1,
            0, 1, 2, 3, 2, 9075, 14000, 11000, 0, 4};
  const auto& queued=static_cast<const DeferredBackend&>(*d3d::g_backend).queued;
  auto drawPose = [&](uint32_t self, uint32_t peer) {
    ModHumanOriginalScene liveScene;
    ModHumanPresentation livePacket;
    assert(ReadOriginalModHumanPresentation(&env, activity, world + 0x4960,
                                            FixedClock101, liveScene, livePacket));
    assert(livePacket.self == self && livePacket.count == 1 &&
           livePacket.bodies[0].peer == peer && peer != self);
    const unsigned d = draws, a = allocations, f = frees;
    ObserveOriginalWorldCameraAfterBegin(rw, 1);
    DrawOriginalModHumans(liveScene, livePacket, world + 0x4960, TestClock,
                          &env, activity);
    assert(draws == d + 1 && allocations == a + 1 && frees == f + 1 &&
           !pending);
    assert(queued.simple[gpu::kMBlendColor/4]==0x424f4833u);
    assert(!queued.simple[gpu::kMBlendEnable/4]&&!queued.simple[gpu::kMZWriteEnable/4]);
    assert(queued.rs[gpu::kRsZEnable]&&queued.simple[gpu::kMZFunc/4]==0x203u);
    assert(s.transforms == before.transforms &&
           s.streams[0].vb == before.streams[0].vb);
    return completedVertices;
  };
  auto checkBox = [](const auto &verts, float x, float y, float z,
                     uint32_t color) {
    float minX = verts[0].x, maxX = minX;
    float minY = verts[0].y, maxY = minY;
    float minZ = verts[0].z, maxZ = minZ;
    for (const auto &v : verts) {
      assert(std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z));
      assert(v.argb == color);
      minX = std::min(minX, v.x); maxX = std::max(maxX, v.x);
      minY = std::min(minY, v.y); maxY = std::max(maxY, v.y);
      minZ = std::min(minZ, v.z); maxZ = std::max(maxZ, v.z);
    }
    auto close = [](float a, float b) { return std::fabs(a - b) < .001f; };
    assert(close(minX, x - .225f) && close(maxX, x + .225f));
    assert(close(minY, y) && close(maxY, y + 1.7f));
    // The pack extends 225 mm behind the feet; boot toes reach 220 mm ahead.
    assert(close(minZ, z - .225f) && close(maxZ, z + .220f));
    for (size_t boot = 2; boot <= 3; ++boot) {
      float heel = maxZ, toe = minZ, inner = .225f, outer = -.225f;
      for (size_t i = boot * 36; i < (boot + 1) * 36; ++i) {
        const auto &v = verts[i];
        const float lateral = (boot == 2 ? -1.f : 1.f) * (v.x - x);
        inner = std::min(inner, lateral); outer = std::max(outer, lateral);
        heel = std::min(heel, v.z); toe = std::max(toe, v.z);
      }
      assert(close(inner, .010f) && close(outer, .100f));
      assert(close(heel, z - .100f) && close(toe, z + .220f));
    }
  };
  auto shifted = [](const auto &a, const auto &b, float dx, float dz) {
    for (size_t i = 0; i < a.size(); ++i) {
      assert(std::fabs(b[i].x - a[i].x - dx) < .001f &&
             std::fabs(b[i].y - a[i].y) < .001f &&
             std::fabs(b[i].z - a[i].z - dz) < .001f &&
             b[i].argb == a[i].argb);
    }
  };
  auto turned = [](const auto &base, const auto &after, float x, float z,
                   float sign) {
    for (size_t i = 0; i < base.size(); ++i) {
      const float expectedX = x + sign * (base[i].z - z);
      const float expectedZ = z - sign * (base[i].x - x);
      assert(std::fabs(after[i].x - expectedX) < .001f &&
             std::fabs(after[i].z - expectedZ) < .001f &&
             after[i].y == base[i].y && after[i].argb == base[i].argb);
    }
  };
  auto checkBody = [](const auto &verts, float x, float z) {
    // Distinct legs, arms, rear pack, head and forward visor. A single
    // solid box with the same bounding extents must fail this test.
    for(size_t i=0;i<36;++i){
      assert(verts[i].x<x && verts[36+i].x>x);
      assert(verts[6*36+i].x<x-.14f && verts[7*36+i].x>x+.14f);
      assert(verts[5*36+i].z<z && verts[9*36+i].z>z);
      assert(verts[8*36+i].y>verts[4*36+i].y);
    }
  };
  // Host sees ONLY guest 2. Forty cm of remote movement changes Z only.
  const auto guestBefore = drawPose(1, 2);
  checkBox(guestBefore, 90.75f, 140.f, 110.f, 0xff40c0ffu);
  ++values[10];
  values[19] += 40;
  const auto guestAfter = drawPose(1, 2);
  checkBox(guestAfter, 90.75f, 140.f, 110.4f, 0xff40c0ffu);
  shifted(guestBefore, guestAfter, 0.f, .4f);
  checkBody(guestAfter, 90.75f, 110.4f);
  ++values[10]; values[20] = 9000; // stationary guest turns toward +X
  const auto guestTurn = drawPose(1, 2);
  turned(guestAfter, guestTurn, 90.75f, 110.4f, 1.f);
  values[20] = 0;
  // Separate guest-local episode, same signed ticket; now ONLY host 1.
  assert(g_originalStageFileOpen.BeginOriginalLaunchAttempt() == 3);
  assert(g_originalStageFileOpen.ArmOriginalResourceCollection(3));
  source.Observe(3, world, 2, 0, true, 100);
  values[1] = 3; values[9] = 2; values[10] = 1; values[16] = 1;
  values[17] = 9000; values[18] = 14000; values[19] = 11000;
  const auto hostBefore = drawPose(2, 1);
  checkBox(hostBefore, 90.f, 140.f, 110.f, 0xffffc040u);
  ++values[10];
  values[17] += 120;
  const auto hostAfter = drawPose(2, 1);
  checkBox(hostAfter, 91.2f, 140.f, 110.f, 0xffffc040u);
  shifted(hostBefore, hostAfter, 1.2f, 0.f);
  checkBody(hostAfter, 91.2f, 110.f);
  ++values[10]; values[20] = -9000; // stationary host turns toward -X
  const auto hostTurn = drawPose(2, 1);
  turned(hostAfter, hostTurn, 91.2f, 110.f, -1.f);
  assert(draws == 9 && allocations == 12 && frees == 12 && !pending &&
         renderDiagnostics == 3);
  // Guest's view of host: changing pad intent tints the SAME owned
  // geometry, never moves its feet or claims a weapon/jump animation.
  const std::array<uint32_t,3> intentColors{0xffff8040u,0xff9fdf40u,0xffffdf9fu};
  for(int32_t intent=1;intent<=3;++intent){
    ++values[10];values[21]=4|intent;
    const auto tinted=drawPose(2,1);
    for(size_t i=0;i<tinted.size();++i){
      assert(tinted[i].x==hostTurn[i].x&&tinted[i].y==hostTurn[i].y&&
             tinted[i].z==hostTurn[i].z&&tinted[i].argb==intentColors[intent-1]);
    }
  }
  ModHumanOriginalScene intentScene;
  ModHumanPresentation activeIntent;
  assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,intentScene,activeIntent));
  ObserveOriginalWorldCameraAfterBegin(rw,1);
  afterAllocation=[] { ++values[10];values[21]=4; };
  DrawOriginalModHumans(intentScene,activeIntent,world+0x4960,TestClock,&env,activity);
  afterAllocation=nullptr;
  // Release arrived before the final scope check: do not enqueue old tint.
  assert(draws==12&&allocations==16&&frees==16&&!pending);
  const auto neutralHost=drawPose(2,1);
  for(size_t i=0;i<neutralHost.size();++i){
    assert(neutralHost[i].x==hostTurn[i].x&&neutralHost[i].y==hostTurn[i].y&&
           neutralHost[i].z==hostTurn[i].z&&neutralHost[i].argb==hostTurn[i].argb);
  }
  assert(draws==13&&allocations==17&&frees==17&&!pending);
  std::cout<<"MOD_HUMAN_PAD_INTENT_NATIVE_PASS host intent colors on unchanged geometry, release during upload rejects old tint, neutral returns; synthetic only\n";
  // Same signed scene, four-person presentation: only peer 3 has a
  // recent original source. Retained 1/4 remain in the complete roster.
  length=34;
  values={2,3,2,0,3,2,0,125,15,2,1,3,0,1,2,3,
          1,9000,14000,11000,0,0,3,9150,14000,11000,0,4,4,9225,14000,11000,0,0};
  ModHumanOriginalScene mixedScene;
  ModHumanPresentation mixedPacket;
  assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,mixedScene,mixedPacket));
  assert(mixedPacket.count==3&&!ModHumanHasRecentOriginalPose(mixedPacket,1)&&
         ModHumanHasRecentOriginalPose(mixedPacket,3)&&!ModHumanHasRecentOriginalPose(mixedPacket,4));
  ObserveOriginalWorldCameraAfterBegin(rw,1);
  DrawOriginalModHumans(mixedScene,mixedPacket,world+0x4960,TestClock,&env,activity);
  assert(draws==14&&allocations==18&&frees==18&&!pending);
  assert(queued.simple[gpu::kMBlendColor/4]==0x424f4831u);
  checkBox(completedVertices,91.5f,140.f,110.f,0xff70e080u);
  // The peer loses its recent sample during allocation; a newer world
  // tick and retained pose must not allow a stale marker to be submitted.
  ObserveOriginalWorldCameraAfterBegin(rw,1);
  afterAllocation=[] { ++values[10]; values[27]=0; };
  DrawOriginalModHumans(mixedScene,mixedPacket,world+0x4960,TestClock,&env,activity);
  afterAllocation=nullptr;
  assert(draws==14&&allocations==19&&frees==19&&!pending);
  // A later original-source publication for peer 4 draws only that peer.
  ++values[10]; values[33]=4;
  assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,mixedScene,mixedPacket));
  ObserveOriginalWorldCameraAfterBegin(rw,1);
  DrawOriginalModHumans(mixedScene,mixedPacket,world+0x4960,TestClock,&env,activity);
  assert(draws==15&&allocations==20&&frees==20&&!pending);
  checkBox(completedVertices,92.25f,140.f,110.f,0xffd080ffu);
  std::cout<<"MOD_HUMAN_RECENT_ORIGINAL_POSE_DRAW_PASS: independent visible peers, held roster, revoke during upload, source returns; synthetic only\n";
  // All three initially qualify. Lose the first peer during allocation:
  // the lease is freed before Draw, while the two later peers are still
  // independently eligible. This uses the real staged bridge, not a
  // standalone drawing policy. Outside-frustum depth retains peer order.
  ++values[10];values[21]=4;values[27]=4;values[33]=4;
  assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,mixedScene,mixedPacket));
  const auto beforeLocalDraws=draws,beforeLocalAlloc=allocations,beforeLocalFree=frees;
  ObserveOriginalWorldCameraAfterBegin(rw,1);
  afterAllocation=[] { if(values[21]){++values[10];values[21]=0;} };
  DrawOriginalModHumans(mixedScene,mixedPacket,world+0x4960,TestClock,&env,activity);
  afterAllocation=nullptr;
  assert(draws==beforeLocalDraws+2&&allocations==beforeLocalAlloc+3&&
         frees==beforeLocalFree+3&&!pending);
  checkBox(completedVertices,92.25f,140.f,110.f,0xffd080ffu);
  // A momentary release invalidates just the captured active tint, not
  // the other two bodies. Global revocation tests above still stop all.
  ++values[10];values[21]=5;
  assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,mixedScene,mixedPacket));
  ObserveOriginalWorldCameraAfterBegin(rw,1);
  afterAllocation=[] { if(values[21]==5){++values[10];values[21]=4;} };
  DrawOriginalModHumans(mixedScene,mixedPacket,world+0x4960,TestClock,&env,activity);
  afterAllocation=nullptr;
  assert(draws==beforeLocalDraws+4&&allocations==beforeLocalAlloc+6&&
         frees==beforeLocalFree+6&&!pending);
  checkBox(completedVertices,92.25f,140.f,110.f,0xffd080ffu);
  std::cout<<"MOD_HUMAN_PEER_LOCAL_DRAW_SKIP_PASS retired pose and changed intent skip only one peer, others complete, common scope still fail closed; synthetic only\n";
  std::cout << "TWO_ROLE_RENDER_HEADING_PASS: opposite peer yaw rotates "
               "tapered footprint, feet and colors unchanged; SYNTHETIC SOURCE ONLY\n";
  std::cout << "TWO_ROLE_RENDER_VERTEX_MOTION_PASS: opposite peer only, "
               "all 360 uploaded vertices translated, color and camera preserved; "
               "SYNTHETIC SOURCE ONLY\n";
  // All guest game bytes outside the two mod-owned allocations remain exact.
  for (size_t i = 0; i < memory.size(); i++) {
    if ((i >= 0x100000 && i < 0x100000 + sizeof(completedVertices)) || (i >= 0x110000 && i < 0x110014))
      continue;
    assert(memory[i] == original[i]);
  }
  std::cout << "MOD_HUMAN_NATIVE_BRIDGE_PASS JNI ownership, full source scene, "
               "camera/grid, deferred fence; synthetic only\n";
  // Independently exercise the staged JNI mask consumer. No label draw,
  // texture lease or real JVM/Android is claimed by this fixture.
  values={3,3,2,0,3,-1,0,-123,3,2,7,1,-1,1,2,-3,
          1,9000,14000,11000,0,4,2,0xd8,0xb9};
  length=55;
  std::array<int32_t,133> encoded{};
  ModHumanOriginalScene nameScene;
  ModHumanPresentation named;
  // The existing int-array fixture only accepted older lengths; replace
  // its copy callback for the schema3 two-human frame.
  table.GetIntArrayRegion=[](JNIEnv*,jintArray,jsize first,jsize n,jint* out){
    // The later motion fixture returns one unnamed schema-2 peer.
    // Keep the exact length/schema checks for both named frame sizes.
    assert(first==0&&n==length&&
           ((values[0]==3&&(n==55||n==133))||(values[0]==2&&n==22)||n==10));
    std::copy_n(values.begin(),n,out);
  };
  assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,nameScene,named));
  assert(EncodeModNameRequest(named,1,encoded)==55);
  assert(std::equal(encoded.begin(),encoded.begin()+55,values.begin()));
  assert(EncodeModNameRequest(named,2,encoded)==0);
  static jsize maskLength=4+8*4;
  static unsigned requests=0,byteCopies=0,localDeletes=0;
  static bool badMask=false,copyError=false,missingName=false;
  static void (*afterReply)()=nullptr;
  static std::array<jint,133> requestInts{};
  static uint32_t requestedPeers=0;
  table.GetMethodID=[](JNIEnv*,jclass,const char* name,const char* signature)->jmethodID{
    if(std::strcmp(name,"coopPollOriginalNameMaskFromGameThread")==0){
      assert(std::strcmp(signature,"([II)[B")==0);
      return missingName?nullptr:reinterpret_cast<jmethodID>(6);
    }
    if(std::strcmp(name,"coopRecordWorldTick")==0)return reinterpret_cast<jmethodID>(5);
    assert(std::strcmp(name,"coopPollOtherHumanPresentationFromGameThread")==0&&
           std::strcmp(signature,"()[I")==0);
    return reinterpret_cast<jmethodID>(2);
  };
  table.NewIntArray=[](JNIEnv*,jsize n)->jintArray{
    assert(n==length&&(n==55||n==133));return reinterpret_cast<jintArray>(7);
  };
  table.SetIntArrayRegion=[](JNIEnv*,jintArray array,jsize first,jsize n,const jint* in){
    assert(array==reinterpret_cast<jintArray>(7)&&first==0&&n==length&&(n==55||n==133));
    std::copy_n(in,n,requestInts.begin());
  };
  table.CallObjectMethodV=[](JNIEnv*,jobject,jmethodID method,va_list args)->jobject{
    if(method==reinterpret_cast<jmethodID>(2))return reinterpret_cast<jobject>(3);
    assert(method==reinterpret_cast<jmethodID>(6));
    assert(va_arg(args,jobject)==reinterpret_cast<jobject>(7));
    const auto peer=static_cast<uint32_t>(va_arg(args,jint));
    ModHumanPresentation expectedMask,liveMask;
    assert(DecodeModHumanPresentation(requestInts.data(),size_t(length),3,2,0,expectedMask));
    assert(DecodeModHumanPresentation(values.data(),size_t(length),3,2,0,liveMask));
    // The real cache accepts an advancing tick for an unchanged exact
    // peer/name/ticket; the captured frame need not equal the newer roster poses.
    assert(SameModNameSource(expectedMask,liveMask,peer));
    requestedPeers|=1u<<(peer-1);
    ++requests;
    if(afterReply)afterReply();
    return reinterpret_cast<jobject>(8);
  };
  table.GetArrayLength=[](JNIEnv*,jarray array)->jsize{
    if(array==reinterpret_cast<jarray>(8))return maskLength;
    assert(array==reinterpret_cast<jarray>(3));return length;
  };
  table.GetByteArrayRegion=[](JNIEnv*,jbyteArray array,jsize first,jsize n,jbyte* out){
    assert(array==reinterpret_cast<jbyteArray>(8)&&first==0&&n==36);
    ++byteCopies;std::fill_n(out,n,jbyte(0));out[1]=8;out[3]=4;
    out[4+8+2]=jbyte(-1);if(badMask)out[4]=1;if(copyError)exception=true;
  };
  table.DeleteLocalRef=[](JNIEnv*,jobject ref){
    if(ref==diagnosticActivity){++diagnosticRefs;return;}
    assert(ref==reinterpret_cast<jobject>(1)||ref==reinterpret_cast<jobject>(3)||
           ref==reinterpret_cast<jobject>(7)||ref==reinterpret_cast<jobject>(8));
    ++localDeletes;
  };
  ModNameTexture label;
  auto pollName=[&]{
    return ReadOriginalModNameTexture(&env,activity,world+0x4960,TestClock,nameScene,named,1,label);
  };
  assert(pollName()&&requests==1&&byteCopies==1&&localDeletes==7&&
         label.width==8&&label.height==4&&label.pitch==64&&label.bgra[64+2*4+3]==255);
  // Production JNI conversion preserves the white glyph and adds only
  // a bounded dark neighbor. The transparent border and row padding stay.
  const auto pixel=[&](unsigned x,unsigned y,unsigned channel){
    return label.bgra[y*label.pitch+x*4+channel];
  };
  for(unsigned channel=0;channel<3;++channel){
    assert(pixel(2,1,channel)==255);
    assert(pixel(1,1,channel)==0&&pixel(3,1,channel)==0&&pixel(2,2,channel)==0);
  }
  assert(pixel(1,1,3)==255&&pixel(3,1,3)==255&&pixel(2,2,3)==255);
  assert(pixel(2,0,3)==0&&pixel(2,3,3)==0&&pixel(4,1,3)==0&&pixel(1,2,3)==0);
  assert(std::all_of(label.bgra.begin()+32,label.bgra.begin()+64,[](uint8_t b){return b==0;}));
  {
    std::array<uint8_t,4+8*4> partial{};
    partial[1]=8;partial[3]=4;partial[4+8+2]=128;
    ModNameTexture faded;
    assert(PrepareModNameTexture(partial.data(),partial.size(),faded));
    assert(faded.bgra[64+2*4]==255&&faded.bgra[64+2*4+3]==128);
    assert(faded.bgra[64+1*4]==0&&faded.bgra[64+1*4+3]==128);
    assert(faded.bgra[64+4*4+3]==0&&faded.bgra[2*4+3]==0);
  }
  std::cout<<"MOD_NAME_BOUNDED_CONTRAST_EDGE_PASS original coverage, dark adjacent texels, transparent border and no dilation cascade; synthetic only\n";
  const auto maskBefore=label.bgra;
  maskLength=0;
  assert(!pollName()&&byteCopies==1);
  maskLength=4+768*64+1;
  assert(!pollName()&&byteCopies==1);
  maskLength=36;badMask=true;
  assert(!pollName()&&byteCopies==2);badMask=false;
  copyError=true;
  assert(!pollName()&&!exception&&byteCopies==3);copyError=false;
  missingName=true;
  const auto beforeMissing=requests;
  assert(!pollName()&&requests==beforeMissing);missingName=false;
  afterReply=[] {values[23]='B';values[22]=1;values[24]=0;};
  assert(!pollName());afterReply=nullptr;
  values[22]=2;values[23]=0xd8;values[24]=0xb9;
  afterReply=[] {++values[4];};
  assert(!pollName());afterReply=nullptr;--values[4];
  afterReply=[] {++values[10];values[21]=0;};
  assert(!pollName());afterReply=nullptr;--values[10];values[21]=4;
  assert(label.bgra==maskBefore&&draws==19&&allocations==26&&frees==26);
  assert(pollName());
  std::cout<<"MOD_NAME_MASK_JNI_SCOPE_PASS exact bounded schema3 copy, local refs, malformed/oversize and stale source rejected; synthetic only\n";
  // Production quad geometry: near either horizontal edge, the complete
  // label remains above the on-screen anchor without changing UV/width/depth.
  {
    blackcoop::OriginalWorldCameraFrame camera;
    camera.serial=1;camera.view=s.transforms[2];camera.projection=s.transforms[3];
    // Exact identity projection isolates edge placement from engine camera.
    camera.view={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    camera.projection=camera.view;
    auto body=named.bodies[0];body.x=0;body.y=-185;body.z=50;
    blackcoop::ModNameQuad middle,edge,rejected;
    assert(blackcoop::PrepareModNameQuad(s,camera,body,label,middle));
    for(int direction:{-1,1}){
      body.x=100*direction;
      assert(blackcoop::PrepareModNameQuad(s,camera,body,label,edge));
      assert(direction<0?edge.vertices[0].x==-1.f:edge.vertices[1].x==1.f);
      for(size_t i=0;i<edge.vertices.size();++i){
        assert(edge.vertices[i].x>=-1.f&&edge.vertices[i].x<=1.f);
        assert(edge.vertices[i].y==middle.vertices[i].y&&edge.vertices[i].z==middle.vertices[i].z&&
               edge.vertices[i].u==middle.vertices[i].u&&edge.vertices[i].v==middle.vertices[i].v);
      }
      assert(std::fabs((edge.vertices[1].x-edge.vertices[0].x)-
                      (middle.vertices[1].x-middle.vertices[0].x))<1e-6f);
      body.x=101*direction;
      assert(!blackcoop::PrepareModNameQuad(s,camera,body,label,rejected));
    }
    body.x=0;body.y=-80;
    assert(!blackcoop::PrepareModNameQuad(s,camera,body,label,rejected));
    std::cout<<"MOD_NAME_HORIZONTAL_EDGE_FIT_PASS on-screen full label, same size/UV/depth, offscreen anchors rejected; synthetic only\n";
    // Same actual geometry helper: isolate vertical fitting with an
    // otherwise unchanged on-screen projection, then combine both edges.
    body.y=-185;body.x=0;
    const float dy=middle.vertices[0].y-middle.vertices[2].y;
    assert(dy>0.f&&dy<=.300001f);
    for(float anchor:{1.f-dy*.5f,1.f}){
      camera.projection[13]=anchor;
      for(int x:{-100,0,100}){
        body.x=x;
        assert(blackcoop::PrepareModNameQuad(s,camera,body,label,edge));
        assert(edge.vertices[0].y==1.f&&edge.vertices[2].y<=anchor);
        assert(std::fabs((edge.vertices[0].y-edge.vertices[2].y)-dy)<1e-6f);
        assert(std::fabs((edge.vertices[1].x-edge.vertices[0].x)-
                         (middle.vertices[1].x-middle.vertices[0].x))<1e-6f);
        for(size_t i=0;i<edge.vertices.size();++i){
          assert(edge.vertices[i].x>=-1.f&&edge.vertices[i].x<=1.f&&
                 edge.vertices[i].y>=-1.f&&edge.vertices[i].y<=1.f);
          assert(edge.vertices[i].z==middle.vertices[i].z&&
                 edge.vertices[i].u==middle.vertices[i].u&&edge.vertices[i].v==middle.vertices[i].v);
        }
      }
    }
    body.x=0;
    for(float anchor:{-1.01f,1.01f}){
      camera.projection[13]=anchor;
      assert(!blackcoop::PrepareModNameQuad(s,camera,body,label,rejected));
    }
    camera.projection[13]=-1.f;
    assert(blackcoop::PrepareModNameQuad(s,camera,body,label,edge));
    assert(edge.vertices[2].y==-1.f);
    std::cout<<"MOD_NAME_VERTICAL_EDGE_FIT_PASS top and corner fit at unchanged size/depth/UV, offscreen anchors rejected; synthetic only\n";
  }
  // Actual staged original bridge with in-frustum synthetic named body.
  // Existing body counts remain independent of the optional label queue.
  values[17]=0;values[18]=-185;values[19]=50;
  assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,nameScene,named));
  const auto drawNamed=[&]{
    ObserveOriginalWorldCameraAfterBegin(rw,1);
    DrawOriginalModHumans(nameScene,named,world+0x4960,TestClock,&env,activity);
  };
  drawNamed();
  assert(draws==20&&nameDraws==1&&nameAllocations==1&&nameFrees==1&&dirtyMarks==1&&!pending);
  assert(completedNameVertices[0].y>0&&completedNameVertices[2].y==0&&
         completedNameVertices[0].z==.5f&&s.transforms==before.transforms&&
         s.streams[0].vb==before.streams[0].vb&&!s.textures[0]);
  // Reuse consumes the pending present. Even a subsequent multi-label
  // request cannot rewrite that same slot until another confirmed present.
  {
    auto& backend=*d3d::g_backend;
    auto& textures=OriginalModNameTextures();
    const auto original=queued.textures[0];
    const auto data=kernel::R32(original+4);
    auto changed=label;
    changed.bgra[64+2*4+3]=128;
    uint32_t header=0;
    backend.Present({});
    textures.ObserveSubmittedPresent(backend);
    assert(!allowEmptyFence&&textures.Acquire(backend,0,label,header,true));
    assert(header==original&&dirtyMarks==1);
    header=0;
    assert(!textures.Acquire(backend,0,changed,header));
    assert(!header&&dirtyMarks==1&&kernel::G<uint8_t>(data+64+2*4+3)==255);
    allowEmptyFence=true;
    auto& waits=static_cast<DeferredBackend&>(backend).emptyWaits;
    assert(waits==0);
    for(const auto* texture:{&changed,&label}){
      backend.Present({});
      textures.ObserveSubmittedPresent(backend);
      const auto beforeWaits=waits;
      const auto beforeMarks=dirtyMarks;
      const auto& prior=texture==&changed?label:changed;
      header=0;
      nameFenceFailure=true;
      assert(!textures.Acquire(backend,0,*texture,header,true));
      nameFenceFailure=false;
      assert(!header&&waits==beforeWaits&&dirtyMarks==beforeMarks);
      assert(!std::memcmp(kernel::HostPtr(data),prior.bgra.data(),prior.bgra.size()));
      assert(textures.Acquire(backend,0,*texture,header,true)&&header==original);
      assert(waits==beforeWaits+1&&dirtyMarks==beforeMarks+1);
      assert(!std::memcmp(kernel::HostPtr(data),texture->bgra.data(),texture->bgra.size()));
    }
    allowEmptyFence=false;
    assert(dirtyMarks==3&&!pending);
  }
  // Empty mask never suppresses the already completed body.
  d3d::g_backend->Present({});
  OriginalModNameTextures().ObserveSubmittedPresent(*d3d::g_backend);
  maskLength=0;drawNamed();maskLength=36;
  assert(draws==21&&nameDraws==1&&nameAllocations==1);
  // A rename or a changed camera after vertex allocation rejects only label.
  afterNameAllocation=[] {values[23]='B';values[22]=1;values[24]=0;};
  drawNamed();afterNameAllocation=nullptr;
  assert(draws==22&&nameDraws==1&&nameAllocations==2&&nameFrees==2);
  values[22]=2;values[23]=0xd8;values[24]=0xb9;
  afterNameAllocation=[] {d3d::State().viewport.w=320;};
  drawNamed();afterNameAllocation=nullptr;s.viewport.w=640;
  assert(draws==23&&nameDraws==1&&nameAllocations==3&&nameFrees==3);
  // Failed body submission cannot authorize even polling a name.
  auto priorRequests=requests;
  afterAllocation=[] {++values[4];};
  drawNamed();afterAllocation=nullptr;--values[4];
  assert(draws==23&&nameDraws==1&&requests==priorRequests);
  // Three named in-frustum peers. Retirement of the first during upload
  // must not hide the two other names. Use the same exact staged bridge,
  // with normal captured-frame name requests and later live values.
  const auto singleValues=values;
  values={3,3,2,0,3,-1,0,-123,15,2,9,3,-1,1,2,-3,
          1,-30,-185,50,0,4,3,0,-185,50,0,4,4,30,-185,50,0,4};
  length=133;
  values[34]=1;values[35]='A';
  values[67]=2;values[68]=0xd8;values[69]=0xb9;
  values[100]=1;values[101]='C';
  assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,nameScene,named));
  const auto beforePartialBodies=draws,beforePartialNames=nameDraws;
  const auto beforePartialRequests=requests;
  requestedPeers=0;
  afterAllocation=[] {if(values[21]){++values[10];values[21]=0;}};
  drawNamed();afterAllocation=nullptr;
  assert(draws==beforePartialBodies+2&&nameDraws==beforePartialNames+2&&
         requests==beforePartialRequests+2&&requestedPeers==((1u<<2)|(1u<<3))&&!pending);
  // A terminal batch failure AFTER one completed body still blocks every
  // optional label. Revocation during the second allocation changes ticket.
  ++values[10];values[21]=4;
  assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,nameScene,named));
  const auto beforeFailedBodies=draws,beforeFailedNames=nameDraws;
  const auto beforeFailedRequests=requests;
  static unsigned partialAttempt=0;
  afterAllocation=[] {if(++partialAttempt==2)++values[4];};
  drawNamed();afterAllocation=nullptr;
  assert(draws==beforeFailedBodies+1&&nameDraws==beforeFailedNames&&
         requests==beforeFailedRequests&&!pending);
  std::cout<<"MOD_NAME_PEER_LOCAL_SKIP_CONTINUITY_PASS only completed peers labeled after safe skip; terminal partial batch suppresses all labels; synthetic only\n";
  // Exercise the actual body batch and actual kernel lease ledger with a
  // completed numeric fence but a still-busy vertex header. The fixture
  // does not reproduce an SDK wrap on hardware or modify original state.
  {
    OriginalWorldCameraFrame current;
    ObserveOriginalWorldCameraAfterBegin(rw,1);
    assert(ReadCurrentOriginalWorldCameraFrame(current));
    ModPlaceholderUploadKernel isolated(*d3d::g_backend);
    const auto beforeBusyDraws=draws,beforeBusyAlloc=allocations,beforeBusyFree=frees;
    uint32_t completed=0;
    bool finished=true;
    vertexBusy=true;
    assert(SubmitModHumanPresentation(*d3d::g_backend,isolated,s,current,named,
        [](uint32_t){return true;},&completed,&finished)==0);
    assert(!pending&&completed==0&&!finished&&draws==beforeBusyDraws+1&&
           allocations==beforeBusyAlloc+1&&frees==beforeBusyFree);
    allowEmptyFence=true;
    assert(!isolated.Drain(*d3d::g_backend)&&frees==beforeBusyFree);
    vertexBusy=false;
    assert(isolated.Drain(*d3d::g_backend)&&frees==beforeBusyFree+1);
    assert(isolated.Drain(*d3d::g_backend)&&frees==beforeBusyFree+1);
    allowEmptyFence=false;
    std::cout<<"MOD_BODY_RESOURCE_BUSY_FENCE_PASS completed numeric fence with busy vertex quarantines and stops batch; explicit idle drain releases once; synthetic only\n";
  }
  {
    OriginalWorldCameraFrame current;
    ObserveOriginalWorldCameraAfterBegin(rw,1);
    assert(ReadCurrentOriginalWorldCameraFrame(current));
    auto& backend=*d3d::g_backend;
    ModVertexUploadKernel<sizeof(completedVertices),1> pool(backend);
    auto pair=named;
    pair.count=1;pair.participants=3;pair.self=1;pair.bodies[0].peer=2;
    pair.bodies[0].flags=4;
    uint32_t completed=1;
    bool finished=true,deferred=false;
    auto submit=[&]{return SubmitModHumanPresentation(backend,pool,s,current,pair,
        [](uint32_t){return true;},&completed,&finished,{},&deferred);};
    const auto prior=frees;
    assert(submit()==0 && pending && deferred && !completed && !finished);
    pool.CollectIdle(backend);
    assert(submit()==0 && !deferred && !finished && frees==prior);
    backend.WaitFence(backend.Fence());
    vertexBusy=true;
    pool.CollectIdle(backend);
    assert(frees==prior);
    vertexBusy=false;
    DeferredBackend other;
    pool.CollectIdle(other);
    std::thread foreign([&]{pool.CollectIdle(backend);});
    foreign.join();
    assert(frees==prior);
    pool.CollectIdle(backend);pool.CollectIdle(backend);
    assert(frees==prior+1);
    pair.self=2;pair.bodies[0].peer=1;
    assert(submit()==1 && !pending && !deferred && completed==1 && finished);
    ModPlaceholderLease held{};
    assert(pool.Allocate(held) && !pool.RetainUntilIdle(held,0));
    assert(pool.RetainUntilIdle(held,1) && !pool.RetainUntilIdle(held,2));
    pool.Free(held);
    assert(!pool.Upload(held,completedVertices.data(),sizeof(completedVertices)));
    assert(frees==prior+2);
    pool.CollectIdle(backend);
    assert(frees==prior+3);
  }
  // The allocator deliberately recycles both addresses. An old handle
  // must not upload into, quarantine or free the replacement allocation.
  {
    ModPlaceholderUploadKernel first(*d3d::g_backend), second(*d3d::g_backend);
    for(auto* replacement:{&first,&second}){
      ModPlaceholderLease old{},current{};
      assert(first.Allocate(old));
      first.Free(old);
      assert(replacement->Allocate(current));
      assert(old.header==current.header&&old.data==current.data);
      const auto priorFrees=frees;
      assert(!replacement->Upload(old,completedVertices.data(),sizeof(completedVertices)));
      replacement->Free(old);
      replacement->Quarantine(old);
      assert(frees==priorFrees);
      assert(replacement->Upload(current,completedVertices.data(),sizeof(completedVertices)));
      replacement->Free(current);
      assert(frees==priorFrees+1);
    }
  }
  // Exercise the real bridge at advancing render times. Keep the original
  // source clock and roster fixture, use a separate signed ticket, and
  // inspect the actual fenced geometry without changing native RAM.
  {
    values=singleValues;length=22;values[0]=2;
    ++values[4];values[10]=10;values[17]=9000;values[18]=14000;
    values[19]=11000;values[20]=0;values[21]=4;
    const auto beforeMotion=draws;
    auto renderAt=[&](uint64_t now,float expectedX){
      visualClock=now;
      ModHumanOriginalScene liveScene;
      ModHumanPresentation live;
      assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,TestClock,liveScene,live));
      ObserveOriginalWorldCameraAfterBegin(rw,1);
      DrawOriginalModHumans(liveScene,live,world+0x4960,TestClock,&env,activity);
      checkBox(completedVertices,expectedX,140.f,110.f,0xffffc040u);
    };
    renderAt(110,90.f);
    ++values[10];values[17]=9100;
    renderAt(210,90.f);
    renderAt(260,90.5f);
    renderAt(310,91.f);
    renderAt(320,91.f);
    assert(draws==beforeMotion+5&&!pending);
    std::cout<<"MOD_HUMAN_VISUAL_MOTION_RENDER_BRIDGE_PASS actual fenced marker vertices advance within endpoints; synthetic only\n";
    // A new sample enters at 330, but the lock boundary advances the
    // simulated clock to 380: 170ms since the last observed tick.
    // The normal 150ms gap limit must snap, not start a delayed blend.
    ++values[10];values[17]=9200;
    d3d::beforeLock=[] {visualClock=380;};
    renderAt(330,92.f);
    assert(clipDiagnostics>0&&sampleDiagnostics>0&&diagnosticRefs==clipDiagnostics+renderDiagnostics+sampleDiagnostics);
    d3d::beforeLock=nullptr;
    assert(draws==beforeMotion+6&&!pending);
    // An initially valid copied scene can expire before acquiring the
    // render lock. Refuse it before reading the JNI scope or allocating.
    ModHumanOriginalScene expiring;
    ModHumanPresentation expired;
    visualClock=400;
    assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,TestClock,expiring,expired));
    ObserveOriginalWorldCameraAfterBegin(rw,1);
    const auto beforeExpiredAlloc=allocations,beforeExpiredRegions=regions;
    const auto beforeExpiredDeletes=localDeletes;
    d3d::beforeLock=[] {visualClock=451;};
    DrawOriginalModHumans(expiring,expired,world+0x4960,TestClock,&env,activity);
    d3d::beforeLock=nullptr;
    assert(draws==beforeMotion+6&&allocations==beforeExpiredAlloc&&
           regions==beforeExpiredRegions&&localDeletes==beforeExpiredDeletes&&!pending);
    visualClock=101;
    std::cout<<"MOD_HUMAN_RENDER_LOCK_CLOCK_PASS elapsed lock interval prevents delayed blend and expired scene performs no upload or JNI scope read; synthetic only\n";
  }
  // Actual body and name scope checks with a newer, still recent pose
  // arriving while the old geometry is being uploaded. No global batch
  // failure for a single peer's position discontinuity.
  {
    static int moveDuringAllocation=0;
    for(int distance:{200,201}){
      values={3,3,2,0,4,-1,0,-125,15,2,9,3,-1,1,2,-3,
              1,-30,-185,50,0,4,3,0,-185,50,0,4,4,30,-185,50,0,4};
      length=133;
      // Independent ticket per case, to start at the exact endpoint.
      values[4]=distance+10;
      values[34]=1;values[35]='A';
      values[67]=2;values[68]=0xd8;values[69]=0xb9;
      values[100]=1;values[101]='C';
      assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,nameScene,named));
      const auto bodyBefore=draws,allocBefore=allocations,freeBefore=frees;
      const auto labelBefore=nameDraws,requestBefore=requests;
      requestedPeers=0;moveDuringAllocation=distance;
      afterAllocation=[]{
        if(values[17]==-30){++values[10];values[17]+=moveDuringAllocation;}
      };
      drawNamed();afterAllocation=nullptr;
      const unsigned count=distance==200?3u:2u;
      const unsigned mask=distance==200?13u:12u;
      assert(draws==bodyBefore+count&&allocations==allocBefore+3&&
             frees==freeBefore+3&&nameDraws==labelBefore+count&&
             requests==requestBefore+count&&requestedPeers==mask&&!pending);
    }
    // A completed body cannot be undone, but an unqueued label at its old
    // position must still be refused and its independent lease freed.
    values=singleValues;length=55;++values[4];
    assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,nameScene,named));
    const auto bodyBefore=draws,labelBefore=nameDraws;
    const auto allocBefore=nameAllocations,freeBefore=nameFrees;
    afterNameAllocation=[] {++values[10];values[17]+=201;};
    drawNamed();afterNameAllocation=nullptr;
    assert(draws==bodyBefore+1&&nameDraws==labelBefore&&
           nameAllocations==allocBefore+1&&nameFrees==freeBefore+1&&!pending);
    // Fresh camera/frame and current geometry recover independently.
    ++values[10];values[17]=0;
    assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,nameScene,named));
    drawNamed();
    assert(draws==bodyBefore+2&&nameDraws==labelBefore+1&&!pending);
    std::cout<<"MOD_HUMAN_LIVE_POSITION_SCOPE_PASS 200/201cm during body upload, independent peers and labels, obsolete label rejected during its own upload, recovery; synthetic only\n";
  }
  // Heading can change during the body allocation with no translation.
  // Check the actual staged bridge and both unaffected named peers.
  {
    static int turnDuringAllocation=0;
    for(int turn:{9000,9001,-9001}){
      values={3,3,2,0,4,-1,0,-125,15,2,9,3,-1,1,2,-3,
              1,-30,-185,50,0,4,3,0,-185,50,0,4,4,30,-185,50,0,4};
      length=133;values[4]=turn+10000;
      values[34]=1;values[35]='A';
      values[67]=2;values[68]=0xd8;values[69]=0xb9;
      values[100]=1;values[101]='C';
      assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,nameScene,named));
      const auto bodyBefore=draws,allocBefore=allocations,freeBefore=frees;
      const auto labelBefore=nameDraws,requestBefore=requests;
      requestedPeers=0;turnDuringAllocation=turn;
      afterAllocation=[]{
        if(values[20]==0){++values[10];values[20]=turnDuringAllocation;}
      };
      drawNamed();afterAllocation=nullptr;
      const unsigned count=turn==9000?3u:2u;
      const unsigned mask=turn==9000?13u:12u;
      assert(draws==bodyBefore+count&&allocations==allocBefore+3&&
             frees==freeBefore+3&&nameDraws==labelBefore+count&&
             requests==requestBefore+count&&requestedPeers==mask&&!pending);
      // New camera/frame with the current heading recovers all three.
      assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,nameScene,named));
      requestedPeers=0;drawNamed();
      assert(draws==bodyBefore+count+3&&nameDraws==labelBefore+count+3&&
             requests==requestBefore+count+3&&requestedPeers==13u&&!pending);
    }
    std::cout<<"MOD_HUMAN_LIVE_HEADING_SCOPE_PASS late sharp turn skips only one body and its label, next frame recovers; synthetic only\n";
  }
  // A matching local scene refresh cannot renew the already captured
  // render batch. Exercise the actual lock, body lease, name-mask JNI
  // reply and name vertex lease. No physical engine or GPU is running.
  {
    values=singleValues;length=55;++values[4];
    const auto refresh=[]{
      visualClock=451;
      OriginalModHumanScenes().Observe(3,0x10000,2,0,true,451);
    };
    const auto capture=[&]{
      visualClock=101;
      source.Observe(3,world,2,0,true,100);
      assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,
                                             TestClock,nameScene,named));
      assert(nameScene.atMs==100);
    };
    capture();
    const auto bodyBefore=draws,labelBefore=nameDraws;
    const auto allocBefore=allocations,freeBefore=frees;
    const auto labelAllocBefore=nameAllocations,labelFreeBefore=nameFrees;
    const auto requestBefore=requests;
    d3d::beforeLock=refresh;
    drawNamed();d3d::beforeLock=nullptr;
    assert(draws==bodyBefore&&nameDraws==labelBefore&&allocations==allocBefore&&
           requests==requestBefore&&!pending);
    assert(OriginalModHumanSceneCurrent(nameScene,451)&&
           !ModHumanCapturedSceneCurrent(nameScene,451));
    capture();
    afterAllocation=refresh;
    drawNamed();afterAllocation=nullptr;
    assert(draws==bodyBefore&&nameDraws==labelBefore&&allocations==allocBefore+1&&
           frees==freeBefore+1&&requests==requestBefore&&!pending);
    capture();
    afterReply=refresh;
    drawNamed();afterReply=nullptr;
    assert(draws==bodyBefore+1&&nameDraws==labelBefore&&requests==requestBefore+1&&
           nameAllocations==labelAllocBefore&&!pending);
    capture();
    afterNameAllocation=refresh;
    drawNamed();afterNameAllocation=nullptr;
    assert(draws==bodyBefore+2&&nameDraws==labelBefore&&requests==requestBefore+2&&
           nameAllocations==labelAllocBefore+1&&nameFrees==labelFreeBefore+1&&!pending);
    // A new capture at the actual refreshed time has its own budget.
    assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,
                                           TestClock,nameScene,named));
    assert(nameScene.atMs==451);
    drawNamed();
    assert(draws==bodyBefore+3&&nameDraws==labelBefore+1&&!pending);
    capture();visualClock=450;
    drawNamed(); // inclusive 350ms captured age
    assert(draws==bodyBefore+4&&nameDraws==labelBefore+2&&!pending);
    capture(); // restore fixture for the remaining independent test
    std::cout<<"MOD_HUMAN_CAPTURED_RENDER_SCENE_AGE_PASS refreshed local witness cannot renew old body/name batch at lock, allocation or JNI; fresh capture and inclusive boundary recover; synthetic only\n";
  }
  {
    const auto bodies=draws,labels=nameDraws,reports=renderDiagnostics;
    values={-1,singleValues[1],2,0,1,1,100,200,300,0};length=10;
    ModHumanPresentation local;
    auto readLocal=[&]{return ReadOriginalModHumanPresentation(&env,activity,
        world+0x4960,FixedClock101,nameScene,local);};
    values[0]=2;assert(!readLocal());
    values[0]=-1;values[6]=20000001;assert(!readLocal());
    values[6]=100;assert(readLocal());
    assert(!local.epoch&&!local.participants&&local.bodies[0].peer!=local.self);
    ObserveOriginalWorldCameraAfterBegin(rw,1);
    DrawOriginalModHumans(nameScene,local,world+0x4960,FixedClock101,&env,activity);
    assert(draws==bodies+1&&nameDraws==labels&&renderDiagnostics==reports&&!pending);
    ObserveOriginalWorldCameraAfterBegin(rw,1);
    afterAllocation=[] { ++values[4]; };
    DrawOriginalModHumans(nameScene,local,world+0x4960,FixedClock101,&env,activity);
    afterAllocation=nullptr;
    assert(draws==bodies+1&&!pending);
    std::cout<<"LOCAL_PREVIEW_DRAW_PASS isolated, replacement revoked; synthetic only\n";
  }
  // Restore the single-peer fixture for the uncertain name-fence test.
  values=singleValues;length=55;
  assert(ReadOriginalModHumanPresentation(&env,activity,world+0x4960,FixedClock101,nameScene,named));
  // Failed name fence permanently isolates optional queue; uncertain
  // vertices are not freed. The fake backend is not recovered/reused.
  const auto beforeFenceBodies=draws,beforeFenceNames=nameDraws;
  const auto beforeFenceAlloc=nameAllocations,beforeFenceFree=nameFrees;
  nameFenceFailure=true;drawNamed();
  assert(draws==beforeFenceBodies+1&&nameDraws==beforeFenceNames+1&&
         nameAllocations==beforeFenceAlloc+1&&nameFrees==beforeFenceFree&&pending);
  std::cout<<"MOD_NAME_ORIGINAL_BRIDGE_SUBMIT_PASS completed body first, detached label, stale/camera/empty rejection, quarantined name fence; synthetic only\n";


}
