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
        static unsigned diagnosticChain=0,diagnosticReports=0;
        static unsigned diagnosticLast=~0u;
        const bool same=diagnosticEpisode==coreEpisode&&diagnosticWorld==world&&
            diagnosticLevel==coreLevel&&diagnosticStage==coreStage;
        if(!same||!lookSourceMatched)diagnosticChain=0;
        if(lookSourceMatched&&diagnosticChain<30)++diagnosticChain;
        diagnosticEpisode=coreEpisode;diagnosticWorld=world;
        diagnosticLevel=coreLevel;diagnosticStage=coreStage;
        const unsigned chainBucket=diagnosticChain==0?0:diagnosticChain<30?1:2;
        const unsigned mask=unsigned(running)|(unsigned(stable.IsStable())<<1)|
            (unsigned(paired)<<2)|(unsigned(lookSourceMatched)<<3)|
            (unsigned(originalLocalSceneRunning)<<4)|(unsigned(same)<<5);
        const unsigned code=mask|(chainBucket<<6);
        if(code!=diagnosticLast&&diagnosticReports<32){
            diagnosticLast=code;++diagnosticReports;
            std::printf("BO_GUEST_SCENE_GATE mask=%u chainBucket=%u\\n",mask,chainBucket);
            std::fflush(stdout);
        }
    }
"""


def instrument(title, destination):
    source = title / "src/coop/room_original_eye_witness.hpp"
    text = source.read_text()
    if text.count(ANCHOR) != 1 or "BO_GUEST_SCENE_GATE" in text:
        raise ValueError("Exact reviewed scene observation anchor required")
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
