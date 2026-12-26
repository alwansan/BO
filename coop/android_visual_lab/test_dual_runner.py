# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from unittest.mock import patch
import xml.etree.ElementTree as ET
from dual_runner import capture_scene_snapshot, bootstrap_pair_serially, paired_world_contracts, phrase_target, replace_local_test_address, room_menu_back_key


class DualRunnerTests(unittest.TestCase):
    def test_repeated_world_gaps_only_in_their_own_motion_interval(self):
        from dual_runner import world_hints
        from scene_gap_summary import Snapshot, summarize_story_interval
        source = b"PAIR_HOST_WORLD_SOURCE_GAP_OVER_350MS"
        receipt = b"PAIR_GUEST_WORLD_RECEIVE_GAP_OVER_350MS"
        expiry = b"PAIR_GUEST_WORLD_REPEAT_EXPIRY"
        def capture(role, events):
            # Independent device clocks; compare ordered journal deltas only.
            clock = 1795000000000 if role == "host" else 1795000200000
            rows = tuple(str(clock + 2000*i).encode() + b" " + event
                         for i, event in enumerate(events))
            return Snapshot(role, (), rows)
        histories = {"host": [source], "guest": [receipt, expiry]}
        for has_source, has_receipt in ((False, False), (True, False),
                                        (False, True), (True, True), (False, False)):
            delta = {}
            for role, events in histories.items():
                before = capture(role, events)
                if role == "host" and has_source:
                    events.append(source)
                if role == "guest":
                    if has_receipt:
                        events.append(receipt)
                    events.extend([expiry, expiry])
                result = summarize_story_interval(before, capture(role, events), role)
                self.assertFalse(result["pairedCommitOrder"])
                delta[role] = result["diagnostics"]
            self.assertEqual(world_hints(delta), {
                "host": ["host-world-source-gap-over-350ms"] if has_source else [],
                "guest": (["guest-world-receive-gap-over-350ms"] if has_receipt else [])
                         + ["guest-world-repeat-expiry"]})

    def test_fixture_memory_is_bounded_and_optional(self):
        from dual_runner import fixture_memory
        from unittest.mock import Mock
        device = Mock()
        data = b"MemTotal:  2930000 kB\r\nprivate\nMemAvailable:  600000 kB\n"
        device.adb.return_value = data
        self.assertEqual(fixture_memory(device), {"total_256mib": 11, "available_256mib": 2})
        device.adb.assert_called_once_with("shell", "cat", "/proc/meminfo")
        for bad in (data * 2, b"", data.replace(b"600000", b"3100000"),
                    data.replace(b"kB", b"B"), data + b"x"*16384):
            device.adb.return_value = bad
            self.assertEqual(fixture_memory(device), "unavailable")
        device.adb.side_effect = RuntimeError("private")
        self.assertEqual(fixture_memory(device), "unavailable")

    def test_pre_start_installed_pair_verification(self):
        import hashlib
        from pathlib import Path
        import tempfile
        from unittest.mock import Mock
        from dual_runner import verify_installed_pair
        package = "org.bocoop.black.roomnet"
        digest = hashlib.sha256(b"test").hexdigest().encode()
        path = b"/data/app/~~A_B==/org.bocoop.black.roomnet-x_y-Z==/base.apk"
        listing = b"package:"+path+b"\r\n"
        result = digest+b"  "+path+b"\n"
        def device(serial, rows=listing, output=result):
            mock = Mock(serial=serial, package=package)
            mock.adb.side_effect = [rows, output]
            return mock
        with tempfile.TemporaryDirectory() as tmp:
            apk = Path(tmp)/"test.apk"
            apk.write_bytes(b"test")
            verify_installed_pair(device("a"), device("b"), apk)
            for guest in (device("a"), device("b", listing*2), device("b", b""),
                          device("b", listing.replace(b"~~A", b";cmd")),
                          device("b", listing.replace(b"roomnet", b"other")),
                          device("b", output=result.replace(digest, b"0"*64)),
                          device("b", output=result+result), device("b", output=b"")):
                with self.assertRaises(RuntimeError):
                    verify_installed_pair(device("a"), guest, apk)

    def test_control_wait_is_read_only_bounded_and_rechecks_both_journals(self):
        from dual_runner import wait_for_control
        from unittest.mock import Mock
        ok = dict(status="observed", firstUnobserved=None, pairedCommitOrder=True,
                  furthestChecklistEvidence="commit", diagnostics=["control-scripted", "control-no-source"])
        pad = dict(ok, padAfterPrepare=True)
        waiting = dict(host=ok, guest=pad)
        from scene_gap_summary import STORY_STEPS
        ready = {role: dict(pad, observedChecklist=[name for name, _ in STORY_STEPS[role]])
                 for role in ("host", "guest")}
        host_only = dict(host=pad, guest=ok)
        revoked = dict(host=pad, guest=dict(ok, diagnostics=["local-scene-revoked"]))
        for start, later, samples, result in (
                (ready, revoked, 0, "both-pads-observed"),
                (waiting, ready, 1, "both-pads-observed"),
                (waiting, revoked, 1, "journal-blocked"),
                (revoked, ready, 0, "journal-blocked"),
                (host_only, ready, 1, "both-pads-observed"),
                (host_only, host_only, 24, "no-guest-pad-observed"),
                (waiting, host_only, 24, "no-guest-pad-observed"),
                (dict(host=ok, guest=ok), dict(host=ok, guest=ok), 24, "neither-pad-observed"),
                (waiting, waiting, 24, "no-host-pad-observed")):
            gate, devices = {}, (Mock(), Mock())
            with patch("dual_runner.time.sleep"), patch("dual_runner.time.monotonic", return_value=0), \
                 patch("dual_runner.capture_scene_snapshot") as capture, \
                 patch("dual_runner.summarize_story_pair", return_value=later):
                self.assertEqual(wait_for_control(devices, (None, None), start, gate),
                                 result == "both-pads-observed")
            self.assertEqual(gate["control_wait"], {"samples": samples, "result": result})
            self.assertEqual(gate.get("order_at_control"),
                             {"host": True, "guest": True} if result == "both-pads-observed" else None)
            self.assertEqual(capture.call_count, samples*2)
            for device in devices:
                self.assertFalse(device.mock_calls)

    def test_host_start_requires_current_pair_and_exact_button(self):
        from dual_runner import host_start_target
        status = ('<node package="app" class="android.widget.TextView" '
                  'text="STATE: HOSTING&#10;اللاعبون المتصلون: 2/4"/>')
        button = ('<node package="app" class="android.widget.Button" enabled="true" '
                  'text="START • المرحلة الأولى — 2 إلى 4 لاعبين" bounds="[10,20][90,60]"/>')
        decoy = button.replace("Button", "TextView").replace("[10,20]", "[0,0]")
        def target(nodes, panel=status):
            return host_start_target(f"<root>{panel}{decoy}{nodes}</root>", "app")
        self.assertEqual(target(button), (50, 40))
        for bad in ("", button*2, button.replace("true", "false"), button.replace("app", "other"),
                    button.replace("START •", "START:"), button.replace("90,60", "0,0"),
                    button+'<node resource-id="android:id/alertTitle"/>'):
            self.assertIsNone(target(bad))
        for panel in ("", status*2, status.replace("2/4", "1/4"), status.replace("HOSTING", "JOINED")):
            self.assertIsNone(target(button, panel))

    def test_discovery_requires_unique_default_enabled_room(self):
        from dual_runner import discovered_room
        label = "Player · BLACK LAN · 1/4 — انضمام"
        row = f'<node package="app" class="android.widget.Button" enabled="true" text="{label}"/>'
        self.assertEqual(discovered_room(row, "app"), label)
        for xml in (row.replace("true", "false"), row.replace("1/4", "2/4"),
                    row.replace("BLACK LAN", "Other"), row.replace("app", "other")):
            self.assertIsNone(discovered_room(xml, "app"))
        with self.assertRaises(RuntimeError):
            discovered_room("<root>" + row * 2 + "</root>", "app")
        with self.assertRaises(RuntimeError):
            discovered_room('<node resource-id="android:id/alertTitle"/>', "app")

    def test_join_confirmation_requires_both_status_panels_and_bounds_retry(self):
        from dual_runner import confirm_pair, lobby_status
        from unittest.mock import Mock
        label = "Private · BLACK LAN · 1/4 — انضمام"
        row = f'<node package="app" class="android.widget.Button" enabled="true" text="{label}"/>'
        def panel(phase, count=None, button=""):
            roster = f"&#10;اللاعبون المتصلون: {count}/4" if count else ""
            return f'<root><node package="app" class="android.widget.TextView" text="STATE: {phase}{roster}"/>{button}</root>'
        idle = panel("IDLE", button=row)
        joined = panel("JOINED", 2)
        self.assertEqual(lobby_status(row.replace("Private", "JOINED 2/4"), "app"), ("unknown", None))
        self.assertEqual(lobby_status(joined, "other"), ("unknown", None))
        self.assertEqual(lobby_status(joined.replace("JOINED", "JOINEDX"), "app")[0], "unknown")
        for initial, host_count, retry in (("IDLE", 1, True), ("IDLE", 2, False),
                                           ("CONNECTING", 1, False), ("ERROR", 1, False)):
            host, guest = Mock(package="app"), Mock(package="app")
            guest.xml_press.return_value = True
            guest.capture.side_effect = [(None, panel(initial, button=row)), (None, idle),
                                         (None, idle), (None, idle), (None, joined)]
            host.capture.side_effect = [(None, panel("HOSTING", host_count)), (None, panel("HOSTING", 2))]
            summary = {}
            with patch("dual_runner.time.sleep"):
                confirm_pair(host, guest, label, summary)
            self.assertEqual(guest.xml_press.call_count, int(retry))
            self.assertEqual(summary["join_check"]["host_count"], 2)
            self.assertNotIn("Private", str(summary))
        for phase, step in (("CONNECTING", "guest-join-confirm"), ("JOINED", "host-roster-confirm")):
            host, guest = Mock(package="app"), Mock(package="app")
            guest.capture.return_value = (None, panel(phase, 2))
            host.capture.return_value = (None, panel("HOSTING", 1, row.replace("1/4", "2/4")))
            summary = {}
            with patch("dual_runner.time.sleep"), self.assertRaises(RuntimeError):
                confirm_pair(host, guest, label, summary)
            self.assertEqual(summary["pair_step"], step)
            guest.xml_press.assert_not_called()

    def test_discovery_route_hints_are_private_bounded_and_scoped(self):
        from dual_runner import discovery_routes
        from scene_gap_summary import Snapshot
        def snap(*codes, pid=b"1"):
            return Snapshot((pid, b"5", b"boot"), (), tuple(b"1795000000000 "+c for c in codes))
        first, changed = b"JOIN_ROUTE_MULTIPLE", b"JOIN_ROUTE_CHANGED"
        start = snap(b"ROOM_IDLE")
        request = b"JOIN_REQUEST"
        self.assertEqual(discovery_routes(start, snap(b"ROOM_IDLE", first, request, b"ROOM_ERROR", changed, request)),
                         ["multiple", "changed"])
        self.assertEqual(discovery_routes(start, snap(b"ROOM_IDLE", b"JOIN_ROUTE_SINGLE", request,
                                                     b"JOIN_ROUTE_REPEATED", request)),
                         ["single", "repeated"])
        self.assertEqual(discovery_routes(start, snap(b"ROOM_IDLE", first, b"ROOM_CONNECTING", request)),
                         ["multiple"])
        for end in (None, snap(first, request), snap(b"ROOM_IDLE", first, request, pid=b"2"),
                    snap(b"ROOM_IDLE", first, request, b"JOIN_ROUTE_PRIVATE", request),
                    snap(b"ROOM_IDLE", first, request, changed, request, changed, request),
                    snap(b"ROOM_IDLE", first, request, b"ROOM_LOG_EVENTS_DROPPED"),
                    snap(b"ROOM_IDLE", first, request, b"APP_ACTIVITY_STARTED"),
                    snap(b"ROOM_IDLE", first, request, changed),
                    snap(b"ROOM_IDLE", first, request, first, request),
                    snap(b"ROOM_IDLE", changed, request),
                    snap(b"ROOM_IDLE", first, changed, request),
                    snap(b"ROOM_IDLE", first, request, request)):
            self.assertEqual(discovery_routes(start, end), [])

    def test_discovery_network_retry_is_single_and_scoped(self):
        from dual_runner import confirm_pair, join_failure
        from unittest.mock import Mock
        label = "Private · BLACK LAN · 1/4 — انضمام"
        def panel(status):
            return (None, f'<root><node package="app" class="android.widget.TextView" text="STATE: {status}"/>'
                    f'<node package="app" class="android.widget.Button" enabled="true" text="{label}"/></root>')
        timeout = panel("ERROR&#10;Network timeout: check Wi-Fi and access-point isolation")
        joined = panel("JOINED&#10;اللاعبون المتصلون: 2/4")
        hosting = panel("HOSTING&#10;اللاعبون المتصلون: 1/4")
        full = panel("HOSTING&#10;اللاعبون المتصلون: 2/4")
        self.assertEqual(join_failure(timeout[1], "other"), "unknown")
        for error, roster, retries in ((timeout, hosting, 1), (timeout, full, 0),
                (panel("ERROR&#10;Room is full"), hosting, 0),
                (panel("ERROR&#10;Automatic connection failed; check that both phones use the same game build"), hosting, 0),
                (panel("ERROR&#10;Private"), hosting, 0)):
            host, guest = Mock(package="app"), Mock(package="app")
            guest.capture.side_effect = [error]*6 + [joined]
            host.capture.side_effect = [roster, full]
            guest.xml_press.return_value = True
            summary = {}
            with patch("dual_runner.time.sleep"), patch("dual_runner.time.monotonic", side_effect=[1, 4, 7]):
                confirm_pair(host, guest, label, summary)
            self.assertEqual(guest.xml_press.call_count, retries)
            self.assertNotIn("Private", str(summary))
            self.assertNotIn("Wi-Fi", str(summary))

    def test_gap_collector_uses_checked_role_specific_adb(self):
        class Device:
            serial = "synthetic-guest"
            package = "test.app"
        def capture(read, package, *, include_room_journal=False, diagnostic=None):
            self.assertIsNone(diagnostic)
            self.assertEqual(package, "test.app")
            self.assertTrue(include_room_journal)
            return read("shell", "pidof", package)
        with patch("dual_runner.capture_snapshot", side_effect=capture), \
             patch("dual_runner.subprocess.check_output", return_value=b"123") as adb:
            self.assertEqual(capture_scene_snapshot(Device()), b"123")
            adb.assert_called_once()
            self.assertEqual(adb.call_args.args[0], ["adb", "-s", "synthetic-guest", "shell", "pidof", "test.app"])
            self.assertEqual(adb.call_args.kwargs["timeout"], 10)

    def test_room_navigation_backs_only_from_exact_original_difficulty_page(self):
        text = "text\tconf\tleft\ttop\twidth\theight\nاختيار\t90\t1\t1\t10\t10\nمستوى\t90\t12\t1\t10\t10\nالصعوبة\t90\t24\t1\t10\t10\nعادي\t90\t40\t50\t20\t10\n"
        self.assertEqual(room_menu_back_key(text),
                         ("gamepad", "keyevent", "--longpress", "KEYCODE_BUTTON_B"))
        self.assertIsNone(room_menu_back_key(text.replace("الصعوبة", "المهمة")))
        self.assertIsNone(room_menu_back_key(""))
    def test_host_room_is_created_before_home_pause_and_guest_boot(self):
        calls = []
        class Device:
            package = "test.app"
            def __init__(self, name):
                self.name = name
            def adb(self, *args):
                calls.append((self.name, args))
        def bootstrap(device):
            calls.append(device.name)
            return device.name
        bootstrap_pair_serially(Device("host"), Device("guest"), bootstrap,
                                lambda: calls.append("host-room-HOSTING"))
        self.assertEqual(calls[:2], ["host", "host-room-HOSTING"])
        self.assertEqual(calls[2][1][-1], "KEYCODE_HOME")
        self.assertEqual(calls[3], "guest")
    def test_serial_boot_pauses_host_without_destroying_or_rebooting_it(self):
        calls = []
        class Device:
            package = "test.app"
            def __init__(self, name):
                self.name = name
            def adb(self, *args):
                calls.append((self.name, args))
        def bootstrap(device):
            calls.append((device.name, "bootstrap"))
            return device.name
        self.assertEqual(bootstrap_pair_serially(Device("host"), Device("guest"), bootstrap),
                         ["host", "guest"])
        self.assertEqual(calls[0], ("host", "bootstrap"))
        self.assertEqual(calls[1], ("host", ("shell", "input", "keyevent", "KEYCODE_HOME")))
        self.assertEqual(calls[2], ("guest", "bootstrap"))
        self.assertEqual(calls[3][1][:4], ("shell", "am", "start", "-n"))
    def test_local_join_address_replaces_existing_default_before_typing(self):
        class Device:
            package = "test.app"
            def __init__(self):
                self.calls = []
            def press(self, target):
                self.calls.append(("press", target))
            def adb(self, *args):
                self.calls.append(args)
        device = Device()
        field = ET.fromstring('<node package="test.app" text="192.168.1.10" bounds="[10,20][50,60]"/>')
        replace_local_test_address(device, field)
        self.assertEqual(device.calls[-1], ("shell", "input", "text", "127.0.0.1"))
        self.assertEqual(device.calls[-2],
                         ("shell", "input", "keyevent", *(["KEYCODE_DEL"] * 12)))
        self.assertEqual(device.calls[1][-1], "KEYCODE_MOVE_END")
    def test_connected_committed_pair_is_not_shared_world(self):
        report = paired_world_contracts(
            "1795000000000 ROOM_HOSTING\n1795000000001 STORY_HOST_COMMITTED\n",
            "1795000000000 ROOM_JOINED\n1795000000001 STORY_GUEST_COMMITTED\n")
        self.assertEqual(report["status"], "not_ready")
        self.assertTrue(report["missing_host_contracts"])
        self.assertTrue(report["missing_guest_contracts"])
        self.assertEqual(report["scope"], "log_contract_preflight_only_not_runtime_proof")

    def test_missing_event_capture_does_not_accept_pair(self):
        report = paired_world_contracts("", "cat: file missing")
        self.assertEqual(report["status"], "not_ready")
    def test_phrase_requires_same_line_and_exact_words(self):
        text = "text\tconf\tblock_num\tpar_num\tline_num\tleft\ttop\twidth\theight\nHOST\t90\t1\t1\t1\t10\t20\t30\t10\nROOM\t90\t1\t1\t1\t45\t20\t30\t10\n"
        self.assertEqual(phrase_target(text, "HOST ROOM"), (42, 25))
        self.assertIsNone(phrase_target(text, "JOIN ROOM"))
        self.assertIsNone(phrase_target(text.replace("ROOM\t90\t1\t1\t1", "ROOM\t90\t1\t1\t2"), "HOST ROOM"))


