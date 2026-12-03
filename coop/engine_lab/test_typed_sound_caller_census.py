# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from typed_sound_caller_census import REVIEWED,census,aggregate,private_header


def fixture(extra=True):
    def call(at):
        return f"// {at-5:08X} call 0x000BA6B0\n// {at:08X} mov eax, eax\n"
    text="X86_FUNC(__imp__sub_0014D0B0) {\n"
    text+="".join(call(at) for at in sorted(REVIEWED))+"}\nX86_WEAK_FUNC\n"
    if extra:
        text+="X86_FUNC(__imp__sub_00012000) {\n"+call(0x12015)+"}\nX86_WEAK_FUNC\n"
    return text


class CallerCensusTest(unittest.TestCase):
    def test_reviewed_and_unreviewed_no_owner_claim(self):
        sites=census([fixture()])
        result=aggregate(sites)
        self.assertEqual(result["mappedDirectCalls"],4)
        self.assertEqual(result["reviewedDirectCalls"],3)
        self.assertEqual(result["unreviewedDirectCalls"],1)
        self.assertFalse(result["runtimeOwnershipProven"])
        self.assertFalse(result["guestCallsAuthorized"])
        self.assertFalse(result["indirectCoverageProven"])
        self.assertTrue(all(type(x) in (int,bool) for x in result.values()))
        self.assertIn("case 0x00012015u: return 2u;",private_header(sites))

    def test_fail_closed_drift_and_duplicates(self):
        text=fixture()
        for wrong in ("",text.replace("0014D101 mov","0014D102 mov"),
                      text.replace("sub_0014D0B0","sub_0014D0B1"),text+text):
            with self.subTest():
                with self.assertRaises(ValueError):
                    census([wrong])

    def test_bounded_direct_group_map(self):
        text=fixture(False)+"X86_FUNC(__imp__sub_00020000) {\n"
        for n in range(62):
            at=0x20000+n*16
            text+=f"// {at:08X} call 0x000BA6B0\n// {at+5:08X} ret\n"
        with self.assertRaises(ValueError):
            census([text+"}\nX86_WEAK_FUNC\n"])


if __name__=="__main__":
    unittest.main()
