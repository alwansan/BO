"""One bounded exact-library diagnostic; ptrace passes target signals unchanged.

Raw thread identifiers remain in private trace files. No register, stack, memory,
signal address or game bytes are read. A signal stop alone is NOT a fatal fault.
"""
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import argparse
import ctypes
import errno
import json
import os
from pathlib import Path
import signal
import tempfile

from guest_part_runtime import summarize, trial_environment

TRACEME, CONT, SETOPTIONS, GETEVENTMSG, GETSIGINFO = 0, 7, 0x4200, 0x4201, 0x4202
TRACECLONE, TRACEEXEC, TRACEEXIT, EXITKILL = 8, 16, 64, 0x100000
WALL = 0x40000000
libc = ctypes.CDLL(None, use_errno=True)
libc.ptrace.restype = ctypes.c_long


def ptrace(request, tid, data=0):
    result = libc.ptrace(ctypes.c_uint(request), ctypes.c_int(tid),
                         ctypes.c_void_p(), ctypes.c_void_p(data))
    if result == -1:
        raise OSError(ctypes.get_errno(), "ptrace")
    return result


def classify(events, observations, exit_code, timed_out):
    owner = {r[1] for r in observations if r[0] in (1, 2, 3, 4, 5)}
    deliveries = [e for e in events if e["kind"] == "delivery"]
    fatal = -exit_code if exit_code < 0 and not timed_out else 0
    candidates = [e for e in deliveries if e["signal"] == fatal] if fatal else []
    last = candidates[-1] if candidates else None
    # Require signal delivery followed by the SAME thread's signal exit event.
    # Successful JVM-handled SIGSEGV stops without terminal exit do not qualify.
    terminal = bool(last and any(
        e["kind"] == "exit-event" and e["tid"] == last["tid"]
        and os.WIFSIGNALED(e["status"]) and os.WTERMSIG(e["status"]) == fatal
        and e["sequence"] > last["sequence"] for e in events))
    role = ("jni-owner" if last["tid"] in owner else "other-thread") if terminal and owner else "unresolved"
    return {
        "timedOut": timed_out, "terminationSignal": fatal,
        "deliveredSegvStops": sum(e["signal"] == signal.SIGSEGV for e in deliveries),
        "deliveredAbortStops": sum(e["signal"] == signal.SIGABRT for e in deliveries),
        "terminalSignalChainObserved": terminal,
        "terminalFaultRole": role,
        "terminalDeliveryCategory": (
            "memory-fault" if last.get("code") in (1, 2) and fatal == signal.SIGSEGV
            else "user-generated" if last.get("code", 1) <= 0
            else "kernel-other") if terminal else "unresolved",
        "jniOwnerObserved": bool(owner),
        "observerRecords": [[r[0], *r[2:]] for r in observations],
        "faultCauseProven": False,
    }


