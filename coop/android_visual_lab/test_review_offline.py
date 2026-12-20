import io
from pathlib import Path
import tarfile
import tempfile
import unittest
from unittest.mock import patch
from review_offline import extract, summarize, scene_hint


class ReviewTests(unittest.TestCase):
    def test_two_sided_grid_rejects_single_side_and_any_changed_tile(self):
        tiles = {(x,y):bytes(144) for x in (144,168,648,672) for y in (108,132)}
        self.assertEqual(scene_hint(tiles, tiles), "stable-samples")
        self.assertEqual(scene_hint(tiles, {k:v for k,v in tiles.items() if k[0]<480}), "unknown")
        changed = dict(tiles)
        changed[144,108] = bytes([32])*144
        self.assertEqual(scene_hint(tiles, changed), "changed-samples")

    def test_only_consecutive_frames(self):
        with tempfile.TemporaryDirectory() as tmp, patch("review_offline.png_size", return_value=(960, 540)):
            for last in (32, 33, 34):
                stream = io.BytesIO()
                with tarfile.open(fileobj=stream, mode="w:gz") as archive:
                    for index in [*range(10, 33), last]:
                        item = tarfile.TarInfo(f"./offline/{index}-offline-body.png")
                        item.size = 1
                        archive.addfile(item, io.BytesIO(b"a"))
                stream.seek(0)
                if last == 33:
                    self.assertEqual(len(extract(stream, Path(tmp))), 24)
                else:
                    with self.assertRaises(ValueError):
                        extract(stream, Path(tmp))

    def test_separate_wide_diagnostics_and_gaps(self):
        def fake(x, viewer, info, offline):
            info["boot_taper"] = x != 140
            return (960, 540, x, 400, {}) if x else None
        with patch("review_offline.measure_capture", side_effect=fake), \
             patch("review_offline.scene_tiles", return_value={}), \
             patch("review_offline.turn_view_hint", return_value="stable-samples"):
            counts = summarize([100, 120, 140, None, 100, 80])
        self.assertEqual((counts["adjacent"], counts["shifted"], counts["unknown"]), (3, 3, 3))
        self.assertEqual((counts["left"], counts["right"], counts["stable"]), (1, 2, 0))
        self.assertEqual(counts["wide_stable_boot_shift"], 2)
