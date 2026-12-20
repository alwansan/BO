import unittest
from fixture_settings import enable_original_intro_skip


class FixtureSettingsTests(unittest.TestCase):
    def test_only_creates_absent_original_setting_with_readback(self):
        calls = []
        def adb(*args, **kwargs):
            calls.append(args)
            if "getprop" in args:
                return b"1"
            if args[0] == "exec-out":
                return b"skip_intros = true\n"
            return b""
        enable_original_intro_skip(adb, "emulator-5554", "test.app")
        self.assertIn("test ! -e /sdcard/Android/data/test.app/files/black.toml", calls[1][-1])
        self.assertNotIn("hdd", calls[1][-1])
        self.assertNotIn("run-as", calls[1])
        self.assertNotIn("root", calls[1])
        self.assertEqual(calls[-1][-1], "/sdcard/Android/data/test.app/files/black.toml")

    def test_guest_only_stick_marker_is_verified(self):
        from unittest.mock import Mock
        expected = b"skip_intros = true\n"
        adb = Mock(side_effect=[b"1", b"", expected, b"guest-v1"])
        enable_original_intro_skip(adb, "emulator-5556", "test.app", guest_look=True)
        self.assertIn("guest-v1", adb.call_args_list[1].args[-1])
        self.assertTrue(adb.call_args_list[-1].args[-1].endswith("/bo-lab-stick"))
        for readback in (b"", b"guest-v1-extra"):
            with self.assertRaises(RuntimeError):
                enable_original_intro_skip(Mock(side_effect=[b"1", b"", expected, readback]),
                                           "emulator-5556", "test.app", guest_look=True)
        with self.assertRaises(ValueError):
            enable_original_intro_skip(lambda *a: b"0", "phone", "test.app", guest_look=True)

    def test_physical_device_refused(self):
        with self.assertRaises(ValueError):
            enable_original_intro_skip(lambda *a: b"0", "phone", "test.app")
