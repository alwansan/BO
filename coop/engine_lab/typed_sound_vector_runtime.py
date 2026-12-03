# Copyright 2026 BO-COOP contributors. SPDX-License-Identifier: MIT
"""One bounded original stock/restart trial with typed owner-vector counters."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile
from sound_slot_runtime import trial_environment
from sound_transition_runtime import summarize as base_summary

KINDS=("vector84","vector144","vector14C","pool12")
FIELDS=("initialized","unknownAcquired")+tuple(
    kind+op for op in ("Acquired","Published","WordCleared","Retired") for kind in KINDS
)+("releaseThenNewOwner","crossKindReuse","rejected","ambiguous","readFailures",
   "resourceChanges","modelFree","unknownHeld","rootLifetimeProven","p2OwnershipProven",
   "factoryCapacityProven")
REASONS=("epoch","slotBound","resourceIdentity","ownerRecordBound","readFailure",
         "pairMismatch","flags","missingRelease","ownerMismatch","recordValue",
         "missingPublication","missingWordClear","unknownOwner","bound","unprovenRetirement")
PREFIX="BO_ANDROID_PRIVATE_TYPED_SOUND "
V2_PREFIX="BO_ANDROID_PRIVATE_TYPED_SOUND_V2 "
V2_FIELDS=tuple("releaseThenDifferentOwnerAddress" if k=="releaseThenNewOwner" else k for k in FIELDS)
V3_PREFIX="BO_ANDROID_PRIVATE_TYPED_SOUND_V3 "
V3_FIELDS=V2_FIELDS[:-3]+("unknownWordCleared","typedWordClearWithoutOwner",
                         "untrackedWordCleared","quarantinedSlots")+V2_FIELDS[-3:]
CALLER_GROUPS=66
CALLER_COUNTS=tuple(tuple(f"caller{op}{n}" for n in range(CALLER_GROUPS))
                    for op in ("Acquired","Held","Quarantined"))
V4_PREFIX="BO_ANDROID_PRIVATE_TYPED_SOUND_V4 "
V4_FIELDS=V3_FIELDS[:-3]+sum(CALLER_COUNTS,())+V3_FIELDS[-3:]


def summarize(text,exit_code):
    result=base_summary(text,exit_code)
    rows=[]
    schema=0
    for line in text.splitlines():
        if line.startswith(V4_PREFIX):
            prefix,fields,version=V4_PREFIX,V4_FIELDS,4
        elif line.startswith(V3_PREFIX):
            prefix,fields,version=V3_PREFIX,V3_FIELDS,3
        elif line.startswith(V2_PREFIX):
            prefix,fields,version=V2_PREFIX,V2_FIELDS,2
        elif line.startswith(PREFIX):
            prefix,fields,version=PREFIX,FIELDS,1
        else:
            continue
        if schema and schema!=version:
            raise ValueError("mixed typed sound schemas")
        schema=version
        payload=line[len(prefix):]
        if not re.fullmatch(r"\d+(?: \d+){"+str(len(fields)-1)+r"}",payload):
            raise ValueError("malformed typed sound aggregate")
        row=dict(zip(fields,map(int,payload.split())))
        if (any(v>0xFFFFFFFF for v in row.values()) or
            any(row[k] for k in FIELDS[-3:]) or
            row["modelFree"]+row["unknownHeld"]+row.get("quarantinedSlots",0)>37 or len(rows)>=516):
            raise ValueError("typed sound bounds/unsupported lifetime claim")
        if version>=3 and row["quarantinedSlots"]>sum(row[k] for k in (
                "unknownWordCleared","typedWordClearWithoutOwner","untrackedWordCleared")):
            raise ValueError("unexplained quarantine")
        if version==4:
            acquired,held,quarantined=([row[k] for k in group] for group in CALLER_COUNTS)
            if (sum(acquired)!=row["unknownAcquired"] or sum(held)!=row["unknownHeld"] or
                sum(quarantined)>min(row["quarantinedSlots"],row["unknownWordCleared"]) or
                any(h+q>a for a,h,q in zip(acquired,held,quarantined))):
                raise ValueError("unreconciled anonymous caller groups")
        rows.append(row)
    from typed_sound_vector_instrument import SPEC
    allowed={int(site,16) for site in SPEC}
    events={}
    prefix="BO_ANDROID_PRIVATE_TYPED_SOUND_REJECTION "
    for line in text.splitlines():
        if not line.startswith(prefix):
            continue
        payload=line[len(prefix):]
        if not re.fullmatch(r"\d+ \d+ \d+",payload):
            raise ValueError("malformed typed rejection")
        seq,site,reason=map(int,payload.split())
        if not 1<=seq<=2048 or site not in allowed or not 1<=reason<=len(REASONS):
            raise ValueError("invalid typed rejection")
        if seq in events and events[seq]!=(site,reason):
            raise ValueError("ambiguous typed rejection")
        events[seq]=(site,reason)
    grouped={}
    for event in events.values():
        grouped[event]=grouped.get(event,0)+1
    result.update(
        scope="typed original 4-byte owner vectors and separate 12-byte P1 records",
        typedSnapshots=len(rows),typed=rows[-1] if rows else {},
        typedSchema=schema,
        typedOwnerChangeSemantics=(
            "different observed owner addresses, not allocation lifetime or P2 identity"
            if schema>=2 else
            "legacy kind/address pair changes, not distinct owner addresses"
            if schema==1 else "no typed observation"),
        typedUnknownClearSemantics=(
            "original word clear without matching owner retirement; quarantined, never free"
            if schema>=3 else "ownerless clear not tracked by this schema"),
        typedCallerSemantics=(
            "anonymous private direct-call census ordinals, group0 unreadable/zero, group1 unmapped; not owners"
            if schema==4 else "unknown caller groups not tracked by this schema"),
        typedRejectionEvents=len(events),
        typedRejectionsReconciled=bool(rows and len(events)==rows[-1]["rejected"]),
        typedRejectionReasons=[{"site":f"{site:08X}","reason":REASONS[reason-1],"count":count}
                               for (site,reason),count in sorted(grouped.items())])
    return result


def run(args):
    if not 5<=args.seconds<=120:
        raise ValueError("bounded trial required")
    args.output.mkdir(parents=True,exist_ok=False)
    classes=args.output/"classes"; classes.mkdir()
    subprocess.run(["javac","--release","17","-Xlint:all","-Werror","-d",
                    str(classes),str(args.launcher_source)],check=True,capture_output=True)
    env=trial_environment(os.environ,restart=False)
    env.update(BO_HEADLESS_NATURAL_SOUND_INIT="1",BO_HEADLESS_SOUND_TRANSITIONS="1",
               BO_HEADLESS_TYPED_SOUND_VECTORS="1",BO_HEADLESS_NATIVE_RESTART="1",
               BO_HEADLESS_SOUND_TRANSITION_RESTART="1",
               BO_HEADLESS_P2_SOUND_RELEASE_AUDIT="1",BO_HEADLESS_P2_SOUND_POOL_CONTINUITY="1")
    with tempfile.NamedTemporaryFile(prefix="bo-typed-sound-",suffix=".so",
            dir=args.allowed_library_dir,delete=False) as target:
        target.write(args.library.read_bytes()); copied=Path(target.name)
    try:
        with (args.output/"private-run.log").open("w") as log:
            process=subprocess.run(["timeout","-k","3s",f"{args.seconds}s","java",
                "-Xcheck:jni","-Xint","-Xmx128m","-XX:+UseSerialGC",
                "-XX:-UseCompressedOops","-XX:-UseCompressedClassPointers","-cp",
                str(classes),"com.racas.black.coop.PrivateEngineLauncher",
                str(copied),str(args.iso)],cwd=args.output,env=env,stdout=log,stderr=log)
    finally:
        copied.unlink()
    report=summarize((args.output/"private-run.log").read_text(errors="replace"),process.returncode)
    (args.output/"aggregate.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ("library","launcher-source","iso","allowed-library-dir","output"):
        parser.add_argument("--"+name,type=Path,required=True)
    parser.add_argument("--seconds",type=int,default=120)
    run(parser.parse_args())
