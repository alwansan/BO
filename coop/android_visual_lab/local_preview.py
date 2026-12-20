"""Exercise the offline overlay and measure private emulator PNGs."""
import json
import os
import re
from pathlib import Path
import subprocess
import sys
import time
import xml.etree.ElementTree as ET

from body_pixels import background_hint, measure_capture
from dual_runner import Device, capture_scene_snapshot, enlarged_room_text, lobby_status, native_room_target
from runner import require_emulator_fixture, select_target
from scene_gap_summary import ROOM_ROW, STORY_RESETS, body_gpu_interval, preview_target_interval
from startup_policy import first_mission_target, normal_difficulty_target

LABEL = "اختبار رسم ضيف وهمي • دقيقة واحدة دون اتصال"
ARM = b"LOCAL_PREVIEW_ARMED"
SCENE = b"ORIGINAL_LOCAL_RUNNING_SCENE_QUALIFIED"
DRAW = b"LOCAL_PREVIEW_DRAW_SUBMITTED"
STOP = STORY_RESETS | {b"APP_ACTIVITY_PAUSED", b"APP_ACTIVITY_DESTROYED",
    b"ROOM_LOG_EVENTS_DROPPED", b"ROOM_AUTOMATIC_LOG_BUFFER_OVERFLOW",
    b"LOCAL_PREVIEW_STOPPED", b"ROOM_HOSTING", b"ROOM_JOINED", b"ROOM_CONNECTING",
    b"ORIGINAL_LOCAL_RUNNING_SCENE_REVOKED"}


def phase(anchor, current):
    if not anchor or not current or anchor.identity != current.identity or not anchor.room_rows:
        return "invalid"
    rows = current.room_rows
    if rows[:len(anchor.room_rows)] != anchor.room_rows or not all(ROOM_ROW.fullmatch(r) for r in rows):
        return "invalid"
    events = [ROOM_ROW.fullmatch(r)[1] for r in rows[len(anchor.room_rows):]]
    expected = [ARM, SCENE, DRAW]
    seen = [e for e in events if e in expected]
    if seen != expected[:len(seen)] or any(e in STOP or e.startswith(b"STORY_") for e in events):
        return "invalid"
    return ("waiting", "armed", "scene", "draw")[len(seen)]


def button(xml, package):
    if lobby_status(xml, package) != ("IDLE", None):
        return None
    matches = [n for n in ET.fromstring(xml).iter("node") if n.get("package") == package
               and n.get("class") == "android.widget.Button" and n.get("text") == LABEL]
    if len(matches) == 1 and matches[0].get("enabled") == "true":
        return select_target(ET.tostring(matches[0]), {LABEL}, {package})
    return None


def launch(device, report):
    device.open_overlay("host", report)
    _, xml = device.capture("preview-control")
    target = button(xml, device.package)
    if not target:
        raise RuntimeError("offline control unavailable")
    anchor = capture_scene_snapshot(device)
    if phase(anchor, anchor) != "waiting":
        raise RuntimeError("missing journal")
    device.press(target)
    report["step"] = "return-to-title"
    backed = started = False
    for _ in range(22):
        time.sleep(3)
        image, xml = device.capture("offline-menu")
        nodes = list(ET.fromstring(xml).iter("node"))
        if not any(n.get("package") == device.package for n in nodes) or any(
                n.get("resource-id") == "android:id/alertTitle" for n in nodes):
            raise RuntimeError("blocked")
        state = phase(anchor, capture_scene_snapshot(device))
        if state == "waiting":
            continue
        if state != "armed" or lobby_status(xml, device.package)[0] != "unknown":
            raise RuntimeError("offline scope lost")
        text = subprocess.check_output(["tesseract", str(image), "stdout", "-l", "eng+ara",
            "--psm", "11", "tsv"], env=dict(os.environ, OMP_THREAD_LIMIT="1"),
            stderr=subprocess.DEVNULL, timeout=15).decode(errors="replace")
        if started:
            target = normal_difficulty_target(text)
            if target:
                device.press(target)
                report["step"] = "await-scene"
                return anchor
        elif first_mission_target(text):
            device.press(first_mission_target(text))
            started = True
            report["step"] = "difficulty"
        elif not backed:
            match = native_room_target(text, "host")
            if not match or match[0] != "row":
                match = native_room_target(enlarged_room_text(image), "host", 2)
            if match and match[0] == "row":
                device.adb("shell", "input", "gamepad", "keyevent", "--longpress", "KEYCODE_BUTTON_B")
                backed = True
                report["step"] = "first-mission"
    raise RuntimeError("mission menu unavailable")


