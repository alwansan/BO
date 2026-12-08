#!/usr/bin/env python3
"""One non-root APT dry-run on the existing local cache; no update/download/install."""
import json
import os
from pathlib import Path
import platform
import re
import subprocess
import sys

TARGET = "libpulse0:amd64"
# Explicit simulation and no downloads; no sudo, package writes, or SDK commands.
ARGS = ["/usr/bin/apt-get", "--simulate", "--no-download", "--no-install-recommends",
        "-o", "Debug::NoLocking=true", "-o", "Dir::Cache::pkgcache=",
        "-o", "Dir::Cache::srcpkgcache=", "install", TARGET]
NAME = re.compile(r"[a-z0-9][a-z0-9+.-]*(?::[a-z0-9][a-z0-9-]*)?\Z")
SUMMARY = re.compile(r"(?m)^([0-9]+) upgraded, ([0-9]+) newly installed, ([0-9]+) to remove and ([0-9]+) not upgraded\.$")
VERSION = re.compile(r"[0-9][A-Za-z0-9.+:~_-]{0,119}\Z")
def category(out, err):
    text = (out + "\n" + err).lower()
    if "unmet dependencies" in text or "unable to correct problems" in text or "held broken packages" in text:
        return "unmet_dependencies_or_resolver_rejected"
    if "has no installation candidate" in text or "unable to locate package" in text:
        return "no_local_candidate"
    if "permission denied" in text or "could not open lock file" in text:
        return "permission_or_lock"
    if "could not get lock" in text:
        return "permission_or_lock"
    if "could not resolve" in text or "failed to fetch" in text:
        return "unexpected_fetch_related_error"
    return "unclassified"

def parse(out, err, code):
    result = {"exitCode": code, "summary": None, "actionCounts": None,
              "targetAction": "unknown", "targetPlannedVersion": None,
              "actionLinesConsistent": False, "failureCategory": None,
              "localResolutionPlanObserved": False}
    if code != 0:
        result["failureCategory"] = category(out, err)
        return result
    summaries = SUMMARY.findall(out)
    if len(summaries) != 1 or any(len(v) > 7 for v in summaries[0]):
        return result
    upgrades, installs, removals, held = map(int, summaries[0])
    result["summary"] = {"upgraded": upgrades, "newlyInstalled": installs,
                         "toRemove": removals, "notUpgraded": held}
    counts = {"install": 0, "upgrade": 0, "configure": 0, "remove": 0, "purge": 0}
    seen = set()
    target = []
    for line in out.splitlines():
        if not re.match(r"^(Inst|Conf|Remv|Purg)(?:\s|$)", line):
            continue
        m = re.fullmatch(r"(Inst|Conf|Remv|Purg)\s+(\S+)(?:\s+(.*))?", line)
        if not m or not NAME.fullmatch(m[2]) or (m[1], m[2]) in seen:
            return result
        kind, name, detail = m[1], m[2], m[3] or ""
        seen.add((kind, name))
        exact = name in ("libpulse0", TARGET)
        if kind == "Inst":
            old = re.match(r"^\[[^\]\r\n]+\]\s+", detail)
            rest = detail[old.end():] if old else detail
            planned = re.match(r"^\((\S+)(?:\s|\))", rest)
            if not planned or not VERSION.fullmatch(planned[1]):
                return result
            action = "upgrade" if old else "install"
            counts[action] += 1
            if exact:
                target.append((action, planned[1]))
        elif kind == "Conf":
            counts["configure"] += 1
        else:
            action = "remove" if kind == "Remv" else "purge"
            counts[action] += 1
            if exact:
                target.append((action, None))
    result["actionCounts"] = counts
    if len(target) > 1:
        return result
    if (counts["install"], counts["upgrade"], counts["remove"] + counts["purge"]) != (installs, upgrades, removals):
        return result
    result["actionLinesConsistent"] = True
    result["targetAction"], result["targetPlannedVersion"] = target[0] if target else ("no_explicit_target_action", None)
    # A successful plan is only local solver output, not package fetch or installation.
    result["localResolutionPlanObserved"] = True
    return result

