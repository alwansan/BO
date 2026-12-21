# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import os
from pathlib import Path
import subprocess
import sys
import unittest
from unittest.mock import patch

import guest_priority


@unittest.skipUnless(sys.platform.startswith("linux"), "Linux emulator runner")
class GuestLaunchTest(unittest.TestCase):
    args = ["emulator", "-avd", "black-coop-guest", "-port", "5556"]

    def test_child_only(self):
        before = os.getpriority(os.PRIO_PROCESS, 0)
        result = subprocess.check_output(
            [sys.executable, str(Path(guest_priority.__file__)), "/bin/echo", *self.args[1:], "-no-window"],
            text=True)
        self.assertEqual(result.splitlines(), ["BO_GUEST_LAUNCH_NICE_DELTA=3",
                                                "-avd black-coop-guest -port 5556 -no-window"])
        self.assertEqual(os.getpriority(os.PRIO_PROCESS, 0), before)

    def test_wrong_port_and_clamped_priority_block_launch(self):
        with patch("guest_priority.os.execv") as execute, patch("guest_priority.os.nice") as nice:
            with self.assertRaises(ValueError):
                guest_priority.launch(self.args[:-1] + ["5554"])
            nice.assert_not_called()
            with patch("guest_priority.os.getpriority", side_effect=[18, 19]):
                with self.assertRaises(RuntimeError):
                    guest_priority.launch(self.args)
            nice.assert_called_once_with(3)
            execute.assert_not_called()
