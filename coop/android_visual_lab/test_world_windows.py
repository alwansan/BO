# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest

from world_windows import compare_present, compare_windows, present_counts


class WorldWindowsTest(unittest.TestCase):
    def test_vulkan_partition_counts_mixed_masks_once(self):
        from world_windows import compare_eye_gaps, replay_counts, vulkan_counts
        events = [[4, 8, 32, 2, 8, 5, 48], [4, 8, 0, 2, 8, 4, 48],
                  [4, 8, 32, 2, 8, 4, 0], [4, 8, 0, 2, 8, 6],
                  [4, 8, 0, 2, 8, 16, 0], [4, 8, 32, 2, 8, 0, 0], [4, 8, 0, 2, 8]]
        sample = {"eye_gaps": {"host": events, "guest": None}}
        def counts():
            eye = compare_eye_gaps({"body_settle": {"samples": [sample]}})
            return vulkan_counts(replay_counts(eye))
        mixed = "submit-to-reset+reset-frame"
        self.assertEqual(counts(), {"guest": None, "host": {
            "all": {"r4": 4, "phases": {mixed: 2, "vulkan-unresolved": 1, "not-instrumented": 1}},
            "deferred": {"r4": 2, "phases": {mixed: 1, "vulkan-unresolved": 1}}}})
        events.clear()
        self.assertEqual(counts()["host"]["all"], {"r4": 0, "phases": {}})
        events.append([4, 8, 32, 2, 8, 2, 1])
        self.assertIsNone(counts()["host"])

    def test_replay_overlap_counts_only_complete_viewer_histories(self):
        from world_windows import compare_eye_gaps, replay_counts
        self.assertEqual(replay_counts({}), {"host": None, "guest": None})
        events = [[4, 8, 32, 2, 8, 6], [4, 8, 0, 2, 10, 0],
                  [4, 8, 32, 2, 8], [4, 8, 0, 2, 8, 16], [4, 8, 32, 2, 2, 0]]
        samples = [{"eye_gaps": {"host": events, "guest": []}},
                   {"eye_gaps": {"host": [], "guest": None}}]
        def counts():
            return replay_counts(compare_eye_gaps({"body_settle": {"samples": samples}}))
        combined = "prior-replay+prior-inner-present"
        deferred = {combined: 1, "not-instrumented": 1}
        self.assertEqual(counts(), {"guest": None, "host": {
            "samples": 5, "prior_frame_wait": 4, "deferred_overlap": deferred,
            "overlap": {**deferred, "replay-unresolved": 1, "replay-distributed": 1}}})
        samples[1]["eye_gaps"]["guest"] = []
        for bad in ([4, 8, 32, 2, 8, 4, True], [4, 8, 32, 2, 8, 4, 129], [4, 8, 32, 2, 8, 2, 1],
                    [4, 8, 32, 2, 8, True], [4, 8, 32, 2, 2, 4], [4, 8, 32, 2, 8, 17]):
            samples[1]["eye_gaps"]["host"] = [bad]
            self.assertIsNone(counts()["host"])
            self.assertEqual(counts()["guest"]["samples"], 0)
        samples[1]["eye_gaps"]["host"] = [16] * 355
        self.assertEqual(counts()["host"]["samples"], 360)
        samples[1]["eye_gaps"]["host"].append(16)
        self.assertIsNone(counts()["host"])
        samples[1]["eye_gaps"]["host"] = [[4, 8, 32, 2, 8, 5, 48]]
        self.assertEqual(counts()["host"]["deferred_overlap"], {
            **deferred, "before-prior-replay+prior-inner-present+submit-to-reset+reset-frame": 1})

    def test_movement_requires_both_endpoints_and_complete_viewer_counts(self):
        from world_windows import movement_requests
        roles = ["host", "guest"]
        report = dict(status="observed", buckets=1, no_request=1, composed=1,
                      not_composed=0, no_swap_image=0, present_calls=dict(
                          no_request=2, composed=4, not_composed=0, no_swap_image=0))
        gate = {"present_windows": {r+"-move": dict.fromkeys(roles, report) for r in roles},
                "baseline_present": {r: dict.fromkeys(roles, report) for r in roles}}
        summary = {"movement_gestures_sent": roles, "motion_gate": gate,
                   "body_pixel_hints": {r: {"both_views_after": False} for r in roles},
                   "body_settle": {"samples": [{}], "settle_present": dict.fromkeys(roles, report)}}
        for mover in roles:
            for viewer in roles:
                self.assertEqual(movement_requests(summary), dict.fromkeys(roles))
                gate[f"{mover}-move-{viewer}"] = {"after": {"idle_palette": "absent"}}
        counted = {"no_request": 4, "total": 12}
        self.assertEqual(movement_requests(summary), dict.fromkeys(roles, counted))
        for mover in roles:
            hint = summary["body_pixel_hints"][mover]
            hint["both_views_after"] = True
            for viewer in roles:
                self.assertEqual(movement_requests(summary), dict.fromkeys(roles))
                gate[f"{mover}-move-{viewer}"]["after"]["idle_palette"] = "silhouette"
            self.assertEqual(movement_requests(summary), dict.fromkeys(roles, counted))
            hint["both_views_after"] = False
            self.assertEqual(movement_requests(summary), dict.fromkeys(roles))
            for viewer in roles:
                gate[f"{mover}-move-{viewer}"]["after"]["idle_palette"] = "absent"
        endpoint = gate["host-move-guest"]["after"]
        for label in ("invalid-frame", "decode-failed", True, "unknown"):
            endpoint["idle_palette"] = label
            self.assertEqual(movement_requests(summary), dict.fromkeys(roles))
        endpoint["idle_palette"] = "absent"
        gate["present_windows"]["guest-move"]["guest"] = {"status": "present-sequence-gap"}
        self.assertEqual(movement_requests(summary), {"host": counted, "guest": None})
        for sent in (["host"], roles[::-1], roles + ["guest"]):
            self.assertEqual(movement_requests(dict(summary, movement_gestures_sent=sent)),
                             dict.fromkeys(roles))

    def test_missing_capture_and_invalid_present_preserve_other_samples(self):
        from world_windows import compare_eye_gaps
        samples = [None, {"eye_gaps": {"host": [], "guest": [[4, 8, 0, 2]]}},
                   {"eye_gaps": {"host": [[4, 8, 32, 2]], "guest": []},
                    "world_hints": {"host": [], "guest": ["PAIR", "guest-world-repeat-expiry"]}}]
        report = {"body_settle": {"samples": samples}}
        self.assertEqual(compare_windows(report), {
            "settle-1": None, "settle-2": None, "settle-3": ["repeat"]})
        for invalid in ([4, 8, 32, 8, 8], [4, 8, 32, 2, 33], [4, 8, 32, 2, False],
                        [4, 4, 2, 2], [4, 8, 32, -1], [4, 8, 32, 9], [4, 8, 32, True]):
            samples[1]["eye_gaps"]["host"] = [invalid]
            rows = compare_eye_gaps(report)
            self.assertEqual(rows["settle-1"], {"host": None, "guest": None})
            prefix = ["between-updates", "after-mod"]
            self.assertEqual(rows["settle-2"], {"host": None, "guest": [prefix + ["backend-present"]]})
            self.assertEqual(rows["settle-3"], {
                "host": [prefix + ["body-deferred", "backend-present"]], "guest": []})

    def test_deferred_host_does_not_imply_after_mod_or_completion(self):
        from world_windows import compare_eye_gaps
        samples = [{"eye_gaps": {"host": [[4, grid, 32]], "guest": [[4, 4, 2]]}}
                   for grid in (8, 16, 12)]
        report = {"body_settle": {"samples": samples}}
        rows = compare_eye_gaps(report)
        for index, parts in enumerate((["after-mod"], ["grid-distributed"],
                                       ["mod-callback", "after-mod"]), 1):
            self.assertEqual(rows[f"settle-{index}"], {
                "host": [["between-updates", *parts, "body-deferred"]],
                "guest": [["between-updates", "mod-callback", "body-wait"]]})
        for invalid in ([4, 0, 32], [16, 8, 32], [4, 8, 34], [4, 8, 32.0]):
            samples[1]["eye_gaps"]["host"] = [invalid]
            changed = compare_eye_gaps(report)
            self.assertIsNone(changed["settle-2"]["host"])
            self.assertEqual(changed["settle-2"]["guest"], rows["settle-2"]["guest"])
            self.assertEqual(changed["settle-3"], rows["settle-3"])

    def test_body_wait_requires_a_slow_mod_callback(self):
        from world_windows import compare_eye_gaps
        report = {"body_settle": {"samples": [{"eye_gaps": {
            "host": [[4, 4, 2], [4, 4, 5], [4, 4, 8], [4, 4, 0]],
            "guest": [[4, 2, 2]]}}]}}
        prefix = ["between-updates", "mod-callback"]
        self.assertEqual(compare_eye_gaps(report)["settle-1"], {
            "host": [prefix + ["body-wait"], prefix + ["before-body-wait", "after-body-wait"],
                     prefix + ["wait-distributed"], prefix + ["wait-unresolved"]], "guest": None})

    def test_null_diagnostic_groups_do_not_erase_other_windows(self):
        from world_windows import compare_eye_gaps
        summary = {"movement_gestures_sent": ["host", "guest"], "motion_gate": {
            "baseline_present": None, "present_windows": {"host-move": None},
            "movement_world_hints": None, "movement_eye_gaps": None,
            "baseline_eye_gaps": None}, "body_settle": {"settle_present": None,
            "samples": [{"world_hints": {"host": [], "guest": []},
                         "eye_gaps": {"host": [[4, 2]], "guest": None}}]}}
        missing = {"host": None, "guest": None}
        self.assertEqual(compare_present(summary), {phase: missing for phase in
            ("host-baseline", "guest-baseline", "host-move", "guest-move", "settle")})
        self.assertEqual(compare_windows(summary), {"host-move": None, "guest-move": None,
                                                    "settle-1": []})
        self.assertEqual(compare_eye_gaps(summary), {"host-move": missing, "guest-move": missing,
            "settle-1": {"host": [["between-updates", "original-grid"]], "guest": None}})

    def test_grid_breakdown_requires_a_matching_outer_segment(self):
        from world_windows import compare_eye_gaps
        report = {"body_settle": {"samples": [{"eye_gaps": {
            "host": [[4, 6], [4, 16], [4, 0]], "guest": [[16, 1]]}}]}}
        self.assertEqual(compare_eye_gaps(report)["settle-1"], {
            "host": [["between-updates", "original-grid", "mod-callback"],
                     ["between-updates", "grid-distributed"],
                     ["between-updates", "grid-unresolved"]], "guest": None})

    def test_native_eye_segments_match_only_their_capture(self):
        from world_windows import compare_eye_gaps
        gate = {"baseline_pairs": {"guest": [[]]}, "baseline_world_hints": {"guest": [{}]},
                "baseline_eye_gaps": {"guest": [{"host": [4, 10], "guest": []}]},
                "movement_eye_gaps": {"guest": {"guest": [True], "host": [16]}}}
        summary = {"movement_gestures_sent": ["guest"], "motion_gate": gate,
                   "body_settle": {"samples": [{}]}}
        self.assertEqual(compare_eye_gaps(summary), {
            "guest-baseline-1": {"host": [["between-updates"], ["post", "entry-to-eye"]], "guest": []},
            "guest-move": {"host": [["distributed"]], "guest": None},
            "settle-1": {"host": None, "guest": None}})
        gate["baseline_eye_gaps"]["guest"] = []
        with self.assertRaises(ValueError):
            compare_eye_gaps(summary)

    def test_call_totals_are_never_per_capture_or_per_bucket(self):
        calls = dict(no_request=10, not_composed=0, composed=9, no_swap_image=0)
        report = dict(status="observed", buckets=3, no_request=3, not_composed=0,
                      composed=3, no_swap_image=0, present_calls=calls)
        summary = {"movement_gestures_sent": ["host"], "motion_gate": {
            "baseline_present": {"host": {"guest": report}},
            "present_windows": {"host-move": {"host": report}}},
            "body_settle": {"samples": [{}, {}, {}], "settle_present": {"guest": report}}}
        expected = dict(calls, total=19)
        self.assertEqual(compare_present(summary), {
            "host-baseline": {"host": None, "guest": expected},
            "host-move": {"host": expected, "guest": None},
            "settle": {"host": None, "guest": expected}})
        for bad in (dict(status="present-sequence-gap"), dict(status="present-budget-reached"),
                    dict(buckets=7), dict(buckets=0), dict(no_request=0), dict(composed=True),
                    dict(present_calls=None), dict(present_calls=dict(calls, composed=2)),
                    dict(present_calls=dict(calls, private=1))):
            self.assertIsNone(present_counts(dict(report, **bad)))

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
