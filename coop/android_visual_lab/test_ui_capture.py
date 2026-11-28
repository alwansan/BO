import unittest
from ui_capture import fresh_ui_xml


class UiCaptureTests(unittest.TestCase):
    def test_retries_missing_dump_with_new_path(self):
        calls = []
        def adb(*args, **kwargs):
            calls.append(args)
            if args[:2] == ("exec-out", "cat"):
                return b"cat: missing" if args[-1].endswith("-0.xml") else b"<hierarchy/>"
            return b""
        self.assertEqual(fresh_ui_xml(adb, "test", pause=lambda _: None), b"<hierarchy/>")
        self.assertIn(("shell", "rm", "-f", "/sdcard/test-1.xml"), calls)

    def test_never_returns_invalid_or_foreign_xml(self):
        for response in (b"", b"error", b"<other/>"):
            with self.assertRaises(RuntimeError):
                fresh_ui_xml(lambda *a, **k: response, "test", attempts=2, pause=lambda _: None)
