"""Bounded owner-described intro skipping; never selects a menu or a mission."""
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import csv
import io
import re
import subprocess


def startup_press(action, title_attempts, width, height):
    if action == "title_tap" and title_attempts == 3:
        # Original title is PRESS START; Android LooseKey(108) maps this to
        # Xbox buttons bit4. Keep A for the independently classified movies.
        return ("gamepad", "keyevent", "--longpress", "KEYCODE_BUTTON_START")
    if action == "intro_skip_attempt" or (action == "title_tap" and title_attempts >= 2):
        # Pinned native LooseKey(96) maps Android BUTTON_A to Xbox analog[0].
        # BlackActivity's loose-controller path requires SOURCE_GAMEPAD;
        # the shell's default keyboard source would bypass nativeLooseKey.
        return ("gamepad", "keyevent", "--longpress", "KEYCODE_BUTTON_A")
    x, y = str(int(width * .7)), str(int(height * .45))
    return ("touchscreen", "swipe", x, y, x, y, "400")


def credit_from_tsv(tsv):
    return any(re.sub(r"[^a-z0-9@]", "", row.get("text", "").casefold()) == "@mohammeps4"
               and float(row.get("conf", -1)) >= 50
               for row in csv.DictReader(io.StringIO(tsv), delimiter="\t"))


def translator_credit(image):
    crop = subprocess.run(
        ["ffmpeg", "-v", "error", "-i", str(image), "-vf",
         "crop=iw*0.35:ih*0.035:iw*0.34:ih*0.71,scale=1800:-1,format=gray",
         "-frames:v", "1", "-f", "image2pipe", "-vcodec", "png", "-"],
        capture_output=True, timeout=10, check=True)
    ocr = subprocess.run(["tesseract", "stdin", "stdout", "-l", "eng", "--psm", "7", "tsv"],
                         input=crop.stdout, capture_output=True, timeout=15, check=True)
    return credit_from_tsv(ocr.stdout.decode(errors="replace")), ocr.stdout


class PostStartCinematicPolicy:
    """Two original confirmation presses only on a classified story movie."""
    def __init__(self):
        self.seen_at = None
        self.last_at = None
        self.attempts = 0

    def action(self, now, *, cinematic, safe):
        if not safe or not cinematic or self.attempts >= 2:
            return False
        if self.seen_at is None:
            self.seen_at = now
            return False
        previous = self.seen_at if self.last_at is None else self.last_at
        if now - previous < (5 if self.attempts == 0 else 3):
            return False
        self.attempts += 1
        self.last_at = now
        return True


def pause_glyph(raw):
    if len(raw) != 24 * 24:
        return False
    def mean(columns):
        samples = [raw[y * 24 + x] for y in range(4, 20) for x in columns]
        return sum(samples) / len(samples)
    left, right, gap, edge = mean(range(6, 9)), mean(range(14, 17)), mean([10, 11]), mean([1, 2, 20, 21])
    return left > 100 and right > 100 and min(left, right) - max(gap, edge) > 65


def cinematic_overlay(image):
    result = subprocess.run(
        ["ffmpeg", "-v", "error", "-i", str(image), "-vf",
         "crop=iw*0.026:ih*0.045:iw*0.515:ih*0.048,scale=24:24,format=gray",
         "-frames:v", "1", "-f", "rawvideo", "-"],
        capture_output=True, timeout=10, check=True)
    return pause_glyph(result.stdout)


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
    height = max((int(row.get("height", 0)) for row in words), default=0)
    footer = [row for row in words
              if height > 0 and int(row.get("top", 0)) >= height * .8]
    rights = {row.get("text", "").strip("\u200e\u200f: .")
              for row in footer if float(row.get("conf", -1)) >= 85}
    copyright_title = ({"جميع", "الحقوق", "محفوظة"}.issubset(rights)
                       and any("2006" in row.get("text", "")
                               and float(row.get("conf", -1)) >= 50 for row in footer))
    title = title or credit or copyright_title
    return title, menu


class StartupPolicy:
    def __init__(self):
        self.title_tapped_at = None
        self.last_tap_at = None
        self.skips = 0
        self.done = False
        self.intro_seen_at = None
        self.title_pressed = False
        self.total_skips = 0
        self.title_attempts = 0
        self.credit_seen = False
        self.movie_after_title = False

    def action(self, now, *, title, menu, safe, cinematic=False, credit_ready=False):
        if self.done:
            return None
        if menu or not safe:
            self.done = True
            return None
        # The animated logo/copyright precedes the owner's translator credit.
        # It identifies the title, not its input-ready point. Preserve the
        # credit witness when a movie returns to title without its credit yet.
        if title and not cinematic and credit_ready:
            self.credit_seen = True
        if cinematic and not title and self.title_pressed:
            self.movie_after_title = True
        # Reserve the final START confirmation for a title observed after a
        # movie, not another sample of the same slowly advancing title.
        title_limit = 3 if self.movie_after_title else 2
        if title and not cinematic and self.credit_seen and self.title_attempts < title_limit and (
                not self.title_pressed or now - self.last_tap_at >= 3):
            self.title_pressed = True
            self.title_attempts += 1
            self.title_tapped_at = self.last_tap_at = now
            self.intro_seen_at = None
            self.skips = 0
            return "title_tap"
        if self.title_tapped_at is None:
            if not title and not cinematic:
                return None
            self.title_tapped_at = self.last_tap_at = now
        if cinematic and self.intro_seen_at is None:
            self.intro_seen_at = self.last_tap_at = now
        if self.total_skips >= 6 or (self.title_pressed and self.skips >= 2):
            self.done = True
            return None
        if self.skips >= (2 if self.title_pressed else 4):
            return None  # Keep watching for the title after pre-title videos.
        if self.intro_seen_at is not None and now - self.intro_seen_at > 120:
            return None
        delay = 5 if self.skips == 0 else 3
        if cinematic and now - self.last_tap_at >= delay and not title:
            self.last_tap_at = now
            self.skips += 1
            self.total_skips += 1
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


def normal_difficulty_target(tsv):
    rows = list(csv.DictReader(io.StringIO(tsv), delimiter="\t"))
    good = [r for r in rows if float(r.get("conf", -1)) >= 50]
    words = {r.get("text", "").strip("\u200e\u200f ") for r in good}
    if not {"اختيار", "مستوى", "الصعوبة", "عادي"}.issubset(words):
        return None
    matches = [r for r in good if r.get("text", "").strip("\u200e\u200f ") == "عادي"]
    if len(matches) != 1:
        return None
    row = matches[0]
    return (int(row["left"]) + int(row["width"]) // 2,
            int(row["top"]) + int(row["height"]) // 2)