def self_test():
    base = "0 upgraded, 2 newly installed, 0 to remove and 4 not upgraded.\n"
    good = base + "Inst libpulse0 (1:16.1+dfsg1-2ubuntu10.1 Ubuntu [amd64])\nInst libdep (1.0 Ubuntu [amd64])\nConf libdep (1.0 Ubuntu [amd64])\nConf libpulse0 (1:16.1+dfsg1-2ubuntu10.1 Ubuntu [amd64])\n"
    r = parse(good, "", 0)
    assert r["localResolutionPlanObserved"] and r["targetAction"] == "install" and r["targetPlannedVersion"] == "1:16.1+dfsg1-2ubuntu10.1" and r["actionCounts"] == {"install":2,"upgrade":0,"configure":2,"remove":0,"purge":0}
    r = parse("1 upgraded, 0 newly installed, 0 to remove and 0 not upgraded.\nInst libpulse0:amd64 [1.0] (2.0 Ubuntu [amd64])\nConf libpulse0:amd64 (2.0 Ubuntu [amd64])\n", "", 0)
    assert r["localResolutionPlanObserved"] and r["targetAction"] == "upgrade" and r["targetPlannedVersion"] == "2.0"
    r = parse("0 upgraded, 0 newly installed, 1 to remove and 0 not upgraded.\nRemv libpulse0 [1.0]\n", "", 0)
    assert r["localResolutionPlanObserved"] and r["targetAction"] == "remove" and r["actionCounts"]["remove"] == 1
    r = parse("0 upgraded, 0 newly installed, 0 to remove and 0 not upgraded.\n", "", 0)
    assert r["localResolutionPlanObserved"] and r["targetAction"] == "no_explicit_target_action"
    for invalid in ("", good+base, good+"Inst libdep (1.0 Ubuntu [amd64])\n", good.replace("Inst libdep", "Inst /private/path"), good.replace("Inst libdep (1.0 Ubuntu [amd64])\n",""), good.replace("1:16.1+dfsg1-2ubuntu10.1 Ubuntu", "/private/path Ubuntu")):
        assert not parse(invalid, "", 0)["localResolutionPlanObserved"]
    for message, expected in (("E: Unable to correct problems, you have held broken packages.","unmet_dependencies_or_resolver_rejected"),("E: Package has no installation candidate","no_local_candidate"),("E: Permission denied","permission_or_lock"),("E: Failed to fetch","unexpected_fetch_related_error"),("E: something else","unclassified")):
        r = parse(good, message, 100)
        assert not r["localResolutionPlanObserved"] and r["failureCategory"] == expected and r["summary"] is None
    print(json.dumps({"resolverParserSelfTestPassed":True,"fixtureAssertions":15,"aptExecuted":False},sort_keys=True))

def main(output):
    if (os.environ.get("GITHUB_ACTIONS") != "true" or
        os.environ.get("GITHUB_REPOSITORY") != "alwansan/BO" or
        os.environ.get("GITHUB_REF") != "refs/heads/qa/black-android-emulator" or
        os.geteuid() == 0 or platform.machine() != "x86_64"):
        raise SystemExit("exact non-root hosted x86_64 lab branch required")
    assert ARGS[1:3] == ["--simulate", "--no-download"] and ARGS[-2:] == ["install", TARGET]
    report = {"schema":1, "evidenceKind":"fresh_host_readonly_apt_resolver_simulation",
              "run":os.environ["GITHUB_RUN_ID"],"sourceRevision":os.environ["GITHUB_SHA"],
              "hostMachine":"x86_64","nonRoot":True,"targetPackage":TARGET,
              "simulationRequested":True,"noDownloadRequested":True,
              "aptCacheRefreshed":False,"packageInstallAttempted":False,
              "sdkProvisionAttempted":False,"permissionsChanged":False,
              "emulatorExecuted":False,"guestBootObserved":False,"shaderExecuted":False,
              "historicalRootCauseVerified":False,"packageDownloadabilityVerified":False,
              "actualLoaderResolutionVerified":False,"nativeArm64Verified":False,
              "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
              "privateAssetsUsed":False,"rawCommandOutputRetained":False,
              "commandStatus":"not_started","solver":None}
    try:
        executable=Path(ARGS[0])
        if not executable.is_file() or not os.access(executable,os.X_OK):
            report["commandStatus"]="apt_unavailable"
        else:
            result=subprocess.run(ARGS,capture_output=True,text=True,errors="replace",
                                  timeout=45,env=dict(os.environ,LC_ALL="C",LANG="C"))
            if len(result.stdout)>1_000_000 or len(result.stderr)>1_000_000:
                report["commandStatus"]="oversized_output"
                report["solver"]={"exitCode":result.returncode}
            else:
                report["commandStatus"]="completed"
                report["solver"]=parse(result.stdout,result.stderr,result.returncode)
    except (OSError,subprocess.TimeoutExpired) as exc:
        report["commandStatus"]=type(exc).__name__
    report["outcome"]="simulation_observed" if report["commandStatus"]=="completed" else "simulation_not_observed"
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["commandStatus"]=="completed" else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: resolver.py --self-test OR output.json")
