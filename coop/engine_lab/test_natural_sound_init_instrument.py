# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from pathlib import Path
import tempfile
from unittest.mock import patch
from natural_sound_init_instrument import ABI, ANCHOR, INCLUDE, instrument, validate_abi, restore


def fixture():
    return "\n".join("X86_FUNC(__imp__sub_" + name + ") {\n" +
                     "\n".join("// 00000000 " + anchor for anchor in anchors) +
                     "\n}\nX86_WEAK_FUNC" for name, anchors in ABI.items())


class InstrumentTest(unittest.TestCase):
    def test_all_abi_anchors(self):
        validate_abi([fixture()])
        for anchors in ABI.values():
            for anchor in anchors:
                with self.subTest(anchor=anchor):
                    with self.assertRaises(ValueError):
                        validate_abi([fixture().replace(
                            "// 00000000 " + anchor, "", 1)])

    def test_idempotent_exact_include(self):
        text=instrument(ANCHOR + "\n")
        self.assertEqual(text.count(INCLUDE), 1)
        self.assertEqual(instrument(text), text)

    def test_drift_and_existing_overrides(self):
        for text in ("", ANCHOR*2, INCLUDE + "\n" + ANCHOR,
                     ANCHOR + "\nX86_FUNC(sub_000BDD60) {}"):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    instrument(text)

    def test_wrappers_once_no_context_write_no_signal_change(self):
        text=Path(__file__).with_name("natural_sound_init_observer.inc").read_text()
        for name in ABI:
            self.assertEqual(text.count("__imp__sub_"+name+"(ctx,base);"),1)
        self.assertNotRegex(text, r"ctx\.\w+\s*(?:[+*/-]?=|\+\+|--)")
        self.assertNotIn("signal(",text)
        self.assertNotIn("CallGuest",text)
        self.assertNotIn("GUEST32(at) =",text)

    def test_restore_idempotence_and_destination_drift_no_writes(self):
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory)
            authored=root/"probe.cpp"
            generated=root/"generated"
            generated.mkdir()
            (generated/"x86_recomp.0.cpp").write_text(fixture())
            xbe=root/"synthetic.xbe"
            xbe.write_bytes(b"synthetic fixture only")
            authored.write_text(ANCHOR+"\n")
            with patch("natural_sound_init_instrument.verify",
                       return_value={"all_metadata_matches": True}):
                restore(authored,generated,xbe)
                first=authored.read_bytes()
                restore(authored,generated,xbe)
                self.assertEqual(first,authored.read_bytes())
                (root/"natural_sound_init_audit.hpp").write_text("drift")
                before={p.name:p.read_bytes() for p in root.iterdir() if p.is_file()}
                with self.assertRaises(ValueError):
                    restore(authored,generated,xbe)
                self.assertEqual(before,{p.name:p.read_bytes() for p in root.iterdir()
                                         if p.is_file()})

    def test_abi_drift_before_any_destination_write(self):
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory)
            authored=root/"probe.cpp"
            authored.write_text(ANCHOR+"\n")
            xbe=root/"synthetic.xbe"
            xbe.write_bytes(b"synthetic fixture only")
            generated=root/"generated"
            generated.mkdir()
            with patch("natural_sound_init_instrument.verify",
                       return_value={"all_metadata_matches": True}):
                with self.assertRaises(ValueError):
                    restore(authored,generated,xbe)
            self.assertEqual(authored.read_text(),ANCHOR+"\n")
            self.assertFalse((root/"natural_sound_init_audit.hpp").exists())


if __name__ == "__main__":
    unittest.main()
