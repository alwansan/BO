"""Reset only disposable emulator DocumentsUI state before initial SAF import."""
import time
from runner import require_emulator_fixture


def reset_emulator_picker(adb, serial):
    require_emulator_fixture(serial, adb("shell", "getprop", "ro.kernel.qemu"))
    # Package manager may briefly return no path after fixture installation.
    # Retry read-only discovery only; never repeat a clear or launch.
    for attempt in range(3):
        installed = []
        for package in ("com.google.android.documentsui", "com.android.documentsui"):
            paths = adb("shell", "pm", "path", package, check=False)
            if any(line.startswith(b"package:/") for line in paths.splitlines()):
                installed.append(package)
        if installed:
            break
        if attempt < 2:
            time.sleep(1)
    reset = 0
    for package in installed:
        result = adb("shell", "pm", "clear", package)
        if result.strip() != b"Success":
            raise RuntimeError("Emulator picker reset failed")
        reset += 1
    if not reset:
        raise RuntimeError("No supported emulator DocumentsUI package")
    return reset
