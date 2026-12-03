#!/usr/bin/env python3
"""Static candidate audit for pinned Android reference's original kFrameCount.

Only coarse counts and bounded *static instruction candidate locations* are
published. Not a runtime ordinal, lifetime certificate or engine hook. Run on
the original XBE only in an independently authorized private environment.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time

from story_entry_static import MAX_FILE, OWNER_SHA1, UnsafeImage, executable_sections

COUNTER = 0x2F4368
MAX_EXEC_BYTES = 8 * 1024 * 1024
MAX_MATCHES = 10000
MAX_LOCATIONS = 32
MAX_DECODER_OUTPUT = 128 * 1024 * 1024
TIME_LIMIT = 90
OP_LINE = re.compile(r"^\s*([0-9a-fA-F]+):\s+([A-Za-z][\w.]*)\s*(.*)$")
ABS = re.compile(
    r"(?:(byte|word|dword|qword|tbyte|xmmword|ymmword|zmmword) ptr )?"
    r"(?:(ds|es|ss|cs|fs|gs):)?(?:\[(0x[0-9a-f]+)\]|(0x[0-9a-f]+))"
)
WIDTH = dict(byte=1, word=2, dword=4, qword=8, tbyte=10,
             xmmword=16, ymmword=32, zmmword=64)
REG32 = re.compile(r"e(?:ax|bx|cx|dx|si|di|bp|sp)")
REG16 = re.compile(r"(?:ax|bx|cx|dx|si|di|bp|sp)")
REG8 = re.compile(r"[abcd][hl]")
LITERAL = re.compile(r"(?<![0-9a-z])0x[0-9a-f]+(?![0-9a-z])")
READ_COMPARE = frozenset(("cmp", "test"))
BINARY = frozenset(("mov", "cmp", "test", "add", "sub", "and", "or", "xor", "xchg"))
MOVE_SOURCE = frozenset(("mov", "movzx", "movsx", "add", "sub", "and", "or", "xor"))


def _reg_width(operand):
    for regex, n in ((REG32, 4), (REG16, 2), (REG8, 1)):
        if regex.fullmatch(operand):
            return n
    return None


def _memory_reference(op, operands, i):
    """Return a conservative class of direct/overlapping/ambiguous reference."""
    operand = operands[i]
    match = ABS.fullmatch(operand)
    if match and (match[2] or match[3]):
        address = int(match[3] or match[4], 16)
        width = WIDTH.get(match[1])
        if width is None and op in BINARY and len(operands) == 2:
            width = _reg_width(operands[1 - i])
        if op == "lea":
            return "address_reference" if address == COUNTER else None
        if width is None:
            # A known nearby absolute base but unknown access width cannot
            # rule out overlap. This is intentionally a conservative bucket.
            return ("unknown_width_or_segment"
                    if COUNTER - 63 <= address < COUNTER + 4 else None)
        if not (address < COUNTER + 4 and address + width > COUNTER):
            return None
        if match[2] not in (None, "ds"):
            return "unknown_width_or_segment"
        if address != COUNTER or width != 4:
            return "overlap_candidate"
        return "direct32"
    # Computed references and constants are NOT exact memory operands.
    literals = {int(value, 16) for value in LITERAL.findall(operand)}
    if COUNTER in literals:
        return ("computed_or_unparsed_reference" if "[" in operand or ":" in operand
                else "address_reference")
    return None


def classify(op, args):
    """One fixed category per decoded instruction, never copied operands."""
    op = op.lower()
    args = " ".join(args.lower().split())
    if op == "lock":
        op, _, args = args.partition(" ")
    operands = [part.strip() for part in args.split(",")]
    refs = [(i, kind) for i in range(len(operands))
            if (kind := _memory_reference(op, operands, i)) is not None]
    if not refs:
        return None
    if len(refs) != 1:
        return "ambiguous_reference"
    index, kind = refs[0]
    if kind != "direct32":
        return kind
    if op in READ_COMPARE:
        return "direct32_read"
    if index == 1 and len(operands) == 2 and op in MOVE_SOURCE:
        return "direct32_read"
    if index == 0:
        if op == "inc" and len(operands) == 1:
            return "direct32_increment_one"
        if len(operands) == 2:
            source = operands[1]
            if op == "add" and source in ("1", "0x1"):
                return "direct32_increment_one"
            if op == "mov":
                if source in ("0", "0x0"):
                    return "direct32_zero_store"
                return "direct32_other_store"
        if op in ("dec", "add", "sub", "and", "or", "xor", "adc", "sbb"):
            return "direct32_other_rmw"
    # xchg and other unmodeled instructions must never be called read-only.
    return "direct32_unclassified_access"


def analyze_bytes(data, expected_sha1=OWNER_SHA1):
    if not isinstance(data, (bytes, bytearray)) or not 0 < len(data) <= MAX_FILE:
        raise UnsafeImage("Unexpected XBE image size")
    if not isinstance(expected_sha1, str) or not re.fullmatch(r"[0-9a-f]{40}", expected_sha1):
        raise UnsafeImage("Invalid expected image identity")
    if hashlib.sha1(data).hexdigest() != expected_sha1:
        raise UnsafeImage("Owner image identity mismatch")
    sections = executable_sections(data)
    for order in (sorted((va, va + n) for va, n, _ in sections),
                  sorted((raw, raw + n) for _, n, raw in sections)):
        if any(b[0] < a[1] for a, b in zip(order, order[1:])):
            raise UnsafeImage("Overlapping executable section mapping")
    total = sum(n for _, n, _ in sections)
    if total > MAX_EXEC_BYTES or not shutil.which("objdump"):
        raise UnsafeImage("Executable budget or decoder unavailable")
    counts = Counter()
    locations = {}
    seen = set()
    deadline = time.monotonic() + TIME_LIMIT
    with tempfile.TemporaryDirectory(prefix="bo-frame-counter-private-") as tmp:
        for index, (va, n, raw) in enumerate(sections):
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise UnsafeImage("Decoder deadline")
            path = Path(tmp) / ("section-" + str(index) + ".bin")
            path.write_bytes(data[raw:raw+n])
            result = subprocess.run([
                "objdump", "-D", "-b", "binary", "-m", "i386", "-M", "intel",
                "--no-show-raw-insn", "--adjust-vma=" + hex(va), str(path)
            ], capture_output=True, timeout=min(55, remaining), check=False)
            if result.returncode or len(result.stdout) > MAX_DECODER_OUTPUT:
                raise UnsafeImage("Decoder failed or output budget exceeded")
            for line in result.stdout.decode("ascii", errors="replace").splitlines():
                match = OP_LINE.match(line)
                if not match:
                    continue
                ip = int(match[1], 16)
                if not va <= ip < va + n:
                    continue
                category = classify(match[2], match[3])
                if category is None:
                    continue
                if ip in seen or len(seen) >= MAX_MATCHES:
                    raise UnsafeImage("Ambiguous or excessive candidate set")
                seen.add(ip)
                counts[category] += 1
                bucket = locations.setdefault(category, [])
                if len(bucket) < MAX_LOCATIONS:
                    bucket.append("%08X" % ip)
            if time.monotonic() > deadline:
                raise UnsafeImage("Candidate scan deadline")
    return {
        "schema": "BO-original-frame-count-direct-xref-candidates-v1",
        "scope": "linear_static_executable_decode_not_runtime_proof",
        "input_hash_matched": True,
        "counter_static_address": "%08X" % COUNTER,
        "executable_sections": len(sections),
        "candidate_counts": dict(sorted(counts.items())),
        "bounded_static_locations_by_category": dict(sorted(locations.items())),
        "locations_truncated_categories": sorted(
            kind for kind, count in counts.items() if count > MAX_LOCATIONS),
        "original_writer_coverage_proven": False,
        "once_per_full_frame_proven": False,
        "reset_wrap_lifetime_proven": False,
        "safe_hook_proven": False,
        "shared_gameplay_proven": False,
        "original_bytes_or_disassembly_exported": False,
        "limitation": ("Direct xrefs are heuristic candidates. Linear decode may include "
                       "data or miss instructions; aliases, indirect and unmodeled "
                       "widths, segment semantics, reachability, CFG, writer order "
                       "and wrap/reset remain unresolved. No match is not no writes."),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--owner-xbe", required=True, type=Path)
    parser.add_argument("--report", required=True, type=Path)
    options = parser.parse_args()
    with options.owner_xbe.open("rb") as source:
        data = source.read(MAX_FILE + 1)
    report = analyze_bytes(data)  # CLI always uses the pinned owner identity.
    with options.report.open("x", encoding="utf-8") as output:
        output.write(json.dumps(report, sort_keys=True, indent=2) + "\n")
    print("BO_FRAME_COUNTER_XREF_CANDIDATES_ONLY: no original ordinal or gameplay proof")


if __name__ == "__main__":
    try:
        main()
    except (OSError, UnsafeImage, subprocess.TimeoutExpired) as error:
        print("BO_FRAME_COUNTER_XREF_BLOCKED: " + type(error).__name__, file=sys.stderr)
        sys.exit(1)
