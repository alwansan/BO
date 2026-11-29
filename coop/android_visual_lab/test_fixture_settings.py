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

    def test_physical_device_refused(self):
        with self.assertRaises(ValueError):
            enable_original_intro_skip(lambda *a: b"0", "phone", "test.app")
