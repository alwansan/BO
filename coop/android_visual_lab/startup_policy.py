"""Bounded owner-described intro skipping; never selects a menu or a mission."""
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import csv
import io


def screen_flags(tsv, width):
    words = list(csv.DictReader(io.StringIO(tsv), delimiter="\t"))
    text = " ".join(row.get("text", "") for row in words).casefold()
    menu = any(word in text for word in ("co-op", "room", "[tap]", "المهمة", "الإعدادات", "اختيار"))
    title = any(row.get("text", "").casefold().strip() == "black"
                and int(row.get("width", 0)) > width * .35
                and float(row.get("conf", -1)) >= 60 for row in words)
    # Owner-identified Arabic title credit is more legible than the stylized logo.
    reliable = {row.get("text", "").strip("\u200e\u200f: ")
                for row in words if float(row.get("conf", -1)) >= 85}
    credit = {"محمد", "عدنان", "ELECTRONIC", "ARTS"}.issubset(reliable)
    title = title or credit
    return title, menu


class StartupPolicy:
    def __init__(self):
        self.title_tapped_at = None
        self.last_tap_at = None
        self.skips = 0
        self.done = False

    def action(self, now, *, title, menu, safe):
        if self.done:
            return None
        if menu or not safe:
            self.done = True
            return None
        if self.title_tapped_at is None:
            if not title:
                return None
            self.title_tapped_at = self.last_tap_at = now
            return "title_tap"
        if self.skips >= 2 or now - self.title_tapped_at > 15:
            self.done = True
            return None
        delay = 5 if self.skips == 0 else 3
        if now - self.last_tap_at >= delay and not title:
            self.last_tap_at = now
            self.skips += 1
            return "intro_skip_attempt"
        return None
