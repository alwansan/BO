# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Bounded, read-only diagnostic delta. Never emit raw logcat or process IDs."""
from dataclasses import dataclass
import re
import subprocess

MAX_BYTES = 4 * 1024 * 1024
MAX_REPORTS = 16
MAX_ROOM_BYTES = 196608 + 85  # lab guest rotation threshold plus one maximal row
ROOM_ROW = re.compile(rb"[0-9]{13} ([A-Z0-9_]{1,70})")
# threadtime format, fixed native tag, main buffer only.
ROW = re.compile(rb"\d{2}-\d{2} +\d{2}:\d{2}:\d{2}\.\d{3,6} +(\d+) +\d+ +[VDIWEF] +BLACK *: (.*)")
# Pinned SDK logx::Write emits [%9.3f] and optionally [info] [t%04zx].
# Android LogToLogcat forwards that exact line to BLACK. Leave the raw
# row intact for the anchor and never strip arbitrary prefixes.
SDK_REPORT = re.compile(rb"^\[([ 0-9]{5,10}\.[0-9]{3})\] (?:\[info\] \[t[0-9a-f]{4}\] )?")


def report_payload(message):
    match = SDK_REPORT.match(message)
    if match:
        stamp = match[1]
        digits = stamp.lstrip(b" ")
        if re.fullmatch(rb"(?:0|[1-9][0-9]*)\.[0-9]{3}", digits) and stamp == digits.rjust(9):
            return message[match.end():]
    return message


MARKER = b"OriginalSceneGapV2"
FIELDS = ("gap", "entry", "post", "faults", "skips", "boundaries", "backing")
MARK = re.compile(MARKER + b"".join(b" " + field.encode("ascii") + rb"=(0|[1-9][0-9]{0,2})" for field in FIELDS))


# Exact low-to-high bits emitted by room_original_eye_witness.hpp gateMask.
# Equalities are reported predicates, not independent positive stage proof.
GATE_MARKER = b"OriginalSceneGate"
GATE = re.compile(GATE_MARKER + rb" mask=(0|[1-9][0-9]{0,3})")
GATE_PREDICATES = (
    "episode-nonzero", "stream-same-episode", "resource-pair-generation",
    "resource-pair-fresh", "nonfrontend-player-stable", "running-phase",
    "core-identity-readable", "core-level-equals-stream",
    "core-stage-equals-stream", "resource-pair-retained",
    "phase-qualified", "look-source-matched", "local-run-gate",
)

@dataclass(frozen=True, repr=False)
class Snapshot:
    identity: tuple
    rows: tuple
    room_rows: tuple = ()  # optional private, fixed-format journal rows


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


def _room_rows(read, package):
    # Existing app-owned journal only. Read at most one bounded current
    # segment; rotation/partial output must not be stitched by guesswork.
    try:
        data = read("exec-out", "head", "-c", str(MAX_ROOM_BYTES + 1),
                    f"/sdcard/Android/data/{package}/files/logs/coop_room_events.log")
        if not data or len(data) > MAX_ROOM_BYTES or not data.endswith(b"\n"):
            return ()
        rows = tuple(data[:-1].split(b"\n"))
        return rows if all(ROOM_ROW.fullmatch(row) for row in rows) else ()
    except (OSError, ValueError, subprocess.SubprocessError):
        return ()


def capture_snapshot(read, package, *, include_room_journal=False, diagnostic=None):
    """Called with checked adb reader. No log clearing, file writes or export.

    Process metadata is private in-memory state only; unavailable metadata
    disables this diagnostic, not the existing paired lab.
    """
    # Record only fixed categories from the actual reads. Never expose
    # command arguments, exception text, PID, start time or boot identifier.
    phase = "before"
    if diagnostic is not None:
        diagnostic.clear()

    def checked(*args):
        if diagnostic is not None:
            if args[0] == "logcat":
                step = "logcat"
            elif args[0] == "exec-out":
                step = "journal"
            else:
                field = "pid" if args[1] == "pidof" else "stat" if args[-1].endswith("/stat") else "boot"
                step = phase + "-" + field
            diagnostic["step"] = step
        try:
            return read(*args)
        except (OSError, ValueError, subprocess.SubprocessError):
            if diagnostic is not None and args[0] == "exec-out":
                diagnostic["journal_read_failed"] = True
            raise

    def finish(status):
        if diagnostic is not None:
            diagnostic["status"] = status

    try:
        identity = _identity(checked, package)
        data = checked("logcat", "-b", "main", "-d", "-v", "threadtime",
                    "--pid=" + identity[0].decode("ascii"), "BLACK:I", "*:S")
        if len(data) > MAX_BYTES:
            finish("logcat-over-budget")
            return None
        room_rows = _room_rows(checked, package) if include_room_journal else ()
        phase = "after"
        if _identity(checked, package) != identity:
            finish("identity-changed")
            return None
        rows = tuple(line for line in data.splitlines()
                     if (m := ROW.fullmatch(line)) and m[1] == identity[0])
        if diagnostic is not None:
            diagnostic.update(step="rows", native=bool(rows))
            if include_room_journal:
                diagnostic["journal"] = bool(room_rows)
        finish("observed" if rows or room_rows else "no-rows")
        return Snapshot(identity, rows, room_rows) if rows or room_rows else None
    except subprocess.TimeoutExpired:
        finish("timeout")
        return None
    except subprocess.CalledProcessError as exc:
        finish("nonzero")
        if diagnostic is not None and type(exc.returncode) is int and -127 <= exc.returncode <= 255:
            diagnostic["adb_exit"] = exc.returncode
        return None
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        finish("invalid" if isinstance(exc, ValueError) else "read-error")
        return None


def _unavailable(reason):
    return {"status": reason, "reports": [], "report_count": 0}


def _native_delta(before, after):
    if before is None or after is None or not before.rows or not after.rows:
        return "snapshot_unavailable", ()
    if before.identity != after.identity:
        return "process_changed", ()
    # Require the exact, unique final up-to-four rows from the pre-Start
    # snapshot in the final snapshot. If ring rotation loses the anchor or
    # duplicate anchors are ambiguous, never use a guessed time cut.
    anchor = before.rows[-4:]
    if not anchor:
        return "anchor_unavailable", ()
    positions = [i for i in range(len(after.rows) - len(anchor) + 1)
                 if after.rows[i:i + len(anchor)] == anchor]
    if len(positions) != 1:
        return "anchor_unavailable", ()
    return None, after.rows[positions[0] + len(anchor):]


STAGE_OPEN = re.compile(rb"BO_STAGE_OPEN_DIAG_R([1-5])_C([0-7])_W([0-7])_B([0-4])_E([01])(?:_G([0-5]))?")
STAGE_DISC = re.compile(rb"BO_STAGE_DISC_T([01])_O([0-3])")


RESOURCE_OPEN = re.compile(rb"BO_STAGE_RESOURCE_OPEN_LEVEL_(0[01345678])_TYPE_([01])_NOT_SCENE")


def resource_open_hint(before, after):
    # The separate kernel success markers aren't deduplicated by elapsed
    # bucket. Never export a folder or infer freshness/READY from them.
    error, rows = _native_delta(before, after)
    if error:
        return error
    folder = None
    mask = count = 0
    for row in rows:
        match = ROW.fullmatch(row)
        if not match or match[1] != after.identity[0]:
            return "invalid_snapshot"
        payload = report_payload(match[2])
        if not payload.startswith(b"BO_STAGE_RESOURCE_OPEN"):
            continue
        marker = RESOURCE_OPEN.fullmatch(payload)
        if not marker or count >= 16:
            return "invalid-resource-trace"
        if folder is not None and folder != marker[1]:
            return "mixed-folders"
        folder = marker[1]
        count += 1
        mask |= 1 << int(marker[2])
    return ("no-marker", "level-only", "unit-only", "both-types-same-folder")[mask]


