# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Offline review of paired journal windows. Absence of a marker is inconclusive."""

MARKERS = {
    "host": {"host-world-source-gap-over-350ms": "source",
             "host-queued-world-expired": "queue"},
    "guest": {"guest-world-receive-gap-over-350ms": "receipt",
              "guest-world-repeat-expiry": "repeat",
              "guest-world-expired-at-selection": "selection",
              "guest-world-unavailable": "unavailable",
              "guest-world-lost-during-pack": "lost",
              "guest-world-advanced-during-pack": "advanced"},
}


REPLAY_PARTS = ("before-prior-replay", "prior-replay", "prior-inner-present",
                "after-prior-present", "replay-distributed")
VULKAN_PARTS = ("before-acquire", "acquire-image", "prepare-frame", "vulkan-submit",
                "submit-to-reset", "reset-frame", "after-reset", "vulkan-distributed",
                "reset-wait-value", "reset-queries", "reset-cleanup", "reset-distributed",
                "before-wait-api", "wait-fence", "wait-timeline", "after-wait-api",
                "wait-api-distributed", "no-wait-api", "completion-lock",
                "completion-poll", "completion-counter")


def valid_vulkan_mask(mask):
    phases = mask & 255
    reset, api, probe = (mask >> 8) & 15, (mask >> 12) & 63, mask >> 18
    if probe and not (api == 32 and 1 <= probe <= 4):
        return False
    if api and not (reset & 1 and (api in (16, 32) or (0 < api < 16 and api & 6 != 6))):
        return False
    return 0 <= mask <= 128 or (1 <= reset <= 8 and phases < 128 and bool(phases & 32))


def markers(window):
    if not isinstance(window, dict) or set(window) != set(MARKERS):
        return None
    result = []
    for role, codes in MARKERS.items():
        events = window[role]
        if not isinstance(events, list) or not all(isinstance(e, str) for e in events):
            return None
        result.extend(label for code, label in codes.items() if code in events)
    return result


def _window(group, key):
    # A null diagnostic group cannot provide evidence for any viewer.
    return group.get(key) if isinstance(group, dict) else None


def compare_windows(summary):
    gate = summary.get("motion_gate", {})
    rows = {}
    for role in MARKERS:
        baseline = gate.get("baseline_world_hints", {}).get(role, [])
        pairs = gate.get("baseline_pairs", {}).get(role, [])
        if len(baseline) != len(pairs) or len(pairs) > 3:
            raise ValueError("unmatched baseline windows")
        for index, window in enumerate(baseline, 1):
            rows[f"{role}-baseline-{index}"] = markers(window)
        if role in summary.get("movement_gestures_sent", []):
            rows[role + "-move"] = markers(_window(gate.get("movement_world_hints"), role))
    samples = summary.get("body_settle", {}).get("samples", [])
    if len(samples) > 3:
        raise ValueError("excess settling windows")
    for index, sample in enumerate(samples, 1):
        rows[f"settle-{index}"] = markers(_window(sample, "world_hints"))
    return rows


