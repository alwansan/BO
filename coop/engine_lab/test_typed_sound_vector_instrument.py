# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import hashlib
from pathlib import Path
import unittest
from typed_sound_vector_instrument import augment,validate_abi,patch_init

BODY="\tctx.eax = ctx.eax;\n"
HASH=hashlib.sha256(BODY.strip().encode()).hexdigest()
SPEC={"00123456":(HASH,("00123400",))}
TEXT=("X86_FUNC(__imp__sub_00123400) {\n"
      "\t// 00123456 authored synthetic fixture\n"+BODY+"}\nX86_WEAK_FUNC\n")


class TypedInstrumentTest(unittest.TestCase):
    def test_paired_original_statement_once_with_existing_callback(self):
        text=TEXT.replace(BODY,"\tExistingObserver(ctx);\n"+BODY+"\tExistingObserver(ctx);\n")
        result=augment(text,SPEC)
        self.assertEqual(result.count(BODY),1)
        self.assertEqual(result.count("ExistingObserver(ctx)"),2)
        self.assertLess(result.index("0x00123456u,0u,ctx"),result.index(BODY))
        self.assertGreater(result.index("0x00123456u,1u,ctx"),result.index(BODY))

    def test_drift_scope_duplicate_and_missing(self):
        for text in (TEXT+TEXT,TEXT.replace("00123400","00123401"),
                     TEXT.replace(BODY,"\tctx.eax = 5;\n"),
                     TEXT.replace("00123456","00123457")):
            with self.assertRaises(ValueError):
                augment(text,SPEC)

    def test_saved_caller_abi_hash_is_required(self):
        validate_abi([TEXT],{"00123456":(HASH,"00123400")})
        with self.assertRaises(ValueError):
            validate_abi([TEXT.replace(BODY,"changed\n")],{"00123456":(HASH,"00123400")})

    def test_ownerless_clear_uses_previously_reviewed_anchors(self):
        from sound_transition_instrument import SPEC as base
        from typed_sound_vector_instrument import SPEC as typed, OWNERLESS_CLEAR_SITES, UNITS
        self.assertEqual(set(OWNERLESS_CLEAR_SITES),{"000BA65D","000BBBCD","000B9C4E"})
        for site in OWNERLESS_CLEAR_SITES:
            self.assertEqual(typed[site],base[site])
        self.assertIn("x86_recomp.20.cpp",UNITS)

    def test_init_patch_and_observer_context_immutability(self):
        text=("    if(ticket) PrivateSoundTransitionInitialization(0,ticket,root,manager,nullptr);\n"
              "        PrivateSoundTransitionInitialization(1,ticket,after,manager,&transitionReport);\n")
        patched=patch_init(text)
        self.assertEqual(patched.count("PrivateTypedSoundInitialization("),2)
        with self.assertRaises(ValueError):
            patch_init(patched)
        observer=Path(__file__).with_name("typed_sound_vector_observer.inc").read_text()
        self.assertNotRegex(observer,r"ctx\.\w+\s*(?:[+*/-]?=|\+\+|--)")
        self.assertNotIn("CallGuest",observer)
        self.assertNotIn("__imp__",observer)
        self.assertNotIn("signal(",observer)


if __name__=="__main__":
    unittest.main()