def valid_stage_open(route, category, reason, bucket, episode):
    # Mirror level_file_open_contract.hpp. Elapsed time is measured from
    # collection start, so a >15 s gap within the 45 s limit requires B3.
    if not episode and bucket:
        return False
    if route >= 4 or category == 0:
        return category == reason == 0
    if category >= 4:
        return category <= 7 and reason == 6 and bucket == 3 and episode == 1
    if category != 1:
        return reason == 2
    if reason == 3:
        return True  # no episode or episode present but not armed
    if not episode:
        return False
    if reason in (1, 7):
        return bucket in (1, 2, 3)
    if reason == 4:
        return bucket != 4  # rollback can still be later than collection start
    return (reason == 5 and bucket == 4) or (reason == 6 and bucket == 3)


def summarize_stage_opens(before, after):
    # Bounded, deduplicated transitions; never infer a pair from event counts.
    error, rows = _native_delta(before, after)
    if error:
        return {"status": error}
    reasons = ("other", "accepted", "unclassified", "unarmed", "clock-rollback",
               "episode-timeout", "open-gap-timeout", "duplicate")
    disc_count = 0
    events = []
    total = 0
    for row in rows:
        match = ROW.fullmatch(row)
        if not match or match[1] != after.identity[0]:
            return {"status": "invalid_snapshot"}
        payload = report_payload(match[2])
        if payload.startswith(b"BO_STAGE_DISC"):
            disc = STAGE_DISC.fullmatch(payload)
            if not disc or disc_count >= 8:
                return {"status": "invalid_open_trace"}
            disc_count += 1
            events.append({"event": "disc-outcome", "resource": ("level", "unit")[int(disc[1])],
                           "outcome": ("success", "missing", "denied", "directory")[int(disc[2])]})
            continue
        if not payload.startswith(b"BO_STAGE_OPEN_DIAG"):
            continue
        parsed = STAGE_OPEN.fullmatch(payload)
        if not parsed or total >= 32:
            return {"status": "invalid_open_trace"}
        total += 1
        route, category, reason, bucket, episode = map(int, parsed.groups()[:5])
        overrun = parsed[6]
        if overrun is not None and (route > 3 or (overrun != b"0") != (reason == 6)
                                    or (reason == 6 and category < 4)):
            return {"status": "invalid_open_trace"}
        if not valid_stage_open(route, category, reason, bucket, episode):
            return {"status": "invalid_open_trace"}
        if route >= 4 or category:
            events.append({"event": "launch" if route == 4 else "stream" if route == 5 else reasons[reason],
                           "elapsed_bucket": bucket, "episode": bool(episode)})
            if category >= 4:
                events[-1].update(late_resource=("level", "unit")[category & 1],
                                  complements_same_folder=category >= 6)
                if overrun is not None:
                    events[-1]["overrun_seconds"] = ("0-1", "1-3", "3-5", "5-10", "10+")[int(overrun)-1]
    return {"status": "observed" if events else "no_stage_open_marker", "events": events}


LOOSE_KEY = re.compile(rb"input_native_loose category=(96|108|66) down=([01])")
MERGED_PAD = re.compile(rb"input_merged_original_pad_poll0 a=([01]) start=([01]) neutral=([01])")


def preview_target_interval(before, after):
    """Independent aggregate counts. Frame reset may reorder draw/front reports."""
    error, rows = _native_delta(before, after)
    if error:
        return {"status": error}
    allowed = {f"{site}_{kind}" for site in ("DRAW", "FRONT")
               for kind in ("EXACT", "MISS", "REVERSED")}
    allowed.update("DEPTH_"+kind for kind in (
        "FAR_BLOCKED", "FAR_VISIBLE", "FAR_MIXED", "INCONSISTENT", "NO_BASE", "UNAVAILABLE", "UNSUPPORTED"))
    allowed.update(("BASE_VISIBLE", "BASE_MIXED"))
    allowed.update(("ZERO_INVERSE_HIT", "ZERO_BOTH_EMPTY"))
    allowed.update(("PRIOR_DRAW", "PRIOR_NONE", "LATER_DRAW", "LATER_CLEAR", "LATER_NONE"))
    allowed.update(("BANDS_DARK", "BANDS_TEXTURED", "BANDS_LOW_DETAIL"))
    allowed.update(("TARGET_SAME", "TARGET_OTHER", "TARGET_SKIPPED", "COPY_UNAVAILABLE", "LAYER_COMPOSED", "CACHE_REUSED",
                    "DISPLAY_0", "DISPLAY_1", "DISPLAY_2", "DISPLAY_3"))
    counts = {}
    for row in rows:
        match = ROW.fullmatch(row)
        if not match or match[1] != after.identity[0]:
            return {"status": "invalid_snapshot"}
        payload = report_payload(match[2])
        if not payload.startswith(b"BO_PREVIEW_"):
            continue
        key = payload[len(b"BO_PREVIEW_"):].decode("ascii", "replace")
        if key not in allowed:
            return {"status": "invalid-preview-trace"}
        counts[key] = counts.get(key, 0) + 1
    if counts.get("CACHE_REUSED", 0) > 1:
        return {"status": "invalid-preview-trace"}
    for prefix in ("DRAW_", "FRONT_", "TARGET_", "DISPLAY_", "COPY_", "LAYER_", "DEPTH_",
                   "BASE_", "ZERO_", "BANDS_", "PRIOR_", "LATER_"):
        if sum(n for k, n in counts.items() if k.startswith(prefix)) > (24 if prefix == "COPY_" else 12):
            return {"status": "invalid-preview-trace"}
    return {"status": "observed" if counts else "no-marker", "counts": counts}


def body_gpu_interval(before, after):
    """Delayed GPU results by log interval only. Never a presented-pixel test."""
    error, rows = _native_delta(before, after)
    if error:
        return {"status": error}
    labels = {key.encode(): key.lower() for key in
              ("REPLAY", "PASSED", "ZERO", "UNAVAILABLE", "UNUSED")}
    counts = dict.fromkeys(labels.values(), 0)
    for row in rows:
        match = ROW.fullmatch(row)
        if not match or match[1] != after.identity[0]:
            return {"status": "invalid_snapshot"}
        payload = report_payload(match[2])
        if not payload.startswith(b"BO_BODY_GPU"):
            continue
        key = labels.get(payload[len(b"BO_BODY_GPU_"):]) if payload.startswith(b"BO_BODY_GPU_") else None
        if key is None:
            return {"status": "invalid-gpu-trace"}
        counts[key] += 1
    if counts["replay"] > 96 or sum(counts.values()) - counts["replay"] > 96:
        return {"status": "invalid-gpu-trace"}
    return dict(status="observed" if any(counts.values()) else "no-marker", **counts)


def eye_gap_interval(before, after):
    """Sampled wall-clock gaps on one engine thread; no cross-device timing."""
    if not isinstance(before, Snapshot) or not isinstance(after, Snapshot):
        return None
    error, rows = _native_delta(before, after)
    if error:
        return None
    masks = []
    for row in rows:
        match = ROW.fullmatch(row)
        if not match or match[1] != after.identity[0]:
            return None
        payload = report_payload(match[2])
        if payload.startswith(b"BO_EYE_GAP"):
            marker = re.fullmatch(rb"BO_EYE_GAP_S([1-9]|1[0-6])(?:_G([0-9]|1[0-6])"
                                  rb"(?:_W([0-8]|32)(?:_P([0-8])(?:_Q([0-9]|[12][0-9]|3[0-2])"
                                  rb"(?:_R([0-9]|1[0-6])(?:_V(0|[1-9][0-9]{0,5}))?)?)?)?)?)?", payload)
            if not marker or len(masks) >= 360:
                return None
            mask = int(marker[1])
            if marker[2] is None:
                masks.append(mask)
            elif int(marker[2]) and not mask & 4:
                return None
            else:
                grid = int(marker[2])
                if marker[3] is None:
                    masks.append([mask, grid])
                else:
                    wait = int(marker[3])
                    if (wait == 32 and not grid) or (0 < wait <= 8 and not grid & 4):
                        return None
                    event = [mask, grid, wait]
                    if marker[4] is not None:
                        present = int(marker[4])
                        if present and not grid & 8:
                            return None
                        event.append(present)
                        if marker[5] is not None:
                            queue = int(marker[5])
                            if queue and not present & 2:
                                return None
                            event.append(queue)
                            if marker[6] is not None:
                                replay = int(marker[6])
                                if replay and not queue & 8:
                                    return None
                                event.append(replay)
                                if marker[7] is not None:
                                    vulkan = int(marker[7])
                                    from world_windows import valid_vulkan_mask
                                    if not valid_vulkan_mask(vulkan) or (vulkan and not replay & 4):
                                        return None
                                    event.append(vulkan)
                    masks.append(event)
    return masks


