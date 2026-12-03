#!/usr/bin/env python3
"""Owned disposable pair: real synthetic TCP + actual unmodified collector.
No game APK, engine, owner files, external probe targets, or UDP packets.
"""
import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import re
import secrets
import subprocess
import sys
import tempfile
import time
import zipfile

ROOT = Path(__file__).resolve().parents[2]
HERE = Path(__file__).resolve().parent
COLLECTOR = ROOT / "coop/android_visual_lab"
sys.path.insert(0, str(COLLECTOR))
from scene_gap_summary import ROOM_ROW, capture_snapshot, summarize_pair, summarize_story_pair
from job_dependency import ensure_libpulse

PACKAGE = "org.bocoop.paircollectorfixture"
ACTIVITY = PACKAGE + "/.PairActivity"
LAB_SHA = "e7ae5ba3a4fb135fbecccb2117c6a91893e2f6e2"
LAB_BLOB = "3b221730bf615dcdf74d642af1fa74456739804c"
COLLECTOR_BLOB = "eebfdc2ec574fe8d8d391940010a47488a91386b"
ROLES = {"host": "a", "guest": "b"}
POST_CODES = tuple("FIXTURE_TRANSPORT_" + p for p in ("START", "DURING_1", "DURING_2", "POST"))
PROGRESS_CODES = tuple("FIXTURE_PROGRESS_" + str(i) for i in range(1, 5))


class Blocked(RuntimeError):
    pass


def checked(*args, timeout=15):
    return subprocess.check_output([str(a) for a in args], timeout=timeout, stderr=subprocess.DEVNULL)


def load_lab(reference):
    src = reference / "qa/black-android-emulator/network/direct_wlan.py"
    if checked("git", "-C", reference, "rev-parse", "HEAD").strip().decode() != LAB_SHA:
        raise Blocked("lab_revision_mismatch")
    if checked("git", "hash-object", src).strip().decode() != LAB_BLOB:
        raise Blocked("lab_blob_mismatch")
    if checked("git", "hash-object", COLLECTOR / "scene_gap_summary.py").strip().decode() != COLLECTOR_BLOB:
        raise Blocked("collector_blob_mismatch")
    spec = importlib.util.spec_from_file_location("pinned_lab_readonly", src)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def fixture_apk(lab, sdk, work):
    jar = sdk / "platforms/android-35/android.jar"
    bt = sdk / "build-tools/35.0.0"
    classes = work / "classes"
    dex = work / "dex"
    classes.mkdir()
    dex.mkdir()
    lab.run(["javac", "--release", "8", "-Xlint:all,-options", "-Werror", "-cp", jar,
             "-d", classes, HERE / "PairActivity.java"], timeout=45)
    lab.run([bt / "d8", "--lib", jar, "--min-api", "29", "--output", dex,
             *sorted(classes.rglob("*.class"))], timeout=60)
    unsigned = work / "unsigned.apk"
    aligned = work / "aligned.apk"
    apk = work / "fixture.apk"
    lab.run([bt / "aapt2", "link", "-I", jar, "--manifest", HERE / "AndroidManifest.xml",
             "-o", unsigned], timeout=45)
    with zipfile.ZipFile(unsigned, "a", compression=zipfile.ZIP_DEFLATED) as archive:
        archive.write(dex / "classes.dex", "classes.dex")
    lab.run([bt / "zipalign", "-f", "4", unsigned, aligned], timeout=30)
    signing = work / "fixture.p12"
    lab.run(["keytool", "-genkeypair", "-alias", "fixture", "-keyalg", "RSA", "-keysize", "2048",
             "-validity", "2", "-dname", "CN=SyntheticFixture", "-storetype", "PKCS12",
             "-keystore", signing, "-storepass", "test-only", "-keypass", "test-only", "-noprompt"],
            timeout=45)
    lab.run([bt / "apksigner", "sign", "--ks", signing, "--ks-pass", "pass:test-only",
             "--out", apk, aligned], timeout=45)
    lab.run([bt / "apksigner", "verify", apk], timeout=30)
    return apk, hashlib.sha256(apk.read_bytes()).hexdigest()


