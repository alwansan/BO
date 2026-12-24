"""Two real app instances: ordinary UI, explicit adb transport, encrypted evidence."""
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import argparse
import binascii
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
import runpy
import re
from pathlib import Path
import subprocess
import time
import xml.etree.ElementTree as ET

from body_pixels import background_hint, measure_capture, summarize_motion, turn_view_hint
from pair_network import cleanup_commands, forwarding_commands
from ui_capture import fresh_ui_xml
from runner import png_size, require_emulator_fixture, select_target
from fixture_settings import PAIRED_RENDER_PERCENT
from startup_policy import cinematic_overlay, normal_difficulty_target
from scene_gap_summary import (capture_snapshot, summarize_pair,
                               summarize_story_pair, summarize_gate_pair, summarize_film_interval,
                               summarize_confirm_interval, summarize_stage_opens, resource_open_hint,
                               touch_look_interval, body_gpu_interval, preview_target_interval,
                               pair_present_interval, eye_gap_interval, STORY_STEPS, ROOM_ROW)


def room_menu_back_key(tsv):
    # Before room creation only: exact original difficulty heading and row,
    # never arbitrary menu text, movie, gameplay or an Android modal.
    if normal_difficulty_target(tsv) is not None:
        return ("gamepad", "keyevent", "--longpress", "KEYCODE_BUTTON_B")
    return None


def paired_world_contracts(host_events, guest_events):
    checker = Path(__file__).resolve().parents[1] / "analysis" / "original_shared_world_acceptance.py"
    evaluate = runpy.run_path(str(checker))["evaluate"]
    return evaluate(host_events, guest_events)


def discovered_room(xml, package):
    nodes = list(ET.fromstring(xml).iter("node"))
    if any(n.get("resource-id") == "android:id/alertTitle" for n in nodes):
        raise RuntimeError("Modal during discovery")
    rows = [n for n in nodes if n.get("package") == package
            and n.get("class") == "android.widget.Button"
            and n.get("text", "").endswith(" — انضمام")]
    if len(rows) > 1:
        raise RuntimeError("Ambiguous discovery in isolated lab")
    if rows and rows[0].get("enabled") == "true":
        label = rows[0].get("text")
        if label.endswith(" · BLACK LAN · 1/4 — انضمام"):
            return label
    return None


def lobby_status(xml, package):
    # Only the app's own RoomOverlay.describe TextView, never a discovery
    # button, a player name, or a substring in the surrounding menu.
    nodes = list(ET.fromstring(xml).iter("node"))
    if any(n.get("resource-id") == "android:id/alertTitle" for n in nodes):
        return "blocked", None
    texts = [n.get("text", "") for n in nodes if n.get("package") == package
             and n.get("class") == "android.widget.TextView" and n.get("text", "").startswith("STATE: ")]
    if len(texts) != 1:
        return "unknown", None
    phase = re.match(r"STATE: (IDLE|CONNECTING|JOINED|HOSTING|ERROR)(?=\s|$)", texts[0])
    counts = re.findall(r"اللاعبون المتصلون: ([1-4])/4(?=\s|$)", texts[0])
    return (phase[1] if phase else "unknown", int(counts[0]) if len(counts) == 1 else None)


def host_start_target(xml, package):
    if lobby_status(xml, package) != ("HOSTING", 2):
        return None
    label = "START • المرحلة الأولى — 2 إلى 4 لاعبين"
    buttons = [node for node in ET.fromstring(xml).iter("node")
               if node.get("package") == package and node.get("class") == "android.widget.Button"
               and node.get("text") == label]
    if len(buttons) != 1 or buttons[0].get("enabled") != "true":
        return None
    return select_target(ET.tostring(buttons[0]), {label}, {package})


def join_failure(xml, package):
    # Exact RoomSession.failure description, never a player name or raw text.
    if lobby_status(xml, package) != ("ERROR", None):
        return "unknown"
    messages = {
        "Network timeout: check Wi-Fi and access-point isolation": "timeout",
        "Host unreachable: check Wi-Fi or VPN peer connectivity": "unreachable",
        "Network connection closed or unavailable": "closed",
        "Automatic connection failed; check that both phones use the same game build": "handshake",
        "Could not prepare the automatic connection": "security",
        "Incompatible game version": "version",
        "Room is full": "full",
        "Mission in progress; join between missions": "active-story",
        "Too many failed attempts": "rate-limit",
        "Room rejected": "rejected",
    }
    for node in ET.fromstring(xml).iter("node"):
        if node.get("package") == package and node.get("class") == "android.widget.TextView":
            lines = node.get("text", "").splitlines()
            if len(lines) >= 2 and lines[0] == "STATE: ERROR":
                return messages.get(lines[1], "unknown")
    return "unknown"


def discovery_routes(before, after):
    """Diagnostic only. Never expose endpoints or use these events to retry."""
    if (not before or not after or before.identity != after.identity or not before.room_rows
            or after.room_rows[:len(before.room_rows)] != before.room_rows):
        return []
    allowed = {b"JOIN_ROUTE_SINGLE": "single", b"JOIN_ROUTE_MULTIPLE": "multiple",
               b"JOIN_ROUTE_CHANGED": "changed", b"JOIN_ROUTE_REPEATED": "repeated",
               b"JOIN_ROUTE_DIFFERENT_HOST": "different-host"}
    routes = []
    pending = None
    for row in after.room_rows[len(before.room_rows):]:
        match = ROOM_ROW.fullmatch(row)
        if not match or match[1] in (b"ROOM_LOG_EVENTS_DROPPED", b"ROOM_AUTOMATIC_LOG_BUFFER_OVERFLOW",
                                     b"APP_ACTIVITY_STARTED", b"ROOM_LEFT", b"JOIN_INPUT_ERROR"):
            return []
        if match[1].startswith(b"JOIN_ROUTE_"):
            if pending is not None or match[1] not in allowed or len(routes) >= 2:
                return []
            pending = allowed[match[1]]
            if (pending in ("single", "multiple")) != (not routes):
                return []
        elif match[1] == b"JOIN_REQUEST":
            # The async writer may have only flushed the route marker.
            # Count a decision only once the UI also logged its request.
            if pending is None:
                return []
            routes.append(pending)
            pending = None
    return routes if pending is None else []


def confirm_pair(host, guest, label, summary):
    report = summary["join_check"] = {"retried": False}
    summary["pair_step"] = "guest-join-confirm"
    idle = 0
    retry_label = label
    first_error = None
    for _ in range(12):
        _, xml = guest.capture("guest-join-status")
        phase, count = lobby_status(xml, guest.package)
        report.update(guest_phase=phase, guest_count=count)
        if phase == "JOINED" and count == 2:
            break
        if phase == "ERROR":
            reason = join_failure(xml, guest.package)
            report["last_error"] = reason
            report.setdefault("first_error", reason)
            if reason not in ("timeout", "unreachable") or count is not None:
                retry_label = None
            elif retry_label and first_error is None:
                first_error = time.monotonic()
            elif (retry_label and time.monotonic() - first_error >= 6
                  and discovered_room(xml, guest.package) == retry_label):
                # Allow one scan cycle and revalidate both ends. Never
                # retry TLS failures, server rejections or manual routes.
                _, host_xml = host.capture("host-after-network-error")
                if lobby_status(host_xml, host.package) == ("HOSTING", 1):
                    _, fresh = guest.capture("guest-after-network-error")
                    if (join_failure(fresh, guest.package) == reason
                            and discovered_room(fresh, guest.package) == retry_label):
                        report["retried"] = guest.xml_press(fresh, {retry_label})
                retry_label = None
        elif first_error is not None or phase in ("JOINED", "HOSTING", "blocked", "unknown"):
            retry_label = None
        # Auto-scan replaces the button list periodically. A press may
        # miss a disappearing row. Never retry a pending join.
        if phase in ("CONNECTING", "JOINED", "ERROR", "HOSTING", "blocked"):
            label = None
        idle = idle + 1 if phase == "IDLE" and count is None else 0
        if label and idle >= 2 and discovered_room(xml, guest.package) == label:
            _, host_xml = host.capture("host-before-join-retry")
            if lobby_status(host_xml, host.package) == ("HOSTING", 1):
                _, fresh = guest.capture("guest-before-join-retry")
                if (lobby_status(fresh, guest.package) == ("IDLE", None)
                        and discovered_room(fresh, guest.package) == label):
                    report["retried"] = guest.xml_press(fresh, {label})
            retry_label = label = None
        time.sleep(2)
    else:
        raise RuntimeError("Guest join not confirmed")
    summary["pair_step"] = "host-roster-confirm"
    for _ in range(12):
        _, xml = host.capture("host-roster-status")
        phase, count = lobby_status(xml, host.package)
        report.update(host_phase=phase, host_count=count)
        if phase == "HOSTING" and count == 2:
            return
        time.sleep(2)
    raise RuntimeError("Host roster not confirmed")


def replace_local_test_address(device, field):
    value = field.get("text", "")
    if len(value) > 64:
        raise RuntimeError("Unexpected join field length")
    target = select_target(ET.tostring(field), {value, field.get("content-desc", "")},
                           {device.package})
    if target is None:
        raise RuntimeError("Join address bounds invalid")
    device.press(target)
    device.adb("shell", "input", "keyevent", "KEYCODE_MOVE_END")
    if value:
        device.adb("shell", "input", "keyevent", *(["KEYCODE_DEL"] * len(value)))
    device.adb("shell", "input", "text", "127.0.0.1")


