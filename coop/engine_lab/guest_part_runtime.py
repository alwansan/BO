"""Replay the existing private original-engine integrated PART adapter experiment.

No instrumentation, engine calls, source qualification or production activation
is added here. The supplied library must already contain the Work62 experiment.
Raw logs, ISO, TLS test identity and authored transition stay in private storage.
"""
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile


PREFIX = "BO_ANDROID_PRIVATE_"
MARKERS = (
    "PROP_LIVE_JNI_TLS_EVENT_DELIVERED",
    "INTEGRATED_ANDROID_PART_ADAPTER_APPLIED",
    "INTEGRATED_ABORT_BEFORE_WRITE_VERIFIED",
    "INTEGRATED_ABORT_AFTER_READBACK_QUARANTINED",
    "PROP_TRANSITION_SCOPE_AND_MISS_VERIFIED 1",
)


# Exact fixed-field diagnostic from PrivatePartAuthorityFixture.reportProgress.
# The fixture prints on advance(), before work for that phase, at most 32
# changes. This is a separate diagnostic, NOT an acceptance condition.
PROGRESS_PREFIX = "GUEST_PART_FIXTURE_PROGRESS"
PROGRESS_ROW = re.compile(
    r"GUEST_PART_FIXTURE_PROGRESS phase=([1-4]) host=([0-4]) guest=([0-4])"
    r" count=([0-4]) hostCommit=([01]) guestCommit=([01])")
# Keep these enum ordinals in sync with RoomSession.Phase.
ROOM_PHASES = ("IDLE", "CONNECTING", "HOSTING", "JOINED", "ERROR")
FIXTURE_PHASES = ("", "host-start", "guest-join-roster", "prepare-attest",
                  "both-commit")


def fixture_progress(text):
    rows = []
    for line in text.splitlines():
        if not line.startswith(PROGRESS_PREFIX):
            continue
        match = PROGRESS_ROW.fullmatch(line)
        if not match or len(rows) >= 32:
            return {"status": "invalid-or-ambiguous"}
        row = tuple(map(int, match.groups()))
        if ((not rows and row[0] != 1) or
                (rows and (row == rows[-1] or
                           row[0] not in (rows[-1][0], rows[-1][0] + 1)))):
            # A reset, missing phase, duplicate or multiple fixture instances
            # cannot be treated as a single observed sequence.
            return {"status": "invalid-or-ambiguous"}
        rows.append(row)
    if not rows:
        return {"status": "not-observed"}
    phase, host, guest, count, hc, gc = rows[-1]
    return {
        "status": "observed",
        "observedChanges": len(rows),
        "capReached": len(rows) == 32,
        "phasesObserved": [FIXTURE_PHASES[n] for n in sorted({r[0] for r in rows})],
        "lastObservation": {
            "phase": FIXTURE_PHASES[phase],
            "host": ROOM_PHASES[host], "guest": ROOM_PHASES[guest],
            "hostRosterCount": count, "hostCommitted": bool(hc),
            "guestCommitted": bool(gc),
        },
        "rootCauseProven": False,
    }


# Positive one-time boundaries from integrated advance(), independent of
# the existing 32-change progress cap. Steps 9 and 10 can occur in either
# order; 11 records the existing advance guard returning true (not atomic).
MILESTONE_PREFIX = "GUEST_PART_FIXTURE_MILESTONE"
MILESTONE_ROW = re.compile(r"GUEST_PART_FIXTURE_MILESTONE step=([1-9]|10|11)")
MILESTONE_NAMES = (
    "", "host-hosting-observed", "guest-joined-host-roster-two",
    "host-prepare-request-returned", "guest-exact-ticket-match",
    "host-stage-observation-returned", "guest-stage-observation-returned",
    "host-attest-returned-1", "guest-attest-returned-2",
    "host-commit-observed", "guest-commit-observed", "advance-guard-true",
)


