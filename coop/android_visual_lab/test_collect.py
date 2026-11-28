# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import io
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from collect import watch_run


class CollectorTests(unittest.TestCase):
    def test_transport_failure_rejoins_same_watch(self):
        args = SimpleNamespace(run=123, repo="owner/repo")
        with patch("collect.subprocess.run", side_effect=[
            SimpleNamespace(returncode=1),
            SimpleNamespace(returncode=0, stdout=b'{"status":"in_progress"}'),
            SimpleNamespace(returncode=0),
        ]) as call:
            self.assertEqual(watch_run(args, io.StringIO()), 0)
        self.assertEqual(call.call_args_list[0].args[0], call.call_args_list[2].args[0])

    def test_terminal_failure_is_not_retried(self):
        with patch("collect.subprocess.run", side_effect=[
            SimpleNamespace(returncode=1),
            SimpleNamespace(returncode=0, stdout=b'{"status":"completed","conclusion":"failure"}'),
        ]) as call:
            self.assertEqual(watch_run(SimpleNamespace(run=123, repo="owner/repo"), io.StringIO()), 1)
        self.assertEqual(call.call_count, 2)

    def test_unknown_completion_fails_before_download(self):
        with patch("collect.subprocess.run", return_value=SimpleNamespace(returncode=1)) as call:
            with self.assertRaises(RuntimeError):
                watch_run(SimpleNamespace(run=123, repo="owner/repo"), io.StringIO())
        self.assertEqual(call.call_count, 6)