class MotionTests(unittest.TestCase):
    def test_each_role_requires_current_complete_commit(self):
        from dual_runner import motion_allowed
        ok = dict(status="observed", pairedCommitOrder=True, firstUnobserved=None, furthestChecklistEvidence="commit", diagnostics=[])
        pair = dict(host=ok, guest=ok)
        self.assertTrue(motion_allowed(pair))
        for role in pair:
            for change in [dict(status="reset_or_multiple_attempts"), dict(firstUnobserved="peer-ready"),
                           dict(furthestChecklistEvidence="prepare"), dict(diagnostics=["local-scene-revoked"])]:
                self.assertFalse(motion_allowed({**pair, role: {**ok, **change}}))

    def test_stick_only_on_game_surface(self):
        from dual_runner import stick_command
        xml = '<root><node package="app" class="android.view.SurfaceView"/></root>'
        for direction in (-1, 1):
            cmd = stick_command(xml, "app", 1280, 720, direction)
            self.assertEqual(cmd[3], "swipe")
            self.assertEqual(cmd[6], cmd[4])
            self.assertGreater((int(cmd[5])-int(cmd[7])) * direction, 0)
            self.assertTrue(0 < int(cmd[7]) < 720)
        for bad in (xml.replace("app", "other"), xml.replace("</root>", '<node class="android.widget.Button"/></root>')):
            self.assertIsNone(stick_command(bad, "app", 1280, 720, 1))
        self.assertIsNone(stick_command(xml, "app", 720, 1280, 1))

    def test_passive_peer_stays_idle_and_reset_blocks_second_gesture(self):
        from dual_runner import attempt_motion
        from unittest.mock import Mock
        surface = '<node package="app" class="android.view.SurfaceView"/>'
        ok = dict(status="observed", pairedCommitOrder=True, firstUnobserved=None, furthestChecklistEvidence="commit")
        committed = dict(host=ok, guest=ok)
        for second, expected in [(committed, ["host", "guest"]), ({}, ["host"])]:
            devices = (Mock(package="app"), Mock(package="app"))
            for d in devices:
                d.capture.return_value = (Mock(), surface)
            sent, hints = [], {}
            with patch("dual_runner.capture_scene_snapshot"), patch("dual_runner.png_size", return_value=(1280,720)), \
                 patch("dual_runner.measure_capture", return_value=None), \
                 patch("dual_runner.action_interval", return_value={"host": [], "guest": []}), \
                 patch("dual_runner.summarize_story_pair", side_effect=[committed, second]):
                attempt_motion(devices, [None, None], sent, hints)
            self.assertEqual(sent, expected)
            self.assertEqual(list(hints), expected)
            self.assertEqual(devices[0].adb.call_count, 1)
            self.assertEqual(devices[1].adb.call_count, len(expected)-1)
            for device in devices[:len(expected)]:
                swipe = device.adb.call_args.args
                self.assertEqual(swipe[4:], ("320", "504", "320", "634", "4000"))
            self.assertFalse(hints["host"]["passive_view_shift"])

    def test_guest_positioning_excludes_host_and_stops_on_revocation(self):
        from dual_runner import position_guest
        from unittest.mock import Mock
        for stop in range(8):
            devices = (Mock(package="app"), Mock(package="app"))
            for device in devices:
                device.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            report = {}
            with patch("dual_runner.turn_view_hint", return_value="changed-samples"), \
                 patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", return_value=None), \
                 patch("dual_runner.capture_scene_snapshot") as snapshot, \
                 patch("dual_runner.summarize_story_pair"), patch("dual_runner.motion_allowed", return_value=True), \
                 patch("dual_runner.action_interval", side_effect=[{"guest": []}]*(2*stop) + [None]):
                self.assertEqual(position_guest(devices, [None, None], report), stop == 7)
            devices[0].adb.assert_not_called()
            calls = devices[1].adb.call_args_list
            self.assertEqual(len(calls), min(stop+1, 7))
            self.assertEqual(snapshot.call_count, 4*len(calls))
            self.assertEqual(list(report["clip_before"]), report["sent"])
            self.assertEqual(calls[0].args[-1], "9000")
            self.assertLess(int(calls[0].args[7]), int(calls[0].args[5]))
            for call in calls[:4]:
                self.assertEqual(call.args[4:], ("240", "378", "240", "184", "9000"))
            for call in calls[4:]:
                self.assertEqual(call.args[4:], ("826", "130", "186", "130", "6000"))

    def test_sparse_host_projection_before_last_travel(self):
        from dual_runner import position_guest
        from unittest.mock import Mock
        def pair(count, *codes):
            return {role: {"diagnostics": list(codes), "clip_history": {"count": count,
                    "tail": ["vertical" if role == "host" else "behind"]*6}}
                    for role in ("host", "guest")}
        for resumed, expected in ((pair(71), 4), (pair(70), 3),
                                  (pair(71, "recent-clip-sample-inside"), 3), (None, 3)):
            devices = (Mock(package="app"), Mock(package="app"))
            for d in devices:
                d.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            report = {}
            with patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", return_value=None), \
                 patch("dual_runner.capture_scene_snapshot"), \
                 patch("dual_runner.motion_allowed", side_effect=lambda p: p is not None), \
                 patch("dual_runner.summarize_story_pair", side_effect=[
                     pair(63), pair(66), pair(69), pair(70), resumed, pair(73, "recent-guest-heading-150")]), \
                 patch("dual_runner.action_interval", return_value={"host": [], "guest": []}):
                self.assertEqual(position_guest(devices, [None, None], report), resumed is not None)
            self.assertTrue(report["forward4_recheck"])
            self.assertIn("recheck-forward4", report["pixels_before"])
            self.assertEqual(devices[1].adb.call_count, expected)
            self.assertEqual(len(set(report["sent"])), expected)
            devices[0].adb.assert_not_called()

    def test_guest_turn_stops_on_facing_or_large_change_without_pixel_credit(self):
        from dual_runner import position_guest
        from unittest.mock import Mock
        for hint in ("recent-pair-2m-guest-toward", "recent-pair-2m-both-toward", "recent-guest-heading-150"):
            devices = (Mock(package="app"), Mock(package="app"))
            for d in devices:
                d.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            pair = lambda code: {"host": {"diagnostics": []}, "guest": {"diagnostics": [code]}}
            report = {}
            with patch("dual_runner.turn_view_hint", return_value="changed-samples"), \
                 patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", return_value=None), \
                 patch("dual_runner.capture_scene_snapshot"), patch("dual_runner.motion_allowed", return_value=True), \
                 patch("dual_runner.summarize_story_pair", side_effect=[pair("recent-pair-4m"),
                       pair("recent-pair-2m-host-toward"), pair(hint)]), \
                 patch("dual_runner.action_interval", return_value={"guest": []}):
                self.assertTrue(position_guest(devices, [None, None], report))
            self.assertEqual(report["sent"], ["turn1"])
            self.assertEqual(report["heading_stopped_before"], "turn2")
            self.assertEqual(report["guest_turn_view"], {"turn1": "changed-samples"})
            self.assertNotIn("silhouette", str(report))
            devices[0].adb.assert_not_called()

    def test_preview298_guest_correction_requires_new_paired_samples(self):
        from dual_runner import position_guest
        from unittest.mock import Mock
        def pair(n, side="off-left", heading=True):
            return {role: {"diagnostics": ["recent-pair-4m"] +
                           (["recent-guest-heading-90"] if heading else []),
                           "clip_history": {"count": n, "tail": [label]*2}}
                    for role, label in (("host", "inside"), ("guest", side))}
        for fourth, fifth, expected in (
                (pair(108), pair(112), 5), (pair(108), pair(109), 4),
                (pair(103), None, 3), (pair(108, "inside"), None, 3),
                (pair(108, "off-right"), None, 3), (pair(108, heading=False), None, 3)):
            devices = (Mock(package="app"), Mock(package="app"))
            for d in devices:
                d.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            report = {}
            with patch("dual_runner.turn_view_hint", return_value="unknown"), \
                 patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", return_value=None), \
                 patch("dual_runner.capture_scene_snapshot", return_value=None), \
                 patch("dual_runner.motion_allowed", return_value=True), \
                 patch("dual_runner.summarize_story_pair", side_effect=[
                     pair(83), pair(90), pair(96), pair(102, "behind"), fourth, fifth]), \
                 patch("dual_runner.action_interval", return_value={
                     "host": ["recent-clip-sample-inside"], "guest": ["recent-clip-sample-off-left"]}):
                self.assertTrue(position_guest(devices, [None, None], report))
            self.assertEqual(devices[1].adb.call_count, expected)
            devices[0].adb.assert_not_called()
            self.assertEqual(list(report["gpu_windows"]), report["sent"])
            self.assertEqual(report["gpu_windows"]["turn3"]["guest"]["status"], "snapshot_unavailable")

    def test_delayed_left_after_turn_three_requires_uninterrupted_settle_window(self):
        from dual_runner import position_guest
        from unittest.mock import Mock
        def pair(n, tail):
            return {r: {"diagnostics": ["recent-pair-4m", "recent-guest-heading-90"],
                        "clip_history": {"count": n, "tail": labels}}
                    for r, labels in (("host", ["inside"]*6), ("guest", tail))}
        behind = {"host": ["recent-clip-sample-inside"], "guest": ["recent-clip-sample-behind"]}
        left = {"host": behind["host"], "guest": ["recent-clip-sample-off-left"]}
        for settled, expected, heading in ((left, 4, 90), (behind, 3, 90), (None, 3, 90),
                (dict(left, host=[]), 3, 90), (dict(left, guest=left["guest"]+behind["guest"]), 3, 90),
                (behind, 4, 30), (behind, 3, 0), (behind, 3, 150), (behind, 3, "mixed")):
            final = pair(92, ["behind"]*6 if settled == behind else ["behind"]*3+["off-left"]*3)
            for role in final:
                degrees = 30 if heading == "mixed" and role == "host" else heading
                final[role]["diagnostics"] = ["recent-guest-heading-" + str(degrees)]
            devices = (Mock(package="app"), Mock(package="app"))
            for d in devices:
                d.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            report = {}
            with patch("dual_runner.turn_view_hint", return_value="unknown"), \
                 patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", return_value=None), \
                 patch("dual_runner.capture_scene_snapshot", return_value=None), \
                 patch("dual_runner.motion_allowed", return_value=True), \
                 patch("dual_runner.summarize_story_pair", side_effect=[
                     pair(n, ["behind"]*6) for n in (73, 77, 82, 87)] +
                     [final]), \
                 patch("dual_runner.action_interval", side_effect=[
                     *([behind]*6), settled, {"guest": ["recent-clip-sample-inside"]}]):
                self.assertEqual(position_guest(devices, [None, None], report), settled is not None)
            self.assertEqual(report.get("continued_behind", []), ["turn4"] if heading == 30 else [])
            self.assertEqual(report.get("rear_turn4_ms"), 8000 if heading == 30 else None)
            self.assertEqual([call.args[-1] for call in devices[1].adb.call_args_list],
                             ["6000"]*3 + (["8000" if heading == 30 else "6000"] if expected == 4 else []))
            self.assertEqual(devices[1].adb.call_count, expected)
            devices[0].adb.assert_not_called()

    def test_327_rear_turn_four_keeps_both_heading_guards_for_turn_five(self):
        from dual_runner import position_guest
        from unittest.mock import Mock
        def pair(n, left=False, both=False):
            return {role: {"diagnostics": ["recent-pair-4m", "recent-guest-heading-30"] +
                           (["recent-guest-heading-90"] if left and (both or role == "host") else []),
                           "clip_history": {"count": n, "tail": [label]*6}}
                    for role, label in (("host", "inside"), ("guest", "off-left" if left else "behind"))}
        rear = {"host": ["recent-clip-sample-inside"], "guest": ["recent-clip-sample-behind"]}
        side = {"host": rear["host"], "guest": ["recent-clip-sample-off-left"]}
        for both in (False, True):
            devices = (Mock(package="app"), Mock(package="app"))
            for d in devices:
                d.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            report = {}
            with patch("dual_runner.turn_view_hint", return_value="unknown"), \
                 patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", return_value=None), \
                 patch("dual_runner.capture_scene_snapshot", return_value=None), \
                 patch("dual_runner.motion_allowed", return_value=True), \
                 patch("dual_runner.summarize_story_pair", side_effect=[
                     pair(n) for n in (73, 77, 82, 87, 92)] + [pair(99, True, both)]), \
                 patch("dual_runner.action_interval", side_effect=[rear]*7 + [side]*3):
                self.assertTrue(position_guest(devices, [None, None], report))
            self.assertEqual([c.args[-1] for c in devices[1].adb.call_args_list],
                             ["6000"]*3 + ["8000"] + (["6000"] if both else []))
            if not both:
                self.assertEqual(report["correction_stopped_before"], "turn5")
                self.assertEqual(report["correction_heading_90"], {"host": True, "guest": False})
            devices[0].adb.assert_not_called()

    def test_316_mixed_exit_needs_two_fresh_paired_left_samples(self):
        from dual_runner import position_guest
        from unittest.mock import Mock
        def pair(n, label):
            return {role: {"diagnostics": ["recent-pair-4m", "recent-guest-heading-90"],
                           "clip_history": {"count": n, "tail": [side]*6}}
                    for role, side in (("host", "inside"), ("guest", label))}
        for case in ("left", "single", "right", "behind", "mixed", "rollback", "missing-host"):
            devices = (Mock(package="app"), Mock(package="app"))
            for device in devices:
                device.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            def interval(before, start, end, *, clip_window=None):
                if start == [14, 15]:
                    if case == "rollback":
                        return None
                    label = {"right": "off-right", "behind": "behind"}.get(case, "off-left")
                    count = 1 if case == "single" else 4
                    if case != "missing-host":
                        clip_window["host"] = {"count": 3, "tail": ["inside"]*3}
                    clip_window["guest"] = {"count": count, "tail": [label]*count}
                    return {"host": ["recent-clip-sample-inside"], "guest": ["recent-clip-sample-"+label]
                            + (["recent-clip-sample-outside"] if case == "mixed" else [])}
                return {"host": ["recent-clip-sample-inside"], "guest": (
                    ["recent-clip-sample-outside", "recent-clip-sample-behind"] if end == [14, 15]
                    else ["recent-clip-sample-inside"])}
            report = {}
            with patch("dual_runner.turn_view_hint", return_value="unknown"), \
                 patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", return_value=None), \
                 patch("dual_runner.capture_scene_snapshot", side_effect=range(2, 20)), \
                 patch("dual_runner.record_gpu_interval"), patch("dual_runner.touch_look_interval"), \
                 patch("dual_runner.motion_allowed", return_value=True), \
                 patch("dual_runner.summarize_story_pair", side_effect=[
                     pair(n, "behind") for n in (80, 85, 90, 97)] + [pair(104, "off-left")]), \
                 patch("dual_runner.action_interval", side_effect=interval):
                self.assertEqual(position_guest(devices, [None, None], report), case != "rollback")
            self.assertEqual(devices[1].adb.call_count, 4 if case == "left" else 3, case)
            devices[0].adb.assert_not_called()

    def test_guest_travel_veto_does_not_count_as_motion(self):
        from dual_runner import position_guest
        from unittest.mock import Mock
        for role, hint in (("host", "recent-pair-4m"),
                           ("guest", "recent-clip-sample-inside")):
            devices = (Mock(package="app"), Mock(package="app"))
            for d in devices:
                d.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            empty = {r: {"diagnostics": []} for r in ("host", "guest")}
            veto = {**empty, role: {"diagnostics": [hint]}}
            report = {}
            with patch("dual_runner.turn_view_hint", return_value="changed-samples"), \
                 patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", return_value=None), \
                 patch("dual_runner.capture_scene_snapshot"), \
                 patch("dual_runner.summarize_story_pair", side_effect=[empty, veto, empty, empty, empty]), \
                 patch("dual_runner.motion_allowed", return_value=True), \
                 patch("dual_runner.action_interval", return_value={"guest": []}):
                self.assertTrue(position_guest(devices, [None, None], report))
            self.assertEqual(report["sent"], ["forward", "turn1", "turn2", "turn3"])
            self.assertEqual(report["travel_stopped_before"], "forward2")
            devices[0].adb.assert_not_called()
            self.assertEqual(devices[1].adb.call_count, 4)

    def test_positioning_stops_before_turning_past_exact_host_only(self):
        import json
        from dual_runner import position_guest
        from unittest.mock import Mock
        # Mock object IDs can contain the private coordinate sentinel by chance.
        progress = {role: {"diagnostics": [], "clip_history": {"count": 0, "tail": []}}
                    for role in ("host", "guest")}
        for mode, expected in (("both", 0), ("guest", 4), ("host", 7), ("near", 7)):
            devices = (Mock(package="app"), Mock(package="app"))
            for d in devices:
                d.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            def measure(image, viewer, evidence):
                if mode == "near":
                    evidence["near_idle_palette"] = "silhouette"
                    return None
                if mode in ("both", ("host", "guest")[viewer]):
                    evidence["idle_palette"] = "silhouette"
                    return (960, 540, 123, 456, {"private": 1})
                return None
            report = {}
            with patch("dual_runner.turn_view_hint", return_value="changed-samples"), \
                 patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", side_effect=measure), \
                 patch("dual_runner.capture_scene_snapshot", return_value=None), \
                 patch("dual_runner.summarize_story_pair", return_value=progress), \
                 patch("dual_runner.motion_allowed", return_value=True), \
                 patch("dual_runner.action_interval", return_value={"guest": []}):
                self.assertTrue(position_guest(devices, [None, None], report))
            self.assertEqual(devices[1].adb.call_count, expected)
            self.assertEqual(len(report["sent"]), expected)
            public = json.dumps(report, allow_nan=False)
            for sentinel in ("private", "123", "456"):
                self.assertNotIn(sentinel, public)
            self.assertEqual("positioning_stopped_before" in report, expected < 7)
            self.assertEqual(set(report["pixels_before"]["forward"]), {"host", "guest"})

    def test_motion_pair_overlaps_reads_and_preserves_roles(self):
        from dual_runner import capture_motion_pair
        from threading import Barrier, Event
        from unittest.mock import Mock
        host, guest = Mock(), Mock()
        both = Barrier(2, timeout=5)
        done = Event()
        def first(stage):
            both.wait()
            self.assertTrue(done.wait(5))
            return "host", stage
        def second(stage):
            both.wait()
            done.set()
            return "guest", stage
        host.capture.side_effect = first
        guest.capture.side_effect = second
        self.assertEqual(capture_motion_pair((host, guest), "after-host-move"),
                         (("host", "after-host-move"), ("guest", "after-host-move")))
        with self.assertRaises(ValueError):
            capture_motion_pair((host, host), "before-host-move")
        for d in (host, guest):
            d.capture.assert_called_once_with("after-host-move")

    def test_failed_pair_never_retries_or_moves(self):
        from dual_runner import attempt_motion
        from unittest.mock import Mock
        for failed in (0, 1):
            devices = (Mock(), Mock())
            devices[failed].capture.side_effect = RuntimeError("capture failed")
            with self.assertRaisesRegex(RuntimeError, "capture failed"):
                attempt_motion(devices, [None, None], [], {})
            for device in devices:
                device.capture.assert_called_once_with("before-host-move")
                device.adb.assert_not_called()

    def test_failed_endpoint_keeps_only_pre_input_present(self):
        from dual_runner import attempt_motion
        from unittest.mock import Mock, call
        for failed in (0, 1):
            devices = (Mock(), Mock())
            devices[failed].capture.side_effect = ValueError("Invalid screencap")
            attempts, pixels, trace = [], {}, {}
            pair = ([["h"], ["g"]], [], [3, 4])
            with patch("dual_runner.motion_baseline", return_value=pair), \
                 patch("dual_runner.pair_present_interval", side_effect=[11, 12]) as counts, \
                 patch("dual_runner.capture_scene_snapshot") as snapshot, \
                 self.assertRaisesRegex(ValueError, "Invalid screencap"):
                attempt_motion(devices, [0, 0], attempts, pixels, trace, checkpoint=[1, 2])
            self.assertEqual(counts.call_args_list, [call(1, 3), call(2, 4)])
            self.assertEqual(trace, {"blocked": "host-move-endpoint-unavailable",
                                     "baseline_present": {"host": {"host": 11, "guest": 12}}})
            self.assertEqual((attempts, pixels), (["host"], {}))
            snapshot.assert_not_called()
            devices[0].adb.assert_called_once_with("h")
            devices[1].adb.assert_not_called()
            for device in devices:
                device.capture.assert_called_once_with("after-host-move")

    def test_spacing_requires_fresh_unambiguous_clipping_and_both_headings(self):
        from dual_runner import space_after_turn
        from unittest.mock import Mock
        for case in ("vertical", "both-axes", "inside", "mixed", "single", "invalid",
                     "truncated", "visible", "heading", "host-out", "surface", "lost", "end-lost"):
            with self.subTest(case=case):
                devices = (Mock(), Mock())
                checkpoint, report = [1, 2], {"sent": ["turn5"]}
                labels = {"mixed": ["inside", "vertical"], "single": ["vertical"],
                          "both-axes": ["both-axes"]*2, "inside": ["inside"]*2}.get(case, ["vertical"]*2)
                def interval(before, start, end, *, clip_window):
                    if case == "lost" or (case == "end-lost" and end == [5, 6]):
                        return None
                    clip_window.update(host={"count": 2, "tail": [
                        "eye" if case == "host-out" else "inside"]*2},
                        guest={"status": "invalid"} if case == "invalid" else {
                            "count": 7 if case == "truncated" else len(labels), "tail": labels})
                    return {}
                progress = {r: {"clip_history": {"count": 9, "tail": labels if r=="guest" else ["inside"]*2},
                                "diagnostics": [] if case == "heading" and r == "guest"
                               else ["recent-guest-heading-90"]} for r in ("host", "guest")}
                with patch("dual_runner.capture_motion_pair", return_value=[(None, None)]*2), \
                     patch("dual_runner.game_stick", side_effect=[None if case=="surface" else ["h"], ["g"]]), \
                     patch("dual_runner.measure_capture", side_effect=[None, 1 if case=="visible" else None]), \
                     patch("dual_runner.capture_scene_snapshot", side_effect=[3, 4, 5, 6]), \
                     patch("dual_runner.action_interval", side_effect=interval), \
                     patch("dual_runner.summarize_story_pair", return_value=progress):
                    ok = space_after_turn(devices, [0, 0], report, checkpoint)
                self.assertEqual(ok, case not in ("surface", "lost", "end-lost"))
                devices[0].adb.assert_not_called()
                if case in ("vertical", "both-axes", "end-lost"):
                    devices[1].adb.assert_called_once_with("g")
                    self.assertEqual(checkpoint, [5, 6] if ok else [3, 4])
                else:
                    devices[1].adb.assert_not_called()
                    self.assertEqual(checkpoint, [3, 4] if ok else [1, 2])

    def test_spacing_clean_suffix_cannot_hide_invalid_episode(self):
        from dual_runner import space_after_turn
        from scene_gap_summary import Snapshot, STORY_STEPS
        from unittest.mock import Mock
        for role in ("host", "guest"):
            for fault in ("unknown", "overflow", "at-limit", "rollback"):
                with self.subTest(role=role, fault=fault):
                    before, checkpoint, start, end = [], [], [], []
                    for r in ("host", "guest"):
                        def snapshot(codes):
                            rows = tuple(str(1795000000000+i).encode()+b" "+c for i,c in enumerate(codes))
                            return Snapshot((r.encode(), b"5", b"boot"), (), rows)
                        codes = [b"ROOM_JOINED"]
                        before.append(snapshot(codes))
                        codes.extend(c for _, c in STORY_STEPS[r])
                        codes.append(b"PAIR_GUEST_HEADING_CHANGE_90")
                        if r == role:
                            if fault == "unknown":
                                codes.append(b"PAIR_CLIP_SAMPLE_INVALID")
                            else:
                                codes.extend([b"PAIR_CLIP_SAMPLE_INSIDE"]*(359 if fault=="overflow" else 358))
                        checkpoint.append(snapshot(codes))
                        sample = b"PAIR_CLIP_SAMPLE_INSIDE" if r=="host" else b"PAIR_CLIP_SAMPLE_VERTICAL"
                        start.append(snapshot(codes+[sample]*2))
                        end.append(snapshot(codes+[sample]*(1 if r==role and fault=="rollback" else 2)))
                    devices = (Mock(), Mock())
                    report = {"sent": ["turn5"]}
                    with patch("dual_runner.capture_motion_pair", return_value=[(None, None)]*2), \
                         patch("dual_runner.game_stick", side_effect=[["host"], ["guest"]]), \
                         patch("dual_runner.measure_capture", return_value=None), \
                         patch("dual_runner.capture_scene_snapshot", side_effect=start+end):
                        ok = space_after_turn(devices, before, report, checkpoint)
                    self.assertEqual(ok, fault != "rollback")
                    devices[0].adb.assert_not_called()
                    if fault in ("unknown", "overflow"):
                        devices[1].adb.assert_not_called()
                    else:
                        devices[1].adb.assert_called_once_with("guest")
                    if not ok:
                        self.assertEqual(report["blocked"], "spacing-end-journal")

    def test_motion_baseline_rechecks_pairs_before_input(self):
        from dual_runner import motion_baseline
        from unittest.mock import Mock
        for revoke, final in ((True, [3, 4]), (False, [3, 4]), (False, [None, 4])):
            devices = (Mock(), Mock())
            for device in devices:
                device.capture.return_value = ("private", None)
            poses = iter([1, None, None, 2]+final)
            reasons = iter(["private", "alignment", "split-legs", "head", "private", "private"])
            def measure(image, viewer, gate):
                pose = next(poses)
                gate["idle_palette"] = "silhouette" if pose else "shape-mismatch"
                gate["shape_rejection"] = next(reasons)
                gate["lower_alignment"] = "boots"
                return pose
            trace = {}
            with patch("dual_runner.measure_capture", side_effect=measure), \
                 patch("dual_runner.game_stick", return_value=["swipe"]), \
                 patch("dual_runner.capture_scene_snapshot", side_effect=range(6)), \
                 patch("dual_runner.summarize_story_pair"), patch("dual_runner.motion_allowed", return_value=True), \
                 patch("dual_runner.record_clip_checkpoint"), \
                 patch("dual_runner.action_interval", side_effect=[
                     {"guest": ["guest-world-expired-at-selection", "guest-world-repeat-expiry",
                                "guest-world-private"]},
                     None if revoke else {"host": ["host-queued-world-expired"]}, {}]) as check:
                pair = motion_baseline(devices, [0, 1], "host", trace, (-2, -1))
            windows = [{"host": [], "guest": ["guest-world-expired-at-selection",
                                              "guest-world-repeat-expiry"]},
                       {"host": ["host-queued-world-expired"], "guest": []}, {"host": [], "guest": []}]
            self.assertEqual(trace["baseline_world_hints"]["host"], windows[:1] if revoke else windows)
            rejected = [[None, "alignment-boots"], ["split-legs", None], [None, None]]
            self.assertEqual(trace["baseline_rejections"]["host"], rejected[:1] if revoke else rejected)
            self.assertEqual(check.call_args_list[1].args[1:], ((0, 1), (2, 3)))
            if revoke:
                self.assertIsNone(pair)
                self.assertEqual(trace["blocked"], "between-moves-journal-changed")
            else:
                self.assertEqual(pair[1:], (final, (4, 5)))
                self.assertEqual(len(trace["baseline_pairs"]["host"]), 3)
            for device in devices:
                device.adb.assert_not_called()
                self.assertEqual(device.capture.call_count, 2 if revoke else 3)

    def test_native_eye_windows_follow_each_viewer_across_retries_moves_and_settle(self):
        self.check_native_eye_windows([b"1", b"2", b"4", b"8"],
            [["eye-to-return"], ["post"], ["between-updates"], ["entry-to-eye"]])

    def test_grid_detail_survives_paired_capture_and_json_round_trip(self):
        self.check_native_eye_windows(
            [b"4_G0", b"4_G1", b"4_G2", b"4_G4", b"4_G8", b"4_G16", b"16_G0", b"5_G6"],
            [["between-updates", label] for label in (
                "grid-unresolved", "before-grid", "original-grid", "mod-callback",
                "after-mod", "grid-distributed")] + [["distributed"],
                ["eye-to-return", "between-updates", "original-grid", "mod-callback"]])

    def test_body_wait_windows_survive_pair_capture_and_json(self):
        prefix = ["between-updates", "mod-callback"]
        self.check_native_eye_windows(
            [b"4_G4_W0", b"4_G4_W1", b"4_G4_W2", b"4_G4_W4", b"4_G4_W7",
             b"4_G4_W8", b"4_G8_W0", b"16_G0_W0", b"4_G8_W32"],
            [prefix + ["wait-unresolved"], prefix + ["before-body-wait"],
             prefix + ["body-wait"], prefix + ["after-body-wait"],
             prefix + ["before-body-wait", "body-wait", "after-body-wait"],
             prefix + ["wait-distributed"], ["between-updates", "after-mod"],
             ["distributed"], ["between-updates","after-mod","body-deferred"]])

    def test_backend_present_subdivision(self):
        prefix = ["between-updates", "after-mod", "body-deferred"]
        self.check_native_eye_windows(
            [b"4_G8_W32_P0", b"4_G8_W32_P2", b"4_G8_W32_P5", b"4_G8_W32_P8",
             b"4_G4_W2_P0", b"16_G0_W0_P0", b"4_G8_W0_P2", b"4_G8_W32_P1", b"4_G8_W32_P4"],
            [prefix + ["present-unresolved"], prefix + ["backend-present"],
             prefix + ["before-present", "after-present"], prefix + ["present-distributed"],
             ["between-updates", "mod-callback", "body-wait"], ["distributed"],
             ["between-updates", "after-mod", "backend-present"],
             prefix + ["before-present"], prefix + ["after-present"]])

    def test_threaded_present_windows(self):
        prefix = ["between-updates", "after-mod", "body-deferred", "backend-present"]
        self.check_native_eye_windows(
            [b"4_G8_W32_P2_Q%d" % n for n in (0, 1, 2, 4, 8, 16, 32, 10, 31)],
            [prefix + labels for labels in (
                ["queue-unresolved"], ["before-submit"], ["batch-submit"], ["submit-to-wait"],
                ["prior-frame-wait"], ["after-frame-wait"], ["queue-distributed"],
                ["batch-submit", "prior-frame-wait"],
                ["before-submit", "batch-submit", "submit-to-wait", "prior-frame-wait", "after-frame-wait"])])

    def test_vulkan_wait_windows(self):
        prefix = ["between-updates", "after-mod", "body-deferred", "backend-present",
                  "prior-frame-wait", "prior-inner-present"]
        self.check_native_eye_windows(
            [b"4_G8_W32_P2_Q8_R4_V%d" % n for n in (0, 1, 2, 4, 8, 16, 32, 64, 128)],
            [prefix + [label] for label in ("vulkan-unresolved", "before-acquire", "acquire-image",
                "prepare-frame", "vulkan-submit", "submit-to-reset", "reset-frame", "after-reset",
                "vulkan-distributed")])

    def test_reset_frame_windows(self):
        prefix = ["between-updates", "after-mod", "body-deferred", "backend-present",
                  "prior-frame-wait", "prior-inner-present", "reset-frame"]
        parts = ["reset-wait-value", "reset-queries", "reset-cleanup", "reset-distributed"]
        self.check_native_eye_windows(
            [b"4_G8_W32_P2_Q8_R4_V%d" % (32 + 256*n) for n in range(1, 9)],
            [prefix + [p for i,p in enumerate(parts) if n & (1 << i)] for n in range(1, 9)])

    def test_wait_api_windows(self):
        prefix = ["between-updates", "after-mod", "body-deferred", "backend-present",
                  "prior-frame-wait", "prior-inner-present", "reset-frame", "reset-wait-value"]
        labels = ["before-wait-api", "wait-fence", "wait-timeline", "after-wait-api",
                  "wait-api-distributed", "no-wait-api"]
        self.check_native_eye_windows(
            [b"4_G8_W32_P2_Q8_R4_V%d" % (288 + (4096 << i)) for i in range(6)],
            [prefix + [label] for label in labels])

    def test_completion_windows(self):
        prefix = ["between-updates", "after-mod", "body-deferred", "backend-present",
                  "prior-frame-wait", "prior-inner-present", "reset-frame", "reset-wait-value",
                  "no-wait-api"]
        self.check_native_eye_windows(
            [b"4_G8_W32_P2_Q8_R4_V%d" % (131360 + (i << 18)) for i in range(1,5)],
            [prefix + labels for labels in (["completion-lock"], ["completion-poll"],
                ["completion-lock", "completion-poll"], ["completion-counter"])])

    def test_prior_replay_windows(self):
        prefix = ["between-updates", "after-mod", "body-deferred", "backend-present", "prior-frame-wait"]
        self.check_native_eye_windows(
            [b"4_G8_W32_P2_Q8_R%d" % n for n in (0, 1, 2, 4, 8, 16, 6, 9, 15)],
            [prefix + labels for labels in (
                ["replay-unresolved"], ["before-prior-replay"], ["prior-replay"],
                ["prior-inner-present"], ["after-prior-present"], ["replay-distributed"],
                ["prior-replay", "prior-inner-present"], ["before-prior-replay", "after-prior-present"],
                ["before-prior-replay", "prior-replay", "prior-inner-present", "after-prior-present"])])

    def check_native_eye_windows(self, codes, expected):
        import json
        from dual_runner import attempt_motion, observe_unconfirmed_bodies
        from test_scene_gap_summary import row, snap
        from world_windows import compare_eye_gaps
        from unittest.mock import Mock
        devices = (Mock(), Mock())
        for device in devices:
            device.capture.return_value = ("private", None)
        def history(n, viewer):
            return snap(row(1, b"BO_EYE_GAP_S16"), *(row(i+2,
                b"[    1.000] [info] [t000a] BO_EYE_GAP_S" + codes[(i+viewer) % len(codes)])
                for i in range(n)))
        def pair(n):
            return tuple(history(n, viewer) for viewer in range(2))
        def measure(image, viewer, gate):
            gate["idle_palette"] = "absent"
        trace, sent, settle = {}, [], {}
        with patch("dual_runner.measure_capture", side_effect=measure), \
             patch("dual_runner.game_stick", return_value=["swipe"]), \
             patch("dual_runner.capture_scene_snapshot", side_effect=[
                 s for n in range(1, 12) for s in pair(n)]), \
             patch("dual_runner.summarize_story_pair"), patch("dual_runner.motion_allowed", return_value=True), \
             patch("dual_runner.record_clip_checkpoint"), patch("dual_runner.summarize_motion"), \
             patch("dual_runner.action_interval", return_value={"host": [], "guest": []}):
            end = attempt_motion(devices, pair(0), sent, {}, trace, checkpoint=pair(0))
            observe_unconfirmed_bodies(devices, pair(0), end, settle)
        summary = {"movement_gestures_sent": sent, "motion_gate": trace, "body_settle": settle}
        results = compare_eye_gaps(json.loads(json.dumps(summary)))
        keys = [role+suffix for role in ("host", "guest")
                for suffix in ("-baseline-1", "-baseline-2", "-baseline-3", "-move")]
        keys.extend(["settle-1", "settle-2", "settle-3"])
        self.assertEqual(results, {key: {"host": [expected[i % len(expected)]],
                                         "guest": [expected[(i+1) % len(expected)]]}
                                   for i, key in enumerate(keys)})

    def test_baseline_present_uses_previous_checkpoint_through_selected_pair(self):
        from dual_runner import attempt_motion
        from unittest.mock import Mock, call
        devices = (Mock(), Mock())
        trace, sent = {}, []
        with patch("dual_runner.motion_baseline", side_effect=[
                ([["host"], []], [], (4, 5)), ([[], ["guest"]], [], (12, 13))]), \
             patch("dual_runner.capture_motion_pair", return_value=[(None, None)] * 2), \
             patch("dual_runner.capture_scene_snapshot", side_effect=[6, 7, 14, 15]), \
                 patch("dual_runner.action_interval", side_effect=[
                     {"guest": ["guest-world-lost-during-pack", "host-queued-world-expired"]},
                     {"guest": ["guest-world-advanced-during-pack"]}]), \
             patch("dual_runner.record_gpu_interval"), patch("dual_runner.measure_capture"), \
             patch("dual_runner.summarize_motion"), \
             patch("dual_runner.pair_present_interval", side_effect=["a", "b", "c", "d"]) as present:
            for role in ("host", "guest"):
                for view in ("host", "guest"):
                    trace[role + "-move-" + view] = {}
            attempt_motion(devices, [], sent, {}, trace, checkpoint=(-2, -1))
        self.assertEqual(sent, ["host", "guest"])
        self.assertEqual(present.call_args_list, [call(-2, 4), call(-1, 5), call(6, 12), call(7, 13)])
        self.assertEqual(trace["movement_world_hints"], {
            "host": {"host": [], "guest": ["guest-world-lost-during-pack"]},
            "guest": {"host": [], "guest": ["guest-world-advanced-during-pack"]}})
        self.assertEqual(trace["baseline_present"], {
            "host": {"host": "a", "guest": "b"}, "guest": {"host": "c", "guest": "d"}})

    def test_motion_journal_brackets_each_gesture(self):
        from dual_runner import attempt_motion
        from scene_gap_summary import Snapshot, STORY_STEPS
        from unittest.mock import Mock
        def pair(*extra, initial=False):
            result = []
            for role in ("host", "guest"):
                codes = [b"ROOM_JOINED"]
                if not initial:
                    codes.extend(c for _, c in STORY_STEPS[role])
                    codes.append(b"PAIR_RECENT_FEET_HORIZONTAL_NEAR")
                if role == "guest":
                    codes.extend(extra)
                result.append(Snapshot((role.encode(), b"5", b"boot"), (),
                              tuple(b"1795000000000 " + c for c in codes)))
            return result
        moved = b"PAIR_RECENT_HOST_ONLY_POSE_DELTA"
        from dual_runner import position_guest
        for at_handoff in (False, True):
            devices = (Mock(package="app"), Mock(package="app"))
            for device in devices:
                device.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            checkpoint, trace, sent = [], {}, []
            events = pair() + pair(moved) + (pair(moved) if at_handoff else []) + pair()
            with patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", side_effect=[None, None, True, True, None, None]), \
                 patch("dual_runner.capture_scene_snapshot", side_effect=events):
                ready = position_guest(devices, pair(initial=True), trace, checkpoint=checkpoint)
                self.assertEqual(ready, at_handoff)
                if ready:
                    self.assertEqual(checkpoint, pair(moved))
                    attempt_motion(devices, pair(initial=True), sent, {}, trace, checkpoint=checkpoint)
            self.assertEqual(trace["blocked"], "between-moves-journal-changed" if at_handoff
                             else "between-position-journal-changed")
            devices[0].adb.assert_not_called()
            self.assertEqual(devices[1].adb.call_count, 1)
            self.assertFalse(sent)
        for revoke in (True, False, "rollback"):
            devices = (Mock(package="app"), Mock(package="app"))
            for device in devices:
                device.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            inside = b"PAIR_CLIP_SAMPLE_INSIDE"
            events = pair(inside) + pair(inside, moved) + (
                pair() if revoke == "rollback" else pair(inside, moved)) + pair(
                inside, moved, b"PAIR_CLIP_SAMPLE_BEHIND", inside, inside,
                b"ORIGINAL_LOCAL_RUNNING_SCENE_REVOKED" if revoke else b"PAIR_RECENT_GUEST_ONLY_POSE_DELTA")
            sent, hints, trace = [], {}, {}
            with patch("dual_runner.turn_view_hint", return_value="changed-samples"), \
                 patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", return_value=None), \
                 patch("dual_runner.capture_scene_snapshot", side_effect=events):
                attempt_motion(devices, pair(initial=True), sent, hints, trace)
            self.assertEqual(trace["clip_windows"]["host-move"]["guest"], {"count": 0, "tail": []})
            if revoke:
                self.assertNotIn("guest-move", trace["clip_windows"])
                self.assertNotIn("guest", trace["movement_world_hints"])
                self.assertNotIn("baseline_present", trace)
            if revoke == "rollback":
                self.assertEqual(sent, ["host"])
                devices[1].adb.assert_not_called()
                self.assertEqual(trace["blocked"], "between-moves-journal-changed")
                continue
            self.assertEqual(sent, ["host", "guest"])
            self.assertEqual(trace["clip_before"]["guest-move"]["host"], {"count": 0, "tail": []})
            self.assertEqual(trace["host-move-pose-hints"],
                             {"host": [], "guest": ["recent-host-only-pose-delta"]})
            if revoke:
                self.assertEqual(trace["blocked"], "guest-move-journal-changed")
                self.assertNotIn("guest", hints)
            else:
                self.assertEqual(trace["clip_windows"]["guest-move"]["guest"],
                                 {"count": 3, "tail": ["behind", "inside", "inside"]})
                self.assertEqual(trace["guest-move-pose-hints"],
                                 {"host": [], "guest": ["recent-clip-sample-behind", "recent-clip-sample-inside",
                                                       "recent-guest-only-pose-delta"]})

    def test_body_settle_never_replaces_motion_or_uses_revoked_frames(self):
        from dual_runner import observe_unconfirmed_bodies, host_action_allowed
        from unittest.mock import Mock
        import json
        for revoke, count in ((True, 1), (False, 3)):
            devices = (Mock(), Mock())
            for device in devices:
                device.capture.return_value = ("private", None)
            def measure(path, viewer, info):
                info["idle_palette"] = "silhouette"
                return (960, 540, 123, 456, {"private": 1})
            report = {}
            with patch("dual_runner.record_gpu_interval") as gpu, \
                 patch("dual_runner.pair_present_interval", return_value={"status": "partial"}) as present, \
                 patch("dual_runner.capture_scene_snapshot", side_effect=range(6)), \
                 patch("dual_runner.action_interval", side_effect=[
                     {"host": ["guest-world-repeat-expiry"],
                      "guest": ["private", "guest-world-repeat-expiry"]},
                     None if revoke else {}, {"host": ["host-queued-world-expired"]}]) as check, \
                 patch("dual_runner.measure_capture", side_effect=measure) as read:
                observe_unconfirmed_bodies(devices, [], ["host-start", "guest-start"], report)
            self.assertEqual([c.args for c in present.call_args_list], [] if revoke else [
                ("host-start", 2), ("guest-start", 3), ("host-start", 4), ("guest-start", 5)])
            self.assertEqual(len(report["samples"]), count)
            self.assertEqual([sample["world_hints"] for sample in report["samples"]], [
                {"host": [], "guest": ["guest-world-repeat-expiry"]},
                {"host": [], "guest": []},
                {"host": ["host-queued-world-expired"], "guest": []}][:count])
            self.assertEqual(gpu.call_count, count)
            self.assertEqual(read.call_count, 2*count)
            self.assertEqual(check.call_args_list[1].args[1], [0, 1])
            self.assertEqual(report.get("stopped"), "journal-changed" if revoke else None)
            self.assertFalse(host_action_allowed(report))
            self.assertNotIn("private", json.dumps(report))
            for device in devices:
                device.capture.assert_called_with("body-settle", pixels_only=True)
                device.adb.assert_not_called()

    def test_settle_present_recovers_complete_buckets_without_reusing_motion(self):
        from dual_runner import observe_unconfirmed_bodies, host_action_allowed
        from test_scene_gap_summary import row, snap
        from unittest.mock import Mock
        devices = (Mock(), Mock())
        for device in devices:
            device.capture.return_value = ("private", None)
        def history(n, gap=False):
            return snap(row(1, b"anchor"), *(row(i+1, b"BO_PAIR_PRESENT_5_N%d_F%d_0_1_0" %
                        (i+int(gap and i==3), i)) for i in range(1, n+1)))
        report = {}
        with patch("dual_runner.capture_scene_snapshot", side_effect=[
                history(n, guest) for n in (1, 2, 3) for guest in (False, True)]), \
             patch("dual_runner.action_interval", return_value={}), \
             patch("dual_runner.measure_capture"):
            observe_unconfirmed_bodies(devices, [], [history(0), history(0)], report)
        self.assertTrue(all(x["present_windows"]["settle"]["host"]["status"] == "partial"
                            for x in report["samples"]))
        self.assertEqual(report["settle_present"]["host"]["present_calls"]["no_request"], 5)
        self.assertEqual(report["settle_present"]["guest"], {"status": "present-sequence-gap"})
        self.assertFalse(host_action_allowed(report))

    def test_host_action_requires_each_direction(self):
        from dual_runner import host_action_allowed
        good = dict(both_views_before=True, both_views_after=True, passive_view_shift=True,
                    passive_view_comparable=True, passive_background="stable-samples")
        for background in ("unknown", "changed-samples", None):
            changed = dict(good, passive_background=background)
            self.assertFalse(host_action_allowed(dict(host=good, guest=changed)))
            self.assertFalse(host_action_allowed(dict(host=changed, guest=good)))
        self.assertTrue(host_action_allowed(dict(host=good, guest=good)))
        for key in good:
            partial = {**good, key: False}
            self.assertFalse(host_action_allowed(dict(host=partial, guest=good)))
            self.assertFalse(host_action_allowed(dict(host=good, guest=partial)))

    def test_host_action_rechecks_current_exact_bodies_before_press(self):
        from dual_runner import attempt_host_action
        from unittest.mock import Mock
        live = (960, 540, 480, 400, {}, 200, 48)
        for poses in ([None], [live, None], [live[:5]], [live, live[:5]], [(1280, 720)+live[2:]]):
            devices = (Mock(package="app"), Mock(package="app"))
            for d in devices:
                d.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            report = {}
            with patch("dual_runner.turn_view_hint", return_value="changed-samples"), \
                 patch("dual_runner.png_size", return_value=(960, 540)), \
                 patch("dual_runner.measure_capture", side_effect=poses) as measure, \
                 patch("dual_runner.capture_scene_snapshot") as snapshot:
                attempt_host_action(devices, [None, None], report, None)
            self.assertEqual([c.args[1] for c in measure.call_args_list], [1, 0][:len(poses)])
            self.assertEqual(report["blocked"], "current-silhouette-unconfirmed")
            snapshot.assert_not_called()
            for d in devices:
                d.adb.assert_not_called()

    def test_host_only_action_interval_excludes_prior_events_and_aborts(self):
        from dual_runner import attempt_host_action
        from scene_gap_summary import Snapshot, STORY_STEPS
        from unittest.mock import Mock
        def snap(role, *events):
            return Snapshot((role.encode(), b"5", b"boot"), (),
                            tuple(b"1795000000000 " + code for code in (b"ROOM_JOINED", *events)))
        roles = ("host", "guest")
        before = [snap(r) for r in roles]
        prior = b"ORIGINAL_AUTHORED_PROP_PART_DEPLETION_OBSERVED"
        start = [snap(r, *(code for _, code in STORY_STEPS[r]), prior) for r in roles]
        def body(value):
            return (1280, 720, 640, 500, {(20, 27): bytes([value])*432,
                                         (80, 53): bytes([value])*432}, 200, 80)
        for abort, post, expected in ((False, body(0), "stable-samples"),
                                      (False, body(20), "changed-samples"),
                                      (False, None, "unknown"),
                                      (False, body(0)[:5], "unknown"),
                                      (True, body(20), None), ("rollback", None, None)):
            devs = (Mock(package="app"), Mock(package="app"))
            for d in devs:
                d.capture.return_value = (Mock(), '<node package="app" class="android.view.SurfaceView"/>')
            end = [snap("host", *(c for _, c in STORY_STEPS["host"]), prior, b"ORIGINAL_HOST_PROP_OFFER_ROOM_QUEUED"),
                   snap("guest", *(c for _, c in STORY_STEPS["guest"]), prior,
                        b"STORY_GUEST_ABORTED" if abort else b"ORIGINAL_GUEST_HOST_PART_PRESTATE_MATCHED_NO_WRITE")]
            report = {}
            with patch("dual_runner.measure_capture", side_effect=[body(0), body(0), post]) as measured, \
                 patch("dual_runner.png_size", return_value=(1280,720)), patch(
                    "dual_runner.capture_scene_snapshot", side_effect=start+end):
                attempt_host_action(devs, before, report, end if abort == "rollback" else start)
            self.assertEqual([c.args[1] for c in measured.call_args_list],
                             [1, 0] if abort else [1, 0, 1])
            self.assertEqual(report.get("guest_background"), expected)
            self.assertNotIn("640", str(report))
            devs[1].adb.assert_not_called()
            if abort == "rollback":
                devs[0].adb.assert_not_called()
                self.assertEqual(report["blocked"], "before-action-journal-changed")
                continue
            devs[0].adb.assert_called_once()
            self.assertTrue(report["host_gesture_sent"])
            if abort:
                self.assertNotIn("interval_hints", report)
            else:
                self.assertEqual(report["interval_hints"], {"host":["prop-offer-room-queued"],
                                                           "guest":["host-part-prestate-matched-no-write"]})


