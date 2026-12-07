// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// SOURCE: pinned original Xbox Android SDK TGP482/XboxXBERecomp@99078b1,
// runtime/core/input.h::Pad, input.cpp::Poll(0) SDL gamepad report.
// Native on the ORIGINAL BLACK player game thread; no original guest writes.
#pragma once
#include <cstdint>
namespace blackcoop {
struct OriginalGuestPadCommand {
    int32_t moveX=0,moveY=0;
    bool fire=false,jump=false;
};
inline int32_t QuantizeOriginalPadAxis(int32_t raw)noexcept{
    if(raw< -32768||raw>32767)return 0;
    // Avoid phantom movement from ordinary stick drift.
    if(raw>=-4096&&raw<=4096)return 0;
    // Signed SDK endpoints differ by one count. Both physical endpoints
    // must reach the exact full-scale wire value.
    if(raw==32767)return 1000;
    return raw*1000/32768;
}
// Inverse for the host's read-only native pad plan. Choose a representative
// of the original quantization bin, not one from the previous bin. In
// particular +/-125 must not decode back INSIDE the +/-4096 dead zone.
// Retain the old small-value mapping for 1..124, which our original pad
// encoder never produces. No protocol range or source dead-zone change.
inline int16_t ExpandOriginalPadAxis(int32_t normalized)noexcept{
    if(normalized< -1000||normalized>1000)return 0;
    if(normalized==1000)return 32767;
    if(normalized==-1000)return -32768;
    const int32_t magnitude=normalized<0?-normalized:normalized;
    int32_t raw=magnitude<125?magnitude*32767/1000:
        (magnitude*32768+999)/1000;
    if(magnitude>=125&&raw<=4096)raw=4097;
    return static_cast<int16_t>(normalized<0?-raw:raw);
}
inline OriginalGuestPadCommand QuantizeOriginalGuestPad(
    bool connected,int32_t lx,int32_t ly,
    uint8_t a,uint8_t rightTrigger)noexcept{
    if(!connected)return {};
    return {QuantizeOriginalPadAxis(lx),
            QuantizeOriginalPadAxis(ly),
            rightTrigger>=128,a>=128};
}
} // namespace blackcoop
