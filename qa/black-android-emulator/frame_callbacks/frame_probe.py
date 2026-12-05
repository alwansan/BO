#!/usr/bin/env python3
"""Owned main-Looper Choreographer cancellation and fresh callback chain."""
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
COMPONENT="org.blacklab.frameprobe/.FrameProbe"
FLAGS=("identityVerified","mainThreadOnly","sameChoreographer","callbackError","postedA","postedOld",
       "postedControl","removedOld","postedB","postedFinal","cleanupReturned","reachedFinal")
COUNTS=("aCount","bCount","controlCount","finalCount","oldCount","unexpected")
TIMES=("delayedPostMs","removedMs","finalPostMs","finalArrivalMs","quietMs")
FIELDS=set(FLAGS+COUNTS+TIMES)|{"outcome","delayMs","quietTargetMs","events"}
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("pass","incomplete") and r["delayMs"]==500 and r["quietTargetMs"]==300,"app_category")
    need(all(n.integer(r[k],0,64) for k in COUNTS) and all(n.integer(r[k],-1,30000) for k in TIMES),"app_bounds")
    rows=r["events"]
    need(type(rows) is list and len(rows)<=16,"event_inventory")
    for e in rows:
        need(type(e) is dict and set(e)=={"label","frameDeltaNs","uptimeDeltaMs"} and e["label"] in ("A","B1","control","B2","old")
             and n.integer(e["frameDeltaNs"],-30000000000,30000000000) and n.integer(e["uptimeDeltaMs"],0,30000),"event_shape")
    return r
def full_pass(r,code):
    if not (code==-1 and r["outcome"]=="pass" and all(r[k] is (k!="callbackError") for k in FLAGS)
         and [r[k] for k in COUNTS]==[1,1,1,1,0,0] and r["quietMs"]>=300
         and 0<=r["delayedPostMs"]<=r["removedMs"]<r["delayedPostMs"]+500):
        return False
    rows=r["events"];labels=[e["label"] for e in rows]
    if labels not in (["A","B1","control","B2"],["A","control","B1","B2"]):return False
    e={x["label"]:x for x in rows}
    frames=[x["frameDeltaNs"] for x in rows];times=[x["uptimeDeltaMs"] for x in rows]
    return (frames[0]==0 and 0<frames[1]<=frames[2]<frames[3] and times==sorted(times)
        and times[0]<=r["delayedPostMs"]<=r["removedMs"]<=times[1]
        and e["control"]["uptimeDeltaMs"]>=r["delayedPostMs"]+500
        and r["finalPostMs"]>=max(times[1:3]) and times[3]>=r["finalPostMs"]+500
        and r["finalArrivalMs"]>=times[3])
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=12000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def self_test():
    from copy import deepcopy
    good={**{k:k!="callbackError" for k in FLAGS},**dict(zip(COUNTS,[1,1,1,1,0,0])),
          "outcome":"pass","delayMs":500,"quietTargetMs":300,"delayedPostMs":1,"removedMs":2,
          "finalPostMs":515,"finalArrivalMs":1030,"quietMs":301,
          "events":[dict(label=l,frameDeltaNs=f,uptimeDeltaMs=t) for l,f,t in
              [("A",0,0),("B1",16000000,19),("control",510000000,515),("B2",1020000000,1030)]]}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    r,code=parse_result(output(good));assert full_pass(r,code)
    alternate=deepcopy(good);alternate["events"][1:3]=[
        dict(label="control",frameDeltaNs=510000000,uptimeDeltaMs=515),
        dict(label="B1",frameDeltaNs=510000000,uptimeDeltaMs=515)]
    assert full_pass(*parse_result(output(alternate)))
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=not x[k];cases.append(x)
    for k in COUNTS:
        x=deepcopy(good);x[k]+=1;cases.append(x)
    for k,v in [("delayMs",499),("quietTargetMs",299),("quietMs",299),("removedMs",501),
                ("removedMs",0),("delayedPostMs",20),("finalPostMs",514),("finalArrivalMs",1029),("outcome","incomplete")]:
        x=deepcopy(good);x[k]=v;cases.append(x)
    for i,k,v in [(0,"label","old"),(1,"label","control"),(2,"label","old"),(3,"label","B1"),
        (0,"frameDeltaNs",1),(1,"frameDeltaNs",0),(2,"frameDeltaNs",1000000),
        (3,"frameDeltaNs",510000000),(2,"uptimeDeltaMs",500),(3,"uptimeDeltaMs",1014),(1,"uptimeDeltaMs",1)]:
        x=deepcopy(good);x["events"][i][k]=v;cases.append(x)
    x=deepcopy(good);x["events"].pop();cases.append(x)
    x=deepcopy(good);x["events"].append(dict(label="old",frameDeltaNs=1200000000,uptimeDeltaMs=1230));cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"delayMs": 500','"delayMs": 500, "delayMs": 500')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",events=good["events"][:2],reachedFinal=False)
    assert not full_pass(*parse_result(output(partial,0)))
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "matchedDelayedControlRequired":True,"cancellationBeforeDueRequired":True,
        "eitherControlB1OrderingAccepted":True,"lateOldCallbackRejected":True,"partialNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"FrameProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic Frame"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_frame_callback_retirement",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "frameCallbackRetirementVerified":False,"delayedControlObserved":False,"freshChainVerified":False,
            "actualRenderedFramesVerified":False,"fpsVerified":False,"gameSchedulerTested":False,
            "windowPresentationVerified":False,"rawFrameTimestampsRetained":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-frame-") as tmp:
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
            stage="synthetic_frame_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_frame",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_frame","-port",serial.split("-")[1],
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
                stage="install_synthetic_frame_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="frame_callback_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                need(full_pass(app,code),"frame_callback_retirement_oracle_failed")
                report["frameCallbackRetirementVerified"]=True
                report["delayedControlObserved"]=True
                report["freshChainVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="main_looper_delayed_frame_callback_removed_control_and_fresh_chain_verified"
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
        raise SystemExit("usage: frame_probe.py REPORT.json | --self-test")
