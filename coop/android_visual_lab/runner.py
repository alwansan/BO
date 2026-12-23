"""Bounded real-device visual inspection; raw evidence stays private/encrypted."""
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import argparse
import hashlib
import os
from startup_policy import StartupPolicy, cinematic_overlay, first_mission_target, normal_difficulty_target, screen_flags, startup_press, translator_credit
import json
from pathlib import Path
import re
import struct
import subprocess
import time
import xml.etree.ElementTree as ET


def png_size(data):
    if len(data) < 24 or data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
        raise ValueError("Invalid screencap")
    width, height = struct.unpack(">II", data[16:24])
    if not (1 <= width <= 8192 and 1 <= height <= 8192):
        raise ValueError("Invalid screencap dimensions")
    return width, height


def select_target(xml, labels, packages):
    """Never tap foreign windows or guessed coordinates."""
    for node in ET.fromstring(xml).iter("node"):
        if node.get("package") not in packages:
            continue
        if not {node.get("text", ""), node.get("content-desc", "")}.intersection(labels):
            continue
        match = re.fullmatch(r"\[(\d+),(\d+)\]\[(\d+),(\d+)\]", node.get("bounds", ""))
        if not match:
            continue
        x1, y1, x2, y2 = map(int, match.groups())
        if 0 <= x1 < x2 <= 8192 and 0 <= y1 < y2 <= 8192:
            return (x1 + x2) // 2, (y1 + y2) // 2
    return None


def contains_package(xml, packages):
    return any(n.get("package") in packages for n in ET.fromstring(xml).iter("node"))


def require_emulator_fixture(serial, qemu):
    if not re.fullmatch(r"emulator-\d+", serial) or qemu.strip() != b"1":
        raise ValueError("Root fixture is restricted to disposable emulators")


def picker_document_visible(xml, packages):
    try:
        return contains_package(xml, packages) and select_target(xml, {"game.iso"}, packages) is not None
    except ET.ParseError:
        return False


def immersive_confirmation_target(xml):
    root = ET.fromstring(xml)
    if not any(n.get("package") == "android"
               and n.get("resource-id") == "android:id/immersive_cling_title"
               and n.get("text") == "Viewing full screen" for n in root.iter("node")):
        return None
    return select_target(xml, {"Got it"}, {"android"})


def import_confirmation_target(xml, package):
    root = ET.fromstring(xml)
    if not any(n.get("package") == package
               and n.get("resource-id") == "android:id/alertTitle"
               and n.get("text") == "Game imported" for n in root.iter("node")):
        return None
    return select_target(xml, {"OK"}, {package})


def drawer_entry_target(xml, packages, label):
    root = ET.fromstring(xml)
    for node in root.iter("node"):
        if (node.get("package") in packages and node.get("text") == label
                and node.get("resource-id", "").endswith(":id/title")):
            return select_target(ET.tostring(node), {label}, packages)
    return None


def provider_drawer_target(xml, packages):
    return drawer_entry_target(xml, packages, "BLACK Lab ISO")


def fixture_launcher_wait_target(xml):
    return _wait_target(xml, "Pixel Launcher isn't responding")


def import_wait_target(xml):
    return _wait_target(xml, "Process system isn't responding")


def _wait_target(xml, title):
    nodes = list(ET.fromstring(xml).iter("node"))
    if any(n.get("package") != "android" for n in nodes):
        return None
    titles = [n.get("text") for n in nodes if n.get("resource-id") == "android:id/alertTitle"]
    if titles != [title]:
        return None
    buttons = [n for n in nodes if n.get("resource-id") == "android:id/aerr_wait"]
    if (len(buttons) != 1 or buttons[0].get("text") != "Wait"
            or any(buttons[0].get(k) != "true" for k in ("enabled", "clickable"))):
        return None
    target = select_target(ET.tostring(buttons[0]), {"Wait"}, {"android"})
    return target


def fixture_launcher_wait(xml, package, serial, adb, summary):
    if (package != "org.bocoop.black.roomnet" or summary.get("picker_observed")
            or summary.get("iso_filename_selected") is not False):
        return False
    # Returning to the launcher after Choose ISO must not restart the activity
    # over a pending document request. Bound recovery separately in each phase.
    key = ("fixture_picker_launcher_wait" if summary.get("chooser_tap_attempted")
           else "fixture_launcher_wait")
    return _fixture_wait(xml, serial, adb, summary, key, fixture_launcher_wait_target)


def fixture_import_wait(xml, package, serial, adb, summary):
    if (package != "org.bocoop.black.roomnet" or not summary.get("chooser_tap_attempted")
            or summary.get("iso_filename_selected") is not False or summary.get("picker_observed")
            or summary.get("fixture_import_wait_attempted")):
        return False
    return _fixture_wait(xml, serial, adb, summary, "fixture_import_wait", import_wait_target)


