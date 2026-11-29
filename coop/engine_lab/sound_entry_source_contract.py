# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Read-only private generated-source checks. Emits booleans, never source or paths.

These checks establish reviewed source shapes, NOT executable ABI, allocation
generations, ownership, or permission to invoke an original function.
"""
import argparse
import json
from pathlib import Path
import re


CONTRACTS = {
    "root_contains_manager": ("0020BC40", (
        "mov edi, 0xD3F8", "lea eax, [edi+0xB308]",
        "call 0x00013C70", "mov [0x002D0D60], edi")),
    "slot_vtable_install_only_shape": ("00013C70", (
        "lea ecx, [eax+0x1200]", "mov edx, 0x25",
        "mov dword ptr [ecx], 0x28D050", "add ecx, 0x54")),
    "reservation_helper": ("000BA6B0", (
        "call [eax+0x18]", "cmp esi, 0x25",
        "or byte ptr [esi+ebx*1+0x1230], 0x01",
        "lea eax, [esi+ebx*1+0x1200]")),
    "builder_publishes_reserved_entries": ("00152180", (
        "mov [ebp+0x344], eax", "lea edi, [ebp+0x284]",
        "call [edx+0x18]", "mov [edi], eax",
        "mov byte ptr [ecx+0x34], 0x01",
        "or byte ptr [esi+eax*1+0x1230], 0x01")),
    "binding_preserves_reservation": ("00141560", (
        "call 0x0008DF20", "call 0x0008E140",
        "and word ptr [esi+0x30], 0x01", "add ebx, 0x0C",
        "mov [edi+0x68], eax", "mov [edi+0x64], ecx")),
    "row_reset_preserves_reservation": ("001417B0", (
        "and word ptr [esi+0x30], 0x01", "add ebx, 0x0C",
        "mov [ebp+0x64], esi", "mov [ebp+0x68], esi")),
    "manager_update_not_constructor": ("000BA5D0", (
        "mov bl, al", "call 0x000B8510", "call 0x000B8640",
        "add esi, 0x54", "ret 0x04")),
}


def audit(texts):
    functions = {}
    for text in texts:
        for match in re.finditer(
                r"X86_FUNC\(__imp__sub_([0-9A-F]{8})\) \{(.*?)"
                r"X86_WEAK_FUNC", text, re.S):
            name, body = match.groups()
            if name in functions:
                raise ValueError("duplicate original function")
            functions[name] = re.findall(r"// [0-9A-F]{8} (.*)", body)
    result = {}
    for key, (name, anchors) in CONTRACTS.items():
        instructions = functions.get(name, ())
        result[key] = all(anchor in instructions for anchor in anchors)
    result["all_source_shapes_match"] = all(result.values())
    result["runtime_ownership_proven"] = False
    result["guest_calls_authorized"] = False
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("private_generated_directory", type=Path)
    args = parser.parse_args()
    result = audit(path.read_text() for path in
                   args.private_generated_directory.glob("x86_recomp.*.cpp"))
    print(json.dumps(result, sort_keys=True))
    raise SystemExit(0 if result["all_source_shapes_match"] else 1)
