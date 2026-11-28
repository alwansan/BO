"""Correct the authored private audio observer; never reads original game binaries."""
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import argparse
from pathlib import Path


CORRECTIONS = {
    "objective-probe.cpp": (
        ("black_pc_ram_span(table,count*4u)", "black_pc_ram_span(table,count*12u)"),
        ("GUEST32(table+4u*i)", "GUEST32(table+12u*i)"),
        ("BO_ANDROID_PRIVATE_STOCK_SOUND_TABLE_LOAD", "BO_ANDROID_PRIVATE_STOCK_SOUND_TABLE_RESET"),
        ("black_pc_ram_span(table,after*4u)", "black_pc_ram_span(table,after*12u)"),
    ),
    "private-audio-pool.inc": (
        ("black_pc_ram_span(entries,count*4u)", "black_pc_ram_span(entries,count*12u)"),
        ("GUEST32(entries+i*4u)", "GUEST32(entries+i*12u)"),
    ),
}


def corrected(text, changes):
    for old, new in changes:
        if text.count(old) != 1:
            raise ValueError("Authored observer drift; no original-source guessing")
        text = text.replace(old, new, 1)
    return text


def add_observer(text):
    include_anchor = "X86_EXTERN_FUNC(__imp__sub_00141560);"
    call_anchor = "    __imp__sub_00141560(ctx,base);"
    if (text.count(include_anchor) != 1 or text.count(call_anchor) != 1
            or '#include "original_sound_slot_observer.inc"' in text):
        raise ValueError("Observer anchors drifted or already instrumented")
    text = text.replace(include_anchor, '#include "original_sound_slot_observer.inc"\n' + include_anchor, 1)
    return text.replace(call_anchor, call_anchor + """
    if(observe&&std::getenv("BO_HEADLESS_P2_SOUND_SLOT_AUDIT"))
        PrivatePrintSoundSlotCounts(2, PrivateObserveSoundSlots(pool));""", 1)


def add_manager_root(text):
    changes = (
        ("std::array<RootSource,22> rootSources{{", "std::array<RootSource,23> rootSources{{"),
        ("    {0x0020C0DBu,0x3960u,0x2D199Cu}\n",
         "    {0x0020C0DBu,0x3960u,0x2D199Cu},\n    {0x0020BE5Bu,0xD3F8u,0x2D0D60u}\n"),
    )
    return corrected(text, changes)


def apply(root, observe=False, track_manager_root=False):
    # Validate all authored inputs before writing either. No generated game source,
    # binary, asset, save, key or log is read by this restoration tool.
    outputs = {name: corrected((root / name).read_text(), changes)
               for name, changes in CORRECTIONS.items()}
    if observe:
        outputs["objective-probe.cpp"] = add_observer(outputs["objective-probe.cpp"])
    if track_manager_root:
        outputs["private-root-arena.inc"] = add_manager_root((root / "private-root-arena.inc").read_text())
    for name, text in outputs.items():
        (root / name).write_text(text)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("authored_lab", type=Path)
    parser.add_argument("--observe", action="store_true")
    parser.add_argument("--track-manager-root", action="store_true")
    args = parser.parse_args()
    apply(args.authored_lab, args.observe, args.track_manager_root)
