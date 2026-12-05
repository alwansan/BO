#!/usr/bin/env python3
"""One new app-UID diagnostic on an owned stock pair; not a game/phone test."""
import json
import os
from pathlib import Path
import re
import secrets
import select
import subprocess
import sys
import tempfile
import time
import zipfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "network"))
import direct_wlan as w

PACKAGE = "org.blacklab.wlan"
COMPONENT = PACKAGE + "/.PeerProbe"
BUILD_TOOLS = "35.0.0"
FIELDS = ("sent", "validReceived", "invalidReceived", "sequenceMask", "ioErrors",
          "appUidVerified", "internetPermissionGranted", "boundOwnedAddress",
          "networkStatePermissionGranted", "matchingWifiNetworks", "selectedWifiIsDefault",
          "explicitWifiBound", "defaultNetworkCategory", "failureBoundary", "errorCategory", "outcome")
FLAGS = ("appUidVerified", "internetPermissionGranted", "boundOwnedAddress",
         "networkStatePermissionGranted", "selectedWifiIsDefault", "explicitWifiBound")
ENUMS = {
    "defaultNetworkCategory": {"not_observed", "none", "wifi", "other", "vpn", "unknown"},
    "failureBoundary": {"identity", "arguments", "framework_network_selection", "network_bind",
                        "local_bind", "network_recheck", "send_request", "receive", "send_ack", "complete"},
    "errorCategory": {"none", "network_unreachable", "host_unreachable", "access_denied",
                      "address_unavailable", "address_in_use", "network_down", "connection_refused",
                      "other_errno", "timeout", "main_thread_policy", "security", "socket_exception",
                      "io_exception", "admission", "other_exception"},
}
OUTCOMES = {"pass", "packet_mismatch", "timeout", "security_exception",
            "admission_or_identity", "socket_or_runtime_error", "not_started"}

def need(ok, reason):
    if not ok:
        raise w.Blocked(reason)

def parse_result(output):
    fields = {}
    for key, value in re.findall(r"(?m)^INSTRUMENTATION_RESULT: ([A-Za-z]+)=([^\r\n]*)\r?$", output):
        if key in FIELDS:
            need(key not in fields, "duplicate_instrumentation_field")
            fields[key] = value
    need(set(fields) == set(FIELDS), "instrumentation_fields_missing")
    codes = re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$", output)
    need(len(codes) == 1 and codes[0] in ("-1", "0"), "instrumentation_code_invalid")
    need(fields["outcome"] in OUTCOMES, "instrumentation_outcome_invalid")
    need(all(fields[k] in allowed for k,allowed in ENUMS.items()), "instrumentation_category_invalid")
    for key in FIELDS:
        if key=="outcome" or key in ENUMS:
            continue
        need(re.fullmatch(r"[0-9]{1,2}", fields[key]) is not None,
             "instrumentation_counter_invalid")
        fields[key] = int(fields[key])
    need(0 <= fields["sent"] <= 4 and 0 <= fields["validReceived"] <= 4
         and 0 <= fields["invalidReceived"] <= 1 and 0 <= fields["sequenceMask"] <= 15
         and 0 <= fields["ioErrors"] <= 1
         and all(fields[k] in (0, 1) for k in FLAGS)
         and fields["matchingWifiNetworks"] in (0,1,2), "instrumentation_budget_invalid")
    fields["resultCode"] = int(codes[0])
    return fields

def exact_pass(p):
    return (p["resultCode"] == -1 and p["outcome"] == "pass"
            and p["sent"] == p["validReceived"] == 4 and p["sequenceMask"] == 15
            and p["invalidReceived"] == p["ioErrors"] == 0
            and all(p[k] == 1 for k in FLAGS if k!="selectedWifiIsDefault")
            and p["matchingWifiNetworks"] == 1 and p["failureBoundary"] == "complete"
            and p["errorCategory"] == "none" and p["defaultNetworkCategory"] in ("none","wifi","other")
            and (p["selectedWifiIsDefault"]==0 or p["defaultNetworkCategory"]=="wifi"))

