"""Settings for a fresh disposable VM only; never overwrite an existing profile."""
from runner import require_emulator_fixture
import re
import shlex


def enable_original_intro_skip(adb, serial, package, *, guest_look=False, paired=False):
    require_emulator_fixture(serial, adb("shell", "getprop", "ro.kernel.qemu"))
    if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*(?:\.[A-Za-z0-9_]+)+", package):
        raise ValueError("Invalid fixture package")
    folder = f"/sdcard/Android/data/{package}/files"
    path = folder + "/black.toml"
    settings = "skip_intros = true"
    # Two SwiftShader instances compete for the runner's CPUs. Keep the
    # display and input coordinates unchanged; scale only the game targets.
    if paired:
        settings += "\\nrender_percent = 45"
    marker = folder + "/bo-lab-stick"
    command = (f"test ! -e {path} && test ! -e {marker} && mkdir -p {folder} && "
               f"printf '{settings}\\n' > {path}")
    if guest_look:
        command += f" && printf 'guest-v1' > {marker}"
    # run-as does not inherit the app process's external-storage mount access.
    # The emulator's ordinary ADB shell can provision this one absent fixture
    # file without root, chmod, SELinux changes, or changing game permissions.
    adb("shell", "sh", "-c", shlex.quote(command))
    actual = adb("exec-out", "cat", path)
    if actual.strip() != settings.replace("\\n", "\n").encode("ascii"):
        raise RuntimeError("Original intro setting not verified")
    if guest_look and adb("exec-out", "cat", marker) != b"guest-v1":
        raise RuntimeError("Guest stick fixture not verified")
