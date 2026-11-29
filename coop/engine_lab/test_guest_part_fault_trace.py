# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import signal
import unittest
from guest_part_fault_trace import classify


class FaultTraceTest(unittest.TestCase):
    def test_jvm_intentional_segv_is_not_terminal(self):
        events = [dict(kind="delivery", tid=10, signal=signal.SIGSEGV, sequence=0)]
        report = classify(events, [], 0, False)
        self.assertFalse(report["terminalSignalChainObserved"])
        self.assertEqual(report["terminalFaultRole"], "unresolved")

    def test_terminal_thread_must_match_last_delivery(self):
        observations = [[3, 10, 0, 0, 0, 1, 0, 1]]
        events = [dict(kind="delivery", tid=10, signal=11, sequence=0),
                  dict(kind="exit-event", tid=20, status=11, sequence=1)]
        self.assertFalse(classify(events, observations, -11, False)["terminalSignalChainObserved"])
        events.append(dict(kind="exit-event", tid=10, status=11, sequence=2))
        report = classify(events, observations, -11, False)
        self.assertEqual(report["terminalFaultRole"], "jni-owner")
        self.assertNotIn("tid", str(report))
        self.assertEqual(report["observerRecords"][0], [3, 0, 0, 0, 1, 0, 1])

    def test_other_thread_and_timeout_not_cause(self):
        events = [dict(kind="delivery", tid=20, signal=11, sequence=0),
                  dict(kind="exit-event", tid=20, status=11, sequence=1)]
        report = classify(events, [[3, 10, 0, 0, 0, 1, 0, 1]], -11, False)
        self.assertEqual(report["terminalFaultRole"], "other-thread")
        self.assertFalse(report["faultCauseProven"])
        self.assertFalse(classify(events, [], -9, True)["terminalSignalChainObserved"])


if __name__ == "__main__":
    unittest.main()