def pair_present_interval(before, after):
    """Bucket presence and, when available, counts of Vulkan Present calls."""
    error, rows = _native_delta(before, after)
    if error:
        return {"status": error}
    masks = []
    sequence = None
    # The terminal report or a missing number can straddle the gesture
    # boundary. Carry only the last ordinal, never a pre-gesture mask.
    pattern = re.compile(rb"BO_PAIR_PRESENT_([1-9]|1[0-5])(?:_N([1-9][0-9]{0,2})"
                         rb"(?:_F([0-9]{1,4}(?:_[0-9]{1,4}){3}))?)?")
    frames = []
    counted = None
    def valid_counts(marker):
        if not marker[3]:
            return True
        values = marker[3].split(b"_")
        return (all(v == str(int(v)).encode() for v in values) and
                sum(1 << i for i, v in enumerate(values) if int(v)) == int(marker[1]))
    prior = False
    for row in reversed(before.rows):
        if b"BO_PAIR_PRESENT" not in row:
            continue
        match = ROW.fullmatch(row)
        if not match or match[1] != before.identity[0]:
            return {"status": "invalid_snapshot"}
        payload = report_payload(match[2])
        if not payload.startswith(b"BO_PAIR_PRESENT"):
            continue
        marker = pattern.fullmatch(payload)
        if not marker or not valid_counts(marker) or (marker[2] and int(marker[2]) > 360):
            return {"status": "invalid-present-trace"}
        counted = bool(marker[3])
        prior = True
        sequence = int(marker[2]) if marker[2] else None
        break
    for row in rows:
        match = ROW.fullmatch(row)
        if not match or match[1] != after.identity[0]:
            return {"status": "invalid_snapshot"}
        payload = report_payload(match[2])
        if not payload.startswith(b"BO_PAIR_PRESENT"):
            continue
        marker = pattern.fullmatch(payload)
        if not marker or ((prior or masks) and bool(marker[2]) != (sequence is not None)):
            return {"status": "invalid-present-trace"}
        if not valid_counts(marker) or (counted is not None and counted != bool(marker[3])):
            return {"status": "invalid-present-trace"}
        counted = bool(marker[3])
        if counted:
            frames.append(tuple(map(int, marker[3].split(b"_"))))
        if marker[2]:
            number = int(marker[2])
            if number > 360:
                return {"status": "invalid-present-trace"}
            if sequence is not None and number != sequence + 1:
                return {"status": "present-sequence-gap"}
            sequence = number
        elif len(masks) >= 180:
            return {"status": "invalid-present-trace"}
        masks.append(int(marker[1]))
    if sequence == 360:
        return {"status": "present-budget-reached"}
    # The first bucket may include events from before the gesture.
    if len(masks) < 2:
        return {"status": "partial" if masks else "no-marker"}
    counts = {name: sum(bool(mask & bit) for mask in masks[1:])
              for bit, name in ((1, "no_request"), (2, "not_composed"),
                                (4, "composed"), (8, "no_swap_image"))}
    if frames:
        counts["present_calls"] = dict(zip(counts, map(sum, zip(*frames[1:]))))
    return dict(status="observed", buckets=len(masks)-1, **counts)


def touch_look_interval(before, after):
    # Separate budgets per event. Counts are not one-to-one with gestures:
    # finger-down assigns Look, while TakeMouse drains accumulated deltas.
    error, rows = _native_delta(before, after)
    if error:
        return {"status": error}
    counts = [0]*4
    retained = [0]*4
    stick_total = stick_interval = 0
    # The native budget spans the entire process. Count each retained
    # record once, including those before the gesture, without attributing
    # earlier input to this interval. Ring rotation can hide older records.
    cut = len(after.rows) - len(rows)
    for index, row in enumerate(after.rows):
        match = ROW.fullmatch(row)
        if not match or match[1] != after.identity[0]:
            return {"status": "invalid_snapshot"}
        payload = report_payload(match[2])
        if payload.startswith(b"BO_GUEST_STICK"):
            if payload != b"BO_GUEST_STICK_RX" or stick_total >= 48:
                return {"status": "invalid-look-trace"}
            stick_total += 1
            stick_interval += int(index >= cut)
            continue
        if not payload.startswith(b"BO_TOUCH_LOOK"):
            continue
        event = re.fullmatch(rb"BO_TOUCH_LOOK_C([0-3])", payload)
        if not event or retained[int(event[1])] >= 48:
            return {"status": "invalid-look-trace"}
        category = int(event[1])
        retained[category] += 1
        if index >= cut:
            counts[category] += 1
    result = dict(status="observed" if any(counts) else "no-marker",
                  look_down=counts[0], stale=counts[1], inactive=counts[2], passed=counts[3])
    labels = ("look_down", "stale", "inactive", "passed")
    capped = [labels[i] for i, total in enumerate(retained) if total == 48]
    if stick_interval:
        result.update(status="observed", stick_rx=stick_interval)
    if stick_total == 48:
        capped.append("stick_rx")
    if capped:
        result["observed_caps"] = capped
        if not any(counts) and not stick_interval:
            result["status"] = "no-marker-cap-observed"
    return result


def summarize_confirm_interval(before, after):
    # Separate process-wide budgets in prepare_room_network.py. Merged A can
    # come from any input source. Do not infer delivery from neighboring rows.
    error, rows = _native_delta(before, after)
    if error:
        return {"status": error}
    loose = merged = downs = ups = a_on = neutral_after_a = 0
    pending_a = False
    for row in rows:
        match = ROW.fullmatch(row)
        if not match or match[1] != after.identity[0]:
            return {"status": "invalid_snapshot"}
        payload = report_payload(match[2])
        if payload.startswith(b"input_native_loose"):
            key = LOOSE_KEY.fullmatch(payload)
            if not key or loose >= 16:
                return {"status": "invalid_input_trace"}
            loose += 1
            if key[1] == b"96":
                downs += int(key[2] == b"1")
                ups += int(key[2] == b"0")
        elif payload.startswith(b"input_merged_original_pad_poll0"):
            pad = MERGED_PAD.fullmatch(payload)
            if not pad or merged >= 32:
                return {"status": "invalid_input_trace"}
            a, start, neutral = map(int, pad.groups())
            if neutral != int(not (a or start)):
                return {"status": "invalid_input_trace"}
            merged += 1
            if a:
                a_on += 1
                pending_a = True
            elif neutral and pending_a:
                neutral_after_a += 1
                pending_a = False
    return {"status": "observed" if loose or merged else "no_input_marker",
            "loose_a_down": downs, "loose_a_up": ups,
            "merged_a_reports": a_on, "merged_neutral_after_a": neutral_after_a}


FILM = re.compile(rb"original_skip_video stage=([01]) pressed=([01]) skipoption=[01] "
                  rb"background=([01]) state=([012]) intro=([01])")