class BootstrapTests(unittest.TestCase):
    def test_tutorial_confirmation_is_not_inferred_from_settings_relaunch(self):
        import json
        import subprocess
        from unittest.mock import Mock
        from dual_runner import bootstrap_result
        for tap, confirmed, expected in ((True, True, "confirmed"), (True, False, "unconfirmed"),
                                         (True, "private", "unconfirmed"), ("private", True, None)):
            report, summary = Mock(), {}
            first = dict(tutorial_tapped=tap, foreground_confirmed=confirmed, accepted=True, raw="private")
            report.read_text.return_value = json.dumps(dict(launch_attempts=[first, dict(accepted=True)]))
            with self.assertRaises(subprocess.CalledProcessError):
                bootstrap_result(report, subprocess.CompletedProcess([], 1), summary, "guest")
            guest = summary["bootstrap"]["guest"]
            self.assertEqual(guest.get("first_launch_after_tutorial"), expected)
            self.assertEqual(guest["launch_result"], "accepted")
            self.assertNotIn("private", json.dumps(summary))

    def test_foreground_probe_exports_only_fixed_booleans(self):
        import json
        import subprocess
        from unittest.mock import Mock
        from dual_runner import bootstrap_result
        probe = dict(process=True, focus=False, resumed=True, screen=False, blocked=False)
        for rows, expected in (([dict(probe, raw="private")], [probe]),
                               ([dict(probe, screen="private")], None), ([probe]*4, None),
                               ([dict(probe, screen_state="private")]*3, [probe]*3),
                               ([dict(probe, screen_state="empty")]*3, [probe]*3)):
            report, summary = Mock(), {}
            report.read_text.return_value = json.dumps(dict(launch_attempts=[dict(foreground_checks=rows)]))
            with self.assertRaises(subprocess.CalledProcessError):
                bootstrap_result(report, subprocess.CompletedProcess([], 1), summary, "guest")
            self.assertEqual(summary["bootstrap"]["guest"].get("foreground_checks"), expected)
            self.assertEqual(summary["bootstrap"]["guest"].get("screen_states"),
                             ["empty"]*3 if rows[0].get("screen_state") == "empty" else None)
            self.assertNotIn("private", json.dumps(summary))

    def test_failed_runner_keeps_safe_role_evidence_and_exit(self):
        import json
        import subprocess
        from unittest.mock import Mock
        from dual_runner import bootstrap_result
        summary = {}
        report = Mock()
        report.read_text.return_value = json.dumps(dict(error="private path", apk_installed=True,
            chooser_tap_attempted=True, chooser_action_deferred=True,
            fixture_import_wait_attempted=True, fixture_import_wait_sent="private",
            fixture_launcher_wait_attempted=True, fixture_launcher_wait_sent=True,
            fixture_picker_launcher_wait_attempted=True, fixture_picker_launcher_wait_sent="private",
            first_after_chooser="system", last_before_picker="private",
            native_image_opened="private", screenshots=["private"], launch_requested=True,
            provider_step="first-launch", launch_attempts=[{"returncode": 1, "text": "private"}]))
        with self.assertRaises(subprocess.CalledProcessError):
            bootstrap_result(report, subprocess.CompletedProcess([], 1), summary, "host")
        self.assertNotIn("private", json.dumps(summary))
        self.assertEqual(summary["bootstrap"]["host"]["status"], "failed")
        self.assertEqual(summary["bootstrap"]["host"]["provider_step"], "first-launch")
        self.assertEqual(summary["bootstrap"]["host"]["launch_result"], "unconfirmed")
        self.assertTrue(summary["bootstrap"]["host"]["apk_installed"])
        self.assertTrue(summary["bootstrap"]["host"]["chooser_action_deferred"])
        self.assertEqual(summary["bootstrap"]["host"]["first_after_chooser"], "system")
        self.assertTrue(summary["bootstrap"]["host"]["fixture_launcher_wait_sent"])
        self.assertTrue(summary["bootstrap"]["host"]["fixture_picker_launcher_wait_attempted"])
        self.assertFalse(summary["bootstrap"]["host"]["fixture_picker_launcher_wait_sent"])
        self.assertFalse(summary["bootstrap"]["host"]["native_image_opened"])
        report.read_text.side_effect = FileNotFoundError
        with self.assertRaises(subprocess.CalledProcessError):
            bootstrap_result(report, subprocess.CompletedProcess([], 1), summary, "guest")
        self.assertEqual(summary["bootstrap"]["guest"]["status"], "report_unavailable")

    def test_no_success_without_ready(self):
        import subprocess
        from unittest.mock import Mock
        from dual_runner import bootstrap_result
        report = Mock()
        report.read_text.return_value = '{}'
        with self.assertRaises(RuntimeError):
            bootstrap_result(report, subprocess.CompletedProcess([], 0), {}, "host")
        import json
        valid = dict(baseline_ready=True, native_image_opened=True,
                     app_process_present=True, picker_still_visible=False)
        for key in valid:
            for value in (None, "private", not valid[key], int(valid[key])):
                summary = {}
                report.read_text.return_value = json.dumps(dict(valid, **{key: value}))
                with self.assertRaises(RuntimeError):
                    bootstrap_result(report, subprocess.CompletedProcess([], 0), summary, "host")
                self.assertEqual(summary["bootstrap"]["host"]["status"], "failed")
        report.read_text.return_value = json.dumps(valid)
        self.assertTrue(bootstrap_result(report, subprocess.CompletedProcess([], 0), {}, "host")["baseline_ready"])

    def test_game_log_confirmation_requires_matching_picker_evidence(self):
        import json
        import subprocess
        from unittest.mock import Mock
        from dual_runner import bootstrap_result
        valid = dict(baseline_ready=True, native_image_opened=True, app_process_present=True,
                     picker_still_visible=False, fixture_game_log_confirmed=True,
                     document_provider_copy_verified=True, picker_observed=True, iso_filename_selected=True)
        report = Mock()
        result = subprocess.CompletedProcess([], 0)
        for key in ("document_provider_copy_verified", "picker_observed", "iso_filename_selected",
                    "fixture_game_log_confirmed"):
            report.read_text.return_value = json.dumps(dict(valid, **{key: False}))
            with self.assertRaises(RuntimeError):
                bootstrap_result(report, result, {}, "guest")
        report.read_text.return_value = json.dumps(valid)
        summary = {}
        bootstrap_result(report, result, summary, "guest")
        self.assertTrue(summary["bootstrap"]["guest"]["fixture_game_log_confirmed"])


