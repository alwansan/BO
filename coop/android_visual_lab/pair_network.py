"""Explicit loopback-only Android emulator transport; no emulator LAN assumptions."""
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import re


def forwarding_commands(host, guest, bridge_port=24873):
    if (not re.fullmatch(r"emulator-\d+", host)
            or not re.fullmatch(r"emulator-\d+", guest) or host == guest):
        raise ValueError("Two distinct disposable emulator serials required")
    if not 1024 <= bridge_port <= 65535 or bridge_port == 24872:
        raise ValueError("Separate unprivileged bridge port required")
    # Guest localhost:24872 -> adb reverse -> runner localhost:24873
    # -> adb forward -> host emulator's actual room server :24872.
    return [
        ["adb", "-s", host, "forward", "--no-rebind", f"tcp:{bridge_port}", "tcp:24872"],
        ["adb", "-s", guest, "reverse", "--no-rebind", "tcp:24872", f"tcp:{bridge_port}"],
    ]


def cleanup_commands(host, guest, bridge_port=24873):
    forwarding_commands(host, guest, bridge_port)
    return [
        ["adb", "-s", guest, "reverse", "--remove", "tcp:24872"],
        ["adb", "-s", host, "forward", "--remove", f"tcp:{bridge_port}"],
    ]