def summarize_film_interval(before, after, *, include_last=False):
    # observe_skip_video logs at most 32 changed states per process.
    # Stage 1 passed the background/state filter. Presses can be unrelated
    # to lab input and do not prove a film stopped or a mission loaded.
    error, rows = _native_delta(before, after)
    if error:
        return {"status": error}
    total = eligible = pressed = 0
    last_active = False
    launch_seen = eligible_after_launch = False
    transitions = []
    samples = []
    pacing = []
    timing_counts = {}
    bink_counts = {}
    bink_tail = []
    previous_bink_playing = False
    previous_mixer_playing = False
    mixer_counts = {}
    stream_counts = {}
    stream_tail = []
    previous_unpaused = False
    previous_stream_playing = False
    change_counts = {}
    change_tail = []
    previous_instrumented = False
    scope_counts, scope_tail = {}, []
    previous_scope = False
    bindings = None
    source_counts, source_tail = {}, []
    previous_source = False
    blank_counts, blank_tail = {}, []
    previous_blank = False
    draw_counts, draw_tail = {}, []
    previous_draw = False
    sample_count = 0
    launches = continuous_playing = 0
    last_sample_paced = False
    for row in rows:
        match = ROW.fullmatch(row)
        if not match or match[1] != after.identity[0]:
            return {"status": "invalid_snapshot"}
        payload = report_payload(match[2])
        if include_last:
            event = STAGE_OPEN.fullmatch(payload)
            if event and event[1] == b"4" and event[5] == b"1" and event[6] is None:
                samples.clear()
                pacing.clear()
                timing_counts.clear()
                bink_counts.clear()
                bink_tail.clear()
                previous_bink_playing = False
                previous_mixer_playing = False
                mixer_counts.clear()
                stream_counts.clear()
                stream_tail.clear()
                previous_unpaused = False
                previous_stream_playing = False
                change_counts.clear()
                change_tail.clear()
                previous_instrumented = False
                scope_counts.clear()
                scope_tail.clear()
                previous_scope = False
                source_counts.clear()
                source_tail.clear()
                previous_source = False
                blank_counts.clear()
                blank_tail.clear()
                previous_blank = False
                draw_counts.clear()
                draw_tail.clear()
                previous_draw = False
                launches += 1
                continuous_playing = 0
                last_sample_paced = False
                transitions.append("launch")
                launch_seen = True
                eligible_after_launch = False
            if payload.startswith(b"BO_FILM_SAMPLE"):
                pulse = re.fullmatch(rb"BO_FILM_SAMPLE_C([0-5])(?:_V([0-3])_F([0-2])_T([0-2])"
                                     rb"(?:_M([0-4])(?:_B([0-9]|1[0-5])(?:_A([0-7])(?:_S([0-9]|1[0-5])"
                                     rb"(?:_D([0-7])(?:_I([0-9]|1[0-5])(?:_H([0-3])_J([0-3])"
                                     rb"(?:_K([0-9]|1[0-5])(?:_L([0-9]|1[0-5]))?)?)?)?)?)?)?)?)?)?", payload)
                if not pulse or sample_count >= 180:
                    return {"status": "invalid_film_trace"}
                sample_count += 1
                if pulse[11] is not None:
                    current = int(pulse[11])
                    if bindings is not None and bindings != current:
                        return {"status": "invalid_film_trace"}
                    # HAS is constant for the process. An incomplete binding
                    # also invalidates earlier legacy samples in this interval.
                    if bindings is None and current != 3:
                        bink_counts.clear()
                        bink_tail.clear()
                        scope_counts.clear()
                        scope_tail.clear()
                    bindings = current
                if pulse[5] not in (None, b"0") and pulse[1] in (b"1", b"2", b"5"):
                    return {"status": "invalid_film_trace"}
                # The emitting prefilter includes the current callback in D.
                outside_playing = pulse[9] is not None and bool(int(pulse[9]) & 2)
                if pulse[9] is not None and pulse[1] != b"4" and not outside_playing:
                    return {"status": "invalid_film_trace"}
                if launch_seen:
                    # Instantaneous stock assignments, not playback progress.
                    if pulse[1] == b"4" and pulse[5] is not None:
                        key = ("no-write", "neither-in-unit-range", "length-only-in-unit-range",
                               "step-only-in-unit-range", "both-in-unit-range")[int(pulse[5])]
                        timing_counts[key] = timing_counts.get(key, 0) + 1
                    # First interval may straddle the launch. Never credit
                    # pre-launch vertical blanks to the new episode.
                    last_sample_paced = bool(samples) and pulse[2] is not None
                    # Keep order only across adjacent unpaused, instrumented
                    # samples. Mixed holds and returns have no internal order.
                    unpaused = pulse[1] == b"4" and pulse[3] == b"0"
                    playing = pulse[6] is not None and unpaused
                    # Missing SDK symbols use placeholder addresses. Zero masks
                    # cannot measure decoder silence without both bindings.
                    covered = playing and bindings in (None, 3)
                    adjacent_bink = covered and previous_bink_playing
                    if adjacent_bink:
                        bink_tail.append(int(pulse[6]))
                    else:
                        bink_tail.clear()
                    previous_bink_playing = covered
                    # Only compare adjacent instrumented, unpaused samples.
                    # The SDL mixer serves the entire game, including menus.
                    mixer_playing = playing and pulse[7] is not None
                    if mixer_playing and previous_mixer_playing:
                        mask = int(pulse[7])
                        for key, bit in (("render-return", 1), ("put-ok", 2), ("put-failed", 4)):
                            mixer_counts[key] = mixer_counts.get(key, 0) + int(bool(mask & bit))
                        key = "activity" if mask else "no-activity"
                        mixer_counts[key] = mixer_counts.get(key, 0) + 1
                    previous_mixer_playing = mixer_playing
                    # Different streams can contribute to the same interval.
                    # Queue and completion bits do not identify a movie packet.
                    stream_playing = mixer_playing and pulse[8] is not None
                    if stream_playing and previous_stream_playing:
                        mask = int(pulse[8])
                        stream_tail.append(mask)
                        for key, bit in (("queued", 1), ("completed", 2),
                                         ("flush-call", 4), ("pause-call", 8)):
                            stream_counts[key] = stream_counts.get(key, 0) + int(bool(mask & bit))
                        key = ("neither", "queue-only", "complete-only", "both")[mask & 3]
                        stream_counts[key] = stream_counts.get(key, 0) + 1
                    else:
                        stream_tail.clear()
                    previous_stream_playing = stream_playing
                    instrumented = stream_playing and pulse[9] is not None
                    if instrumented and previous_instrumented:
                        mask = int(pulse[9])
                        change_tail.append(mask)
                        for key, bit in (("index-change", 1), ("outside-playing", 2), ("press", 4)):
                            change_counts[key] = change_counts.get(key, 0) + int(bool(mask & bit))
                        key = "changed" if mask else "unchanged"
                        change_counts[key] = change_counts.get(key, 0) + 1
                    else:
                        change_tail.clear()
                    previous_instrumented = instrumented
                    # Occupancy is instantaneous. Repeated bits cannot establish
                    # that the same call persisted across samples.
                    scoped = covered and pulse[10] is not None
                    if previous_scope and scoped:
                        mask = int(pulse[10])
                        scope_tail.append(mask)
                        for key, bit in (("do-entry", 1), ("next-entry", 2),
                                         ("inside-do", 4), ("inside-next", 8)):
                            scope_counts[key] = scope_counts.get(key, 0) + int(bool(mask & bit))
                        key = "silent-no-scope" if not mask and pulse[6] == b"0" else "observed"
                        scope_counts[key] = scope_counts.get(key, 0) + 1
                    else:
                        scope_tail.clear()
                    previous_scope = scoped
                    sourced = unpaused and pulse[12] is not None
                    if previous_source and sourced:
                        mask = int(pulse[12])
                        source_tail.append(mask)
                        for key, bit in (("changed", 1), ("missing", 2)):
                            source_counts[key] = source_counts.get(key, 0) + int(bool(mask & bit))
                        source_counts["intervals"] = source_counts.get("intervals", 0) + 1
                    else:
                        source_tail.clear()
                    previous_source = sourced
                    # Entry and return can straddle an interval boundary.
                    blank = unpaused and pulse[13] is not None
                    if previous_blank and blank:
                        mask = int(pulse[13])
                        blank_tail.append(mask)
                        for key, bit in (("unit-step", 1), ("nonunit-step", 2),
                                         ("callback-entry", 4), ("callback-return", 8)):
                            blank_counts[key] = blank_counts.get(key, 0) + int(bool(mask & bit))
                        blank_counts["intervals"] = blank_counts.get("intervals", 0) + 1
                    else:
                        blank_tail.clear()
                    previous_blank = blank
                    # Process-wide activity, independent of SDK Bink bindings.
                    draw = unpaused and pulse[14] is not None
                    if previous_draw and draw:
                        mask = int(pulse[14])
                        draw_tail.append(mask)
                        for key, bit in (("shown-entry", 1), ("shown-return", 2),
                                         ("shown-quads", 4), ("menu-entry", 8)):
                            draw_counts[key] = draw_counts.get(key, 0) + int(bool(mask & bit))
                        draw_counts["intervals"] = draw_counts.get("intervals", 0) + 1
                    else:
                        draw_tail.clear()
                    previous_draw = draw
                    if previous_unpaused and unpaused:
                        # Keep the endpoint diagnostics, but don't credit a
                        # known interruption toward extra journal observation.
                        continuous_playing = 0 if outside_playing else continuous_playing + 1
                        if adjacent_bink:
                            mask = int(pulse[6])
                            for key, bit in (("wait-held", 1), ("decode-return", 2),
                                             ("next-held", 4), ("next-return", 8)):
                                bink_counts[key] = bink_counts.get(key, 0) + int(bool(mask & bit))
                            key = "activity" if mask else "silent"
                            bink_counts[key] = bink_counts.get(key, 0) + 1
                    else:
                        continuous_playing = 0
                    previous_unpaused = unpaused
                    if last_sample_paced:
                        pacing.append(dict(
                            vblank=("baseline", "none", "1-449", "450+")[int(pulse[2])],
                            focus=("no-pause-seen", "pause-transition", "paused")[int(pulse[3])],
                            callbacks=("1-14", "15-149", "150+")[int(pulse[4])]))
                    samples.append(("background", "initializing", "early", "in-range",
                                    "playing-state", "past-playing")[int(pulse[1])])
        if not payload.startswith(b"original_skip_video"):
            continue
        parsed = FILM.fullmatch(payload)
        if not parsed or total >= 32:
            return {"status": "invalid_film_trace"}
        stage, down, background, state, intro = map(int, parsed.groups())
        if (stage and (background or state != 2)) or (not stage and intro):
            return {"status": "invalid_film_trace"}
        total += 1
        eligible += stage
        pressed += stage * down
        if include_last:
            category = ("background" if background else "inactive" if state == 0 else
                        "initializing" if state == 1 else "eligible" if stage else "prefilter")
            transitions.append(category + ("-pressed" if down else ""))
        last_active = not background and state == 2 and not down
        if not last_active:
            eligible_after_launch = False
        elif stage and launch_seen:
            eligible_after_launch = True
    return {"status": "observed" if total else "no_film_marker",
            "reports": total, "eligible_reports": eligible, "eligible_press_reports": pressed,
            **({"last_active": last_active, "eligible_after_launch": eligible_after_launch,
                "transition_tail": transitions[-12:], "post_launch_samples": len(samples),
                "sample_tail": samples[-8:], "pacing_tail": pacing[-8:],
                "launches": launches, "continuous_playing": continuous_playing,
                "playing_timing_counts": timing_counts,
                "playing_bink_intervals": bink_counts,
                "playing_bink_mask_tail": bink_tail[-8:],
                **({"bink_binding_mask": bindings} if bindings is not None else {}),
                **({"playing_vblank_intervals": blank_counts,
                    "playing_vblank_mask_tail": blank_tail[-8:]} if blank_counts else {}),
                **({"playing_draw_intervals": draw_counts,
                    "playing_draw_mask_tail": draw_tail[-8:]} if draw_counts else {}),
                **({"playing_source_intervals": source_counts,
                    "playing_source_mask_tail": source_tail[-8:]} if source_counts else {}),
                **({"playing_bink_scope_intervals": scope_counts,
                    "playing_bink_scope_tail": scope_tail[-8:]} if scope_counts else {}),
                "playing_mixer_intervals": mixer_counts,
                "playing_stream_intervals": stream_counts,
                "playing_stream_mask_tail": stream_tail[-8:],
                **({"playing_callback_intervals": change_counts,
                    "playing_callback_mask_tail": change_tail[-8:]} if change_counts else {}),
                "last_sample_paced": last_sample_paced} if include_last else {})}


