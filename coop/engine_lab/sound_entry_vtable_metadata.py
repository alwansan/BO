# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Pinned private XBE metadata check; no disassembly, bytes, or paths exported."""
import argparse
import hashlib
import json
from pathlib import Path
import struct

PIN = "c5bfed25449c8212d7a976f15246e87ead57713f"
TABLE = 0x28D050
# Only reviewed entries through +18. Do NOT infer the table's length or consume
# adjacent unrelated vtables by scanning until a non-code pointer.
METHODS = (0xBB610, 0xBCC30, 0xB7E20, 0xB7E10,
           0xB9990, 0xB99A0, 0x13BA0)
STATE_TABLE = 0xB7CB8
STATES = (0xB7C80, 0xB7C80, 0xB7CAB, 0xB7C80)


def verify(blob, expected_sha1=PIN):
    if hashlib.sha1(blob).hexdigest() != expected_sha1:
        raise ValueError("image identity mismatch")
    if len(blob) < 0x124 or blob[:4] != b"XBEH":
        raise ValueError("invalid image header")

    def word(offset):
        if offset < 0 or offset + 4 > len(blob):
            raise ValueError("truncated image")
        return struct.unpack_from("<I", blob, offset)[0]

    base, count, table = word(0x104), word(0x11C), word(0x120)
    if not 1 <= count <= 96 or table < base:
        raise ValueError("invalid section table")
    start = table - base
    if start + count * 56 > len(blob):
        raise ValueError("truncated section table")
    sections = []
    for index in range(count):
        at = start + 56 * index
        flags, va, virtual_size, raw, raw_size = (
            word(at + off) for off in (0, 4, 8, 12, 16))
        if (raw + raw_size > len(blob) or va + virtual_size > 2**32
                or raw_size > virtual_size):
            raise ValueError("invalid section extent")
        sections.append((flags, va, virtual_size, raw, raw_size))

    def map_raw(va, size):
        matches = [raw + va - address
                   for _, address, _, raw, raw_size in sections
                   if address <= va and va + size <= address + raw_size]
        if len(matches) != 1:
            raise ValueError("ambiguous or unbacked metadata")
        return matches[0]

    def executable(va):
        matches = [flags for flags, address, size, _, _ in sections
                   if address <= va < address + size]
        return len(matches) == 1 and bool(matches[0] & 4)

    def check_table(va, expected):
        at = map_raw(va, 4 * len(expected))
        actual = tuple(word(at + 4 * i) for i in range(len(expected)))
        return actual == expected, all(executable(value) for value in actual)

    methods, method_code = check_table(TABLE, METHODS)
    states, state_code = check_table(STATE_TABLE, STATES)
    return {
        "image_pin_matches": True,
        "reviewed_method_count": len(METHODS),
        "reviewed_methods_match": methods,
        "method_targets_executable": method_code,
        "reviewed_state_count": len(STATES),
        "state_dispatch_matches": states,
        "state_targets_executable": state_code,
        "all_metadata_matches": methods and method_code and states and state_code,
        "runtime_ownership_proven": False,
        "guest_calls_authorized": False,
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("private_xbe", type=Path)
    args = parser.parse_args()
    try:
        result = verify(args.private_xbe.read_bytes())
    except (ValueError, OSError):
        # No exception detail: file errors may contain identifying paths.
        print('{"metadata_check_failed": true}')
        raise SystemExit(1)
    print(json.dumps(result, sort_keys=True))
    raise SystemExit(0 if result["all_metadata_matches"] else 1)
