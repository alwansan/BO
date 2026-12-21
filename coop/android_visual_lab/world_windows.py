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
            rows[role + "-move"] = markers(gate.get("movement_world_hints", {}).get(role))
    samples = summary.get("body_settle", {}).get("samples", [])
    if len(samples) > 3:
        raise ValueError("excess settling windows")
    for index, sample in enumerate(samples, 1):
        rows[f"settle-{index}"] = markers(sample.get("world_hints"))
    return rows


if __name__ == "__main__":
    import json
    import sys
    print(json.dumps(compare_windows(json.load(sys.stdin)), indent=2))
