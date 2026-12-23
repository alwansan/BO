# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import struct
import unittest
from pathlib import Path
import xml.etree.ElementTree as ET
import subprocess
import tempfile
from unittest.mock import patch
from runner import launch_activity
from runner import contains_package, drawer_entry_target, fixture_launcher_wait_target, immersive_confirmation_target, import_confirmation_target, native_image_read_observed, picker_document_visible, png_size, provider_drawer_target, require_emulator_fixture, select_target


class VisualRunnerTests(unittest.TestCase):
    def test_fixture_image_requires_append_in_same_process_and_valid_extent(self):
        from runner import fixture_image_appended
        prefix = b"[    0.120] waiting\n"
        image = b"[   11.456] Game: image 123 bytes, 2 files up to byte 120\n"
        start = (1, prefix)
        self.assertTrue(fixture_image_appended(start, (1, prefix + image + b"next\n"), 123))
        for before, after in [
                (None, (1, prefix + image)), (start, None), (start, (2, prefix + image)),
                ((1, prefix + image), (1, prefix + image + b"next\n")),
                (start, (1, image)), (start, (1, prefix + image * 2)),
                (start, (1, prefix + image[:-1])), (start, (1, prefix + b"noise" + image)),
                (start, (1, prefix + image.replace(b"120", b"124"))),
                (start, (1, prefix + image.replace(b"123", b"122"))),
                (start, (1, prefix + image.replace(b"2 files", b"0 files")))]:
            self.assertFalse(fixture_image_appended(before, after, 123))

    def test_fixture_game_log_only_reads_bounded_current_emulator_file(self):
        from runner import fixture_game_log
        from unittest.mock import Mock
        for qemu, data, identities, expected in [
                (b"0", b"line\n", [], None), (b"1", b"line\n", [1, 2], None),
                (b"1", b"line", [1], None), (b"1", b"x"*262144+b"\n", [1], None),
                (b"1", b"line\n", [1, 1], (1, b"line\n"))]:
            adb = Mock(side_effect=[qemu, data])
            with patch("scene_gap_summary._identity", side_effect=identities):
                self.assertEqual(fixture_game_log(adb, "emulator-5554", "org.test"), expected)
            if qemu == b"0":
                self.assertEqual(adb.call_count, 1)
            else:
                adb.assert_called_with("exec-out", "head", "-c", "262145",
                                       "/sdcard/Android/data/org.test/files/logs/black.log")

    def test_import_wait_is_scoped_revalidated_and_once_only(self):
        from runner import fixture_import_wait, observe_picker
        from unittest.mock import Mock
        app = "org.bocoop.black.roomnet"
        xml = ('<hierarchy><node package="android" resource-id="android:id/alertTitle" '
               'text="Process system isn&apos;t responding"/>'
               '<node package="android" resource-id="android:id/aerr_wait" text="Wait" '
               'enabled="true" clickable="true" bounds="[10,20][30,40]"/></hierarchy>')
        files = xml.replace("Process system", "Files")
        adb = Mock(return_value=b"1")
        base = dict(chooser_tap_attempted=True, iso_filename_selected=False)
        def handle(screen, report, serial="emulator-5554"):
            return fixture_import_wait(screen, app, serial, adb, report)
        for bad in (xml.replace("Process system", "BLACK Co-op NETWORK TEST"), files, xml.replace("true", "false"),
                    xml.replace("android\"", "other\"", 1), xml.replace("aerr_wait", "aerr_close"),
                    xml.replace('text="Wait"', 'text="Close app"'), "<hierarchy/>"):
            self.assertFalse(handle(bad, base))
        for field in ("picker_observed", "iso_filename_selected", "fixture_import_wait_attempted"):
            self.assertFalse(handle(xml, dict(base, **{field: True})))
        self.assertFalse(handle(xml, dict(base, chooser_tap_attempted=False)))
        adb.assert_not_called()
        with self.assertRaises(ValueError):
            handle(xml, base, "phone")
        for first, second, sent in ((xml, xml, True),
                                    (xml, files, None), (xml, "<hierarchy/>", None),
                                    (xml, xml.replace("30,40", "50,60"), None)):
            adb.reset_mock()
            report = base.copy()
            observe_picker(first, {"picker"}, report)
            with patch("ui_capture.fresh_ui_xml", return_value=second):
                self.assertTrue(handle(first, report))
                self.assertFalse(handle(first, report))
            self.assertEqual(report.get("fixture_import_wait_sent"), sent)
            self.assertEqual(adb.call_count, 2 if sent else 1)
            if sent:
                adb.assert_called_with("shell", "input", "touchscreen", "tap", "20", "30")
            self.assertNotIn("picker_observed", report)
            observe_picker('<node package="picker"/>', {"picker"}, report)
            self.assertEqual(report["first_after_chooser"], "system")
            self.assertEqual(report["last_before_picker"], "picker")

    def test_picker_observation_is_independent_of_click_and_import(self):
        from runner import observe_picker
        report = {}
        picker = '<node package="picker"/>'
        observe_picker(picker, {"picker"}, report)
        self.assertEqual(report, {"picker_observed": True})
        report.update(chooser_action_attempted=True, chooser_action_accepted=False)
        for xml in ("<hierarchy/>", '<node package="app">'+picker+'</node>'):
            observe_picker(xml, {"picker"}, report)
            self.assertNotIn("picker_observed_after_action", report)
        observe_picker(picker, {"picker"}, report)
        self.assertTrue(report["picker_observed_after_action"])
        self.assertFalse(report["chooser_action_accepted"])
        self.assertNotIn("iso_filename_selected", report)

    def test_chooser_requires_unambiguous_instrumentation_success(self):
        from runner import chooser_action_accepted
        click = b"INSTRUMENTATION_RESULT: BO_CHOOSER_CLICK=true\r\n"
        ok = b"INSTRUMENTATION_CODE: -1\r\n"
        for code, data in ((1, click+ok), (0, click), (0, ok), (0, click+click+ok),
                           (0, click+ok+ok), (0, click+ok.replace(b"-1", b"0")),
                           (0, click+click.replace(b"true", b"false")+ok)):
            self.assertFalse(chooser_action_accepted(subprocess.CompletedProcess([], code, data)))
        self.assertTrue(chooser_action_accepted(subprocess.CompletedProcess([], 0, click+ok)))

    def test_fixture_chooser_bounds_and_revalidates_recovery(self):
        from runner import fixture_chooser
        from unittest.mock import Mock
        app = "org.bocoop.black.roomnet"
        title = f'<node package="{app}" resource-id="android:id/alertTitle"/>'
        button = (f'<node package="{app}" text="Choose ISO" resource-id="android:id/button1" '
                  'enabled="true" clickable="true" bounds="[10,20][30,40]"/>')
        xml = "<hierarchy>"+title+button+"</hierarchy>"
        response = subprocess.CompletedProcess([], 0, b"INSTRUMENTATION_RESULT: BO_CHOOSER_CLICK=true\n"
                                                    b"INSTRUMENTATION_CODE: -1\n")
        adb = Mock(side_effect=[b"1", b"", b"1", response])
        report = dict(iso_filename_selected=False)
        def handle(data):
            return fixture_chooser(data, app, "emulator-5554", adb, report)
        self.assertTrue(handle(xml))
        self.assertEqual(adb.call_args.args, ("shell", "input", "touchscreen", "tap", "20", "30"))
        for bad in (xml.replace(title, ""), xml.replace(title, title+button),
                    xml.replace("true", "false"), xml.replace(title, '<node package="android"/>'+title)):
            self.assertTrue(handle(bad))
        self.assertFalse(handle(xml.replace(app, "com.android.documentsui")))
        self.assertEqual(adb.call_count, 2)
        with patch("ui_capture.fresh_ui_xml", return_value=xml):
            self.assertTrue(handle(xml))
        self.assertEqual(adb.call_args.args[5:8], ("-e", "bo_action", "chooser"))
        self.assertTrue(report["chooser_action_accepted"])
        self.assertTrue(handle(xml))
        self.assertEqual(adb.call_count, 4)
        with self.assertRaises(ValueError):
            fixture_chooser(xml, app, "phone", Mock(return_value=b"1"), dict(iso_filename_selected=False))

    def test_chooser_action_survives_interruption_without_extra_input(self):
        from runner import fixture_chooser
        from unittest.mock import Mock
        app = "org.bocoop.black.roomnet"
        xml = (f'<hierarchy><node package="{app}" resource-id="android:id/alertTitle"/>'
               f'<node package="{app}" text="Choose ISO" resource-id="android:id/button1" '
               'enabled="true" clickable="true" bounds="[10,20][30,40]"/></hierarchy>')
        for changed in ('<hierarchy/>', '<node package="android"/>', xml.replace("30,40", "50,60"),
                        xml.replace('enabled="true"', 'enabled="false"'),
                        '<node package="com.android.documentsui"/>'):
            report = dict(iso_filename_selected=False, chooser_tap_attempted=True)
            adb = Mock(side_effect=[b"1", b"1", subprocess.CompletedProcess([], 1, b"")])
            with patch("ui_capture.fresh_ui_xml", side_effect=[changed, xml]):
                def handle():
                    return fixture_chooser(xml, app, "emulator-5554", adb, report)
                self.assertTrue(handle())
                self.assertTrue(report["chooser_action_deferred"])
                self.assertNotIn("chooser_action_attempted", report)
                self.assertEqual(adb.call_count, 1)
                self.assertTrue(handle())
                self.assertTrue(handle())
                if "documentsui" in changed:
                    self.assertTrue(report["picker_observed"])
                    self.assertEqual(adb.call_count, 1)
                else:
                    self.assertEqual(adb.call_count, 3)
                    self.assertEqual(adb.call_args.args[1:3], ("am", "instrument"))
                    self.assertFalse(report["chooser_action_accepted"])

    @patch("runner.time.sleep")
    def launch_fixture(self, sleep, code=1, pid=b"123\n", focus="game.test/.Main",
                       resumed="game.test/.Main", xml=None, displays=None, samples=None):
        summary = {"launch_requested": False, "gameplay_verified": False}
        calls = []
        def adb(*command, **kwargs):
            calls.append(command)
            self.assertFalse(summary["launch_requested"])
            if command[:3] == ("shell", "am", "start"):
                self.assertIsNone(summary["launch_attempts"][-1]["returncode"])
                return subprocess.CompletedProcess(command, code, b"Starting: Intent\n", b"")
            outputs = {"pidof": pid, "window": f"mCurrentFocus=Window{{abc u0 {focus}}}".encode(),
                       "activity": f"mResumedActivity: ActivityRecord{{abc u0 {resumed} t1}}".encode()}
            if command[-1] == "displays" and displays is not None:
                return subprocess.CompletedProcess(command, 0, displays, b"")
            key = command[1] if command[1] == "pidof" else command[2]
            return subprocess.CompletedProcess(command, 0, outputs.get(key, b""), b"")
        with tempfile.TemporaryDirectory() as tmp, patch(
                "ui_capture.fresh_ui_xml", side_effect=samples, return_value=xml or
                b'<hierarchy><node package="game.test"/></hierarchy>'):
            try:
                launch_activity(adb, Path(tmp), summary, "game.test", "game.test/.Main")
            except RuntimeError:
                pass
            self.assertIn(f"returncode={code}", (Path(tmp) / "launch-01.txt").read_text())
        self.assertEqual(sum(c[:3] == ("shell", "am", "start") for c in calls), 1)
        self.assertFalse(summary["gameplay_verified"])
        return summary

    @patch("runner.time.sleep")
    def test_first_launch_tutorial_needs_fresh_confirmation(self, sleep):
        app = "org.bocoop.black.roomnet"
        activity = app + "/.Main"
        cling = (b'<hierarchy><node package="android" resource-id="android:id/immersive_cling_title" '
                 b'text="Viewing full screen"/><node package="android" text="Got it" '
                 b'enabled="true" clickable="true" bounds="[10,20][30,40]"/></hierarchy>')
        chooser = (f'<hierarchy><node package="{app}" resource-id="android:id/alertTitle" '
                   f'text="BLACK Co-op NETWORK TEST"/><node package="{app}" resource-id="android:id/button1" '
                   'text="Choose ISO" enabled="true" clickable="true"/></hierarchy>').encode()
        for fresh, last, taps, accepted in (
                (cling, chooser, 1, True), (cling, cling, 1, False),
                (cling, chooser.replace(b"Choose ISO", b"Cancel"), 1, False),
                (cling, chooser.replace(b"button1", b"aerr_wait"), 1, False),
                (cling.replace(b"10,20", b"15,25"), chooser, 0, False),
                (cling.replace(b"true", b"false"), chooser, 0, False),
                (cling.replace(b"</hierarchy>", b'<node package="other"/></hierarchy>'), chooser, 0, False),
                (RuntimeError("no tree"), chooser, 0, False)):
            calls, summary = [], {}
            def adb(*cmd, **kwargs):
                calls.append(cmd)
                if cmd[1] == "getprop":
                    return b"1"
                if cmd[1] == "input":
                    return b""
                out = {"pidof": "123", "displays": f"mCurrentFocus=Window{{abc u0 {activity}}}",
                       "activities": f"mResumedActivity: ActivityRecord{{abc u0 {activity} t1}}"}
                data = out.get(cmd[1], out.get(cmd[-1], "")).encode()
                return subprocess.CompletedProcess(cmd, 255 if cmd[1] == "am" else 0, data, b"")
            with tempfile.TemporaryDirectory() as tmp, patch("ui_capture.fresh_ui_xml",
                    side_effect=[RuntimeError("starting"), cling, fresh, last]):
                try:
                    launch_activity(adb, Path(tmp), summary, app, activity, fixture_serial="emulator-5554")
                except RuntimeError as exc:
                    self.assertIn("Launch unconfirmed", str(exc))
            self.assertEqual(bool(summary.get("launch_requested")), accepted)
            self.assertEqual(sum(c[1] == "am" for c in calls), 1)
            self.assertEqual([c for c in calls if c[1] == "input"],
                             [("shell", "input", "touchscreen", "tap", "20", "30")] * taps)
            self.assertEqual(len(summary["launch_attempts"][0]["foreground_checks"]), 3)

    def test_launch_nonzero_requires_independent_foreground_process_and_screen(self):
        result = self.launch_fixture()
        self.assertTrue(result["launch_requested"])
        self.assertEqual(result["launch_attempts"][0]["returncode"], 1)
        self.assertTrue(result["launch_attempts"][0]["foreground_confirmed"])
        for changes in ({"pid": b""}, {"focus": "other.test/.Main"},
                        {"resumed": "game.test/.Other"},
                        {"xml": b"<hierarchy/>"}, {"xml": b"invalid"},
                        {"xml": b'<hierarchy><node package="game.test"/><node package="android" resource-id="android:id/aerr_wait"/></hierarchy>'}):
            with self.subTest(changes=changes):
                self.assertFalse(self.launch_fixture(**changes)["launch_requested"])

    def test_delayed_foreground_requires_one_whole_sample_and_no_modal(self):
        ok = b'<hierarchy><node package="game.test"/></hierarchy>'
        modal = ok.replace(b'game.test"', b'game.test" resource-id="android:id/alertTitle"')
        for first, accepted, count in ((RuntimeError("not ready"), True, 2),
                                       (b"<hierarchy/>", True, 2), (modal, False, 1)):
            result = self.launch_fixture(samples=[first, ok])
            self.assertEqual(result["launch_requested"], accepted)
            checks = result["launch_attempts"][0]["foreground_checks"]
            self.assertEqual(len(checks), count)
            self.assertFalse(checks[0]["screen"])
            self.assertEqual(checks[-1]["blocked"], not accepted)
        self.assertFalse(self.launch_fixture(pid=b"", samples=[b"<hierarchy/>", ok])["launch_requested"])

    def test_late_screen_requires_fresh_complete_probe_without_second_launch(self):
        ok = b'<hierarchy><node package="game.test"/></hierarchy>'
        other = ok.replace(b"game.test", b"foreign")
        mixed = ok.replace(b"</hierarchy>", b'<node package="android"/></hierarchy>')
        modal = ok.replace(b'game.test"', b'game.test" resource-id="android:id/aerr_wait"')
        for last, state in ((ok, "app"), (other, "foreign"), (mixed, "mixed"), (modal, "blocked")):
            result = self.launch_fixture(samples=[RuntimeError("private"), b"<hierarchy/>", last])
            checks = result["launch_attempts"][0]["foreground_checks"]
            self.assertEqual([c["screen_state"] for c in checks], ["unavailable", "empty", state])
            self.assertEqual(result["launch_requested"], state == "app")
        for args in (dict(focus="other/.Main"), dict(resumed="game.test/.Other"), dict(pid=b"")):
            result = self.launch_fixture(samples=[other, other], **args)
            self.assertEqual(len(result["launch_attempts"][0]["foreground_checks"]), 2)
            self.assertFalse(result["launch_requested"])
        self.assertFalse(self.launch_fixture(samples=[other, modal])["launch_requested"])

    def test_display_focus_missing_falls_back_but_conflicts_do_not(self):
        self.assertTrue(self.launch_fixture(displays=b"")["launch_requested"])
        for display in (b"mCurrentFocus=null", b"mCurrentFocus=Window{abc u0 other.app/.Main}",
                        b"mCurrentFocus=Window{abc u0 game.test/.Main} mCurrentFocus=null"):
            self.assertFalse(self.launch_fixture(displays=display)["launch_requested"])
        self.assertFalse(self.launch_fixture(focus="game.test/.Other", resumed="game.test/.Other")["launch_requested"])

    def test_launch_zero_records_status_before_request_without_gameplay_inference(self):
        result = self.launch_fixture(code=0)
        self.assertTrue(result["launch_requested"])
        self.assertEqual(result["launch_attempts"][0]["returncode"], 0)
        self.assertFalse(result["launch_attempts"][0]["foreground_confirmed"])

    def test_launch_timeout_and_failed_diagnostics_fail_closed_without_retry(self):
        summary = {"launch_requested": False}
        calls = []
        def adb(*command, **kwargs):
            calls.append(command)
            if command[:3] == ("shell", "am", "start"):
                raise subprocess.TimeoutExpired("adb", 90, output=b"Starting: Intent")
            return subprocess.CompletedProcess(command, 1, b"", b"unavailable")
        with tempfile.TemporaryDirectory() as tmp, patch(
                "ui_capture.fresh_ui_xml", side_effect=RuntimeError("unavailable")):
            with self.assertRaisesRegex(RuntimeError, "Launch unconfirmed"):
                launch_activity(adb, Path(tmp), summary, "game.test", "game.test/.Main")
            self.assertIn("timeout", (Path(tmp) / "launch-01.txt").read_text())
            self.assertTrue((Path(tmp) / "launch-01-anr.txt").exists())
        self.assertFalse(summary["launch_requested"])
        self.assertIsNone(summary["launch_attempts"][0]["returncode"])
        self.assertEqual(len(calls), 5)

    def test_launcher_recovery_never_accepts_game_anr_or_foreign_dialog(self):
        xml = '<hierarchy><node package="android" resource-id="android:id/alertTitle" text="Pixel Launcher isn&apos;t responding"/><node package="android" resource-id="android:id/aerr_wait" text="Wait" bounds="[10,20][30,40]" enabled="true" clickable="true"/></hierarchy>'
        self.assertEqual(fixture_launcher_wait_target(xml), (20, 30))
        self.assertIsNone(fixture_launcher_wait_target(xml.replace("Pixel Launcher", "BLACK")))
        self.assertIsNone(fixture_launcher_wait_target(xml.replace('package="android"', 'package="other"')))
        self.assertIsNone(fixture_launcher_wait_target(xml.replace('clickable="true"', 'clickable="false"')))
        from runner import fixture_launcher_wait
        from unittest.mock import Mock
        adb = Mock(return_value=b"1")
        def handle(report):
            return fixture_launcher_wait(xml, "org.bocoop.black.roomnet", "emulator-5554", adb, report)
        report = dict(iso_filename_selected=False)
        with patch("ui_capture.fresh_ui_xml", return_value=xml):
            self.assertTrue(handle(report))
            self.assertFalse(handle(report))
            report["chooser_tap_attempted"] = True
            self.assertTrue(handle(report))
            for _ in range(12):
                self.assertFalse(handle(report))
        self.assertEqual(adb.call_count, 4)
        self.assertTrue(report["fixture_launcher_wait_sent"])
        self.assertTrue(report["fixture_picker_launcher_wait_sent"])
        for changed in (xml.replace("Pixel Launcher", "Process system"),
                        xml.replace("30,40", "50,60"), "<hierarchy/>"):
            adb.reset_mock()
            report = dict(iso_filename_selected=False, chooser_tap_attempted=True)
            self.assertFalse(handle(dict(report, picker_observed=True)))
            self.assertFalse(handle(dict(report, iso_filename_selected=True)))
            with patch("ui_capture.fresh_ui_xml", return_value=changed):
                self.assertTrue(handle(report))
                self.assertFalse(handle(report))
            self.assertNotIn("fixture_picker_launcher_wait_sent", report)
            adb.assert_called_once_with("shell", "getprop", "ro.kernel.qemu")

    @patch("runner.time.sleep")
    def test_paired_launcher_settle_shares_wait_budget(self, sleep):
        from unittest.mock import Mock
        from runner import paired_launcher_settle, fixture_launcher_wait
        home = '<hierarchy><node package="com.google.android.apps.nexuslauncher"/></hierarchy>'
        wait = ('<hierarchy><node package="android" resource-id="android:id/alertTitle" '
                'text="Pixel Launcher isn&apos;t responding"/><node package="android" '
                'resource-id="android:id/aerr_wait" text="Wait" bounds="[10,20][30,40]" '
                'enabled="true" clickable="true"/></hierarchy>')
        app, serial = "org.bocoop.black.roomnet", "emulator-5554"
        for sequence, expected, taps in [
                ([wait, wait, home, home], "observed_twice", 1),
                ([wait, home, home, home], "observed_twice", 0),
                ([wait, wait, wait, home, home], "observed_twice", 1),
                ([wait] * 5, "blocked", 1),
                ([home, RuntimeError(), home, home], "observed_twice", 0),
                ([home, "<hierarchy/>", home, "<hierarchy/>"], "unconfirmed", 0),
                ([wait.replace("Pixel Launcher", "BLACK")], "other", 0)]:
            adb = Mock(return_value=b"1")
            report = dict(iso_filename_selected=False)
            with patch("ui_capture.fresh_ui_xml", side_effect=sequence) as fresh:
                if expected == "blocked":
                    with self.assertRaises(RuntimeError):
                        paired_launcher_settle(app, serial, adb, report)
                else:
                    paired_launcher_settle(app, serial, adb, report)
                paired_launcher_settle(app, serial, adb, report)
                self.assertEqual(fresh.call_count, len(sequence))
                self.assertEqual(report["launcher_settle"], expected)
                if taps:
                    self.assertFalse(fixture_launcher_wait(wait, app, serial, adb, report))
                self.assertEqual(sum(c.args[1:2] == ("input",) for c in adb.call_args_list), taps)
        adb = Mock(return_value=b"1")
        paired_launcher_settle(app, serial, adb, dict(iso_filename_selected=False, chooser_tap_attempted=True))
        adb.assert_not_called()
        with self.assertRaises(ValueError):
            paired_launcher_settle(app, "phone", adb, dict(iso_filename_selected=False))

    def test_root_reset_selects_only_actual_recent_drawer_row(self):
        xml = '<hierarchy><node package="picker" resource-id="picker:id/breadcrumb_text" text="Recent" bounds="[1,2][3,4]"/><node package="picker" resource-id="android:id/title" text="Recent" bounds="[10,20][30,40]"/></hierarchy>'
        self.assertEqual(drawer_entry_target(xml, {"picker"}, "Recent"), (20, 30))
        self.assertIsNone(drawer_entry_target(xml, {"other"}, "Recent"))
    def test_native_image_evidence_survives_final_log_ring_rotation(self):
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            final, live = Path(tmp) / "final", Path(tmp) / "live"
            final.write_text("later frame only")
            self.assertFalse(native_image_read_observed([final, live]))
            live.write_text("BLACK: Game: image 123 bytes, 2 files up to byte 123")
            self.assertTrue(native_image_read_observed([final, live]))
    def test_provider_selection_does_not_tap_toolbar_or_breadcrumb(self):
        xml = '<hierarchy><node package="picker" resource-id="picker:id/breadcrumb_text" text="BLACK Lab ISO" bounds="[1,2][3,4]"/><node package="picker" resource-id="android:id/title" text="BLACK Lab ISO" bounds="[10,20][30,40]"/></hierarchy>'
        self.assertEqual(provider_drawer_target(xml, {"picker"}), (20, 30))
        self.assertIsNone(provider_drawer_target(xml.replace("android:id/title", "picker:id/toolbar"), {"picker"}))
    def test_import_ok_requires_current_test_app_title(self):
        xml = '<hierarchy><node package="game" resource-id="android:id/alertTitle" text="Game imported"/><node package="game" text="OK" bounds="[10,20][30,40]"/></hierarchy>'
        self.assertEqual(import_confirmation_target(xml, "game"), (20, 30))
        self.assertIsNone(import_confirmation_target(xml, "other"))
        self.assertIsNone(import_confirmation_target(xml.replace("Game imported", "Delete files?"), "game"))
    def test_immersive_confirmation_requires_system_title(self):
        xml = '<hierarchy><node package="android" resource-id="android:id/immersive_cling_title" text="Viewing full screen"/><node package="android" text="Got it" bounds="[10,20][30,40]"/></hierarchy>'
        self.assertEqual(immersive_confirmation_target(xml), (20, 30))
        self.assertIsNone(immersive_confirmation_target(xml.replace('package="android"', 'package="foreign"')))
        self.assertIsNone(immersive_confirmation_target(xml.replace("Viewing full screen", "Other dialog")))
    def test_png_requires_actual_signature_and_bounded_dimensions(self):
        image = b"\x89PNG\r\n\x1a\n" + b"\0\0\0\rIHDR" + struct.pack(">II", 1280, 720)
        self.assertEqual(png_size(image), (1280, 720))
        for bad in (b"adb failed", image[:20], image[:16] + struct.pack(">II", 0, 720)):
            with self.assertRaises(ValueError):
                png_size(bad)

    def test_foreign_package_never_tapped(self):
        xml = '<hierarchy><node package="foreign" text="game.iso" bounds="[1,2][3,4]"/></hierarchy>'
        self.assertIsNone(select_target(xml, {"game.iso"}, {"com.android.documentsui"}))

    def test_only_valid_named_target(self):
        xml = '<hierarchy><node package="picker" text="game.iso" bounds="[10,20][30,40]"/></hierarchy>'
        self.assertEqual(select_target(xml, {"game.iso"}, {"picker"}), (20, 30))
        self.assertIsNone(select_target(xml.replace("[10,20][30,40]", "[30,40][10,20]"),
                                        {"game.iso"}, {"picker"}))

    def test_picker_detection_is_not_a_tap_success(self):
        xml = '<hierarchy><node package="com.google.android.documentsui" text="game.iso"/></hierarchy>'
        self.assertTrue(contains_package(xml, {"com.google.android.documentsui"}))
        self.assertFalse(contains_package(xml, {"org.bocoop.black.roomnet"}))

    def test_root_fixture_never_targets_a_phone(self):
        require_emulator_fixture("emulator-5554", b"1\n")
        for serial, qemu in (("physical-phone", b"1"), ("emulator-5554", b"0"),
                              ("emulator-5554", b"")):
            with self.assertRaises(ValueError):
                require_emulator_fixture(serial, qemu)

    def test_capture_consent_only_in_test_app(self):
        xml = '<hierarchy><node package="org.bocoop.black.roomnet" text="Start capture" bounds="[20,30][100,70]"/></hierarchy>'
        self.assertEqual(select_target(xml, {"Start capture"}, {"org.bocoop.black.roomnet"}), (60, 50))
        self.assertIsNone(select_target(xml.replace("org.bocoop.black.roomnet", "foreign"),
                                        {"Start capture"}, {"org.bocoop.black.roomnet"}))

    def test_document_provider_requires_saf_grants_and_no_network_permission(self):
        root = ET.parse(Path(__file__).with_name("fixture-manifest.xml")).getroot()
        android = "{http://schemas.android.com/apk/res/android}"
        self.assertEqual(root.findall("uses-permission"), [])
        provider = root.find("application/provider")
        self.assertEqual(provider.get(android + "permission"), "android.permission.MANAGE_DOCUMENTS")
        self.assertEqual(provider.get(android + "grantUriPermissions"), "true")
        self.assertIsNone(root.find("instrumentation"))
        ui = ET.parse(Path(__file__).with_name("fixture-ui-manifest.xml")).getroot()
        self.assertNotEqual(ui.get("package"), root.get("package"))
        self.assertEqual(ui.find("instrumentation").get(android + "targetPackage"),
                         ui.get("package"))
        self.assertIsNone(ui.find("application/provider"))

    def test_enter_fallback_requires_current_picker_document(self):
        xml = '<hierarchy><node package="picker" text="game.iso" bounds="[1,2][3,4]"/></hierarchy>'
        self.assertTrue(picker_document_visible(xml, {"picker"}))
        self.assertFalse(picker_document_visible(xml.replace('package="picker"', 'package="game"'), {"picker"}))
        self.assertFalse(picker_document_visible(b"not XML", {"picker"}))


if __name__ == "__main__":
    unittest.main()
