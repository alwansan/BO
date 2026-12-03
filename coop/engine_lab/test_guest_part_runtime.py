# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import argparse
from pathlib import Path
import unittest
from unittest import mock
import tempfile

import guest_part_runtime as runtime


class GuestPartRuntimeTest(unittest.TestCase):
    def test_explicit_jvm_is_used_instead_of_path_default(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            for name in ("library", "identity", "transition", "iso"):
                (root / name).write_bytes(b"fixture")
            (root / "classes").mkdir()
            args = argparse.Namespace(
                **{name: root / name for name in
                   ("library", "identity", "transition", "iso", "classes")},
                allowed_library_dir=root, output=root / "output",
                mode="abort-before", seconds=5, java=root / "host-jvm")
            with mock.patch.object(runtime.subprocess, "run") as run, \
                    mock.patch("builtins.print"):
                run.return_value.returncode = 0
                runtime.run(args)
            self.assertEqual(run.call_args.args[0][4], str(args.java))

    def text(self, *markers):
        return "\n".join(runtime.PREFIX + marker for marker in markers)

    def test_exact_adapter_and_collision_required(self):
        text = self.text("PROP_LIVE_JNI_TLS_EVENT_DELIVERED",
                         "INTEGRATED_ANDROID_PART_ADAPTER_APPLIED",
                         "PROP_TRANSITION_SCOPE_AND_MISS_VERIFIED 1")
        self.assertTrue(runtime.summarize(text, 0, "matched")["passed"])
        for marker in runtime.MARKERS[:2] + runtime.MARKERS[4:]:
            self.assertFalse(runtime.summarize(
                text.replace(runtime.PREFIX + marker, ""), 0, "matched")["passed"])
        self.assertFalse(runtime.summarize(text, 124, "matched")["passed"])
        crashed = runtime.summarize(text, -11, "matched")
        self.assertFalse(crashed["passed"])
        self.assertEqual(crashed["terminationSignal"], 11)
        self.assertFalse(runtime.summarize(
            text + "\nprivate signal=6", 0, "matched")["passed"])
        for warning in ("Warning: SIGSEGV handler modified!",
                        "A fatal error has been detected",
                        "FORTIFY: pthread_mutex_lock called on a destroyed mutex"):
            self.assertFalse(runtime.summarize(text + "\n" + warning, 0, "matched")["passed"])

    def test_abort_is_not_matched_success(self):
        text = self.text("PROP_LIVE_JNI_TLS_EVENT_DELIVERED",
                         "INTEGRATED_ABORT_BEFORE_WRITE_VERIFIED")
        self.assertTrue(runtime.summarize(text, 0, "abort-before")["passed"])
        self.assertFalse(runtime.summarize(text, 0, "matched")["passed"])
        text += "\n" + self.text("INTEGRATED_ANDROID_PART_ADAPTER_APPLIED")
        self.assertFalse(runtime.summarize(text, 0, "abort-before")["passed"])

    def test_readback_abort_requires_original_collision_check(self):
        text = self.text("PROP_LIVE_JNI_TLS_EVENT_DELIVERED",
                         "INTEGRATED_ABORT_AFTER_READBACK_QUARANTINED")
        self.assertFalse(runtime.summarize(text, 0, "abort-readback")["passed"])
        text += "\n" + self.text("PROP_TRANSITION_SCOPE_AND_MISS_VERIFIED 1")
        report = runtime.summarize(text, 0, "abort-readback")
        self.assertTrue(report["passed"])
        self.assertFalse(report["androidActivityChronologyVerified"])
        self.assertFalse(report["productionEnabled"])

    def test_clean_environment_and_same_private_transition(self):
        args = argparse.Namespace(classes=Path("classes"), identity=Path("identity"),
                                  transition=Path("transition"), mode="abort-readback")
        env = runtime.trial_environment(
            {"BO_HEADLESS_PROP_ABORT_BEFORE": "1", "SCRIPT": "old", "PATH": "kept"}, args)
        self.assertNotIn("BO_HEADLESS_PROP_ABORT_BEFORE", env)
        self.assertNotIn("SCRIPT", env)
        self.assertEqual(env["PATH"], "kept")
        self.assertEqual(env["BO_HEADLESS_PROP_TRANSITION_TRANSFER"],
                         str(args.transition.resolve()))
        self.assertEqual(env["BO_HEADLESS_PROP_INTEGRATED_ADAPTER"], "1")
        # private-collision.inc resets partRayHits before replay and only sets
        # rayQueryPhase when survey is enabled. Its authored-part preflight
        # requires that original target-part hit, so both flags are necessary.
        self.assertEqual(env["BO_HEADLESS_PROP_DEPLETION_SURVEY"], "1")
        self.assertEqual(env["BO_HEADLESS_PROP_TARGET_RAY_HIT"], "1")


if __name__ == "__main__":
    unittest.main()
