# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import argparse
from pathlib import Path
import unittest
from unittest import mock
import tempfile

import guest_part_runtime as runtime


class GuestPartRuntimeTest(unittest.TestCase):
    def test_update_coverage_reports_lower_bounds_without_granting_acceptance(self):
        prefix = "BO_GUEST_UPDATE_COVERAGE "
        text = "\n".join(prefix + row for row in (
            "category=pollOutside count=1", "category=interval count=1",
            "category=eligible count=1", "category=pollInside count=1",
            "category=pollInside count=2"))
        report = runtime.summarize(text, 0, "abort-before")
        self.assertEqual(report["updateStartupCoverage"]["minimumCounts"]["pollInside"], 2)
        self.assertFalse(report["passed"])
        self.assertEqual(runtime.update_startup_coverage(text + "\n" + text)["status"], "invalid")

    def test_movie_gate_keeps_only_existing_bounded_categories(self):
        report = runtime.summarize(
            "original_skip_video stage=1 pressed=1 skipoption=1 background=0 state=2 intro=0\n",
            0, "abort-before")
        self.assertEqual(report["originalMovieGateDiagnostic"]["changes"][0]["pressed"], 1)
        self.assertFalse(report["passed"])
    def test_native_scene_probe_is_bounded_and_not_acceptance(self):
        report = runtime.summarize(
            "BO_GUEST_SCENE_GATE mask=47 chainBucket=1\n"
            "BO_GUEST_SCENE_GATE mask=63 chainBucket=2\n", 0, "abort-before")
        self.assertEqual(report["nativeSceneGateDiagnostic"]["status"], "observed")
        self.assertFalse(report["passed"])
        invalid = runtime.summarize(
            "BO_GUEST_SCENE_GATE mask=64 chainBucket=2\n", 0, "abort-before")
        self.assertEqual(invalid["nativeSceneGateDiagnostic"]["status"], "invalid")
        bootstrap = runtime.summarize(
            "BO_GUEST_BOOTSTRAP mask=0\nBO_GUEST_BOOTSTRAP mask=15\n", 0, "abort-before")
        self.assertEqual(bootstrap["bootstrapDiagnostic"]["masks"], [0,15])
        self.assertFalse(bootstrap["passed"])
        counted = runtime.summarize(
            "BO_GUEST_SCENE_GATE mask=47 chainBucket=1 chainCount=20 admittedSamples=110\n",
            0, "abort-before")
        self.assertEqual(counted["nativeSceneGateDiagnostic"]["changes"][0]["admittedSamples"], 110)
        invalid_count = runtime.summarize(
            "BO_GUEST_SCENE_GATE mask=47 chainBucket=1 chainCount=20 admittedSamples=241\n",
            0, "abort-before")
        self.assertEqual(invalid_count["nativeSceneGateDiagnostic"]["status"], "invalid")
    def test_connection_categories_are_fixed_and_never_grant_acceptance(self):
        report = runtime.summarize(
            "GUEST_PART_CONNECTION_ERROR category=8\n"
            "GUEST_PART_CONNECTION_ERROR category=8\n"
            "GUEST_PART_CONNECTION_ERROR category=10\n"
            "GUEST_PART_CONNECTION_ERROR category=99\n"
            "GUEST_PART_CONNECTION_ERROR category=private-address\n", 0, "abort-before")
        self.assertEqual(report["connectionErrorCategories"], [8,10])
        self.assertFalse(report["passed"])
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

    def test_fixture_progress_tracks_last_observation_without_acceptance(self):
        rows = (
            "GUEST_PART_FIXTURE_PROGRESS phase=1 host=1 guest=0 count=0 hostCommit=0 guestCommit=0",
            "GUEST_PART_FIXTURE_PROGRESS phase=1 host=2 guest=0 count=1 hostCommit=0 guestCommit=0",
            "GUEST_PART_FIXTURE_PROGRESS phase=2 host=2 guest=1 count=1 hostCommit=0 guestCommit=0",
            "GUEST_PART_FIXTURE_PROGRESS phase=2 host=2 guest=3 count=2 hostCommit=0 guestCommit=0",
            "GUEST_PART_FIXTURE_PROGRESS phase=3 host=2 guest=3 count=2 hostCommit=0 guestCommit=0",
            "GUEST_PART_FIXTURE_PROGRESS phase=4 host=2 guest=3 count=2 hostCommit=1 guestCommit=0",
        )
        report = runtime.summarize("\n".join(rows), -9, "abort-before")
        progress = report["fixtureProgress"]
        self.assertFalse(report["passed"])
        self.assertEqual(progress["status"], "observed")
        self.assertEqual(progress["observedChanges"], 6)
        self.assertEqual(progress["phasesObserved"], [
            "host-start", "guest-join-roster", "prepare-attest", "both-commit"])
        self.assertEqual(progress["lastObservation"], {
            "phase": "both-commit", "host": "HOSTING", "guest": "JOINED",
            "hostRosterCount": 2, "hostCommitted": True, "guestCommitted": False})
        self.assertFalse(progress["rootCauseProven"])
        self.assertFalse(progress["capReached"])
        # A successful original marker sequence is still independently required.
        self.assertEqual(runtime.summarize("", -9, "abort-before")["fixtureProgress"],
                         {"status": "not-observed"})

    def test_fixture_progress_fail_closed_no_private_data(self):
        first = "GUEST_PART_FIXTURE_PROGRESS phase=1 host=2 guest=0 count=1 hostCommit=0 guestCommit=0"
        second = first.replace("phase=1", "phase=2").replace("guest=0", "guest=1")
        for text in (first + " private metadata",
                     first.replace("host=2", "host=9"),
                     first.replace("count=1", "count=5"),
                     first.replace("hostCommit=0", "hostCommit=2"),
                     second, first + "\n" + first,
                     first + "\n" + second + "\n" + first,
                     first + "\n" + second.replace("phase=2", "phase=4")):
            with self.subTest():
                self.assertEqual(runtime.fixture_progress(text),
                                 {"status": "invalid-or-ambiguous"})
        # A complete cap is a possibly censored observation, not a conclusion.
        alternating = [first, first.replace("count=1", "count=2")]
        capped = "\n".join(alternating * 16)
        self.assertTrue(runtime.fixture_progress(capped)["capReached"])
        self.assertEqual(runtime.fixture_progress(capped + "\n" + first),
                         {"status": "invalid-or-ambiguous"})
        markers = self.text("PROP_LIVE_JNI_TLS_EVENT_DELIVERED",
                            "INTEGRATED_ABORT_BEFORE_WRITE_VERIFIED")
        self.assertTrue(runtime.summarize(markers+"\n"+first+" private", 0,
                                          "abort-before")["passed"])

    def test_fixture_milestones_survive_cap_and_keep_roles_independent(self):
        def markers(steps):
            return "\n".join("GUEST_PART_FIXTURE_MILESTONE step=" + str(n) for n in steps)

        first = "GUEST_PART_FIXTURE_PROGRESS phase=1 host=2 guest=0 count=1 hostCommit=0 guestCommit=0"
        capped = "\n".join([first, first.replace("count=1", "count=2")] * 16)
        report = runtime.summarize(capped + "\n" + markers([1, 2, 3]), -9, "abort-before")
        self.assertTrue(report["fixtureProgress"]["capReached"])
        m = report["fixtureMilestones"]
        self.assertEqual(m["host"]["lastPositive"], "host-prepare-request-returned")
        self.assertEqual(m["guest"]["firstUnobserved"], "guest-exact-ticket-match")
        report = runtime.summarize(capped + "\n" + markers([*range(1, 9), 10]), -9, "abort-before")
        m = report["fixtureMilestones"]
        self.assertEqual(m["host"]["firstUnobserved"], "host-commit-observed")
        self.assertEqual(m["guest"]["lastPositive"], "guest-commit-observed")
        self.assertFalse(m["advanceGuardObserved"])
        self.assertFalse(report["passed"])
        self.assertFalse(m["rootCauseProven"])
        m = runtime.fixture_milestones(markers([*range(1, 9), 10, 9, 11]))
        self.assertTrue(m["advanceGuardObserved"])
        self.assertIsNone(m["host"]["firstUnobserved"])
        self.assertIsNone(m["guest"]["firstUnobserved"])

    def test_fixture_milestones_fail_closed_and_do_not_change_acceptance(self):
        first = "GUEST_PART_FIXTURE_MILESTONE step=1"
        self.assertEqual(runtime.fixture_milestones(""), {"status": "not-observed"})
        for text in (first + " private data", first.replace("=1", "=12"),
                     first.replace("=1", "=2"), first + "\n" + first,
                     first + "\n" + first.replace("=1", "=3"),
                     "\n".join(first.replace("=1", "=" + str(n))
                               for n in [*range(1, 9), 9, 11])):
            with self.subTest():
                self.assertEqual(runtime.fixture_milestones(text), {"status": "invalid-or-ambiguous"})
        accepted = self.text("PROP_LIVE_JNI_TLS_EVENT_DELIVERED",
                             "INTEGRATED_ABORT_BEFORE_WRITE_VERIFIED")
        report = runtime.summarize(accepted + "\n" + first + " private data", 0, "abort-before")
        self.assertTrue(report["passed"])
        self.assertEqual(report["fixtureMilestones"], {"status": "invalid-or-ambiguous"})
        self.assertFalse(report["twoDeviceSharedWorldVerified"])

    def test_update_startup_rejects_a_stale_library_before_launch(self):
        with tempfile.TemporaryDirectory() as directory:
            base = Path(directory)
            inputs = {name: base / name for name in ("library", "identity", "transition", "iso")}
            for path in inputs.values():
                path.touch()
            classes = base / "classes"
            classes.mkdir()
            output = base / "output"
            args = argparse.Namespace(**inputs, classes=classes, output=output,
                                      update_startup=True, seconds=180)
            with self.assertRaisesRegex(ValueError, "not built with private update startup"):
                runtime.run(args)
            self.assertFalse(output.exists())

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
        self.assertNotIn("BO_HEADLESS_SOURCE_POLLED_STARTUP", env)
        args.poll_startup = True
        self.assertEqual(runtime.trial_environment({}, args)["BO_HEADLESS_SOURCE_POLLED_STARTUP"], "1")


if __name__ == "__main__":
    unittest.main()
