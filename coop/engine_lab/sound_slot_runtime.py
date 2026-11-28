"""Private original-engine observation runner; exports aggregate counts only."""
# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile


FIELDS = ("phase", "status", "records", "unique", "duplicate", "missing", "null",
          "outside", "interior", "reservation", "builder", "voice")
RELEASE_FIELDS = (
    "valid", "stateBefore", "stateAfter", "countBefore", "countAfter", "uniqueBefore",
    "clearedPlaybackAndFullWord", "reservationBitRemaining", "markerUnchanged",
    "changedUnrelated", "clearedRecords", "rowStarted", "rowCompleted", "rowEmpty",
    "rowNonempty", "rowInvalid", "sixRowsOrdered", "alZero", "alOne", "alOther",
    "ready", "lifetimeProven")


def release_observations(text):
    rows = []
    prefix = "BO_ANDROID_PRIVATE_SOUND_OWNER_RELEASE "
    for line in text.splitlines():
        if not line.startswith(prefix):
            continue
        payload = line[len(prefix):]
        if not re.fullmatch(r"\d+(?: \d+){21}", payload):
            raise ValueError("Malformed release observation")
        row = dict(zip(RELEASE_FIELDS, map(int, payload.split())))
        if any(value > 0xFFFFFFFF for value in row.values()):
            raise ValueError("Release observation overflow")
        for key in ("valid", "sixRowsOrdered", "alZero", "alOne", "alOther"):
            if row[key] > 1:
                raise ValueError("Invalid release category")
        if row["ready"] or row["lifetimeProven"]:
            raise ValueError("Read-only observer cannot claim readiness or lifetime")
        if row["countBefore"] > 16 or row["countAfter"] > 16 or row["uniqueBefore"] > 16:
            raise ValueError("Release collection exceeds bound")
        if any(row[key] > 37 for key in ("clearedPlaybackAndFullWord",
                                         "reservationBitRemaining", "markerUnchanged", "changedUnrelated")):
            raise ValueError("Release slot counts exceed manager")
        rows.append(row)
        if len(rows) > 32:
            raise ValueError("Release observer sample limit exceeded")
    return rows


def pool_continuity_observations(text):
    fields = ("phase", "category", "equal", "changed", "invalid", "generationSame",
              "rootSame", "poolSame", "slotsSame", "lifetimeProven", "ready", "reserved")
    rows = []
    prefix = "BO_ANDROID_PRIVATE_SOUND_POOL_CONTINUITY "
    for line in text.splitlines():
        if not line.startswith(prefix):
            continue
        payload = line[len(prefix):]
        if not re.fullmatch(r"\d+(?: \d+){11}", payload):
            raise ValueError("Malformed pool continuity observation")
        row = dict(zip(fields, map(int, payload.split())))
        if row["phase"] not in (2131, 2132, 2133) or row["category"] > 2:
            raise ValueError("Invalid pool observation category")
        if any(row[k] > 1 for k in fields[2:9]) or any(row[k] for k in fields[9:]):
            raise ValueError("Pool endpoint observation cannot claim lifetime or readiness")
        if row["equal"] + row["changed"] + row["invalid"] != 1:
            raise ValueError("Inconsistent pool observation")
        rows.append(row)
        if len(rows) > 16:
            raise ValueError("Pool observation limit exceeded")
    return rows