class RoomPanelTests(unittest.TestCase):
    def test_start_only_has_no_assisted_inputs(self):
        from dual_runner import observe_start_only
        from unittest.mock import Mock, call
        devices = (Mock(), Mock())
        summary = {}
        with patch("dual_runner.time.sleep"), patch("dual_runner.time.monotonic", return_value=1):
            observe_start_only(devices, summary)
        for device in devices:
            self.assertEqual(device.mock_calls, [call.capture("after-start", pixels_only=True)]*24)
        self.assertEqual(summary["after_start_cinematic_skip_attempts"], {"host": 0, "guest": 0})
        self.assertEqual(summary["post_start_samples"], 24)

    def test_read_only_loading_sample_keeps_png_without_ui_dump(self):
        from dual_runner import Device
        from unittest.mock import Mock
        from pathlib import Path
        import tempfile
        with tempfile.TemporaryDirectory() as folder:
            device = Device("emulator-5554", "app", Path(folder))
            device.adb = Mock(return_value=b"test-frame")
            with patch("dual_runner.check_screencap"), patch("dual_runner.fresh_ui_xml", return_value=b"<node/>") as ui:
                image, xml = device.capture("after-start", pixels_only=True)
                self.assertIsNone(xml)
                self.assertEqual(image.read_bytes(), b"test-frame")
                ui.assert_not_called()
                self.assertEqual(device.capture("motion")[1], b"<node/>")
                ui.assert_called_once()

    def test_room_capture_recovers_once_without_replaying_input(self):
        from dual_runner import Device
        from unittest.mock import Mock, call
        from pathlib import Path
        import tempfile
        import zlib
        def chunk(kind, data):
            return len(data).to_bytes(4, "big") + kind + data + zlib.crc32(kind+data).to_bytes(4, "big")
        header = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", bytes.fromhex("000003c00000021c0802000000"))
        pixels = zlib.compress(bytes(540*(1+960*3)))
        end = chunk(b"IEND", b"")
        frame = header + chunk(b"IDAT", pixels[:10]) + chunk(b"IDAT", pixels[10:]) + end
        from dual_runner import ScreencapFailure
        for data, label in ((frame, "complete-png"), (frame[:-1], "invalid-png"),
                            (b"", "empty"), (b"private", "other")):
            result = Mock(returncode=137, stdout=data, stderr=b"private")
            with tempfile.TemporaryDirectory() as folder, patch("dual_runner.subprocess.run",
                    return_value=result) as run:
                device = Device("emulator-5554", "app", Path(folder))
                with self.assertRaises(ScreencapFailure) as failure:
                    device.capture("scene-grace", pixels_only=True)
                self.assertEqual(failure.exception.diagnostic, {
                    "stdout": label, "stderr_present": True, "adb_exit": 137})
                run.assert_called_once()
                self.assertFalse(list(Path(folder).glob("*.png")))
        xml = '<hierarchy><node package="app" text="حالة الاتصال"/><node package="app" text="بدء الاستضافة"/></hierarchy>'.encode()
        for failure in (RuntimeError("private"), b"invalid", header, header+end, frame[:-1],
                        frame+b"extra", frame[:42]+bytes([frame[42]^1])+frame[43:]):
            with tempfile.TemporaryDirectory() as folder, patch("dual_runner.time.sleep"), \
                 patch("dual_runner.fresh_ui_xml", return_value=xml) as ui:
                device = Device("emulator-5554", "app", Path(folder))
                device.adb = Mock(side_effect=[failure, frame, failure])
                evidence = {}
                device.open_overlay("host", evidence)
                self.assertEqual(evidence, dict(captures=1, room_capture_retry=True, dialog_seen=True))
                self.assertEqual(device.adb.call_args_list, [call("exec-out", "screencap", "-p"),
                                                            call("shell", "-T", "screencap", "-p")])
                with self.assertRaises((RuntimeError, ValueError)):
                    device.capture("open-room")
                ui.assert_called_once()
                self.assertFalse((Path(folder)/"02-open-room.png").exists())
        for stage in ("after-host-move", "after-guest-move", "scene-grace", "after-start"):
            for data in (frame, frame[:-1], frame+b"extra", frame[:42]+bytes([frame[42]^1])+frame[43:]):
                with tempfile.TemporaryDirectory() as folder, \
                     patch("dual_runner.fresh_ui_xml", return_value=xml) as ui:
                    device = Device("emulator-5554", "app", Path(folder))
                    device.adb = Mock(return_value=data)
                    if data == frame:
                        self.assertEqual(device.capture(stage)[0].read_bytes(), frame)
                        ui.assert_called_once()
                    else:
                        with self.assertRaisesRegex(ValueError, "Incomplete or corrupt screencap"):
                            device.capture(stage)
                        ui.assert_not_called()
                        self.assertFalse(list(Path(folder).iterdir()))
                    device.adb.assert_called_once_with("shell", "-T", "screencap", "-p")

    def test_no_capture_retry_during_motion_or_ui_failure(self):
        from dual_runner import Device
        from unittest.mock import Mock
        from pathlib import Path
        import tempfile
        with tempfile.TemporaryDirectory() as folder, patch("dual_runner.check_screencap"), \
             patch("dual_runner.fresh_ui_xml", side_effect=RuntimeError("hierarchy")):
            device = Device("emulator-5554", "app", Path(folder))
            device.adb = Mock(side_effect=[RuntimeError("transport"), b"frame"])
            with self.assertRaisesRegex(RuntimeError, "transport"):
                device.capture("motion")
            with self.assertRaisesRegex(RuntimeError, "hierarchy"):
                device.capture("open-room")
            self.assertEqual(device.adb.call_count, 2)

    def test_guest_navigation_while_host_paused(self):
        from unittest.mock import Mock
        order = []
        host, guest = Mock(package="app"), Mock()
        host.adb.side_effect = lambda *args: order.append(args[1])
        bootstrap_pair_serially(host, guest, lambda d: order.append("host" if d is host else "guest"),
                                lambda: order.append("hosting"), lambda: order.append("join-panel"))
        self.assertEqual(order, ["host", "hosting", "input", "guest", "join-panel", "am"])

    def test_switch_from_host_tab_to_guest_without_creating_room(self):
        from dual_runner import Device
        from unittest.mock import Mock
        d = Mock(package="app")
        def xml(button):
            return '<root><node package="app" text="حالة الاتصال"/><node package="app" text="'+button+'"/></root>'
        wrong = xml("بدء الاستضافة")
        d.capture.side_effect = [(None, wrong), (None, xml("تحديث الآن"))]
        with patch("dual_runner.time.sleep"):
            Device.open_overlay(d, "guest")
        d.xml_press.assert_called_once_with(wrong, {"الأجهزة والغرف"})

    def test_modal_prevents_tab_switch(self):
        from dual_runner import Device
        from unittest.mock import Mock
        d = Mock(package="app")
        d.capture.return_value = (None, '<node package="app" text="حالة الاتصال" resource-id="android:id/alertTitle"/>')
        with patch("dual_runner.time.sleep"), self.assertRaises(RuntimeError):
            Device.open_overlay(d, "guest")
        d.xml_press.assert_not_called()
        d.press.assert_not_called()

    def test_guest_panel_recheck_preserves_navigation_capture_count(self):
        from dual_runner import Device
        from unittest.mock import Mock
        d = Mock(package="app")
        blocked = (None, '<node package="other"/>')
        panel = (None, '<root><node package="app" text="حالة الاتصال"/>'
                       '<node package="app" text="تحديث الآن"/></root>')
        d.capture.side_effect = [blocked, blocked, panel, panel]
        evidence = {}
        with patch("dual_runner.time.sleep"):
            Device.open_overlay(d, "guest", evidence)
            self.assertEqual(evidence["captures"], 3)
            Device.open_overlay(d, "guest", evidence)
        self.assertEqual(evidence["captures"], 4)
        self.assertEqual(evidence["recheck_captures"], 1)
        d.press.assert_not_called()
        d.xml_press.assert_not_called()

    def test_enlarged_room_row_precedes_title_and_maps_to_screen(self):
        from dual_runner import native_room_target
        header = "text\tconf\tblock_num\tpar_num\tline_num\tleft\ttop\twidth\theight\n"
        title = "CO-OP\t90\t1\t1\t1\t100\t40\t80\t40\n"
        row = "JOIN\t90\t1\t1\t2\t60\t200\t80\t40\nROOM\t90\t1\t1\t2\t140\t200\t80\t40\n"
        self.assertEqual(native_room_target(header+title+row, "guest", 2), ("row",(70,110)))
        self.assertEqual(native_room_target(header+title, "host", 2), ("menu",(70,30)))
        self.assertIsNone(native_room_target(header+row.replace("JOIN", "OTHER"), "host", 2))

    def test_contrast_guest_row_recovery_is_bounded_and_exact(self):
        from dual_runner import Device
        from unittest.mock import Mock
        header = "text\tconf\tblock_num\tpar_num\tline_num\tleft\ttop\twidth\theight\n"
        row = "JOIN\t90\t1\t1\t2\t60\t200\t80\t40\nROOM\t90\t1\t1\t2\t140\t200\t80\t40\n"
        for valid in (True, False):
            d = Mock(package="app")
            frame = (Mock(), '<node package="app"/>')
            panel = (None, '<root><node package="app" text="حالة الاتصال"/><node package="app" text="تحديث الآن"/></root>')
            d.capture.side_effect = [frame]*3 + [panel] if valid else [frame]*14
            def enlarged(image, contrast=False):
                return header + (row if valid else row.replace("90", "49")) if contrast else ""
            evidence = {}
            with patch("dual_runner.time.sleep"), patch("dual_runner.subprocess.run", return_value=Mock(stdout=b"")), \
                 patch("dual_runner.enlarged_room_text", side_effect=enlarged):
                if valid:
                    Device.open_overlay(d, "guest", evidence)
                    d.press.assert_called_once_with((70, 110))
                    self.assertTrue(evidence["contrast_match"])
                else:
                    with self.assertRaises(RuntimeError):
                        Device.open_overlay(d, "guest", evidence)
                    d.press.assert_not_called()
            self.assertEqual(evidence["contrast_reads"], 1 if valid else 4)
            self.assertEqual(evidence["unmatched_frames"], 2 if valid else 14)

    def test_guest_350_contrast_schedule_uses_current_frame_only(self):
        from dual_runner import Device
        from unittest.mock import Mock
        # MENU350: native and contrast classifier masks, in capture order.
        native = [512, 516] + [512]*12
        contrast = [512, 512, 512, 516, 512, 512, 4] + [512]*7
        header = "text\tconf\tblock_num\tpar_num\tline_num\tleft\ttop\twidth\theight\n"
        def text(mask, i, scale, confidence):
            return header + (f"CO-OP\t{confidence}\t1\t1\t1\t{i*scale}\t40\t80\t40\n"
                             if mask & 4 else "")
        for confidence in (90, 49):
            d = Mock(package="app")
            d.capture.side_effect = [(Mock(), '<node package="app"/>') for _ in native]
            reads = []
            def original(*args, **kwargs):
                i = d.capture.call_count
                return Mock(stdout=text(native[i-1], i, 1, 90).encode())
            def enlarged(image, **kwargs):
                if not kwargs.get("contrast"):
                    return ""
                i = d.capture.call_count
                reads.append(i)
                return text(contrast[i-1], i, 2, confidence)
            report = {}
            with patch("dual_runner.time.sleep"), patch("dual_runner.subprocess.run", side_effect=original), \
                 patch("dual_runner.enlarged_room_text", side_effect=enlarged), \
                 self.assertRaisesRegex(RuntimeError, "Native room overlay not reached"):
                Device.open_overlay(d, "guest", report)
            self.assertEqual(reads, [4, 7, 10, 13])
            self.assertEqual([c.args[0] for c in d.press.call_args_list],
                             [(42, 60)] + ([(24, 30), (27, 30)] if confidence == 90 else []))
            self.assertNotIn("row_attempts", report)
            self.assertNotIn("dialog_seen", report)

    def test_transient_window_then_enlarged_menu_then_host_tab(self):
        from dual_runner import Device
        from unittest.mock import Mock
        d = Mock(package="app")
        image = Mock()
        d.capture.side_effect = [(image, '<node package="other"/>'), (image, '<node package="app"/>'),
              (image, '<root><node package="app" text="حالة الاتصال"/><node package="app" text="بدء الاستضافة"/></root>')]
        tsv = "text\tconf\tleft\ttop\twidth\theight\nCO-OP\t95\t100\t60\t80\t40\n"
        evidence = {}
        with patch("dual_runner.time.sleep"), patch("dual_runner.subprocess.run",return_value=Mock(stdout=b"")), patch(
                "dual_runner.enlarged_room_text", return_value=tsv):
            Device.open_overlay(d, "host", evidence)
        d.press.assert_called_once_with((70,40))
        self.assertEqual(evidence, dict(captures=3, blocked_window=True, enlarged_match=True,
                                        menu_attempts=1, dialog_seen=True))


