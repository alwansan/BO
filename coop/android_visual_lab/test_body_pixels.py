# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from body_pixels import PALETTE, silhouette, summarize_motion


class BodyPixels(unittest.TestCase):
    def test_decode_failure_clears_only_previous_frame_hints(self):
        from body_pixels import measure_capture
        from unittest.mock import Mock, patch
        info = {"screen": "surface-node"}
        with patch("body_pixels.png_size", return_value=(160, 96)), \
             patch("body_pixels.subprocess.check_output", side_effect=[self.image(1), OSError()]):
            self.assertIsNone(measure_capture(Mock(), 0, info, offline=True))
            self.assertEqual(info["alternate_color_shapes"], ["opposite-idle"])
            self.assertIn("screen_scanlines", info)
            self.assertIsNone(measure_capture(Mock(), 0, info))
        self.assertEqual(info, {"screen": "surface-node", "idle_palette": "decode-failed"})

    def test_pan_with_repeating_green_blocks_host_action(self):
        from body_pixels import background_samples, background_hint
        from dual_runner import host_action_allowed
        def pose(shift, pan):
            frame = self.image(1, shift)
            for y in range(96):
                for x in range(160):
                    i = 3*(160*y+x)
                    if not frame[i]:
                        frame[i:i+3] = bytes(((x+pan)*7%251, (x+pan)%2*200, (x+pan)*9%251))
            geometry = []
            p = silhouette(frame, 160, 96, 1, geometry=geometry)
            return (*p, background_samples(frame, p), *geometry)
        a, b, drift = pose(0, 0), pose(12, 0), pose(12, 12)
        good = summarize_motion(0, [a, a], [a, b])
        changed = summarize_motion(0, [a, a], [a, drift])
        self.assertTrue(host_action_allowed(dict(host=good, guest=good)))
        for start, end in (([a, a[:5]], [a, b]), ([a, a], [a, b[:5]]),
                           ([a[:5], a], [a, b]), ([a, a], [a[:5], b]),
                           ([a], [a, b]), ([a, a], []), ([a, a], [a, b, a])):
            incomplete = summarize_motion(0, start, end)
            self.assertFalse(host_action_allowed(dict(host=incomplete, guest=good)))
        self.assertTrue(changed["passive_view_shift"])
        self.assertEqual(changed["passive_background"], "changed-samples")
        self.assertFalse(host_action_allowed(dict(host=changed, guest=good)))
        for size in (144, 431, 433):
            self.assertEqual(background_hint(a, (*a[:4], {k: bytes(size) for k in a[4]})), "unknown")
        for count, expected in ((14, "stable-samples"), (15, "changed-samples")):
            tiles = dict(a[4])
            key = next(iter(tiles))
            tile = bytearray(tiles[key])
            for i in range(count):
                tile[3*i + i%3] ^= 128
            tiles[key] = tile
            self.assertEqual(background_hint(a, (*a[:4], tiles)), expected)

    def test_partial_alternate_color_is_diagnostic_only(self):
        from body_pixels import capture_silhouette
        for viewer in (0, 1):
            info = {}
            for data, reason in ((self.image(1-viewer, gap=False), "split-legs"),
                                 (self.image(1-viewer)[8*480:]+bytes(8*480), "edge-or-incomplete"),
                                 (self.image(1-viewer)[:23*480]+bytes(73*480), None),
                                 (bytes(96*480), None)):
                geometry = []
                self.assertIsNone(capture_silhouette(data, 160, 96, viewer, info, geometry=geometry))
                self.assertEqual(geometry, [])
                self.assertNotIn("alternate_color_shapes", info)
                self.assertEqual(info.get("alternate_color_rejections"),
                                 {"opposite-idle": reason} if reason else None)

    def test_intent_tints_never_supply_an_idle_pose(self):
        from body_pixels import capture_silhouette
        for viewer, colors in enumerate((("9f809f", "40df9f", "9fdfff"),
                                         ("ff8040", "9fdf40", "ffdf9f"))):
            for label, rgb in zip(("warm", "green", "light"), colors):
                data = self.image(viewer).replace(PALETTE[viewer], bytes.fromhex(rgb))
                info = {}
                self.assertIsNone(capture_silhouette(data, 160, 96, viewer, info))
                self.assertEqual(info["alternate_color_shapes"], [label])

    def test_preview_bands_ignore_center_and_lower_hud(self):
        from body_pixels import preview_bands
        def frame(pixel):
            return b"".join(pixel(x,y)*3 for y in range(54) for x in range(96))
        self.assertEqual(preview_bands(frame(lambda x,y: bytes([255 if 33<x<63 or y>31 else 0])),96,54), "dark")
        self.assertEqual(preview_bands(frame(lambda x,y: b"\x40"),96,54), "low-detail")
        self.assertEqual(preview_bands(frame(lambda x,y: bytes([32+12*(x%2)])),96,54), "textured")
        self.assertEqual(preview_bands(b"",96,54), "invalid")

    def test_offline_scanlines_are_not_a_body_or_motion(self):
        from body_pixels import measure_capture, preview_scanlines
        from unittest.mock import Mock, patch
        frame = bytearray(960*540*3)
        for row, pixels, color, expected in (
                (0, 8, 0, "miss"), (16, 7, 1, "miss"), (16, 8, 1, "reversed"),
                (523, 8, 0, "both"), (16, 8, 0, "exact")):
            start = row*960*3
            frame[start:start+pixels*3] = PALETTE[color]*pixels
            with patch("body_pixels.png_size", return_value=(960, 540)), \
                 patch("body_pixels.subprocess.check_output", return_value=bytes(frame)):
                info = {}
                self.assertIsNone(measure_capture(Mock(), 0, info, offline=True))
                self.assertEqual(info["screen_scanlines"], expected)
                ordinary = {}
                self.assertIsNone(measure_capture(Mock(), 0, ordinary))
                self.assertNotIn("screen_scanlines", ordinary)
        self.assertEqual(preview_scanlines(frame[:-1], 960, 540), "invalid")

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

    def test_turn_texture_hint_needs_both_sides_and_matching_geometry(self):
        from unittest.mock import Mock, patch
        from body_pixels import turn_view_hint
        frame = bytes([0, 0, 0, 255, 255, 255])*320*360
        changed = bytes(255-v for v in frame)
        half = b"".join(frame[i:i+960]+bytes(960) for i in range(0, len(frame), 1920))
        for other, expected in ((frame, "stable-samples"), (changed, "changed-samples"),
                                (half, "unknown"), (bytes(len(frame)), "unknown"),
                                (frame[:-1], "unknown"), (OSError(), "unknown")):
            with patch("body_pixels.png_size", return_value=(640, 360)), \
                 patch("body_pixels.subprocess.check_output", side_effect=[frame, other]):
                self.assertEqual(turn_view_hint(Mock(), Mock()), expected)
        with patch("body_pixels.png_size", side_effect=[(640, 360), (720, 320)]), \
             patch("body_pixels.subprocess.check_output", return_value=frame):
            self.assertEqual(turn_view_hint(Mock(), Mock()), "unknown")

    def test_turn_only_detects_horizontal_edges_across_multiple_rows(self):
        from unittest.mock import Mock, patch
        from body_pixels import background_samples, turn_view_hint
        def stripes(offset, narrow=False):
            return b"".join(bytes([0, 40 + 64*((y+offset)//9 % 2), 0])*640
                            if not narrow or 110 <= y < 142 else bytes(640*3)
                            for y in range(360))
        frame = stripes(0)
        self.assertEqual(background_samples(frame, (640, 360, 320, 0)), {})
        for other, expected in ((frame, "stable-samples"), (stripes(9), "changed-samples"),
                                (stripes(0, True), "unknown")):
            with patch("body_pixels.png_size", return_value=(640, 360)), \
                 patch("body_pixels.subprocess.check_output", side_effect=[frame, other]):
                self.assertEqual(turn_view_hint(Mock(), Mock()), expected)

    def test_only_expected_full_silhouette(self):
        for viewer in (0, 1):
            self.assertTrue(silhouette(self.image(viewer), 160, 96, viewer))
            for invalid in (self.image(1-viewer), self.image(viewer, gap=False),
                            self.image(viewer, helmet=False), self.image(viewer, -70),
                            self.image(viewer)[:-1], PALETTE[viewer]*160*96):
                self.assertIsNone(silhouette(invalid, 160, 96, viewer))

    def test_near_palette_is_diagnostic_only(self):
        from body_pixels import capture_silhouette
        for viewer in (0, 1):
            original = PALETTE[viewer]
            for delta, expected in ((1, "silhouette"), (4, "silhouette"), (5, "absent")):
                replacement = bytes(c-delta for c in original)
                frame = self.image(viewer).replace(original, replacement)
                evidence = {}
                self.assertIsNone(capture_silhouette(frame, 160, 96, viewer, evidence))
                self.assertEqual(evidence, {"idle_palette": "absent", "near_idle_palette": expected})
            for invalid in (self.image(1-viewer), self.image(viewer, gap=False)):
                evidence = {}
                self.assertIsNone(capture_silhouette(invalid, 160, 96, viewer, evidence))
                self.assertNotEqual(evidence["near_idle_palette"], "silhouette")
            evidence = {}
            self.assertTrue(capture_silhouette(self.image(viewer), 160, 96, viewer, evidence))
            self.assertEqual(evidence, {"idle_palette": "silhouette"})

    def test_alternate_colors_cannot_supply_motion_or_positioning(self):
        from body_pixels import capture_silhouette
        for viewer in (0, 1):
            original = PALETTE[viewer]
            srgb = bytes(round(255*(1.055*(c/255)**(1/2.4)-.055)) for c in original)
            for label, color in (("opposite-idle", original[::-1]), ("srgb", srgb),
                                 ("opposite-srgb", srgb[::-1])):
                for valid in (True, False):
                    frame = self.image(viewer, gap=valid).replace(original, color)
                    evidence = {}
                    result = capture_silhouette(frame, 160, 96, viewer, evidence)
                    self.assertIsNone(result)
                    self.assertEqual(evidence.get("alternate_color_shapes", []),
                                     [label] if valid else [])
                    self.assertEqual(evidence["idle_palette"], "absent")
                    self.assertFalse(summarize_motion(1-viewer, [result]*2, [result]*2)["passive_view_shift"])
            evidence = {}
            self.assertIsNone(capture_silhouette(self.image(viewer)[:-1], 160, 96, viewer, evidence))
            self.assertEqual(evidence, {"idle_palette": "invalid-frame"})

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
            expected = {"idle_palette": result}
            if result == "shape-mismatch":
                expected["shape_rejection"] = "split-legs"
            self.assertEqual(evidence, expected)

    def test_exact_rejection_detail_cannot_supply_a_pose(self):
        from body_pixels import capture_silhouette
        for viewer in (0, 1):
            wide, tilted, narrow, stray = (self.image(viewer) for _ in range(4))
            for frame, x in ((wide, 120), (tilted, 101), (stray, 99)):
                i = 3*(30*160+x)
                frame[i:i+3] = PALETTE[viewer]
            second = 3*(31*160+101)
            tilted[second:second+3] = PALETTE[viewer]
            for y in range(25, 48):
                i = 3*(y*160+70)
                narrow[i:i+60] = bytes(15)+PALETTE[viewer]*10+bytes(15)
            for frame, label in ((wide, "aspect"), (tilted, "alignment"), (narrow, "vest"),
                                 (stray, "isolated-edge"),
                                 (self.image(viewer, helmet=False), "head"),
                                 (self.image(viewer, gap=False), "split-legs")):
                info = {}
                self.assertIsNone(capture_silhouette(frame, 160, 96, viewer, info))
                if label == "alignment":
                    self.assertEqual(info.pop("alignment_region"), "both")
                    self.assertEqual(info.pop("lower_alignment"), "legs-boots")
                self.assertEqual(info, dict(idle_palette="shape-mismatch",
                                            near_idle_palette="shape-mismatch", shape_rejection=label))
                self.assertTrue(silhouette(self.image(viewer), 160, 96, viewer, info))
                self.assertNotIn("shape_rejection", info)

    def test_lower_alignment_diagnostic_never_accepts_one_leg(self):
        for viewer in (0, 1):
            info = {}
            frame = self.image(viewer)
            for start, stop, label in ((65, 88, "legs-boots"), (65, 80, "legs"), (80, 88, "boots")):
                partial = frame.copy()
                for y in range(start, stop):
                    i = 3*(y*160+73)
                    partial[i:i+18] = bytes(18)
                self.assertIsNone(silhouette(partial, 160, 96, viewer, info))
                self.assertEqual(info["alignment_region"], "lower")
                self.assertEqual(info["lower_alignment"], label)
            self.assertTrue(silhouette(self.image(viewer), 160, 96, viewer, info))
            self.assertNotIn("alignment_region", info)
            self.assertNotIn("lower_alignment", info)

    def test_unknown_background_reason_never_authorizes_host_action(self):
        from dual_runner import host_action_allowed
        def pose(x, keys):
            return (160, 96, x, 80, {key: bytes(432) for key in keys}, 12, 20)
        full = [(20, 27), (35, 40)]
        start, end = pose(70, full), pose(85, full)
        good = summarize_motion(0, [start]*2, [end]*2)
        self.assertNotIn("passive_background_unknown", good)
        self.assertTrue(host_action_allowed(dict(host=good, guest=good)))
        for before, after, reason in (
                ([], [], "no-texture-both"), ([], full, "no-texture-before"),
                (full, [], "no-texture-after"), (full, [(65, 53)], "disjoint-tiles"),
                (full, full[:1], "one-tile"), ([(20, 27), (20, 40)], None, "one-column"),
                ([(20, 27), (35, 27)], None, "one-row")):
            hint = summarize_motion(0, [start, pose(70, before)],
                                    [end, pose(85, before if after is None else after)])
            self.assertTrue(hint["passive_view_shift"])
            self.assertEqual(hint["passive_background"], "unknown")
            self.assertEqual(hint["passive_background_unknown"], reason)
            self.assertFalse(host_action_allowed(dict(host=hint, guest=good)))

    def test_passive_background_distinguishes_camera_shift_and_blank(self):
        from body_pixels import background_samples
        def sample(shift, pan, textured=True):
            frame = self.image(1, shift)
            if textured:
                for y in range(96):
                    for x in range(160):
                        i = 3*(160*y+x)
                        if not frame[i]:
                            frame[i+1] = (x*37 + y*17 + pan*37) % 251
            geometry = []
            pose = silhouette(frame, 160, 96, 1, geometry=geometry)
            return (*pose, background_samples(frame, pose), *geometry)
        start = sample(0, 0)
        for end, expected in ((sample(12, 0), "stable-samples"),
                              (sample(12, 12), "changed-samples"),
                              (sample(12, 0, False), "unknown")):
            result = summarize_motion(0, [None, start], [None, end])
            self.assertTrue(result["passive_view_shift"])
            self.assertEqual(result["passive_background"], expected)
            self.assertTrue(all(isinstance(v, (bool, str)) for v in result.values()))

    def test_boot_occlusion_is_not_motion_on_a_fixed_background(self):
        from body_pixels import measure_capture
        from unittest.mock import Mock, patch
        for viewer in (0, 1):
            frame = self.image(viewer)
            def capture(body):
                data = bytearray(body)
                for i in range(0, len(data), 3):
                    if not data[i]:
                        data[i+1] = (i*37) % 251
                info = {}
                with patch("body_pixels.png_size", return_value=(160, 96)), \
                     patch("body_pixels.subprocess.check_output", return_value=bytes(data)):
                    pose = measure_capture(Mock(), viewer, info)
                self.assertEqual(info, {"idle_palette": "silhouette", "boot_taper": False})
                return pose
            base = capture(frame)
            cropped = capture(frame[:82*480]+bytes(14*480))
            translated = capture(bytes(6*480)+frame[:-6*480])
            closer = bytearray(frame)
            for y in range(21, 50):
                i = 3*(160*y+69)
                closer[i:i+66] = PALETTE[viewer]*22
            closer[88*480:94*480] = frame[82*480:88*480]
            enlarged = capture(closer)
            for end, expected in ((cropped, False), (translated, True), (enlarged, True),
                                  (enlarged[:5], False), (cropped[:6]+enlarged[6:], False)):
                before, after = [base]*2, [base]*2
                after[viewer] = end
                result = summarize_motion(1-viewer, before, after)
                self.assertEqual(result["passive_background"], "stable-samples")
                self.assertIs(result["passive_view_shift"], expected)

    def test_one_sided_occlusion_does_not_authorize_motion(self):
        from body_pixels import background_samples
        for viewer in (0, 1):
            def sample(low, high, shift=0, bottom=176):
                data = bytearray(320*192*3)
                for y in range(192):
                    for x in range(320):
                        i = (320*y+x)*3
                        data[i+1] = (i*37) % 251
                        half = 10 if y < 42 else 20 if y < 100 else 14
                        dx = x - 160 - shift
                        if (16 <= y < bottom and low <= dx < high and -half <= dx < half
                                and (y < 100 or not -2 <= dx < 2)):
                            data[i:i+3] = PALETTE[viewer]
                geometry = []
                pose = silhouette(data, 320, 192, viewer, geometry=geometry)
                self.assertIsNotNone(pose)
                return (*pose, background_samples(data, pose), *geometry)
            full = sample(-20, 20)
            for end, moved in ((sample(-20, 12), False), (sample(-12, 20), False),
                               (sample(-20, 12, bottom=168), False), (sample(-12, 20, bottom=168), False),
                               (sample(-20, 19, 5), True), (sample(-20, 20, -4), True)):
                for a, b in ((full, end), (end, full)):
                    result = summarize_motion(1-viewer, [a]*2, [b]*2)
                    self.assertEqual(result["passive_background"], "stable-samples")
                    self.assertIs(result["passive_view_shift"], moved)

    def test_failed_shift_reports_only_uncorroborated_axes(self):
        base = (320, 192, 160, 176, {}, 16, 40)
        for dx, dy, width, reason in (
                (3, 3, 40, "below-threshold"), (4, 0, 32, "edges-uncorroborated"),
                (0, -4, 40, "height-uncorroborated"), (4, -4, 32, "both-uncorroborated")):
            end = (320, 192, 160+dx, 176+dy, {}, 16, width)
            for active in (0, 1):
                hint = summarize_motion(active, [base]*2, [end]*2)
                self.assertFalse(hint["passive_view_shift"])
                self.assertEqual(hint["passive_shift_rejection"], reason)
        for end in (None, base[:5], (321, *base[1:]), (320, 192, 164, 176, {}, 16, 40)):
            self.assertNotIn("passive_shift_rejection", summarize_motion(1, [base]*2, [end]*2))

    def test_only_passive_screen_shift(self):
        def pose(viewer, shift=0):
            geometry = []
            body = silhouette(self.image(viewer, shift), 160, 96, viewer, geometry=geometry)
            return (*body, {}, *geometry)
        before = [pose(i) for i in range(2)]
        after = [before[0], pose(1, 12)]
        self.assertTrue(summarize_motion(0, before, after)["passive_view_shift"])
        self.assertFalse(summarize_motion(1, before, after)["passive_view_shift"])
        for missing in (None, (192, 96, 14, 12)):
            self.assertFalse(summarize_motion(0, before, [None, missing])["passive_view_comparable"])
