# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from startup_policy import StartupPolicy


class StartupTests(unittest.TestCase):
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