def paired_launcher_settle(package, serial, adb, summary):
    """Observe HOME after settings force-stop, before starting another activity."""
    if (package != "org.bocoop.black.roomnet" or summary.get("chooser_tap_attempted")
            or summary.get("picker_observed") or summary.get("iso_filename_selected") is not False
            or "launcher_settle" in summary):
        return
    from ui_capture import fresh_ui_xml
    require_emulator_fixture(serial, adb("shell", "getprop", "ro.kernel.qemu"))
    summary["launcher_settle"] = "unconfirmed"
    previous = None
    for sample in range(4):
        if sample:
            time.sleep(1)
        try:
            xml = fresh_ui_xml(adb, "bo-home", attempts=1)
        except RuntimeError:
            previous = None
            continue
        nodes = list(ET.fromstring(xml).iter("node"))
        owners = {n.get("package") for n in nodes}
        if fixture_launcher_wait_target(xml):
            # Share the existing pre-chooser Wait budget. No restart or
            # second tap if the same dialog persists.
            if sample == 3:
                summary["launcher_settle"] = "blocked"
                raise RuntimeError("Persistent launcher dialog before settings relaunch")
            fixture_launcher_wait(xml, package, serial, adb, summary)
            previous = None
            continue
        if not nodes:
            previous = None
            continue
        if owners not in ({"com.google.android.apps.nexuslauncher"}, {"com.android.launcher3"}):
            summary["launcher_settle"] = "other"
            return
        if owners == previous:
            summary["launcher_settle"] = "observed_twice"
            return
        previous = owners


def _fixture_wait(xml, serial, adb, summary, key, find_target):
    if summary.get(key + "_attempted"):
        return False
    candidate = find_target(xml)
    if not candidate:
        return False
    from ui_capture import fresh_ui_xml
    require_emulator_fixture(serial, adb("shell", "getprop", "ro.kernel.qemu"))
    summary[key + "_attempted"] = True
    if find_target(fresh_ui_xml(adb, "bo-import-wait")) == candidate:
        adb("shell", "input", "touchscreen", "tap", *map(str, candidate))
        summary[key + "_sent"] = True
    # Discard the old hierarchy even when the dialog vanished during validation.
    return True


def observe_picker(xml, packages, summary):
    nodes = list(ET.fromstring(xml).iter("node"))
    if summary.get("chooser_tap_attempted") and not summary.get("picker_observed"):
        # Describe the first fresh hierarchy after the tap without exporting
        # window text, package names or coordinates. Never authorize input here.
        owners = {node.get("package") for node in nodes}
        state = ("empty" if not owners else "picker" if owners <= packages else
                 "app" if owners == {"org.bocoop.black.roomnet"} else
                 "system" if owners == {"android"} else "other")
        summary.setdefault("first_after_chooser", state)
        summary["last_before_picker"] = state
    if nodes and all(node.get("package") in packages for node in nodes):
        summary["picker_observed"] = True
        if summary.get("chooser_action_attempted"):
            summary["picker_observed_after_action"] = True


def chooser_action_accepted(result):
    lines = result.stdout.splitlines()
    return (result.returncode == 0
            and [line for line in lines if line.startswith(b"INSTRUMENTATION_RESULT: BO_CHOOSER_CLICK=")]
            == [b"INSTRUMENTATION_RESULT: BO_CHOOSER_CLICK=true"]
            and [line for line in lines if line.startswith(b"INSTRUMENTATION_CODE:")]
            == [b"INSTRUMENTATION_CODE: -1"])


def _chooser_target(xml, package):
    nodes = list(ET.fromstring(xml).iter("node"))
    buttons = [n for n in nodes if n.get("resource-id") == "android:id/button1"]
    if (len(buttons) != 1 or any(n.get("package") != package for n in nodes)
            or sum(n.get("resource-id") == "android:id/alertTitle" for n in nodes) != 1
            or buttons[0].get("text") != "Choose ISO"
            or not all(buttons[0].get(k) == "true" for k in ("clickable", "enabled"))):
        return None
    return select_target(ET.tostring(buttons[0]), {"Choose ISO"}, {package})


def fixture_chooser(xml, package, serial, adb, summary):
    if package != "org.bocoop.black.roomnet":
        return False
    if not any(n.get("package") == package and n.get("text") == "Choose ISO"
               for n in ET.fromstring(xml).iter("node")):
        return False
    target = _chooser_target(xml, package)
    if (not target or summary["iso_filename_selected"] or summary.get("picker_observed")
            or summary.get("chooser_action_attempted")):
        return True
    require_emulator_fixture(serial, adb("shell", "getprop", "ro.kernel.qemu"))
    if not summary.get("chooser_tap_attempted"):
        summary["chooser_tap_attempted"] = True
        adb("shell", "input", "touchscreen", "tap", *map(str, target))
    else:
        # 357: the launcher ANR interrupted an unchanged Choose ISO dialog.
        # Discard a stale window without spending the only node action.
        from ui_capture import fresh_ui_xml
        fresh = fresh_ui_xml(adb, "bo-chooser-check")
        observe_picker(fresh, {"com.android.documentsui", "com.google.android.documentsui"}, summary)
        if _chooser_target(fresh, package) != target:
            summary["chooser_action_deferred"] = True
            return True
        summary["chooser_action_attempted"] = True
        response = adb("shell", "am", "instrument", "-w", "-r", "-e", "bo_action", "chooser",
                       "org.bocoop.black.fixture.ui/org.bocoop.black.fixture.FixtureUiInstrumentation",
                       timeout=60, check=False, return_result=True)
        summary["chooser_action_accepted"] = chooser_action_accepted(response)
    return True


def native_image_read_observed(paths):
    return any(path.exists() and "Game: image " in path.read_text(errors="replace")
               for path in paths)


def fixture_game_log(adb, serial, package):
    """Read only the active emulator game's bounded log, never exported copies."""
    from scene_gap_summary import _identity
    try:
        require_emulator_fixture(serial, adb("shell", "getprop", "ro.kernel.qemu"))
        identity = _identity(adb, package)
        limit = 256 * 1024
        data = adb("exec-out", "head", "-c", str(limit + 1),
                   f"/sdcard/Android/data/{package}/files/logs/black.log")
        if (0 < len(data) <= limit and data.endswith(b"\n")
                and identity == _identity(adb, package)):
            return identity, data
    except (ValueError, RuntimeError, OSError, subprocess.SubprocessError):
        pass
    return None


