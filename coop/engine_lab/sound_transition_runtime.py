# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""Bounded private natural restart/transition experiment, aggregate output only."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
from natural_sound_init_runtime import summarize as init_summary
from sound_slot_runtime import trial_environment

FIELDS=("initialized","capacitySamples","requestedMax","unreservedHintMax",
        "helperReserved","helperUnowned","ownedReserved","published","detached",
        "released","recordCleared","chainComplete","rejected","ambiguous",
        "readFailed","resourceChanged","rootLifetimeProven","p2OwnershipProven",
        "factoryCapacityProven")
PREFIX="BO_ANDROID_PRIVATE_SOUND_TRANSITIONS "


def summarize(text,exit_code):
    result=init_summary(text,exit_code)
    snapshots=[]
    for line in text.splitlines():
        if not line.startswith(PREFIX):
            continue
        payload=line[len(PREFIX):]
        if not re.fullmatch(r"\d+(?: \d+){18}",payload):
            raise ValueError("malformed transition report")
        row=dict(zip(FIELDS,map(int,payload.split())))
        if any(v>0xFFFFFFFF for v in row.values()) or any(row[k] for k in FIELDS[-3:]):
            raise ValueError("transition overflow or unsupported ownership claim")
        if row["requestedMax"]>16 or row["unreservedHintMax"]>37 or len(snapshots)>=132:
            raise ValueError("transition observation bounds")
        if snapshots and any(row[k]<snapshots[-1][k] for k in FIELDS):
            raise ValueError("transition counter rollback")
        snapshots.append(row)
    lines=text.splitlines()
    frames=[i for i,line in enumerate(lines) if re.search(r"renderer: frame \d+,",line)]
    warnings=[i for i,line in enumerate(lines)
              if "FORTIFY: pthread_mutex_lock called on a destroyed mutex" in line]
    result.update(
        scope="natural source-site reservation/publication/detach/release only",
        transitionSnapshots=len(snapshots),
        transitions=snapshots[-1] if snapshots else {},
        factoryCapacityProven=False,
        minimumFrames=max(map(int,re.findall(r"renderer: frame (\d+),",text)),default=0),
        originalRestartQueued="BO_ANDROID_PRIVATE_NATIVE_RESTART_QUEUED" in text,
        originalRestartRelinkObserved="BO_ANDROID_PRIVATE_CAMPAIGN_RESTART_ORDER_PASS" in text,
        destroyedMutexWarnings=len(warnings),
        destroyedMutexWarningsAfterLastObservedFrame=bool(
            warnings and frames and min(warnings)>max(frames)))
    return result


def run(args):
    if not 5<=args.seconds<=120:
        raise ValueError("bounded trial duration required")
    args.output.mkdir(parents=True,exist_ok=False)
    classes=args.output/"classes"
    classes.mkdir()
    subprocess.run(["javac","--release","17","-Xlint:all","-Werror","-d",
                    str(classes),str(args.launcher_source)],check=True,capture_output=True)
    env=trial_environment(os.environ,restart=True)
    env.update(BO_HEADLESS_NATURAL_SOUND_INIT="1",BO_HEADLESS_SOUND_TRANSITIONS="1")
    with tempfile.NamedTemporaryFile(prefix="bo-sound-transitions-",suffix=".so",
            dir=args.allowed_library_dir,delete=False) as target:
        target.write(args.library.read_bytes())
        copied=Path(target.name)
    try:
        with (args.output/"private-run.log").open("w") as log:
            process=subprocess.run(["timeout","-k","3s",f"{args.seconds}s",
                "java","-Xcheck:jni","-Xint","-Xmx128m","-XX:+UseSerialGC",
                "-XX:-UseCompressedOops","-XX:-UseCompressedClassPointers","-cp",
                str(classes),"com.racas.black.coop.PrivateEngineLauncher",
                str(copied),str(args.iso)],cwd=args.output,env=env,stdout=log,stderr=log)
    finally:
        copied.unlink()
    result=summarize((args.output/"private-run.log").read_text(errors="replace"),process.returncode)
    (args.output/"aggregate.json").write_text(json.dumps(result,indent=2)+"\n")
    print(json.dumps(result))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("library","launcher-source","iso","allowed-library-dir","output"):
        parser.add_argument("--"+name,type=Path,required=True)
    parser.add_argument("--seconds",type=int,default=120)
    run(parser.parse_args())
