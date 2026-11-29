# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from sound_entry_source_contract import CONTRACTS, audit


def fixture():
    return "\n".join(
        "X86_FUNC(__imp__sub_" + name + ") {\n" +
        "\n".join("// 00000000 " + anchor for anchor in anchors) +
        "\n}\nX86_WEAK_FUNC"
        for name, anchors in CONTRACTS.values())


class SourceContractTest(unittest.TestCase):
    def test_complete_shapes_never_authorize_calls(self):
        result = audit([fixture()])
        self.assertTrue(result["all_source_shapes_match"])
        self.assertFalse(result["runtime_ownership_proven"])
        self.assertFalse(result["guest_calls_authorized"])

    def test_every_missing_anchor_fails_closed(self):
        for _, anchors in CONTRACTS.values():
            for anchor in anchors:
                with self.subTest(anchor=anchor):
                    self.assertFalse(audit([fixture().replace(
                        "// 00000000 " + anchor, "", 1)
                    ])["all_source_shapes_match"])

    def test_duplicate_rejected(self):
        with self.assertRaises(ValueError):
            audit([fixture(), fixture()])

    def test_no_source_in_report(self):
        result = audit([fixture()])
        self.assertTrue(all(type(value) is bool for value in result.values()))
        self.assertFalse(audit([])["all_source_shapes_match"])


if __name__ == "__main__":
    unittest.main()
