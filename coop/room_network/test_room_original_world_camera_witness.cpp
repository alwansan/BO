// SDK-linked production observer with synthetic memory. No original engine run.
#include "room_original_world_camera_witness.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>
static std::vector<uint8_t> memory(0x300000);
static uint32_t blockedPage = 0;
namespace kernel {
uint8_t *g_base = memory.data();
}
namespace mem {
bool IsCommitted(uint32_t p) {
  return p != blockedPage && p >= 0x10000 &&
         uint64_t(p) + 4096 <= memory.size();
}
} // namespace mem
namespace d3d {
gpu::State state;
std::recursive_mutex mutex;
gpu::State &State() { return state; }
std::recursive_mutex &Lock() { return mutex; }
} // namespace d3d
int main() {
  using namespace blackcoop;
  constexpr uint32_t world = 0x10000, renderer = 0x30000, rw = 0x80000;
  kernel::W32(0x2D45D4, world);
  kernel::W32(0x2D67F4, renderer);
  kernel::W32(world + 0x5AE0, 0x1C);
  kernel::W32(world + 0x5AE4, 0x1D);
  kernel::W32(renderer + 0xD4A8, rw);
  kernel::W32(renderer + 0xD590, renderer + 0xD450);
  auto &s = d3d::State();
  s.rt = {1, 2, 3, 4};
  s.zs = {5, 6, 7, 8};
  s.viewport = {0, 0, 640, 480, 0, 1};
  s.transforms[2] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  s.transforms[3] = s.transforms[2];
  // Independently readable alternative source identities in the fixture.
  constexpr uint32_t otherWorld = 0x20000, otherRenderer = 0x50000;
  kernel::W32(otherWorld + 0x5AE0, 0x1C);
  kernel::W32(otherWorld + 0x5AE4, 0x1D);
  kernel::W32(otherRenderer + 0xD4A8, rw);
  kernel::W32(otherRenderer + 0xD590, otherRenderer + 0xD450);
  const auto originalMemory = memory;
  ObserveOriginalWorldCameraAfterBegin(rw, 1);
  assert(OriginalWorldCameraAvailable().load());
  OriginalWorldCameraFrame frame;
  assert(ReadCurrentOriginalWorldCameraFrame(frame));
  // The load field and world pointer can stay unchanged during teardown.
  // Seeing unload must revoke this capture even after the scene reloads.
  kernel::W32(world + 0x5AE4, 0x1E);
  assert(!ReadCurrentOriginalWorldCameraFrame(frame));
  ObserveOriginalWorldCameraAfterBegin(rw, 1);
  assert(!OriginalWorldCameraAvailable().load());
  kernel::W32(world + 0x5AE4, 0x1D);
  assert(!ReadCurrentOriginalWorldCameraFrame(frame));
  ObserveOriginalWorldCameraAfterBegin(rw, 1);
  assert(ReadCurrentOriginalWorldCameraFrame(frame));
  // Rejected foreign camera waits behind a valid owner callback. It must
  // revoke AFTER taking the SDK lock, even when owner just republished true.
  std::unique_lock<std::recursive_mutex> lock(d3d::Lock());
  std::thread rejected([&] { ObserveOriginalWorldCameraAfterBegin(rw, 0); });
  const auto deadline =
      std::chrono::steady_clock::now() + std::chrono::seconds(3);
  while (OriginalWorldCameraAvailable().load()) {
    assert(std::chrono::steady_clock::now() < deadline);
    std::this_thread::yield();
  }
  ObserveOriginalWorldCameraAfterBegin(rw, 1);
  assert(OriginalWorldCameraAvailable().load());
  lock.unlock();
  rejected.join();
  assert(!OriginalWorldCameraAvailable().load());
  assert(!ReadCurrentOriginalWorldCameraFrame(frame));
  ObserveOriginalWorldCameraAfterBegin(rw, 1);
  assert(ReadCurrentOriginalWorldCameraFrame(frame));
  s.transforms[3][12] = 1;
  assert(!ReadCurrentOriginalWorldCameraFrame(frame));
  s.transforms[3][12] = 0;
  // A temporary numerical SDK-state mismatch with the same identity keeps
  // the previous semantics: restoration alone is not an identity change.
  assert(ReadCurrentOriginalWorldCameraFrame(frame));
  // A missing identity page is not a transient numerical SDK-state mismatch.
  // Its restoration alone must not resurrect the previously captured begin.
  auto unreadableIdentity = [&](uint32_t page) {
    const auto previousSerial = frame.serial;
    blockedPage = page;
    assert(!ReadCurrentOriginalWorldCameraFrame(frame));
    assert(!OriginalWorldCameraAvailable().load());
    blockedPage = 0;
    assert(!ReadCurrentOriginalWorldCameraFrame(frame));
    ObserveOriginalWorldCameraAfterBegin(rw, 1);
    assert(ReadCurrentOriginalWorldCameraFrame(frame));
    assert(frame.serial > previousSerial);
  };
  unreadableIdentity(0x2D4000); // world root slot
  unreadableIdentity(0x2D6000); // renderer root slot
  unreadableIdentity(world + 0x5000);
  unreadableIdentity(renderer + 0xD000);
  const auto previousSerial = frame.serial;
  kernel::W32(0x2D67F4, 0);
  assert(!ReadCurrentOriginalWorldCameraFrame(frame));
  assert(!OriginalWorldCameraAvailable().load());
  kernel::W32(0x2D67F4, renderer);
  assert(!ReadCurrentOriginalWorldCameraFrame(frame));
  ObserveOriginalWorldCameraAfterBegin(rw, 1);
  assert(ReadCurrentOriginalWorldCameraFrame(frame));
  assert(frame.serial > previousSerial);
  std::cout << "ORIGINAL_CAMERA_UNREADABLE_IDENTITY_RETIRE_PASS: fresh begin required after lost identity pages; SYNTHETIC SOURCE ONLY\n";
  // A different original world/renderer/RW camera observed on this thread
  // retires the captured begin even if the old root later reappears.
  auto changedIdentity = [&](uint32_t field, uint32_t oldValue, uint32_t newValue) {
    const auto previousSerial = frame.serial;
    kernel::W32(field, newValue);
    assert(!ReadCurrentOriginalWorldCameraFrame(frame));
    assert(!OriginalWorldCameraAvailable().load());
    kernel::W32(field, oldValue);
    assert(!ReadCurrentOriginalWorldCameraFrame(frame));
    ObserveOriginalWorldCameraAfterBegin(rw, 1);
    assert(ReadCurrentOriginalWorldCameraFrame(frame));
    assert(frame.serial > previousSerial);
  };
  changedIdentity(0x2D45D4, world, otherWorld);
  changedIdentity(0x2D67F4, renderer, otherRenderer);
  changedIdentity(renderer + 0xD4A8, rw, rw + 4);
  std::cout << "ORIGINAL_CAMERA_OBSERVED_IDENTITY_RETIRE_PASS: world, renderer, RW changes require fresh begin; SYNTHETIC SOURCE ONLY\n";
  ObserveOriginalWorldCameraAfterBegin(rw + 4, 1);
  assert(!ReadCurrentOriginalWorldCameraFrame(frame));
  assert(memory == originalMemory);
  std::cout << "ORIGINAL_CAMERA_NATIVE_WITNESS_PASS: real observer revocation "
               "ordering under SDK mutex, no guest writes\n";
}
