# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from natural_sound_init_runtime import PREFIX, summarize

GOOD = PREFIX + "1 37 37 37 37 0 0 0 0 0 1 0 0 0\n"


class RuntimeTest(unittest.TestCase):
    def test_resource_evidence_never_ownership(self):
        result = summarize(GOOD, 124)
        self.assertTrue(result["natural37ResourceSetsUnique"])
        self.assertTrue(result["timedOut"])
        self.assertFalse(result["p2OwnershipProven"])
        self.assertFalse(result["rootLifetimeProven"])
        self.assertFalse(result["reservationTransitionProven"])

    def test_invalid_null_alias_missing_and_root_changed(self):
        values = GOOD[len(PREFIX):].split()
        for index, value in ((1, "36"), (5, "1"), (7, "1"), (9, "1"), (10, "0")):
            changed = values.copy()
            changed[index] = value
            self.assertFalse(summarize(PREFIX+" ".join(changed), 0)[
                "natural37ResourceSetsUnique"])
        self.assertFalse(summarize("", 0)["natural37ResourceSetsUnique"])

    def test_privacy_and_bounds(self):
        for text in (PREFIX+"private-pointer", GOOD*5,
                     GOOD.rstrip()[:-1]+"1", GOOD.replace("1 37", "1 38", 1)):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    summarize(text, 0)


if __name__ == "__main__":
    unittest.main()
