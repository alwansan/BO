# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from body_pixels import PALETTE, silhouette, summarize_motion


class BodyPixels(unittest.TestCase):
    def image(self, viewer, shift=0, gap=True, helmet=True):
        pixels = bytearray(160*96*3)
        for y in range(80):
            half = (5 if helmet else 10) if y < 13 else 10 if y < 42 else 7
            for dx in range(-half, half):
                if gap and y >= 42 and -1 <= dx < 1:
                    continue
                i = 3*((8+y)*160 + 80 + shift + dx)
                pixels[i:i+3] = PALETTE[viewer]
        return pixels

    def test_only_expected_full_silhouette(self):
        for viewer in (0, 1):
            self.assertTrue(silhouette(self.image(viewer), 160, 96, viewer))
            for invalid in (self.image(1-viewer), self.image(viewer, gap=False),
                            self.image(viewer, helmet=False), self.image(viewer, -70),
                            self.image(viewer)[:-1], PALETTE[viewer]*160*96):
                self.assertIsNone(silhouette(invalid, 160, 96, viewer))

    def test_fixed_diagnostic_categories_keep_rejections(self):
        for frame, result in ((self.image(1), "absent"),
                              (self.image(0, -70), "edge-or-incomplete"),
                              (self.image(0, gap=False), "shape-mismatch"),
                              (self.image(0), "silhouette"),
                              (self.image(0)[:-1], "invalid-frame"),
                              (PALETTE[0]*160*96, "excessive-area")):
            evidence = {}
            self.assertEqual(bool(silhouette(frame, 160, 96, 0, evidence)),
                             result == "silhouette")
            self.assertEqual(evidence, {"idle_palette": result})

    def test_only_passive_screen_shift(self):
        before = [silhouette(self.image(i), 160, 96, i) for i in range(2)]
        after = [before[0], silhouette(self.image(1, 12), 160, 96, 1)]
        self.assertTrue(summarize_motion(0, before, after)["passive_view_shift"])
        self.assertFalse(summarize_motion(1, before, after)["passive_view_shift"])
        for missing in (None, (192, 96, 14, 12)):
            self.assertFalse(summarize_motion(0, before, [None, missing])["passive_view_comparable"])
