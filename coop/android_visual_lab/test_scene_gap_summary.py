# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import json
import subprocess
import unittest
from scene_gap_summary import (Snapshot, capture_snapshot, summarize_interval, summarize_pair,
                               summarize_story_interval, summarize_story_pair,
                               summarize_gate_interval, summarize_gate_pair)

BOOT = b"11111111-2222-3333-4444-555555555555"
ID = (b"123", b"456", BOOT)
V2 = b"OriginalSceneGapV2 gap=4 entry=3 post=2 faults=0 skips=66 boundaries=0 backing=1"


def row(n, message, pid=b"123"):
    return b"11-30 12:00:00.%03d " % n + pid + b" 200 I BLACK   : " + message


def snap(*rows, identity=ID):
    return Snapshot(identity, rows)


class SceneGapTests(unittest.TestCase):
    def setUp(self):
        self.anchor = row(1, b"unrelated private text 123.45.67.89")
        self.before = snap(self.anchor)

    def test_eye_gap_intervals(self):
        from scene_gap_summary import eye_gap_interval
        def trace(*codes):
            return snap(self.anchor, *(row(i+2, b"BO_EYE_GAP_S"+code)
                                       for i, code in enumerate(codes)))
        self.assertEqual(eye_gap_interval(trace(b"1"), trace(b"1", b"4", b"16")), [4, 16])
        self.assertEqual(eye_gap_interval(self.before, self.before), [])
        self.assertEqual(eye_gap_interval(self.before, trace(b"4_G2", b"4_G0", b"16_G0")),
                         [[4, 2], [4, 0], [16, 0]])
        self.assertEqual(eye_gap_interval(self.before, trace(b"4_G4_W2", b"4_G6_W8", b"16_G0_W0")),
                         [[4, 4, 2], [4, 6, 8], [16, 0, 0]])
        for code in (b"4_G8_W32_P2_Q8_R4_V129", b"4_G8_W32_P2_Q8_R4_V01",
                     b"4_G8_W32_P2_Q8_R2_V1", b"4_G8_W32_P2_Q8_V0",
                     b"4_G8_W32_P2_Q8_R17", b"4_G8_W32_P2_Q8_R04", b"4_G8_W32_P2_Q2_R4",
                     b"4_G8_W32_P2_R0", b"4_G8_W32_P2_Q33", b"4_G8_W32_P2_Q08", b"4_G8_W32_P8_Q2", b"4_G8_W32_Q1",
                     b"4_G4_W2_P1", b"4_G8_W32_P9", b"4_G8_P1", b"4_G8_W32_P01",
                     b"0", b"04", b"17", b"1 private", b"4_G17", b"1_G2", b"4_G01",
                     b"4_W2", b"4_G4_W9", b"4_G2_W2", b"4_G4_W02", b"4_G0_W32", b"4_G8_W33"):
            self.assertIsNone(eye_gap_interval(self.before, trace(b"4", code)))
        self.assertIsNone(eye_gap_interval(self.before, trace(*([b"1"]*361))))
        self.assertIsNone(eye_gap_interval(self.before, snap(self.anchor, self.anchor)))
        self.assertIsNone(eye_gap_interval(self.before, snap(self.anchor, identity=(b"123", b"457", BOOT))))

    def test_reset_detail_requires_parent_and_exclusive_distributed_bit(self):
        from scene_gap_summary import eye_gap_interval
        from world_windows import compare_eye_gaps, replay_counts, vulkan_counts
        for n in range(2560):
            valid = n <= 128 or (n // 256 in range(1, 9) and n % 256 in (*range(32, 64), *range(96, 128)))
            after = snap(self.anchor, row(2, b"BO_EYE_GAP_S4_G8_W32_P2_Q8_R5_V%d" % n))
            event = [[4, 8, 32, 2, 8, 5, n]]
            self.assertEqual(eye_gap_interval(self.before, after), event if valid else None)
            eye = compare_eye_gaps({"movement_gestures_sent": ["host"], "motion_gate": {
                "movement_eye_gaps": {"host": {"host": event, "guest": []}}}})
            counts = vulkan_counts(replay_counts(eye))["host"]
            if valid:
                self.assertEqual(counts["all"]["r4"], 1)
                self.assertEqual(counts["all"], counts["deferred"])
            else:
                self.assertIsNone(counts)

    def test_wait_api_requires_wait_value_and_one_backend(self):
        from scene_gap_summary import eye_gap_interval
        from world_windows import valid_vulkan_mask
        for api in range(1, 513):
            for detail in range(10):
                n = (api << 12) | (detail << 8) | 32
                valid = detail in (1, 3, 5, 7) and api in (1,2,3,4,5,8,9,10,11,12,13,16,32,96,160,224,288)
                after = snap(self.anchor, row(2, b"BO_EYE_GAP_S4_G8_W32_P2_Q8_R4_V%d" % n))
                self.assertEqual(valid_vulkan_mask(n), valid)
                self.assertEqual(eye_gap_interval(self.before, after), [[4,8,32,2,8,4,n]] if valid else None)

    def test_pair_present_buckets_skip_crossing_and_reject_bad_masks(self):
        from scene_gap_summary import pair_present_interval
        def trace(*masks):
            return pair_present_interval(self.before, snap(self.anchor, *(
                row(i+2, b"BO_PAIR_PRESENT_"+mask) for i, mask in enumerate(masks))))
        self.assertEqual(trace()["status"], "no-marker")
        self.assertEqual(trace(b"15"), {"status": "partial"})
        self.assertEqual(trace(b"15", b"5", b"6", b"8"), dict(
            status="observed", buckets=3, no_request=1, not_composed=1, composed=2, no_swap_image=1))
        for bad in (b"0", b"01", b"16", b"4 private"):
            self.assertEqual(trace(b"4", bad), {"status": "invalid-present-trace"})
        self.assertEqual(trace(*([b"4"]*181)), {"status": "invalid-present-trace"})
        self.assertEqual(trace(b"5_N181", b"4_N182"), trace(b"5", b"4"))
        for bad in (b"4_N180", b"4_N181", b"4_N183"):
            self.assertEqual(trace(b"5_N181", bad), {"status": "present-sequence-gap"})
        for bad in (b"4", b"4_N0", b"4_N01", b"4_N361", b"4_N2 private"):
            self.assertEqual(trace(b"4_N1", bad), {"status": "invalid-present-trace"})
        self.assertEqual(trace(b"4_N359", b"4_N360"), {"status": "present-budget-reached"})

    def test_present_counts_exclude_crossing_and_require_matching_masks(self):
        from scene_gap_summary import pair_present_interval
        def trace(last):
            return pair_present_interval(self.before, snap(self.anchor,
                row(2, b"BO_PAIR_PRESENT_1_N7_F9999_0_0_0"),
                row(3, b"BO_PAIR_PRESENT_5_N8_F1_0_12_0"),
                row(4, b"BO_PAIR_PRESENT_"+last)))
        report = trace(b"15_N9_F3_2_9_1")
        self.assertEqual(report["present_calls"], dict(no_request=4, not_composed=2,
                                                      composed=21, no_swap_image=1))
        self.assertEqual(report["no_request"], 2)
        for bad in (b"4_N9", b"4_N9_F1_0_1_0", b"4_N9_F0_0_0_0",
                    b"4_N9_F0_0_01_0", b"4_N9_F0_0_10000_0", b"4_N9_F0_0_1"):
            self.assertEqual(trace(bad), {"status": "invalid-present-trace"})

    def test_present_sequence_across_gesture_boundary(self):
        from scene_gap_summary import pair_present_interval
        def trace(previous, *current):
            prefix = (row(2, b"BO_PAIR_PRESENT_"+previous), self.anchor)
            return pair_present_interval(snap(*prefix), snap(*prefix, *(
                row(i+3, b"BO_PAIR_PRESENT_"+value) for i, value in enumerate(current))))
        self.assertEqual(trace(b"4_N360"), {"status": "present-budget-reached"})
        self.assertEqual(trace(b"4_N359"), {"status": "no-marker"})
        for first in (b"4_N10", b"4_N11", b"4_N13"):
            self.assertEqual(trace(b"1_N11", first), {"status": "present-sequence-gap"})
        for prior, first in ((b"4", b"4_N2"), (b"4_N1", b"4"), (b"1_N361", b"4_N2")):
            self.assertEqual(trace(prior, first), {"status": "invalid-present-trace"})
        self.assertEqual(trace(b"8_N11", b"2_N12", b"4_N13"), dict(
            status="observed", buckets=1, no_request=0, not_composed=0, composed=1, no_swap_image=0))

    def test_window_hints_skip_first_per_channel_and_reject_wrong_role(self):
        from scene_gap_summary import motion_window_hints
        local = b"ORIGINAL_LOCAL_POSE_WINDOW_"
        guest = b"ORIGINAL_GUEST_TLS_INPUT_WINDOW_"
        codes = [local+b"3", guest+b"11", local+b"1", guest+b"0"]
        self.assertEqual(motion_window_hints(codes, "guest"), ["recent-window-local-pose-sampled"])
        codes.extend([guest+b"11", local+b"3"])
        expected = ["recent-window-local-pose-sampled", "recent-window-local-pose-delta"]
        self.assertEqual(motion_window_hints(codes, "host"), expected)
        self.assertEqual(motion_window_hints(codes, "guest"), expected + [
            "recent-window-input-sampled", "recent-window-input-move", "recent-window-input-fire"])
        for invalid in (b"03", b"2", b"32", b"bad"):
            self.assertEqual(motion_window_hints(codes+[guest+invalid], "guest"), expected)

    def test_disc_outcomes_are_not_accepted_opens(self):
        from scene_gap_summary import resource_open_hint, summarize_stage_opens
        markers = [b"BO_STAGE_DISC_T%d_O%d" % (t, o) for t in range(2) for o in range(4)]
        def end(messages):
            return snap(self.anchor, *(row(i+2, m) for i, m in enumerate(messages)))
        events = summarize_stage_opens(self.before, end(markers))["events"]
        self.assertEqual(events, [dict(event="disc-outcome", resource=r, outcome=o)
                                  for r in ("level", "unit")
                                  for o in ("success", "missing", "denied", "directory")])
        self.assertEqual(resource_open_hint(self.before, end(markers)), "no-marker")
        for bad in ([b"BO_STAGE_DISC_T2_O0"], [b"BO_STAGE_DISC_T1_O4"],
                    [markers[0]+b" trailing"], markers+[markers[0]]):
            self.assertEqual(summarize_stage_opens(self.before, end(bad)),
                             {"status": "invalid_open_trace"})

    def test_stage_open_reason_trace_is_bounded_and_anchored(self):
        from scene_gap_summary import summarize_stage_opens
        marker = b"BO_STAGE_OPEN_DIAG_R2_C1_W6_B3_E1"
        def report(*messages):
            return summarize_stage_opens(self.before, snap(self.anchor,
                *(row(i+2, msg) for i, msg in enumerate(messages))))
        trace = report(b"BO_STAGE_OPEN_DIAG_R5_C0_W0_B1_E1", b"[    1.250] " + marker,
                       marker.replace(b"W6_B3", b"W5_B4"))
        self.assertEqual([event["event"] for event in trace["events"]],
                         ["stream", "open-gap-timeout", "episode-timeout"])
        self.assertNotIn("late_resource", trace["events"][1])
        for category in range(4, 8):
            late = marker.replace(b"C1", b"C%d" % category)
            self.assertEqual(report(late)["events"], [dict(
                event="open-gap-timeout", elapsed_bucket=3, episode=True,
                late_resource="unit" if category in (5, 7) else "level",
                complements_same_folder=category in (6, 7))])
            for i, band in enumerate(("0-1", "1-3", "3-5", "5-10", "10+"), 1):
                self.assertEqual(report(late+b"_G%d" % i)["events"][0]["overrun_seconds"], band)
            for suffix in (b"_G0", b"_G6", b"_G01", b"_G2_G3"):
                self.assertEqual(report(late+suffix), {"status": "invalid_open_trace"})
            for old, new in ((b"W6", b"W1"), (b"B3", b"B2"), (b"E1", b"E0"),
                             (b"R2", b"R5"), (b"C%d" % category, b"C8")):
                self.assertEqual(report(late.replace(old, new)), {"status": "invalid_open_trace"})
        accepted = marker.replace(b"W6_B3", b"W1_B1")
        self.assertEqual(report(accepted+b"_G0"), report(accepted))
        for invalid in (accepted+b"_G1", marker+b"_G1", b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1_G0"):
            self.assertEqual(report(invalid), {"status": "invalid_open_trace"})
        for suffix in (b"R4_C1_W6_B3_E1", b"R5_C0_W1_B1_E1", b"R1_C2_W1_B2_E1",
                       b"R1_C1_W1_B0_E0", b"R2_C1_W7_B4_E1", b"R3_C1_W5_B3_E1",
                       b"R2_C1_W6_B2_E1", b"R2_C1_W6_B3_E0", b"R1_C1_W4_B4_E1"):
            self.assertEqual(report(marker, b"BO_STAGE_OPEN_DIAG_"+suffix),
                             {"status": "invalid_open_trace"})
        for suffix in (b"R5_C0_W0_B0_E0", b"R1_C1_W3_B0_E0", b"R2_C1_W4_B3_E1",
                       b"R3_C1_W1_B3_E1", b"R1_C1_W7_B2_E1", b"R2_C2_W2_B0_E0"):
            self.assertEqual(report(b"BO_STAGE_OPEN_DIAG_"+suffix)["status"], "observed")
        self.assertEqual(report(marker+b" private"), {"status": "invalid_open_trace"})
        self.assertEqual(report(*([marker]*33)), {"status": "invalid_open_trace"})
        self.assertEqual(summarize_stage_opens(self.before, snap(row(2, marker)))["status"],
                         "anchor_unavailable")

    def test_confirm_channels_are_independent_and_bounded(self):
        from scene_gap_summary import summarize_confirm_interval
        down = b"input_native_loose category=96 down=1"
        on = b"input_merged_original_pad_poll0 a=1 start=0 neutral=0"
        off = b"input_merged_original_pad_poll0 a=0 start=0 neutral=1"
        before = snap(row(0, down), self.anchor)
        def result(*messages):
            return summarize_confirm_interval(before, snap(*before.rows,
                *(row(i+2, msg) for i, msg in enumerate(messages))))
        self.assertEqual(result(off, b"[    1.250] " + down, on, down[:-1]+b"0", off, on),
                         dict(status="observed", loose_a_down=1, loose_a_up=1,
                              merged_a_reports=2, merged_neutral_after_a=1))
        self.assertEqual(result(down)["merged_a_reports"], 0)
        self.assertEqual(result(on)["loose_a_down"], 0)
        self.assertEqual(result(down.replace(b"96", b"108"))["loose_a_down"], 0)
        self.assertEqual(result()["status"], "no_input_marker")
        for rows in ((down+b" private",), (off[:-1]+b"0",), (on,)*33, (down,)*17):
            self.assertEqual(result(*rows), {"status": "invalid_input_trace"})
        self.assertEqual(summarize_confirm_interval(before, snap(self.anchor))["status"], "anchor_unavailable")

    def test_film_trace_scoped_to_eligible_non_background_transitions(self):
        from scene_gap_summary import summarize_film_interval
        marker = b"original_skip_video stage=1 pressed=1 skipoption=0 background=0 state=2 intro=0"
        background = marker.replace(b"stage=1", b"stage=0").replace(b"background=0", b"background=1")
        before = snap(row(0, marker), self.anchor)
        def result(*messages):
            return summarize_film_interval(before, snap(*before.rows,
                *(row(i+2, msg) for i, msg in enumerate(messages))))
        self.assertEqual(result(background, b"[    1.250] " + marker, marker.replace(b"pressed=1", b"pressed=0")),
                         dict(status="observed", reports=3, eligible_reports=2, eligible_press_reports=1))
        self.assertEqual(result()["status"], "no_film_marker")
        launch = b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1"
        sequence = [background, launch, marker, marker.replace(b"pressed=1", b"pressed=0")]
        trace = summarize_film_interval(before, snap(*before.rows,
            *(row(i+2, msg) for i, msg in enumerate(sequence))), include_last=True)
        self.assertEqual(trace["transition_tail"], ["background-pressed", "launch", "eligible-pressed", "eligible"])
        self.assertNotIn("private", json.dumps(trace))
        for bad in (marker + b" private", marker.replace(b"state=2", b"state=1"),
                    marker.replace(b"background=0", b"background=1")):
            self.assertEqual(result(bad), {"status": "invalid_film_trace"})
        self.assertEqual(result(*([marker]*33)), {"status": "invalid_film_trace"})
        self.assertEqual(summarize_film_interval(before, snap(row(3, marker)))["status"], "anchor_unavailable")

    def test_sdk_release_and_verbose_report_envelopes(self):
        gate = b"OriginalSceneGate mask=487"
        for prefix in (b"[    1.250] ", b"[  120.255] [info] [t04ab] "):
            after = snap(self.anchor, row(2, prefix + gate), row(3, prefix + V2))
            self.assertEqual(summarize_gate_interval(self.before, after)["reports"][0]["mask"], 487)
            self.assertEqual(summarize_interval(self.before, after)["report_count"], 1)
        for prefix in (b"private ", b"[1.250] ", b"[    1.250] [error] [t04ab] ",
                       b"[    1.250] [info] [t04ab] extra "):
            after = snap(self.anchor, row(2, prefix + gate), row(3, prefix + V2))
            self.assertEqual(summarize_gate_interval(self.before, after)["report_count"], 0)
            self.assertEqual(summarize_interval(self.before, after)["report_count"], 0)

    def test_only_after_anchor_and_roles_separate(self):
        before = snap(row(0, V2), self.anchor)
        host = snap(row(0, V2), self.anchor, row(2, V2), row(3, V2))
        guest = snap(self.anchor, row(4, V2.replace(b"entry=3", b"entry=0")))
        result = summarize_pair(before, host, self.before, guest)
        self.assertTrue(result["both_have_reports"])
        self.assertEqual(result["host"]["report_count"], 2)
        self.assertEqual(result["host"]["reports"][0]["count"], 2)
        self.assertEqual(result["guest"]["reports"][0]["entry"], 0)
        self.assertFalse(result["shared_gameplay_verified"])
        encoded = json.dumps(result)
        for private in ("123.45.67.89", "11111111-2222", "12:00:00", "private text"):
            self.assertNotIn(private, encoded)

    def test_rotated_old_rows_with_unique_suffix(self):
        a = tuple(row(i, b"anchor") for i in range(1, 7))
        result = summarize_interval(snap(*a), snap(*a[2:], row(8, V2)))
        self.assertEqual(result["report_count"], 1)

    def test_missing_or_ambiguous_anchor(self):
        for after in (snap(row(2, V2)), snap(self.anchor, self.anchor, row(2, V2))):
            self.assertEqual(summarize_interval(self.before, after)["status"], "anchor_unavailable")

    def test_restart_and_unavailable(self):
        for ident in ((b"124", ID[1], ID[2]), (ID[0], b"457", ID[2]), (ID[0], ID[1], b"other boot")):
            self.assertEqual(summarize_interval(self.before, snap(self.anchor, identity=ident))["status"], "process_changed")
        self.assertEqual(summarize_interval(None, self.before)["status"], "snapshot_unavailable")

    def test_legacy_and_unrelated_text_are_not_v2(self):
        after = snap(self.anchor, row(2, b"OriginalFrameGap gap=4 entry=3 post=3 faults=0"),
                     row(3, b"unrelated " + V2))
        self.assertEqual(summarize_interval(self.before, after)["status"], "no_v2_marker_observed")

    def test_bad_marker_never_partially_exports(self):
        for invalid in (V2+b" private", V2.replace(b"gap=4", b"gap=2"),
                        V2.replace(b"skips=66", b"skips=128"), V2.replace(b"backing=1", b"backing=4"),
                        V2.replace(b"boundaries=0", b"boundaries=8"), V2.replace(b"gap=4", b"gap=0"),
                        V2.replace(b"faults=0", b"faults=32"), V2.replace(b"post=2", b"post=-1"),
                        V2.replace(b"entry=3", b"entry=03")):
            report = summarize_interval(self.before, snap(self.anchor, row(2, V2), row(3, invalid)))
            self.assertEqual(report, {"status": "invalid_marker", "reports": [], "report_count": 0})

    def test_cap_and_clock_rollback(self):
        valid = V2.replace(b"gap=4", b"gap=0").replace(b"faults=0", b"faults=8")
        self.assertEqual(summarize_interval(self.before, snap(self.anchor, row(2, valid)))["report_count"], 1)
        self.assertEqual(summarize_interval(self.before, snap(self.anchor, *(row(i, V2) for i in range(2, 19))))["status"], "marker_limit_exceeded")

    def test_story_progress_role_checklists_not_total_order(self):
        def journal(*codes, identity=ID):
            rows = tuple(b"1795000000000 " + code for code in codes)
            return Snapshot(identity, (), rows)
        base = (b"APP_ACTIVITY_STARTED", b"STORY_HOST_COMMITTED", b"JOIN_CONNECTED")
        before = journal(*base)
        host = journal(*base, b"STORY_HOST_PREPARED", b"STORY_HOST_PEER_READY",
                       b"ORIGINAL_LOCAL_RUNNING_SCENE_REVOKED")
        guest = journal(*base, b"STORY_GUEST_PREPARED", b"STORY_GUEST_READY_QUEUED",
                        b"STORY_GUEST_COMMITTED", b"STORY_GUEST_READY_SENT")
        report = summarize_story_pair(before, host, before, guest)
        self.assertEqual(report["host"]["observedChecklist"], ["prepare", "peer-ready"])
        self.assertEqual(report["host"]["firstUnobserved"], "local-scene-qualified")
        self.assertEqual(report["host"]["diagnostics"], ["local-scene-revoked"])
        self.assertEqual(report["guest"]["furthestChecklistEvidence"], "commit")
        self.assertEqual(report["guest"]["firstUnobserved"], "local-scene-qualified")
        self.assertFalse(report["guest"]["absenceProvesFailure"])
        self.assertFalse(report["shared_gameplay_verified"])
        encoded = json.dumps(report)
        self.assertNotIn("1795000000000", encoded)
        self.assertNotIn("11111111-2222", encoded)

    def test_story_requires_unchanged_prefix_even_with_unique_tail(self):
        def journal(*codes):
            return Snapshot(ID, (), tuple(b"1795000000000 " + code for code in codes))
        tail = (b"A", b"B", b"C", b"D")
        before = journal(b"ROOM_JOINED", *tail)
        for role in ("host", "guest"):
            for prefix in ((), (b"ROOM_LEFT",), (b"ROOM_JOINED", b"ROOM_DISCONNECTED")):
                after = journal(*prefix, *tail, b"PAIR_CLIP_SAMPLE_INSIDE")
                self.assertEqual(summarize_story_interval(before, after, role),
                                 {"status": "journal_prefix_changed"})
            after = journal(b"ROOM_JOINED", *tail, b"PAIR_CLIP_SAMPLE_INSIDE")
            self.assertEqual(summarize_story_interval(before, after, role)["clip_history"]["count"], 1)

    def test_story_progress_fails_closed_on_bad_anchors_attempts_or_loss(self):
        a = b"1795000000000 JOIN_CONNECTED"
        prep = b"1795000000001 STORY_HOST_PREPARED"
        before = Snapshot(ID, (), (a,))
        def report(*rows, identity=ID):
            return summarize_story_interval(before, Snapshot(identity, (), rows), "host")
        self.assertEqual(report(prep)["status"], "anchor_unavailable")
        self.assertEqual(report(a, a, prep)["status"], "anchor_unavailable")
        self.assertEqual(report(a, prep, identity=(b"999", ID[1], ID[2]))["status"], "process_changed")
        self.assertEqual(report(a, prep, prep)["status"], "reset_or_multiple_attempts")
        self.assertEqual(report(a, prep, b"1795000000002 STORY_HOST_ABORTED")["status"],
                         "reset_or_multiple_attempts")
        self.assertEqual(report(a, prep, b"1795000000002 ROOM_LOG_EVENTS_DROPPED")["status"],
                         "events_dropped")
        self.assertEqual(report(a, b"1795000000002 STORY_GUEST_COMMITTED")["status"],
                         "mixed_role_markers")
        self.assertEqual(report(a, prep + b" private")["status"], "invalid_journal")
        self.assertEqual(report(a)["status"], "no_story_marker_observed")

    def test_film_samples_bounded_per_interval_and_scoped_to_latest_launch(self):
        from scene_gap_summary import summarize_film_interval
        launch = b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1"
        pulse = b"BO_FILM_SAMPLE_C4"
        def trace(*items):
            return summarize_film_interval(self.before, snap(self.anchor,
                *(row(i+2, item) for i, item in enumerate(items))), include_last=True)
        self.assertEqual(trace(pulse)["post_launch_samples"], 0)
        report = trace(launch, pulse, launch, *([pulse]*9), b"[    1.250] BO_FILM_SAMPLE_C5")
        self.assertEqual(report["sample_tail"], ["playing-state"]*7+["past-playing"])
        self.assertEqual(report["post_launch_samples"], 10)
        self.assertEqual(report["eligible_reports"], 0)
        self.assertFalse(report["eligible_after_launch"])
        for items in ([pulse]*181, [pulse+b" private"], [b"BO_FILM_SAMPLE_C6"]):
            self.assertEqual(trace(launch, *items), {"status": "invalid_film_trace"})

    def test_bink_tail_distinguishes_hold_order_and_drops_interrupted_intervals(self):
        from scene_gap_summary import summarize_film_interval
        launch = b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1"
        pulse = b"BO_FILM_SAMPLE_C4_V3_F0_T2_M4"
        held, returned = pulse+b"_B5", pulse+b"_B10"
        def trace(*items):
            return summarize_film_interval(self.before, snap(self.anchor,
                *(row(i+2, item) for i, item in enumerate((launch, held, *items)))), include_last=True)
        key = "playing_bink_mask_tail"
        a, b = trace(held, returned), trace(returned, held)
        self.assertEqual(a["playing_bink_intervals"], b["playing_bink_intervals"])
        self.assertEqual(a[key], [5, 10])
        self.assertEqual(b[key], [10, 5])
        for gap in (launch, pulse, held.replace(b"F0", b"F2"), held.replace(b"C4", b"C3")):
            self.assertEqual(trace(held, gap, returned)[key], [])
            self.assertEqual(trace(held, gap, returned, held)[key], [5])
        self.assertEqual(trace(*([held]*10), pulse+b"_B15", pulse+b"_B0")[key], [5]*6+[15, 0])

    def test_film_callbacks_reveal_hidden_state_changes_between_playing_samples(self):
        from scene_gap_summary import summarize_film_interval
        launch = b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1"
        old = b"BO_FILM_SAMPLE_C4_V3_F0_T2_M4_B0_A3_S0"
        pulse = old+b"_D0"
        def trace(*items):
            return summarize_film_interval(self.before, snap(self.anchor,
                *(row(i+2, item) for i, item in enumerate((launch, pulse, *items)))), include_last=True)
        key = "playing_callback_mask_tail"
        for mask in range(8):
            change = old+b"_D%d" % mask
            result = trace(change, pulse)
            self.assertEqual(result[key], [mask, 0])
            self.assertEqual(result["continuous_playing"], 1 if mask & 2 else 2)
            self.assertEqual(result["playing_bink_intervals"]["silent"], 2)
            self.assertEqual(result["playing_stream_intervals"]["neither"], 2)
        for gap in (launch, old, pulse.replace(b"F0", b"F1"),
                    pulse.replace(b"C4", b"C3").replace(b"D0", b"D2")):
            self.assertFalse(trace(pulse, gap, pulse).get(key))
            self.assertEqual(trace(pulse, gap, pulse, pulse)[key], [0])
        self.assertEqual(trace(*([pulse]*10))[key], [0]*8)
        self.assertEqual(trace(pulse.replace(b"C4", b"C3")), {"status": "invalid_film_trace"})

    def test_film_draw_intervals_without_decoder_binding(self):
        from scene_gap_summary import summarize_film_interval
        start = b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1"
        old = b"BO_FILM_SAMPLE_C4_V3_F0_T2_M4_B0_A3_S0_D0_I0_H0_J0_K1"
        def trace(*items):
            return summarize_film_interval(self.before, snap(self.anchor,
                *(row(i+2, v) for i, v in enumerate((start, *items)))), include_last=True)
        first = old+b"_L7"
        for mask in range(16):
            report = trace(first, old+b"_L%d" % mask)
            self.assertEqual(report["playing_draw_mask_tail"], [mask])
            self.assertEqual(report["playing_draw_intervals"], {
                "intervals": 1, "shown-entry": mask & 1, "shown-return": (mask >> 1) & 1,
                "shown-quads": (mask >> 2) & 1, "menu-entry": mask >> 3})
            self.assertEqual(report["playing_bink_intervals"], {})
            self.assertEqual(report["playing_vblank_mask_tail"], [1])
        for gap in (start, old, first.replace(b"F0", b"F1")):
            self.assertNotIn("playing_draw_intervals", trace(first, gap, first))
        for pulse in (first+b"_L1", old+b"_L16", old+b"_L01", old[:-3]+b"_L7"):
            self.assertEqual(trace(first, pulse), {"status": "invalid_film_trace"})
        self.assertNotIn("playing_draw_intervals", trace(first, first, start, first))
        self.assertEqual(trace(*([first]*11))["playing_draw_mask_tail"], [7]*8)

    def test_vblank_sequence_and_callback_masks(self):
        from scene_gap_summary import summarize_film_interval
        start = b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1"
        old = b"BO_FILM_SAMPLE_C4_V3_F0_T2_M4_B0_A3_S0_D0_I0_H0_J0"
        def trace(*items):
            return summarize_film_interval(self.before, snap(self.anchor,
                *(row(i+2, v) for i, v in enumerate((start, *items)))), include_last=True)
        first = old+b"_K15"
        for mask in range(16):
            report = trace(first, old+b"_K%d" % mask)
            self.assertEqual(report["playing_vblank_mask_tail"], [mask])
            self.assertEqual(report["playing_vblank_intervals"], {
                "intervals": 1, "unit-step": mask & 1, "nonunit-step": (mask >> 1) & 1,
                "callback-entry": (mask >> 2) & 1, "callback-return": mask >> 3})
            self.assertEqual(report["playing_bink_intervals"], {})
        for gap in (start, old, first.replace(b"F0", b"F1")):
            self.assertNotIn("playing_vblank_intervals", trace(first, gap, first))
        for suffix in (b"_K", b"_K16", b"_K00", b"_K1_K2"):
            self.assertEqual(trace(first, old+suffix), {"status": "invalid_film_trace"})
        self.assertEqual(trace(*([first]*11))["playing_vblank_mask_tail"], [15]*8)

    def test_film_source_and_generated_bink_bindings(self):
        from scene_gap_summary import summarize_film_interval
        start = b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1"
        old = b"BO_FILM_SAMPLE_C4_V3_F0_T2_M4_B0_A3_S0_D0_I0"
        def trace(*items):
            return summarize_film_interval(self.before, snap(self.anchor,
                *(row(i+2, v) for i, v in enumerate((start, *items)))), include_last=True)
        for h in range(4):
            pulse = old+b"_H%d_J0" % h
            for mask in range(4):
                result = trace(pulse, pulse[:-1]+b"%d" % mask)
                self.assertEqual(result["bink_binding_mask"], h)
                self.assertEqual(result["playing_source_intervals"],
                                 dict(changed=mask & 1, missing=mask >> 1, intervals=1))
                self.assertEqual(result["playing_source_mask_tail"], [mask])
                self.assertEqual(bool(result["playing_bink_intervals"]), h == 3)
                self.assertEqual("playing_bink_scope_intervals" in result, h == 3)
                self.assertEqual(result["playing_callback_intervals"]["unchanged"], 1)
                self.assertEqual(result["playing_mixer_intervals"]["put-ok"], 1)
            for gap in (start, old, pulse.replace(b"F0", b"F1")):
                self.assertNotIn("playing_source_intervals", trace(pulse, gap, pulse))
            for items in ((old, old, pulse), (pulse, old, old), (pulse, start, old, old),
                          (old, old, pulse, old, old)):
                mixed = trace(*items)
                self.assertEqual(bool(mixed["playing_bink_intervals"]), h == 3)
                self.assertEqual(bool(mixed["playing_bink_mask_tail"]), h == 3)
                self.assertEqual("playing_bink_scope_intervals" in mixed, h == 3)
                self.assertEqual("playing_bink_scope_tail" in mixed, h == 3)
                self.assertTrue(mixed["playing_callback_intervals"]["unchanged"])
                self.assertTrue(mixed["playing_mixer_intervals"]["put-ok"])
        for bad in (b"_H0", b"_H4_J0", b"_H0_J4", b"_J1", b"_H0_J0"):
            self.assertEqual(trace(pulse, old+bad), {"status":"invalid_film_trace"})

    def test_bink_entry_and_occupancy_are_independent_of_returns(self):
        from scene_gap_summary import summarize_film_interval
        start = b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1"
        old = b"BO_FILM_SAMPLE_C4_V3_F0_T2_M4_B0_A3_S0_D0"
        pulse = old + b"_I0"
        def trace(*rows):
            return summarize_film_interval(self.before, snap(self.anchor,
                *(row(i+2, v) for i, v in enumerate((start, pulse, *rows)))), include_last=True)
        key = "playing_bink_scope_intervals"
        tail = "playing_bink_scope_tail"
        for mask in range(16):
            result = trace(old + b"_I%d" % mask)
            self.assertEqual(result[tail], [mask])
            self.assertEqual(result["playing_bink_intervals"]["silent"], 1)
            for i, name in enumerate(("do-entry", "next-entry", "inside-do", "inside-next")):
                self.assertEqual(result[key][name], (mask >> i) & 1)
            self.assertEqual(result[key]["observed" if mask else "silent-no-scope"], 1)
        self.assertEqual(trace(pulse.replace(b"B0", b"B8"))[key]["observed"], 1)
        for gap in (start, old, pulse.replace(b"F0", b"F2"),
                    pulse.replace(b"C4", b"C3").replace(b"D0", b"D2")):
            self.assertNotIn(key, trace(gap, pulse))
            self.assertEqual(trace(gap, pulse, pulse)[tail], [0])
        self.assertEqual(trace(*([pulse]*12))[tail], [0]*8)
        for bad in (old+b"_I16", old+b"_I00", pulse+b"_I1", pulse.replace(b"_D0", b"")):
            self.assertEqual(trace(bad), {"status": "invalid_film_trace"})

    def test_film_pacing_excludes_cross_launch_interval_and_accepts_old_apk(self):
        from scene_gap_summary import summarize_film_interval
        start = b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1"
        pulse = b"BO_FILM_SAMPLE_C4_V3_F0_T2"
        def trace(*items):
            return summarize_film_interval(self.before, snap(self.anchor,
                *(row(i+2, item) for i, item in enumerate(items))), include_last=True)
        self.assertEqual(trace(start, pulse, pulse, start, pulse)["pacing_tail"], [])
        active = trace(start, pulse, pulse)
        self.assertEqual(active["status"], "no_film_marker")
        self.assertEqual(active["playing_timing_counts"], {})
        timed = [pulse+b"_M"+str(i).encode() for i in range(5)]
        current = trace(timed[0], start, timed[1], start, *timed, timed[-1])
        self.assertEqual(current["playing_timing_counts"], {
            "no-write": 1, "neither-in-unit-range": 1, "length-only-in-unit-range": 1,
            "step-only-in-unit-range": 1, "both-in-unit-range": 2})
        self.assertEqual(current["continuous_playing"], 5)
        self.assertEqual(current["playing_bink_intervals"], {})
        def bink(*masks):
            return trace(start, *(timed[4]+b"_B"+m for m in masks))
        self.assertEqual(bink(b"15", b"0", b"5", b"10")["playing_bink_intervals"],
                         {"silent": 1, "activity": 2, "wait-held": 1, "next-held": 1,
                          "decode-return": 1, "next-return": 1})
        self.assertEqual(trace(start, timed[4], timed[4]+b"_B15", start,
                               timed[4]+b"_B15")["playing_bink_intervals"], {})
        key = "playing_mixer_intervals"
        self.assertEqual(bink(b"0", b"0")[key], {})
        self.assertEqual(bink(b"0_A7", b"0_A0", b"0_A3", b"0_A4", b"0_A7")[key],
                         {"no-activity": 1, "activity": 3, "render-return": 2,
                          "put-ok": 2, "put-failed": 2})
        mixed = timed[4]+b"_B0_A3"
        streams = "playing_stream_intervals"
        self.assertEqual(bink(b"0_A3_S15", b"0_A3_S1", b"0_A3_S2", b"0_A3_S12",
                              b"0_A3_S3")[streams], {
            "queued": 2, "completed": 2, "flush-call": 1, "pause-call": 1,
            "queue-only": 1, "complete-only": 1, "neither": 1, "both": 1})
        full = mixed+b"_S3"
        changes = "playing_callback_intervals"
        pulse_d = full+b"_D0"
        self.assertEqual(trace(start, full+b"_D7", pulse_d, full+b"_D7", full+b"_D1")[changes],
                         {"index-change": 2, "outside-playing": 1, "press": 1,
                          "changed": 2, "unchanged": 1})
        for gap in (start, full, pulse_d.replace(b"F0", b"F1"), full.replace(b"C4", b"C3")+b"_D2"):
            self.assertNotIn(changes, trace(start, pulse_d, gap, pulse_d))
        self.assertNotIn(changes, trace(start, pulse_d, pulse_d, start, pulse_d))
        for bad in (mixed+b"_D1", full+b"_D8", full+b"_D00", pulse_d+b"_D1"):
            self.assertEqual(trace(start, bad), {"status": "invalid_film_trace"})
        for gap in (full.replace(b"F0", b"F1"), full.replace(b"F0", b"F2"),
                    full.replace(b"C4", b"C3"), b"BO_FILM_SAMPLE_C4", start):
            resumed = trace(start, full, full, gap, full)
            self.assertEqual(resumed["continuous_playing"], 0, gap)
            self.assertEqual(resumed["playing_stream_mask_tail"], [])
            recovered = trace(start, full, full, gap, full, full)
            self.assertEqual(recovered["continuous_playing"], 1)
            self.assertEqual(recovered["playing_stream_mask_tail"], [3])
        self.assertEqual(trace(start, full, mixed, full)["playing_stream_mask_tail"], [])
        self.assertEqual(trace(start, *([full]*10), mixed+b"_S0")["playing_stream_mask_tail"],
                         [3]*7+[0])
        for gap in (mixed, full.replace(b"F0", b"F1"), full.replace(b"C4", b"C3"), start):
            self.assertEqual(trace(start, full, gap, full)[streams], {})
        for gap in (timed[4], full.replace(b"F0", b"F1")):
            self.assertEqual(trace(start, full, gap, full)["playing_bink_intervals"], {})
        for bad in (b"0_S1", b"0_A3_S16", b"0_A3_S00", b"0_A3_S2 private"):
            self.assertEqual(bink(bad), {"status": "invalid_film_trace"})
        for gap in (timed[4]+b"_B0", mixed.replace(b"F0", b"F1"), mixed.replace(b"C4", b"C3")):
            self.assertEqual(trace(start, mixed, gap, mixed)[key], {})
        self.assertEqual(trace(start, mixed, mixed, start, mixed)[key], {})
        for bad in (b"00", b"16", b"1 private", b"-1", b"0_A8", b"0_A00", b"0_A1 private"):
            self.assertEqual(bink(bad), {"status": "invalid_film_trace"})
        for bad in (pulse+b"_M5", timed[1].replace(b"C4", b"C2"), timed[4]+b" private"):
            self.assertEqual(trace(start, bad), {"status": "invalid_film_trace"})
        self.assertTrue(active["last_sample_paced"])
        self.assertFalse(trace(start, pulse, pulse, start)["last_sample_paced"])
        self.assertFalse(trace(start, pulse, pulse, b"BO_FILM_SAMPLE_C4")["last_sample_paced"])
        self.assertEqual(trace(start, b"BO_FILM_SAMPLE_C4", pulse)["pacing_tail"],
                         [dict(vblank="450+", focus="no-pause-seen", callbacks="150+")])
        tail = trace(start, *([pulse]*12), b"BO_FILM_SAMPLE_C4_V1_F2_T0")["pacing_tail"]
        self.assertEqual(len(tail), 8)
        self.assertEqual(tail[-1], dict(vblank="none", focus="paused", callbacks="1-14"))
        for bad in (pulse+b" private", pulse[:-1], pulse.replace(b"V3", b"V4")):
            self.assertEqual(trace(start, bad), {"status": "invalid_film_trace"})

    def test_pad_observation_is_role_specific_and_after_prepare(self):
        from scene_gap_summary import STORY_STEPS
        stamp = b"1795000000000 "
        before = Snapshot(ID, (self.anchor,), (stamp+b"ROOM_JOINED",))
        host = b"ORIGINAL_LOCAL_CONTROL_PAD_SHAPE_NO_INPUT_PROOF"
        guest = b"GUEST_LOCAL_CONTROL_PAD_SHAPE_ONLY"
        for role, own, other in (("host", host, guest), ("guest", guest, host)):
            prepare = STORY_STEPS[role][0][1]
            for codes, expected in (((own,), False), ((own, prepare), False),
                                    ((prepare, other), False), ((prepare, own), True)):
                after = Snapshot(ID, before.rows, before.room_rows+tuple(stamp+c for c in codes))
                result = summarize_story_interval(before, after, role)
                self.assertEqual(result["padAfterPrepare"], expected)
                self.assertFalse(result["pairedCommitOrder"])

    def test_guest_control_trace_never_sets_host_control_or_commit(self):
        stamp = b"1795000000000 "
        before = Snapshot(ID, (self.anchor,), (stamp+b"ROOM_JOINED",))
        after = Snapshot(ID, before.rows, before.room_rows + (
            stamp+b"GUEST_LOCAL_CONTROL_SCRIPTED", stamp+b"GUEST_LOCAL_CONTROL_PAD_SHAPE_ONLY"))
        guest = summarize_story_interval(before, after, "guest")
        self.assertEqual(guest["diagnostics"], ["guest-control-scripted", "guest-control-pad-shape-only"])
        self.assertFalse(guest["pairedCommitOrder"])
        self.assertEqual(summarize_story_interval(before, after, "host")["diagnostics"], [])

    def test_guest_world_gaps_are_role_scoped_and_never_commit(self):
        stamp = b"1795000000000 "
        before = Snapshot(ID, (self.anchor,), (stamp+b"ROOM_JOINED",))
        sampled = Snapshot(ID, before.rows, before.room_rows + (stamp+b"PAIR_GUEST_WORLD_REPEAT_EXPIRY",))
        hints = {r: summarize_story_interval(before, sampled, r)["diagnostics"]
                 for r in ("host", "guest")}
        self.assertEqual(hints, {"host": [], "guest": ["guest-world-repeat-expiry"]})
        gaps = ("receive-gap-over-350ms", "unavailable", "expired-at-selection", "repeat-expiry",
                "lost-during-pack", "advanced-during-pack")
        after = Snapshot(ID, before.rows, before.room_rows + tuple(
            stamp+b"PAIR_GUEST_WORLD_"+gap.upper().replace("-", "_").encode() for gap in gaps))
        guest = summarize_story_interval(before, after, "guest")
        self.assertEqual(guest["diagnostics"], ["guest-world-"+gap for gap in gaps])
        self.assertFalse(guest["pairedCommitOrder"])
        self.assertEqual(summarize_story_interval(before, after, "host")["diagnostics"], [])
        mixed = Snapshot(ID, before.rows, after.room_rows + (
            stamp+b"PAIR_HOST_WORLD_SOURCE_GAP_OVER_350MS", stamp+b"HOST_QUEUED_WORLD_EXPIRED"))
        self.assertEqual(summarize_story_interval(before, mixed, "guest"), guest)
        self.assertEqual(summarize_story_interval(before, mixed, "host")["diagnostics"],
                         ["host-world-source-gap-over-350ms", "host-queued-world-expired"])

    def test_resource_success_types_are_scoped_without_folder_export(self):
        from scene_gap_summary import resource_open_hint
        level = b"BO_STAGE_RESOURCE_OPEN_LEVEL_00_TYPE_0_NOT_SCENE"
        unit = level.replace(b"TYPE_0", b"TYPE_1")
        before = snap(row(0, level), self.anchor)
        def hint(*messages):
            return resource_open_hint(before, snap(*before.rows,
                *(row(i+2, msg) for i, msg in enumerate(messages))))
        self.assertEqual(hint(), "no-marker")
        self.assertEqual(hint(unit), "unit-only")
        self.assertEqual(hint(level, level), "level-only")
        self.assertEqual(hint(unit, b"[    1.250] "+level), "both-types-same-folder")
        self.assertEqual(hint(unit, level.replace(b"00", b"01")), "mixed-folders")
        for invalid in ([unit+b" private"], [unit.replace(b"00", b"02")], [unit]*17):
            self.assertEqual(hint(*invalid), "invalid-resource-trace")

    def test_second_movie_check_requires_launch_only_and_unpressed_film(self):
        from scene_gap_summary import second_movie_check, STORY_STEPS, STORY_DIAGNOSTICS
        prefix = b"1795000000000 "
        before = Snapshot(ID, (self.anchor,), (prefix+b"ROOM_JOINED",))
        launch = b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1"
        film = b"original_skip_video stage=1 pressed=0 skipoption=1 background=0 state=2 intro=0"
        diag = dict(STORY_DIAGNOSTICS)
        for role in ("guest", "host"):
            down = b"input_native_loose category=96 down=1"
            up = down[:-1]+b"0"
            on = b"input_merged_original_pad_poll0 a=1 start=0 neutral=0"
            off = b"input_merged_original_pad_poll0 a=0 start=0 neutral=1"
            def check(*native, extra=(), identity=ID, edges=(down, on, up, off), anchor=before):
                native += edges
                codes = (STORY_STEPS[role][0][1], diag["difficulty-normal"], diag["menu-confirm"], *extra)
                after = Snapshot(identity, (self.anchor, *(row(i+2, msg) for i, msg in enumerate(native))),
                                 before.room_rows + tuple(prefix+c for c in codes))
                return second_movie_check(before, after, role, anchor)
            self.assertEqual(check(launch, film), "eligible")
            self.assertEqual(check(film, launch), "film-unconfirmed")
            prefilter = film.replace(b"stage=1", b"stage=0")
            self.assertEqual(check(film, launch, prefilter), "film-unconfirmed")
            ended_state = prefilter.replace(b"state=2", b"state=1")
            self.assertEqual(check(launch, film, ended_state, prefilter), "film-unconfirmed")
            self.assertEqual(check(launch, film, ended_state, prefilter, film), "eligible")
            direct = b"BO_STAGE_RESOURCE_OPEN_LEVEL_00_TYPE_0_NOT_SCENE"
            for marker in (direct, direct.replace(b"TYPE_0", b"TYPE_1"),
                           b"[    1.250] " + direct, direct + b" private"):
                self.assertEqual(check(launch, film, marker), "resource-open-or-invalid")
            self.assertEqual(check(launch, film, edges=(down, up, on, off)), "eligible")
            self.assertEqual(check(launch, film, anchor=None), "release-unconfirmed")
            for edges in ((), (down, on, up), (up, on, down, off), (down, up),
                          (down, on, up, off, down), (down, on, up, off, on),
                          (down, on, up, off, down.replace(b"96", b"108")),
                          (down, on, up, off, on.replace(b"a=1 start=0", b"a=0 start=1"))):
                self.assertEqual(check(launch, film, edges=edges), "release-unconfirmed")
            early = Snapshot(ID, (self.anchor, row(2, launch), row(3, film),
                                  row(4, down), row(5, on), row(6, up), row(7, off)))
            self.assertEqual(check(launch, film, anchor=early), "release-unconfirmed")
            self.assertEqual(check(launch, film, launch.replace(b"R4", b"R5")), "launch-only-unconfirmed")
            self.assertEqual(check(launch, film, extra=(STORY_STEPS[role][1][1],)), "story-unconfirmed")
            self.assertEqual(check(launch, film, identity=(b"9", b"9", b"other")), "story-unconfirmed")
            self.assertEqual(check(launch, film.replace(b"pressed=0", b"pressed=1"), film), "film-unconfirmed")
            ended = film.replace(b"stage=1", b"stage=0").replace(b"state=2", b"state=1")
            self.assertEqual(check(launch, film, ended), "film-unconfirmed")
            self.assertEqual(check(launch, *([film]*32)), "film-unconfirmed")

    def test_body_gpu_results_are_delayed_scoped_and_bounded(self):
        from scene_gap_summary import body_gpu_interval
        before = snap(row(0, b"BO_BODY_GPU_PASSED"), self.anchor)
        def result(*events):
            return body_gpu_interval(before, snap(*before.rows,
                *(row(i+2, b"BO_BODY_GPU_"+msg) for i, msg in enumerate(events))))
        self.assertEqual(result()["status"], "no-marker")
        self.assertEqual(result(b"ZERO", b"REPLAY", b"UNUSED", b"UNAVAILABLE"),
                         dict(status="observed", replay=1, passed=0, zero=1, unused=1, unavailable=1))
        self.assertEqual(result(*([b"PASSED"]*96))["passed"], 96)
        for events in ([b"ZERO"]*96+[b"PASSED"], [b"REPLAY"]*97, [b"PASSED private"]):
            self.assertEqual(result(*events), {"status": "invalid-gpu-trace"})
        self.assertEqual(body_gpu_interval(before, snap(self.anchor))["status"], "anchor_unavailable")

    def test_touch_look_counts_are_independent_scoped_and_bounded(self):
        from scene_gap_summary import touch_look_interval
        markers = [b"BO_TOUCH_LOOK_C%d" % i for i in range(4)]
        before = snap(row(0, markers[3]), self.anchor)
        def result(*events):
            return touch_look_interval(before, snap(*before.rows,
                *(row(i+2, msg) for i, msg in enumerate(events))))
        self.assertEqual(result()["status"], "no-marker")
        self.assertEqual(result(*markers, b"[    1.250] "+markers[1]),
                         dict(status="observed", look_down=1, stale=2, inactive=1, passed=1))
        self.assertEqual(result(*([markers[1]]*48), markers[3])["passed"], 1)
        stick = b"BO_GUEST_STICK_RX"
        self.assertEqual(result(stick, stick)["stick_rx"], 2)
        self.assertEqual(result(stick)["passed"], 0)
        self.assertEqual(result(*([stick]*48))["observed_caps"], ["stick_rx"])
        for bad in ([stick]*49, [stick+b" private"]):
            self.assertEqual(result(*bad), {"status": "invalid-look-trace"})
        for bad in ([markers[0]+b" private"], [markers[2]]*49, [b"BO_TOUCH_LOOK_C4"]):
            self.assertEqual(result(*bad), {"status": "invalid-look-trace"})
        self.assertEqual(touch_look_interval(before, snap(self.anchor))["status"], "anchor_unavailable")

    def test_retained_touch_budget_does_not_count_old_gestures(self):
        from scene_gap_summary import touch_look_interval
        passed = b"BO_TOUCH_LOOK_C3"
        before = snap(*(row(i, passed) for i in range(48)), self.anchor)
        empty = touch_look_interval(before, before)
        self.assertEqual(empty["status"], "no-marker-cap-observed")
        self.assertEqual(empty["observed_caps"], ["passed"])
        self.assertEqual(empty["passed"], 0)
        stale = snap(*before.rows, row(50, b"BO_TOUCH_LOOK_C1"))
        interval = touch_look_interval(before, stale)
        self.assertEqual((interval["stale"], interval["passed"]), (1, 0))
        self.assertEqual(interval["observed_caps"], ["passed"])
        self.assertEqual(touch_look_interval(before, snap(*before.rows, row(51, passed))),
                         {"status": "invalid-look-trace"})

    def test_exclusion_directions_remain_single_clip_samples(self):
        from scene_gap_summary import clip_history
        labels = "OUTSIDE BEHIND OFF_LEFT OFF_RIGHT OFF_BELOW OFF_ABOVE BEFORE_NEAR BEYOND_FAR".split()
        codes = [b"PAIR_CLIP_SAMPLE_"+label.encode() for label in labels]
        self.assertEqual(clip_history(codes[:2]), {"count": 2, "tail": ["outside", "behind"]})
        self.assertEqual(clip_history(codes), {"count": 8, "tail": [
            "off-left", "off-right", "off-below", "off-above", "before-near", "beyond-far"]})
        self.assertEqual(clip_history(codes*45)["count"], 360)
        self.assertEqual(clip_history(codes*46), {"status": "invalid-clip-history"})

    def test_clip_history_is_ordered_bounded_and_scoped(self):
        prefix = b"1795000000000 PAIR_CLIP_SAMPLE_"
        before = Snapshot(ID, (), (prefix + b"INSIDE", b"1795000000001 ROOM_JOINED"))
        def report(*labels):
            after = Snapshot(ID, (), before.room_rows + tuple(prefix + label for label in labels))
            return summarize_story_interval(before, after, "guest")
        self.assertEqual(report()["clip_history"], {"count": 0, "tail": []})
        result = report(b"EYE", b"OUTSIDE", b"OUTSIDE", b"DEPTH", b"VERTICAL",
                        b"BOTH_AXES", b"INSIDE")
        self.assertEqual(result["clip_history"], {"count": 7, "tail": [
            "outside", "outside", "depth", "vertical", "both-axes", "inside"]})
        self.assertFalse(result["pairedCommitOrder"])
        self.assertEqual(report(*([b"INSIDE"]*360))["clip_history"],
                         {"count": 360, "tail": ["inside"]*6})
        for labels in ([b"PRIVATE"], [b"INSIDE"]*361):
            self.assertEqual(report(*labels)["clip_history"], {"status": "invalid-clip-history"})
        self.assertNotIn("clip_history", summarize_story_interval(
            before, Snapshot(ID, (), (prefix+b"OUTSIDE",)), "guest"))

    def test_actor_capacity_hints_are_host_only_and_never_readiness(self):
        from scene_gap_summary import HOST_ACTOR_DIAGNOSTICS
        row = b"1795000000000 "
        before = Snapshot(ID, (), (row + b"ROOM_JOINED",))
        self.assertEqual(len(set(HOST_ACTOR_DIAGNOSTICS)), 23)
        for name, code in HOST_ACTOR_DIAGNOSTICS:
            after = Snapshot(ID, (), before.room_rows + (row + code,))
            report = summarize_story_pair(before, after, before, after)
            self.assertEqual(report["host"]["diagnostics"], [name])
            self.assertEqual(report["guest"]["diagnostics"], [])
            self.assertFalse(report["host"]["pairedCommitOrder"])
            self.assertFalse(report["shared_gameplay_verified"])
            self.assertNotIn(code.decode(), json.dumps(report))
        after = Snapshot(ID, (), before.room_rows + (
            row + b"ORIGINAL_HOST_EXTRA_ACTOR_GATE_NO_SAFE_PHYSICS_CAPACITY",
            row + b"ORIGINAL_HOST_EXTRA_ACTOR_GATE_SOURCE_ELIGIBLE_NO_GAMEPLAY_ACTOR"))
        self.assertEqual(summarize_story_interval(before, after, "host")["diagnostics"],
                         ["actor-no-physics-capacity", "actor-eligible-no-actor"])

    def test_render_submission_is_role_specific_not_commit_or_visibility(self):
        marker = b"ORIGINAL_REMOTE_HUMAN_MARKER_RENDER_SUBMITTED"
        def journal(*codes, identity=ID):
            return Snapshot(identity, (), tuple(
                b"1795000000000 " + code for code in codes))
        base = (marker, b"JOIN_CONNECTED")
        before = journal(*base)
        host = journal(*base, b"STORY_HOST_PREPARED",
                       b"STORY_HOST_COMMITTED", marker)
        guest = journal(*base, b"STORY_GUEST_PREPARED",
                        b"STORY_GUEST_COMMITTED")
        result = summarize_story_pair(before, host, before, guest)
        self.assertIn("remote-human-render-submitted", result["host"]["diagnostics"])
        self.assertNotIn("remote-human-render-submitted", result["guest"]["diagnostics"])
        self.assertEqual(result["host"]["furthestChecklistEvidence"], "commit")
        self.assertEqual(result["guest"]["furthestChecklistEvidence"], "commit")
        self.assertEqual(result["host"]["firstUnobserved"], "local-scene-qualified")
        self.assertFalse(result["guest"]["absenceProvesFailure"])
        self.assertFalse(result["shared_gameplay_verified"])
        # A marker alone does not establish any unobserved story milestone.
        guest_only_marker = journal(*base, marker)
        result = summarize_story_pair(before, host, before, guest_only_marker)
        self.assertEqual(result["guest"]["observedChecklist"], [])
        self.assertIsNone(result["guest"]["furthestChecklistEvidence"])
        self.assertEqual(result["guest"]["firstUnobserved"], "prepare")
        self.assertIn("remote-human-render-submitted", result["guest"]["diagnostics"])
        self.assertFalse(result["shared_gameplay_verified"])
        self.assertNotIn("1795000000000", json.dumps(result))
        self.assertNotIn("11111111-2222", json.dumps(result))

    def test_render_submission_does_not_survive_invalid_story_interval(self):
        a = b"1795000000000 JOIN_CONNECTED"
        marker = b"1795000000001 ORIGINAL_REMOTE_HUMAN_MARKER_RENDER_SUBMITTED"
        before = Snapshot(ID, (), (a,))
        def report(*rows, identity=ID):
            return summarize_story_interval(before, Snapshot(identity, (), rows), "host")
        for after, status in (
                ((marker,), "anchor_unavailable"),
                ((a, a, marker), "anchor_unavailable"),
                ((a, marker, b"1795000000002 STORY_HOST_ABORTED"),
                 "reset_or_multiple_attempts"),
                ((a, marker, b"1795000000002 ROOM_LOG_EVENTS_DROPPED"),
                 "events_dropped"),
                ((a, marker, b"1795000000002 STORY_GUEST_COMMITTED"),
                 "mixed_role_markers"),
                ((a, marker + b" private"), "invalid_journal")):
            self.assertEqual(report(*after), {"status": status})
        self.assertEqual(report(a, marker, identity=(b"999", ID[1], ID[2])),
                         {"status": "process_changed"})
        self.assertEqual(report(a, marker + b"_UNKNOWN")["status"],
                         "no_story_marker_observed")

    def test_objective_diagnostics_are_role_specific_and_not_acceptance(self):
        def journal(*codes, identity=ID):
            return Snapshot(identity, (), tuple(
                b"1795000000000 " + code for code in codes))
        old = b"OBJECTIVE_GUEST_SOURCE_UNAVAILABLE_AT_READY"
        base = (old, b"JOIN_CONNECTED")
        before = journal(*base)
        host = journal(*base, b"OBJECTIVE_HOST_FIRST_PART_SENT",
                       b"OBJECTIVE_GUEST_COMPLETED")
        guest = journal(*base, b"OBJECTIVE_GUEST_STARTED",
                        b"OBJECTIVE_GUEST_COMPLETED",
                        b"OBJECTIVE_GUEST_REJECTED",
                        b"ORIGINAL_GUEST_OBJECTIVE_ACTIVATION_READBACK_VERIFIED",
                        b"ORIGINAL_GUEST_SIMPLE_OBJECTIVE_COMPLETION_READBACK_FAILED",
                        b"OBJECTIVE_HOST_FIRST_PART_SENT")
        report = summarize_story_pair(before, host, before, guest)
        self.assertEqual(report["host"]["diagnostics"], ["objective-first-part-sent"])
        self.assertEqual(report["guest"]["diagnostics"], [
            "objective-assembly-started", "objective-assembly-completed",
            "objective-assembly-rejected", "objective-activation-readback-verified",
            "objective-completion-readback-failed"])
        for role in ("host", "guest"):
            self.assertEqual(report[role]["observedChecklist"], [])
            self.assertIsNone(report[role]["furthestChecklistEvidence"])
            self.assertFalse(report[role]["absenceProvesFailure"])
        self.assertFalse(report["shared_gameplay_verified"])
        self.assertNotIn("1795000000000", json.dumps(report))
        self.assertNotIn("11111111-2222", json.dumps(report))

    def test_objective_diagnostics_keep_existing_interval_guards(self):
        a = b"1795000000000 JOIN_CONNECTED"
        marker = b"1795000000001 OBJECTIVE_GUEST_SOURCE_UNAVAILABLE_AT_READY"
        before = Snapshot(ID, (), (a,))
        def report(*rows, identity=ID):
            return summarize_story_interval(before, Snapshot(identity, (), rows), "guest")
        other = (b"1795000000002 ORIGINAL_GUEST_OBJECTIVE_ACTIVATION_READBACK_FAILED",
                 b"1795000000003 ORIGINAL_GUEST_SIMPLE_OBJECTIVE_COMPLETION_READBACK_VERIFIED")
        self.assertEqual(report(a, marker, *other)["diagnostics"], [
            "objective-source-unavailable", "objective-activation-readback-failed",
            "objective-completion-readback-verified"])
        for after, status in (
                ((marker,), "anchor_unavailable"),
                ((a, a, marker), "anchor_unavailable"),
                ((a, marker, b"1795000000002 STORY_GUEST_ABORTED"), "reset_or_multiple_attempts"),
                ((a, marker, b"1795000000002 ROOM_LOG_EVENTS_DROPPED"), "events_dropped"),
                ((a, marker, b"1795000000002 STORY_HOST_COMMITTED"), "mixed_role_markers"),
                ((a, marker + b" private"), "invalid_journal")):
            self.assertEqual(report(*after), {"status": status})
        self.assertEqual(report(a, marker, identity=(b"999", ID[1], ID[2])),
                         {"status": "process_changed"})
        self.assertEqual(report(a, marker + b"_UNKNOWN")["status"],
                         "no_story_marker_observed")

    def test_original_part_diagnostics_distinguish_local_queue_inbox_and_apply(self):
        def journal(*codes):
            return Snapshot(ID, (), tuple(b"1795000000000 " + code for code in codes))
        local = b"ORIGINAL_AUTHORED_PROP_PART_DEPLETION_OBSERVED"
        queued = b"ORIGINAL_HOST_PROP_OFFER_ROOM_QUEUED"
        inbox = b"ORIGINAL_GUEST_HOST_OBJECT_EVENT_INBOX_NOT_NATIVE_DOOR_APPLIED"
        matched = b"ORIGINAL_GUEST_HOST_PART_PRESTATE_MATCHED_NO_WRITE"
        applied = b"ORIGINAL_GUEST_PART_APPLY_READBACK_VERIFIED"
        base = (local, applied, b"JOIN_CONNECTED")
        before = journal(*base)
        host = journal(*base,
                       b"ORIGINAL_HOST_PROP_OFFER_NATIVE_SCOPE_REJECTED",
                       b"ORIGINAL_HOST_PROP_OFFER_JNI_UNAVAILABLE",
                       b"ORIGINAL_HOST_PROP_OFFER_ROOM_REJECTED", queued, inbox)
        guest = journal(*base, local, inbox,
                        b"ORIGINAL_GUEST_HOST_PART_IDENTITY_WAITING",
                        b"ORIGINAL_GUEST_HOST_PART_PRESTATE_DIFFERS",
                        matched, b"ORIGINAL_GUEST_PART_AUTHORITY_CHECK_REJECTED",
                        queued)
        report = summarize_story_pair(before, host, before, guest)
        self.assertEqual(report["host"]["diagnostics"], [
            "prop-offer-native-scope-rejected", "prop-offer-jni-unavailable",
            "prop-offer-room-rejected", "prop-offer-room-queued"])
        self.assertEqual(report["guest"]["diagnostics"], [
            "local-prop-part-depletion-observed", "host-object-inbox-observed",
            "host-part-identity-waiting", "host-part-prestate-differs",
            "host-part-prestate-matched-no-write", "part-authority-check-rejected"])
        # An observed apply on a later valid interval remains diagnostic,
        # even when a quarantine is also reported and no story marker exists.
        after = journal(*base, applied, b"ORIGINAL_GUEST_PART_APPLY_QUARANTINED")
        report = summarize_story_pair(before, host, before, after)
        self.assertEqual(report["guest"]["diagnostics"], [
            "part-apply-readback-verified", "part-apply-quarantined"])
        for role in ("host", "guest"):
            self.assertEqual(report[role]["observedChecklist"], [])
            self.assertIsNone(report[role]["furthestChecklistEvidence"])
            self.assertFalse(report[role]["absenceProvesFailure"])
        self.assertFalse(report["shared_gameplay_verified"])
        self.assertNotIn("1795000000000", json.dumps(report))
        self.assertNotIn("11111111-2222", json.dumps(report))

    def test_original_part_diagnostics_keep_existing_interval_guards(self):
        a = b"1795000000000 JOIN_CONNECTED"
        marker = b"1795000000001 ORIGINAL_HOST_PROP_OFFER_ROOM_QUEUED"
        before = Snapshot(ID, (), (a,))
        def report(*rows, identity=ID):
            return summarize_story_interval(before, Snapshot(identity, (), rows), "host")
        self.assertEqual(report(a, marker)["diagnostics"], ["prop-offer-room-queued"])
        for after, status in (
                ((marker,), "anchor_unavailable"),
                ((a, a, marker), "anchor_unavailable"),
                ((a, marker, b"1795000000002 STORY_HOST_ABORTED"), "reset_or_multiple_attempts"),
                ((a, marker, b"1795000000002 ROOM_LOG_EVENTS_DROPPED"), "events_dropped"),
                ((a, marker, b"1795000000002 STORY_GUEST_COMMITTED"), "mixed_role_markers"),
                ((a, marker + b" private"), "invalid_journal")):
            self.assertEqual(report(*after), {"status": status})
        self.assertEqual(report(a, marker, identity=(b"999", ID[1], ID[2])),
                         {"status": "process_changed"})
        self.assertEqual(report(a, marker + b"_UNKNOWN")["status"],
                         "no_story_marker_observed")

    def test_gate_masks_are_role_specific_and_anchor_bounded(self):
        earlier = row(0, b"OriginalSceneGate mask=8191")
        before = snap(earlier, self.anchor)
        host = snap(earlier, self.anchor, row(2, b"OriginalSceneGate mask=4095"),
                    row(3, V2), row(4, b"OriginalSceneGate mask=4095"))
        guest = snap(self.anchor, row(5, b"OriginalSceneGate mask=0"))
        # Use the same retained suffix, with an independent guest baseline.
        report = summarize_gate_pair(before, host, self.before, guest)
        self.assertEqual(report["host"]["report_count"], 2)
        self.assertEqual(report["host"]["reports"][0]["mask"], 4095)
        self.assertEqual(report["host"]["reports"][0]["count"], 2)
        self.assertEqual(report["host"]["reports"][0]["predicates_false"], ["local-run-gate"])
        self.assertEqual(report["host"]["reports"][0]["predicates_true"], [
            "episode-nonzero", "stream-same-episode", "resource-pair-generation",
            "resource-pair-fresh", "nonfrontend-player-stable", "running-phase",
            "core-identity-readable", "core-level-equals-stream",
            "core-stage-equals-stream", "resource-pair-retained",
            "phase-qualified", "look-source-matched"])
        self.assertEqual(report["guest"]["reports"][0]["predicates_true"], [])
        self.assertEqual(len(report["guest"]["reports"][0]["predicates_false"]), 13)
        self.assertFalse(report["shared_gameplay_verified"])
        self.assertEqual(summarize_interval(before, host)["report_count"], 1)
        full = summarize_gate_interval(self.before, snap(
            self.anchor, row(2, b"OriginalSceneGate mask=8191")))
        self.assertEqual(full["reports"][0]["predicates_false"], [])
        self.assertEqual(len(full["reports"][0]["predicates_true"]), 13)
        self.assertNotIn("12:00:00", json.dumps(report))
        self.assertNotIn("11111111-2222", json.dumps(report))
        self.assertNotIn("private text", json.dumps(report))

    def test_gate_masks_fail_closed_independently_of_v2(self):
        valid = b"OriginalSceneGate mask=1"
        for invalid in (b"OriginalSceneGate mask=8192",
                        b"OriginalSceneGate mask=01",
                        b"OriginalSceneGate mask=-1",
                        b"OriginalSceneGate mask=1 private",
                        b"OriginalSceneGate mask=12345"):
            after = snap(self.anchor, row(2, valid), row(3, V2), row(4, invalid))
            self.assertEqual(summarize_gate_interval(self.before, after),
                {"status": "invalid_marker", "reports": [], "report_count": 0})
            self.assertEqual(summarize_interval(self.before, after)["report_count"], 1)
        after = snap(self.anchor, *(row(i, valid) for i in range(2, 19)))
        self.assertEqual(summarize_gate_interval(self.before, after)["status"],
                         "marker_limit_exceeded")
        for after in (snap(row(2, valid)), snap(self.anchor, self.anchor, row(2, valid))):
            self.assertEqual(summarize_gate_interval(self.before, after)["status"],
                             "anchor_unavailable")
        self.assertEqual(summarize_gate_interval(self.before, snap(
            self.anchor, row(2, valid), identity=(b"124", ID[1], ID[2])))["status"],
            "process_changed")
        self.assertEqual(summarize_gate_interval(self.before, snap(
            self.anchor, row(2, valid, b"999")))["status"], "invalid_snapshot")
        self.assertEqual(summarize_gate_interval(self.before, snap(
            self.anchor, row(2, b"unrelated " + valid)))["status"],
            "no_scene_gate_marker_observed")
        malformed_v2 = snap(self.anchor, row(2, valid), row(3, V2 + b" extra"))
        self.assertEqual(summarize_gate_interval(self.before, malformed_v2)["report_count"], 1)
        self.assertEqual(summarize_interval(self.before, malformed_v2)["status"], "invalid_marker")

    def test_optional_journal_read_inside_identity_bracket(self):
        calls = []
        journal = b"1795000000000 JOIN_CONNECTED\n"
        def read(*args):
            calls.append(args)
            if args[1] == "pidof": return b"123"
            if args[-1].endswith("/stat"):
                return b"123 (app) S " + b"0 "*18 + b"456 0"
            if args[-1].endswith("boot_id"): return BOOT
            if args[0] == "exec-out": return journal
            return self.anchor + b"\n"
        result = capture_snapshot(read, "test.app", include_room_journal=True)
        self.assertEqual(result.room_rows, (journal.rstrip(b"\n"),))
        self.assertEqual(result.rows, (self.anchor,))
        call = next(i for i, args in enumerate(calls) if args[0] == "exec-out")
        pids = [i for i, args in enumerate(calls) if args[1] == "pidof"]
        self.assertTrue(pids[0] < call < pids[1])
        self.assertEqual(calls[call][1:4], ("head", "-c", "196694"))
        journal += (b"1795000000001 " + b"A"*70 + b"\n")*2313
        full = capture_snapshot(read, "test.app", include_room_journal=True)
        self.assertEqual(len(full.room_rows), 2314)
        self.assertEqual(full.room_rows[:1], result.room_rows)
        journal += b"1795000000002 " + b"B"*70 + b"\n"
        self.assertEqual(capture_snapshot(read, "test.app", include_room_journal=True).room_rows, ())
        journal = b"1795000000000 JOIN_CONNECTED"  # partial write; no journal evidence
        self.assertEqual(capture_snapshot(read, "test.app", include_room_journal=True).room_rows, ())
        journal = b"x"*196694
        self.assertEqual(capture_snapshot(read, "test.app", include_room_journal=True).room_rows, ())
        self.assertEqual(capture_snapshot(read, "test.app").room_rows, ())

    def test_capture_checks_identity_before_and_after_and_filters(self):
        calls = []
        def read(*args):
            calls.append(args)
            if args[1] == "pidof": return b"123\n"
            if args[-1].endswith("/stat"):
                return b"123 (a tricky ) name) S " + b"0 "*18 + b"456 0\n"
            if args[-1].endswith("boot_id"): return BOOT
            return self.anchor + b"\n" + row(2, V2, b"999") + b"\n"
        result = capture_snapshot(read, "test.app")
        self.assertEqual(result.identity, ID)
        self.assertEqual(result.rows, (self.anchor,))
        self.assertEqual(sum(c[1] == "pidof" for c in calls), 2)
        self.assertIn(("logcat", "-b", "main", "-d", "-v", "threadtime", "--pid=123", "BLACK:I", "*:S"), calls)
        self.assertFalse(any("-c" in c for c in calls))

    def test_snapshot_failure_phase_is_private_and_does_not_retry(self):
        from unittest.mock import Mock
        stat = b"123 (private) S " + b"0 "*18 + b"456 0"
        reads = [b"123", stat, BOOT, self.anchor, b"", b"123", stat, BOOT]
        phases = ["before-pid", "before-stat", "before-boot", "logcat", "journal",
                  "after-pid", "after-stat", "after-boot"]
        for i, phase in enumerate(phases):
            for exc, status in ((subprocess.TimeoutExpired("private", 10), "timeout"),
                                (subprocess.CalledProcessError(1, "private"), "nonzero"),
                                (OSError("private"), "read-error")):
                data = reads.copy()
                data[i] = exc
                read = Mock(side_effect=data)
                out = {"stale": "private"}
                result = capture_snapshot(read, "private", include_room_journal=True, diagnostic=out)
                if phase == "journal":
                    self.assertEqual(result, snap(self.anchor))
                    self.assertEqual(out, dict(step="rows", status="observed", native=True,
                                               journal=False, journal_read_failed=True))
                    self.assertEqual(read.call_count, 8)
                else:
                    self.assertIsNone(result)
                    expected = dict(step=phase, status=status)
                    if status == "nonzero":
                        expected["adb_exit"] = 1
                    self.assertEqual(out, expected)
                    self.assertEqual(read.call_count, i+1)
        for i, value, status in ((0, b"123 124", "invalid"), (3, b"", "no-rows"),
                                 (6, stat.replace(b"456", b"457"), "identity-changed")):
            data = reads.copy()
            data[i] = value
            out = {}
            self.assertIsNone(capture_snapshot(Mock(side_effect=data), "private",
                                               include_room_journal=True, diagnostic=out))
            self.assertEqual(out["status"], status)
            self.assertNotIn("private", str(out))

    def test_capture_fails_closed_on_invalid_process_or_read_failure(self):
        self.assertIsNone(capture_snapshot(lambda *a: b"123 124", "test.app"))
        def error(*args): raise subprocess.CalledProcessError(1, args)
        self.assertIsNone(capture_snapshot(error, "test.app"))
        calls = 0
        def restart(*args):
            nonlocal calls
            if args[1] == "pidof":
                calls += 1
                return b"123" if calls == 1 else b"124"
            if args[-1].endswith("/stat"): return b"123 (app) S " + b"0 "*18 + b"456 0"
            if args[-1].endswith("boot_id"): return BOOT
            return self.anchor
        self.assertIsNone(capture_snapshot(restart, "test.app"))


if __name__ == "__main__":
    unittest.main()