class CommitOrderTests(unittest.TestCase):
    def test_complete_but_impossible_journal_cannot_authorize_input(self):
        from scene_gap_summary import Snapshot, STORY_STEPS, summarize_story_pair
        from dual_runner import motion_allowed

        def journal(role, *order):
            codes = [b"ROOM_JOINED"] + [STORY_STEPS[role][i][1] for i in order]
            return Snapshot((role.encode(), b"5", b"boot"), (),
                            tuple(b"1795000000000 " + code for code in codes))
        def pair(host, guest):
            return summarize_story_pair(journal("host"), journal("host", *host),
                                        journal("guest"), journal("guest", *guest))
        normal = (0,1,2,3,4)
        self.assertTrue(motion_allowed(pair(normal, normal)))
        self.assertTrue(motion_allowed(pair((0,3,1,2,4), (0,1,2,4,3))))
        for host, guest in [((0,1,2,4,3), normal), (normal, (0,1,4,2,3)),
                            ((0,1,2,3,4,4), normal), (normal, (0,1,3,2,4)),
                            ((0,1,3,3,2,4), normal)]:
            progress = pair(host, guest)
            self.assertIsNone(progress["host"]["firstUnobserved"])
            self.assertIsNone(progress["guest"]["firstUnobserved"])
            self.assertFalse(motion_allowed(progress))