def bootstrap_pair_serially(host, guest, bootstrap, before_pause=None, before_resume=None):
    results = [bootstrap(host)]
    if before_pause is not None:
        before_pause()
    host.adb("shell", "input", "keyevent", "KEYCODE_HOME")
    results.append(bootstrap(guest))
    if before_resume is not None:
        before_resume()
    host.adb("shell", "am", "start", "-n",
             host.package + "/com.racas.black.BlackActivity")
    return results


def phrase_target(tsv, phrase):
    import csv
    import io
    lines = {}
    for row in csv.DictReader(io.StringIO(tsv), delimiter="\t"):
        if float(row.get("conf", -1)) < 50:
            continue
        key = tuple(row.get(k) for k in ("block_num", "par_num", "line_num"))
        lines.setdefault(key, []).append(row)
    wanted = phrase.casefold().split()
    for rows in lines.values():
        words = [r.get("text", "").casefold().strip("\u200e\u200f ") for r in rows]
        for start in range(len(words) - len(wanted) + 1):
            if words[start:start + len(wanted)] != wanted:
                continue
            matched = rows[start:start + len(wanted)]
            x0 = min(int(r["left"]) for r in matched)
            y0 = min(int(r["top"]) for r in matched)
            x1 = max(int(r["left"]) + int(r["width"]) for r in matched)
            y1 = max(int(r["top"]) + int(r["height"]) for r in matched)
            return (x0 + x1) // 2, (y0 + y1) // 2
    return None


