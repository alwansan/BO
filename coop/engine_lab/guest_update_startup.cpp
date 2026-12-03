// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Disposable authored lab unit, never copied into production Android staging.
#include "cpu/x86_ops.h"
#include "kernel/kernel.h"
#include "coop/room_original_first_stage_auto_menu_witness.hpp"
#include "guest_update_startup_clock.hpp"
#include <cstdio>
#include <cstdlib>
struct PrivateStartupState {bool eligible=false,running=false;};
static bool PrivateUpdateStartupEnabled(){
    return std::getenv("BO_HEADLESS_SOURCE_UPDATE_STARTUP")!=nullptr;
}
static PrivateStartupState PrivateReadStartupState(){
    using namespace kernel;
    using namespace layout;
    PrivateStartupState state{};
    if(mem::IsCommitted(kWorld)){
        const uint32_t world=R32(kWorld);
        if(world&&world<=0xFFFFA517u&&mem::IsCommitted(world+0x5AE0u)&&
           mem::IsCommitted(world+0x5AE7u))
            state.running=R32(world+0x5AE0u)==0x1Cu&&R32(world+0x5AE4u)==0x1Du;
    }
    unsigned category=0;
    if(!state.running&&mem::IsCommitted(kUi)){
        const uint32_t ui=R32(kUi);
        if(blackcoop::OriginalUiSpan(ui,kUiReady+4u)&&
           blackcoop::OriginalUiSpan(ui+kPageName,32u)){
            const auto page=blackcoop::OriginalUiPage(
                static_cast<const char*>(HostPtr(ui+kPageName)));
            category=unsigned(page);
            const bool known=page==blackcoop::OriginalFirstStageMenuPage::TitleInitial||
                page==blackcoop::OriginalFirstStageMenuPage::TitleProgress||
                page==blackcoop::OriginalFirstStageMenuPage::Difficulty;
            state.eligible=known&&R32(ui+kPageReady)==kPageRunning&&
                R32(ui+kPageAsked)!=1u&&R32(ui+kPageLeaving)==0u;
        }
    }
    static unsigned last=~0u,reports=0;
    const unsigned code=category|(unsigned(state.eligible)<<4)|(unsigned(state.running)<<5);
    if(code!=last&&reports<24){
        last=code;++reports;
        std::printf("BO_GUEST_UPDATE_STARTUP page=%u eligible=%u running=%u\n",
                    category,unsigned(state.eligible),unsigned(state.running));
        std::fflush(stdout);
    }
    return state;
}
#include "guest_update_startup_observer.inc"
