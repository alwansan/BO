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


def preserve_jvm_handlers(text):
    old = '    if(std::getenv("BO_HEADLESS_PROP_LIVE_JNI"))return; // Java owns its signal handlers.'
    new = ('    if(std::getenv("BO_HEADLESS_PROP_LIVE_JNI")||\n'
           '       std::getenv("BO_HEADLESS_JAVA_HOSTED_RUNTIME"))return; // Java owns its signal handlers.')
    if text.count(old) != 1 or "BO_HEADLESS_JAVA_HOSTED_RUNTIME" in text:
        raise ValueError("Signal policy anchor drift or already instrumented")
    return text.replace(old, new, 1)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("authored_private_probe", type=Path)
    parser.add_argument("--java-host-signal-policy", action="store_true",
                        help="Patch authored host signal guard instead of probe instrumentation")
    args = parser.parse_args()
    if args.java_host_signal_policy:
        result = preserve_jvm_handlers(args.authored_private_probe.read_text())
        args.authored_private_probe.write_text(result)
    else:
        restore(args.authored_private_probe)