def compare_eye_gaps(summary):
    gate = summary.get("motion_gate", {})
    groups = {}
    for role in MARKERS:
        baselines = _window(gate.get("baseline_eye_gaps"), role)
        count = len(gate.get("baseline_pairs", {}).get(role, []))
        if baselines is not None and (not isinstance(baselines, list) or len(baselines) != count):
            raise ValueError("unmatched eye gap windows")
        for i in range(count):
            groups[f"{role}-baseline-{i+1}"] = baselines[i] if baselines else None
        groups[role+"-move"] = _window(gate.get("movement_eye_gaps"), role)
    for i, sample in enumerate(summary.get("body_settle", {}).get("samples", []), 1):
        groups[f"settle-{i}"] = _window(sample, "eye_gaps")

    def decode(events):
        if not isinstance(events, list) or len(events) > 360:
            return None
        labels = ("eye-to-return", "post", "between-updates", "entry-to-eye", "distributed")
        detail = ("before-grid", "original-grid", "mod-callback", "after-mod", "grid-distributed")
        result = []
        for event in events:
            mask, grid, wait, present, queue = event, None, None, None, None
            replay = vulkan = None
            if isinstance(event, list):
                if not 2 <= len(event) <= 7 or any(type(x) is not int for x in event):
                    return None
                mask, grid = event[:2]
                if len(event) >= 4:
                    present = event[3]
                    if not 0 <= present <= 8 or (present and not grid & 8):
                        return None
                    if len(event) >= 5:
                        queue = event[4]
                        if not 0 <= queue <= 32 or (queue and not present & 2):
                            return None
                        if len(event) >= 6:
                            replay = event[5]
                            if not 0 <= replay <= 16 or (replay and not queue & 8):
                                return None
                            if len(event) == 7:
                                vulkan = event[6]
                                if not valid_vulkan_mask(vulkan) or (vulkan and not replay & 4):
                                    return None
                if len(event) >= 3:
                    wait = event[2]
                    if wait == 32:
                        if not grid:
                            return None
                    elif not 0 <= wait <= 8 or (wait and not grid & 4):
                        return None
                if not 0 <= grid <= 16 or (grid and not mask & 4):
                    return None
            if type(mask) is not int or not 1 <= mask <= 16:
                return None
            row = [label for bit, label in enumerate(labels) if mask & (1 << bit)]
            if grid:
                row.extend(label for bit, label in enumerate(detail) if grid & (1 << bit))
            elif grid == 0 and mask & 4:
                row.append("grid-unresolved")
            if wait == 32:
                row.append("body-deferred")
            elif wait:
                parts = ("before-body-wait", "body-wait", "after-body-wait", "wait-distributed")
                row.extend(label for bit, label in enumerate(parts) if wait & (1 << bit))
            elif wait == 0 and grid & 4:
                row.append("wait-unresolved")
            if present:
                parts = ("before-present", "backend-present", "after-present", "present-distributed")
                row.extend(label for bit, label in enumerate(parts) if present & (1 << bit))
            elif present == 0 and grid & 8:
                row.append("present-unresolved")
            if queue:
                parts = ("before-submit", "batch-submit", "submit-to-wait", "prior-frame-wait",
                         "after-frame-wait", "queue-distributed")
                row.extend(label for bit, label in enumerate(parts) if queue & (1 << bit))
            elif queue == 0 and present & 2:
                row.append("queue-unresolved")
            if replay:
                row.extend(label for bit, label in enumerate(REPLAY_PARTS) if replay & (1 << bit))
            elif replay == 0 and queue & 8:
                row.append("replay-unresolved")
            if vulkan:
                row.extend(label for bit, label in enumerate(VULKAN_PARTS) if vulkan & (1 << bit))
            elif vulkan == 0 and replay & 4:
                row.append("vulkan-unresolved")
            result.append(row)
        return result

    return {key: {role: decode(_window(groups[key], role))
                  for role in MARKERS} for key in compare_windows(summary)}


def replay_counts(eye):
    """Count each Q8 sample once, keeping simultaneous R bits together."""
    totals = dict.fromkeys(MARKERS)
    segments = (*REPLAY_PARTS, "replay-unresolved", *VULKAN_PARTS, "vulkan-unresolved")
    for viewer in MARKERS:
        windows = [window[viewer] for window in eye.values()]
        if not windows or any(rows is None for rows in windows):
            continue
        counts = {"samples": 0, "prior_frame_wait": 0, "overlap": {}, "deferred_overlap": {}}
        for rows in windows:
            counts["samples"] += len(rows)
            for row in rows:
                if "prior-frame-wait" not in row:
                    continue
                counts["prior_frame_wait"] += 1
                label = "+".join(part for part in segments if part in row) or "not-instrumented"
                for key in ("overlap", "deferred_overlap"):
                    if key == "deferred_overlap" and "body-deferred" not in row:
                        continue
                    counts[key][label] = counts[key].get(label, 0) + 1
        if counts["samples"] <= 360:
            totals[viewer] = counts
    return totals


def vulkan_counts(replay):
    """Partition Q8/R4 waits once, including mixed R bits and the W32 subset."""
    def partition(groups):
        masks = {}
        for label, count in groups.items():
            parts = label.split("+")
            if "prior-inner-present" not in parts:
                continue
            phases = [part for part in parts if part in VULKAN_PARTS or part == "vulkan-unresolved"]
            key = "+".join(phases) or "not-instrumented"
            masks[key] = masks.get(key, 0) + count
        return {"r4": sum(masks.values()), "phases": masks}

    return {viewer: None if counts is None else {
        "all": partition(counts["overlap"]),
        "deferred": partition(counts["deferred_overlap"])}
        for viewer, counts in replay.items()}


