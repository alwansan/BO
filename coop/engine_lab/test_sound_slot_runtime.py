# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from sound_slot_runtime import pool_continuity_observations, release_observations, summarize, trial_environment


class SoundSlotRuntimeTests(unittest.TestCase):
    def test_pool_endpoint_equality_never_proves_lifetime(self):
        text = "BO_ANDROID_PRIVATE_SOUND_POOL_CONTINUITY 2133 0 1 0 0 1 1 1 1 0 0 0"
        report = summarize(text, 0)
        self.assertEqual(report["poolContinuityObservations"][0]["equal"], 1)
        self.assertFalse(report["lifetimeProven"])
        with self.assertRaises(ValueError):
            pool_continuity_observations(text[:-1] + "1")
    def test_jvm_signal_handler_conflict_is_not_lost_as_zero_jni_warnings(self):
        report = summarize("Warning: SIGSEGV handler modified!\n", 124)
        self.assertEqual(report["jvmSignalHandlerWarnings"], 1)
        self.assertFalse(report["engineCompletedSuccessfully"])
    def test_release_observation_never_promotes_slot_counts_to_ready(self):
        row = "1 9 10 4 4 4 4 0 4 0 4 6 6 0 6 0 1 0 1 0 0 0"
        report = summarize("BO_ANDROID_PRIVATE_SOUND_OWNER_RELEASE " + row, 124)
        self.assertEqual(report["releaseObservations"][0]["clearedRecords"], 4)
        self.assertFalse(report["lifetimeProven"])
        self.assertFalse(report["p2FiringVerified"])
        with self.assertRaises(ValueError):
            release_observations("BO_ANDROID_PRIVATE_SOUND_OWNER_RELEASE " + row[:-1] + "1")
        with self.assertRaises(ValueError):
            release_observations("BO_ANDROID_PRIVATE_SOUND_OWNER_RELEASE 1 2")
    def test_restart_removes_stale_trial_flags_and_allows_original_pause_path(self):
        env = trial_environment({"PATH": "preserved", "SCRIPT": "old",
                                 "BO_HEADLESS_PROP_TRACE": "1",
                                 "BO_HEADLESS_P2_NATIVE_MOTION": "1"}, restart=True)
        self.assertEqual(env["PATH"], "preserved")
        self.assertNotIn("SCRIPT", env)
        self.assertNotIn("BO_HEADLESS_PROP_TRACE", env)
        self.assertNotIn("BO_HEADLESS_PROP_STOCK_ONLY", env)
        self.assertNotIn("BO_HEADLESS_P2_NATIVE_MOTION", env)
        self.assertEqual(env["BO_HEADLESS_NATIVE_RESTART"], "1")
        self.assertEqual(env["BO_HEADLESS_P2_SOUND_RELEASE_AUDIT"], "1")
        self.assertEqual(env["BO_HEADLESS_ROOT_ARENA_TRACE"], "1")
        self.assertEqual(env["BO_HEADLESS_JAVA_HOSTED_RUNTIME"], "1")
        self.assertEqual(env["BO_HEADLESS_P2_SOUND_POOL_CONTINUITY"], "1")
    def test_timeout_preserves_abort_and_destroyed_mutex_evidence(self):
        report = summarize("private signal=6\nFORTIFY: pthread_mutex_lock called on a destroyed mutex\n", 124)
        self.assertEqual(report["signals"], [6])
        self.assertEqual(report["destroyedMutexWarnings"], 1)
        self.assertFalse(report["engineCompletedSuccessfully"])
    def test_root_publication_without_generation_is_not_lifetime_proof(self):
        report = summarize("BO_ANDROID_PRIVATE_SOUND_MANAGER_ROOT_SCOPE 0 0 1\n", 124)
        self.assertEqual(report["managerRootScopeObservations"], 1)
        self.assertFalse(report["managerRootGenerationObserved"])
        self.assertFalse(report["lifetimeProven"])
        report = summarize("BO_ANDROID_PRIVATE_SOUND_MANAGER_ROOT_SCOPE 1 1 1\n", 124)
        self.assertTrue(report["managerRootGenerationObserved"])
        self.assertFalse(report["lifetimeProven"])
    def test_observation_does_not_convert_timeout_to_success_or_p2_ownership(self):
        text = "\n".join([
            "BO_ANDROID_PRIVATE_SOUND_SLOT_SNAPSHOT 0 2 0 0 0 37 0 0 0 0 0 0",
            "BO_ANDROID_PRIVATE_SOUND_SLOT_SNAPSHOT 1 2 4 4 0 33 0 0 0 4 4 4",
            "BO_ANDROID_PRIVATE_SOUND_SLOT_SNAPSHOT 2 2 4 4 0 33 0 0 0 4 4 4",
            "renderer: frame 3720,",
        ])
        report = summarize(text, 124)
        self.assertTrue(report["naturalEmptyToFourAndBindingObserved"])
        self.assertTrue(report["timedOut"])
        self.assertFalse(report["engineCompletedSuccessfully"])
        self.assertFalse(report["lifetimeProven"])
        self.assertFalse(report["p2FiringVerified"])

    def test_malformed_and_inconsistent_counts_rejected(self):
        for row in ["0 2", "0 2 99 4 0 33 0 0 0 4 4 4", "0 2 4 4 0 37 0 0 0 4 4 4"]:
            with self.assertRaises(ValueError):
                summarize("BO_ANDROID_PRIVATE_SOUND_SLOT_SNAPSHOT " + row, 0)

    def test_exit_zero_without_markers_is_not_construction_evidence(self):
        self.assertFalse(summarize("", 0)["naturalEmptyToFourAndBindingObserved"])
