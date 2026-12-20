import unittest
from local_preview import ARM, SCENE, DRAW, LABEL, button, motion, phase
from scene_gap_summary import Snapshot


def snap(*events, pid=1):
    return Snapshot((pid,), (), tuple(b"1797750840696 "+e for e in (b"ROOM_IDLE", *events)))


class OfflineScope(unittest.TestCase):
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
