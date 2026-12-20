import unittest
from local_preview import ARM, SCENE, DRAW, LABEL, phase, button, motion
from scene_gap_summary import Snapshot


class PreviewTests(unittest.TestCase):
    def test_phase(self):
        def snapshot(*codes, pid=1):
            return Snapshot((pid,), (), tuple(b"1797750900781 "+c for c in (b"ROOM_IDLE", *codes)))
        base = snapshot()
        self.assertEqual(phase(base, snapshot(ARM)), "armed")
        self.assertEqual(phase(base, snapshot(ARM, SCENE, DRAW)), "draw")
        for after in (snapshot(ARM, DRAW), snapshot(ARM, SCENE, DRAW, DRAW),
                      snapshot(ARM, SCENE, DRAW, pid=2), snapshot(ARM, b"ROOM_JOINED"),
                      snapshot(ARM, SCENE, DRAW, b"ORIGINAL_LOCAL_RUNNING_SCENE_REVOKED"),
                      snapshot(ARM, b"APP_ACTIVITY_PAUSED"), None):
            self.assertEqual(phase(base, after), "invalid")

    def test_only_exact_idle_button(self):
        status = '<node package="app" class="android.widget.TextView" text="STATE: IDLE"/>'
        row = f'<node package="app" class="android.widget.Button" enabled="true" text="{LABEL}" bounds="[10,20][50,60]"/>'
        xml = f'<root>{status}{row}</root>'
        self.assertEqual(button(xml, "app"), (30, 40))
        for bad in (xml.replace("true", "false"), xml.replace("IDLE", "HOSTING"),
                    xml.replace(row, row*2), xml.replace("app", "other"),
                    xml.replace(LABEL, LABEL+"!")):
            self.assertIsNone(button(bad, "app"))

    def test_motion(self):
        def pose(x, color):
            return (960, 540, x, 350, {(i,j): [color]*144 for i in range(2) for j in range(2)})
        self.assertTrue(motion([pose(400, 0), pose(430, 0)]))
        self.assertFalse(motion([pose(400, 0), None, pose(430, 0)]))
        self.assertFalse(motion([pose(400, 0), pose(430, 50)]))
        self.assertFalse(motion([pose(400, 0), pose(405, 0)]))