def native_room_target(tsv, role, scale=1):
    # Prioritize native room rows over the CO-OP page title. Both rows
    # open the same dialog; the requested Android tab is checked separately.
    rows = ("HOST ROOM", "JOIN ROOM") if role == "host" else ("JOIN ROOM", "HOST ROOM")
    for phrase in (*rows, "CO-OP", "CO - OP"):
        target = phrase_target(tsv, phrase)
        if target:
            return ("row" if phrase in rows else "menu", tuple(v // scale for v in target))
    return None


def enlarged_room_text(image, contrast=False):
    # The fixture is reduced to 960x540. Re-read the same frame at 2x
    # using English only for the stock Flash CO-OP and ROOM labels.
    filters = "scale=iw*2:ih*2:flags=lanczos,format=gray"
    if contrast:
        # White Flash labels over the dark background: OCR dark on light.
        filters += ",negate,eq=contrast=1.8"
    png = subprocess.run(["ffmpeg", "-v", "error", "-i", str(image),
                          "-vf", filters,
                          "-frames:v", "1", "-threads", "1", "-f", "image2pipe",
                          "-vcodec", "png", "-"], capture_output=True, timeout=12, check=True)
    result = subprocess.run(["tesseract", "stdin", "stdout", "-l", "eng", "--psm", "6" if contrast else "11", "tsv"],
                            input=png.stdout, env=dict(os.environ, OMP_THREAD_LIMIT="1"),
                            capture_output=True, timeout=15, check=True)
    return result.stdout.decode(errors="replace")


def check_screencap(data):
    """Validate PNG transport framing before saving a paired capture."""
    png_size(data)
    view = memoryview(data)
    offset = 8
    pixels = False
    while offset + 12 <= len(data):
        length = int.from_bytes(view[offset:offset+4], "big")
        kind = data[offset+4:offset+8]
        end = offset + 8 + length
        if end + 4 > len(data) or (offset == 8 and length != 13):
            break
        if binascii.crc32(view[offset+4:end]) != int.from_bytes(view[end:end+4], "big"):
            break
        offset = end + 4
        if kind == b"IDAT" and length:
            pixels = True
        if kind == b"IEND":
            if pixels and not length and offset == len(data):
                return
            break
    raise ValueError("Incomplete or corrupt screencap")


class ScreencapFailure(RuntimeError):
    """Classify a rejected shell read without retaining pixels in the exception."""
    def __init__(self, result):
        super().__init__("ADB command failed; private evidence retained")
        data = result.stdout
        framing = "empty" if not data else "other"
        if data.startswith(b"\x89PNG\r\n\x1a\n"):
            try:
                check_screencap(data)
                framing = "complete-png"
            except ValueError:
                framing = "invalid-png"
        self.diagnostic = {
            "stdout": framing, "stderr_present": bool(result.stderr),
            "adb_exit": result.returncode if -127 <= result.returncode <= 255 else None}


class Device:
    def __init__(self, serial, package, private):
        self.serial, self.package, self.private = serial, package, private
        private.mkdir(parents=True, exist_ok=True)
        self.index = 0

    def adb(self, *args, check=True):
        result = subprocess.run(["adb", "-s", self.serial, *args],
                                capture_output=True, timeout=60)
        if check and result.returncode:
            (self.private / "adb-error.txt").write_bytes(result.stdout + result.stderr)
            if args == ("shell", "-T", "screencap", "-p"):
                raise ScreencapFailure(result)
            raise RuntimeError("ADB command failed; private evidence retained")
        return result.stdout

    def capture(self, stage, *, pixels_only=False):
        self.index += 1
        name = f"{self.index:02d}-{stage}"
        image = self.private / (name + ".png")
        try:
            # 347: guest PNG framing failed at the host gesture endpoint.
            # Use non-PTY shell v2 for separate stderr and remote exit status.
            # One read only; never replace an endpoint after validation fails.
            checked = stage in ("after-host-move", "after-guest-move", "scene-grace", "after-start")
            transport = ("shell", "-T") if checked else ("exec-out",)
            data = self.adb(*transport, "screencap", "-p")
            check_screencap(data)
        except (RuntimeError, ValueError, subprocess.TimeoutExpired):
            # 306: first menu screenshot failed after successful bootstrap.
            # Retry only this read, never an input or a timed motion sample.
            if stage != "open-room" or pixels_only or getattr(self, "room_capture_retry", False):
                raise
            self.room_capture_retry = True
            time.sleep(1)
            data = self.adb("shell", "-T", "screencap", "-p")
            check_screencap(data)
        image.write_bytes(data)
        if pixels_only:
            return image, None
        xml = fresh_ui_xml(self.adb, "bo-pair-" + name)
        (self.private / (name + ".xml")).write_bytes(xml)
        return image, xml

    def press(self, target):
        x, y = map(str, target)
        self.adb("shell", "input", "touchscreen", "swipe", x, y, x, y, "400")

    def xml_press(self, xml, labels):
        target = select_target(xml, set(labels), {self.package})
        if target:
            self.press(target)
            return True
        return False

    def open_overlay(self, role, evidence=None):
        if evidence is None:
            evidence = {}
        difficulty_back_sent = False
        previous_captures = evidence.get("captures", 0)
        contrast_slots = range(2, 12, 3)
        menu_seen = False
        contrast_reads = 0
        for attempt in range(14):
            evidence["captures"] = previous_captures + attempt + 1
            if previous_captures:
                evidence["recheck_captures"] = attempt + 1
            try:
                image, xml = self.capture("open-room")
            finally:
                if getattr(self, "room_capture_retry", False) is True:
                    evidence["room_capture_retry"] = True
            nodes = list(ET.fromstring(xml).iter("node"))
            if (not any(n.get("package") == self.package for n in nodes)
                    or any(n.get("resource-id") == "android:id/alertTitle" for n in nodes)):
                evidence["blocked_window"] = True
                time.sleep(1)
                continue
            labels = {n.get("text") for n in nodes if n.get("package") == self.package}
            if "حالة الاتصال" in labels:
                evidence["dialog_seen"] = True
                if ("بدء الاستضافة" if role == "host" else "تحديث الآن") in labels:
                    return
                if not self.xml_press(xml, {"استضافة" if role == "host" else "الأجهزة والغرف"}):
                    raise RuntimeError("Required room panel unavailable")
                time.sleep(1)
                continue
            result = subprocess.run(
                ["tesseract", str(image), "stdout", "-l", "eng+ara", "--psm", "11", "tsv"],
                env=dict(os.environ, OMP_THREAD_LIMIT="1"),
                capture_output=True, timeout=15, check=True)
            (image.with_suffix(".tsv")).write_bytes(result.stdout)
            text = result.stdout.decode(errors="replace")
            back = room_menu_back_key(text)
            if back is not None and not difficulty_back_sent:
                self.adb("shell", "input", *back)
                difficulty_back_sent = True
                evidence["difficulty_back"] = True
                time.sleep(3)
                continue
            match = native_room_target(text, role)
            if match is None or match[0] == "menu":
                try:
                    second = native_room_target(enlarged_room_text(image), role, 2)
                    if second and (not match or second[0] == "row"):
                        match = second
                        evidence["enlarged_match"] = True
                except (OSError, subprocess.SubprocessError):
                    evidence["enlarged_unavailable"] = True
            # Bounded alternate segmentation on the same private frame.
            # No guessed taps or relaxed confidence threshold.
            if not match and attempt in contrast_slots and contrast_reads < 4:
                contrast_reads += 1
                evidence["contrast_reads"] = evidence.get("contrast_reads", 0) + 1
                try:
                    match = native_room_target(enlarged_room_text(image, contrast=True), role, 2)
                    if match:
                        evidence["contrast_match"] = True
                except (OSError, subprocess.SubprocessError):
                    evidence["contrast_unavailable"] = True
            if not match:
                evidence["unmatched_frames"] = evidence.get("unmatched_frames", 0) + 1
            if match:
                kind, target = match
                evidence[kind + "_attempts"] = evidence.get(kind + "_attempts", 0) + 1
                self.press(target)
                # Guest 350: the title remained readable on the second
                # capture after the first menu press. Rephase once; never
                # reuse its target or extend the per-call OCR budget.
                if role == "guest" and kind == "menu" and not menu_seen:
                    menu_seen = True
                    contrast_slots = range(attempt + 2, 14, 3)
            time.sleep(3)
        raise RuntimeError("Native room overlay not reached")

    def wait_text(self, token):
        for _ in range(12):
            _, xml = self.capture("room-status")
            text = " ".join(n.get("text", "") for n in ET.fromstring(xml).iter("node")
                            if n.get("package") == self.package)
            if token in text:
                return xml
            time.sleep(2)
        raise RuntimeError("Expected room phase not observed")


def fixture_memory(device):
    # Coarse emulator totals only; never retain the proc listing. This sample
    # is not an estimate of free memory at a particular resource open.
    try:
        data = device.adb("shell", "cat", "/proc/meminfo")
    except (RuntimeError, OSError, subprocess.SubprocessError):
        return "unavailable"
    if len(data) > 16384:
        return "unavailable"
    fields = {}
    for line in data.splitlines():
        if line.startswith((b"MemTotal:", b"MemAvailable:")):
            match = re.fullmatch(rb"(MemTotal|MemAvailable):[ \t]+([0-9]{1,8}) kB", line)
            if not match or match[1] in fields:
                return "unavailable"
            fields[match[1]] = int(match[2])
    total, available = fields.get(b"MemTotal", 0), fields.get(b"MemAvailable", -1)
    if not total or not 0 <= available <= total:
        return "unavailable"
    return {"total_256mib": total // 262144, "available_256mib": available // 262144}


def capture_scene_snapshot(device, *, diagnostic=None):
    # Checked adb output is kept only in memory by this additional collector.
    # No device log clearing, persistence or raw data in the safe summary.
    def read(*args):
        return subprocess.check_output(["adb", "-s", device.serial, *args],
                                       stderr=subprocess.DEVNULL, timeout=10)
    return capture_snapshot(read, device.package, include_room_journal=True, diagnostic=diagnostic)


def final_scene_snapshot(device, before, summary, role):
    if not summary["host_start_pressed"] or before is None:
        return None
    evidence = summary.setdefault("final_snapshot", {}).setdefault(role, {})
    after = capture_scene_snapshot(device, diagnostic=evidence)
    if after is not None:
        evidence["same_process"] = after.identity == before.identity
    return after


def check_failed_transport(device, evidence):
    if evidence.get("status") in ("timeout", "nonzero", "read-error"):
        # A separate transport observation only after failure, never a
        # replacement process read or a second attempt at the screenshot.
        try:
            result = subprocess.run(["adb", "-s", device.serial, "get-state"],
                                    capture_output=True, timeout=5)
            evidence["transport_after"] = ("device" if result.returncode == 0
                                           and result.stdout.strip() == b"device" else "unconfirmed")
        except (OSError, subprocess.SubprocessError):
            evidence["transport_after"] = "unavailable"


def observe_start_only(devices, summary):
    # Control trial: no lab input from the single host Start until both
    # role-specific READY/COMMIT sequences have been independently checked.
    summary["after_start_cinematic_skip_attempts"] = {"host": 0, "guest": 0}
    summary["startup_mode"] = "host-start-only"
    started = time.monotonic()
    for sample in range(24):
        if sample >= 8 and time.monotonic() - started >= 720:
            break
        time.sleep(20 if sample >= 8 else 15)
        for device in devices:
            device.capture("after-start", pixels_only=True)
        summary["post_start_samples"] = sample + 1


def waiting_for_scene(progress):
    # Read-only grace period for one ready peer or two confirmed difficulty selections.
    sides = [progress.get(role, {}) for role in ("host", "guest")]
    if any(side.get("status") != "observed" or
           "local-scene-revoked" in side.get("diagnostics", ()) for side in sides):
        return False
    host, guest = (side.get("observedChecklist") for side in sides)
    if host == guest == ["prepare"]:
        return all({"difficulty-normal", "menu-confirm"}.issubset(side.get("diagnostics", ()))
                   for side in sides)
    return ((host == ["prepare", "local-scene-qualified", "local-ready"] and guest == ["prepare"])
            or (guest == ["prepare", "local-scene-qualified", "ready-queued", "ready-sent"]
                and host in (["prepare"], ["prepare", "peer-ready"])))


def guest_film_pending(progress):
    # Called only after waiting_for_scene has verified both journals.
    return (progress["host"]["observedChecklist"] ==
            ["prepare", "local-scene-qualified", "local-ready"] and
            progress["guest"]["observedChecklist"] == ["prepare"] and
            {"menu-confirm", "difficulty-normal"}.issubset(
                progress["guest"].get("diagnostics", ())))


def observe_late_scene(devices, before, progress, summary):
    if not waiting_for_scene(progress):
        return progress
    report = summary["scene_grace"] = {"samples": 0}
    previous = {}
    # Both original difficulty confirmations can precede streaming by
    # several minutes on translated devices. Never send a movie press.
    both_loading = all(progress[role]["observedChecklist"] == ["prepare"]
                       for role in ("host", "guest"))
    limit = 16 if both_loading else 8
    deadline = time.monotonic() + (360 if both_loading else 240)
    prior_counts = None
    last_pair = None
    for _ in range(limit):
        if time.monotonic() + 15 > deadline:
            break
        time.sleep(15)
        pair = {}
        for role, device in zip(("host", "guest"), devices):
            try:
                image, _ = device.capture("scene-grace", pixels_only=True)
            except (ValueError, RuntimeError, OSError, subprocess.SubprocessError) as exc:
                report["capture_failure"] = {"role": role, "sample": report["samples"] + 1,
                                             "type": type(exc).__name__}
                if isinstance(exc, ScreencapFailure):
                    report["capture_failure"].update(exc.diagnostic)
                # 354: the final host snapshot was unavailable. Preserve only
                # prior diagnostic counts, never substitute them for current gates.
                if last_pair is not None:
                    prior = report["last_complete_film"] = {}
                    for side, start, end in zip(("host", "guest"), before, last_pair):
                        film = summarize_film_interval(start, end, include_last=True)
                        prior[side] = {key: film[key] for key in (
                            "status", "launches", "post_launch_samples", "playing_bink_intervals",
                            "playing_bink_scope_intervals", "playing_callback_intervals",
                            "bink_binding_mask", "playing_source_intervals",
                            "playing_vblank_intervals", "playing_draw_intervals") if key in film}
                raise
            data = image.read_bytes()
            # Commit both counters together. A failed guest read must not
            # count the host's unpaired frame against the previous pair.
            view = pair[role] = report.get(role, {"changed_frames": 0, "pause_glyph": 0,
                                                   "decode_errors": 0}).copy()
            if role in previous and data != previous[role]:
                view["changed_frames"] += 1
            previous[role] = data
            try:
                view["pause_glyph"] += int(cinematic_overlay(image))
            except (OSError, subprocess.SubprocessError):
                view["decode_errors"] += 1
        report.update(pair)
        report["samples"] += 1
        host, guest = map(capture_scene_snapshot, devices)
        last_pair = host, guest
        progress = summarize_story_pair(before[0], host, before[1], guest)
        if not waiting_for_scene(progress):
            break
        if both_loading and report["samples"] >= limit - 1:
            # 308: both remained at PREPARE with film callbacks at the
            # observation cutoff. Check for new samples, never skip the film.
            # Preview360: the host reached local READY before the guest
            # finished loading. Only observe a stable pair of late samples;
            # never carry film counts across a change of waiting roles.
            guest_only = guest_film_pending(progress)
            waiters = ("guest",) if guest_only else ("host", "guest")
            if prior_counts and tuple(prior_counts) != waiters:
                return progress
            counts = {}
            for i, role in enumerate(("host", "guest")):
                if role not in waiters:
                    continue
                view = report[role]
                if (progress[role]["observedChecklist"] != ["prepare"]
                        or view["decode_errors"] or view["pause_glyph"] != report["samples"]):
                    break
                film = summarize_film_interval(before[i], (host, guest)[i], include_last=True)
                # 313: original_skip_video can be silent even when the
                # independent post-launch callback stream is advancing.
                if (film.get("status") not in ("observed", "no_film_marker")
                        or film.get("last_sample_paced") is not True
                        or film.get("sample_tail", [])[-2:] != ["playing-state"] * 2
                        or not film.get("pacing_tail")
                        or film["pacing_tail"][-1]["focus"] != "no-pause-seen"):
                    break
                counts[role] = film["post_launch_samples"]
                view.setdefault("film_counts", []).append(counts[role])
                # A pause or missing pacing row between checks must not be
                # hidden by later playing samples or a second launch.
                required = counts[role] - prior_counts[role] if prior_counts else 1
                if (film.get("launches") != 1 or required < 1 or
                        film.get("continuous_playing", 0) < required):
                    # Both snapshots already exist. Retain the other side's
                    # count even if the host stopped first (Preview337).
                    report.setdefault("film_discontinuity", role)
                    report.setdefault("film_discontinuities", []).append(role)
            if "film_discontinuity" in report:
                return progress
            if len(counts) != len(waiters):
                continue
            if prior_counts and all(counts[r] > prior_counts[r] for r in waiters):
                # Journal only; keep the original READY/COMMIT and pad gates.
                report["extra_journal_samples"] = 0
                if guest_only:
                    report["extra_waiting_role"] = "guest"
                cutoff = time.monotonic() + 300
                for _ in range(12):
                    if time.monotonic() + 20 > cutoff:
                        break
                    time.sleep(20)
                    host, guest = map(capture_scene_snapshot, devices)
                    report["extra_journal_samples"] += 1
                    progress = summarize_story_pair(before[0], host, before[1], guest)
                    if not waiting_for_scene(progress):
                        break
                    if guest_only and not guest_film_pending(progress):
                        break
                return progress
            prior_counts = counts
    return progress


def wait_for_control(devices, before, progress, gate):
    # Preview293+ reports separate control shapes. These are historical
    # observations within PREPARE, never proof of movement or present control.
    report = gate["control_wait"] = {"samples": 0, "result": "journal-blocked"}
    deadline = time.monotonic() + 480
    for sample in range(25):
        if not motion_allowed(progress):
            return False
        host_pad = progress["host"].get("padAfterPrepare") is True
        guest_pad = progress["guest"].get("padAfterPrepare") is True
        if host_pad and guest_pad:
            report["result"] = "both-pads-observed"
            # Keep this historical checkpoint separate from final evidence.
            # Never substitute it for a lost journal anchor or a fresh gate.
            gate["order_at_control"] = {
                role: progress[role].get("observedChecklist") == [name for name, _ in STORY_STEPS[role]]
                for role in ("host", "guest")}
            return True
        if sample == 24 or time.monotonic() + 18 > deadline:
            report["result"] = ("no-guest-pad-observed" if host_pad else
                                "no-host-pad-observed" if guest_pad else "neither-pad-observed")
            return False
        time.sleep(18)
        host, guest = map(capture_scene_snapshot, devices)
        report["samples"] += 1
        progress = summarize_story_pair(before[0], host, before[1], guest)
    return False


def motion_allowed(progress):
    for role in ("host", "guest"):
        side = progress.get(role, {})
        if (side.get("status") != "observed" or side.get("firstUnobserved", True) is not None
                or side.get("pairedCommitOrder") is not True
                or side.get("furthestChecklistEvidence") != "commit"
                or "local-scene-revoked" in side.get("diagnostics", ())):
            return False
    return True


def focused_game_layer(package, windows, layers, evidence=None):
    # SDL surfaces are not necessarily exposed as accessibility nodes.
    # Match exact component boundaries on the default emulator display.
    component = re.escape(package) + r"/com\.racas\.black\.BlackActivity"
    focus = re.findall(r"mCurrentFocus=Window\{[^}\n]*\s(" + component + r")\}", windows)
    count = windows.count("mCurrentFocus=")
    exact = count == 1 and len(focus) == 1
    surface = re.search(r"(?m)^\s*SurfaceView(?:\[|\s+)" + component + r"(?=[]\s(#])", layers)
    if evidence is not None:
        evidence["focus"] = ("exact" if exact else "missing" if not count else
                             "ambiguous" if count > 1 else "different-or-null")
        evidence["layer"] = ("exact" if surface else "unmatched" if "SurfaceView" in layers
                             else "missing")
    return exact and surface is not None


def visible_sdl_surface(package, pid, activity, width, height):
    # Android 15 ActivityTaskManagerService.dumpActivity / ViewRootImpl.dump.
    # Limit the view search to the unique game activity in the live process.
    if not re.fullmatch(r"[1-9][0-9]{0,9}", pid):
        return "process-unavailable"
    parts = re.split(r"(?m)^[ \t]*ACTIVITY ", activity)
    component = re.escape(package) + r"/com\.racas\.black\.BlackActivity"
    blocks = [block for block in parts[1:] if re.match(
        component + r" [0-9a-f]+ pid=" + pid + r" userId=0\b", block)]
    if len(blocks) != 1:
        return "activity-unconfirmed"
    hierarchy = blocks[0].split("View Hierarchy:")
    if len(hierarchy) != 2:
        return "hierarchy-unconfirmed"
    views = re.findall(r"(?m)^[ \t]*org\.libsdl\.app\.SDLSurface\{([^\n}]+)\}", hierarchy[1])
    if len(views) != 1:
        return "sdl-unconfirmed"
    match = re.fullmatch(r"[0-9a-f]+ V[A-Z.]+ [A-Z.]+ 0,0-([0-9]+),([0-9]+)(?: .*)?", views[0])
    if not match or match.groups() != (str(width), str(height)):
        return "visibility-or-bounds"
    return "visible-fullscreen"


def game_stick(device, image, xml, direction, evidence):
    width, height = png_size(image.read_bytes())
    command = stick_command(xml, device.package, width, height, direction)
    if command:
        evidence["screen"] = "surface-node"
        return command
    # Android 15 reports mCurrentFocus in DisplayContent. Only fall back
    # when the field is absent; never override a null or competing focus.
    windows = device.adb("shell", "dumpsys", "window", "displays", check=False).decode(errors="replace")
    evidence["focus_source"] = "displays"
    if "mCurrentFocus=" not in windows:
        windows = device.adb("shell", "dumpsys", "window", "windows", check=False).decode(errors="replace")
        evidence["focus_source"] = "windows"
    layers = device.adb("shell", "dumpsys", "SurfaceFlinger", "--list", check=False).decode(errors="replace")
    focused = focused_game_layer(device.package, windows, layers, evidence)
    if not focused and evidence["focus"] == "exact" and evidence["layer"] == "unmatched":
        pid = device.adb("shell", "pidof", device.package, check=False).decode(errors="replace").strip()
        activity = device.adb("shell", "dumpsys", "activity", "top", check=False).decode(errors="replace")
        evidence["hierarchy"] = visible_sdl_surface(device.package, pid, activity, width, height)
        focused = evidence["hierarchy"] == "visible-fullscreen"
    command = stick_command(xml, device.package, width, height, direction, focused)
    evidence["screen"] = ("focused-sdl" if command and "hierarchy" in evidence else
                          "focused-layer" if command else
                          "ui-or-size-blocked" if focused else "unconfirmed-surface")
    return command


def stick_command(xml, package, width, height, direction, focused=False):
    # Clean emulator fixture, stock native/touch.cpp left stick zone.
    nodes = list(ET.fromstring(xml).iter("node"))
    if (direction not in (-1, 1) or width <= height or height < 320
            or not any(n.get("package") == package and
                       (n.get("class") == "android.view.SurfaceView" or
                        (focused and n.get("class") in ("android.widget.FrameLayout", "android.view.View",
                                                       "org.libsdl.app.SDLSurface")))
                       for n in nodes)
            or any(n.get("resource-id") == "android:id/alertTitle"
                   or n.get("class") in ("android.widget.Button", "android.widget.EditText")
                   for n in nodes)):
        return None
    # Start away from the menu D-pad in the stock left stick zone.
    x, y = round(width * .25), round(height * .70)
    return ("shell", "input", "touchscreen", "swipe", str(x), str(y),
            str(x), str(y - direction * round(height * .18)), "4000")


def action_interval(before, start, end, *, clip_window=None):
    if not motion_allowed(summarize_story_pair(before[0], end[0], before[1], end[1])):
        return None
    delta = summarize_story_pair(start[0], end[0], start[1], end[1])
    for role in ("host", "guest"):
        side = delta[role]
        if (side["status"] not in ("observed", "no_story_marker_observed")
                or side["observedChecklist"] or "local-scene-revoked" in side["diagnostics"]):
            return None
    if clip_window is not None:
        # Only events appended in this validated interval. Journal order
        # preserves repeated samples but cannot establish capture timing.
        clip_window.update({role: delta[role]["clip_history"] for role in ("host", "guest")})
    return {role: delta[role]["diagnostics"] for role in ("host", "guest")}


def world_hints(interval):
    # Only fixed diagnostic labels, on the endpoint that owns the clock.
    return {role: [code for code in interval.get(role, ()) if code in allowed]
            for role, allowed in (
                ("host", ("host-world-source-gap-over-350ms", "host-queued-world-expired")),
                ("guest", ("guest-world-receive-gap-over-350ms", "guest-world-unavailable",
                           "guest-world-expired-at-selection", "guest-world-repeat-expiry",
                           "guest-world-lost-during-pack",
                           "guest-world-advanced-during-pack")))}


def record_clip_checkpoint(report, step, progress):
    # Include observations written between gestures, including during slow
    # UI captures. These histories never authorize a gesture or prove pixels.
    report.setdefault("clip_before", {})[step] = {
        role: progress[role].get("clip_history") for role in ("host", "guest")}
    report["last_world_hints"] = world_hints({
        role: progress[role].get("diagnostics", ()) for role in ("host", "guest")})


def left_correction_needed(previous, progress, behind=False):
    # Only continue the established left turn. Never reverse on an old
    # side-plane event or continue after reaching the guest's view.
    for role, label in (("host", "inside"), ("guest", "behind" if behind else "off-left")):
        prior = previous.get(role)
        current = progress[role].get("clip_history")
        if not prior or not current or "count" not in prior or "count" not in current:
            return False
        if current["count"] - prior["count"] < 2 or current["tail"][-2:] != [label, label]:
            return False
        codes = progress[role]["diagnostics"]
        if behind:
            if ("recent-guest-heading-30" not in codes or "recent-guest-heading-90" in codes
                    or "recent-guest-heading-150" in codes):
                return False
        elif "recent-guest-heading-90" not in codes:
            return False
    return True


def eye_gaps(start, end):
    return {role: eye_gap_interval(start[i], end[i])
            for i, role in enumerate(("host", "guest"))}


def record_gpu_interval(report, step, start, end):
    # Results are asynchronous. These are log windows, not frame IDs.
    report.setdefault("depth_windows", {})[step] = {
        role: preview_target_interval(start[i], end[i])
        for i, role in enumerate(("host", "guest"))}
    report.setdefault("present_windows", {})[step] = {
        role: pair_present_interval(start[i], end[i])
        for i, role in enumerate(("host", "guest"))}
    report.setdefault("gpu_windows", {})[step] = {
        role: body_gpu_interval(start[i], end[i])
        for i, role in enumerate(("host", "guest"))}


def position_guest(devices, before, report, *, checkpoint=None):
    # Stock touch.cpp may discard look deltas on slow translated frames.
    # The guest fixture maps a held horizontal swipe to the stock right stick.
    # Never infer yaw from swipes or pad delivery.
    report["sent"] = []
    stop_forward = False
    last_end = None
    # 348 had only one host projection since forward3. Allow one passive
    # surface/journal recheck before spending the last travel gesture.
    recheck = False
    for step in ("forward", "forward2", "forward3", "forward4", "recheck-forward4",
                 "turn1", "turn2", "turn3", "turn4", "turn5"):
        capture_label = step
        if step == "recheck-forward4":
            if not recheck:
                continue
            step = "forward4"
        correction = step in ("turn4", "turn5")
        delayed = False
        mixed_exit = False
        if correction:
            previous = report["sent"][-1]
            guest = report[previous].get("guest", [])
            if "recent-clip-sample-off-left" not in guest:
                # 50593724323: the last turn was still behind at swipe-up.
                # Permit one read-only observation across the existing UI
                # captures, with no intervening input. Never guess a side.
                clips = [c for c in guest if c.startswith("recent-clip-sample-")]
                # 316 crossed the rear plane during turn3. These flags
                # carry no direction; only a later interval can supply it.
                mixed_exit = (step == "turn4" and set(clips) == {
                    "recent-clip-sample-outside", "recent-clip-sample-behind"})
                if last_end is None or (not mixed_exit and clips != ["recent-clip-sample-behind"]):
                    break
                delayed = True
        advancing = step.startswith("forward")
        if advancing and stop_forward:
            continue
        images = []
        for viewer, device in enumerate(devices):
            image, xml = device.capture("position-" + capture_label)
            images.append(image)
            gate = report.setdefault("guest" if viewer else "host", {})
            command = game_stick(device, image, xml, 1, gate)
            if not command:
                report["blocked"] = "surface"
                return False
        # Reuse the existing private captures. Only fixed palette categories
        # enter the report. Never forward these poses to movement/fire tests.
        evidence = report.setdefault("pixels_before", {}).setdefault(capture_label, {})
        visible = [measure_capture(images[i], i, evidence.setdefault(role, {})) is not None
                   for i, role in enumerate(("host", "guest"))]
        width, height = png_size(image.read_bytes())
        if advancing:
            # Reach full stick travel earlier on slow emulator frames.
            command = (*command[:7], str(round(height * .34)), "9000")
        else:
            y = str(round(.24 * height))
            x = round(.86 * width)
            command = ("shell", "input", "touchscreen", "swipe",
                       str(x), y, str(x - round(2 * width / 3)), y, "6000")
        start = [capture_scene_snapshot(d) for d in devices]
        progress = summarize_story_pair(before[0], start[0], before[1], start[1])
        if not motion_allowed(progress):
            report["blocked"] = "journal-recheck"
            return False
        # A still-valid startup prefix can survive rollback of later rows.
        # Chain all positioning snapshots, including travel vetoes.
        if last_end is not None:
            fresh = {}
            settled = action_interval(before, last_end, start, clip_window=fresh)
            if settled is None:
                report["blocked"] = "settle-journal-changed" if delayed else "between-position-journal-changed"
                return False
        last_end = start
        if checkpoint is not None:
            checkpoint[:] = start
        behind = False
        if delayed:
            record_clip_checkpoint(report, "settled-" + previous, progress)
            if mixed_exit:
                report["turn3_exit_window"] = fresh
                if any(fresh.get(role, {}).get("count", 0) < 2 or
                       fresh[role]["tail"][-2:] != [label, label]
                       for role, label in (("host", "inside"), ("guest", "off-left"))):
                    report["correction_stopped_before"] = step
                    break
            # 305 remained behind through settling with only 30 degrees
            # witnessed. Keep the existing two-turn budget and direction.
            clips = [[c for c in settled[r] if c.startswith("recent-clip-sample-")]
                     for r in ("host", "guest")]
            behind = clips == [["recent-clip-sample-inside"], ["recent-clip-sample-behind"]]
            if not behind and clips != [["recent-clip-sample-inside"], ["recent-clip-sample-off-left"]]:
                report["correction_stopped_before"] = step
                break
        if correction and not left_correction_needed(report["clip_before"][previous], progress, behind):
            report["correction_stopped_before"] = step
            report["correction_heading_90"] = {
                role: "recent-guest-heading-90" in progress[role]["diagnostics"]
                for role in ("host", "guest")}
            report["correction_settle_clips"] = fresh
            break
        # Do not rotate past an exact host silhouette on the guest screen.
        # The measurement phase independently rechecks surfaces and journals.
        if all(visible) or (not advancing and visible[1]):
            report["positioning_stopped_before"] = step
            return True
        if not advancing and any(code in ("recent-pair-2m-guest-toward",
                                           "recent-pair-2m-both-toward", "recent-guest-heading-150")
                                 for role in ("host", "guest") for code in progress[role]["diagnostics"]):
            report["heading_stopped_before"] = step
            return True
        # A prior distance or in-frame hint only vetoes further travel.
        # It cannot attest current visibility, motion, or authorize fire.
        if advancing and any(code == "recent-pair-4m" or
                             code in ("recent-body-clip-inside", "recent-clip-sample-inside")
                             for role in ("host", "guest") for code in progress[role]["diagnostics"]):
            report["travel_stopped_before"] = step
            stop_forward = True
            continue
        if step == "forward4":
            prior = report["clip_before"]["forward3"]["host"]
            current = progress["host"].get("clip_history")
            if recheck or (isinstance(prior, dict) and prior.get("tail", [])[-2:] == ["vertical"]*2):
                if (not isinstance(current, dict) or type(current.get("count")) is not int
                        or type(prior.get("count")) is not int
                        or current["count"] < prior["count"] + (2 if recheck else 0)):
                    report["travel_stopped_before"] = step
                    continue
                if current["count"] - prior["count"] < 2:
                    recheck = True
                    report["forward4_recheck"] = True
                    continue
        record_clip_checkpoint(report, step, progress)
        if behind:
            report.setdefault("continued_behind", []).append(step)
            # 327 exited the rear plane on turn4 but only the host saw 90°.
            # Spend more time on this already authorized rear correction;
            # never extend a side correction or bypass the next heading check.
            if step == "turn4":
                command = (*command[:-1], "8000")
                report["rear_turn4_ms"] = 8000
        devices[1].adb(*command)
        report["sent"].append(step)
        end = [capture_scene_snapshot(d) for d in devices]
        last_end = end
        interval = action_interval(before, start, end)
        if interval is None:
            report["blocked"] = "journal-changed"
            return False
        if checkpoint is not None:
            checkpoint[:] = end
        record_gpu_interval(report, step, start, end)
        if not advancing:
            report.setdefault("guest_look", {})[step] = touch_look_interval(start[1], end[1])
            # Take no further input here. A missing diagnostic cannot
            # authorize or invalidate a movement or firing measurement.
            hint = "unknown"
            try:
                after_image, _ = devices[1].capture("turn-result-" + step, pixels_only=True)
                hint = turn_view_hint(images[1], after_image)
            except (OSError, RuntimeError, ValueError, subprocess.SubprocessError):
                pass
            report.setdefault("guest_turn_view", {})[step] = hint
        report[step] = {role: [c for c in codes if c.startswith("recent-")]
                        for role, codes in interval.items()}
    if report["sent"][-1:] == ["turn5"] and checkpoint is not None:
        return space_after_turn(devices, before, report, checkpoint)
    return True


def space_after_turn(devices, before, report, checkpoint):
    # 332: after the last side correction the guest projection still crossed
    # the vertical plane. Keep positioning separate from both measured moves.
    pair = capture_motion_pair(devices, "position-spacing")
    commands = []
    visible = []
    for i, (image, xml) in enumerate(pair):
        commands.append(game_stick(devices[i], image, xml, -1, {}))
        visible.append(measure_capture(image, i, {}) is not None)
    if not all(commands):
        report["blocked"] = "spacing-surface"
        return False
    start = [capture_scene_snapshot(d) for d in devices]
    clips = {}
    delta = action_interval(before, checkpoint, start, clip_window=clips)
    if delta is None:
        report["blocked"] = "spacing-journal"
        return False
    checkpoint[:] = start
    report["spacing_clips"] = clips
    if any(visible):
        return True
    progress = summarize_story_pair(before[0], start[0], before[1], start[1])
    for role, allowed in (("host", {"inside"}), ("guest", {"vertical", "both-axes"})):
        window = clips[role]
        # A clean suffix can follow an unknown sample or push the full
        # episode over its budget. Neither can authorize extra positioning.
        history = progress[role].get("clip_history", {})
        if (not 2 <= window.get("count", 0) == len(window.get("tail", []))
                or history.get("count", 0) < window["count"]
                or history.get("tail", [])[-window["count"]:] != window["tail"]
                or not set(window["tail"]) <= allowed
                or "recent-guest-heading-90" not in progress[role]["diagnostics"]):
            return True
    # One stock retreat only. Neither the clip samples nor this swipe count
    # as visibility or independent movement; take new paired baselines next.
    devices[1].adb(*commands[1])
    report["sent"].append("spacing")
    end = [capture_scene_snapshot(d) for d in devices]
    after = {}
    if action_interval(before, start, end, clip_window=after) is None:
        report["blocked"] = "spacing-end-journal"
        return False
    report["spacing_result_clips"] = after
    checkpoint[:] = end
    return True


def capture_motion_pair(devices, stage):
    # Each emulator has its own adb serial and private directory. Start both
    # reads before either UI dump or pixel analysis can delay the other view.
    # Join both workers on failure; never retry or mix gesture endpoints.
    host, guest = devices
    if host is guest:
        raise ValueError("Motion requires two devices")
    with ThreadPoolExecutor(max_workers=2) as pool:
        reads = [pool.submit(device.capture, stage) for device in (host, guest)]
        return tuple(read.result() for read in reads)


def motion_baseline(devices, before, role, trace, last_end):
    # 322: reciprocal silhouettes appeared only after guest motion. Allow
    # two more complete pairs BEFORE input. Never mix captures across pairs
    # or select a replacement after seeing the gesture's outcome.
    for attempt in range(3):
        commands, baseline, labels, rejections = [], [], [], []
        pair = capture_motion_pair(devices, "before-" + role + "-move")
        for viewer, device in enumerate(devices):
            image, xml = pair[viewer]
            view = "host" if viewer == 0 else "guest"
            gate = {"before": {}}
            trace[role + "-move-" + view] = gate
            baseline.append(measure_capture(image, viewer, gate["before"]))
            labels.append(gate["before"].get("idle_palette"))
            # Keep only bounded shape reasons when the next pair replaces
            # the view gate. Never use these hints to select a pair.
            reason = gate["before"].get("shape_rejection")
            if reason == "alignment":
                lower = gate["before"].get("lower_alignment")
                if lower in ("boots", "legs", "legs-boots"):
                    reason += "-" + lower
            elif reason not in ("aspect", "isolated-edge", "head", "vest", "split-legs"):
                reason = None
            rejections.append(reason if labels[-1] == "shape-mismatch" else None)
            commands.append(game_stick(device, image, xml, -1, gate))
        if not all(commands):
            return
        current = tuple(map(capture_scene_snapshot, devices))
        progress = summarize_story_pair(before[0], current[0], before[1], current[1])
        if not motion_allowed(progress):
            trace["blocked"] = "journal-recheck"
            return
        if last_end is not None:
            delta = action_interval(before, last_end, current)
            if delta is None:
                trace["blocked"] = "between-moves-journal-changed"
                return
            # First journal appearance only. A delayed entry cannot identify
            # the frame that expired, and silence does not imply freshness.
            trace.setdefault("baseline_world_hints", {}).setdefault(role, []).append(world_hints(delta))
            trace.setdefault("baseline_eye_gaps", {}).setdefault(role, []).append(eye_gaps(last_end, current))
        trace.setdefault("baseline_pairs", {}).setdefault(role, []).append(labels)
        trace.setdefault("baseline_rejections", {}).setdefault(role, []).append(rejections)
        if (all(baseline) or attempt == 2 or last_end is None
                or None in labels or "decode-failed" in labels):
            record_clip_checkpoint(trace, role + "-move", progress)
            return commands, baseline, current
        last_end = current


def record_baseline_present(trace, role, last_end, start):
    # Count the validated pre-input interval only, excluding the crossing bucket once.
    if last_end is not None:
        trace.setdefault("baseline_present", {})[role] = {
            view: pair_present_interval(last_end[i], start[i])
            for i, view in enumerate(("host", "guest"))}


def attempt_motion(devices, before, attempts, pixels, trace=None, *, checkpoint=None):
    if trace is None:
        trace = {}
    last_end = checkpoint
    # Revalidate BOTH process identities and both journals before each gesture.
    # One active role at a time; captures remain private. Input is not motion proof.
    for index, role in enumerate(("host", "guest")):
        pair = motion_baseline(devices, before, role, trace, last_end)
        if pair is None:
            return
        commands, baseline, (host, guest) = pair
        devices[index].adb(*commands[index])
        attempts.append(role)
        try:
            captures = capture_motion_pair(devices, "after-" + role + "-move")
            end = [capture_scene_snapshot(d) for d in devices]
        except (OSError, RuntimeError, ValueError, subprocess.SubprocessError):
            trace["blocked"] = role + "-move-endpoint-unavailable"
            record_baseline_present(trace, role, last_end, (host, guest))
            raise
        clips = {}
        interval = action_interval(before, (host, guest), end, clip_window=clips)
        if interval is None:
            trace["blocked"] = role + "-move-journal-changed"
            return
        trace.setdefault("clip_windows", {})[role + "-move"] = clips
        trace.setdefault("movement_world_hints", {})[role] = world_hints(interval)
        trace.setdefault("movement_eye_gaps", {})[role] = eye_gaps((host, guest), end)
        record_gpu_interval(trace, role + "-move", (host, guest), end)
        record_baseline_present(trace, role, last_end, (host, guest))
        # Once-per-episode events can be absent or delayed by the journal writer.
        # Never treat them as causal input confirmations.
        trace[role + "-move-pose-hints"] = {
            view: [code for code in codes if code.startswith("recent-")]
            for view, codes in interval.items()}
        after = []
        for i, view in enumerate(("host", "guest")):
            gate = trace[role + "-move-" + view]
            after.append(measure_capture(captures[i][0], i, gate.setdefault("after", {})))
        pixels[role] = summarize_motion(index, baseline, after)
        last_end = end
    return last_end


def observe_unconfirmed_bodies(devices, before, last_end, report):
    # 314: inside clip samples but intermittent exact colors. These later
    # frames are diagnostic only, never substitutes for gesture endpoints.
    settle_start = last_end
    for sample in range(3):
        frames = {}
        try:
            for viewer in ((0, 1) if sample % 2 == 0 else (1, 0)):
                frames[viewer], _ = devices[viewer].capture("body-settle", pixels_only=True)
            end = [capture_scene_snapshot(device) for device in devices]
            clips = {}
            interval = action_interval(before, last_end, end, clip_window=clips)
            if interval is None:
                report["stopped"] = "journal-changed"
                return
            # Use only this capture interval. Journal events cannot identify
            # the exact presented frame or fill in a missing motion endpoint.
            result = {"clips": clips, "world_hints": world_hints(interval)}
            result["eye_gaps"] = eye_gaps(last_end, end)
            record_gpu_interval(result, "settle", last_end, end)
            for viewer, role in enumerate(("host", "guest")):
                result[role] = {}
                measure_capture(frames[viewer], viewer, result[role])
            report.setdefault("samples", []).append(result)
            last_end = end
            # Short captures may each have only a crossing bucket. Reparse
            # the continuous trace, excluding the first bucket just once.
            if sample:
                report["settle_present"] = {
                    role: pair_present_interval(settle_start[i], end[i])
                    for i, role in enumerate(("host", "guest"))}
        except (OSError, RuntimeError, ValueError, subprocess.SubprocessError):
            report["stopped"] = "capture-unavailable"
            return


def host_action_allowed(pixels):
    # A moving or unmeasurable background cannot isolate passive-screen motion.
    for role in ("host", "guest"):
        side = pixels.get(role, {})
        if side.get("passive_background") != "stable-samples" or not all(
                side.get(key) is True for key in ("both_views_before", "both_views_after",
                                                 "passive_view_comparable", "passive_view_shift")):
            return False
    return True


def attempt_host_action(devices, before, report, motion_end):
    # Fresh fixture: native/touch.cpp kTwoFinger fire, When::Play only.
    host, guest = devices
    for viewer, device in ((1, guest), (0, host)):
        image, xml = device.capture("before-host-action")
        width, height = png_size(image.read_bytes())
        evidence = report.setdefault("host" if viewer == 0 else "guest", {})
        pose = measure_capture(image, viewer, evidence)
        if not pose or len(pose) != 7 or pose[:2] != (width, height):
            report["blocked"] = "current-silhouette-unconfirmed"
            return
        if viewer == 1:
            guest_before = pose
        if not game_stick(device, image, xml, 1, evidence):
            return
    start = [capture_scene_snapshot(d) for d in devices]
    if motion_end is None or action_interval(before, motion_end, start) is None:
        report["blocked"] = "before-action-journal-changed"
        return
    x, y = str(round(.924*width)), str(round(.66*height))
    host.adb("shell", "input", "touchscreen", "swipe", x, y, x, y, "2400")
    report["host_gesture_sent"] = True
    guest_image, _ = guest.capture("after-host-action")
    host.capture("after-host-action")
    end = [capture_scene_snapshot(d) for d in devices]
    interval = action_interval(before, start, end)
    # Correlation only: no verified host shot, event identity or causality.
    if interval is not None:
        report["interval_hints"] = interval
        # Reuse the passive capture only after both journals validate.
        # A changed tile cannot identify a shared object or a host hit.
        guest_after = measure_capture(guest_image, 1)
        report["guest_background"] = (background_hint(guest_before, guest_after)
                                      if guest_after and len(guest_after) == 7 else "unknown")


def bootstrap_result(report, result, summary, role):
    # Preserve failed process status while exposing only fixed categories.
    hints = summary.setdefault("bootstrap", {})
    hints[role] = {"status": "report_unavailable"}
    try:
        data = json.loads(report.read_text())
    except (ValueError, OSError):
        result.check_returncode()
        raise
    if not isinstance(data, dict):
        raise ValueError("Invalid bootstrap report")
    fields = ("apk_installed", "document_provider_copy_verified", "launch_requested",
              "iso_filename_selected", "provider_empty_root_recovery_exhausted",
              "native_image_opened", "fixture_game_log_confirmed", "original_menu_ocr_observed_not_gameplay",
              "app_process_present", "picker_still_visible", "baseline_ready",
              "fixture_launcher_wait_attempted", "fixture_import_wait_attempted", "chooser_tap_attempted",
              "chooser_action_attempted", "chooser_action_accepted", "chooser_action_deferred",
              "picker_observed", "picker_observed_after_action", "launch_immersive_tap")
    error = data.get("error")
    hints[role] = {key: data.get(key) is True for key in fields}
    if data.get("launcher_settle") in ("observed_twice", "other", "unconfirmed", "blocked"):
        hints[role]["launcher_settle"] = data["launcher_settle"]
    if hints[role]["fixture_launcher_wait_attempted"]:
        hints[role]["fixture_launcher_wait_sent"] = data.get("fixture_launcher_wait_sent") is True
    if hints[role]["chooser_tap_attempted"]:
        if data.get("fixture_picker_launcher_wait_attempted") is True:
            hints[role]["fixture_picker_launcher_wait_attempted"] = True
            hints[role]["fixture_picker_launcher_wait_sent"] = data.get("fixture_picker_launcher_wait_sent") is True
        if hints[role]["fixture_import_wait_attempted"]:
            hints[role]["fixture_import_wait_sent"] = data.get("fixture_import_wait_sent") is True
        for key in ("first_after_chooser", "last_before_picker"):
            if data.get(key) in ("empty", "picker", "app", "system", "other"):
                hints[role][key] = data[key]
    step = data.get("provider_step")
    if step in ("picker-reset", "first-launch", "settings", "settings-relaunch", "picker-ui"):
        hints[role]["provider_step"] = step
    attempts = data.get("launch_attempts")
    # The settings relaunch can hide how the first launch was confirmed.
    # Export only a fixed result, never the command output or UI hierarchy.
    if isinstance(attempts, list) and attempts and isinstance(attempts[0], dict):
        first = attempts[0]
        if first.get("tutorial_tapped") is True:
            confirmed = first.get("foreground_confirmed") is True and first.get("accepted") is True
            hints[role]["first_launch_after_tutorial"] = "confirmed" if confirmed else "unconfirmed"
    if isinstance(attempts, list) and attempts and isinstance(attempts[-1], dict):
        last = attempts[-1]
        checks = last.get("foreground_checks")
        keys = ("process", "focus", "resumed", "screen", "blocked")
        if (isinstance(checks, list) and 1 <= len(checks) <= 3 and
                all(isinstance(row, dict) and all(type(row.get(k)) is bool for k in keys)
                    for row in checks)):
            hints[role]["foreground_checks"] = [{k: row[k] for k in keys} for row in checks]
            allowed = ("app", "empty", "unavailable", "mixed", "foreign", "blocked")
            if all(row.get("screen_state") in allowed for row in checks):
                hints[role]["screen_states"] = [row["screen_state"] for row in checks]
        hints[role]["launch_result"] = ("foreground-confirmed" if last.get("foreground_confirmed") is True
                                        else "accepted" if last.get("accepted") is True
                                        else "no-return" if last.get("returncode") is None else "unconfirmed")
    # Reject contradictory child reports before either role receives room input.
    ready = (data.get("baseline_ready") is True and data.get("native_image_opened") is True
             and data.get("app_process_present") is True and data.get("picker_still_visible") is False)
    if "fixture_game_log_confirmed" in data:
        ready = ready and all(data.get(key) is True for key in (
            "fixture_game_log_confirmed", "document_provider_copy_verified",
            "picker_observed", "iso_filename_selected"))
    hints[role]["status"] = ("ok" if not result.returncode and error is None and ready
                             else error if error in ("BaselineNotReady", "RuntimeError", "TimeoutExpired",
                                                     "CalledProcessError", "ValueError", "ParseError")
                             else "failed")
    result.check_returncode()
    if not ready or error is not None:
        raise RuntimeError("Incomplete bootstrap")
    return data


def verify_installed_pair(host, guest, apk):
    """Compare both single-APK installs to the workflow-verified input before Start."""
    if host.serial == guest.serial or host.package != guest.package or not re.fullmatch(
            r"[A-Za-z][A-Za-z0-9_]*(?:\.[A-Za-z][A-Za-z0-9_]*)+", host.package):
        raise RuntimeError("Invalid pair identity")
    with apk.open("rb") as stream:
        expected = hashlib.file_digest(stream, "sha256").hexdigest().encode("ascii")
    for device in (host, guest):
        paths = device.adb("shell", "pm", "path", device.package).splitlines()
        if len(paths) != 1 or not re.fullmatch(
                rb"package:/data/app/(?:[A-Za-z0-9_~=+-]+/)?"
                + re.escape(device.package.encode("ascii")) + rb"-[A-Za-z0-9_~=+-]+/base\.apk", paths[0]):
            raise RuntimeError("Expected one installed base APK")
        path = paths[0][len(b"package:"):]
        result = device.adb("shell", "sha256sum", path.decode("ascii")).split()
        if result != [expected, path]:
            raise RuntimeError("Installed APK verification failed")


def save_summary(path, summary):
    pending = path.with_name(path.name + ".pending")
    pending.write_text(json.dumps(summary, indent=2) + "\n")
    pending.replace(path)


def run(args):
    args.private.mkdir(parents=True, exist_ok=False)
    host = Device(args.host_serial, args.package, args.private / "host-pair")
    guest = Device(args.guest_serial, args.package, args.private / "guest-pair")
    summary = {"scope": "two-emulator real app room and Start chronology; not shared gameplay",
               "room_joined": False, "host_start_pressed": False, "shared_gameplay_verified": False,
               "error": None}
    installed = []
    event_texts = []
    scene_before = [None, None]
    try:
        commands = forwarding_commands(host.serial, guest.serial)
        for device in (host, guest):
            require_emulator_fixture(device.serial, device.adb("shell", "getprop", "ro.kernel.qemu"))
        def bootstrap(device):
            summary["pair_step"] = "host-bootstrap" if device is host else "guest-bootstrap"
            output = args.private / ("bootstrap-" + ("host" if device is host else "guest"))
            report = args.private / (output.name + ".json")
            cmd = ["python3", str(Path(__file__).with_name("runner.py")),
                   "--serial", device.serial, "--package", args.package,
                   "--apk", str(args.apk), "--iso", str(args.iso), "--iso-mode", "fixture-provider",
                    "--fixture-apk", str(args.fixture_apk), "--smart-startup", "--stop-at-menu",
                     "--reduced-emulator-display", "--emulator-density", "120", "--paired-render",
                    "--private", str(output), "--summary", str(report)]
            if device is guest:
                cmd.append("--guest-look")
            with (args.private / (output.name + "-runner.txt")).open("wb") as log:
                result = subprocess.run(cmd, stdout=log, stderr=log, timeout=900, check=False)
            data = bootstrap_result(report, result, summary, "host" if device is host else "guest")
            if data.get("guest_look_verified") is not (device is guest):
                raise RuntimeError("Unexpected guest stick fixture")
            if data.get("fixture_render_percent") != PAIRED_RENDER_PERCENT:
                raise RuntimeError("Paired render setting unverified")
            summary.setdefault("fixture_render_percent", {})["host" if device is host else "guest"] = PAIRED_RENDER_PERCENT
            if device is guest:
                summary["guest_look_setting"] = "guest-stick-marker-v1"
            return data
        # ARM translation, video and OCR for two simultaneous boots compete
        # heavily on one runner. Bootstrap serially, pause the first app using
        # normal Android lifecycle, then restore it for the actual paired test.
        def create_host_before_guest_boot():
            summary["pair_step"] = "host-overlay"
            host.open_overlay("host", summary.setdefault("host_navigation", {}))
            summary["pair_step"] = "host-create"
            _, xml = host.capture("host-create")
            if not host.xml_press(xml, {"بدء الاستضافة"}):
                raise RuntimeError("Host create button not visible")
            host.wait_text("HOSTING")
            summary["host_room_created_before_guest_bootstrap"] = True
        def prepare_guest_before_resume():
            summary["pair_step"] = "guest-overlay"
            guest.open_overlay("guest", summary.setdefault("guest_navigation", {}))
            summary["pair_step"] = "host-resume"
        results = bootstrap_pair_serially(host, guest, bootstrap, create_host_before_guest_boot,
                                          prepare_guest_before_resume)
        time.sleep(3)
        summary["serial_bootstrap_then_both_foreground"] = True
        summary["both_native_images_opened"] = all(r.get("native_image_opened") for r in results)
        if not all(r.get("original_menu_ocr_observed_not_gameplay") for r in results):
            raise RuntimeError("Both original menus required before pair UI")
        # Density is configured before each Activity launch: changing it here
        # can recreate SDLActivity and invalidate the already observed menu.
        summary["room_ui_density"] = 120
        # The already-observed room, not an idle native menu, must survive the
        # normal HOME/resume lifecycle while the guest initializes.
        summary["pair_step"] = "host-room-recheck"
        host.wait_text("HOSTING")
        summary["pair_step"] = "guest-panel-recheck"
        guest.open_overlay("guest", summary.setdefault("guest_navigation", {}))
        summary["pair_step"] = "discovery"
        # Try the app's own Wi-Fi discovery before installing any ADB route.
        # The pair runs alone on a disposable runner with a fresh default room.
        summary["explicit_loopback_forwarding_installed"] = False
        summary["discovery_row_seen"] = False
        discovery_before = capture_scene_snapshot(guest)
        for _ in range(3):
            time.sleep(3)
            _, xml = guest.capture("guest-discovery")
            label = discovered_room(xml, guest.package)
            if label:
                summary["discovery_row_seen"] = True
                if not guest.xml_press(xml, {label}):
                    raise RuntimeError("Discovered room is not actionable")
                break
        else:
            for command in commands:
                subprocess.run(command, capture_output=True, timeout=30, check=True)
                installed.append(command)
            summary["explicit_loopback_forwarding_installed"] = True
            _, xml = guest.capture("guest-manual")
            if not guest.xml_press(xml, {"اتصال يدوي عند الحاجة"}):
                raise RuntimeError("Manual join button not visible")
            time.sleep(1)
            _, xml = guest.capture("guest-address")
            fields = [n for n in ET.fromstring(xml).iter("node")
                      if n.get("package") == args.package and n.get("class") == "android.widget.EditText"]
            if not fields:
                raise RuntimeError("Join address field not visible")
            field = fields[-1]
            # Input is a fixed local test endpoint, never a public address or a credential.
            replace_local_test_address(guest, field)
            guest.adb("shell", "input", "keyevent", "KEYCODE_BACK")
            _, xml = guest.capture("guest-join")
            addresses = [n.get("text", "") for n in ET.fromstring(xml).iter("node")
                         if n.get("package") == args.package
                         and n.get("class") == "android.widget.EditText"]
            if not addresses or addresses[-1] != "127.0.0.1":
                raise RuntimeError("Fixed local join address not confirmed by UI")
            if not guest.xml_press(xml, {"انضمام"}):
                raise RuntimeError("Join action not visible")
        try:
            confirm_pair(host, guest, label if summary["discovery_row_seen"] else None, summary)
        finally:
            if summary["discovery_row_seen"]:
                summary["discovery_routes"] = discovery_routes(discovery_before, capture_scene_snapshot(guest))
        summary["room_joined"] = True
        summary["pair_step"] = "verify-installed-pair"
        summary["installed_pair_matches_input"] = False
        verify_installed_pair(host, guest, args.apk)
        summary["installed_pair_matches_input"] = True
        summary["pair_step"] = "start"
        summary["joined_via_discovery"] = summary["discovery_row_seen"] and not installed
        summary["memory_before_start"] = {"host": fixture_memory(host), "guest": fixture_memory(guest)}
        scene_before = [capture_scene_snapshot(device) for device in (host, guest)]
        _, xml = host.capture("host-start")
        target = host_start_target(xml, args.package)
        if target is None:
            raise RuntimeError("Host roster or first-stage button not confirmed")
        host.press(target)
        summary["host_start_pressed"] = True
        summary["pair_step"] = "post-start"
        observe_start_only((host, guest), summary)
        summary["movement_gestures_sent"] = []
        summary["body_pixel_hints"] = {}
        current = [capture_scene_snapshot(d) for d in (host, guest)]
        progress = summarize_story_pair(scene_before[0], current[0], scene_before[1], current[1])
        progress = observe_late_scene((host, guest), scene_before, progress, summary)
        if not motion_allowed(progress):
            summary["memory_after_blocked_wait"] = {"host": fixture_memory(host), "guest": fixture_memory(guest)}
        summary["motion_gate"] = {"initial_order_ok": motion_allowed(progress)}
        motion_end = None
        checkpoint = []
        if wait_for_control((host, guest), scene_before, progress, summary["motion_gate"]) and position_guest(
                (host, guest), scene_before, summary.setdefault("guest_positioning", {}), checkpoint=checkpoint):
            motion_end = attempt_motion((host, guest), scene_before, summary["movement_gestures_sent"],
                                        summary["body_pixel_hints"], summary["motion_gate"], checkpoint=checkpoint)
        summary["host_action"] = {"host_gesture_sent": False}
        if host_action_allowed(summary["body_pixel_hints"]):
            attempt_host_action((host, guest), scene_before, summary["host_action"], motion_end)
        elif motion_end is not None:
            observe_unconfirmed_bodies((host, guest), scene_before, motion_end,
                                       summary.setdefault("body_settle", {}))
    except Exception as error:
        summary["error"] = type(error).__name__
        (args.private / "failure-stage.txt").write_text(str(error))
    finally:
        # Only compare a pre-Start anchor with a final snapshot of that process.
        # Missing/stale/ambiguous evidence cannot affect world acceptance.
        scene_after = [final_scene_snapshot(device, before, summary, role)
                       for device, before, role in zip((host, guest), scene_before, ("host", "guest"))]
        for device, role in zip((host, guest), ("host", "guest")):
            check_failed_transport(device, summary.get("final_snapshot", {}).get(role, {}))
        summary["resource_open_hint"] = {
            role: resource_open_hint(scene_before[i], scene_after[i])
            for i, role in enumerate(("host", "guest"))}
        summary["stage_open_diagnostic"] = {
            role: summarize_stage_opens(scene_before[i], scene_after[i])
            for i, role in enumerate(("host", "guest"))}
        summary["body_gpu_diagnostic"] = {
            role: body_gpu_interval(scene_before[i], scene_after[i])
            for i, role in enumerate(("host", "guest"))}
        summary["body_layer_diagnostic"] = {
            role: preview_target_interval(scene_before[i], scene_after[i])
            for i, role in enumerate(("host", "guest"))}
        summary["touch_look_diagnostic"] = {
            role: touch_look_interval(scene_before[i], scene_after[i])
            for i, role in enumerate(("host", "guest"))}
        summary["confirm_diagnostic"] = {
            role: summarize_confirm_interval(scene_before[i], scene_after[i])
            for i, role in enumerate(("host", "guest"))}
        summary["film_diagnostic"] = {
            role: summarize_film_interval(scene_before[i], scene_after[i], include_last=True)
            for i, role in enumerate(("host", "guest"))}
        summary["scene_gap_diagnostic"] = summarize_pair(
            scene_before[0], scene_after[0], scene_before[1], scene_after[1])
        summary["scene_gate_diagnostic"] = summarize_gate_pair(
            scene_before[0], scene_after[0], scene_before[1], scene_after[1])
        summary["story_progress"] = summarize_story_pair(
            scene_before[0], scene_after[0], scene_before[1], scene_after[1])
        # A disconnected emulator can time out again during private log pulls.
        # Preserve the already collected summary without certifying cleanup.
        save_summary(args.summary, dict(summary, collection_incomplete=True))
        for device in (host, guest):
            (device.private / "logcat.txt").write_bytes(device.adb("logcat", "-d", check=False))
            (device.private / "crash.txt").write_bytes(device.adb("logcat", "-d", "-b", "crash", check=False))
            device.adb("pull", "/sdcard/Download/Games/cl/black log/logs",
                       str(device.private / "automatic-logs"), check=False)
            # Read only the current app-owned event journal, never concatenate
            # exported captures from unrelated sessions. Missing data fails shut.
            events = device.adb("exec-out", "cat",
                                f"/sdcard/Android/data/{args.package}/files/logs/coop_room_events.log",
                                check=False)
            (device.private / "current-room-events.txt").write_bytes(events)
            event_texts.append(events.decode(errors="replace"))
        summary["world_contract_preflight"] = paired_world_contracts(*event_texts)
        # Even all future coarse contracts would only authorize visual/engine
        # verification, never prove shared gameplay from logs alone.
        summary["shared_gameplay_verified"] = False
        if installed:
            for command in cleanup_commands(host.serial, guest.serial):
                subprocess.run(command, capture_output=True, timeout=30, check=False)
        save_summary(args.summary, summary)
        print(json.dumps(summary))
    return 1 if summary["error"] else 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host-serial", default="emulator-5554")
    parser.add_argument("--guest-serial", default="emulator-5556")
    parser.add_argument("--package", default="org.bocoop.black.roomnet")
    for key in ("apk", "iso", "fixture-apk", "private", "summary"):
        parser.add_argument("--" + key, type=Path, required=True)
    raise SystemExit(run(parser.parse_args()))
