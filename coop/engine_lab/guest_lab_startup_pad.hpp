// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
namespace blackcoop {
// Disposable lab input only. Rendering can progress independently of guest pad
// polling. Use actual port0 reports, finite ordinary A/Start pulses, and stop
// immediately on source-observed gameplay. This never asserts scene readiness.
class GuestLabStartupPad final {
    unsigned reports_=0;
    bool stopped_=false;
public:
    struct Pulse { bool a=false,start=false; };
    Pulse Next(bool running,bool eligible=true)noexcept{
        if(running)stopped_=true;
        if(stopped_||!eligible||reports_>=672u)return {};
        const unsigned report=reports_++;
        if(report<96u)return {};
        const unsigned elapsed=report-96u,attempt=elapsed/48u;
        if(elapsed%48u>=5u)return {};
        return attempt%4u==3u?Pulse{false,true}:Pulse{true,false};
    }
};
}
