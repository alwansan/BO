# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from unittest.mock import patch
from check_scene_gap_runtime import Blocked, BASELINE, FINAL, check_reports, run, wait_for
from scene_gap_summary import Snapshot

ID = (b"123", b"456", b"synthetic-boot")


def row(number, message, pid=b"123"):
    return b"11-30 12:00:00.%03d " % number + pid + b" 200 I BLACK   : " + message


def fixtures():
    old = row(1, b"OriginalSceneGapV2 gap=3 entry=1 post=1 faults=0 skips=0 boundaries=0 backing=1")
    old_gate = row(2, b"OriginalSceneGate mask=7")
    anchors = tuple(row(i + 2, b"BOFixtureSceneGap anchor=%d" % i) for i in range(1, 5))
    baseline = Snapshot(ID, (old, old_gate) + anchors)
    marker = row(7, b"OriginalSceneGapV2 gap=4 entry=2 post=2 faults=0 skips=66 boundaries=4 backing=2")
    gate = row(8, b"OriginalSceneGate mask=4095")
    final = Snapshot(ID, baseline.rows + (marker, gate, row(9, FINAL)))
    restart = Snapshot((b"321", b"789", ID[2]), (row(10, BASELINE, b"321"),))
    return baseline, final, restart


class RuntimeDriverTests(unittest.TestCase):
    def test_expected_interval_and_rejected_restart(self):
        check_reports(*fixtures())

    def test_wrong_marker_or_unchanged_process_rejected(self):
        before, after, restart = fixtures()
        with self.assertRaisesRegex(Blocked, "unexpected_interval_summary"):
            check_reports(before, before, restart)
        with self.assertRaisesRegex(Blocked, "restart_not_rejected"):
            check_reports(before, after, after)

    def test_gate_marker_required_independently_of_gap_marker(self):
        before, after, restart = fixtures()
        missing = Snapshot(ID, after.rows[:-2] + after.rows[-1:])
        with self.assertRaisesRegex(Blocked, "unexpected_gate_interval_summary"):
            check_reports(before, missing, restart)
        wrong = Snapshot(ID, after.rows[:-2] + (
            row(8, b"OriginalSceneGate mask=8191"), after.rows[-1]))
        with self.assertRaisesRegex(Blocked, "unexpected_gate_interval_summary"):
            check_reports(before, wrong, restart)

    def test_start_sequence_and_per_process_capture(self):
        calls = []
        with patch("check_scene_gap_runtime.wait_for", side_effect=fixtures()) as wait:
            run(lambda *args: calls.append(args))
        self.assertEqual([c[-1] for c in calls if c[:3] == ("shell", "am", "start")], ["1", "2", "1"])
        self.assertEqual(sum(c[:3] == ("shell", "am", "force-stop") for c in calls), 2)
        self.assertEqual([c.args[1] for c in wait.call_args_list], [BASELINE, FINAL, BASELINE])

    def test_wait_is_bounded_and_requires_exact_final_marker(self):
        before, after, _ = fixtures()
        with patch("check_scene_gap_runtime.capture_snapshot", side_effect=[None, before, after]):
            self.assertIs(wait_for(None, FINAL, clock=lambda: 0, sleep=lambda _: None), after)
        with patch("check_scene_gap_runtime.capture_snapshot", return_value=None):
            with self.assertRaisesRegex(Blocked, "snapshot_or_marker_unavailable"):
                wait_for(None, FINAL, timeout=2, clock=iter([0, 1, 2]).__next__, sleep=lambda _: None)


if __name__ == "__main__":
    unittest.main()