def read_role(lab, role):
    serial = lab.SERIALS[ROLES[role]]
    return lambda *args: checked("adb", "-s", serial, *args)


def codes(snap):
    if snap is None or not snap.room_rows:
        return ()
    parsed = [ROOM_ROW.fullmatch(r) for r in snap.room_rows]
    if not all(parsed):
        raise Blocked("invalid_fixture_journal")
    return tuple(m[1].decode("ascii") for m in parsed)


def snapshot(read):
    return capture_snapshot(read, PACKAGE, include_room_journal=True)


def wait_marker(read, code, *, anchor=False, seconds=30):
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        s = snapshot(read)
        c = codes(s)
        if "FIXTURE_BLOCKED" in c:
            raise Blocked("fixture_app_blocked")
        if code in c and (not anchor or (c[-1] == "FIXTURE_ANCHOR_4" and s.rows and
                s.rows[-1].endswith(b": BOFixturePair anchor=4"))):
            return s
        time.sleep(0.5)
    raise Blocked("fixture_snapshot_or_journal_unavailable")


def delta(before, after):
    if before is None or after is None or before.identity != after.identity:
        raise Blocked("fixture_identity_changed")
    a, b = codes(before), codes(after)
    anchor = a[-4:]
    matches = [i for i in range(len(b)-len(anchor)+1) if b[i:i+len(anchor)] == anchor]
    if len(anchor) != 4 or len(matches) != 1 or a.count("FIXTURE_TRANSPORT_PRE") != 1:
        raise Blocked("fixture_anchor_or_pre_exchange")
    return b[matches[0]+len(anchor):]


def validate_transport(before, after):
    for role in ROLES:
        observed = delta(before[role], after[role])
        if any(observed.count(code) != 1 for code in POST_CODES) or "FIXTURE_BLOCKED" in observed:
            raise Blocked("fixture_positive_transport_missing")
        if [code for code in observed if code in POST_CODES] != list(POST_CODES):
            raise Blocked("fixture_exchange_order")


def validate_progress(before, after):
    for role in ROLES:
        observed = delta(before[role], after[role])
        required = (*PROGRESS_CODES, "FIXTURE_PROGRESS_OVER_1000MS", "FIXTURE_DONE")
        if any(observed.count(code) != 1 for code in required) or "FIXTURE_BLOCKED" in observed:
            raise Blocked("fixture_positive_progress_missing")
        if [code for code in observed if code in PROGRESS_CODES] != list(PROGRESS_CODES):
            raise Blocked("fixture_progress_order")


def validate_v2(before, after):
    h0, h1 = before["host"], after["host"]
    g0, g1 = before["guest"], after["guest"]
    v2 = summarize_pair(h0, h1, g0, g1)
    for role, skips in (("host", 2), ("guest", 8)):
        a = after[role]
        if not a.rows or not a.rows[-1].endswith(b": BOFixturePair final=1"):
            raise Blocked("fixture_final_not_observed_at_first_capture")
        expected = {"gap": 4, "entry": 2, "post": 2, "faults": 0, "skips": skips,
                    "boundaries": 0, "backing": 0, "count": 1}
        if v2[role] != {"status": "observed", "reports": [expected], "report_count": 1}:
            raise Blocked("fixture_v2_summary_mismatch")
    if v2["shared_gameplay_verified"]:
        raise Blocked("fixture_unexpected_acceptance")
    return v2


