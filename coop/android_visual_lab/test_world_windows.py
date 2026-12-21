# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest

from world_windows import compare_windows


class WorldWindowsTest(unittest.TestCase):
    def test_all_reviewed_markers_pass_the_live_filter(self):
        from dual_runner import world_hints
        from world_windows import MARKERS
        window = {role: list(codes) for role, codes in MARKERS.items()}
        self.assertEqual(world_hints(window), window)

    def test_no_borrowing_between_roles_or_phases(self):
        source = "host-world-source-gap-over-350ms"
        receipt = "guest-world-receive-gap-over-350ms"
        repeat = "guest-world-repeat-expiry"
        both = {"host": [source], "guest": [receipt, repeat, repeat]}
        summary = {"movement_gestures_sent": ["host", "guest"], "motion_gate": {
            "last_world_hints": both,
            "baseline_pairs": {"host": [[], []]},
            "baseline_world_hints": {"host": [both, {"host": [receipt], "guest": [source]}]},
            "movement_world_hints": {"host": {"host": [], "guest": [repeat, "private"]}}},
            "body_settle": {"samples": [{"world_hints": {"host": [source], "guest": []}},
                                        {"world_hints": {"guest": [repeat]}}]}}
        self.assertEqual(compare_windows(summary), {
            "host-baseline-1": ["source", "receipt", "repeat"], "host-baseline-2": [],
            "host-move": ["repeat"], "guest-move": None,
            "settle-1": ["source"], "settle-2": None})

    def test_missing_or_excess_windows(self):
        self.assertEqual(compare_windows({"room_joined": False}), {})
        with self.assertRaises(ValueError):
            compare_windows({"motion_gate": {"baseline_pairs": {"host": [[]]}}})
        with self.assertRaises(ValueError):
            compare_windows({"body_settle": {"samples": [{}] * 4}})
