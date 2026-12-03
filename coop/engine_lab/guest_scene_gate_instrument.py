# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Private disposable scene-gate diagnostics; never changes admission predicates."""
import argparse
from pathlib import Path
import shutil

ANCHOR = """    OriginalModHumanScenes().Observe(coreEpisode,world,
        static_cast<uint32_t>(coreLevel),static_cast<uint32_t>(coreStage),
        originalLocalSceneRunning&&lookSourceMatched,at);"""
DIAGNOSTIC = """
    // Lab-only bounded booleans and quorum buckets; no source values escape.
    {
        static uint32_t diagnosticEpisode=0,diagnosticWorld=0;
        static int diagnosticLevel=-1,diagnosticStage=-1;
        static unsigned diagnosticChain=0,diagnosticReports=0,diagnosticSamples=0;
        static unsigned diagnosticLast=~0u;
        const bool same=diagnosticEpisode==coreEpisode&&diagnosticWorld==world&&
            diagnosticLevel==coreLevel&&diagnosticStage==coreStage;
        if(diagnosticSamples<240u)++diagnosticSamples;
        if(!same||!lookSourceMatched)diagnosticChain=0;
        if(lookSourceMatched&&diagnosticChain<30)++diagnosticChain;
        diagnosticEpisode=coreEpisode;diagnosticWorld=world;
        diagnosticLevel=coreLevel;diagnosticStage=coreStage;
        const unsigned chainBucket=diagnosticChain==0?0:diagnosticChain<30?1:2;
        const unsigned mask=unsigned(running)|(unsigned(stable.IsStable())<<1)|
            (unsigned(paired)<<2)|(unsigned(lookSourceMatched)<<3)|
            (unsigned(originalLocalSceneRunning)<<4)|(unsigned(same)<<5);
        const unsigned code=mask|(chainBucket<<6)|((diagnosticChain/5u)<<8)|
            ((diagnosticSamples/10u)<<12);
        if(code!=diagnosticLast&&diagnosticReports<32){
            diagnosticLast=code;++diagnosticReports;
            std::printf("BO_GUEST_SCENE_GATE mask=%u chainBucket=%u chainCount=%u admittedSamples=%u\\n",
                        mask,chainBucket,diagnosticChain,diagnosticSamples);
            std::fflush(stdout);
        }
    }
"""
ENTRY = "inline void ObserveOriginalPlayerEye(uint32_t original_player)noexcept{"
ENTRY_DIAGNOSTIC = """
    static unsigned eyeDiagnosticReports=0,eyeDiagnosticLast=~0u;
    auto eyeDiagnostic=[](unsigned reason){
        if(reason!=eyeDiagnosticLast&&eyeDiagnosticReports<32u){
            eyeDiagnosticLast=reason;++eyeDiagnosticReports;
            std::printf("BO_GUEST_EYE_ADMISSION reason=%u\\n",reason);
            std::fflush(stdout);
        }
    };
"""
# Only exact authored branches; original expressions execute once, unchanged.
EARLY_BRANCHES = (
    ("    if(!original_player)return;",
     "    if(!original_player){eyeDiagnostic(1);return;}"),
    ("kernel::G<float>(original_player+0x108),result))\n        return;",
     "kernel::G<float>(original_player+0x108),result))\n        {eyeDiagnostic(3);return;}"),
    ("kernel::G<float>(original_player+0xA8),body))return;",
     "kernel::G<float>(original_player+0xA8),body)){eyeDiagnostic(4);return;}"),
    ("    if(!OriginalGuestSpanCommitted(original_player+0xF0u,12u))return;",
     "    if(!OriginalGuestSpanCommitted(original_player+0xF0u,12u)){eyeDiagnostic(5);return;}"),
    ("kernel::G<float>(original_player+0xF8u),sourceYaw))return;",
     "kernel::G<float>(original_player+0xF8u),sourceYaw)){eyeDiagnostic(6);return;}"),
    ("    uint32_t game=kernel::R32(layout::kGame);",
     "    eyeDiagnostic(0);\n    uint32_t game=kernel::R32(layout::kGame);"),
)


def instrument(title, destination):
    source = title / "src/coop/room_original_eye_witness.hpp"
    text = source.read_text()
    if text.count(ANCHOR) != 1 or "BO_GUEST_SCENE_GATE" in text:
        raise ValueError("Exact reviewed scene observation anchor required")
    for old, _ in ((ENTRY, ""), *EARLY_BRANCHES):
        if text.count(old) != 1:
            raise ValueError("Exact reviewed eye admission anchors required")
    text = text.replace(ENTRY, ENTRY + ENTRY_DIAGNOSTIC)
    for old, new in EARLY_BRANCHES:
        text = text.replace(old, new)
    if destination.exists():
        raise ValueError("Fresh private destination required")
    # Validate first. Only private authored source trees, never assets/generated
    # guest units or input originals, are copied into the disposable directory.
    destination.mkdir()
    shutil.copytree(title / "src", destination / "src")
    shutil.copytree(title / "native", destination / "native")
    (destination / "src/coop/room_original_eye_witness.hpp").write_text(
        text.replace(ANCHOR, ANCHOR + DIAGNOSTIC))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("title", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    instrument(args.title, args.destination)