def fixture_image_appended(before, after, size):
    # CheckImage in native/game_files.cpp reports the actual size and last
    # file extent. Require a single new complete line in the same process.
    if not before or not after or before[0] != after[0]:
        return False
    start, end = before[1], after[1]
    if (not start or not start.endswith(b"\n") or not end.startswith(start)
            or b"Game: image " in start or end.count(b"Game: image ") != 1):
        return False
    match = re.search(rb"^\[ *[0-9]{1,12}\.[0-9]{3}\] Game: image ([1-9][0-9]{0,19}) bytes, "
                      rb"[1-9][0-9]{0,9} files up to byte ([1-9][0-9]{0,19})\n",
                      end[len(start):], re.MULTILINE)
    return bool(match and int(match[1]) == size and int(match[2]) <= size)


def launch_activity(adb, private, summary, package, activity, wait=False, *, fixture_serial=None):
    """One measured attempt; ambiguous command failures never trigger retries."""
    attempts = summary.setdefault("launch_attempts", [])
    record = {"returncode": None, "accepted": False, "foreground_confirmed": False}
    attempts.append(record)
    prefix = private / f"launch-{len(attempts):02d}"
    try:
        result = adb("shell", "am", "start", *(("-W",) if wait else ()),
                     "-n", activity, timeout=90, check=False, return_result=True)
        record["returncode"] = result.returncode
        prefix.with_suffix(".txt").write_bytes(
            f"returncode={result.returncode}\nstdout:\n".encode()
            + result.stdout + b"\nstderr:\n" + result.stderr)
        if result.returncode == 0:
            record["accepted"] = True
            summary["launch_requested"] = True
            return
    except subprocess.TimeoutExpired as error:
        prefix.with_suffix(".txt").write_bytes(
            b"timeout\nstdout:\n" + (error.stdout or b"")
            + b"\nstderr:\n" + (error.stderr or b""))
    checks = record["foreground_checks"] = []
    for index in range(3):
        if index == 2:
            # A late foreground process can precede its accessibility tree.
            # Never substitute the prior sample for any final predicate.
            if not all(checks[-1][k] for k in ("process", "focus", "resumed")):
                break
        if index:
            time.sleep(5 if index == 1 else 8)
            prefix = prefix.with_name(prefix.name + "-settled")
        check = foreground_probe(adb, prefix, package, activity, record["returncode"] is None,
                                 after_tutorial=record.get("tutorial_tapped", False))
        checks.append(check)
        if record["returncode"] is None or check["blocked"]:
            break
        if all(check[key] for key in ("process", "focus", "resumed", "screen")):
            record["foreground_confirmed"] = True
            record["accepted"] = True
            summary["launch_requested"] = True
            return
        # 311: the system tutorial covered the resumed guest. Use the
        # remaining probe for fresh confirmation, never infer launch from a tap.
        if (fixture_serial and package == "org.bocoop.black.roomnet" and index < 2
                and record["returncode"] == 255 and check["screen_state"] == "foreign"
                and all(check[k] for k in ("process", "focus", "resumed"))
                and not summary.get("launch_immersive_tap")):
            require_emulator_fixture(fixture_serial, adb("shell", "getprop", "ro.kernel.qemu"))
            from ui_capture import fresh_ui_xml
            try:
                xml = fresh_ui_xml(lambda *cmd, **kw: adb(*cmd, timeout=10, **kw),
                                   prefix.name + "-immersive", attempts=1)
            except (RuntimeError, OSError, subprocess.TimeoutExpired):
                continue
            target = launch_tutorial_target(xml)
            if target and target == launch_tutorial_target(prefix.with_suffix(".xml").read_bytes()):
                summary["launch_immersive_tap"] = True
                record["tutorial_tapped"] = True
                adb("shell", "input", "touchscreen", "tap", *map(str, target))
    raise RuntimeError("Launch unconfirmed; inspect encrypted evidence")


def launch_tutorial_target(xml):
    nodes = list(ET.fromstring(xml).iter("node"))
    if (any(n.get("package") != "android" or "aerr_" in n.get("resource-id", "")
            or n.get("resource-id") == "android:id/alertTitle" for n in nodes)
            or sum(n.get("resource-id") == "android:id/immersive_cling_title" for n in nodes) != 1):
        return None
    buttons = [n for n in nodes if "Got it" in (n.get("text"), n.get("content-desc"))]
    if len(buttons) != 1 or not all(buttons[0].get(k) == "true" for k in ("enabled", "clickable")):
        return None
    return immersive_confirmation_target(xml)


