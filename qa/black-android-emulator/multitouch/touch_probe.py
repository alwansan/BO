#!/usr/bin/env python3
"""Owned app MotionEvent dispatch and visible-state oracle, not physical touch."""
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
PACKAGE="org.blacklab.touchprobe"
COMPONENT=PACKAGE+"/.TouchProbe"
FLAGS=("appUidVerified","process64Bit","stableOwnedView")
FIELDS=set(FLAGS)|{"boundary","outcome","primaryAbi","kernelArch","viewWidth","viewHeight",
    "injectionAttempts","injectionCallsReturned","acceptedEvents","rejectedEvents","firstReject","activeMask",
    "events","displayObservations"}
EVENT_NUM=("step","action","changedId","indexOf3","indexOf9","beforeMask","eventMask","afterMask")
EVENT_FLAGS=("coordinatesFinite","sourceVerified","streamTimeVerified")
EVENT_FIELDS=set(EVENT_NUM)|set(EVENT_FLAGS)|{"coordinatePolicy","coordinatesVerified"}
DISPLAY_FIELDS={"step","expectedMask","samples","matchPoints","priorMarkerPoints","verified"}
# Independently encoded expected evidence tuple: step, action, changed ID, indexes 3/9, masks before/event/after.
EXPECTED=[
    (1,0,3,0,-1,0,1,1),(2,5,9,0,1,1,3,3),(3,2,-1,0,1,3,3,3),
    (4,6,3,0,1,3,3,2),(5,2,-1,-1,0,2,2,2),(6,1,9,-1,0,2,2,0),
    (7,0,9,-1,0,0,2,2),(8,5,3,1,0,2,3,3),(9,2,-1,1,0,3,3,3),
    (10,3,-1,1,0,3,3,0),(11,0,3,0,-1,0,1,1),(12,1,3,0,-1,1,1,0)]
CHECKPOINTS=[(0,0),(3,3),(4,2),(6,0),(9,3),(10,0),(11,1),(12,0)]
BOUNDARIES=set("identity initial_view input_dispatch display_checkpoint complete".split())
OUTCOMES=set("identity_rejected owned_view_unverified input_unverified display_unverified runtime_error pass".split())
REJECTIONS=set("""none unexpected_event action_or_count source pointer_identity tool_type coordinates
action_index changed_pointer event_time fresh_down_time stream_down_time active_pointer_state""".split())

def event_pass(e,i):
    cancel=EXPECTED[i][1]==3
    return (type(e) is dict and set(e)==EVENT_FIELDS and all(type(e[k]) is int for k in EVENT_NUM)
            and tuple(e[k] for k in EVENT_NUM)==EXPECTED[i] and all(e[k] is True for k in EVENT_FLAGS)
            and type(e["coordinatesVerified"]) is bool
            and e["coordinatePolicy"]==("cancel_nonpositional" if cancel else "local_required")
            and (cancel or e["coordinatesVerified"] is True))

def checkpoint_pass(d):
    return (d["verified"] is True and 1<=d["samples"]<=12
            and d["matchPoints"]==36 and d["priorMarkerPoints"]==0)