def fixture_milestones(text):
    seen = set()
    for line in text.splitlines():
        if not line.startswith(MILESTONE_PREFIX):
            continue
        match = MILESTONE_ROW.fullmatch(line)
        if not match:
            return {"status": "invalid-or-ambiguous"}
        step = int(match[1])
        if (step in seen or
                (step <= 8 and step != len(seen) + 1) or
                (step >= 9 and not set(range(1, 9)).issubset(seen)) or
                (step == 11 and not {9, 10}.issubset(seen))):
            return {"status": "invalid-or-ambiguous"}
        seen.add(step)
    if not seen:
        return {"status": "not-observed"}

    def role(steps):
        observed = [MILESTONE_NAMES[n] for n in steps if n in seen]
        return {
            "lastPositive": observed[-1] if observed else None,
            "firstUnobserved": next((MILESTONE_NAMES[n] for n in steps
                                     if n not in seen), None),
        }

    return {
        "status": "observed",
        "scope": "integrated-fixture-positive-boundaries-not-android-chronology",
        "observedCount": len(seen),
        "host": role((1, 2, 3, 5, 7, 9)),
        "guest": role((2, 4, 6, 8, 10)),
        "advanceGuardObserved": 11 in seen,
        "rootCauseProven": False,
    }


def update_startup_coverage(text):
    prefix = "BO_GUEST_UPDATE_COVERAGE "
    counts = {}
    for line in text.splitlines():
        if not line.startswith(prefix):
            continue
        match = re.fullmatch(
            prefix + r"category=(interval|eligible|pollInside|pollOutside) count=([0-9]{1,4})",
            line)
        if not match:
            return {"status": "invalid"}
        category, value = match[1], int(match[2])
        expected = counts.get(category, 0) * 2 or 1
        if value != expected or value > 1024:
            return {"status": "invalid"}
        counts[category] = value
    return {"status": "observed" if counts else "not-observed", "minimumCounts": counts}