def motion(poses):
    for first, second in zip(poses, poses[1:]):
        if (first and second and first[:2] == second[:2]
                and abs(first[2]-second[2]) >= max(4, first[0]//100)
                and background_hint(first, second) == "stable-samples"):
            return True
    return False


def displacement_counts(poses):
    counts = {"left": 0, "right": 0, "unknown": 0, "changed-samples": 0, "stable-samples": 0}
    for a, b in zip(poses, poses[1:]):
        if not a or not b or a[:2] != b[:2] or abs(a[2]-b[2]) < max(4, a[0]//100):
            continue
        counts["left" if b[2] < a[2] else "right"] += 1
        counts[background_hint(a, b)] += 1
    return counts


def observe(device, anchor, report, *, settle=False, wait_pad=False):
    deadline = time.monotonic()+(840 if wait_pad else 360)
    native_anchor = anchor
    while time.monotonic() < deadline:
        current = capture_scene_snapshot(device)
        state = phase(anchor, current)
        report["phase"] = state
        if wait_pad and (state == "invalid" or
                current.room_rows[:len(native_anchor.room_rows)] != native_anchor.room_rows):
            raise RuntimeError("preview journal changed")
        if state == "draw":
            break
        if state not in ("armed", "scene"):
            raise RuntimeError("scene invalid")
        if wait_pad and state == "scene":
            # The scripted intro can outlast logcat retention. The room
            # journal still has to extend the original pre-arm anchor.
            native_anchor = current
            report["waiting_for_pad"] = True
        time.sleep(5 if wait_pad else 2)
    else:
        raise RuntimeError("no submission")
    if settle:
        # Sample later than the first 301 window. Never bridge a pause or
        # process change, or join a displacement across the settling gap.
        report["step"] = "settle"
        time.sleep(16)
        settled = capture_scene_snapshot(device)
        if phase(anchor, settled) != "draw" or settled.room_rows[:len(current.room_rows)] != current.room_rows:
            raise RuntimeError("settling invalidated")
        current = settled
    report["step"] = "measure"
    images = []
    start = time.monotonic()
    for _ in range(24):
        image, _ = device.capture("offline-body", pixels_only=True)
        images.append(image)
        if time.monotonic()-start > 18:
            break
        time.sleep(.27)
    time.sleep(3)  # allow the existing two-second journal flush
    final = capture_scene_snapshot(device)
    if phase(anchor, final) != "draw" or final.room_rows[:len(current.room_rows)] != current.room_rows:
        raise RuntimeError("capture invalidated")
    report["gpu"] = body_gpu_interval(native_anchor, final)
    report["targets"] = preview_target_interval(native_anchor, final)
    diagnostics = []
    poses = []
    for image in images:
        info = {}
        poses.append(measure_capture(image, 0, info, offline=True))
        diagnostics.append(info)
    boot_poses = [pose if info.get("boot_taper") else None for pose, info in zip(poses, diagnostics)]
    report.update(step="measured", frames=diagnostics, exact=sum(bool(p) for p in poses),
                  shifts=displacement_counts(poses), boot_shifts=displacement_counts(boot_poses),
                  boot_taper_frames=sum(bool(p) for p in boot_poses),
                  boot_taper_motion=motion(boot_poses),
                  horizontal_shift_stable_background=motion(poses))


def main(work):
    path = work/"summary.json"
    result = json.loads(path.read_text())
    report = result["offline_preview"] = {"step": "bootstrap", "scope": "synthetic body only"}
    try:
        if not result.get("baseline_ready") or not result.get("original_menu_ocr_observed_not_gameplay"):
            raise RuntimeError("menu missing")
        device = Device("emulator-5554", "org.bocoop.black.roomnet", work/"raw"/"offline")
        require_emulator_fixture(device.serial, device.adb("shell", "getprop", "ro.kernel.qemu"))
        versions = re.findall(rb"(?m)^\s*versionCode=(\d+)\b",
                              device.adb("shell", "dumpsys", "package", device.package))
        if versions not in ([b"299"], [b"300"], [b"301"], [b"302"], [b"303"], [b"304"]):
            raise RuntimeError("Unexpected preview build")
        report["step"] = "overlay"
        anchor = launch(device, report)
        observe(device, anchor, report, settle=versions in ([b"302"], [b"303"]),
                wait_pad=versions == [b"304"])
        return 0
    except Exception as error:
        report["error"] = type(error).__name__
        return 1
    finally:
        path.write_text(json.dumps(result, indent=2)+"\n")
        print("OFFLINE_PREVIEW", json.dumps(report))


if __name__ == "__main__":
    sys.exit(main(Path(sys.argv[1])))
