#!/usr/bin/env python3
"""Fresh hosted-runner inventory only: no installation, emulator execution or permission changes."""
import json
import os
from pathlib import Path
import platform
import re
import shutil
import stat
import subprocess
import sys

VERSION = re.compile(r"[0-9][A-Za-z0-9.+:~_-]{0,119}\Z")
REVISION = re.compile(r"[0-9]{1,5}(?:\.[0-9]{1,5}){1,3}\Z")
SONAME = "libpulse.so.0"
PACKAGE = "libpulse0:amd64"
ALLOWED_TOOLS = {"dpkg-query", "apt-cache", "ldconfig", "readelf"}
SDK = Path("/usr/local/lib/android/sdk")

def version_value(value):
    return value if VERSION.fullmatch(value) else None

def command(argv):
    assert argv[0] in ALLOWED_TOOLS
    exe = shutil.which(argv[0])
    if exe is None:
        return {"status": "unavailable", "exitCode": None}, ""
    try:
        env = dict(os.environ, LC_ALL="C", LANG="C")
        result = subprocess.run([exe, *argv[1:]], capture_output=True,
                                text=True, errors="replace", timeout=15, env=env)
    except (OSError, subprocess.TimeoutExpired) as exc:
        return {"status": type(exc).__name__, "exitCode": None}, ""
    code = result.returncode
    if len(result.stdout) > 1_000_000 or len(result.stderr) > 1_000_000:
        return {"status": "oversized", "exitCode": code}, ""
    return {"status": "completed", "exitCode": code}, result.stdout

def parse_dpkg(text):
    fields = text.strip().split("\t")
    if len(fields) != 2 or version_value(fields[1]) is None:
        return {"packageState": "unknown", "installedVersion": None}
    status, version = fields
    if status == "install ok installed":
        return {"packageState": "installed", "installedVersion": version}
    if re.fullmatch(r"(?:deinstall|purge) ok (?:config-files|not-installed)", status):
        return {"packageState": "not_installed", "installedVersion": None}
    return {"packageState": "other_status", "installedVersion": None}

def parse_policy(text):
    result = {}
    for name in ("Installed", "Candidate"):
        found = re.findall(r"(?m)^[ \t]+" + name + r":[ \t]+([^\r\n]+)$", text)
        value = found[0].strip() if len(found) == 1 else ""
        result[name.lower() + "Version"] = version_value(value)
        result[name.lower() + "ExplicitNone"] = value == "(none)"
    return result

def parse_cache(text):
    rows = re.findall(r"(?m)^[ \t]*libpulse\.so\.0[ \t]+\(([^)\r\n]+)\)[ \t]+=>[ \t]+/[^\r\n]+$", text)
    return {"exactSonameEntries": len(rows),
            "explicitX86_64Entries": sum("x86-64" in row.split(",") for row in rows)}

def parse_needed(text):
    names = re.findall(r"(?m)^[ \t]*0x[0-9a-fA-F]+[ \t]+\(\s*NEEDED\s*\)[ \t]+Shared library: \[([^\]\r\n]+)\][ \t]*$", text)
    return {"directNeededCount": len(names),
            "directLibpulseNeeded": SONAME in names}

def package_inventory():
    d, output = command(["dpkg-query", "-W", "-f=${Status}\t${Version}\n", PACKAGE])
    d.update(parse_dpkg(output) if d["exitCode"] == 0 else
             {"packageState": "unknown", "installedVersion": None})
    a, output = command(["apt-cache", "-o", "Dir::Cache::pkgcache=",
                         "-o", "Dir::Cache::srcpkgcache=", "policy", PACKAGE])
    a.update(parse_policy(output if a["exitCode"] == 0 else ""))
    c, output = command(["ldconfig", "-p"])
    c.update(parse_cache(output) if c["exitCode"] == 0 else
             {"exactSonameEntries": None, "explicitX86_64Entries": None})
    return {"dpkg": d, "localAptCache": a, "loaderCache": c}

def sdk_file(root, relative):
    candidate = root / relative
    try:
        resolved = candidate.resolve(strict=True)
        if not resolved.is_relative_to(root):
            return "outside_sdk", None
        if not resolved.is_file():
            return "not_regular", None
    except FileNotFoundError:
        return "absent", None
    except (OSError, RuntimeError):
        return "unreadable", None
    return "present", resolved

def binary_inventory(root, relative):
    state, path = sdk_file(root, relative)
    result = {"fileState": state, "executableBitAccessible": None,
              "elf64LittleEndianMachine": None, "dynamicSection": None}
    if path is None:
        return result
    try:
        result["executableBitAccessible"] = os.access(path, os.X_OK)
        with path.open("rb") as f:
            header = f.read(64)
    except OSError:
        result["fileState"] = "unreadable"
        return result
    if len(header) >= 64 and header[:6] == b"\x7fELF\x02\x01":
        result["elf64LittleEndianMachine"] = int.from_bytes(header[18:20], "little")
    if result["elf64LittleEndianMachine"] == 62:
        d, output = command(["readelf", "-d", "--", str(path)])
        d.update(parse_needed(output) if d["exitCode"] == 0 else
                 {"directNeededCount": None, "directLibpulseNeeded": None})
        result["dynamicSection"] = d
    return result