def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["boundary"] in BOUNDARIES and r["outcome"] in OUTCOMES and r["firstReject"] in REJECTIONS
         and r["primaryAbi"] in ("x86_64","other") and r["kernelArch"] in ("x86_64","other")
         and all(n.integer(r[k],0,4096) for k in ("viewWidth","viewHeight"))
         and all(n.integer(r[k],0,12) for k in ("injectionAttempts","injectionCallsReturned","acceptedEvents"))
         and n.integer(r["rejectedEvents"],0,32) and n.integer(r["activeMask"],0,3),"app_bounds")
    need(r["injectionCallsReturned"]<=r["injectionAttempts"] and r["acceptedEvents"]<=r["injectionAttempts"],
         "input_count_boundary")
    need((r["rejectedEvents"]==0)==(r["firstReject"]=="none"),"rejection_summary")
    need(not r["stableOwnedView"] or (r["appUidVerified"] and r["process64Bit"]
         and r["primaryAbi"]==r["kernelArch"]=="x86_64" and min(r["viewWidth"],r["viewHeight"])>=96),
         "view_identity")
    es=r["events"]
    need(type(es) is list and len(es)==r["acceptedEvents"] and len(es)<=12,"event_count")
    need(not es or r["stableOwnedView"],"events_without_admission")
    for i,e in enumerate(es):
        need(event_pass(e,i),"event_identity_or_state")
    need(r["activeMask"]==(EXPECTED[len(es)-1][-1] if es else 0),"active_mask_summary")
    ds=r["displayObservations"]
    need(type(ds) is list and len(ds)<=len(CHECKPOINTS),"display_count")
    need(not ds or r["stableOwnedView"],"display_without_admission")
    for i,d in enumerate(ds):
        need(type(d) is dict and set(d)==DISPLAY_FIELDS and type(d["verified"]) is bool
             and all(type(d[k]) is int for k in DISPLAY_FIELDS-{"verified"})
             and (d["step"],d["expectedMask"])==CHECKPOINTS[i] and d["step"]<=len(es)
             and 0<=d["samples"]<=12 and 0<=d["matchPoints"]<=36 and 0<=d["priorMarkerPoints"]<=18,
             "checkpoint_identity")
        need(not d["verified"] or checkpoint_pass(d),"checkpoint_summary")
        if i: need(checkpoint_pass(ds[i-1]),"checkpoint_after_failure")
    if r["injectionAttempts"]:
        need(bool(ds) and checkpoint_pass(ds[0]),"input_without_baseline_display")
    # Sender may only advance past a required checkpoint after it has verified.
    for i,(step,_) in enumerate(CHECKPOINTS[1:],1):
        if r["injectionAttempts"]>step:
            need(len(ds)>i and checkpoint_pass(ds[i]),"input_after_unverified_checkpoint")
    return r

def full_pass(r,code):
    return (code==-1 and r["boundary"]=="complete" and r["outcome"]=="pass" and all(r[k] is True for k in FLAGS)
            and r["primaryAbi"]==r["kernelArch"]=="x86_64" and r["injectionAttempts"]==r["injectionCallsReturned"]==r["acceptedEvents"]==12
            and r["rejectedEvents"]==0 and r["activeMask"]==0 and len(r["displayObservations"])==len(CHECKPOINTS)
            and all(checkpoint_pass(d) for d in r["displayObservations"]))

def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=12000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code

