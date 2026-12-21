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
        paths = [args[-1] for args in calls if args[:2] == ("exec-out", "cat")]
        self.assertEqual(len(paths), 2)
        for i, path in enumerate(paths):
            self.assertTrue(path.endswith(f"-{i}.xml"))
            self.assertIn(("shell", "rm", "-f", path), calls)

    def test_failed_removal_and_dump_cannot_reuse_previous_dialog(self):
        files = {}
        def adb(*args, **kwargs):
            path = args[-1]
            if args[1] == "uiautomator" and not files:
                files[path] = b'<hierarchy><node text="Wait"/></hierarchy>'
            if args[1] == "cat":
                return files.get(path, b"")
            return b""
        self.assertIn(b"Wait", fresh_ui_xml(adb, "dialog", attempts=1))
        with self.assertRaises(RuntimeError):
            fresh_ui_xml(adb, "dialog", attempts=1)

    def test_never_returns_invalid_or_foreign_xml(self):
        for response in (b"", b"error", b"<other/>"):
            with self.assertRaises(RuntimeError):
                fresh_ui_xml(lambda *a, **k: response, "test", attempts=2, pause=lambda _: None)
