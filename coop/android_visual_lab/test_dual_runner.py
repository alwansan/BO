# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from dual_runner import paired_world_contracts, phrase_target


class DualRunnerTests(unittest.TestCase):
    def test_connected_committed_pair_is_not_shared_world(self):
        report = paired_world_contracts(
            "1795000000000 ROOM_HOSTING\n1795000000001 STORY_HOST_COMMITTED\n",
            "1795000000000 ROOM_JOINED\n1795000000001 STORY_GUEST_COMMITTED\n")
        self.assertEqual(report["status"], "not_ready")
        self.assertTrue(report["missing_host_contracts"])
        self.assertTrue(report["missing_guest_contracts"])
        self.assertEqual(report["scope"], "log_contract_preflight_only_not_runtime_proof")

    def test_missing_event_capture_does_not_accept_pair(self):
        report = paired_world_contracts("", "cat: file missing")
        self.assertEqual(report["status"], "not_ready")
    def test_phrase_requires_same_line_and_exact_words(self):
        text = "text\tconf\tblock_num\tpar_num\tline_num\tleft\ttop\twidth\theight\nHOST\t90\t1\t1\t1\t10\t20\t30\t10\nROOM\t90\t1\t1\t1\t45\t20\t30\t10\n"
        self.assertEqual(phrase_target(text, "HOST ROOM"), (42, 25))
        self.assertIsNone(phrase_target(text, "JOIN ROOM"))
        self.assertIsNone(phrase_target(text.replace("ROOM\t90\t1\t1\t1", "ROOM\t90\t1\t1\t2"), "HOST ROOM"))
