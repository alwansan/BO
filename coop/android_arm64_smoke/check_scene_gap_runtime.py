# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Exercise the real paired collector against a synthetic ARM64 Android app.
No game assets, raw logs, process metadata or device IDs are exported.
"""
import argparse
from pathlib import Path
import subprocess
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "android_visual_lab"))
from scene_gap_summary import capture_snapshot, summarize_interval, summarize_gate_interval

PACKAGE = "org.bocoop.arm64smoke"
ACTIVITY = PACKAGE + "/.SceneGapActivity"
BASELINE = b"BOFixtureSceneGap anchor=4"
FINAL = b"BOFixtureSceneGap final=1"
EXPECTED = {"gap": 4, "entry": 2, "post": 2, "faults": 0, "skips": 66,
            "boundaries": 4, "backing": 2, "count": 1}
EXPECTED_GATE = {"mask": 4095, "count": 1,
                 "predicates_true": [
                     "episode-nonzero", "stream-same-episode", "resource-pair-generation",
                     "resource-pair-fresh", "nonfrontend-player-stable", "running-phase",
                     "core-identity-readable", "core-level-equals-stream",
                     "core-stage-equals-stream", "resource-pair-retained",
                     "phase-qualified", "look-source-matched"],
                 "predicates_false": ["local-run-gate"]}


class Blocked(RuntimeError):
    pass


def wait_for(read, marker, timeout=20, clock=time.monotonic, sleep=time.sleep):
    deadline = clock() + timeout
    while clock() < deadline:
        snapshot = capture_snapshot(read, PACKAGE)
        if snapshot is not None and snapshot.rows[-1].endswith(b": " + marker):
            return snapshot
        sleep(0.5)
    raise Blocked("snapshot_or_marker_unavailable")


def check_reports(before, after, restarted):
    report = summarize_interval(before, after)
    if report != {"status": "observed", "reports": [EXPECTED], "report_count": 1}:
        raise Blocked("unexpected_interval_summary")
    rejected = summarize_interval(after, restarted)
    if rejected != {"status": "process_changed", "reports": [], "report_count": 0}:
        raise Blocked("restart_not_rejected")
    gate = summarize_gate_interval(before, after)
    if gate != {"status": "observed", "reports": [EXPECTED_GATE], "report_count": 1}:
        raise Blocked("unexpected_gate_interval_summary")
    if summarize_gate_interval(after, restarted) != {
            "status": "process_changed", "reports": [], "report_count": 0}:
        raise Blocked("gate_restart_not_rejected")


def run(read):
    def start(phase):
        read("shell", "am", "start", "-W", "-n", ACTIVITY,
             "--ei", "scene_gap_phase", str(phase))
    read("shell", "am", "force-stop", PACKAGE)
    start(1)
    before = wait_for(read, BASELINE)
    start(2)
    after = wait_for(read, FINAL)
    read("shell", "am", "force-stop", PACKAGE)
    start(1)
    restarted = wait_for(read, BASELINE)
    check_reports(before, after, restarted)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--adb", required=True)
    parser.add_argument("--serial", required=True)
    args = parser.parse_args()

    def read(*command):
        return subprocess.check_output([args.adb, "-s", args.serial, *command],
                                       stderr=subprocess.DEVNULL, timeout=10)
    try:
        run(read)
    except Blocked as error:
        print("BO_SCENE_GAP_ANDROID_BLOCKED:", str(error))
        return 1
    except (OSError, subprocess.SubprocessError):
        print("BO_SCENE_GAP_ANDROID_BLOCKED: adb_command_failed")
        return 1
    finally:
        try:
            read("shell", "am", "force-stop", PACKAGE)
        except (OSError, subprocess.SubprocessError):
            pass
    print("BO_SCENE_GAP_ANDROID_PASS: native ARM64 synthetic marker; scoped logcat interval and process restart rejection; NO_ORIGINAL_ENGINE")
    print("BO_SCENE_GATE_ANDROID_PASS: synthetic 13-bit gate marker; pre-anchor excluded and process restart rejected; NO_ORIGINAL_ENGINE")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
