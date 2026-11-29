# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import hashlib
import struct
import unittest
from sound_entry_vtable_metadata import METHODS, STATES, verify


def fixture():
    data = bytearray(0x200400)
    data[:4] = b"XBEH"

    def put(at, value):
        struct.pack_into("<I", data, at, value)

    put(0x104, 0x10000)
    put(0x11C, 2)
    put(0x120, 0x10180)
    for i, (flags, va, size, raw) in enumerate((
            (4, 0x10000, 0x200000, 0x400),
            (0, 0x28D050, 28, 0x300))):
        at = 0x180 + 56 * i
        for off, value in ((0, flags), (4, va), (8, size),
                           (12, raw), (16, size)):
            put(at + off, value)
    for i, value in enumerate(METHODS):
        put(0x300 + 4 * i, value)
    for i, value in enumerate(STATES):
        put(0x400 + 0xB7CB8 - 0x10000 + 4 * i, value)
    return data


def checked(data):
    return verify(data, hashlib.sha1(data).hexdigest())


class MetadataTest(unittest.TestCase):
    def test_fixture_and_no_authorization(self):
        result = checked(fixture())
        self.assertTrue(result["all_metadata_matches"])
        self.assertFalse(result["guest_calls_authorized"])
        self.assertFalse(result["runtime_ownership_proven"])

    def test_wrong_identity(self):
        with self.assertRaises(ValueError):
            verify(fixture())

    def test_mismatched_pointer_not_exported(self):
        data = fixture()
        struct.pack_into("<I", data, 0x300, 0xDEADBEEF)
        result = checked(data)
        self.assertFalse(result["all_metadata_matches"])
        self.assertNotIn(0xDEADBEEF, result.values())

    def test_unbacked_metadata(self):
        data = fixture()
        struct.pack_into("<I", data, 0x180 + 56 + 16, 24)
        with self.assertRaises(ValueError):
            checked(data)

    def test_non_executable_target(self):
        data = fixture()
        struct.pack_into("<I", data, 0x180, 0)
        self.assertFalse(checked(data)["method_targets_executable"])

    def test_truncation(self):
        with self.assertRaises(ValueError):
            checked(fixture()[:0x200])


if __name__ == "__main__":
    unittest.main()
