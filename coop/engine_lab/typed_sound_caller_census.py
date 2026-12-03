# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Optional private direct-call census for BA6B0; source-only, no ownership claim.

Reads authorized generated units without modifying them. Stdout is aggregate
counts only. The optional map header MUST stay in the owner's private build
directory, outside this checkout. Indirect calls and unmatched returns remain
unmapped. Never publish the map or original generated units.
"""
import argparse
import json
from pathlib import Path
import re

REVIEWED={0x14D101,0x14D162,0x14D1F5}
MAX_CALLS=64
TARGET=0xBA6B0
ENTRY=re.compile(r"X86_FUNC\(__imp__sub_([0-9A-Fa-f]{8})\)\s*\{")
MARKER=re.compile(r"\s*// ([0-9A-Fa-f]{8}) (.*)")
DIRECT=re.compile(r"call\s+0x([0-9A-Fa-f]+)",re.I)


def census(texts):
    sites={}
    for text in texts:
        scope=None
        pending=None
        for line in text.splitlines():
            entry=ENTRY.fullmatch(line)
            if entry or line.startswith("X86_WEAK_FUNC"):
                if pending is not None:
                    raise ValueError("missing direct call return instruction")
                scope=int(entry[1],16) if entry else None
            marker=MARKER.fullmatch(line)
            if not marker:
                continue
            at=int(marker[1],16)
            if pending is not None:
                if at!=pending or scope is None or at in sites:
                    raise ValueError("ambiguous direct call return instruction")
                sites[at]=scope
                pending=None
            call=DIRECT.fullmatch(marker[2].strip())
            if call and int(call[1],16)==TARGET:
                if scope is None or at>0xffffffff-5:
                    raise ValueError("unscoped direct call")
                pending=at+5
        if pending is not None:
            raise ValueError("missing direct call return instruction")
    if not REVIEWED.issubset(sites) or any(sites[k]!=0x14D0B0 for k in REVIEWED):
        raise ValueError("reviewed direct caller coverage missing")
    if len(sites)>MAX_CALLS:
        raise ValueError("direct caller census exceeds bounded groups")
    return sorted(sites.items())


def aggregate(sites):
    return {"mappedDirectCalls":len(sites),
            "reviewedDirectCalls":sum(at in REVIEWED for at,_ in sites),
            "unreviewedDirectCalls":sum(at not in REVIEWED for at,_ in sites),
            "indirectCoverageProven":False,"runtimeOwnershipProven":False,
            "guestCallsAuthorized":False}


def private_header(sites):
    lines=["// PRIVATE source-derived map; never publish.",
           "#pragma once","#include <cstdint>",
           "inline unsigned PrivateTypedCallerGroup(std::uint32_t caller) noexcept {",
           "    switch(caller) {"]
    for group,(at,scope) in enumerate(sites,2):
        lines.append(f"    case 0x{at:08X}u: return {group}u; // scope {scope:08X}")
    lines.extend(("    default: return caller?1u:0u;","    }","}",""))
    return "\n".join(lines)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("private_generated_directory",type=Path)
    parser.add_argument("--header",type=Path,help="fresh PRIVATE probe-directory typed_sound_caller_map.hpp")
    args=parser.parse_args()
    try:
        sites=census(path.read_text() for path in
                     sorted(args.private_generated_directory.glob("x86_recomp.*.cpp")))
        if args.header:
            target=args.header.resolve()
            checkout=Path(__file__).resolve().parents[2]
            if target.name!="typed_sound_caller_map.hpp" or target.is_relative_to(checkout):
                raise ValueError("private map must stay outside source checkout")
            with target.open("x",encoding="utf-8") as out:
                out.write(private_header(sites))
        print(json.dumps(aggregate(sites),sort_keys=True))
    except (OSError,ValueError):
        # Never expose input paths, source text, or source-derived identifiers.
        print("TYPED_SOUND_CALLER_CENSUS_REJECTED")
        return 1
    return 0


if __name__=="__main__":
    raise SystemExit(main())
