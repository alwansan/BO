// Runs the actual patched pinned SDK allocator, not a mocked allocation map.
#include "kernel/memory.h"
#include "core/log.h"
#include "room_original_weapon_backing_kernel.hpp"
#include <cassert>
#include <iostream>
namespace logx { void Write(Level,const char*,...) {} }
int main(){
 assert(mem::Init());
 // AllocSystem tracks the rounded allocation, not the logical row count.
 for(uint32_t count=1;count<=32;++count)for(auto requested:{count,count*4u}){
  const auto block=mem::AllocSystem(requested);
  const auto bytes=(requested+15u)&~15u;
  assert(block&&mem::AllocationSize(block)==bytes);
  assert(mem::CoopSystemAllocationGeneration(block,bytes));
  if(requested!=bytes)assert(!mem::CoopSystemAllocationGeneration(block,requested));
  mem::FreeSystem(block);
  assert(!mem::CoopSystemAllocationGeneration(block,bytes));
 }
 const uint32_t bytes=0x900;
 auto a=mem::AllocSystem(bytes);
 assert(a);
 auto g=mem::CoopSystemAllocationGeneration(a,bytes);
 assert(g);
 assert(!mem::CoopSystemAllocationGeneration(a+16,bytes-16));
 assert(!mem::CoopSystemAllocationGeneration(a,bytes-16));
 auto b=mem::AllocSystem(bytes);
 auto h=mem::CoopSystemAllocationGeneration(b,bytes);
 assert(b&&b!=a&&h&&h!=g);
 mem::FreeSystem(a);
 assert(!mem::CoopSystemAllocationGeneration(a,bytes));
 auto reused=mem::AllocSystem(bytes);
 assert(reused==a);
 auto k=mem::CoopSystemAllocationGeneration(reused,bytes);
 assert(k&&k!=g&&k!=h);
 assert(mem::CoopSystemAllocationGeneration(b,bytes)==h);
 mem::FreeSystem(reused);
 mem::FreeSystem(b);
 auto page=mem::AllocSystem(0x1000,0x1000);
 assert(page&&mem::CoopSystemAllocationGeneration(page,0x1000));
 mem::Decommit(page,0x1000);
 assert(!mem::CoopSystemAllocationGeneration(page,0x1000));
 assert(mem::Commit(page,0x1000));
 assert(!mem::CoopSystemAllocationGeneration(page,0x1000));
 mem::FreeSystem(page);
 // The original selector can point inside core+0x30. Neither that actor
 // nor its pad/script controller is an independent SDK allocation.
 constexpr uint32_t coreBytes=0x5CC0u;
 auto core=mem::AllocSystem(coreBytes);
 assert(core);
 const auto coreGeneration=mem::CoopSystemAllocationGeneration(core,coreBytes);
 assert(coreGeneration);
 const auto actor=core+0x30u;
 assert(!mem::CoopSystemAllocationGeneration(actor,bytes));
 assert(!mem::CoopSystemAllocationGeneration(actor+0x800u,0xE0u));
 assert(!mem::CoopContiguousAllocationGeneration(actor+0x800u,0xE0u));
 for(auto offset:{0x4F0u,0x800u}){
  assert(!mem::CoopSystemAllocationGeneration(actor+offset,0xB0u));
  assert(!mem::CoopContiguousAllocationGeneration(actor+offset,0xB0u));
 }
 auto external=mem::AllocSystem(0xB0u);
 assert(external);
 const auto externalGeneration=mem::CoopSystemAllocationGeneration(external,0xB0u);
 assert(externalGeneration&&externalGeneration!=coreGeneration);
 mem::FreeSystem(external);
 assert(!mem::CoopSystemAllocationGeneration(external,0xB0u));
 assert(mem::CoopSystemAllocationGeneration(core,coreBytes)==coreGeneration);
 mem::FreeSystem(core);
 // Actual contiguous physical memory allocator: exact canonical base,
 // no interior/write-combine alias and a new generation after address reuse.
 constexpr uint32_t bankBytes=0x2DF000u;
 auto physical=mem::AllocContiguous(bankBytes,0,0xffffffffu,0x1000u);
 assert(physical);
 auto pg=mem::CoopContiguousAllocationGeneration(physical,bankBytes);
 assert(pg&&!mem::CoopSystemAllocationGeneration(physical,bankBytes));
 assert(!mem::CoopContiguousAllocationGeneration(physical+0x1000u,bankBytes-0x1000u));
 assert(!mem::CoopContiguousAllocationGeneration(
   mem::kWriteCombineBase+(physical-mem::kContiguousBase),bankBytes));
 mem::FreeContiguous(physical);
 assert(!mem::CoopContiguousAllocationGeneration(physical,bankBytes));
 auto again=mem::AllocContiguous(bankBytes,0,0xffffffffu,0x1000u);
 assert(again==physical);
 assert(mem::CoopContiguousAllocationGeneration(again,bankBytes)!=pg);
 assert(mem::CoopContiguousAllocationGeneration(again,bankBytes));
 mem::FreeContiguous(again);
 // Three REAL independently allocated physical backing blocks. No original
 // game heap descriptors or sound constructors are invoked by this test.
 blackcoop::OriginalWeaponBackingKernelAllocator allocator;
 blackcoop::OriginalWeaponBackingKernelOwner p2(allocator),p3(allocator),p4(allocator);
 blackcoop::OriginalWeaponBankLayout l2{},l3{},l4{};
 assert(p2.Allocate(l2)&&p3.Allocate(l3)&&p4.Allocate(l4));
 constexpr auto total=blackcoop::OriginalWeaponBankLayout::Total;
 assert(total==bankBytes);
 assert(p2.Generation(l2.weapon[0],total)&&p3.Generation(l3.weapon[0],total)&&p4.Generation(l4.weapon[0],total));
 assert(!p2.Generation(l3.weapon[0],total));
 assert(p2.MarkEngineTouched()&&!p2.Release(false));
 assert(p3.Release(false)&&p4.Release(false)&&p2.Release(true));
 std::cout<<"PINNED_SDK_REAL_SYSTEM_ALLOCATOR_LIFETIME_PASS_NO_GAME_HEAP_PROOF\n";
}