def sdk_inventory():
    # Restrict to the standard hosted SDK root, not arbitrary PATH binaries.
    expected = SDK.resolve()
    configured = [Path(os.environ[k]).resolve() for k in ("ANDROID_HOME", "ANDROID_SDK_ROOT")
                  if os.environ.get(k)]
    result = {"rootMatchesStandard": all(p == expected for p in configured),
              "rootPresent": expected.is_dir(), "packageRevision": None,
              "packageRevisionState": "not_inspected", "launcher": None, "qemu": None}
    if not result["rootMatchesStandard"] or not result["rootPresent"]:
        return result
    state, props = sdk_file(expected, "emulator/source.properties")
    result["packageRevisionState"] = state
    if props is not None:
        try:
            with props.open("rb") as f:
                data = f.read(16385)
            if len(data) <= 16384:
                matches = re.findall(r"(?m)^Pkg\.Revision[ \t]*=[ \t]*([^\r\n]+)$",
                                     data.decode("utf-8", errors="replace"))
                value = matches[0].strip() if len(matches) == 1 else ""
                if REVISION.fullmatch(value):
                    result["packageRevision"] = value
                else:
                    result["packageRevisionState"] = "unrecognized"
            else:
                result["packageRevisionState"] = "oversized"
        except OSError:
            result["packageRevisionState"] = "unreadable"
    result["launcher"] = binary_inventory(expected, "emulator/emulator")
    result["qemu"] = binary_inventory(expected, "emulator/qemu/linux-x86_64/qemu-system-x86_64")
    return result

def kvm_inventory():
    path = Path("/dev/kvm")
    try:
        char = stat.S_ISCHR(path.stat().st_mode)
    except OSError:
        char = False
    return {"characterDeviceObserved": char,
            "readAccessCheck": os.access(path, os.R_OK) if char else None,
            "writeAccessCheck": os.access(path, os.W_OK) if char else None,
            "opened": False, "accelerationTested": False}

def self_test():
    assert parse_dpkg("install ok installed\t1:16.1+dfsg1-2ubuntu10\n") == {
        "packageState": "installed", "installedVersion": "1:16.1+dfsg1-2ubuntu10"}
    assert parse_dpkg("deinstall ok config-files\t1.0\n")["packageState"] == "not_installed"
    assert parse_dpkg("install ok unpacked\t1.0")["packageState"] == "other_status"
    assert parse_dpkg("install ok installed\t/private/path")["packageState"] == "unknown"
    assert parse_policy("  Installed: (none)\n  Candidate: 1:16.1-2\n") == {
        "installedVersion": None, "installedExplicitNone": True,
        "candidateVersion": "1:16.1-2", "candidateExplicitNone": False}
    assert parse_policy("  Candidate: 1.0\n  Candidate: 2.0\n")["candidateVersion"] is None
    assert parse_policy("  Candidate: /private/path\n")["candidateVersion"] is None
    assert parse_policy("")["candidateExplicitNone"] is False
    assert parse_cache(" libpulse.so.0 (libc6,x86-64) => /lib/libpulse.so.0\n"
                       " libpulse-simple.so.0 (libc6,x86-64) => /lib/other\n"
                       " libpulse.so.0 (libc6) => /lib32/libpulse.so.0\n") == {
                           "exactSonameEntries": 2, "explicitX86_64Entries": 1}
    assert parse_cache(" libpulse.so.00 (libc6,x86-64) => /lib/other\n")["exactSonameEntries"] == 0
    assert parse_needed(" 0x0000000000000001 (NEEDED) Shared library: [libpulse.so.0]\n"
                        " 0x0000000000000001 (NEEDED) Shared library: [libc.so.6]\n") == {
                            "directNeededCount": 2, "directLibpulseNeeded": True}
    assert parse_needed(" 0x0000000000000001 (NEEDED) Shared library: [libpulse-simple.so.0]\n") == {
        "directNeededCount": 1, "directLibpulseNeeded": False}
    print(json.dumps({"inventoryParserSelfTestPassed": True, "fixtureAssertions": 12,
                      "hostCommandsExecuted": False}, sort_keys=True))

def main(output):
    if (os.environ.get("GITHUB_ACTIONS") != "true" or
        os.environ.get("GITHUB_REPOSITORY") != "alwansan/BO" or
        os.environ.get("GITHUB_REF") != "refs/heads/qa/black-android-emulator"):
        raise SystemExit("exact hosted lab branch required")
    report = {
        "schema": 1, "evidenceKind": "fresh_host_readonly_emulator_dependency_inventory",
        "run": os.environ["GITHUB_RUN_ID"], "sourceRevision": os.environ["GITHUB_SHA"],
        "hostMachine": platform.machine() if platform.machine() in ("x86_64", "aarch64") else "other",
        "packageInventory": package_inventory(),
        "sdkInventory": sdk_inventory(), "kvmInventory": kvm_inventory(),
        "aptCacheRefreshed": False, "packageInstallAttempted": False,
        "sdkProvisionAttempted": False, "permissionsChanged": False,
        "emulatorVersionCommandExecuted": False, "emulatorExecuted": False,
        "guestBootObserved": False, "shaderExecuted": False,
        "historicalRootCauseVerified": False, "actualLoaderResolutionVerified": False,
        "nativeArm64Verified": False, "physicalPhonePairVerified": False,
        "sharedGameplayVerified": False, "privateAssetsUsed": False,
        "rawCommandOutputRetained": False,
        "outcome": "read_only_inventory_observed"
    }
    output.parent.mkdir(parents=True, exist_ok=True)
    data = json.dumps(report, indent=2, sort_keys=True) + "\n"
    output.write_text(data)
    print(data, end="")

if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        self_test()
    elif len(sys.argv) == 2:
        main(Path(sys.argv[1]))
    else:
        raise SystemExit("usage: inventory.py --self-test OR output.json")