def released_movie_confirm(first, after):
    # Separate anchors immediately before the first lab press. Never use
    # earlier menu inputs or rely on ordering between the two input threads.
    report = summarize_confirm_interval(first, after)
    if (report.get("status") != "observed" or report["loose_a_down"] != 1
            or report["loose_a_up"] != 1 or report["merged_a_reports"] != 1
            or report["merged_neutral_after_a"] != 1):
        return False
    error, rows = _native_delta(first, after)
    if error:
        return False
    edges = []
    for row in rows:
        payload = report_payload(ROW.fullmatch(row)[2])
        key = LOOSE_KEY.fullmatch(payload)
        if key:
            if key[1] != b"96":
                return False
            edges.append(key[2])
        pad = MERGED_PAD.fullmatch(payload)
        if pad and pad[2] == b"1":
            return False
    return edges == [b"1", b"0"]


def second_movie_check(before, after, role, first):
    # Reports are transition-only. Require independent screen classification
    # at the caller; journal evidence alone does not establish a current film.
    story = summarize_story_interval(before, after, role)
    if (story.get("status") != "observed" or story["observedChecklist"] != ["prepare"]
            or "local-scene-revoked" in story["diagnostics"]
            or not {"difficulty-normal", "menu-confirm"}.issubset(story["diagnostics"])):
        return "story-unconfirmed"
    opens = summarize_stage_opens(before, after)
    if (opens.get("status") != "observed" or len(opens["events"]) != 1
            or opens["events"][0]["event"] != "launch" or not opens["events"][0]["episode"]):
        return "launch-only-unconfirmed"
    # The kernel success marker precedes its deduplicated diagnostic.
    # Even one direct open vetoes another A press during stage loading.
    if resource_open_hint(before, after) != "no-marker":
        return "resource-open-or-invalid"
    film = summarize_film_interval(before, after, include_last=True)
    if (film.get("status") != "observed" or not film["eligible_reports"]
            or film["eligible_press_reports"] or not film["last_active"]
            or not film["eligible_after_launch"] or film["reports"] >= 32):
        return "film-unconfirmed"
    if not released_movie_confirm(first, after):
        return "release-unconfirmed"
    return "eligible"


def summarize_interval(before, after):
    error, rows = _native_delta(before, after)
    if error:
        return _unavailable(error)
    counts = {}
    total = 0
    for row in rows:
        m = ROW.fullmatch(row)
        if not m or m[1] != after.identity[0]:
            return _unavailable("invalid_snapshot")
        msg = report_payload(m[2])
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

def summarize_gate_interval(before, after):
    """Independent capped gate-mask observations; no current-ready inference."""
    error, rows = _native_delta(before, after)
    if error:
        return _unavailable(error)
    counts = {}
    total = 0
    for row in rows:
        m = ROW.fullmatch(row)
        if not m or m[1] != after.identity[0]:
            return _unavailable("invalid_snapshot")
        msg = report_payload(m[2])
        if not msg.startswith(GATE_MARKER):
            continue
        parsed = GATE.fullmatch(msg)
        if not parsed:
            return _unavailable("invalid_marker")
        mask = int(parsed[1])
        if mask >= (1 << len(GATE_PREDICATES)):
            return _unavailable("invalid_marker")
        total += 1
        if total > MAX_REPORTS:
            return _unavailable("marker_limit_exceeded")
        counts[mask] = counts.get(mask, 0) + 1
    # Sorted categories, NOT a trajectory. A lifetime change-only cap can
    # hide later reports; a true/false bit is only that sampled predicate.
    return {
        "status": "observed" if total else "no_scene_gate_marker_observed",
        "reports": [
            {"mask": mask,
             "predicates_true": [name for i, name in enumerate(GATE_PREDICATES)
                                 if mask & (1 << i)],
             "predicates_false": [name for i, name in enumerate(GATE_PREDICATES)
                                  if not mask & (1 << i)],
             "count": n}
            for mask, n in sorted(counts.items())
        ],
        "report_count": total,
    }


