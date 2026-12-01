"""Artificial x86 fixtures only; never read an owner image or assets."""
import hashlib
import json
import struct
import unittest
from unittest.mock import patch

from story_entry_static import UnsafeImage
from original_frame_count_xrefs import analyze_bytes, classify


def image(code):
    data = bytearray(0x400 + len(code))
    data[:4] = b"XBEH"
    struct.pack_into("<I", data, 0x104, 0x10000)
    struct.pack_into("<I", data, 0x11C, 1)
    struct.pack_into("<I", data, 0x120, 0x10200)
    struct.pack_into("<6I", data, 0x200, 4, 0x110000, len(code), 0x400, len(code), 0)
    data[0x400:] = code
    return bytes(data)


def scan(data):
    return analyze_bytes(data, hashlib.sha1(data).hexdigest())


class FrameCounterXrefTests(unittest.TestCase):
    def test_exact_inc_read_reset_and_other_writes(self):
        cases = [
            ("inc", "DWORD PTR ds:0x2f4368", "direct32_increment_one"),
            ("lock", "inc DWORD PTR [0x2f4368]", "direct32_increment_one"),
            ("add", "DWORD PTR ds:0x2f4368,0x1", "direct32_increment_one"),
            ("mov", "eax,ds:0x2f4368", "direct32_read"),
            ("cmp", "DWORD PTR [0x2f4368],eax", "direct32_read"),
            ("mov", "ds:0x2f4368,eax", "direct32_other_store"),
            ("mov", "DWORD PTR ds:0x2f4368,0x0", "direct32_zero_store"),
            ("add", "DWORD PTR ds:0x2f4368,0x2", "direct32_other_rmw"),
            ("xchg", "eax,DWORD PTR ds:0x2f4368", "direct32_unclassified_access"),
        ]
        for op, operand, expected in cases:
            with self.subTest(op=op, operand=operand):
                self.assertEqual(classify(op, operand), expected)

    def test_non_exact_aliases_widths_and_address_literals(self):
        cases = [
            ("mov", "eax,0x2f4368", "address_reference"),
            ("lea", "eax,[0x2f4368]", "address_reference"),
            ("mov", "eax,DWORD PTR [eax+0x2f4368]", "computed_or_unparsed_reference"),
            ("mov", "DWORD PTR ds:0x2f4368[eax],ecx", "computed_or_unparsed_reference"),
            ("inc", "WORD PTR [0x2f4368]", "overlap_candidate"),
            ("mov", "BYTE PTR [0x2f436b],al", "overlap_candidate"),
            ("mov", "QWORD PTR [0x2f4364],xmm0", "overlap_candidate"),
            ("inc", "ds:0x2f4368", "unknown_width_or_segment"),
            ("inc", "DWORD PTR fs:0x2f4368", "unknown_width_or_segment"),
            ("mov", "eax,DWORD PTR [0x2f436c]", None),
            ("mov", "eax,DWORD PTR [ebx]", None),
            ("inc", "DWORD PTR [0x2f43680]", None),
        ]
        for op, operand, expected in cases:
            with self.subTest(op=op, operand=operand):
                self.assertEqual(classify(op, operand), expected)

    def test_real_binutils_artificial_image_and_output_privacy(self):
        # Hand-constructed synthetic x86 instructions, not game bytes.
        code = bytes.fromhex(
            "a1 68 43 2f 00 "
            "ff 05 68 43 2f 00 "
            "83 05 68 43 2f 00 01 "
            "c7 05 68 43 2f 00 00 00 00 00 "
            "a3 68 43 2f 00 "
            "66 ff 05 68 43 2f 00 "
            "b8 68 43 2f 00 "
            "c3")
        report = scan(image(code))
        self.assertEqual(report["candidate_counts"], {
            "direct32_read": 1, "direct32_increment_one": 2,
            "direct32_zero_store": 1, "direct32_other_store": 1,
            "overlap_candidate": 1, "address_reference": 1})
        self.assertEqual(report["bounded_static_locations_by_category"][
            "direct32_increment_one"], ["00110005", "0011000B"])
        for key in ("original_writer_coverage_proven", "once_per_full_frame_proven",
                    "reset_wrap_lifetime_proven", "safe_hook_proven",
                    "shared_gameplay_proven", "original_bytes_or_disassembly_exported"):
            self.assertIs(report[key], False)
        safe = json.dumps(report)
        for forbidden in ("XBEH", "DWORD PTR", "a1 68", "section-0.bin", "bo-frame-counter-private"):
            self.assertNotIn(forbidden, safe)

    def test_cap_preserves_counts_and_no_matches_proves_nothing(self):
        code = bytes.fromhex("ff 05 68 43 2f 00") * 40 + b"\xc3"
        report = scan(image(code))
        self.assertEqual(report["candidate_counts"]["direct32_increment_one"], 40)
        self.assertEqual(len(report["bounded_static_locations_by_category"][
            "direct32_increment_one"]), 32)
        self.assertEqual(report["locations_truncated_categories"], ["direct32_increment_one"])
        self.assertFalse(scan(image(b"\x90\xc3"))["original_writer_coverage_proven"])
        with patch("original_frame_count_xrefs.MAX_MATCHES", 1):
            with self.assertRaises(UnsafeImage):
                scan(image(code))

    def test_reject_wrong_hash_invalid_and_overlapping_mapping_before_decoder(self):
        data = image(b"\x90\xc3")
        with patch("original_frame_count_xrefs.subprocess.run") as run:
            with self.assertRaises(UnsafeImage):
                analyze_bytes(data, "0" * 40)
            for malformed in (b"no", bytearray(data)):
                if isinstance(malformed, bytearray):
                    struct.pack_into("<I", malformed, 0x11C, 2)
                    struct.pack_into("<6I", malformed, 0x238, 4, 0x110000, 2, 0x400, 2, 0)
                with self.assertRaises(UnsafeImage):
                    scan(malformed)
            run.assert_not_called()

    def test_decoder_error_and_deadline_fail_closed(self):
        data = image(b"\x90\xc3")
        with patch("original_frame_count_xrefs.subprocess.run") as run:
            run.return_value.returncode = 1
            with self.assertRaises(UnsafeImage):
                scan(data)
        with patch("original_frame_count_xrefs.TIME_LIMIT", 0):
            with self.assertRaises(UnsafeImage):
                scan(data)


if __name__ == "__main__":
    unittest.main()
