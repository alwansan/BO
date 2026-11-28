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


def first_mission_target(tsv):
    """Only the exact owner-visible main-menu phrase, not arbitrary confirmation."""
    rows = list(csv.DictReader(io.StringIO(tsv), delimiter="\t"))
    lines = {}
    for row in rows:
        if float(row.get("conf", -1)) < 50:
            continue
        key = tuple(row.get(k) for k in ("block_num", "par_num", "line_num"))
        lines.setdefault(key, []).append(row)
    for line in lines.values():
        words = {r.get("text", "").strip("\u200e\u200f ") for r in line}
        if not {"بدء", "المهمة"}.issubset(words):
            continue
        matched = [r for r in line if r.get("text", "").strip("\u200e\u200f ") in {"بدء", "المهمة"}]
        left = min(int(r["left"]) for r in matched)
        top = min(int(r["top"]) for r in matched)
        right = max(int(r["left"]) + int(r["width"]) for r in matched)
        bottom = max(int(r["top"]) + int(r["height"]) for r in matched)
        return ((left + right) // 2, (top + bottom) // 2)
    return None