def summarize_gate_pair(host_before, host_after, guest_before, guest_after):
    return {
        "scope": "observed_capped_gate_predicates_not_current_readiness_or_causality",
        "host": summarize_gate_interval(host_before, host_after),
        "guest": summarize_gate_interval(guest_before, guest_after),
        "shared_gameplay_verified": False,
    }


# Source-backed RoomTls / RoomDiagnostics codes. This is a checklist, not a
# forced total order: peer READY can precede host local READY; guest COMMIT
# may be journaled before the sender worker records READY_SENT.
STORY_STEPS = {
    "host": (
        ("prepare", b"STORY_HOST_PREPARED"),
        ("local-scene-qualified", b"ORIGINAL_LOCAL_RUNNING_SCENE_QUALIFIED"),
        ("local-ready", b"STORY_HOST_SCENE_READY"),
        ("peer-ready", b"STORY_HOST_PEER_READY"),
        ("commit", b"STORY_HOST_COMMITTED"),
    ),
    "guest": (
        ("prepare", b"STORY_GUEST_PREPARED"),
        ("local-scene-qualified", b"ORIGINAL_LOCAL_RUNNING_SCENE_QUALIFIED"),
        ("ready-queued", b"STORY_GUEST_READY_QUEUED"),
        ("ready-sent", b"STORY_GUEST_READY_SENT"),
        ("commit", b"STORY_GUEST_COMMITTED"),
    ),
}
STORY_RESETS = frozenset({
    b"APP_ACTIVITY_STARTED", b"SESSION_STOPPED", b"SESSION_CONNECTING",
    b"STORY_HOST_ABORTED", b"STORY_GUEST_ABORTED",
    b"STORY_GUEST_ROSTER_INVALIDATED", b"ROOM_LEFT", b"ROOM_DISCONNECTED",
    b"STORY_ABORTED",
})
STORY_DIAGNOSTICS = (
    ("recent-clip-sample-unknown", b"PAIR_CLIP_SAMPLE_UNKNOWN"),
    ("recent-clip-sample-outside", b"PAIR_CLIP_SAMPLE_OUTSIDE"),
    ("recent-clip-sample-behind", b"PAIR_CLIP_SAMPLE_BEHIND"),
    ("recent-clip-sample-off-left", b"PAIR_CLIP_SAMPLE_OFF_LEFT"),
    ("recent-clip-sample-off-right", b"PAIR_CLIP_SAMPLE_OFF_RIGHT"),
    ("recent-clip-sample-off-below", b"PAIR_CLIP_SAMPLE_OFF_BELOW"),
    ("recent-clip-sample-off-above", b"PAIR_CLIP_SAMPLE_OFF_ABOVE"),
    ("recent-clip-sample-before-near", b"PAIR_CLIP_SAMPLE_BEFORE_NEAR"),
    ("recent-clip-sample-beyond-far", b"PAIR_CLIP_SAMPLE_BEYOND_FAR"),
    ("recent-clip-sample-inside", b"PAIR_CLIP_SAMPLE_INSIDE"),
    ("recent-clip-sample-eye", b"PAIR_CLIP_SAMPLE_EYE"),
    ("recent-clip-sample-depth", b"PAIR_CLIP_SAMPLE_DEPTH"),
    ("recent-clip-sample-horizontal", b"PAIR_CLIP_SAMPLE_HORIZONTAL"),
    ("recent-clip-sample-vertical", b"PAIR_CLIP_SAMPLE_VERTICAL"),
    ("recent-clip-sample-both-axes", b"PAIR_CLIP_SAMPLE_BOTH_AXES"),
    ("terminal-scope-invalid", b"ORIGINAL_TERMINAL_SCOPE_INVALID"),
    ("terminal-root-mismatch", b"ORIGINAL_TERMINAL_ROOT_MISMATCH"),
    ("terminal-pair-missing", b"ORIGINAL_TERMINAL_PAIR_MISSING"),
    ("terminal-pair-expired", b"ORIGINAL_TERMINAL_PAIR_EXPIRED"),
    ("recent-body-clip-unknown", b"ORIGINAL_PAIR_BODY_CLIP_UNKNOWN"),
    ("recent-body-clip-outside", b"ORIGINAL_PAIR_BODY_CLIP_OUTSIDE"),
    ("recent-body-clip-uncertain", b"ORIGINAL_PAIR_BODY_CLIP_UNCERTAIN"),
    ("recent-body-clip-inside", b"ORIGINAL_PAIR_BODY_CLIP_INSIDE"),
    ("recent-pair-4m", b"PAIR_FOUR_METRES"),
    ("recent-guest-heading-30", b"PAIR_GUEST_HEADING_CHANGE_30"),
    ("recent-guest-heading-90", b"PAIR_GUEST_HEADING_CHANGE_90"),
    ("recent-guest-heading-150", b"PAIR_GUEST_HEADING_CHANGE_150"),
    ("recent-pair-2m-neither-toward", b"PAIR_TWO_METRES_NEITHER_TOWARD"),
    ("recent-pair-2m-host-toward", b"PAIR_TWO_METRES_HOST_TOWARD"),
    ("recent-pair-2m-guest-toward", b"PAIR_TWO_METRES_GUEST_TOWARD"),
    ("recent-pair-2m-both-toward", b"PAIR_TWO_METRES_BOTH_TOWARD"),
    ("recent-pair-near", b"PAIR_RECENT_FEET_HORIZONTAL_NEAR"),
    ("recent-pair-apart", b"PAIR_RECENT_FEET_HORIZONTAL_APART"),
    ("recent-host-only-pose-delta", b"PAIR_RECENT_HOST_ONLY_POSE_DELTA"),
    ("recent-guest-only-pose-delta", b"PAIR_RECENT_GUEST_ONLY_POSE_DELTA"),
    ("host-reconciled-guest-feet", b"ORIGINAL_HOST_GUEST_FEET_RECONCILED_VISUAL_VALUES_ONLY"),
    ("host-received-input", b"FIRST_AUTHENTICATED_HUMAN_INPUT_ON_ORIGINAL_GAME_THREAD_NO_ACTOR"),
    ("guest-received-world", b"FIRST_AUTHENTICATED_HOST_WORLD_ON_ORIGINAL_GUEST_GAME_THREAD_NO_RENDERER"),
    ("terminal-published", b"ORIGINAL_TERMINAL_STAGE_PUBLISHED"),
    ("terminal-rejected", b"ORIGINAL_TERMINAL_STAGE_REJECTED"),
    ("dispatch-chain", b"ORIGINAL_STAGE_DISPATCH_CHAIN_OBSERVED"),
    ("difficulty-request", b"ORIGINAL_TWO_PHONE_AUTO_MENU_DIFFICULTY_PAGE_REQUESTED"),
    ("menu-confirm", b"ORIGINAL_TWO_PHONE_AUTO_MENU_CONFIRM_SENT"),
    ("difficulty-normal", b"ORIGINAL_LAUNCH_DIFFICULTY_NORMAL_NOT_MISSION"),
    ("first-stage-stream-hint", b"ORIGINAL_STREAM_LEVEL_0_STAGE_0_FOLDER_0_UNPROVEN"),
    ("first-folder-open-pair", b"ORIGINAL_LEVEL_0_TWO_FILES_OPEN_NOT_SCENE"),
    ("nonfrontend-stable", b"ORIGINAL_NON_FRONTEND_PLAYER_STABLE_UNVERIFIED_MISSION"),
    ("phase-qualified", b"ORIGINAL_CORE_PHASE_1C_RESOURCE_STREAM_STABLE_SOURCE_HINT_NOT_READY"),
    ("stream-core-match", b"ORIGINAL_CORE_LEVEL_STAGE_MATCH_STREAM_SOURCE_HINT_NOT_READY"),
    ("stream-core-conflict", b"ORIGINAL_CORE_LEVEL_STAGE_CONFLICT_STREAM_SOURCE_HINT_NOT_READY"),
    ("no-visual-donor", b"ORIGINAL_REMOTE_VISUAL_NO_SAFE_SOLDIER_DONOR_OR_BLANK_SLOT"),
    ("animation-missing", b"ORIGINAL_REMOTE_VISUAL_ORIGINAL_ANIMATION_FUNCTION_MISSING"),
    ("unsafe-model", b"ORIGINAL_REMOTE_VISUAL_SOLDIER_MODEL_RESOURCE_UNSAFE"),
    ("slot-rejected", b"ORIGINAL_REMOTE_VISUAL_SLOT_RECLAIMED_OR_CONSTRUCTOR_REJECTED"),
    ("draw-unavailable", b"ORIGINAL_REMOTE_VISUAL_DRAW_METHOD_UNAVAILABLE"),
    ("local-scene-revoked", b"ORIGINAL_LOCAL_RUNNING_SCENE_REVOKED"),
    ("stage-identity-cached", b"ORIGINAL_CORE_STREAM_STAGE_IDENTITY_CACHED_NOT_SCENE_READY"),
    ("guest-ready-queue-full", b"STORY_GUEST_READY_QUEUE_FULL"),
    ("guest-ready-send-failed", b"STORY_GUEST_READY_SEND_FAILED"),
    # Native 2145: at least one remote marker completed its draw/fence path.
    # Episode-deduplicated; not a pixel witness, chronology or ticket match.
    ("remote-human-render-submitted", b"ORIGINAL_REMOTE_HUMAN_MARKER_RENDER_SUBMITTED"),
    # Both local roles can observe original part depletion. This once-per-
    # process marker is neither a host-origin attestation nor a network event.
    ("local-prop-part-depletion-observed", b"ORIGINAL_AUTHORED_PROP_PART_DEPLETION_OBSERVED"),
)