def self_test():
    fields = dict(zip(FIELDS, [4, 4, 0, 15, 0, 1, 1, 1, 1, 1, 0, 1,
                               "other", "complete", "none", "pass"]))
    def output(d=fields, code=-1):
        return "".join("INSTRUMENTATION_RESULT: %s=%s\n" % (k,v) for k,v in d.items()) + \
            "INSTRUMENTATION_CODE: %s\n" % code
    assert exact_pass(parse_result(output()))
    for changed in (dict(fields, validReceived=3), dict(fields, appUidVerified=0),
                    dict(fields, internetPermissionGranted=0), dict(fields, boundOwnedAddress=0),
                    dict(fields, invalidReceived=1), dict(fields, sequenceMask=7),
                    dict(fields, ioErrors=1), dict(fields, outcome="timeout"),
                    dict(fields, networkStatePermissionGranted=0),
                    dict(fields, matchingWifiNetworks=0), dict(fields, matchingWifiNetworks=2),
                    dict(fields, explicitWifiBound=0), dict(fields, defaultNetworkCategory="vpn"),
                    dict(fields, selectedWifiIsDefault=1), dict(fields, failureBoundary="send_request"),
                    dict(fields, errorCategory="socket_exception")):
        assert not exact_pass(parse_result(output(changed)))
    assert not exact_pass(parse_result(output(code=0)))
    for bad in (output(dict(fields, sent=5)), output(dict(fields, outcome="unknown")),
                output(dict(fields, errorCategory="raw exception text")),
                output(dict(fields, matchingWifiNetworks=3)),
                output({k:v for k,v in fields.items() if k!="sent"}),
                output()+"INSTRUMENTATION_RESULT: sent=4\n", output()+"INSTRUMENTATION_CODE: -1\n"):
        try:
            parse_result(bad)
        except w.Blocked:
            pass
        else:
            raise AssertionError("malformed result accepted")
    print("APP_SANDBOX_ORACLE_SELF_TEST_PASS")

