#!/usr/bin/env python3
"""Owned remote Binder death and automatic reconnection."""
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import subprocess
import sys
import tempfile
import zipfile
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/"surface_lifecycle"))
import surface_probe as prior
n=prior.n
w=prior.w
sdk_gate=prior.sdk_gate
need=prior.need
COMPONENT="org.blacklab.reconnectprobe/.ReconnectProbe"
FLAGS=("identityVerified","deathLinked","oldBinderDead","oldStateRetired","freshIdentity","clientRetained","cleanupVerified")
COUNTS={"binds":1,"connections":2,"disconnects":1,"deaths":1,"sends":3,"unbinds":1,"unexpected":0,"activeGeneration":0,"acceptedValue":0}
FIELDS=set(FLAGS)|set(COUNTS)|{"outcome","replies","trace"}
PREFIX=["identity","bind_returned","connected_a","open_sent","accepted_a","death_linked","terminate_sent"]
MIDDLE=["death_a","disconnected_a","connected_b"]
SUFFIX=["recovery_admitted","recover_sent","accepted_b","client_retained","unbind_returned","complete"]
REPLIES=[dict(generation=g,nonce=1011 if g==1 else 2021,serviceBefore=0,clientBefore=0,acceptedValue=g*111,
        sameUid=True,distinctFromClient=True,requestUidVerified=True,freshFromPrevious=g==2) for g in (1,2)]
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("pass","incomplete") and all(n.integer(r[k],0,65535) for k in COUNTS),"app_values")
    tr=r["trace"];need(type(tr) is list and len(tr)<=24 and all(type(v) is str and v in PREFIX+MIDDLE+SUFFIX for v in tr),"trace_shape")
    rows=r["replies"];need(type(rows) is list and len(rows)<=2,"reply_inventory")
    for row in rows:
        need(type(row) is dict and set(row)==set(REPLIES[0]) and all(type(row[k]) is bool for k in
            ("sameUid","distinctFromClient","requestUidVerified","freshFromPrevious")) and
            all(n.integer(row[k],0,65535) for k in ("generation","nonce","serviceBefore","clientBefore","acceptedValue")),"reply_shape")
    return r