# Existing value-channel and native readback events, scoped by room role.
# Presence does not correlate a sequence across peers or prove gameplay.
OBJECTIVE_DIAGNOSTICS = {
    "host": (
        ("objective-first-part-sent", b"OBJECTIVE_HOST_FIRST_PART_SENT"),
    ),
    "guest": (
        ("objective-source-unavailable", b"OBJECTIVE_GUEST_SOURCE_UNAVAILABLE_AT_READY"),
        ("objective-assembly-started", b"OBJECTIVE_GUEST_STARTED"),
        ("objective-assembly-completed", b"OBJECTIVE_GUEST_COMPLETED"),
        ("objective-assembly-rejected", b"OBJECTIVE_GUEST_REJECTED"),
        ("objective-activation-readback-verified", b"ORIGINAL_GUEST_OBJECTIVE_ACTIVATION_READBACK_VERIFIED"),
        ("objective-activation-readback-failed", b"ORIGINAL_GUEST_OBJECTIVE_ACTIVATION_READBACK_FAILED"),
        ("objective-completion-readback-verified", b"ORIGINAL_GUEST_SIMPLE_OBJECTIVE_COMPLETION_READBACK_VERIFIED"),
        ("objective-completion-readback-failed", b"ORIGINAL_GUEST_SIMPLE_OBJECTIVE_COMPLETION_READBACK_FAILED"),
    ),
}


# Existing original part producer/consumer events, NOT the private fixture
# milestones. A queued offer is not delivery; the general object inbox event
# is not part-specific. A matched prestate is explicitly read-only. The final
# two guest events are from the optional part adapter, not full world acceptance.
PROP_DIAGNOSTICS = {
    "host": (
        ("prop-offer-native-scope-rejected", b"ORIGINAL_HOST_PROP_OFFER_NATIVE_SCOPE_REJECTED"),
        ("prop-offer-jni-unavailable", b"ORIGINAL_HOST_PROP_OFFER_JNI_UNAVAILABLE"),
        ("prop-offer-room-rejected", b"ORIGINAL_HOST_PROP_OFFER_ROOM_REJECTED"),
        ("prop-offer-room-queued", b"ORIGINAL_HOST_PROP_OFFER_ROOM_QUEUED"),
    ),
    "guest": (
        ("host-object-inbox-observed", b"ORIGINAL_GUEST_HOST_OBJECT_EVENT_INBOX_NOT_NATIVE_DOOR_APPLIED"),
        ("host-part-identity-waiting", b"ORIGINAL_GUEST_HOST_PART_IDENTITY_WAITING"),
        ("host-part-prestate-differs", b"ORIGINAL_GUEST_HOST_PART_PRESTATE_DIFFERS"),
        ("host-part-prestate-matched-no-write", b"ORIGINAL_GUEST_HOST_PART_PRESTATE_MATCHED_NO_WRITE"),
        ("part-authority-check-rejected", b"ORIGINAL_GUEST_PART_AUTHORITY_CHECK_REJECTED"),
        ("part-apply-readback-verified", b"ORIGINAL_GUEST_PART_APPLY_READBACK_VERIFIED"),
        ("part-apply-quarantined", b"ORIGINAL_GUEST_PART_APPLY_QUARANTINED"),
    ),
}


# Host-only native precondition samples (2120..2127, 2152..2156).
# Multiple states may be observed over time. No actor creation is implied.
HOST_WORLD_DIAGNOSTICS = (
    ("host-world-source-gap-over-350ms", b"PAIR_HOST_WORLD_SOURCE_GAP_OVER_350MS"),
    ("host-queued-world-expired", b"HOST_QUEUED_WORLD_EXPIRED"),
)

HOST_ACTOR_DIAGNOSTICS = (
    ("resource-hints-none", b"HOST_RESOURCE_HINTS_0"),
    ("resource-hints-physics", b"HOST_RESOURCE_HINTS_1"),
    ("resource-hints-ai", b"HOST_RESOURCE_HINTS_2"),
    ("resource-hints-physics-ai", b"HOST_RESOURCE_HINTS_3"),
    ("resource-hints-body", b"HOST_RESOURCE_HINTS_4"),
    ("resource-hints-physics-body", b"HOST_RESOURCE_HINTS_5"),
    ("resource-hints-ai-body", b"HOST_RESOURCE_HINTS_6"),
    ("resource-hints-physics-ai-body", b"HOST_RESOURCE_HINTS_7"),
    ("recent-guest-move-intent", b"ORIGINAL_HOST_PAIR_FRESH_GUEST_MOVE_INTENT"),
    ("recent-guest-fire-intent", b"ORIGINAL_HOST_PAIR_FRESH_GUEST_FIRE_INTENT"),
    ("actor-no-source", b"ORIGINAL_HOST_EXTRA_ACTOR_GATE_NO_MATCHED_SOURCE"),
    ("actor-invalid-roster", b"ORIGINAL_HOST_EXTRA_ACTOR_GATE_BAD_AUTHENTICATED_ROSTER"),
    ("actor-missing-epoch", b"ORIGINAL_HOST_EXTRA_ACTOR_GATE_NO_COMMITTED_INPUT_EPOCH"),
    ("actor-input-not-fresh", b"ORIGINAL_HOST_EXTRA_ACTOR_GATE_MISSING_FRESH_HUMAN_INPUT"),
    ("actor-no-physics-capacity", b"ORIGINAL_HOST_EXTRA_ACTOR_GATE_NO_SAFE_PHYSICS_CAPACITY"),
    ("actor-no-ai-target-capacity", b"ORIGINAL_HOST_EXTRA_ACTOR_GATE_NO_SAFE_AI_TARGET_CAPACITY"),
    ("actor-no-body-capacity", b"ORIGINAL_HOST_EXTRA_ACTOR_GATE_NO_SOLDIER_BODY_CAPACITY"),
    ("actor-eligible-no-actor", b"ORIGINAL_HOST_EXTRA_ACTOR_GATE_SOURCE_ELIGIBLE_NO_GAMEPLAY_ACTOR"),
    ("control-unavailable", b"ORIGINAL_LOCAL_CONTROL_SHAPE_UNAVAILABLE"),
    ("control-owner-hold", b"ORIGINAL_LOCAL_CONTROL_OWNER_HOLD_OBSERVED"),
    ("control-scripted", b"ORIGINAL_LOCAL_CONTROL_SCRIPTED_SHAPE_OBSERVED"),
    ("control-no-source", b"ORIGINAL_LOCAL_CONTROL_NO_SOURCE_OBSERVED"),
    ("control-pad-shape-only", b"ORIGINAL_LOCAL_CONTROL_PAD_SHAPE_NO_INPUT_PROOF"),
)


