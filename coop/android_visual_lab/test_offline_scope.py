import unittest
from local_preview import ARM, SCENE, DRAW, LABEL, button, motion, phase
from scene_gap_summary import Snapshot


def snap(*events, pid=1):
    return Snapshot((pid,), (), tuple(b"1797750840696 "+e for e in (b"ROOM_IDLE", *events)))


class OfflineScope(unittest.TestCase):
    def test_long_intro_keeps_scene_and_process_scope(self):
        from local_preview import observe
        from unittest.mock import patch, Mock
        for invalid in (snap(ARM), snap(ARM, SCENE, DRAW, pid=2),
                        snap(ARM, SCENE, b"APP_ACTIVITY_PAUSED", DRAW)):
            report, device = {}, Mock()
            with patch("local_preview.time.sleep"), patch("local_preview.capture_scene_snapshot",
                    side_effect=[snap(ARM, SCENE), invalid]), self.assertRaisesRegex(RuntimeError,"journal changed"):
                observe(device, snap(), report, wait_pad=True)
            self.assertTrue(report["waiting_for_pad"])
            device.capture.assert_not_called()

    def test_displacements_keep_unknown_and_separate_missing_frames(self):
        from local_preview import displacement_counts
        def pose(x):
            return (960,540,x,400,{})
        counts = displacement_counts([pose(100),pose(110),None,pose(80),pose(71),pose(73)])
        self.assertEqual(counts, {"left":1, "right":1, "unknown":2,
                                  "stable-samples":0, "changed-samples":0})

    def test_settle_revalidates_before_capture(self):
        from local_preview import observe
        from unittest.mock import patch, Mock
        device = Mock()
        current = snap(ARM, SCENE, DRAW)
        for invalid in (snap(ARM, SCENE, DRAW, b"APP_ACTIVITY_PAUSED"), snap(ARM, SCENE, DRAW, pid=2)):
            with patch("local_preview.time.sleep"), patch("local_preview.capture_scene_snapshot",
                    side_effect=[current, invalid]), self.assertRaisesRegex(RuntimeError, "settling invalidated"):
                observe(device, snap(), {}, settle=True)
        device.capture.assert_not_called()

    def test_private_target_categories_only(self):
        from scene_gap_summary import preview_target_interval
        def log(*events):
            rows = tuple(b"12-20 07:32:30.000 123 456 I BLACK: "+code
                         for code in (b"anchor", *events))
            return Snapshot((b"123",), rows)
        hit, empty = b"BO_PREVIEW_ZERO_INVERSE_HIT", b"BO_PREVIEW_ZERO_BOTH_EMPTY"
        self.assertEqual(preview_target_interval(log(), log(hit, empty))["counts"],
                         {"ZERO_INVERSE_HIT": 1, "ZERO_BOTH_EMPTY": 1})
        self.assertEqual(preview_target_interval(log(), log(*([hit, empty]*6), hit)),
                         {"status": "invalid-preview-trace"})
        result = preview_target_interval(log(), log(b"BO_PREVIEW_DRAW_EXACT",
            b"BO_PREVIEW_TARGET_OTHER", b"BO_PREVIEW_FRONT_MISS", b"BO_PREVIEW_DISPLAY_1",
            b"BO_PREVIEW_LAYER_COMPOSED", b"BO_PREVIEW_DEPTH_FAR_BLOCKED",
            b"BO_PREVIEW_DEPTH_FAR_VISIBLE", b"BO_PREVIEW_DEPTH_FAR_MIXED",
            b"BO_PREVIEW_BASE_MIXED", b"BO_PREVIEW_BANDS_LOW_DETAIL",
            b"BO_PREVIEW_PRIOR_NONE", b"BO_PREVIEW_LATER_DRAW"))
        self.assertEqual(result["counts"], dict(DRAW_EXACT=1, TARGET_OTHER=1,
                                                FRONT_MISS=1, DISPLAY_1=1, LAYER_COMPOSED=1,
                                                DEPTH_FAR_BLOCKED=1, DEPTH_FAR_VISIBLE=1,
                                                DEPTH_FAR_MIXED=1, BASE_MIXED=1, BANDS_LOW_DETAIL=1,
                                                PRIOR_NONE=1, LATER_DRAW=1))
        reuse = b"BO_PREVIEW_CACHE_REUSED"
        self.assertEqual(preview_target_interval(log(), log(*([b"BO_PREVIEW_LAYER_COMPOSED"]*12), reuse)),
                         {"status": "observed", "counts": {"LAYER_COMPOSED": 12, "CACHE_REUSED": 1}})
        for invalid in ([reuse, reuse], [b"BO_PREVIEW_PRIVATE"], [b"BO_PREVIEW_DRAW_MISS"]*13,
                        [b"BO_PREVIEW_PRIOR_DRAW"]*13, [b"BO_PREVIEW_LATER_CLEAR"]*13,
                        [b"BO_PREVIEW_LAYER_COMPOSED"]*13, [b"BO_PREVIEW_DEPTH_NO_BASE"]*13):
            self.assertEqual(preview_target_interval(log(), log(*invalid)),
                             {"status": "invalid-preview-trace"})

    def test_scope(self):
        events = (ARM, SCENE, DRAW)
        for i, state in enumerate(("waiting", "armed", "scene", "draw")):
            self.assertEqual(phase(snap(), snap(*events[:i])), state)
        for event in (ARM, DRAW, b"STORY_HOST_PREPARED", b"APP_ACTIVITY_PAUSED",
                      b"ROOM_LOG_EVENTS_DROPPED", b"ORIGINAL_LOCAL_RUNNING_SCENE_REVOKED"):
            self.assertEqual(phase(snap(), snap(*events, event)), "invalid")
        self.assertEqual(phase(snap(), snap(*events, pid=2)), "invalid")
        self.assertEqual(phase(snap(), snap(ARM, DRAW, SCENE)), "invalid")
        self.assertEqual(phase(snap(ARM), snap(SCENE, DRAW)), "invalid")

    def test_only_idle_control(self):
        row = f'<node package="app" text="{LABEL}" class="android.widget.Button" enabled="true" bounds="[20,30][140,70]"/>'
        xml = '<hierarchy><node package="app" class="android.widget.TextView" text="STATE: IDLE"/>'+row+'</hierarchy>'
        self.assertEqual(button(xml, "app"), (80, 50))
        for invalid in (xml.replace("IDLE", "JOINED"), xml.replace("true", "false"),
                        xml.replace(row, row+row), xml.replace(row, row.replace("app", "other"))):
            self.assertIsNone(button(invalid, "app"))

    def test_motion_needs_adjacent_valid_textured_backgrounds(self):
        def pose(x, color=0):
            return (960, 540, x, 400, {(i, j): (color,)*144 for i in range(2) for j in range(2)})
        self.assertTrue(motion([pose(100), pose(120)]))
        self.assertFalse(motion([pose(100), None, pose(120)]))
        self.assertFalse(motion([pose(100), pose(120, 100)]))
        self.assertFalse(motion([pose(100), pose(104)]))
