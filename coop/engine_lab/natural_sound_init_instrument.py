# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Validate private ABI anchors, then add one authored-lab include. No guest calls."""
import argparse
from pathlib import Path
import re
from sound_entry_vtable_metadata import verify

ANCHOR = '#include "original_sound_slot_observer.inc"'
INCLUDE = '#include "natural_sound_init_observer.inc"'
FILES = ("natural_sound_init_audit.hpp", "natural_sound_init_observer.inc")
ABI = {
    "000BDD60": ("mov esi, [esp+0x74]", "add esi, 0x1208",
                "mov ebp, 0x25", "lea edx, [esi+0x38]",
                "lea edx, [esi+0x34]", "lea edx, [esi+0x30]",
                "lea ecx, [esi+0x3C]", "call 0x000B7F70",
                "add esi, 0x54", "ret 0x04"),
    "000B7F70": ("sub esp, 0x5C", "push ebx", "push ebp", "push esi",
                "push edi", "mov esi, ecx", "mov edi, edx",
                "mov ecx, [esp+0x78]", "mov edx, [esp+0x7C]",
                "mov eax, [esp+0x80]", "mov [ecx], esi",
                "mov [edx], edi", "mov [eax], ebx", "ret"),
}


def validate_abi(texts):
    found = {}
    for text in texts:
        for name, body in re.findall(
                r"X86_FUNC\(__imp__sub_([0-9A-F]{8})\) \{(.*?)X86_WEAK_FUNC",
                text, re.S):
            if name not in ABI:
                continue
            if name in found:
                raise ValueError("duplicate ABI source")
            found[name] = re.findall(r"// [0-9A-F]{8} (.*)", body)
    if any(not all(anchor in found.get(name, ()) for anchor in anchors)
           for name, anchors in ABI.items()):
        raise ValueError("natural initializer ABI drift")


def instrument(text):
    if text.count(ANCHOR) != 1:
        raise ValueError("authored include anchor drift")
    for name in ABI:
        if re.search(r"X86_FUNC\(sub_" + name + r"\)", text):
            raise ValueError("existing original override")
    if INCLUDE in text:
        if text.count(INCLUDE) != 1 or ANCHOR + "\n" + INCLUDE not in text:
            raise ValueError("observer include drift")
        return text
    return text.replace(ANCHOR, ANCHOR + "\n" + INCLUDE, 1)


def restore(authored, generated, xbe):
    if not verify(xbe.read_bytes())["all_metadata_matches"]:
        raise ValueError("private metadata mismatch")
    validate_abi(p.read_text() for p in generated.glob("x86_recomp.*.cpp"))
    original = authored.read_text()
    result = instrument(original)
    source = Path(__file__).parent
    # Validate every destination before writing anything, including idempotent use.
    for name in FILES:
        destination = authored.parent / name
        if destination.exists() and destination.read_bytes() != (source / name).read_bytes():
            raise ValueError("existing observer file drift")
    for name in FILES:
        (authored.parent / name).write_bytes((source / name).read_bytes())
    if result != original:
        authored.write_text(result)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("authored_private_probe", type=Path)
    parser.add_argument("--generated", type=Path, required=True)
    parser.add_argument("--xbe", type=Path, required=True)
    args = parser.parse_args()
    restore(args.authored_private_probe, args.generated, args.xbe)