GUEST_CONTROL_DIAGNOSTICS = (
    ("guest-world-receive-gap-over-350ms", b"PAIR_GUEST_WORLD_RECEIVE_GAP_OVER_350MS"),
    ("guest-world-unavailable", b"PAIR_GUEST_WORLD_UNAVAILABLE"),
    ("guest-world-expired-at-selection", b"PAIR_GUEST_WORLD_EXPIRED_AT_SELECTION"),
    ("guest-world-repeat-expiry", b"PAIR_GUEST_WORLD_REPEAT_EXPIRY"),
    ("guest-world-lost-during-pack", b"PAIR_GUEST_WORLD_LOST_DURING_PACK"),
    ("guest-world-advanced-during-pack", b"PAIR_GUEST_WORLD_ADVANCED_DURING_PACK"),
    ("guest-control-unavailable", b"GUEST_LOCAL_CONTROL_UNAVAILABLE"),
    ("guest-control-owner-hold", b"GUEST_LOCAL_CONTROL_OWNER_HOLD"),
    ("guest-control-scripted", b"GUEST_LOCAL_CONTROL_SCRIPTED"),
    ("guest-control-no-source", b"GUEST_LOCAL_CONTROL_NO_SOURCE"),
    ("guest-control-pad-shape-only", b"GUEST_LOCAL_CONTROL_PAD_SHAPE_ONLY"),
)


def paired_commit_order(codes, role):
    # Two-endpoint lab only. Use append order, never compare device clocks.
    # RoomTls records host readiness in either order before committing.
    # Guest READY_SENT can be logged after COMMIT by the output worker.
    steps = STORY_STEPS[role]
    if any(codes.count(code) != 1 for _, code in steps):
        return False
    pos = {key: codes.index(code) for key, code in steps}
    if role == "host":
        return (pos["prepare"] < pos["local-scene-qualified"] < pos["local-ready"] < pos["commit"]
                and pos["prepare"] < pos["peer-ready"] < pos["commit"])
    return (pos["prepare"] < pos["local-scene-qualified"] < pos["ready-queued"] < pos["commit"]
            and pos["ready-queued"] < pos["ready-sent"])


def motion_window_hints(codes, role):
    # RoomAppRooms aggregates five seconds of samples. Discard the first
    # window of EACH stream; it may include activity before this anchor.
    # Journal delivery may lag. No physical movement or causality is inferred.
    hints = []
    streams = [(b"ORIGINAL_LOCAL_POSE_WINDOW_", 7, "local-pose"),
               (b"ORIGINAL_HOST_TRUSTED_INPUT_WINDOW_" if role == "host" else
                b"ORIGINAL_GUEST_TLS_INPUT_WINDOW_", 31, "input")]
    for prefix, limit, label in streams:
        rows = [c[len(prefix):] for c in codes if c.startswith(prefix)]
        if len(rows) < 2 or any(not re.fullmatch(rb"0|[1-9][0-9]?", v) for v in rows):
            continue
        masks = list(map(int, rows))
        if any(m > limit or (m and not m & 1) or (not m and limit == 7) for m in masks):
            continue
        if any(m & 1 for m in masks[1:]):
            hints.append("recent-window-" + label + "-sampled")
        if any(m & 2 for m in masks[1:]):
            hints.append("recent-window-" + label + "-delta" if limit == 7 else
                         "recent-window-input-move")
        if limit == 31 and any(m & 8 for m in masks[1:]):
            hints.append("recent-window-input-fire")
    return hints


_CLIP_LABELS = {code: name[len("recent-clip-sample-"):]
                for name, code in STORY_DIAGNOSTICS if name.startswith("recent-clip-sample-")}


def clip_history(codes):
    # Journal order only. Preserve repeats and the cumulative count so that
    # the same old observation cannot be mistaken for a newly sampled frame.
    samples = []
    for code in codes:
        if code.startswith(b"PAIR_CLIP_SAMPLE_"):
            if code not in _CLIP_LABELS or len(samples) >= 360:
                return {"status": "invalid-clip-history"}
            samples.append(_CLIP_LABELS[code])
    return {"count": len(samples), "tail": samples[-6:]}


def summarize_story_interval(before, after, role):
    # Never borrow the other endpoint's journal or infer missing READY from
    # absence. The pre-Start anchor bounds observation, not event timestamps.
    steps = STORY_STEPS[role]
    if before is None or after is None or not before.room_rows or not after.room_rows:
        return {"status": "journal_unavailable"}
    if before.identity != after.identity:
        return {"status": "process_changed"}
    if any(not ROOM_ROW.fullmatch(row) for row in (*before.room_rows, *after.room_rows)):
        return {"status": "invalid_journal"}
    anchor = before.room_rows[-4:]
    positions = [i for i in range(len(after.room_rows) - len(anchor) + 1)
                 if after.room_rows[i:i + len(anchor)] == anchor]
    if len(positions) != 1:
        return {"status": "anchor_unavailable"}
    # Both snapshots start at byte zero of a single append-only segment.
    # A unique suffix alone can survive a deletion or hide a reset.
    boundary = len(before.room_rows)
    if after.room_rows[:boundary] != before.room_rows:
        return {"status": "journal_prefix_changed"}
    codes = [ROOM_ROW.fullmatch(row)[1] for row in after.room_rows[boundary:]]
    if b"ROOM_LOG_EVENTS_DROPPED" in codes or b"ROOM_AUTOMATIC_LOG_BUFFER_OVERFLOW" in codes:
        return {"status": "events_dropped"}
    if any(code in STORY_RESETS for code in codes) or codes.count(steps[0][1]) > 1:
        return {"status": "reset_or_multiple_attempts"}
    # Do not publish an assembled role progression from a mixed-role journal.
    other = "guest" if role == "host" else "host"
    if any(code in codes for name, code in STORY_STEPS[other]
           if name != "local-scene-qualified"):
        return {"status": "mixed_role_markers"}
    actor_checks = HOST_ACTOR_DIAGNOSTICS + HOST_WORLD_DIAGNOSTICS if role == "host" else GUEST_CONTROL_DIAGNOSTICS
    observed = [name for name, code in steps if code in codes]
    diagnostics = [name for name, code in (*STORY_DIAGNOSTICS, *actor_checks,
                                          *OBJECTIVE_DIAGNOSTICS[role],
                                          *PROP_DIAGNOSTICS[role])
                   if code in codes]
    diagnostics.extend(motion_window_hints(codes, role))
    pad = (b"ORIGINAL_LOCAL_CONTROL_PAD_SHAPE_NO_INPUT_PROOF" if role == "host"
           else b"GUEST_LOCAL_CONTROL_PAD_SHAPE_ONLY")
    prepare = steps[0][1]
    return {
        "status": "observed" if observed or diagnostics else "no_story_marker_observed",
        "clip_history": clip_history(codes),
        "observedChecklist": observed,
        "pairedCommitOrder": paired_commit_order(codes, role),
        "padAfterPrepare": prepare in codes and pad in codes[codes.index(prepare)+1:],
        "furthestChecklistEvidence": observed[-1] if observed else None,
        "firstUnobserved": next((name for name, code in steps if code not in codes), None),
        "diagnostics": diagnostics,
        "absenceProvesFailure": False,
    }


def summarize_story_pair(host_before, host_after, guest_before, guest_after):
    return {
        "scope": "role_specific_journal_delta_after_pre_start_anchor_not_chronology_or_acceptance",
        "host": summarize_story_interval(host_before, host_after, "host"),
        "guest": summarize_story_interval(guest_before, guest_after, "guest"),
        "shared_gameplay_verified": False,
    }