def foreground_probe(adb, prefix, package, activity, timed_out, *, after_tutorial=False):
    from ui_capture import fresh_ui_xml
    blocked = False
    # All probes are read-only, finite and private; diagnostic failure is not
    # evidence that the app is healthy. Do not dismiss crash/ANR dialogs.
    probes = {}
    for name, command in (
            ("pid", ("shell", "pidof", package)),
            ("display", ("shell", "dumpsys", "window", "displays")),
            ("window", ("shell", "dumpsys", "window", "windows")),
            ("activity", ("shell", "dumpsys", "activity", "activities")),
            ("anr", ("shell", "dumpsys", "activity", "lastanr"))):
        if name == "window" and (timed_out or "mCurrentFocus=" in probes.get("display", "")):
            continue
        try:
            probe = adb(*command, timeout=10, check=False, return_result=True)
            prefix.with_name(prefix.name + "-" + name + ".txt").write_bytes(
                f"returncode={probe.returncode}\n".encode()
                + probe.stdout + b"\nstderr:\n" + probe.stderr)
            if probe.returncode == 0:
                probes[name] = probe.stdout.decode(errors="replace")
        except (subprocess.TimeoutExpired, OSError):
            pass
    try:
        xml = fresh_ui_xml(lambda *cmd, **kw: adb(*cmd, timeout=10, **kw),
                           prefix.name, attempts=1)
        prefix.with_suffix(".xml").write_bytes(xml)
        nodes = list(ET.fromstring(xml).iter("node"))
        ui_ok = bool(nodes) and any(n.get("package") == package for n in nodes)
        ui_ok = ui_ok and all(n.get("package") == package for n in nodes)
        titles = [n.get("text") for n in nodes if n.get("resource-id") == "android:id/alertTitle"]
        buttons = [n for n in nodes if n.get("resource-id") == "android:id/button1"]
        chooser = (after_tutorial and ui_ok and package == "org.bocoop.black.roomnet"
                   and titles == ["BLACK Co-op NETWORK TEST"] and len(buttons) == 1
                   and buttons[0].get("text") == "Choose ISO"
                   and all(buttons[0].get(k) == "true" for k in ("enabled", "clickable")))
        blocked = any("aerr_" in n.get("resource-id", "") for n in nodes) or (bool(titles) and not chooser)
        ui_ok = ui_ok and not blocked
        screen_state = ("blocked" if blocked else "app" if ui_ok else "empty" if not nodes
                        else "mixed" if any(n.get("package") == package for n in nodes) else "foreign")
    except (RuntimeError, ValueError, ET.ParseError, OSError, subprocess.TimeoutExpired):
        ui_ok = False
        screen_state = "unavailable"
    component = re.escape(package) + r"/[A-Za-z0-9_.$]+"
    windows = probes.get("window", probes.get("display", ""))
    focus = re.search(r"mCurrentFocus=Window\{[^}\n]*\s(" + component + r")\}",
                      windows)
    resumed = re.search(r"(?:mResumedActivity|topResumedActivity):?\s*=?\s*"
                        r"ActivityRecord\{[^}\n]*\s(" + component + r")(?:\s|})",
                        probes.get("activity", ""))
    return {
        "process": bool(re.fullmatch(r"[1-9]\d*(?:\s+[1-9]\d*)*", probes.get("pid", "").strip())),
        "focus": bool(windows.count("mCurrentFocus=") == 1 and focus and focus[1] == activity),
        "resumed": bool(resumed and resumed[1] == activity),
        "screen": ui_ok,
        "screen_state": screen_state,
        "blocked": blocked,
    }



