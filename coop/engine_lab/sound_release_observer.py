# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Exact-anchor restoration of authored private instrumentation, never generated code."""
from pathlib import Path
import argparse

DECL = """namespace {
unsigned PrivateSoundReleaseRowBefore(uint32_t row);
void PrivateSoundReleaseRowAfter(unsigned ticket);
}
"""
ANCHORS = (
    ('    static const bool enabled=std::getenv("BO_HEADLESS_OBJECTIVE_TRACE")!=nullptr ||\n',
     '    static const bool enabled=std::getenv("BO_HEADLESS_OBJECTIVE_TRACE")!=nullptr ||\n'
     '                              std::getenv("BO_HEADLESS_P2_SOUND_RELEASE_AUDIT")!=nullptr ||\n'),
    ('X86_EXTERN_FUNC(__imp__sub_001417B0);',
     DECL + 'X86_EXTERN_FUNC(__imp__sub_001417B0);'),
    ('    __imp__sub_001417B0(ctx,base);',
     '    const unsigned releaseTicket=PrivateSoundReleaseRowBefore(\n'
     '        black_pc_ram_span(ctx.esp,8u)?GUEST32(ctx.esp+4u):0u);\n'
     '    __imp__sub_001417B0(ctx,base);\n'
     '    PrivateSoundReleaseRowAfter(releaseTicket);'),
    ('#include "original_sound_slot_observer.inc"',
     '#include "original_sound_slot_observer.inc"\n'
     '#include "original_sound_release_observer.inc"'),
)


def instrument(text):
    if any(x in text for x in (
        'PrivateSoundReleaseRow', 'original_sound_release_observer.inc',
        'X86_FUNC(sub_001480F0)', '__imp__sub_001480F0')):
        raise ValueError("duplicate release instrumentation")
    if text.count('X86_FUNC(sub_001417B0) {') != 1:
        raise ValueError("row override drift")
    for old, _ in ANCHORS:
        if text.count(old) != 1:
            raise ValueError("anchor drift")
    for old, new in ANCHORS:
        text = text.replace(old, new)
    return text


def restore(path):
    path = Path(path)
    original = path.read_text()
    result = instrument(original)  # Validate ALL anchors before any write.
    path.write_text(result)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("authored_private_probe", type=Path)
    restore(parser.parse_args().authored_private_probe)
