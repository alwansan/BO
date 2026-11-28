# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import tempfile
from pathlib import Path
import unittest

from sound_audit_correction import CORRECTIONS, add_manager_root, add_observer, apply, corrected


class SoundAuditCorrectionTests(unittest.TestCase):
    def test_manager_root_is_appended_without_shifting_existing_entries(self):
        before = "std::array<RootSource,22> rootSources{{\n    {1,2,3},\n    {0x0020C0DBu,0x3960u,0x2D199Cu}\n}};"
        result = add_manager_root(before)
        self.assertIn("std::array<RootSource,23>", result)
        self.assertIn("{1,2,3},", result)
        self.assertLess(result.index("{0x0020C0DBu"), result.index("{0x0020BE5Bu"))
        with self.assertRaises(ValueError):
            add_manager_root(result)
    def test_observer_preserves_original_binding_call_once_and_refuses_reinstrumentation(self):
        text = "X86_EXTERN_FUNC(__imp__sub_00141560);\n    __imp__sub_00141560(ctx,base);\n"
        result = add_observer(text)
        self.assertEqual(result.count("__imp__sub_00141560(ctx,base);"), 1)
        self.assertIn("PrivatePrintSoundSlotCounts(2", result)
        with self.assertRaises(ValueError):
            add_observer(result)
    def test_each_known_authored_anchor_corrected_once(self):
        for changes in CORRECTIONS.values():
            text = "\n".join(old for old, _ in changes)
            output = corrected(text, changes)
            for old, new in changes:
                self.assertNotIn(old, output)
                self.assertIn(new, output)

    def test_drift_in_second_file_leaves_first_untouched(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            first = "\n".join(old for old, _ in CORRECTIONS["objective-probe.cpp"])
            (root / "objective-probe.cpp").write_text(first)
            (root / "private-audio-pool.inc").write_text("unfamiliar user work")
            with self.assertRaises(ValueError):
                apply(root)
            self.assertEqual((root / "objective-probe.cpp").read_text(), first)

    def test_12_byte_records_do_not_read_metadata_as_pointers(self):
        import struct
        rows = struct.pack("<IIIIII", 0x1000, 7, 8, 0x2000, 9, 10)
        self.assertEqual([struct.unpack_from("<I", rows, i * 12)[0] for i in range(2)],
                         [0x1000, 0x2000])
        self.assertNotEqual([struct.unpack_from("<I", rows, i * 4)[0] for i in range(2)],
                            [0x1000, 0x2000])