def run(args):
    if not 1 <= args.seconds <= 125:
        raise ValueError("Diagnostic bound must be 1..125 seconds")
    args.output.mkdir(parents=True, exist_ok=False)
    copied = []
    trace = (args.output / "private-signals.log").open("w")
    observations_file = (args.output / "private-dispositions.log").open("w")
    log = (args.output / "private-run.log").open("w")
    events = []
    timed_out = False
    child = None
    exit_code = None
    try:
        for source in (args.observer, args.library):
            with tempfile.NamedTemporaryFile(prefix="bo-guestpart-trace-", suffix=".so",
                                             dir=args.allowed_library_dir, delete=False) as out:
                out.write(source.read_bytes())
                copied.append(Path(out.name))
        env = trial_environment(os.environ, args)
        env["LD_PRELOAD"] = str(copied[0])
        env["BO_GUEST_PART_TRACE_FD"] = str(observations_file.fileno())
        os.set_inheritable(observations_file.fileno(), True)
        java = Path("/data/data/com.termux/files/usr/bin/java")
        command = [str(java), "-Xcheck:jni", "-Xint", "-Xmx128m",
                   "-XX:+UseSerialGC", "-XX:-UseCompressedOops",
                   "-XX:-UseCompressedClassPointers", "-cp", str(args.classes.resolve()),
                   "com.racas.black.coop.PrivateEngineLauncher",
                   str(copied[1]), str(args.iso.resolve())]
        # Python-only injection for a native signal passthrough self-test.
        # Not exposed as a gameplay CLI or accepted as original-engine proof.
        command = getattr(args, "_test_command", None) or command
        (args.output / "private-command.json").write_text(json.dumps(command) + "\n")
        child = os.fork()
        if child == 0:
            try:
                os.setsid()
                os.chdir(args.output)
                os.dup2(log.fileno(), 1)
                os.dup2(log.fileno(), 2)
                ptrace(TRACEME, 0)
                os.kill(os.getpid(), signal.SIGSTOP)
                os.execve(command[0], command, env)
            finally:
                os._exit(127)
        _, status = os.waitpid(child, 0)
        if not os.WIFSTOPPED(status):
            raise RuntimeError("Target did not enter initial trace stop")
        ptrace(SETOPTIONS, child, TRACECLONE | TRACEEXEC | TRACEEXIT | EXITKILL)
        ptrace(CONT, child)
        def deadline(_sig, _frame):
            nonlocal timed_out
            timed_out = True
            try:
                os.killpg(child, signal.SIGKILL)
            except ProcessLookupError:
                pass
        old_alarm = signal.signal(signal.SIGALRM, deadline)
        signal.setitimer(signal.ITIMER_REAL, args.seconds)
        try:
            while True:
                try:
                    tid, status = os.waitpid(-1, WALL)
                except ChildProcessError:
                    break
                if os.WIFEXITED(status) or os.WIFSIGNALED(status):
                    if tid == child:
                        exit_code = os.waitstatus_to_exitcode(status)
                    continue
                if not os.WIFSTOPPED(status):
                    continue
                sig = os.WSTOPSIG(status)
                event = status >> 16
                deliver = 0
                previous_count = len(events)
                if event:
                    if event == 6:  # PTRACE_EVENT_EXIT
                        code = ctypes.c_ulong()
                        ptrace(GETEVENTMSG, tid, ctypes.addressof(code))
                        events.append(dict(kind="exit-event", tid=tid,
                                           status=code.value, sequence=len(events)))
                elif sig != signal.SIGSTOP:
                    info = (ctypes.c_int * 32)()
                    ptrace(GETSIGINFO, tid, ctypes.addressof(info))
                    events.append(dict(kind="delivery", tid=tid, signal=sig,
                                       code=info[2], sequence=len(events)))
                    deliver = sig  # including JVM intentional SIGSEGV: unmodified
                if len(events) != previous_count:
                    trace.write(json.dumps(events[-1]) + "\n")
                trace.flush()
                try:
                    ptrace(CONT, tid, deliver)
                except OSError as error:
                    if error.errno != errno.ESRCH:
                        raise
        finally:
            signal.setitimer(signal.ITIMER_REAL, 0)
            signal.signal(signal.SIGALRM, old_alarm)
    finally:
        trace.close()
        observations_file.close()
        log.close()
        for path in copied:
            path.unlink()
    observations = []
    for row in (args.output / "private-dispositions.log").read_text().splitlines():
        if row.startswith("GUEST_PART_SIGNAL "):
            observations.append(list(map(int, row.split()[1:])))
    if exit_code is None:
        raise RuntimeError("No terminal root-process status")
    text = (args.output / "private-run.log").read_text(errors="replace")
    report = summarize(text, exit_code, args.mode)
    if getattr(args, "_test_command", None):
        report["scope"] = "tracer self-test only; no original engine evidence"
    report["diagnostic"] = classify(events, observations, exit_code, timed_out)
    (args.output / "aggregate.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("observer", "library", "classes", "identity", "transition", "iso",
                 "allowed-library-dir", "output"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--mode", choices=("matched", "abort-before", "abort-readback"),
                        default="abort-before")
    parser.add_argument("--seconds", type=int, default=125)
    run(parser.parse_args())