def validate_story(before, after):
    story = summarize_story_pair(before["host"], after["host"], before["guest"], after["guest"])
    for role, steps, missing in (
        ("host", ["prepare", "local-scene-qualified", "local-ready"], "peer-ready"),
        ("guest", ["prepare", "local-scene-qualified", "ready-queued"], "ready-sent"),
    ):
        s = story[role]
        if (s.get("status") != "observed" or s.get("observedChecklist") != steps or
                s.get("firstUnobserved") != missing or s.get("absenceProvesFailure") is not False):
            raise Blocked("fixture_story_summary_mismatch")
    if story["shared_gameplay_verified"]:
        raise Blocked("fixture_unexpected_acceptance")
    return story


def require_direct(lab, addresses):
    checks = lab.packet_admission(addresses)
    if set(checks) != set(lab.SERIALS) or not all(v.get("direct") is True for v in checks.values()):
        raise Blocked("owned_direct_route_not_confirmed")


def run(args, report):
    if not (os.environ.get("GITHUB_ACTIONS") == "true" and
            os.environ.get("RUNNER_ENVIRONMENT") == "github-hosted" and
            os.environ.get("RUNNER_OS") == "Linux" and
            os.environ.get("GITHUB_REF") == "refs/heads/experiment/black-coop"):
        raise Blocked("disposable_hosted_branch_required")
    report["stage"] = "source_identity"
    lab = load_lab(args.lab_reference)
    report["collectorBlob"] = COLLECTOR_BLOB
    report["labReference"] = LAB_SHA
    procs = {}
    with tempfile.TemporaryDirectory(prefix="bo-pair-fixture-", dir=os.environ["RUNNER_TEMP"]) as tmp:
        work = Path(tmp)
        try:
            report["stage"] = "public_sdk"
            sdk = lab.sdk_tools()
            provision = lab.stable_sdk_install(sdk, ["emulator", "platform-tools", lab.IMAGE,
                    "platforms;android-35", "build-tools;35.0.0"], 420)
            if provision.returncode:
                raise Blocked("public_sdk_provision_failed")
            report["stage"] = "job_libpulse_preflight"
            report["jobLibpulse"] = {}
            ensure_libpulse(sdk, report["jobLibpulse"], probe=lab.libpulse_dependency,
                            command=lab.run)
            report["stage"] = "emulator_version"
            diag, repair = {}, {"attempted": False, "installAttempted": False, "verified": False}
            try:
                version = lab.version(sdk, diag, repair)
            finally:
                report["versionDiagnostic"] = {k: diag[k] for k in (
                    "sdkPackageVersion", "runtimeBannerVersion", "versionExitCode",
                    "versionErrorCategory", "libpulseCheck") if k in diag}
            # The pinned helper remains unchanged and must not install anything.
            # Its fresh ldd query must independently confirm our job preflight.
            if (repair["attempted"] or version < lab.MIN or diag.get("versionExitCode") != 0
                    or diag.get("libpulseCheck", {}).get("before", {}).get("status") != "resolved"):
                raise Blocked("emulator_version_or_repair_not_admitted")
            report["emulatorVersion"] = ".".join(map(str, version))
            report["emulatorVersionVerified"] = True
            report["stage"] = "kvm"
            if not Path("/dev/kvm").is_char_device():
                raise Blocked("kvm_missing")
            acc = lab.run(["emulator", "-accel-check"], check=False)
            if acc.returncode or not re.search(r"KVM[^\n]*installed and usable", acc.stdout+acc.stderr, re.I):
                raise Blocked("kvm_unusable")
            report["kvmUsable"] = True
            report["stage"] = "fixture_build"
            apk, sha = fixture_apk(lab, sdk, work)
            report["syntheticApkSha256"] = sha
            report["syntheticFixtureBuilt"] = True
            report["stage"] = "owned_pair"
            env = dict(os.environ, ANDROID_USER_HOME=str(work/"android-user"),
                       ANDROID_EMULATOR_HOME=str(work/"android-user"), ANDROID_AVD_HOME=str(work/"avds"))
            Path(env["ANDROID_USER_HOME"]).mkdir()
            Path(env["ANDROID_AVD_HOME"]).mkdir()
            lab.run(["adb", "start-server"])
            if any(l.strip() for l in lab.run(["adb", "devices"]).stdout.splitlines()[1:]):
                raise Blocked("unexpected_existing_adb_devices")
            for slot in lab.SERIALS:
                lab.run(["avdmanager", "create", "avd", "--force", "--name", "bo_fixture_"+slot,
                         "--package", lab.IMAGE, "--device", "pixel_2"], timeout=60, env=env, input_data="no\n")
            for slot, serial in lab.SERIALS.items():
                command = ["emulator", "-avd", "bo_fixture_"+slot, "-port", serial.split("-")[1],
                           "-accel", "on", "-no-window", "-gpu", "swiftshader_indirect", "-no-snapshot",
                           "-wipe-data", "-no-audio", "-no-boot-anim", "-cores", "2", "-memory", "2048"]
                with (work/("boot-"+slot+".log")).open("wb") as log:
                    procs[slot] = subprocess.Popen(command, env=env, stdout=log, stderr=subprocess.STDOUT)
                lab.wait_boot(serial, procs[slot])
            rows = [l.strip() for l in lab.run(["adb", "devices"]).stdout.splitlines()[1:] if l.strip()]
            if set(rows) != {s+"\tdevice" for s in lab.SERIALS.values()} or len(rows) != 2:
                raise Blocked("owned_pair_serials_not_confirmed")
            readers = {role: read_role(lab, role) for role in ROLES}
            for read in readers.values():
                if read("shell","getprop","ro.kernel.qemu").strip() != b"1" or \
                        read("shell","getprop","ro.product.cpu.abi").strip() != b"x86_64":
                    raise Blocked("owned_pair_abi_unconfirmed")
            report["twoOwnedEmulatorsBooted"] = True
            report["stage"] = "direct_readiness"
            _, _, addresses, readiness = lab.observe_readiness()
            if not readiness["stableCompletePairVerified"]:
                raise Blocked("stable_complete_direct_pair_not_confirmed")
            require_direct(lab, addresses)
            report["stableDirectRoutesBefore"] = True
            report["stage"] = "synthetic_install_identity"
            for role, read in readers.items():
                if b"Success" not in checked("adb", "-s", lab.SERIALS[ROLES[role]], "install", "-t", apk, timeout=60):
                    raise Blocked("fixture_install_failed")
                row = read("shell", "pm", "path", PACKAGE).strip()
                match = re.fullmatch(rb"package:(/data/app/[A-Za-z0-9_~+./=-]+/base\.apk)", row)
                if not match or b".." in match[1].split(b"/"):
                    raise Blocked("fixture_installed_path_unconfirmed")
                actual = read("shell", "sha256sum", match[1].decode()).split()
                if not actual or actual[0].decode() != sha:
                    raise Blocked("fixture_installed_digest_mismatch")
            report["bothInstalledFixtureDigestsMatch"] = True
            nonce = secrets.token_hex(16)
            def init(role):
                slot = ROLES[role]
                peer = "b" if slot == "a" else "a"
                readers[role]("shell","am","start","-W","-n",ACTIVITY,"--es","command","init",
                    "--es","role",role,"--es","local",str(addresses[slot]),
                    "--es","peer",str(addresses[peer]),"--es","nonce",nonce)
            report["stage"] = "pre_start_exchange"
            require_direct(lab, addresses)
            init("host")
            wait_marker(readers["host"], "FIXTURE_LISTENING")
            require_direct(lab, addresses)
            init("guest")
            before = {role: wait_marker(read, "FIXTURE_ANCHOR_4", anchor=True) for role, read in readers.items()}
            if before["host"].identity[2] == before["guest"].identity[2]:
                raise Blocked("pair_boot_id_not_distinct")
            require_direct(lab, addresses)
            if any(codes(s).count("FIXTURE_TRANSPORT_PRE") != 1 for s in before.values()):
                raise Blocked("fixture_pre_exchange_unconfirmed")
            report["preStartRoundTripBoth"] = True
            report["stage"] = "observer_pause"
            start = time.monotonic()
            readers["host"]("shell","am","start","-W","-n",ACTIVITY,"--es","command","start")
            # No observer/collector read during this interval. No retries if the
            # first final snapshots lack the fixture's positive evidence.
            time.sleep(8)
            paused = time.monotonic() - start > 1
            after = {role: snapshot(read) for role, read in readers.items()}
            report["stage"] = "tcp_after_start"
            validate_transport(before, after)
            require_direct(lab, addresses)
            report.update(sameRunSyntheticTcpVerified=True, stableDirectRoutesAfter=True,
                          duringIntervalRoundTripsBoth=2, postProgressRoundTripBoth=True)
            report["stage"] = "independent_synthetic_progress"
            if not paused:
                raise Blocked("observer_pause_not_measured")
            validate_progress(before, after)
            report.update(observerNoCapturePauseOver1000ms=True,
                          independentSyntheticProgressCounts={"host":4,"guest":4},
                          bothLocalProgressDurationOver1000ms=True)
            report["stage"] = "v2_collector"
            v2 = validate_v2(before, after)
            report["scene_gap_diagnostic"] = v2
            report["v2CollectorVerified"] = True
            report["stage"] = "story_collector"
            story = validate_story(before, after)
            report["story_progress"] = story
            report["storyCollectorVerified"] = True
            report["stage"] = "guest_restart_control"
            readers["guest"]("shell","am","force-stop",PACKAGE)
            readers["guest"]("shell","am","start","-W","-n",ACTIVITY,"--es","command","control")
            restarted = wait_marker(readers["guest"],"FIXTURE_RESTART_CONTROL",anchor=True)
            bad_v2 = summarize_pair(before["host"],after["host"],before["guest"],restarted)
            bad_story = summarize_story_pair(before["host"],after["host"],before["guest"],restarted)
            if (bad_v2["guest"]["status"] != "process_changed" or bad_story["guest"]["status"] != "process_changed"
                    or bad_v2["host"] != v2["host"] or bad_story["host"] != story["host"]):
                raise Blocked("restart_rejection_or_role_isolation_failed")
            report["guestRestartRejectedBothCollectors"] = True
            report["hostEvidenceUnchangedByGuestRestart"] = True
            report["stage"] = "complete"
            report["integratedSyntheticPairPassed"] = True
        finally:
            lab.stop_pair(procs)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--lab-reference", required=True, type=Path)
    p.add_argument("--report", required=True, type=Path)
    args = p.parse_args()
    report = {"schema":1,"scope":"owned_same_run_synthetic_tcp_and_actual_collector_not_engine",
              "sourceRevision":os.environ.get("GITHUB_SHA"),"stage":"admission",
              "integratedSyntheticPairPassed":False,"sameRunSyntheticTcpVerified":False,
              "emulatorVersionVerified":False,"kvmUsable":False,
              "syntheticFixtureBuilt":False,"twoOwnedEmulatorsBooted":False,
              "preStartRoundTripBoth":False,"v2CollectorVerified":False,
              "storyCollectorVerified":False,"guestRestartRejectedBothCollectors":False,
              "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,
              "udpProbeRepeated":False,"externalProbeTargets":False,
              "actualEngineContinuityVerified":False,"sharedGameplayVerified":False}
    try:
        run(args, report)
    except Exception as e:
        # Never emit command arguments, raw logs, identities, addresses or nonce.
        category = str(e)
        report["failureCategory"] = category if re.fullmatch(r"[a-z0-9_]{1,100}", category) else type(e).__name__
    args.report.write_text(json.dumps(report,sort_keys=True,indent=2)+"\n")
    print(json.dumps(report,sort_keys=True))
    return 0 if report["integratedSyntheticPairPassed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