def summarize(text, exit_code):
    snapshots = []
    prefix = "BO_ANDROID_PRIVATE_SOUND_SLOT_SNAPSHOT "
    for line in text.splitlines():
        if not line.startswith(prefix):
            continue
        payload = line[len(prefix):]
        if not re.fullmatch(r"\d+(?: \d+){11}", payload):
            raise ValueError("Malformed aggregate sound observation")
        row = dict(zip(FIELDS, map(int, payload.split())))
        if (row["phase"] > 2 or row["status"] > 2
                or any(row[k] > 16 for k in FIELDS if k not in ("phase", "status", "missing"))
                or row["missing"] > 37):
            raise ValueError("Out-of-range sound observation")
        if row["status"] == 2 and row["unique"] + row["missing"] != 37:
            raise ValueError("Inconsistent slot membership counts")
        snapshots.append(row)
    def four(row, phase):
        return row["phase"] == phase and row["status"] == 2 and all(
            row[k] == 4 for k in ("records", "unique", "reservation", "builder", "voice"))
    return {
        "scope": "natural original P1 sound construction and binding observer only",
        "exitCode": exit_code,
        "timedOut": exit_code == 124,
        "engineCompletedSuccessfully": exit_code == 0,
        "minimumFrames": max(map(int, re.findall(r"renderer: frame (\d+),", text)), default=0),
        "signals": list(map(int, re.findall(r"^private signal=(\d+)$", text, re.M))),
        "jniWarnings": len(re.findall(r"WARNING in native method|JNI DETECTED ERROR", text)),
        "jvmSignalHandlerWarnings": len(re.findall(r"Warning: SIG[A-Z]+ handler modified!", text)),
        "jvmFatalErrorMarkers": len(re.findall(r"A fatal error has been detected", text)),
        "destroyedMutexWarnings": len(re.findall(
            r"FORTIFY: pthread_mutex_lock called on a destroyed mutex", text)),
        "snapshots": snapshots,
        "releaseObservations": release_observations(text),
        "poolContinuityObservations": pool_continuity_observations(text),
        "originalRestartQueued": "BO_ANDROID_PRIVATE_NATIVE_RESTART_QUEUED" in text,
        "originalRestartRelinkObserved": "BO_ANDROID_PRIVATE_CAMPAIGN_RESTART_ORDER_PASS" in text,
        "managerRootScopeObservations": len(re.findall(
            r"^BO_ANDROID_PRIVATE_SOUND_MANAGER_ROOT_SCOPE [01] [01] [01]$", text, re.M)),
        "managerRootGenerationObserved": bool(re.search(
            r"^BO_ANDROID_PRIVATE_SOUND_MANAGER_ROOT_SCOPE [01] 1 1$", text, re.M)),
        "naturalEmptyToFourAndBindingObserved": (
            any(r["phase"] == 0 and r["status"] == 2 and r["records"] == 0 for r in snapshots)
            and any(four(r, 1) for r in snapshots) and any(four(r, 2) for r in snapshots)),
        "lifetimeProven": False,
        "p2FiringVerified": False,
        "audioOutputVerified": False,
    }


def trial_environment(environment, restart=False):
    env = {k: v for k, v in environment.items() if not k.startswith("BO_HEADLESS_") and k != "SCRIPT"}
    env.update(BO_HEADLESS_P2_SOUND_SLOT_AUDIT="1", BO_HEADLESS_P2_SOUND_TABLE_SOURCE_AUDIT="1",
               BO_HEADLESS_ROOT_ARENA_TRACE="1", BO_HEADLESS_ISOLATE_IMMEDIATE="1",
               BO_HEADLESS_JAVA_HOSTED_RUNTIME="1")
    if restart:
        # Existing source-verified pause/menu restart path; no direct cleanup
        # guest calls. PROP_TRACE would return before the normal pause input.
        env.update(BO_HEADLESS_NATIVE_RESTART="1", BO_HEADLESS_P2_SOUND_RELEASE_AUDIT="1",
                   BO_HEADLESS_P2_SOUND_POOL_CONTINUITY="1")
    else:
        env.update(BO_HEADLESS_PROP_TRACE="1", BO_HEADLESS_PROP_STOCK_ONLY="1")
    return env


def run(args):
    if not 5 <= args.seconds <= 180:
        raise ValueError("Bounded trial duration required")
    args.output.mkdir(parents=True, exist_ok=False)
    classes = args.output / "classes"
    classes.mkdir()
    subprocess.run(["javac", "--release", "17", "-Xlint:all", "-Werror", "-d",
                    str(classes), str(args.launcher_source)], check=True, capture_output=True)
    env = trial_environment(os.environ, args.restart)
    # Existing JVM must load within its allowed host namespace. This is not an
    # APK permission change and the library copy never leaves private storage.
    with tempfile.NamedTemporaryFile(prefix="bo-sound-slots-", suffix=".so",
                                    dir=args.allowed_library_dir, delete=False) as target:
        target.write(args.library.read_bytes())
        copied = Path(target.name)
    try:
        with (args.output / "private-run.log").open("w") as log:
            result = subprocess.run(
                ["timeout", "-k", "3s", f"{args.seconds}s", "java", "-Xcheck:jni", "-Xint", "-Xmx128m",
                 "-XX:+UseSerialGC", "-XX:-UseCompressedOops", "-XX:-UseCompressedClassPointers",
                 "-cp", str(classes), "com.racas.black.coop.PrivateEngineLauncher",
                 str(copied), str(args.iso)], cwd=args.output, env=env, stdout=log, stderr=log)
    finally:
        copied.unlink()
    report = summarize((args.output / "private-run.log").read_text(errors="replace"), result.returncode)
    (args.output / "aggregate.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "launcher-source", "iso", "allowed-library-dir", "output"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--seconds", type=int, default=120)
    parser.add_argument("--restart", action="store_true",
                        help="Observe the lab's existing original menu restart; not P2 readiness")
    run(parser.parse_args())
