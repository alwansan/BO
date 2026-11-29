# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Bounded private JVM original-engine run; only aggregate initialization output."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
from sound_slot_runtime import trial_environment

FIELDS = ("completed", "helpers", "uniqueVoice", "uniqueParams", "uniqueMap",
          "nullResources", "duplicateSlots", "duplicateResources", "priorEpochMatches",
          "invalid", "rootSame", "ledgerPresent", "ledgerSame", "rootLifetimeProven")
PREFIX = "BO_ANDROID_PRIVATE_NATURAL_SOUND_INIT "


def summarize(text, exit_code):
    rows = []
    for line in text.splitlines():
        if not line.startswith(PREFIX):
            continue
        payload = line[len(PREFIX):]
        if not re.fullmatch(r"\d+(?: \d+){13}", payload):
            raise ValueError("malformed initialization aggregate")
        row = dict(zip(FIELDS, map(int, payload.split())))
        if any(row[k] > 1 for k in ("completed", "rootSame", "ledgerPresent", "ledgerSame")):
            raise ValueError("invalid initialization category")
        if any(row[k] > 37 for k in ("helpers", "uniqueVoice", "uniqueParams", "uniqueMap")):
            raise ValueError("initialization collection exceeds bound")
        if row["rootLifetimeProven"] or any(v > 0xFFFFFFFF for v in row.values()):
            raise ValueError("invalid lifetime claim or overflow")
        rows.append(row)
        if len(rows) > 4:
            raise ValueError("initialization event bound exceeded")
    return {
        "scope": "natural original initializer resource uniqueness only",
        "exitCode": exit_code, "timedOut": exit_code == 124,
        "initializations": rows,
        "natural37ResourceSetsUnique": any(
            r["completed"] and r["helpers"] == 37 and
            all(r[k] == 37 for k in ("uniqueVoice", "uniqueParams", "uniqueMap")) and
            not any(r[k] for k in ("nullResources", "duplicateSlots",
                                   "duplicateResources", "invalid")) and r["rootSame"]
            for r in rows),
        "rootLifetimeProven": False, "p2OwnershipProven": False,
        "reservationTransitionProven": False,
        "jniWarnings": len(re.findall(r"WARNING in native method|JNI DETECTED ERROR", text)),
        "jvmSignalHandlerWarnings": len(re.findall(r"Warning: SIG[A-Z]+ handler modified!", text)),
        "jvmFatalErrorMarkers": text.count("A fatal error has been detected"),
    }


def run(args):
    if not 5 <= args.seconds <= 120:
        raise ValueError("bounded trial duration required")
    args.output.mkdir(parents=True, exist_ok=False)
    classes = args.output / "classes"
    classes.mkdir()
    subprocess.run(["javac", "--release", "17", "-Xlint:all", "-Werror", "-d",
                    str(classes), str(args.launcher_source)], check=True, capture_output=True)
    env = trial_environment(os.environ)
    env["BO_HEADLESS_NATURAL_SOUND_INIT"] = "1"
    # trial_environment removes FIRE/AUDIO_BYPASS and retains the reviewed
    # Java-hosted signal policy. No new engine constructor is requested.
    with tempfile.NamedTemporaryFile(prefix="bo-natural-init-", suffix=".so",
                                     dir=args.allowed_library_dir, delete=False) as target:
        target.write(args.library.read_bytes())
        copied = Path(target.name)
    try:
        with (args.output / "private-run.log").open("w") as log:
            result = subprocess.run(
                ["timeout", "-k", "3s", f"{args.seconds}s", "java", "-Xcheck:jni",
                 "-Xint", "-Xmx128m", "-XX:+UseSerialGC", "-XX:-UseCompressedOops",
                 "-XX:-UseCompressedClassPointers", "-cp", str(classes),
                 "com.racas.black.coop.PrivateEngineLauncher", str(copied), str(args.iso)],
                cwd=args.output, env=env, stdout=log, stderr=log)
    finally:
        copied.unlink()
    report = summarize((args.output / "private-run.log").read_text(errors="replace"),
                       result.returncode)
    (args.output / "aggregate.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("library", "launcher-source", "iso", "allowed-library-dir", "output"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--seconds", type=int, default=120)
    run(parser.parse_args())