class SceneGraceTests(unittest.TestCase):
    def test_real_film_rows_cannot_hide_pause_between_grace_checks(self):
        from dual_runner import observe_late_scene, motion_allowed
        from scene_gap_summary import Snapshot, summarize_story_pair, STORY_STEPS
        from unittest.mock import Mock
        launch = b"BO_STAGE_OPEN_DIAG_R4_C0_W0_B1_E1"
        playing = b"BO_FILM_SAMPLE_C4_V3_F0_T2"
        def sample(role, pulses=None):
            pid = b"123" if role == "host" else b"456"
            events = [b"ROOM_JOINED"]
            logs = [b"anchor"]
            if pulses is not None:
                events.extend([STORY_STEPS[role][0][1], b"ORIGINAL_TWO_PHONE_AUTO_MENU_CONFIRM_SENT",
                               b"ORIGINAL_LAUNCH_DIFFICULTY_NORMAL_NOT_MISSION"])
                logs.extend([launch, playing, playing, *pulses])
            return Snapshot((pid, b"1", b"boot"),
                            tuple(b"11-30 12:00:00.%03d " % i + pid + b" 200 I BLACK   : " + log
                                  for i, log in enumerate(logs)),
                            tuple(b"1795000000000 " + event for event in events))
        before = [sample("host"), sample("guest")]
        pair = [sample("host", []), sample("guest", [])]
        progress = summarize_story_pair(before[0], pair[0], before[1], pair[1])
        # Mixer activity, silence and queue errors are diagnostic only.
        mixer = playing + b"_M4_B0_A"
        for middle, expected in ((playing, 12), (playing.replace(b"F0", b"F1"), 0),
                                 (mixer+b"3_S0_D2", 0), (mixer+b"3_S0_D7", 0),
                                 (mixer+b"3_S0_D1", 12), (mixer+b"3_S0_D4", 12),
                                 (mixer+b"0", 12), (mixer+b"3", 12), (mixer+b"4", 12),
                                 (mixer+b"8", 0), (mixer.replace(b"F0", b"F1")+b"3", 0),
                                 (mixer.replace(b"F0", b"F2")+b"3", 0),
                                 (playing.replace(b"F0", b"F2"), 0), (b"BO_FILM_SAMPLE_C4", 0),
                                 (launch, 0)):
            devices = (Mock(), Mock())
            for device in devices:
                device.capture.return_value = (Mock(), None)
            last = [sample("host", [playing]), sample("guest", [middle, playing, playing, playing])]
            report = {}
            with patch("dual_runner.time.sleep"), patch("dual_runner.cinematic_overlay", return_value=True), \
                 patch("dual_runner.capture_scene_snapshot", side_effect=pair*15+last*13):
                final = observe_late_scene(devices, before, progress, report)
            self.assertEqual(report["scene_grace"].get("extra_journal_samples", 0), expected, middle)
            self.assertFalse(motion_allowed(final))
            for device in devices:
                device.adb.assert_not_called()

    def test_film_grace_requires_new_paired_samples_and_stops_on_journal_change(self):
        from dual_runner import observe_late_scene
        from unittest.mock import Mock
        normal = dict(status="observed", observedChecklist=["prepare"],
                      diagnostics=["menu-confirm", "difficulty-normal"])
        both = dict(host=normal, guest=normal)
        film = dict(status="observed", post_launch_samples=49, sample_tail=["playing-state"]*2,
                    launches=1, continuous_playing=1, last_sample_paced=True,
                    pacing_tail=[dict(focus="no-pause-seen")])
        fresh = dict(film, post_launch_samples=50)
        for last, final, expected in ((film, {}, 0), (dict(fresh, status="invalid_snapshot"), {}, 0),
                                      (dict(fresh, continuous_playing=0), {}, 0),
                                      (dict(fresh, pacing_tail=[dict(focus="paused")]), {}, 0),
                                      (dict(fresh, status="no_film_marker", last_sample_paced=False), {}, 0),
                                      (dict(fresh, status="no_film_marker"), both, 12),
                                      (fresh, {}, 1), (fresh, both, 12)):
            devices = (Mock(), Mock())
            for device in devices:
                device.capture.return_value = (Mock(), None)
            report = {}
            with patch("dual_runner.time.sleep"), patch("dual_runner.cinematic_overlay", return_value=True), \
                 patch("dual_runner.capture_scene_snapshot"), \
                 patch("dual_runner.summarize_film_interval", side_effect=[
                     film, dict(film, status="no_film_marker"), fresh, last]), \
                 patch("dual_runner.summarize_story_pair", side_effect=[both]*16+[final]*expected):
                result = observe_late_scene(devices, [None, None], both, report)
            self.assertEqual(result, final if expected else both)
            self.assertEqual(report["scene_grace"].get("extra_journal_samples", 0), expected)
            if expected:
                self.assertEqual(report["scene_grace"]["guest"]["film_counts"], [49, 50])
            for device in devices:
                self.assertEqual(device.capture.call_count, 16)
                device.adb.assert_not_called()

        # An interrupted first pair cannot seed the extra journal wait.
        devices = (Mock(), Mock())
        for device in devices:
            device.capture.return_value = (Mock(), None)
        report = {}
        with patch("dual_runner.time.sleep"), patch("dual_runner.cinematic_overlay", return_value=True), \
             patch("dual_runner.capture_scene_snapshot"), \
             patch("dual_runner.summarize_film_interval", side_effect=[
                 film, dict(film, continuous_playing=0)]), \
             patch("dual_runner.summarize_story_pair", return_value=both):
            self.assertEqual(observe_late_scene(devices, [None, None], both, report), both)
        self.assertEqual(report["scene_grace"]["film_discontinuity"], "guest")
        self.assertNotIn("extra_journal_samples", report["scene_grace"])

        for other, roles in ((fresh, ["host"]), (film, ["host", "guest"])):
            report = {}
            with patch("dual_runner.time.sleep"), patch("dual_runner.cinematic_overlay", return_value=True), \
                 patch("dual_runner.capture_scene_snapshot") as capture, \
                 patch("dual_runner.summarize_film_interval", side_effect=[film, film, film, other]), \
                 patch("dual_runner.summarize_story_pair", return_value=both):
                self.assertEqual(observe_late_scene(devices, [None, None], both, report), both)
            grace = report["scene_grace"]
            self.assertEqual(grace["film_discontinuity"], "host")
            self.assertEqual(grace["film_discontinuities"], roles)
            self.assertEqual(grace["guest"]["film_counts"], [49, other["post_launch_samples"]])
            self.assertNotIn("extra_journal_samples", grace)
            self.assertEqual(capture.call_count, 32)

    def test_guest_film_after_host_ready_observes_journals_only(self):
        from dual_runner import observe_late_scene, motion_allowed
        from unittest.mock import Mock
        normal = dict(status="observed", observedChecklist=["prepare"],
                      diagnostics=["menu-confirm", "difficulty-normal"])
        both = dict(host=normal, guest=normal)
        pending = dict(host=dict(normal, observedChecklist=[
            "prepare", "local-scene-qualified", "local-ready"]), guest=normal)
        revoked = dict(pending, host=dict(pending["host"], diagnostics=["local-scene-revoked"]))
        film = dict(status="observed", post_launch_samples=28, sample_tail=["playing-state"]*2,
                    launches=1, continuous_playing=1, last_sample_paced=True,
                    pacing_tail=[dict(focus="no-pause-seen")])
        fresh = dict(film, post_launch_samples=29)
        for first, last, final, extra in (
                (pending, fresh, pending, 12), (pending, fresh, revoked, 1),
                (pending, fresh, both, 1), (both, fresh, pending, 0),
                (pending, film, pending, 0), (pending, dict(fresh, launches=2), pending, 0),
                (pending, dict(fresh, continuous_playing=0), pending, 0),
                (pending, dict(fresh, last_sample_paced=False), pending, 0),
                (pending, dict(fresh, pacing_tail=[dict(focus="paused")]), pending, 0)):
            devices = (Mock(), Mock())
            for device in devices:
                device.capture.return_value = (Mock(), None)
            report = {}
            with patch("dual_runner.time.sleep"), patch("dual_runner.cinematic_overlay", return_value=True), \
                 patch("dual_runner.capture_scene_snapshot") as snapshot, \
                 patch("dual_runner.summarize_film_interval", side_effect=[film, last]), \
                 patch("dual_runner.summarize_story_pair", side_effect=[both]*14+[first, pending]+[final]*extra):
                result = observe_late_scene(devices, [None, None], both, report)
            self.assertEqual(result, final if extra else pending)
            self.assertFalse(motion_allowed(result))
            grace = report["scene_grace"]
            self.assertEqual(grace.get("extra_journal_samples", 0), extra)
            self.assertEqual(grace.get("extra_waiting_role"), "guest" if extra else None)
            self.assertEqual(snapshot.call_count, 32+2*extra)
            for device in devices:
                self.assertEqual(device.capture.call_count, 16)
                device.adb.assert_not_called()

    def test_private_pull_timeout_keeps_incomplete_summary(self):
        from dual_runner import run
        from pathlib import Path
        from types import SimpleNamespace
        import json
        import subprocess
        import tempfile
        for timeout in (True, False):
            with tempfile.TemporaryDirectory() as folder, patch("builtins.print"), \
                 patch("dual_runner.forwarding_commands", side_effect=RuntimeError("private")), \
                 patch("dual_runner.Device.adb", return_value=b"",
                       side_effect=subprocess.TimeoutExpired("private", 60) if timeout else None):
                args = SimpleNamespace(host_serial="private", guest_serial="private",
                                       package="private", private=Path(folder)/"raw",
                                       summary=Path(folder)/"summary.json")
                if timeout:
                    with self.assertRaises(subprocess.TimeoutExpired):
                        run(args)
                else:
                    self.assertEqual(run(args), 1)
                report = json.loads(args.summary.read_bytes())
                self.assertEqual(report.get("collection_incomplete", False), timeout)
                self.assertEqual(report["error"], "RuntimeError")
                self.assertFalse(report["shared_gameplay_verified"])
                self.assertNotIn("private", str(report))

    def test_final_snapshot_transport_is_diagnostic_only(self):
        import subprocess
        from unittest.mock import Mock
        from dual_runner import final_scene_snapshot, check_failed_transport
        device = Mock(serial="private", package="private")
        summary = {"host_start_pressed": True}
        with patch("dual_runner.subprocess.check_output",
                   side_effect=subprocess.CalledProcessError(1, "private")) as read, \
             patch("dual_runner.subprocess.run", return_value=Mock(returncode=0, stdout=b"device\n")) as run:
            self.assertIsNone(final_scene_snapshot(device, None, summary, "guest"))
            self.assertIsNone(final_scene_snapshot(device, Mock(), summary, "host"))
            read.assert_called_once()
            run.assert_not_called()
            detail = summary["final_snapshot"]["host"]
            check_failed_transport(device, detail)
            run.assert_called_once_with(["adb", "-s", "private", "get-state"],
                                        capture_output=True, timeout=5)
            self.assertEqual(detail, dict(step="before-pid", status="nonzero",
                                          adb_exit=1, transport_after="device"))
            self.assertNotIn("private", str(summary))
        with patch("dual_runner.capture_scene_snapshot", return_value=Mock(identity=(1,))) as read, \
             patch("dual_runner.subprocess.run") as run:
            result = final_scene_snapshot(device, Mock(identity=(2,)), summary, "guest")
            self.assertIs(result, read.return_value)
            detail = summary["final_snapshot"]["guest"]
            self.assertFalse(detail["same_process"])
            check_failed_transport(device, detail)
            run.assert_not_called()

    def test_grace_capture_failure_keeps_only_prior_pair_diagnostics(self):
        from dual_runner import observe_late_scene
        from unittest.mock import Mock, call
        side = dict(status="observed", observedChecklist=["prepare"],
                    diagnostics=["menu-confirm", "difficulty-normal"])
        pending = dict(host=side, guest=side)
        for failed in (0, 1):
            devices = [Mock(), Mock()]
            report = {}
            for i, device in enumerate(devices):
                image = Mock()
                image.read_bytes.return_value = b"private"
                device.capture.side_effect = [(image, None)]*12 + [
                    ValueError("private") if i == failed else (image, None)]
            with patch("dual_runner.time.sleep"), patch("dual_runner.cinematic_overlay", return_value=True), \
                 patch("dual_runner.capture_scene_snapshot", side_effect=range(24)), \
                 patch("dual_runner.summarize_story_pair", return_value=pending), \
                 patch("dual_runner.summarize_film_interval", side_effect=[
                     {"post_launch_samples": 42, "private": "private"},
                     {"status": "snapshot_unavailable"}]) as film, self.assertRaises(ValueError):
                observe_late_scene(devices, (100, 101), pending, report)
            grace = report["scene_grace"]
            self.assertEqual(grace["samples"], 12)
            for role in ("host", "guest"):
                self.assertEqual(grace[role]["pause_glyph"], 12)
            self.assertEqual(grace["capture_failure"], dict(role=("host", "guest")[failed],
                                                              sample=13, type="ValueError"))
            self.assertEqual(film.call_args_list, [call(100, 22, include_last=True),
                                                    call(101, 23, include_last=True)])
            self.assertEqual(grace["last_complete_film"]["host"], {"post_launch_samples": 42})
            self.assertNotIn("private", str(report))
            self.assertEqual([d.capture.call_count for d in devices], [13, 12+failed])
            for device in devices:
                device.press.assert_not_called()

    def test_confirmed_pair_or_asymmetric_scene_gets_read_only_grace(self):
        from dual_runner import waiting_for_scene, observe_late_scene
        from unittest.mock import Mock
        host = dict(status="observed", observedChecklist=["prepare", "local-scene-qualified", "local-ready"])
        guest = dict(status="observed", observedChecklist=["prepare"])
        pending = dict(host=host, guest=guest)
        self.assertTrue(waiting_for_scene(pending))
        normal = dict(guest, diagnostics=["menu-confirm", "difficulty-normal"])
        self.assertTrue(waiting_for_scene(dict(host=normal, guest=normal)))
        self.assertFalse(waiting_for_scene(dict(host=normal, guest=guest)))
        self.assertFalse(waiting_for_scene(dict(host=normal, guest=dict(guest, diagnostics=["difficulty-normal"]))))
        for bad in ({}, dict(host=guest, guest=guest), dict(host=host, guest=host),
                    dict(host=host, guest=dict(guest, status="process_changed")),
                    dict(host=host, guest=dict(guest, diagnostics=["local-scene-revoked"]))):
            self.assertFalse(waiting_for_scene(bad))
        devices = (Mock(), Mock())
        for device in devices:
            image = Mock()
            image.read_bytes.side_effect = [b"private", b"changed"]
            device.capture.return_value = image, None
        report = {}
        with patch("dual_runner.time.sleep"), patch("dual_runner.cinematic_overlay", return_value=True), \
             patch("dual_runner.capture_scene_snapshot"), \
             patch("dual_runner.summarize_story_pair", side_effect=[pending, {}]):
            self.assertEqual(observe_late_scene(devices, [None, None], pending, report), {})
        for device in devices:
            device.adb.assert_not_called()
        self.assertEqual(report["scene_grace"]["samples"], 2)
        for device in devices:
            device.capture.assert_called_with("scene-grace", pixels_only=True)
        both = dict(host=normal, guest=normal)
        longer = {}
        for device in devices:
            device.capture.return_value[0].read_bytes.side_effect = None
        with patch("dual_runner.time.sleep"), patch("dual_runner.cinematic_overlay", return_value=False), \
             patch("dual_runner.capture_scene_snapshot"), patch("dual_runner.summarize_story_pair", return_value=both):
            self.assertEqual(observe_late_scene(devices, [None, None], both, longer), both)
        self.assertEqual(longer["scene_grace"]["samples"], 16)
        for device in devices:
            device.adb.assert_not_called()
        self.assertEqual(report["scene_grace"]["guest"]["changed_frames"], 1)
        self.assertNotIn("private", str(report))


