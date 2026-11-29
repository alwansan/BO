# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from sound_transition_runtime import summarize,PREFIX

GOOD=PREFIX+"1 4 4 37 1 1 4 4 6 4 4 4 0 0 0 0 0 0 0\n"


class RuntimeTest(unittest.TestCase):
    def test_chain_does_not_authorize_factory_or_lifetime(self):
        result=summarize(GOOD,124)
        self.assertEqual(result["transitions"]["chainComplete"],4)
        self.assertFalse(result["factoryCapacityProven"])
        self.assertFalse(result["rootLifetimeProven"])
        self.assertFalse(result["p2OwnershipProven"])

    def test_bounds_privacy_and_rollback(self):
        for text in (PREFIX+"private pointer",GOOD*133,
                     GOOD.rstrip()[:-1]+"1",GOOD+GOOD.replace("1 4 4","0 4 4",1),
                     GOOD.replace("1 4 4 37","1 4 4 38",1)):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    summarize(text,0)


if __name__=="__main__":
    unittest.main()