def self_test():
    es=[dict(zip(EVENT_NUM,e),**{k:True for k in EVENT_FLAGS},
             coordinatePolicy="cancel_nonpositional" if e[1]==3 else "local_required",
             coordinatesVerified=e[1]!=3) for e in EXPECTED]
    ds=[{"step":s,"expectedMask":m,"samples":1,"matchPoints":36,"priorMarkerPoints":0,"verified":True}
        for s,m in CHECKPOINTS]
    good={**{k:True for k in FLAGS},"boundary":"complete","outcome":"pass","primaryAbi":"x86_64",
        "kernelArch":"x86_64","viewWidth":640,"viewHeight":900,"injectionAttempts":12,
        "injectionCallsReturned":12,"acceptedEvents":12,"rejectedEvents":0,"firstReject":"none",
        "activeMask":0,"events":es,"displayObservations":ds}
    def output(r,code=-1):
        return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    r,code=parse_result(output(good));assert full_pass(r,code) and r["events"][9]["coordinatesVerified"] is False
    # A CANCEL with matching local coordinates also satisfies the nonpositional
    # contract. The actual boolean must be retained in either case.
    matching=list(es);matching[9]=dict(matching[9],coordinatesVerified=True)
    r,code=parse_result(output(dict(good,events=matching)))
    assert full_pass(r,code) and r["events"][9]["coordinatesVerified"] is True
    cases=[dict(good,**{k:False}) for k in FLAGS]
    cases.extend([dict(good,acceptedEvents=11),dict(good,injectionAttempts=11),dict(good,injectionCallsReturned=11),
                  dict(good,activeMask=2),dict(good,primaryAbi="other"),dict(good,rejectedEvents=1),
                  dict(good,rejectedEvents=1,firstReject="unexpected_event"),dict(good,events=es[:11]),
                  dict(good,displayObservations=ds[:7])])
    for idx,change in [(3,{"changedId":9}),(4,{"indexOf9":1}),(4,{"indexOf3":0}),
                       (3,{"afterMask":1}),(5,{"beforeMask":3}),(9,{"action":1}),(9,{"eventMask":2}),
                       (9,{"afterMask":3}),(10,{"beforeMask":2}),(10,{"changedId":9}),
                       (2,{"coordinatesVerified":False}),(2,{"sourceVerified":False}),(6,{"streamTimeVerified":False}),
                       (2,{"coordinatePolicy":"cancel_nonpositional"}),(9,{"coordinatePolicy":"local_required"}),
                       (9,{"coordinatesVerified":None}),(9,{"coordinatesVerified":0}),
                       (9,{"coordinatesFinite":False}),(9,{"sourceVerified":False}),
                       (9,{"streamTimeVerified":False}),(9,{"indexOf3":0})]:
        changed=list(es);changed[idx]=dict(changed[idx],**change);cases.append(dict(good,events=changed))
    for idx,change in [(0,{"verified":False}),(2,{"matchPoints":35}),(5,{"priorMarkerPoints":1}),
                       (5,{"expectedMask":3}),(6,{"step":10}),(7,{"samples":0}),(7,{"verified":False})]:
        changed=list(ds);changed[idx]=dict(changed[idx],**change);cases.append(dict(good,displayObservations=changed))
    rejected=0
    for changed in cases:
        try:r,code=parse_result(output(changed))
        except w.Blocked:rejected+=1
        else:
            assert not full_pass(r,code);rejected+=1
    for malformed in (output(good,0),output(good)+output(good),
                      output(good).replace('"activeMask": 0','"activeMask": 0, "activeMask": 0')):
        try:parse_result(malformed)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=dict(good,boundary="display_checkpoint",outcome="display_unverified",injectionAttempts=10,
        injectionCallsReturned=10,acceptedEvents=10,events=es[:10],displayObservations=ds[:5]+[
            dict(ds[5],verified=False,matchPoints=18,priorMarkerPoints=18)])
    r,code=parse_result(output(partial,0))
    assert r["activeMask"]==0 and r["acceptedEvents"]==10 and not full_pass(r,code)
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "cancelWithoutFreshGestureNotPromoted":True,"inputWithoutDisplayNotPromoted":True,
        "cancelCoordinateMismatchReportedNotRequired":True,"positionalCoordinateMismatchRejected":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"TouchActivity.java",HERE/"TouchProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic Touch"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":2,"evidenceKind":"owned_single_x86_64_app_multitouch",
            "coordinatePolicy":"local_required_except_nonpositional_cancel","cancelLocalCoordinatesMatched":None,
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "normalMultiTouchVerified":False,"pointerIndexShiftVerified":False,"cancelClearedVerified":False,
            "freshGestureVerified":False,"displayCheckpointsVerified":0,"multiTouchDispatchVerified":False,
            "physicalTouchVerified":False,"gameInputInjected":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-touch-") as tmp:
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
            stage="synthetic_touch_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_touch",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_touch","-port",serial.split("-")[1],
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
                stage="install_synthetic_touch_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="multitouch_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=180,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                es=app["events"]
                report["normalMultiTouchVerified"]=len(es)>=6
                report["pointerIndexShiftVerified"]=len(es)>=5 and es[3]["indexOf9"]==1 and es[4]["indexOf9"]==0
                report["cancelClearedVerified"]=len(es)>=10 and es[9]["action"]==3 and es[9]["afterMask"]==0
                if len(es)>=10:
                    report["cancelLocalCoordinatesMatched"]=es[9]["coordinatesVerified"]
                report["freshGestureVerified"]=len(es)==12 and es[10]["beforeMask"]==0 and es[11]["afterMask"]==0
                report["displayCheckpointsVerified"]=sum(checkpoint_pass(d) for d in app["displayObservations"])
                need(full_pass(app,code),"multitouch_dispatch_oracle_failed")
                report["multiTouchDispatchVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="owned_app_multitouch_and_cancel_reset_display_verified"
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
        raise SystemExit("usage: touch_probe.py REPORT.json | --self-test")
