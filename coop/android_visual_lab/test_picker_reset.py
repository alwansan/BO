import unittest
from picker_reset import reset_emulator_picker


class PickerResetTests(unittest.TestCase):
    def test_only_installed_picker_is_cleared_not_game_or_provider(self):
        calls = []
        def adb(*args, **kwargs):
            calls.append(args)
            if args[1] == "getprop":
                return b"1\n"
            if args[1:3] == ("pm", "path"):
                return b"package:/system/picker.apk\n" if args[-1].startswith("com.google.") else b""
            return b"Success\n"
        self.assertEqual(reset_emulator_picker(adb, "emulator-5556"), 1)
        clears = [c for c in calls if c[1:3] == ("pm", "clear")]
        self.assertEqual(clears, [("shell", "pm", "clear", "com.google.android.documentsui")])

    def test_physical_device_refused_before_any_clear(self):
        calls = []
        def adb(*args, **kwargs):
            calls.append(args)
            return b"0"
        with self.assertRaises(ValueError):
            reset_emulator_picker(adb, "phone")
        self.assertFalse(any("clear" in c for c in calls))
