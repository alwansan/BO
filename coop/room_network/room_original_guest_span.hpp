// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include "kernel/memory.h"
#include <cstdint>
namespace blackcoop {
// Guest 32-bit arithmetic is checked, never wrap to a second memory map.
// The pinned native Xbox SDK's mem::IsCommitted checks each guest page.
inline bool OriginalGuestSpanCommitted(uint32_t start,uint32_t bytes)noexcept{
    if(start<0x10000u||!bytes)return false;
    const uint64_t limit=static_cast<uint64_t>(start)+bytes;
    if(limit>0x100000000ull)return false;
    const uint64_t first=static_cast<uint64_t>(start)&~uint64_t{0xFFF};
    const uint64_t last=(limit-1u)&~uint64_t{0xFFF};
    for(uint64_t page=first;page<=last;page+=0x1000u){
        if(!mem::IsCommitted(static_cast<uint32_t>(page)))return false;
    }
    return true;
}
} // namespace blackcoop