def present_counts(report):
    """Keep complete call totals separate from bucket-presence counts."""
    names = ("no_request", "not_composed", "composed", "no_swap_image")
    if not isinstance(report, dict) or report.get("status") != "observed":
        return None
    buckets, calls = report.get("buckets"), report.get("present_calls")
    if (type(buckets) is not int or not 1 <= buckets < 360
            or not isinstance(calls, dict) or set(calls) != set(names)):
        return None
    for name in names:
        seen, count = report.get(name), calls[name]
        if (type(seen) is not int or type(count) is not int
                or not 0 <= seen <= buckets or not seen <= count <= 9999 * seen):
            return None
    if sum(report[name] for name in names) < buckets:
        return None
    return dict(calls, total=sum(calls.values()))


def compare_present(summary):
    # Baseline retries and settling samples each share one aggregate per
    # viewer. Do not duplicate it across captures or fill partial intervals.
    gate = summary.get("motion_gate", {})
    groups = {}
    for role in MARKERS:
        if role in summary.get("movement_gestures_sent", []):
            groups[role + "-baseline"] = _window(gate.get("baseline_present"), role)
            groups[role + "-move"] = _window(gate.get("present_windows"), role + "-move")
    settle = summary.get("body_settle", {})
    if settle.get("samples"):
        groups["settle"] = settle.get("settle_present", {})
    return {phase: {role: present_counts(_window(group, role)) for role in MARKERS}
            for phase, group in groups.items()}


def movement_requests(summary):
    """Compare both gestures only. Present calls cannot establish visible pixels."""
    totals = dict.fromkeys(MARKERS)
    if summary.get("movement_gestures_sent") != ["host", "guest"]:
        return totals
    gate = summary.get("motion_gate")
    for mover in MARKERS:
        result = _window(summary.get("body_pixel_hints"), mover)
        silhouettes = 0
        for viewer in MARKERS:
            capture = _window(gate, f"{mover}-move-{viewer}")
            label = _window(_window(capture, "after"), "idle_palette")
            if label not in (
                    "absent", "excessive-area", "edge-or-incomplete", "shape-mismatch", "silhouette"):
                return totals
            silhouettes += label == "silhouette"
        # Both fields describe the same endpoint pair. A consistent negative
        # is measurable; a contradictory summary cannot identify the pair.
        if _window(result, "both_views_after") is not (silhouettes == len(MARKERS)):
            return totals
    calls = compare_present(summary)
    for viewer in MARKERS:
        intervals = [calls[mover + "-move"][viewer] for mover in MARKERS]
        if all(intervals):
            totals[viewer] = {key: sum(row[key] for row in intervals)
                              for key in ("no_request", "total")}
    return totals


if __name__ == "__main__":
    import argparse
    import json
    import sys
    parser = argparse.ArgumentParser()
    parser.add_argument("--present", action="store_true", help="include separate Present call totals")
    parser.add_argument("--eye", action="store_true", help="include sampled native eye gap segments")
    parser.add_argument("--replay", action="store_true", help="group prior-frame waits by worker overlap")
    parser.add_argument("--vulkan", action="store_true", help="group R4 waits by Vulkan phase mask")
    parser.add_argument("--movement", action="store_true", help="sum missing requests over two measured gestures")
    args = parser.parse_args()
    summary = json.load(sys.stdin)
    result = compare_windows(summary)
    if args.present or args.eye or args.movement or args.replay or args.vulkan:
        result = {"windows": result}
        if args.present:
            result["present"] = compare_present(summary)
        if args.eye or args.replay or args.vulkan:
            eye = compare_eye_gaps(summary)
            if args.eye:
                result["eye"] = eye
            if args.replay or args.vulkan:
                replay = replay_counts(eye)
                if args.replay:
                    result["replay"] = replay
                if args.vulkan:
                    result["vulkan"] = vulkan_counts(replay)
        if args.movement:
            result["movement_requests"] = movement_requests(summary)
    print(json.dumps(result, indent=2))
