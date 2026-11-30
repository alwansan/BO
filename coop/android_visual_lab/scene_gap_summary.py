# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Bounded, read-only diagnostic delta. Never emit raw logcat or process IDs."""
from dataclasses import dataclass
import re
import subprocess

MAX_BYTES = 4 * 1024 * 1024
MAX_REPORTS = 16
# threadtime format, fixed native tag, main buffer only.
ROW = re.compile(rb"\d{2}-\d{2} +\d{2}:\d{2}:\d{2}\.\d{3,6} +(\d+) +\d+ +[VDIWEF] +BLACK *: (.*)")
MARKER = b"OriginalSceneGapV2"
FIELDS = ("gap", "entry", "post", "faults", "skips", "boundaries", "backing")
MARK = re.compile(MARKER + b"".join(b" " + field.encode("ascii") + rb"=(0|[1-9][0-9]{0,2})" for field in FIELDS))


@dataclass(frozen=True, repr=False)
class Snapshot:
    identity: tuple
    rows: tuple


def _identity(read, package):
    pid = read("shell", "pidof", package).strip()
    if not re.fullmatch(rb"[1-9][0-9]{0,9}", pid) or int(pid) > 2147483647:
        raise ValueError("process unavailable")
    p = pid.decode("ascii")
    stat = read("shell", "cat", "/proc/" + p + "/stat").strip()
    head, sep, tail = stat.rpartition(b") ")
    fields = tail.split()
    # Field 22 is process start time in ticks since boot; comm may contain ')'.
    if (not sep or not head.startswith(pid + b" (") or len(fields) <= 19
            or not re.fullmatch(rb"[1-9][0-9]{0,19}", fields[19])):
        raise ValueError("process start unavailable")
    boot = read("shell", "cat", "/proc/sys/kernel/random/boot_id").strip()
    if not re.fullmatch(rb"[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12}", boot):
        raise ValueError("boot identity unavailable")
    return pid, fields[19], boot


def capture_snapshot(read, package):
    """Called with checked adb reader. No log clearing, file writes or export.

    Process metadata is private in-memory state only; unavailable metadata
    disables this diagnostic, not the existing paired lab.
    """
    try:
        identity = _identity(read, package)
        data = read("logcat", "-b", "main", "-d", "-v", "threadtime",
                    "--pid=" + identity[0].decode("ascii"), "BLACK:I", "*:S")
        if len(data) > MAX_BYTES or _identity(read, package) != identity:
            return None
        rows = tuple(line for line in data.splitlines()
                     if (m := ROW.fullmatch(line)) and m[1] == identity[0])
        return Snapshot(identity, rows) if rows else None
    except (OSError, ValueError, subprocess.SubprocessError):
        return None


def _unavailable(reason):
    return {"status": reason, "reports": [], "report_count": 0}


def summarize_interval(before, after):
    if before is None or after is None:
        return _unavailable("snapshot_unavailable")
    if before.identity != after.identity:
        return _unavailable("process_changed")
    # Require the exact, unique final up-to-four rows from the pre-Start
    # snapshot in the final snapshot. If ring rotation loses the anchor or
    # duplicate anchors are ambiguous, never use a guessed time cut.
    anchor = before.rows[-4:]
    if not anchor:
        return _unavailable("anchor_unavailable")
    positions = [i for i in range(len(after.rows) - len(anchor) + 1)
                 if after.rows[i:i + len(anchor)] == anchor]
    if len(positions) != 1:
        return _unavailable("anchor_unavailable")
    counts = {}
    total = 0
    for row in after.rows[positions[0] + len(anchor):]:
        m = ROW.fullmatch(row)
        if not m or m[1] != after.identity[0]:
            return _unavailable("invalid_snapshot")
        msg = m[2]
        if not msg.startswith(MARKER):
            continue  # legacy, unrelated, or prefix-spoofed log is not V2
        parsed = MARK.fullmatch(msg)
        if not parsed:
            return _unavailable("invalid_marker")
        v = tuple(map(int, parsed.groups()))
        gap, entry, post, faults, skips, boundaries, backing = v
        if (gap not in (0, 3, 4) or entry > 3 or post > 3 or faults > 31
                or skips > 127 or boundaries > 7 or backing > 3
                or (gap == 0 and not faults & 8)):
            return _unavailable("invalid_marker")
        total += 1
        if total > MAX_REPORTS:
            return _unavailable("marker_limit_exceeded")
        counts[v] = counts.get(v, 0) + 1
    # These are counts of emitted, capped, change-only diagnostic records,
    # never counts of frames, all gaps, or qualified scenes.
    return {"status": "observed" if total else "no_v2_marker_observed",
            "reports": [dict(zip(FIELDS, v), count=n) for v, n in sorted(counts.items())],
            "report_count": total}


def summarize_pair(host_before, host_after, guest_before, guest_after):
    host = summarize_interval(host_before, host_after)
    guest = summarize_interval(guest_before, guest_after)
    return {"scope": "observed_capped_logcat_categories_pre_start_to_final_not_lifetime_or_gameplay_proof",
            "host": host, "guest": guest,
            "both_have_reports": host["status"] == guest["status"] == "observed",
            "shared_gameplay_verified": False}
