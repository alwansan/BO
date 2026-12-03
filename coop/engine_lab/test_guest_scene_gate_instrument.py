# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
from pathlib import Path
import tempfile
import unittest
from guest_scene_gate_instrument import ANCHOR, DIAGNOSTIC, instrument
from build_guest_scene_gate_probe import BOOTSTRAP_DIAGNOSTIC


class SceneInstrumentTests(unittest.TestCase):
    def test_bootstrap_probe_has_no_input_or_game_mutations(self):
        self.assertNotIn("W32", BOOTSTRAP_DIAGNOSTIC)
        self.assertNotIn("pad.", BOOTSTRAP_DIAGNOSTIC)
        self.assertNotIn("CallGuest", BOOTSTRAP_DIAGNOSTIC)
        self.assertIn("bootstrapReports<16u", BOOTSTRAP_DIAGNOSTIC)
    def test_disposable_copy_keeps_source_and_observation_once(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory); title = root / "title"
            (title / "src/coop").mkdir(parents=True)
            (title / "native").mkdir()
            source = title / "src/coop/room_original_eye_witness.hpp"
            source.write_text(ANCHOR)
            instrument(title, root / "copy")
            output = (root / "copy/src/coop/room_original_eye_witness.hpp").read_text()
            self.assertEqual(source.read_text(), ANCHOR)
            self.assertEqual(output.count(ANCHOR), 1)
            self.assertIn(DIAGNOSTIC, output)
            self.assertNotIn("CallGuest", DIAGNOSTIC)
            self.assertNotIn("W32", DIAGNOSTIC)
            with self.assertRaises(ValueError):
                instrument(title, root / "copy")

    def test_drift_fails_before_destination_creation(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory); title = root / "title"
            (title / "src/coop").mkdir(parents=True)
            (title / "src/coop/room_original_eye_witness.hpp").write_text("drift")
            with self.assertRaises(ValueError):
                instrument(title, root / "copy")
            self.assertFalse((root / "copy").exists())
