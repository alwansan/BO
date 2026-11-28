# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from dual_runner import phrase_target


class DualRunnerTests(unittest.TestCase):
    def test_phrase_requires_same_line_and_exact_words(self):
        text = "text\tconf\tblock_num\tpar_num\tline_num\tleft\ttop\twidth\theight\nHOST\t90\t1\t1\t1\t10\t20\t30\t10\nROOM\t90\t1\t1\t1\t45\t20\t30\t10\n"
        self.assertEqual(phrase_target(text, "HOST ROOM"), (42, 25))
        self.assertIsNone(phrase_target(text, "JOIN ROOM"))
        self.assertIsNone(phrase_target(text.replace("ROOM\t90\t1\t1\t1", "ROOM\t90\t1\t1\t2"), "HOST ROOM"))
