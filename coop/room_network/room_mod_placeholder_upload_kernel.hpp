// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "kernel/kernel.h"
#include "kernel/memory.h"
#include "room_mod_placeholder_submit.hpp"
#include <atomic>
#include <cstring>
#include <thread>
namespace blackcoop {
// Body and label ledgers can both receive recycled SDK addresses. This
// process-local serial identifies a lease, not GPU completion or game RAM.
inline uint64_t NextModVertexGeneration() noexcept {
  static std::atomic<uint64_t> last{0};
  auto value=last.load(std::memory_order_relaxed);
  while(value!=UINT64_MAX) {
    if(last.compare_exchange_weak(value,value+1,std::memory_order_relaxed))
      return value+1;
  }
  return 0;
}
// Actual pinned SDK allocation bridge. Must outlive its pending leases and
// remain on its original thread. Destruction never frees uncertain queued
// memory. Explicit Drain after a backend recovery is required for quarantine.
template<uint32_t Bytes,size_t Slots>
class ModVertexUploadKernel {
  static_assert(Bytes>0&&Slots>0);
  struct Entry {
    ModPlaceholderLease lease{};
    bool quarantined = false;
    uint32_t pendingFence = 0;
  };
  gpu::Backend *const backend_;
  std::array<Entry, Slots> entries_{};
  const std::thread::id owner_ = std::this_thread::get_id();
  bool owner() const noexcept { return owner_ == std::this_thread::get_id(); }
  Entry *find(const ModPlaceholderLease &l) noexcept {
    for (auto &e : entries_)
      if (e.lease.header && e.lease.header == l.header &&
          e.lease.data == l.data && e.lease.generation == l.generation)
        return &e;
    return nullptr;
  }

public:
  explicit ModVertexUploadKernel(gpu::Backend &backend)
      : backend_(&backend) {}
  bool BackendIs(const gpu::Backend &backend) const noexcept {
    return owner() && backend_ == &backend;
  }
  ModVertexUploadKernel(const ModVertexUploadKernel &) = delete;
  ModVertexUploadKernel &
  operator=(const ModVertexUploadKernel &) = delete;
  bool Allocate(ModPlaceholderLease &out) {
    if (!owner())
      return false;
    for (auto &e : entries_)
      if (!e.lease.header) {
        const auto generation=NextModVertexGeneration();
        if (!generation)
          return false;
        const auto data = mem::AllocContiguous(Bytes, 0, 0xFFFFFFFFu, 0x1000);
        if (!data)
          return false;
        const auto header = mem::AllocSystem(20);
        if (!header) {
          mem::FreeContiguous(data);
          return false;
        }
        e = {{header, data, generation}, false};
        out = e.lease;
        return true;
      }
    return false;
  }
  bool Upload(const ModPlaceholderLease &l, const void *bytes,
              uint32_t size) noexcept {
    auto *e = owner() ? find(l) : nullptr;
    if (!e || e->quarantined || e->pendingFence || !bytes || size != Bytes)
      return false;
    // Same resource header ABI as pinned Android d3d8.cpp UpVertices.
    std::memcpy(kernel::HostPtr(l.data), bytes, size);
    std::memset(kernel::HostPtr(l.header),0,20);
    kernel::W32(l.header, 1);
    kernel::W32(l.header + 4, mem::PhysicalFromVirtual(l.data));
    return true;
  }
  void Free(const ModPlaceholderLease &l) noexcept {
    auto *e = owner() ? find(l) : nullptr;
    if (!e || e->quarantined || e->pendingFence)
      return;
    mem::FreeSystem(l.header);
    mem::FreeContiguous(l.data);
    *e = {};
  }
  // The original Present submits the batch. Keep both allocations pinned
  // across frames; exhaustion rejects new allocations without recycling.
  bool RetainUntilIdle(const ModPlaceholderLease &l,uint32_t fence) noexcept {
    auto *e=owner()?find(l):nullptr;
    if(!e || !fence || e->quarantined || e->pendingFence)return false;
    e->pendingFence=fence;
    return true;
  }
  void CollectIdle(gpu::Backend &backend) {
    if(!BackendIs(backend))return;
    for(auto &e:entries_){
      if(!e.pendingFence || e.quarantined)continue;
      // Busy tracks the full last-use ID even when Fence truncates it.
      if(backend.FencePending(e.pendingFence) || backend.Busy(e.lease.header))continue;
      e.pendingFence=0;
      Free(e.lease);
    }
  }
  void Quarantine(const ModPlaceholderLease &l) noexcept {
    auto *e = owner() ? find(l) : nullptr;
    if (e && !e->pendingFence)
      e->quarantined = true;
  }
  bool Drain(gpu::Backend &backend) {
    if (!BackendIs(backend))
      return false;
    bool any = false;
    for (const auto &e : entries_)
      any |= e.quarantined;
    if (!any)
      return true;
    const uint32_t fence = backend.Fence();
    if (!fence)
      return false;
    backend.WaitFence(fence);
    if (backend.FencePending(fence))
      return false;
    // Recovery must prove every quarantined resource idle before
    // releasing any of them, even if the numeric fence is complete.
    for (const auto &e : entries_)
      if (e.quarantined && backend.Busy(e.lease.header))
        return false;
    for (auto &e : entries_)
      if (e.quarantined) {
        e.quarantined = false;
        Free(e.lease);
      }
    return true;
  }
};
using ModPlaceholderUploadKernel=ModVertexUploadKernel<sizeof(ModBodyDraw::vertices),8>;
} // namespace blackcoop
