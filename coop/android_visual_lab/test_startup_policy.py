# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from startup_policy import PostStartCinematicPolicy, StartupPolicy, credit_from_tsv, first_mission_target, normal_difficulty_target, pause_glyph, screen_flags, startup_press


class StartupTests(unittest.TestCase):
    def test_early_artwork_does_not_spend_returned_title_budget(self):
        p = StartupPolicy()
        for now in (0, 3, 9):
            self.assertIsNone(p.action(now, title=True, menu=False, safe=True))
        self.assertEqual(p.title_attempts, 0)
        self.assertEqual(p.action(24, title=True, menu=False, safe=True,
                                 credit_ready=True), "title_tap")
        self.assertEqual(p.action(27, title=True, menu=False, safe=True), "title_tap")
        self.assertIsNone(p.action(30, title=True, menu=False, safe=True, credit_ready=True))
        self.assertIsNone(p.action(33, title=False, menu=False, safe=True, cinematic=True))
        self.assertIsNone(p.action(37, title=False, menu=False, safe=True, cinematic=True))
        self.assertEqual(p.action(38, title=False, menu=False, safe=True, cinematic=True),
                         "intro_skip_attempt")
        # The title credit animates away; its prior witness is not forgotten.
        self.assertEqual(p.action(41, title=True, menu=False, safe=True), "title_tap")
        self.assertIsNone(p.action(44, title=True, menu=False, safe=True, credit_ready=True))

    def test_post_start_movie_only_two_delayed_presses_never_unclassified_world(self):
        p = PostStartCinematicPolicy()
        self.assertFalse(p.action(0, cinematic=False, safe=True))
        self.assertFalse(p.action(1, cinematic=True, safe=False))
        self.assertFalse(p.action(2, cinematic=True, safe=True))
        self.assertFalse(p.action(6, cinematic=True, safe=True))
        self.assertTrue(p.action(7, cinematic=True, safe=True))
        self.assertFalse(p.action(9, cinematic=True, safe=True))
        self.assertTrue(p.action(10, cinematic=True, safe=True))
        self.assertFalse(p.action(20, cinematic=True, safe=True))
    def test_exact_translator_credit_arms_existing_title_budget(self):
        self.assertTrue(credit_from_tsv("text\tconf\n(@MohammePS4)\t54.6\n"))
        self.assertFalse(credit_from_tsv("text\tconf\n(@MohammePS4)\t40\n"))
        self.assertFalse(credit_from_tsv("text\tconf\n(@Other)\t99\n"))
        p = StartupPolicy()
        for t in (0, 4):
            self.assertIsNone(p.action(t, title=True, menu=False, safe=True))
        self.assertIsNone(p.action(8, title=True, menu=False, safe=True))
        self.assertEqual(p.action(12, title=True, menu=False, safe=True, credit_ready=True), "title_tap")
        self.assertEqual(p.action(16, title=True, menu=False, safe=True), "title_tap")
        self.assertIsNone(p.action(19, title=True, menu=False, safe=True, credit_ready=True))
        self.assertIsNone(p.action(19, title=False, menu=False, safe=True, cinematic=True))
        self.assertIsNone(p.action(20, title=True, menu=False, safe=True))
        self.assertEqual(p.action(22, title=True, menu=False, safe=True), "title_tap")
        self.assertIsNone(p.action(25, title=True, menu=False, safe=True, credit_ready=True))
    def test_controller_confirm_only_on_second_verified_title_attempt(self):
        self.assertEqual(startup_press("title_tap", 2, 960, 540),
                         ("gamepad", "keyevent", "--longpress", "KEYCODE_BUTTON_A"))
        self.assertEqual(startup_press("title_tap", 3, 960, 540),
                         ("gamepad", "keyevent", "--longpress", "KEYCODE_BUTTON_START"))
        self.assertEqual(startup_press("title_tap", 1, 960, 540)[0], "touchscreen")
        self.assertEqual(startup_press("intro_skip_attempt", 2, 960, 540),
                         ("gamepad", "keyevent", "--longpress", "KEYCODE_BUTTON_A"))
    def test_title_copyright_requires_complete_high_confidence_footer_and_year(self):
        text = "text\twidth\theight\ttop\tconf\n\t960\t540\t0\t-1\nجميع\t32\t33\t457\t93\nالحقوق\t46\t33\t457\t92\nمحفوظة.\t62\t33\t457\t89\n2006-\t14\t13\t468\t53\n"
        self.assertEqual(screen_flags(text, 960), (True, False))
        self.assertEqual(screen_flags(text.replace("2006-", "2007"), 960), (False, False))
        self.assertEqual(screen_flags(text.replace("457", "57").replace("468", "68"), 960), (False, False))
    def test_persistent_title_retries_once_after_three_seconds(self):
        p = StartupPolicy()
        def title(t):
            return p.action(t, title=True, menu=False, safe=True, credit_ready=True)
        self.assertEqual(title(0), "title_tap")
        self.assertIsNone(title(2))
        self.assertEqual(title(3), "title_tap")
        self.assertIsNone(title(9))
        self.assertIsNone(title(30))
    def test_difficulty_requires_heading_and_single_normal_label(self):
        text = "text\tconf\tleft\ttop\twidth\theight\nاختيار\t90\t1\t1\t10\t10\nمستوى\t90\t12\t1\t10\t10\nالصعوبة\t90\t24\t1\t10\t10\nعادي\t90\t40\t50\t20\t10\n"
        self.assertEqual(normal_difficulty_target(text), (50, 55))
        self.assertIsNone(normal_difficulty_target(text.replace("الصعوبة", "المهمة")))
        self.assertIsNone(normal_difficulty_target(text + "عادي\t90\t40\t60\t20\t10\n"))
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
            return p.action(t, title=title, menu=False, safe=True, cinematic=t >= 2 and not title,
                            credit_ready=title)
        self.assertIsNone(act(0))
        self.assertEqual(act(1, True), "title_tap")
        self.assertIsNone(act(2))
        self.assertIsNone(act(6))
        self.assertEqual(act(7), "intro_skip_attempt")
        self.assertIsNone(act(9))
        self.assertEqual(act(10), "intro_skip_attempt")
        self.assertIsNone(act(12))

    def test_already_playing_intro_requires_delay_without_title_tap(self):
        p = StartupPolicy()
        self.assertIsNone(p.action(0, title=False, menu=False, safe=True, cinematic=True))
        self.assertEqual(p.action(5, title=False, menu=False, safe=True, cinematic=True), "intro_skip_attempt")

    def test_intro_then_title_is_separate_state_despite_slow_observation(self):
        p = StartupPolicy()
        self.assertIsNone(p.action(0, title=False, menu=False, safe=True, cinematic=True))
        self.assertEqual(p.action(20, title=False, menu=False, safe=True, cinematic=True), "intro_skip_attempt")
        self.assertEqual(p.action(35, title=True, menu=False, safe=True, credit_ready=True), "title_tap")
        self.assertIsNone(p.action(36, title=True, menu=False, safe=True))
        self.assertIsNone(p.action(40, title=False, menu=False, safe=True, cinematic=True))
        self.assertEqual(p.action(45, title=False, menu=False, safe=True, cinematic=True), "intro_skip_attempt")

    def test_pre_title_budget_does_not_prevent_later_title_and_post_title_skip(self):
        p = StartupPolicy()
        def intro(t):
            return p.action(t, title=False, menu=False, safe=True, cinematic=True)
        self.assertIsNone(intro(0))
        self.assertEqual(intro(5), "intro_skip_attempt")
        self.assertEqual(intro(8), "intro_skip_attempt")
        self.assertEqual(intro(11), "intro_skip_attempt")
        self.assertEqual(intro(14), "intro_skip_attempt")
        self.assertIsNone(intro(17))
        self.assertFalse(p.done)
        self.assertEqual(p.action(20, title=True, menu=False, safe=True, credit_ready=True), "title_tap")
        self.assertIsNone(intro(25))
        self.assertEqual(intro(30), "intro_skip_attempt")
        self.assertEqual(intro(33), "intro_skip_attempt")
        self.assertIsNone(intro(36))
        self.assertTrue(p.done)

    def test_pause_glyph_rejects_flat_or_invalid_patch(self):
        self.assertFalse(pause_glyph(b""))
        self.assertFalse(pause_glyph(bytes([150] * 576)))
        raw = bytearray(576)
        for y in range(24):
            for x in [6, 7, 8, 14, 15, 16]:
                raw[y * 24 + x] = 160
        self.assertTrue(pause_glyph(raw))

    def test_menu_or_modal_stops_all_further_input(self):
        for safe, menu in [(False, False), (True, True)]:
            p = StartupPolicy()
            self.assertIsNone(p.action(0, title=True, menu=menu, safe=safe))
            self.assertIsNone(p.action(9, title=True, menu=False, safe=True))