def build_apk(sdk, root):
    tools = sdk / "build-tools" / BUILD_TOOLS
    android = sdk / "platforms/android-35/android.jar"
    classes, dex = root/"classes", root/"dex"
    classes.mkdir(); dex.mkdir()
    jar, unsigned, aligned, signed = (root/n for n in ("classes.jar", "unsigned.apk", "aligned.apk", "synthetic.apk"))
    w.run(["javac", "--release", "8", "-classpath", android, "-d", classes, HERE/"PeerProbe.java"], timeout=60)
    w.run(["jar", "--create", "--file", jar, "-C", classes, "."], timeout=30)
    w.run([tools/"d8", "--lib", android, "--min-api", "28", "--output", dex, jar], timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1, "dex_output")
    w.run([tools/"aapt2", "link", "--manifest", HERE/"AndroidManifest.xml", "-I", android,
           "--min-sdk-version", "28", "--target-sdk-version", "35", "-o", unsigned], timeout=60)
    with zipfile.ZipFile(unsigned, "a", compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex", "classes.dex")
    w.run([tools/"zipalign", "-f", "4", unsigned, aligned], timeout=30)
    key = root/"ephemeral.p12"
    password = secrets.token_hex(16)
    w.run(["keytool", "-genkeypair", "-storetype", "PKCS12", "-keystore", key,
           "-storepass", password, "-keypass", password, "-alias", "synthetic",
           "-keyalg", "RSA", "-keysize", "2048", "-validity", "2",
           "-dname", "CN=BLACK Lab Synthetic"], timeout=60)
    w.run([tools/"apksigner", "sign", "--ks", key, "--ks-key-alias", "synthetic",
           "--ks-pass", "pass:"+password, "--key-pass", "pass:"+password,
           "--out", signed, aligned], timeout=60)
    w.run([tools/"apksigner", "verify", "--verbose", signed], timeout=30)
    return signed

def command(slot, mode, addresses, nonce):
    peer = "b" if slot == "a" else "a"
    return ["adb", "-s", w.SERIALS[slot], "shell", "am", "instrument", "-w", "-r",
            "-e", "mode", mode, "-e", "local", str(addresses[slot]),
            "-e", "peer", str(addresses[peer]), "-e", "nonce", nonce, COMPONENT]

def admit(addresses):
    routes = w.packet_admission(addresses)
    need(set(routes)=={"a","b"} and all(d["direct"] is True for d in routes.values()),
         "direct_app_routes_not_confirmed")
    return routes

def exchange(source, target, addresses, out):
    # ADB starts instrumentation and reads its bounded status only.
    # The synthetic packets themselves travel over the two app UDP sockets.
    admit(addresses)
    nonce = secrets.token_hex(8)
    server = subprocess.Popen(command(target,"server",addresses,nonce), stdout=subprocess.PIPE,
                              stderr=subprocess.DEVNULL)
    prefix = bytearray()
    try:
        deadline = time.monotonic()+18
        while not re.search(rb"(?m)^INSTRUMENTATION_STATUS: ready=1\r?$", prefix):
            remaining = deadline-time.monotonic()
            need(remaining>0, "app_listener_ready_timeout")
            readable,_,_=select.select([server.stdout],[],[],remaining)
            need(bool(readable), "app_listener_ready_timeout")
            data=os.read(server.stdout.fileno(),4096)
            if not data:
                # A listener rejected before READY may still have a valid bounded
                # instrumentation result. Retain it rather than a raw exception/log.
                try:
                    out["server"]=parse_result(prefix.decode("utf-8"))
                except (w.Blocked,UnicodeError):
                    out["serverResultAvailable"]=False
                raise w.Blocked("app_listener_exited_before_ready")
            prefix.extend(data)
            need(len(prefix)<=32768, "unexpected_instrumentation_output_size")
        out["listenerReady"]=True
        out["admissionRoutes"]=admit(addresses)
        out["clientStarted"]=True
        client=w.run(command(source,"client",addresses,nonce), timeout=32, check=False)
        remaining_output,_=server.communicate(timeout=38)
        need(client.returncode==0 and server.returncode==0, "instrumentation_transport_failed")
        out["client"]=parse_result(client.stdout)
        out["server"]=parse_result((bytes(prefix)+remaining_output).decode("utf-8"))
        out["passed"]=exact_pass(out["client"]) and exact_pass(out["server"])
        need(out["passed"], "app_packet_oracle_failed")
    finally:
        if server.poll() is None:
            server.kill()
            server.communicate()

def probe(path):
    report={"schema":1,"evidenceKind":"owned_x86_64_app_uid_udp_wlan0",
            "networkSelectionPolicy":"explicit_unique_owned_wifi_per_socket",
            "run":os.environ.get("GITHUB_RUN_ID","local"),
            "sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,
            "externalProbeTargets":False,"sharedGameplayVerified":False,
            "nativeArm64Verified":False,"physicalPhonePairVerified":False,
            "syntheticApkBuilt":False,"syntheticApkInstalledBoth":False,
            "appUidUdpVerified":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False},
            "directions":{}}
    stage="host_admission"; rc=1
    try:
        need(w.hosted_repair_allowed(), "exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(), "kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-app-") as tmp:
            root=Path(tmp); sdk=w.sdk_tools(); repair=report["libpulseRepair"]
            stage="emulator_runtime"; v=None; diag={}
            if w.installed_tools()["emulator"]:
                v=w.version(sdk,diag,repair)
                report["initialVersionDiagnostic"]=diag
            if v is None or v<w.MIN:
                stage="emulator_provision"
                report["emulatorProvisionExitCode"]=w.stable_sdk_install(sdk,["emulator","platform-tools"],420).returncode
                need(report["emulatorProvisionExitCode"]==0,"emulator_provision_failed")
                stage="emulator_runtime"; diag={}
                v=w.version(sdk,diag,repair)
            report["runtimeDiagnostic"]=diag
            report["emulatorVersion"]=".".join(map(str,v))
            need(v>=w.MIN and diag.get("versionExitCode")==0, "runtime_version_gate")
            dependency=diag["libpulseCheck"]
            need(dependency["before"]["status"]=="resolved" or repair["verified"] is True,
                 "libpulse_dependency_not_verified")
            stage="acceleration"
            acc=w.run(["emulator","-accel-check"],timeout=20,check=False)
            report["accelerationUsable"]=acc.returncode==0 and bool(re.search(
                r"KVM[^\n]*installed and usable",acc.stdout+acc.stderr,re.I))
            need(report["accelerationUsable"],"kvm_acceleration_unavailable")
            stage="public_sdk"
            report["publicSdkInstallExitCode"]=w.stable_sdk_install(
                sdk,[w.IMAGE,"platforms;android-35","build-tools;"+BUILD_TOOLS],420).returncode
            need(report["publicSdkInstallExitCode"]==0,"sdk_provision_failed")
            stage="synthetic_app_build"
            apk=build_apk(sdk,root); report["syntheticApkBuilt"]=True
            stage="adb_isolation"
            w.run(["adb","start-server"])
            need(not any(l.strip() for l in w.run(["adb","devices"]).stdout.splitlines()[1:]),
                 "unexpected_existing_adb_devices")
            env=dict(os.environ,ANDROID_AVD_HOME=str(root/"avds"))
            Path(env["ANDROID_AVD_HOME"]).mkdir()
            procs={}
            try:
                stage="create_pair"
                for slot in ("a","b"):
                    w.run(["avdmanager","create","avd","--force","--name","black_app_"+slot,
                           "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_pair"
                report["bootReadyOrder"]=[]
                for slot in ("a","b"):
                    serial=w.SERIALS[slot]
                    args=["emulator","-avd","black_app_"+slot,"-port",serial.split("-")[1],
                          "-accel","on","-no-window","-gpu","swiftshader_indirect","-no-snapshot",
                          "-wipe-data","-no-audio","-no-boot-anim","-cores","2","-memory","2048"]
                    with (root/(slot+".log")).open("wb") as log:
                        procs[slot]=subprocess.Popen(args,env=env,stdout=log,stderr=subprocess.STDOUT)
                    w.wait_boot(serial,procs[slot])
                    report["bootReadyOrder"].append(slot)
                devices=[l for l in w.run(["adb","devices"]).stdout.splitlines()[1:] if l.strip()]
                need(len(devices)==2 and {l.split()[0] for l in devices if l.endswith("\tdevice")}==set(w.SERIALS.values()),"owned_pair_not_confirmed")
                stage="abi_runtime"
                report["devices"]={}
                for slot,serial in w.SERIALS.items():
                    abi=w.adb(serial,"shell","getprop","ro.product.cpu.abi").stdout.strip()
                    kernel=w.adb(serial,"shell","uname","-m").stdout.strip()
                    with (root/(slot+".log")).open("rb") as f:
                        banner=w.parse_version(f.read(262144).decode("utf-8",errors="replace"))
                    report["devices"][slot]={"abi":abi if abi in ("x86_64","arm64-v8a") else "other",
                                              "kernel":kernel if kernel in ("x86_64","aarch64") else "other",
                                              "bootRuntimeMatches":banner==v}
                    need(abi=="x86_64" and kernel=="x86_64" and banner==v,"guest_runtime_or_abi")
                stage="readiness"
                report["noPortMappingsBefore"]=w.no_mappings()
                need(report["noPortMappingsBefore"],"forwarding_not_absent")
                _,settled,addresses,readiness=w.observe_readiness()
                report["readinessObservation"]=readiness
                need(readiness["stableCompletePairVerified"] and w.readiness_complete(settled,addresses),
                     "stable_owned_wifi_not_verified")
                stage="install_synthetic_app"
                for serial in w.SERIALS.values():
                    install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                    need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalledBoth"]=True
                for source,target in (("a","b"),("b","a")):
                    stage="app_udp_"+source+"_to_"+target
                    out={}; report["directions"][source+"To"+target.upper()]=out
                    exchange(source,target,addresses,out)
                stage="post_no_forwarding"
                report["noPortMappingsAfter"]=w.no_mappings()
                need(report["noPortMappingsAfter"],"forwarding_after_app_exchange")
                report["appUidUdpVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="app_uid_bidirectional_udp_verified"
                rc=0
            finally:
                if report.get("noPortMappingsBefore") and "noPortMappingsAfter" not in report:
                    try:
                        report["noPortMappingsAfter"]=w.no_mappings()
                    except (w.Blocked,subprocess.TimeoutExpired,OSError,ValueError):
                        report["noPortMappingsAfter"]=False
                w.stop_pair(procs)
    except (w.Blocked,subprocess.TimeoutExpired,OSError,ValueError,KeyError) as e:
        report["failureStage"]=stage
        report["outcome"]=str(e) if isinstance(e,w.Blocked) else type(e).__name__
    finally:
        path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(report,indent=2)+"\n"
        path.write_text(data)
        print(data,end="")
    return rc

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(probe(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: app_probe.py REPORT.json | --self-test")
