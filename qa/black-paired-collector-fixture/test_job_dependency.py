"""No real apt, device, network or owner inputs in these tests."""
from pathlib import Path
from types import SimpleNamespace
import unittest
from unittest.mock import Mock

from job_dependency import DependencyBlocked, EXPECTED_ENV, ensure_libpulse

SDK = Path("/synthetic-sdk")
ENV = dict(EXPECTED_ENV)
OS = {"ID": "ubuntu", "VERSION_ID": "24.04"}
MISSING = {"status": "missing", "lddExitCode": 0}
RESOLVED = {"status": "resolved", "lddExitCode": 0}
UPDATE = ["sudo", "-n", "apt-get", "update", "-qq"]
INSTALL = ["sudo", "-n", "apt-get", "install", "-y", "--no-install-recommends", "libpulse0"]


class DependencyAdmissionTests(unittest.TestCase):
    def execute(self, observations, exits=(), env=None, release=None):
        report = {}
        probe = Mock(side_effect=observations)
        command = Mock(side_effect=[SimpleNamespace(returncode=x) for x in exits])
        error = None
        try:
            ensure_libpulse(SDK, report, probe=probe, command=command,
                            environ=ENV if env is None else env,
                            release=OS if release is None else release)
        except DependencyBlocked as exc:
            error = str(exc)
        return report, probe, command, error

    def test_resolved_does_not_install(self):
        r, p, c, err = self.execute([RESOLVED])
        self.assertIsNone(err)
        self.assertTrue(r["verified"])
        self.assertFalse(r["attempted"])
        c.assert_not_called()
        p.assert_called_once_with(SDK)

    def test_exact_missing_only_one_official_package_and_recheck(self):
        r, p, c, err = self.execute([MISSING, RESOLVED], [0, 0])
        self.assertIsNone(err)
        self.assertTrue(r["verified"])
        self.assertEqual(r["outcome"], "libpulse0_repair_verified")
        self.assertEqual([call.args[0] for call in c.call_args_list], [UPDATE, INSTALL])
        self.assertEqual(p.call_count, 2)

    def test_scope_is_job_branch_repository_runner_and_os(self):
        for key in ENV:
            env = dict(ENV, **{key: "wrong"})
            with self.subTest(key=key):
                r, p, c, err = self.execute([], env=env)
                self.assertIsNotNone(err)
                self.assertEqual(r["outcome"], "environment_not_authorized")
                p.assert_not_called()
                c.assert_not_called()
        r, p, c, err = self.execute([], release={"ID":"ubuntu","VERSION_ID":"26.04"})
        self.assertIsNotNone(err)
        p.assert_not_called()
        c.assert_not_called()

    def test_ambiguous_or_failed_dependency_query_never_repairs(self):
        for observation in ({"status":"missing","lddExitCode":1},
                            {"status":"not_listed","lddExitCode":0},
                            {"status":"ambiguous","lddExitCode":0},
                            {"status":"qemu_unavailable"}):
            r, p, c, err = self.execute([observation])
            self.assertIsNotNone(err)
            self.assertFalse(r["verified"])
            c.assert_not_called()

    def test_policy_denied_update_stops_before_install(self):
        r, p, c, err = self.execute([MISSING], [1])
        self.assertIsNotNone(err)
        self.assertFalse(r["installAttempted"])
        self.assertEqual([call.args[0] for call in c.call_args_list], [UPDATE])
        self.assertEqual(p.call_count, 1)

    def test_install_or_resolution_failure_stops(self):
        for after, code in ((RESOLVED,1),(MISSING,0),({"status":"resolved","lddExitCode":1},0)):
            r, p, c, err = self.execute([MISSING,after], [0,code])
            self.assertIsNotNone(err)
            self.assertFalse(r["verified"])
            self.assertEqual(c.call_count, 2)
            self.assertEqual(p.call_count, 2)


if __name__ == "__main__":
    unittest.main()