def run(args):
    private = args.private.resolve()
    private.mkdir(parents=True, exist_ok=False)
    summary = {"scope": "one-emulator visual baseline, not shared gameplay",
               "screenshots": [], "apk_installed": False, "launch_requested": False,
               "iso_filename_selected": False, "gameplay_verified": False,
               "iso_provision_mode": args.iso_mode, "saf_import_verified": False,
               "native_image_opened": False, "baseline_ready": False,
               "error": None}
    provider_log = None
    provider_stream = None
    image_anchor = None
    if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*(?:\.[A-Za-z0-9_]+)+", args.package):
        raise ValueError("Invalid package")

    def adb(*command, timeout=45, check=True, return_result=False):
        result = subprocess.run(["adb", "-s", args.serial, *command],
                                capture_output=True, timeout=timeout, check=False)
        if check and result.returncode:
            with (private / "adb-errors.txt").open("ab") as stream:
                stream.write(f"returncode={result.returncode}\n".encode()
                             + result.stdout + result.stderr + b"\n")
            raise RuntimeError("ADB operation failed; inspect encrypted evidence")
        if return_result:
            return result
        return result.stdout + (b"" if result.returncode == 0 else result.stderr)

    def capture(name):
        from ui_capture import fresh_ui_xml
        image = adb("exec-out", "screencap", "-p")
        width, height = png_size(image)
        (private / (name + ".png")).write_bytes(image)
        summary["screenshots"].append({"name": name, "width": width, "height": height})
        xml = fresh_ui_xml(adb, "bo-visual-" + name)
        (private / (name + ".xml")).write_bytes(xml)
        (private / (name + "-focus.txt")).write_bytes(
            adb("shell", "dumpsys", "window", "windows", check=False))
        return xml

    def tap(xml, labels, packages):
        try:
            target = select_target(xml, labels, packages)
        except ET.ParseError:
            return False
        if target:
            adb("shell", "input", "touchscreen", "tap", *map(str, target))
            return True
        return False

    recording = None
    try:
        adb("logcat", "-c")
        if args.reduced_emulator_display:
            require_emulator_fixture(args.serial, adb("shell", "getprop", "ro.kernel.qemu"))
            adb("shell", "wm", "size", "540x960")
            adb("shell", "wm", "density", str(args.emulator_density))
            summary["reduced_emulator_display"] = f"540x960 density{args.emulator_density}"
        summary["emulator_abis"] = adb("shell", "getprop", "ro.product.cpu.abilist").decode().strip()
        summary["native_bridge"] = adb("shell", "getprop", "ro.dalvik.vm.native.bridge").decode().strip()
        adb("install", "-r", str(args.apk.resolve()), timeout=180)
        summary["apk_installed"] = True
        activity = adb("shell", "cmd", "package", "resolve-activity", "--brief",
                       args.package).decode().strip().splitlines()[-1]
        if not re.fullmatch(re.escape(args.package) + r"/[A-Za-z0-9_.$]+", activity):
            raise ValueError("Unexpected launcher")
        # App-supported external assets directory, not private-data access or
        # a permission bypass. Direct fixture provisioning does NOT test SAF.
        if args.iso_mode == "app-external":
            if args.emulator_root_fixture:
                require_emulator_fixture(args.serial, adb("shell", "getprop", "ro.kernel.qemu"))
                adb("root", timeout=60)
                adb("wait-for-device", timeout=60)
                if adb("shell", "id", "-u").strip() != b"0":
                    raise RuntimeError("Debug emulator root unavailable")
                summary["debug_emulator_root_fixture"] = True
            # Android creates this app's scoped external directory on first
            # getExternalFilesDir(), not when the APK is merely installed.
            launch_activity(adb, private, summary, args.package, activity, wait=True)
            time.sleep(5)
            capture("00-before-provision")
            destination = f"/sdcard/Android/data/{args.package}/files/assets"
            (private / "storage-probe.txt").write_bytes(adb(
                "shell", "ls", "-ld", destination, check=False))
            if args.emulator_root_fixture:
                adb("shell", "mkdir", "-p", destination)
            adb("shell", "test", "-d", destination)
            adb("push", str(args.iso.resolve()), destination + "/game.iso.part", timeout=300)
            with args.iso.open("rb") as stream:
                digest = hashlib.file_digest(stream, "sha256").hexdigest()
            device_digest = adb("shell", "sha256sum", destination + "/game.iso.part",
                                timeout=120).decode().split()[0]
            if device_digest != digest:
                raise ValueError("Emulator ISO copy mismatch")
            adb("shell", "mv", destination + "/game.iso.part", destination + "/game.iso")
            summary["emulator_iso_copy_verified"] = True
            adb("shell", "am", "force-stop", args.package)
        elif args.iso_mode == "fixture-provider":
            if not args.fixture_apk:
                raise ValueError("Document fixture APK required")
            helper = "org.bocoop.black.fixture"
            adb("install", "-t", "-r", str(args.fixture_apk.resolve()), timeout=90)
            ui_apk = args.fixture_apk.with_name(args.fixture_apk.stem + "-ui.apk")
            adb("install", "-t", "-r", str(ui_apk.resolve()), timeout=90)
            adb("shell", "run-as", helper, "mkdir", "-p", "files")
            # Debuggable fixture's own UID creates its own file. SAF then
            # grants read access; no root, chcon or SELinux policy changes.
            with args.iso.open("rb") as stream, (private / "provider-provision.txt").open("wb") as log:
                result = subprocess.run(
                    ["adb", "-s", args.serial, "shell", "-T",
                     "run-as org.bocoop.black.fixture sh -c 'cat > files/game.iso'"],
                    stdin=stream, stdout=log, stderr=log, timeout=300)
            if result.returncode:
                raise RuntimeError("Document fixture provisioning failed")
            with args.iso.open("rb") as stream:
                digest = hashlib.file_digest(stream, "sha256").hexdigest()
            device_digest = adb("shell", "run-as", helper, "sha256sum", "files/game.iso",
                                timeout=120).decode().split()[0]
            if device_digest != digest:
                raise ValueError("Document fixture ISO mismatch")
            fixture_size = args.iso.stat().st_size
            summary["document_provider_copy_verified"] = True
            summary["provider_step"] = "picker-reset"
            from picker_reset import reset_emulator_picker
            summary["emulator_picker_packages_reset"] = reset_emulator_picker(adb, args.serial)
        else:
            adb("push", str(args.iso.resolve()), "/sdcard/Download/game.iso", timeout=300)
        summary["provider_step"] = "first-launch"
        provider_log = (private / "provider-live-log.txt").open("wb")
        provider_stream = subprocess.Popen(
            ["adb", "-s", args.serial, "logcat", "-v", "threadtime", "BoFixture:I", "BLACK:I", "*:W"],
            stdout=provider_log, stderr=subprocess.DEVNULL)
        # Do not wait inside ActivityManager: translated native startup can
        # outlast its launch wait. Screens and image-open evidence below remain
        # mandatory; command acceptance alone is never bootstrap success.
        launch_activity(adb, private, summary, args.package, activity,
                        fixture_serial=args.serial if args.iso_mode == "fixture-provider" else None)
        summary["provider_step"] = "settings"
        time.sleep(5)
        if args.iso_mode == "fixture-provider":
            # getExternalFilesDir must first be initialized by the real app.
            # No root/chmod: stop before ISO selection, create only an absent
            # settings file through normal ADB storage, then reload normally.
            adb("shell", "am", "force-stop", args.package)
            from fixture_settings import PAIRED_RENDER_PERCENT, enable_original_intro_skip
            enable_original_intro_skip(adb, args.serial, args.package, guest_look=args.guest_look,
                                       paired=args.paired_render)
            if args.paired_render:
                summary["fixture_render_percent"] = PAIRED_RENDER_PERCENT
            summary["guest_look_verified"] = args.guest_look
            summary["original_skip_intros_fixture_setting_verified"] = True
            summary["provider_step"] = "settings-relaunch"
            if args.paired_render:
                paired_launcher_settle(args.package, args.serial, adb, summary)
            launch_activity(adb, private, summary, args.package, activity)
            time.sleep(5)
        summary["provider_step"] = "picker-ui"
        xml = capture("01-launch")
        permission_packages = {"com.android.permissioncontroller",
                               "com.google.android.permissioncontroller"}
        picker_packages = {"com.android.documentsui", "com.google.android.documentsui"}
        provider_reopens = 0
        provider_recent_reset = False
        observe_picker(xml, picker_packages, summary)
        for step in range(16):
            if (args.iso_mode == "fixture-provider" and not summary["iso_filename_selected"]
                    and picker_document_visible(xml, picker_packages)):
                image_anchor = fixture_game_log(adb, args.serial, args.package)
            confirmation = immersive_confirmation_target(xml)
            imported = import_confirmation_target(xml, args.package)
            if args.iso_mode == "fixture-provider" and fixture_import_wait(
                    xml, args.package, args.serial, adb, summary):
                pass
            elif args.iso_mode == "fixture-provider" and fixture_launcher_wait(
                    xml, args.package, args.serial, adb, summary):
                if not summary.get("chooser_tap_attempted") and summary.get("fixture_launcher_wait_sent"):
                    launch_activity(adb, private, summary, args.package, activity)
            elif imported:
                adb("shell", "input", "touchscreen", "tap", *map(str, imported))
                summary["import_confirmation_dismissed"] = True
            elif confirmation:
                adb("shell", "input", "touchscreen", "tap", *map(str, confirmation))
                summary["system_immersive_confirmation_dismissed"] = True
            elif tap(xml, {"Allow", "While using the app", "السماح", "أثناء استخدام التطبيق"},
                   permission_packages):
                pass
            elif tap(xml, {"Start capture"}, {args.package}):
                # Owner-authorized diagnostic capture in a disposable VM;
                # exported raw game/probe logs remain encrypted.
                summary["diagnostic_capture_requested"] = True
            elif args.iso_mode == "app-external":
                break
            elif tap(xml, {"game.iso"}, picker_packages):
                summary["iso_filename_selected"] = True
                time.sleep(1)
                after_tap = capture(f"02-file-tap-{step:02d}")
                if picker_document_visible(after_tap, picker_packages):
                    # DocumentsUI may focus a document before activating it.
                    # Never send ENTER after it has returned to the game.
                    if args.iso_mode == "fixture-provider":
                        response = adb("shell", "am", "instrument", "-w", "-r",
                                       "org.bocoop.black.fixture.ui/org.bocoop.black.fixture.FixtureUiInstrumentation",
                                       timeout=60, check=False)
                        (private / f"document-input-{step:02d}.txt").write_bytes(response)
                        summary["picker_ui_instrumentation_attempted"] = True
                    else:
                        adb("shell", "input", "keyevent", "KEYCODE_ENTER")
                        summary["picker_enter_activation_attempted"] = True
            elif (args.iso_mode == "fixture-provider" and provider_reopens >= 2
                  and not provider_recent_reset and drawer_entry_target(xml, picker_packages, "Recent")):
                target = drawer_entry_target(xml, picker_packages, "Recent")
                adb("shell", "input", "touchscreen", "tap", *map(str, target))
                provider_recent_reset = True
                summary["provider_root_reset_via_recent_attempted"] = True
            elif args.iso_mode == "fixture-provider" and provider_drawer_target(xml, picker_packages):
                target = provider_drawer_target(xml, picker_packages)
                adb("shell", "input", "touchscreen", "tap", *map(str, target))
            elif args.iso_mode == "fixture-provider" and tap(
                    xml, {"Show roots", "Show navigation drawer"}, picker_packages):
                provider_reopens += 1
                if provider_reopens > (3 if provider_recent_reset else 2):
                    summary["provider_empty_root_recovery_exhausted"] = True
                    break
            elif tap(xml, {"Downloads", "التنزيلات", "الملفات التي تم تنزيلها"},
                     picker_packages):
                pass
            elif args.iso_mode == "fixture-provider" and fixture_chooser(
                    xml, args.package, args.serial, adb, summary):
                pass
            elif tap(xml, {"Choose ISO", "Select ISO", "Select game files", "Browse",
                           "Choose game files", "Open", "اختيار ملف", "فتح"},
                     {args.package}):
                pass
            else:
                # A newly launched translated Activity may first expose only
                # an empty hierarchy, then Android's fullscreen confirmation.
                # Unknown UI is not import completion: wait without clicking,
                # bounded by this loop, until real image-open evidence exists.
                if native_image_read_observed([private / "provider-live-log.txt"]):
                    break
                summary["import_ui_wait_observations"] = summary.get("import_ui_wait_observations", 0) + 1
            time.sleep(3)
            xml = capture(f"02-import-{step:02d}")
            observe_picker(xml, picker_packages, summary)
        if args.smart_startup:
            policy = StartupPolicy()
            # Two translated engines can spend longer in original video
            # transitions. This extends observation only: StartupPolicy keeps
            # the same finite press budgets and refuses menus/modals.
            for step in range(24):
                xml = capture(f"startup-{step:02d}")
                image = private / f"startup-{step:02d}.png"
                try:
                    ocr = subprocess.run(
                        ["tesseract", str(image), "stdout", "-l", "eng+ara", "--psm", "11", "tsv"],
                        env=dict(os.environ, OMP_THREAD_LIMIT="1"),
                        capture_output=True, timeout=15, check=True)
                except (OSError, subprocess.TimeoutExpired, subprocess.CalledProcessError):
                    summary["startup_ocr_incomplete"] = True
                    break  # Keep observing the real engine; never tap without classification.
                (private / f"startup-{step:02d}.tsv").write_bytes(ocr.stdout)
                width, height = png_size(image.read_bytes())
                title, menu = screen_flags(ocr.stdout.decode(errors="replace"), width)
                nodes = list(ET.fromstring(xml).iter("node"))
                safe = (contains_package(xml, {args.package})
                        and not contains_package(xml, picker_packages | permission_packages)
                        and not any(n.get("resource-id") == "android:id/alertTitle" for n in nodes))
                try:
                    cinematic = cinematic_overlay(image)
                except (OSError, subprocess.TimeoutExpired, subprocess.CalledProcessError):
                    cinematic = False
                    summary["startup_cinematic_classifier_incomplete"] = True
                credit_ready = False
                if safe and not menu and not cinematic:
                    try:
                        credit_ready, credit_tsv = translator_credit(image)
                        (private / f"startup-{step:02d}-credit.tsv").write_bytes(credit_tsv)
                        title = title or credit_ready
                    except (OSError, subprocess.TimeoutExpired, subprocess.CalledProcessError):
                        summary["startup_credit_ocr_incomplete"] = True
                action = policy.action(time.monotonic(), title=title, menu=menu, safe=safe,
                                       cinematic=cinematic, credit_ready=credit_ready)
                if menu and safe:
                    summary["original_menu_ocr_observed_not_gameplay"] = True
                    if args.open_first_mission:
                        target = first_mission_target(ocr.stdout.decode(errors="replace"))
                        if target:
                            x, y = map(str, target)
                            adb("shell", "input", "touchscreen", "swipe", x, y, x, y, "400")
                            summary["first_mission_menu_item_pressed_not_loaded"] = True
                if action:
                    # A stationary 400ms press spans slow translated frames;
                    # no coordinate motion, repeats or original memory writes.
                    command = startup_press(action, policy.title_attempts, width, height)
                    adb("shell", "input", *command)
                    if command[0] == "gamepad" and action == "title_tap":
                        summary["title_controller_confirm_attempted"] = True
                    summary.setdefault("startup_actions", []).append(action)
                    summary.setdefault("startup_action_observations", []).append({
                        "frame": step, "action": action, "monotonic_seconds": round(time.monotonic(), 3),
                        "title": title, "cinematic": cinematic, "menu": menu})
                if policy.done:
                    if safe and not menu:
                        # Exhausted input budget means observe only, not that
                        # the pending original cinematic/menu transition ended.
                        time.sleep(3)
                        continue
                    if (menu and safe and args.open_first_mission
                            and not summary.get("first_mission_menu_item_pressed_not_loaded")):
                        # Menu chrome can precede its animated labels. Observe,
                        # do not press until the exact mission phrase is present.
                        time.sleep(3)
                        continue
                    break
                time.sleep(3)
        if summary.get("first_mission_menu_item_pressed_not_loaded"):
            for step in range(6):
                time.sleep(3)
                xml = capture(f"mission-setup-{step:02d}")
                if (not contains_package(xml, {args.package})
                        or any(n.get("resource-id") == "android:id/alertTitle"
                               for n in ET.fromstring(xml).iter("node"))):
                    break
                image = private / f"mission-setup-{step:02d}.png"
                try:
                    ocr = subprocess.run(
                        ["tesseract", str(image), "stdout", "-l", "eng+ara", "--psm", "11", "tsv"],
                        env=dict(os.environ, OMP_THREAD_LIMIT="1"),
                        capture_output=True, timeout=15, check=True)
                except (OSError, subprocess.TimeoutExpired, subprocess.CalledProcessError):
                    summary["difficulty_ocr_incomplete"] = True
                    break
                (private / f"mission-setup-{step:02d}.tsv").write_bytes(ocr.stdout)
                target = normal_difficulty_target(ocr.stdout.decode(errors="replace"))
                if target:
                    x, y = map(str, target)
                    adb("shell", "input", "touchscreen", "swipe", x, y, x, y, "400")
                    summary["normal_difficulty_pressed_not_mission_loaded"] = True
                    break
        if summary.get("normal_difficulty_pressed_not_mission_loaded"):
            intro = StartupPolicy()
            for step in range(12):
                time.sleep(3)
                xml = capture(f"mission-intro-{step:02d}")
                safe = (contains_package(xml, {args.package})
                        and not any(n.get("resource-id") == "android:id/alertTitle"
                                    for n in ET.fromstring(xml).iter("node")))
                try:
                    video = cinematic_overlay(private / f"mission-intro-{step:02d}.png")
                except (OSError, subprocess.TimeoutExpired, subprocess.CalledProcessError):
                    summary["mission_intro_classifier_incomplete"] = True
                    break
                action = intro.action(time.monotonic(), title=False, menu=False, safe=safe, cinematic=video)
                if action:
                    width, height = png_size((private / f"mission-intro-{step:02d}.png").read_bytes())
                    x, y = str(int(width * .7)), str(int(height * .45))
                    adb("shell", "input", "touchscreen", "swipe", x, y, x, y, "400")
                    summary.setdefault("mission_intro_skip_attempts_not_loaded", []).append(step)
                if intro.total_skips >= 2 or not safe:
                    break
        menu_only = args.stop_at_menu and summary.get("original_menu_ocr_observed_not_gameplay", False)
        recording = subprocess.Popen(
            ["adb", "-s", args.serial, "shell", "screenrecord", "--time-limit", "1" if menu_only else "60",
             "/sdcard/bo-visual.mp4"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for step in range(0 if menu_only else 8):
            if step == 4:
                recording.wait(timeout=15)
                recording = subprocess.Popen(
                    ["adb", "-s", args.serial, "shell", "screenrecord", "--time-limit", "60",
                     "/sdcard/bo-visual-late.mp4"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            time.sleep(30)
            xml = capture(f"03-runtime-{step:02d}")
            imported = import_confirmation_target(xml, args.package)
            if imported:
                adb("shell", "input", "touchscreen", "tap", *map(str, imported))
                summary["import_confirmation_dismissed"] = True
            if tap(xml, {"Start capture"}, {args.package}):
                summary["diagnostic_capture_requested"] = True
            elif step == 2 and args.frontend_confirm and not args.smart_startup:
                nodes = list(ET.fromstring(xml).iter("node"))
                if (contains_package(xml, {args.package})
                        and not contains_package(xml, picker_packages | permission_packages)
                        and not any(n.get("resource-id") == "android:id/alertTitle" for n in nodes)):
                    adb("shell", "input", "keyboard", "keyevent", "KEYCODE_ENTER")
                    summary["single_frontend_confirm_sent_not_mission_proof"] = True
        recording.wait(timeout=15)
        recording = None
        adb("pull", "/sdcard/bo-visual.mp4", str(private / "runtime.mp4"), check=False)
        adb("pull", "/sdcard/bo-visual-late.mp4", str(private / "runtime-late.mp4"), check=False)
        summary["app_process_present"] = bool(adb("shell", "pidof", args.package, check=False).strip())
        summary["picker_still_visible"] = contains_package(xml, picker_packages)
        if summary["picker_still_visible"]:
            summary["failure_stage"] = "picker_still_visible"
            raise RuntimeError("Picker did not return to application")
    except Exception as error:
        summary["error"] = type(error).__name__
    finally:
        if provider_stream is not None:
            provider_stream.terminate()
            provider_stream.wait(timeout=10)
        if provider_log is not None:
            provider_log.close()
        if args.iso_mode == "fixture-provider":
            try:
                (private / "provider-final-file.txt").write_bytes(
                    adb("shell", "run-as", "org.bocoop.black.fixture",
                        "ls", "-lZ", "files/game.iso", check=False))
            except (OSError, subprocess.TimeoutExpired):
                summary["provider_final_diagnostic_incomplete"] = True
        if recording is not None:
            recording.terminate()
            recording.wait(timeout=10)
        for name, command in {
            "logcat.txt": ("logcat", "-d"),
            "crash.txt": ("logcat", "-d", "-b", "crash"),
            "anr.txt": ("shell", "dumpsys", "activity", "lastanr"),
            "input.txt": ("shell", "dumpsys", "input"),
        }.items():
            try:
                (private / name).write_bytes(adb(*command, check=False))
            except (OSError, subprocess.TimeoutExpired):
                summary["diagnostic_capture_incomplete"] = True
        try:
            adb("pull", "/sdcard/Download/Games/cl/black log/logs",
                str(private / "automatic-logs"), check=False)
        except (OSError, subprocess.TimeoutExpired):
            summary["automatic_log_pull_incomplete"] = True
        summary["native_image_opened"] = native_image_read_observed(
            [private / "logcat.txt", private / "provider-live-log.txt"])
        if (not summary["native_image_opened"] and image_anchor and not summary["error"]
                and summary["iso_filename_selected"] and summary.get("picker_observed")
                and summary.get("document_provider_copy_verified")
                and summary.get("app_process_present") and not summary.get("picker_still_visible", True)):
            current = fixture_game_log(adb, args.serial, args.package)
            summary["fixture_game_log_confirmed"] = fixture_image_appended(
                image_anchor, current, fixture_size)
            summary["native_image_opened"] = summary["fixture_game_log_confirmed"]
        summary["baseline_ready"] = bool(
            summary.get("app_process_present") and summary["native_image_opened"]
            and not summary.get("picker_still_visible", True) and not summary["error"])
        if not summary["baseline_ready"] and not summary["error"]:
            summary["error"] = "BaselineNotReady"
        summary["saf_import_verified"] = bool(
            args.iso_mode in ("saf", "fixture-provider") and summary["iso_filename_selected"]
            and summary["baseline_ready"])
        summary["saf_native_image_read_observed"] = bool(
            args.iso_mode in ("saf", "fixture-provider")
            and summary["iso_filename_selected"] and summary["native_image_opened"])
        args.summary.write_text(json.dumps(summary, indent=2) + "\n")
        print(json.dumps(summary))
    return 1 if summary["error"] else 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--guest-look", action="store_true")
    parser.add_argument("--paired-render", action="store_true")
    parser.add_argument("--serial", default="emulator-5554")
    parser.add_argument("--package", default="org.bocoop.black.roomnet")
    parser.add_argument("--iso-mode", choices=("saf", "app-external", "fixture-provider"), default="saf")
    parser.add_argument("--fixture-apk", type=Path)
    parser.add_argument("--frontend-confirm", action="store_true")
    parser.add_argument("--reduced-emulator-display", action="store_true")
    parser.add_argument("--emulator-density", type=int, choices=(120, 210), default=210)
    parser.add_argument("--smart-startup", action="store_true")
    parser.add_argument("--open-first-mission", action="store_true")
    parser.add_argument("--stop-at-menu", action="store_true")
    parser.add_argument("--emulator-root-fixture", action="store_true",
                        help="Explicitly allow adb root on disposable emulator only for data provisioning")
    for name in ("apk", "iso", "private", "summary"):
        parser.add_argument("--" + name, type=Path, required=True)
    raise SystemExit(run(parser.parse_args()))
