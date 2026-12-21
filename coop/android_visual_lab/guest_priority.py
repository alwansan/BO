# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Verify that the guest emulator inherits the runner's launch priority."""
import os
import sys


def launch(argv):
    if argv[1:5] != ["-avd", "black-coop-guest", "-port", "5556"]:
        raise ValueError("Unexpected guest fixture")
    if os.getpriority(os.PRIO_PROCESS, 0) != os.getpriority(os.PRIO_PROCESS, os.getppid()):
        raise RuntimeError("Guest launch priority differs from parent")
    print("BO_GUEST_LAUNCH_NICE_DELTA=0", flush=True)
    os.execv(argv[0], argv)


if __name__ == "__main__":
    launch(sys.argv[1:])