def full_pass(r,code):
    tr=r["trace"];mid=tr[7:10]
    return (code==-1 and r["outcome"]=="pass" and all(r[k] is True for k in FLAGS)
        and all(r[k]==v for k,v in COUNTS.items()) and len(tr)==16 and tr[:7]==PREFIX and tr[10:]==SUFFIX
        and sorted(mid)==sorted(MIDDLE) and mid.index("disconnected_a")<mid.index("connected_b") and r["replies"]==REPLIES)
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=12000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def self_test():
    from copy import deepcopy
    good={**{k:True for k in FLAGS},**COUNTS,"outcome":"pass","replies":deepcopy(REPLIES),"trace":PREFIX+MIDDLE+SUFFIX}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    assert full_pass(*parse_result(output(good)))
    for m in (["disconnected_a","death_a","connected_b"],["disconnected_a","connected_b","death_a"]):
        alt=deepcopy(good);alt["trace"]=PREFIX+m+SUFFIX;assert full_pass(*parse_result(output(alt)))
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for k in COUNTS:
        x=deepcopy(good);x[k]+=1;cases.append(x)
    for k in FIELDS:
        x=deepcopy(good);x.pop(k);cases.append(x)
    for i in range(16):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(15):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2])
        if not full_pass(x,-1):cases.append(x)
    for i in range(2):
        x=deepcopy(good);x["replies"].pop(i);cases.append(x)
        for k,v in REPLIES[i].items():
            x=deepcopy(good);x["replies"][i][k]=not v if type(v) is bool else v+1;cases.append(x)
        x=deepcopy(good);x["replies"][i]["pid"]=123;cases.append(x)
    x=deepcopy(good);x["replies"].reverse();cases.append(x)
    x=deepcopy(good);x["trace"]=PREFIX+["connected_b","disconnected_a","death_a"]+SUFFIX;cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"binds": 1','"binds": 1, "binds": 1')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",trace=PREFIX,replies=good["replies"][:1],cleanupVerified=False)
    assert not full_pass(*parse_result(output(partial,0)))
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "actualDeathAndDisconnectRequired":True,"automaticReconnectionRequired":True,"freshStateRequired":True,
        "independentDeathCallbackOrderAccepted":True,"partialNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"ReconnectProbe.java",HERE/"WorkerService.java"],timeout=60)
    w.run(["jar","--create","--file",jar,"-C",classes,"."],timeout=30)
    w.run([tools/"d8","--lib",android,"--min-api","29","--output",dex,jar],timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1,"dex_output")
    w.run([tools/"aapt2","link","--manifest",HERE/"AndroidManifest.xml","-I",android,
           "--min-sdk-version","29","--target-sdk-version","35","-o",unsigned],timeout=60)
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Binder Reconnect"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_remote_binder_reconnect",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "remoteBinderDeathVerified":False,"frameworkDisconnectVerified":False,"automaticReconnectionVerified":False,
            "freshRemoteServiceStateVerified":False,"independentHostProcessExitVerified":False,
            "naturalFailureRecoveryVerified":False,"forcedStopUsed":False,"gameServiceTested":False,"rawProcessIdsRetained":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-binder-reconnect-") as tmp:
            root=Path(tmp); sdk=w.sdk_tools(); repair=report["libpulseRepair"]
            stage="emulator_runtime"; version=None; diag={}
            if w.installed_tools()["emulator"]:
                version=w.version(sdk,diag,repair)
                report["initialVersionDiagnostic"]=diag
            if version is None or version<w.MIN:
                stage="emulator_provision"
                report["emulatorProvisionExitCode"]=w.stable_sdk_install(sdk,["emulator","platform-tools"],420).returncode
                need(report["emulatorProvisionExitCode"]==0,"emulator_provision_failed")
                stage="emulator_runtime"; diag={}
                version=w.version(sdk,diag,repair)
            report["runtimeDiagnostic"]=diag
            report["emulatorVersion"]=".".join(map(str,version))
            need(version>=w.MIN and diag.get("versionExitCode")==0,"runtime_version_gate")
            need(diag["libpulseCheck"]["before"]["status"]=="resolved" or repair["verified"] is True,
                 "libpulse_dependency_not_verified")
            stage="acceleration"
            acc=w.run(["emulator","-accel-check"],timeout=20,check=False)
            report["accelerationUsable"]=acc.returncode==0 and bool(re.search(
                r"KVM[^\n]*installed and usable",acc.stdout+acc.stderr,re.I))
            need(report["accelerationUsable"],"kvm_acceleration_unavailable")
            stage="public_sdk_inventory"
            report["publicSdkInventory"]={}
            need(sdk_gate.prepare(sdk,report["publicSdkInventory"]),"sdk_inventory_admission_failed")
            stage="synthetic_binder_reconnect_build"
            apk=build_apk(sdk,root/"build"); report["syntheticApkBuilt"]=True
            stage="adb_isolation"
            w.run(["adb","start-server"])
            need(not any(l.strip() for l in w.run(["adb","devices"]).stdout.splitlines()[1:]),
                 "unexpected_existing_adb_devices")
            env=dict(os.environ,ANDROID_AVD_HOME=str(root/"avds"))
            Path(env["ANDROID_AVD_HOME"]).mkdir()
            serial=w.SERIALS["a"]; proc=None
            try:
                stage="create_single_avd"
                w.run(["avdmanager","create","avd","--force","--name","black_binder_reconnect",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_binder_reconnect","-port",serial.split("-")[1],
                      "-accel","on","-no-window","-gpu","swiftshader_indirect","-no-snapshot",
                      "-wipe-data","-no-audio","-no-boot-anim","-cores","2","-memory","2048"]
                with (root/"boot.log").open("wb") as log:
                    proc=subprocess.Popen(args,env=env,stdout=log,stderr=subprocess.STDOUT)
                n.wait_boot(serial,proc)
                devices=[l for l in w.run(["adb","devices"]).stdout.splitlines()[1:] if l.strip()]
                need(devices==[serial+"\tdevice"],"single_owned_device_not_confirmed")
                stage="guest_identity"
                abi=w.adb(serial,"shell","getprop","ro.product.cpu.abi").stdout.strip()
                kernel=w.adb(serial,"shell","uname","-m").stdout.strip()
                api=w.adb(serial,"shell","getprop","ro.build.version.sdk").stdout.strip()
                with (root/"boot.log").open("rb") as f:
                    banner=w.parse_version(f.read(262144).decode("utf-8",errors="replace"))
                report["guestIdentity"]={"abi":abi if abi=="x86_64" else "other",
                    "kernel":kernel if kernel=="x86_64" else "other",
                    "api":35 if api=="35" else None,"bootRuntimeMatches":banner==version}
                need(abi=="x86_64" and kernel=="x86_64" and api=="35" and banner==version,
                     "guest_abi_runtime_mismatch")
                stage="install_synthetic_binder_reconnect_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="binder_reconnect_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                need(full_pass(app,code),"binder_reconnect_oracle_failed")
                report["remoteBinderDeathVerified"]=True
                report["frameworkDisconnectVerified"]=True
                report["automaticReconnectionVerified"]=True
                report["freshRemoteServiceStateVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="remote_binder_death_automatic_reconnection_fresh_state_verified"
                rc=0
            finally:
                if proc is not None:
                    w.stop_pair({"a":proc})
    except (w.Blocked,subprocess.TimeoutExpired,OSError,ValueError,KeyError,TypeError) as e:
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
        print(json.dumps(sdk_gate.self_test()))
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(probe(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: reconnect_probe.py REPORT.json | --self-test")