def summarize(text, exit_code, mode):
    # These are the existing private experiment's checks, not a new substitute
    # for source-backed identity, generation lease, original writer or ray test.
    seen = {marker: PREFIX + marker in text.splitlines() for marker in MARKERS}
    expected = {
        "matched": "INTEGRATED_ANDROID_PART_ADAPTER_APPLIED",
        "abort-before": "INTEGRATED_ABORT_BEFORE_WRITE_VERIFIED",
        "abort-readback": "INTEGRATED_ABORT_AFTER_READBACK_QUARANTINED",
    }[mode]
    signals = len(re.findall(r"^private signal=\d+$", text, re.M))
    jni = len(re.findall(r"WARNING in native method|JNI DETECTED ERROR", text))
    handlers = len(re.findall(
        r"Handler was modified!|Warning: SIG[A-Z]+ handler modified!", text))
    fatal = text.count("A fatal error has been detected")
    mutex = len(re.findall(r"FORTIFY:.*destroyed mutex", text))
    collision_required = mode != "abort-before"
    passed = (exit_code == 0 and not signals and not jni and not handlers
              and not fatal and not mutex
              and seen["PROP_LIVE_JNI_TLS_EVENT_DELIVERED"] and seen[expected]
              and (not collision_required
                   or seen["PROP_TRANSITION_SCOPE_AND_MISS_VERIFIED 1"]))
    if mode != "matched" and seen["INTEGRATED_ANDROID_PART_ADAPTER_APPLIED"]:
        passed = False
    gate_rows = [line for line in text.splitlines()
                 if line.startswith("BO_GUEST_SCENE_GATE ")]
    gate_changes = []
    gate_valid = len(gate_rows) <= 32
    for line in gate_rows[:32]:
        match = re.fullmatch(r"BO_GUEST_SCENE_GATE mask=(\d+) chainBucket=([012])(?: chainCount=(\d+))?(?: admittedSamples=(\d+))?", line)
        if not match or int(match[1]) > 63 or (match[3] is not None and int(match[3]) > 30) or (match[4] is not None and int(match[4]) > 240):
            gate_valid = False
            continue
        row = {"mask": int(match[1]), "chainBucket": int(match[2])}
        if match[3] is not None:
            row["chainCount"] = int(match[3])
        if match[4] is not None:
            row["admittedSamples"] = int(match[4])
        gate_changes.append(row)
    bootstrap_masks = [int(value) for value in re.findall(
        r"^BO_GUEST_BOOTSTRAP mask=(\d+)$", text, re.M)]
    bootstrap_valid = len(bootstrap_masks) <= 16 and all(value <= 15 for value in bootstrap_masks)
    movie_rows = re.findall(
        r"original_skip_video stage=([01]) pressed=([01]) skipoption=([01]) "
        r"background=([01]) state=([012]) intro=([01])(?:\s|$)", text)
    return {
        "scope": "Work62 original-engine integrated adapter; fixture guest launch chronology",
        "nativeSceneGateDiagnostic": {
            "status": ("invalid" if not gate_valid else
                       "observed" if gate_changes else "not-observed"),
            "changes": gate_changes,
            "changesAdmission": False,
        },
        "eyeAdmissionReasons": [int(value) for value in re.findall(
            r"^BO_GUEST_EYE_ADMISSION reason=([013456])$", text, re.M)][:32],
        "bootstrapDiagnostic": {
            "status": ("invalid" if not bootstrap_valid else
                       "observed" if bootstrap_masks else "not-observed"),
            "masks": bootstrap_masks[:16] if bootstrap_valid else [],
            "changesAdmission": False,
        },
        "updateStartupCoverage": update_startup_coverage(text),
        "originalMovieGateDiagnostic": {
            "status": ("invalid" if len(movie_rows) > 32 else
                       "observed" if movie_rows else "not-observed"),
            "changes": [dict(zip(("stage","pressed","skipOption","background","state","intro"),
                                 map(int, row))) for row in movie_rows[:32]],
            "changesAdmission": False,
        },
        "connectionErrorCategories": list(dict.fromkeys(
            int(value) for value in re.findall(
                r"^GUEST_PART_CONNECTION_ERROR category=(10|[0-9])$", text, re.M)))[:16],
        "mode": mode, "passed": passed, "exitCode": exit_code,
        "signalCount": signals, "jniWarnings": jni, "handlerWarnings": handlers,
        "terminationSignal": -exit_code if exit_code < 0 else 0,
        "jvmFatalErrors": fatal, "destroyedMutexWarnings": mutex,
        "minimumFrames": max(map(int, re.findall(r"renderer: frame (\d+),", text)), default=0),
        "observed": seen,
        "fixtureProgress": fixture_progress(text),
        "fixtureMilestones": fixture_milestones(text),
        "sceneReadbacks": [list(map(int, row.split())) for row in re.findall(
            r"^BO_ANDROID_PRIVATE_STOCK_SCENE_READBACK ([01](?: [01]){5})$", text, re.M)][-16:],
        "integratedCheckpoints": [list(map(int, row.split())) for row in re.findall(
            r"^BO_ANDROID_PRIVATE_INTEGRATED_PART_CHECK ([1-4] \d+ [01] [01] [01])$",
            text, re.M)][-16:],
        "androidActivityChronologyVerified": False,
        "twoDeviceSharedWorldVerified": False, "productionEnabled": False,
    }


