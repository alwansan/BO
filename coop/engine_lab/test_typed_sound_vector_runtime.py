# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from typed_sound_vector_runtime import FIELDS,PREFIX,summarize


def report(**changes):
    values={name:0 for name in FIELDS}
    values.update(initialized=1,modelFree=37)
    values.update(changes)
    return PREFIX+" ".join(str(values[name]) for name in FIELDS)+"\n"


class TypedRuntimeTest(unittest.TestCase):
    def test_typed_records_not_factory_authorization(self):
        result=summarize(report(vector84Retired=28,pool12Acquired=4,
                                crossKindReuse=4,releaseThenNewOwner=4),0)
        self.assertEqual(result["typed"]["vector84Retired"],28)
        self.assertFalse(result["typed"]["factoryCapacityProven"])
        self.assertFalse(result["p2OwnershipProven"])

    def test_rejection_reconciliation(self):
        text=report(rejected=1)
        text+=f"BO_ANDROID_PRIVATE_TYPED_SOUND_REJECTION 1 {0x1531CF} 9\n"
        result=summarize(text,0)
        self.assertTrue(result["typedRejectionsReconciled"])
        self.assertEqual(result["typedRejectionReasons"],
                         [{"site":"001531CF","reason":"ownerMismatch","count":1}])

    def test_bounds_privacy_and_no_lifetime_claim(self):
        for text in (PREFIX+"private pointer",report(rootLifetimeProven=1),
                     report(modelFree=38),report()*517,
                     report()+"BO_ANDROID_PRIVATE_TYPED_SOUND_REJECTION 1 3735928559 1\n"):
            with self.assertRaises(ValueError):
                summarize(text,0)


if __name__=="__main__":
    unittest.main()
