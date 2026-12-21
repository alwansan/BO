# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Lower only the disposable guest emulator's launch priority on Linux CI."""
import os
import sys


def launch(argv):
    if argv[1:5] != ["-avd", "black-coop-guest", "-port", "5556"]:
        raise ValueError("Unexpected guest fixture")
    before = os.getpriority(os.PRIO_PROCESS, 0)
    os.nice(3)
    if os.getpriority(os.PRIO_PROCESS, 0) != before + 3:
        raise RuntimeError("Guest launch priority not verified")
    print("BO_GUEST_LAUNCH_NICE_DELTA=3", flush=True)
    os.execv(argv[0], argv)


if __name__ == "__main__":
    launch(sys.argv[1:])
