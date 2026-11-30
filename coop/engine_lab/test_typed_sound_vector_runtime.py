# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from typed_sound_vector_runtime import FIELDS,PREFIX,V2_FIELDS,V2_PREFIX,summarize


def report(version=1,**changes):
    fields,prefix=(V2_FIELDS,V2_PREFIX) if version==2 else (FIELDS,PREFIX)
    values={name:0 for name in fields}
    values.update(initialized=1,modelFree=37)
    values.update(changes)
    return prefix+" ".join(str(values[name]) for name in fields)+"\n"


class TypedRuntimeTest(unittest.TestCase):
    def test_typed_records_not_factory_authorization(self):
        result=summarize(report(vector84Retired=28,pool12Acquired=4,
                                crossKindReuse=4,releaseThenNewOwner=4),0)
        self.assertEqual(result["typed"]["vector84Retired"],28)
        self.assertFalse(result["typed"]["factoryCapacityProven"])
        self.assertFalse(result["p2OwnershipProven"])

    def test_versioned_owner_address_metric(self):
        old=summarize(report(releaseThenNewOwner=2,crossKindReuse=2),0)
        self.assertEqual(old["typedSchema"],1)
        self.assertIn("not distinct owner addresses",old["typedOwnerChangeSemantics"])
        new=summarize(report(version=2,releaseThenDifferentOwnerAddress=1,crossKindReuse=2),0)
        self.assertEqual(new["typedSchema"],2)
        self.assertEqual(new["typed"]["releaseThenDifferentOwnerAddress"],1)
        self.assertEqual(new["typed"]["crossKindReuse"],2)
        self.assertNotIn("releaseThenNewOwner",new["typed"])
        self.assertFalse(new["typed"]["p2OwnershipProven"])
        with self.assertRaises(ValueError):
            summarize(report()+report(version=2),0)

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