class FocusedLayerTests(unittest.TestCase):
    def test_sdl_hierarchy_requires_exact_process_visible_bounds_and_owner(self):
        from dual_runner import visible_sdl_surface, game_stick
        from unittest.mock import Mock
        component = "org.game/com.racas.black.BlackActivity"
        header = "  ACTIVITY " + component + " fe1 pid=123 userId=0 uid=10030\n"
        view = "    View Hierarchy:\n      org.libsdl.app.SDLSurface{ab1 VFE...C.. .F...... 0,0-960,540}\n"
        good = header + view
        for bad in (good.replace("pid=123", "pid=1234"), good.replace(" VFE", " IFE"),
                    good.replace("960", "959"), good.replace("userId=0", "userId=1"),
                    good + good, good + view, header + header.replace("org.game", "other") + view):
            self.assertNotEqual(visible_sdl_surface("org.game", "123", bad, 960, 540), "visible-fullscreen")
        device = Mock(package="org.game")
        xml = '<node package="org.game" class="android.widget.FrameLayout"/>'
        for blocked in (True, False):
            device.adb.side_effect = [("mCurrentFocus=Window{ab1 u0 " + component + "}").encode(),
                                      b"SurfaceView[unknown]#1", b"123\n", good.encode()]
            evidence = {}
            nodes = xml + ('<node class="android.widget.Button"/>' if blocked else '')
            with patch("dual_runner.png_size", return_value=(960, 540)):
                cmd = game_stick(device, Mock(), "<root>"+nodes+"</root>", 1, evidence)
            self.assertEqual(bool(cmd), not blocked)
            self.assertEqual(evidence["hierarchy"], "visible-fullscreen")
            self.assertNotIn("123", str(evidence))


    def test_display_focus_fallback_and_layer_are_independent(self):
        from dual_runner import game_stick
        from unittest.mock import Mock
        component = b"org.game/com.racas.black.BlackActivity"
        focus = b"  mCurrentFocus=Window{123 u0 " + component + b"}"
        layer = b"SurfaceView[" + component + b"]#12"
        xml = '<node package="org.game" class="android.widget.FrameLayout"/>'
        for displays, layers, source, expected_focus, expected_layer in (
                (focus, layer, "displays", "exact", "exact"),
                (b"", layer, "windows", "exact", "exact"),
                (b"mCurrentFocus=null", layer, "displays", "different-or-null", "exact"),
                (focus + b"\n" + focus, layer, "displays", "ambiguous", "exact"),
                (focus, layer.replace(b"org.game", b"org.other"), "displays", "exact", "unmatched"),
                (focus, b"", "displays", "exact", "missing")):
            device = Mock(package="org.game")
            responses = {"displays": displays, "windows": focus, "--list": layers,
                         "org.game": b"123", "top": b""}
            device.adb.side_effect = lambda *a, **kw: responses[a[-1]]
            evidence = {}
            with patch("dual_runner.png_size", return_value=(960, 540)):
                command = game_stick(device, Mock(), xml, 1, evidence)
            self.assertEqual(bool(command), expected_focus == expected_layer == "exact")
            self.assertEqual(device.adb.call_count, 2 + (source == "windows") + 2*(expected_layer == "unmatched"))
            self.assertEqual(evidence["focus_source"], source)
            self.assertEqual(evidence["focus"], expected_focus)
            self.assertEqual(evidence["layer"], expected_layer)
            self.assertNotIn("org.game", str(evidence))

    def test_exact_component_and_layer(self):
        from dual_runner import focused_game_layer
        component = "org.game/com.racas.black.BlackActivity"
        focus = "mCurrentFocus=Window{123 u0 " + component + "}"
        for layer in ("SurfaceView[" + component + "]#12", "SurfaceView " + component + "(BLAST)#21"):
            self.assertTrue(focused_game_layer("org.game", focus, layer))
            for f, l in ((focus+" mCurrentFocus=null", layer), (focus.replace("game","other"),layer),
                         (focus,layer.replace("Activity","Activity2")), (focus,""), (focus,"Other"+layer)):
                self.assertFalse(focused_game_layer("org.game", f, l))

    def test_layer_still_requires_game_ui_and_no_dialog(self):
        from dual_runner import stick_command
        xml = '<root><node package="app" class="android.widget.FrameLayout"/></root>'
        self.assertIsNone(stick_command(xml, "app", 960, 540, 1))
        self.assertTrue(stick_command(xml, "app", 960, 540, 1, True))
        for bad in (xml.replace("app","other"),xml.replace("</root>",'<node class="android.widget.Button"/></root>')):
            self.assertIsNone(stick_command(bad, "app", 960, 540, 1, True))
