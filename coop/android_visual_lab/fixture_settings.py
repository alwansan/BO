"""Settings for a fresh disposable VM only; never overwrite an existing profile."""
from runner import require_emulator_fixture
import re
import shlex


def enable_original_intro_skip(adb, serial, package):
    require_emulator_fixture(serial, adb("shell", "getprop", "ro.kernel.qemu"))
    if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*(?:\.[A-Za-z0-9_]+)+", package):
        raise ValueError("Invalid fixture package")
    folder = f"/sdcard/Android/data/{package}/files"
    path = folder + "/black.toml"
    command = (f"test ! -e {path} && mkdir -p {folder} && "
               f"printf 'skip_intros = true\\n' > {path}")
    # run-as does not inherit the app process's external-storage mount access.
    # The emulator's ordinary ADB shell can provision this one absent fixture
    # file without root, chmod, SELinux changes, or changing game permissions.
    adb("shell", "sh", "-c", shlex.quote(command))
    actual = adb("exec-out", "cat", path)
    if actual.strip() != b"skip_intros = true":
        raise RuntimeError("Original intro setting not verified")