def trial_environment(base, args):
    env = {k: v for k, v in base.items()
           if not k.startswith(("BO_HEADLESS_", "BO_PRIVATE_PROP_")) and k != "SCRIPT"}
    env.update(
        BO_HEADLESS_PROP_TRACE="1", BO_HEADLESS_PROP_COLLISION_TRIAL="1",
        BO_HEADLESS_PROP_INTEGRATED_ADAPTER="1", BO_HEADLESS_PROP_LIVE_JNI="1",
        BO_HEADLESS_CONTROL_JNI_CLASSES=str(args.classes.resolve()),
        BO_HEADLESS_CONTROL_TEST_IDENTITY=str(args.identity.resolve()),
        BO_HEADLESS_PROP_WRITE_LEASE="1", BO_HEADLESS_ISOLATE_IMMEDIATE="1",
        BO_HEADLESS_JAVA_HOSTED_RUNTIME="1",
        BO_HEADLESS_PROP_GEOMETRY_QUERY="1",
        BO_HEADLESS_PROP_GEOMETRY_SINGLE_SAMPLE="1",
        BO_HEADLESS_PROP_DEPLETION_SURVEY="1",
        BO_HEADLESS_PROP_TARGET_RAY_HIT="1",
        BO_HEADLESS_PROP_TRANSITION_TRANSFER=str(args.transition.resolve()),
        BO_HEADLESS_PROP_TRANSITION_CONSUMER="1",
        BO_HEADLESS_PROP_TRANSITION_TLS_VALUES="1",
    )
    if args.mode == "abort-before":
        env["BO_HEADLESS_PROP_ABORT_BEFORE"] = "1"
    elif args.mode == "abort-readback":
        env["BO_HEADLESS_PROP_ABORT_READBACK"] = "1"
    if getattr(args, "poll_startup", False):
        env["BO_HEADLESS_SOURCE_POLLED_STARTUP"] = "1"
    if getattr(args, "update_startup", False):
        env["BO_HEADLESS_SOURCE_UPDATE_STARTUP"] = "1"
    return env


def run(args):
    if not 5 <= args.seconds <= 180:
        raise ValueError("Trial duration must be 5..180 seconds")
    for path in (args.library, args.identity, args.transition, args.iso):
        if not path.is_file():
            raise ValueError("A required private experiment input is missing")
    if not args.classes.is_dir():
        raise ValueError("Existing compiled Work62 TLS fixture classes required")
    library = args.library.read_bytes()
    if getattr(args, "update_startup", False) and (
            b"BO_GUEST_UPDATE_COVERAGE category=%s count=%u" not in library):
        raise ValueError("The supplied library was not built with private update startup")
    args.output.mkdir(parents=True, exist_ok=False)
    env = trial_environment(os.environ, args)
    with tempfile.NamedTemporaryFile(prefix="bo-guest-part-", suffix=".so",
                                     dir=args.allowed_library_dir, delete=False) as target:
        target.write(library)
        copied = Path(target.name)
    try:
        with (args.output / "private-run.log").open("w") as log:
            result = subprocess.run([
                "timeout", "-k", "3s", f"{args.seconds}s",
                str(getattr(args, "java", None) or "java"),
                "-Xcheck:jni", "-Xint", "-Xmx128m", "-XX:+UseSerialGC",
                "-XX:-UseCompressedOops", "-XX:-UseCompressedClassPointers",
                "-cp", str(args.classes.resolve()),
                "com.racas.black.coop.PrivateEngineLauncher",
                str(copied.resolve()), str(args.iso.resolve()),
            ], cwd=args.output, env=env, stdout=log, stderr=log)
    finally:
        copied.unlink()
    report = summarize((args.output / "private-run.log").read_text(errors="replace"),
                       result.returncode, args.mode)
    (args.output / "aggregate.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report))
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "classes", "identity", "transition", "iso",
                 "allowed-library-dir", "output"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--mode", choices=("matched", "abort-before", "abort-readback"),
                        default="matched")
    parser.add_argument("--seconds", type=int, default=125)
    parser.add_argument("--java", type=Path,
                        help="Explicit JVM executable matching the private library host ABI")
    startup = parser.add_mutually_exclusive_group()
    startup.add_argument("--update-startup", action="store_true",
                         help="Use a private library built with --update-startup")
    startup.add_argument("--poll-startup", action="store_true",
                        help="Disposable lab only: finite source-polled startup inputs")
    raise SystemExit(run(parser.parse_args()))
