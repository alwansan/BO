# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import hashlib
from pathlib import Path
import unittest
from sound_transition_instrument import patch_generated,patch_initialization,patch_restart_host

BODY="\tctx.eax = ctx.eax;\n"  # Authored synthetic statement, not original code.
SPEC={"00123456":(hashlib.sha256(BODY.strip().encode()).hexdigest(),("00123400",))}
TEXT=("X86_FUNC(__imp__sub_00123400) {\n"
      "\t// 00123456 authored fixture\n"+BODY+"}\nX86_WEAK_FUNC\n")


class InstrumentTest(unittest.TestCase):
    def test_exact_before_after_and_original_once(self):
        result=patch_generated(TEXT,SPEC)
        self.assertEqual(result.count(BODY),1)
        before=result.index("0x00123456u,0u,ctx")
        original=result.index(BODY)
        after=result.index("0x00123456u,1u,ctx")
        self.assertLess(before,original)
        self.assertLess(original,after)

    def test_drift_missing_scope_and_duplicate_refused(self):
        for text in (TEXT.replace(BODY,BODY+"// drift\n").replace(
                BODY,"\tctx.eax = 1;\n"),TEXT.replace("00123400","00123401"),
                TEXT+TEXT,TEXT.replace("00123456","00123457")):
            with self.assertRaises(ValueError):
                patch_generated(text,SPEC)

    def test_initialization_patch_has_exact_anchors(self):
        original=Path(__file__).with_name("natural_sound_init_observer.inc").read_text()
        result=patch_initialization(original)
        self.assertEqual(result.count("__imp__sub_000BDD60(ctx,base);"),1)
        self.assertEqual(result.count("PrivateSoundTransitionInitialization("),2)
        with self.assertRaises(ValueError):
            patch_initialization(result)

    def test_observer_never_writes_context_or_calls_original(self):
        text=Path(__file__).with_name("sound_transition_observer.inc").read_text()
        self.assertNotRegex(text,r"ctx\.\w+\s*(?:[+*/-]?=|\+\+|--)")
        self.assertNotIn("__imp__",text)
        self.assertNotIn("CallGuest",text)
        self.assertNotIn("signal(",text)

    def test_existing_restart_branch_retained_no_new_call(self):
        text=('    if (std::getenv("BO_HEADLESS_PROP_TRACE")) {\n'
              'if (pause && (gates & 12u)==12u) QueuePrivateNativeRestart(ui);\n')
        result=patch_restart_host(text)
        self.assertEqual(result.count("QueuePrivateNativeRestart(ui)"),1)
        self.assertIn("controls && frame>=controls+120u",result)
        self.assertNotIn("CallGuest",result)
        with self.assertRaises(ValueError):
            patch_restart_host(result)


if __name__=="__main__":
    unittest.main()
