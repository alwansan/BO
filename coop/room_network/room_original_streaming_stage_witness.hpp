// Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
// Original stage streaming candidate native hook source-only observer.
// Original XBE private read-only CI44979193377 verified BYTE register
// loads from +0x2020C and +0x2020E in sub_001EDC90 window.
// The source-linked PC labels are LEVEL and STAGE but not necessarily
// host mission selection or game world ready. NEVER write guest memory.
#pragma once
#include "coop/room_original_streaming_stage_contract.hpp"
#include "coop/room_original_frame_continuity_contract.hpp"
#include "coop/room_original_guest_prepared_story_witness.hpp"
#include "coop/room_original_guest_launch_match_witness.hpp"
#include "coop/room_original_guest_span.hpp"
#include "kernel/coop_stage_resource_contract.hpp"
#include "game/layout.h"
#include "xdk/hle.h"
#include "core/log.h"
#include <cstdint>
namespace blackcoop {
inline void ObserveOriginalStreamingStageEntry() noexcept {
    OriginalLocalFrameGapTrace().LifecycleBoundary(); // shadow diagnostic only
    const uint32_t episode=g_originalStageFileOpen.ActiveEpisode();
    g_originalStageFileOpen.ArmOriginalResourceCollection(episode);
    const auto diagnostic=g_originalStageFileOpen.ObserveDiagnosticLifecycle(5);
    if(diagnostic.emit)
        LOGR("BO_STAGE_OPEN_DIAG_R%u_C%u_W%u_B%u_E%u",diagnostic.route,diagnostic.classification,diagnostic.reason,diagnostic.elapsedBucket,unsigned(diagnostic.episodePresent));
    if(!episode)return; // no original frontend launch episode
    const uint32_t game=OriginalGuestSpanCommitted(layout::kGame,4u)?
        kernel::R32(layout::kGame):0u;
    // Pinned PC source references original function 0x001EDC90 and these
    // exact byte-width offsets. Source XBE confirms the direct reads.
    // Read only; subsequent source resource-pair+player gates are separate.
    // Compute the full span in 64 bits before any derived guest address.
    const bool readable=game>=0x10000u&&
        uint64_t(game)+0x2020Eu+1u<=0x100000000ull&&
        OriginalGuestSpanCommitted(game+0x2020Cu,3u);
    const uint32_t level=readable?kernel::G<uint8_t>(game+0x2020Cu):UINT32_MAX;
    const uint32_t stage=readable?kernel::G<uint8_t>(game+0x2020Eu):UINT32_MAX;
    // A genuine first entry with unavailable identity is still the first
    // entry. Preserve its unknown fields; a later callback must not relabel
    // this launch or attach a pinned plan retroactively.
    const bool first=g_originalStreamingStageHints.CaptureAtStreamingEntry(
        episode,level,stage);
    if(first){
        if(!readable)return;
        // The exact PREPARE read below can span a source change. Keep
        // the original first-entry hint, but do not attach an authenticated
        // ticket to a different launch/root or different stage bytes.
        const auto sourceStillCurrent=[&]()noexcept{
            const auto sameRoot=[&]()noexcept{
                return g_originalStageFileOpen.ActiveEpisode()==episode&&
                    OriginalGuestSpanCommitted(layout::kGame,4u)&&
                    kernel::R32(layout::kGame)==game;
            };
            return sameRoot()&&OriginalGuestSpanCommitted(game+0x2020Cu,3u)&&
                kernel::G<uint8_t>(game+0x2020Cu)==level&&
                kernel::G<uint8_t>(game+0x2020Eu)==stage&&sameRoot();
        };
        // Only the original game chooses to enter this loader. A host PREPARE
        // cannot invoke this function or change the selected source bytes.
        OriginalGuestPreparedStory prepared{};
        // Loading may take longer than the frontend cache's 1200ms,
        // or a replacement may arrive before its next ordinary poll.
        // Read the current pending ticket at this exact original entry,
        // without a launchEpisode argument: this may refresh the same
        // pinned plan, but can never pin a late or replacement plan.
        if(ObserveOriginalGuestPreparedStoryFrontend(0,true)&&
           GuestOriginalFrontendPrepare().FreshForLaunch(
                episode,static_cast<uint64_t>(SDL_GetTicks()),prepared)&&
           sourceStillCurrent()){
            const int event=GuestOriginalLaunchMatch().ObserveOriginalStreamingEntry(
                episode,static_cast<int>(level),static_cast<int>(stage),&prepared);
            if(event)SendSafeWorldCodeToAndroid(event); // 78/79 fixed coarse
        }
    }
}
} // namespace blackcoop
