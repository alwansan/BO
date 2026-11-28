# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import unittest
from pair_network import cleanup_commands, forwarding_commands


class PairNetworkTests(unittest.TestCase):
    def test_guest_loopback_reaches_host_server_via_distinct_runner_port(self):
        commands = forwarding_commands("emulator-5554", "emulator-5556")
        self.assertEqual(commands[0][-2:], ["tcp:24873", "tcp:24872"])
        self.assertEqual(commands[1][-2:], ["tcp:24872", "tcp:24873"])
        self.assertIn("--no-rebind", commands[0])
        self.assertEqual(cleanup_commands("emulator-5554", "emulator-5556")[0][-1], "tcp:24872")

    def test_refuses_real_phone_same_serial_and_port_collision(self):
        for host, guest, port in [("phone", "emulator-5556", 24873),
                                  ("emulator-5554", "emulator-5554", 24873),
                                  ("emulator-5554", "emulator-5556", 24872)]:
            with self.assertRaises(ValueError):
                forwarding_commands(host, guest, port)
