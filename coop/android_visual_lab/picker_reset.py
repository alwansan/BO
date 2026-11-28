"""Reset only disposable emulator DocumentsUI state before initial SAF import."""
from runner import require_emulator_fixture


def reset_emulator_picker(adb, serial):
    require_emulator_fixture(serial, adb("shell", "getprop", "ro.kernel.qemu"))
    reset = 0
    for package in ("com.google.android.documentsui", "com.android.documentsui"):
        installed = adb("shell", "pm", "path", package, check=False)
        if not installed.strip().startswith(b"package:"):
            continue
        result = adb("shell", "pm", "clear", package)
        if result.strip() != b"Success":
            raise RuntimeError("Emulator picker reset failed")
        reset += 1
    if not reset:
        raise RuntimeError("No supported emulator DocumentsUI package")
    return reset
