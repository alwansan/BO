# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from startup_policy import StartupPolicy, first_mission_target, screen_flags


class StartupTests(unittest.TestCase):
    def test_first_mission_requires_exact_phrase_same_line(self):
        text = "text\tconf\tblock_num\tpar_num\tline_num\tleft\ttop\twidth\theight\nبدء\t90\t1\t1\t1\t10\t20\t20\t10\nالمهمة\t90\t1\t1\t1\t30\t20\t40\t10\n"
        self.assertEqual(first_mission_target(text), (40, 25))
        self.assertIsNone(first_mission_target(text.replace("المهمة", "الإعدادات")))
        self.assertIsNone(first_mission_target(text.replace("المهمة\t90\t1\t1\t1", "المهمة\t90\t1\t1\t2")))
    def test_owner_title_credit_requires_all_high_confidence_words(self):
        header = "text\twidth\tconf\n"
        body = "محمد\t41\t93\nعدنان\t39\t92\nELECTRONIC\t103\t96\nARTS\t43\t96\n"
        self.assertEqual(screen_flags(header + body, 960), (True, False))
        self.assertEqual(screen_flags(header + body.replace("عدنان", "غيره"), 960), (False, False))
        self.assertEqual(screen_flags(header + body.replace("41\t93", "41\t30"), 960), (False, False))
    def test_owner_delays_and_bounded_retries(self):
        p = StartupPolicy()
        def act(t, title=False):
            return p.action(t, title=title, menu=False, safe=True)
        self.assertIsNone(act(0))
        self.assertEqual(act(1, True), "title_tap")
        self.assertIsNone(act(5))
        self.assertEqual(act(6), "intro_skip_attempt")
        self.assertIsNone(act(8))
        self.assertEqual(act(9), "intro_skip_attempt")
        self.assertIsNone(act(12))

    def test_menu_or_modal_stops_all_further_input(self):
        for safe, menu in [(False, False), (True, True)]:
            p = StartupPolicy()
            self.assertIsNone(p.action(0, title=True, menu=menu, safe=safe))
            self.assertIsNone(p.action(9, title=True, menu=False, safe=True))
