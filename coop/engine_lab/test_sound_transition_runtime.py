# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from sound_transition_runtime import summarize,PREFIX

GOOD=PREFIX+"1 4 4 37 1 1 4 4 6 4 4 4 0 0 0 0 0 0 0 0 0 0 0 0 0\n"


class RuntimeTest(unittest.TestCase):
    def test_chain_does_not_authorize_factory_or_lifetime(self):
        result=summarize(GOOD,124)
        self.assertEqual(result["transitions"]["chainComplete"],4)
        self.assertFalse(result["factoryCapacityProven"])
        self.assertFalse(result["rootLifetimeProven"])
        self.assertFalse(result["p2OwnershipProven"])

    def test_bounds_privacy_and_rollback(self):
        for text in (PREFIX+"private pointer",GOOD*261,
                     GOOD.rstrip()[:-1]+"1",GOOD+GOOD.replace("1 4 4","0 4 4",1),
                     GOOD.replace("1 4 4 37","1 4 4 38",1)):
            with self.subTest(text=text):
                with self.assertRaises(ValueError):
                    summarize(text,0)

    def test_reason_site_count_reconciliation(self):
        fields=GOOD[len(PREFIX):].split()
        fields[12]="1"
        text=PREFIX+" ".join(fields)+"\n"
        text+="BO_ANDROID_PRIVATE_SOUND_REJECTION 1 1385891 13\n"
        # 0x1525A3 is a fixed reviewed site, not a guest pointer payload.
        text=text.replace("1385891",str(0x1525A3))
        result=summarize(text,124)
        self.assertTrue(result["rejectionEventsReconciled"])
        self.assertEqual(result["rejectionReasons"],
                         [{"site":"001525A3","reason":"stateGap","count":1}])
        with self.assertRaises(ValueError):
            summarize(text+"BO_ANDROID_PRIVATE_SOUND_REJECTION 2 3735928559 13\n",0)

    def test_legacy_shadow_uses_same_fixed_schema_no_recursive_claims(self):
        fields=GOOD[len(PREFIX):].split()
        fields[12]="1"
        shadow="BO_ANDROID_PRIVATE_SOUND_LEGACY_SHADOW "+" ".join(fields)+"\n"
        shadow+=f"BO_ANDROID_PRIVATE_SOUND_LEGACY_REJECTION 1 {0x1525A3} 13\n"
        result=summarize(GOOD+shadow,124)
        self.assertTrue(result["legacyShadowRejectionsReconciled"])
        self.assertEqual(result["legacyShadowRejectionReasons"][0]["reason"],"stateGap")
        self.assertFalse(result["p2OwnershipProven"])


if __name__=="__main__":
    unittest.main()
