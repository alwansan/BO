#!/usr/bin/env python3
"""One owned Android hierarchy; parent interception generates child CANCEL."""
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
COMPONENT="org.blacklab.interceptprobe/.InterceptProbe"
FLAGS=("appUidVerified","processNameVerified","process64Bit","stableOwnedHierarchy")
NUM=("viewWidth","viewHeight","injectionAttempts","injectionCallsReturned","injectedCancelCount",
     "acceptedEvents","rejectedEvents","activeMask","childCancels","childUps","parentMoves","parentUps","intercepts")
FIELDS=set(FLAGS)|set(NUM)|{"boundary","outcome","primaryAbi","kernelArch","firstReject","events","displayObservations"}
EVENT_FIELDS={"step","injectedAction","id","ingressVerified","beforeMask","callbacks","handled","afterMask",
              "childCancels","childUps","parentMoves","parentUps","intercepts"}
CALL_FIELDS={"role","action","id","intercepted","sourceVerified","streamTimeVerified","coordinatesFinite","localCoordinatesMatched"}
DISPLAY_FIELDS={"step","mask","samples","matchPoints","priorMarkerPoints","verified"}
# (injected action,id,before,after,ordered actual callback tuples)
PLAN=[
    (0,3,0,1,[("inspect",0,False),("child",0,False)]),
    (2,3,1,1,[("inspect",2,False),("child",2,False)]),
    (2,3,1,2,[("inspect",2,True),("child",3,False)]),
    (2,3,2,2,[("parent",2,False)]),
    (1,3,2,0,[("parent",1,False)]),
    (0,9,0,1,[("inspect",0,False),("child",0,False)]),
    (1,9,1,0,[("inspect",1,False),("child",1,False)])]
CHECKPOINTS=[(0,0),(2,1),(3,2),(5,0),(6,1),(7,0)]
COUNTERS=("childCancels","childUps","parentMoves","parentUps","intercepts")
def counts(step):
    return [int(step>=3),int(step>=7),int(step>=4),int(step>=5),int(step>=3)]
def event_check(e,i):
    action,id_,before,after,calls=PLAN[i]
    need(type(e) is dict and set(e)==EVENT_FIELDS,"event_shape")
    need(all(type(e[k]) is int for k in ("step","injectedAction","id","beforeMask","afterMask",*COUNTERS)),"event_integer")
    need([e[k] for k in ("step","injectedAction","id","beforeMask","afterMask")]==[i+1,action,id_,before,after]
         and e["ingressVerified"] is True and e["handled"] is True,"ingress_or_transition")
    need([e[k] for k in COUNTERS]==counts(i+1),"event_counters")
    need(type(e["callbacks"]) is list and len(e["callbacks"])==len(calls),"callback_count")
    for q,(role,a,take) in zip(e["callbacks"],calls):
        need(type(q) is dict and set(q)==CALL_FIELDS and type(q["action"]) is int and type(q["id"]) is int
             and q["role"]==role and q["action"]==a and q["id"]==id_ and q["intercepted"] is take,"callback_order")
        need(all(q[k] is True for k in ("sourceVerified","streamTimeVerified","coordinatesFinite")),"callback_identity")
        need(type(q["localCoordinatesMatched"]) is bool and (a==3 or q["localCoordinatesMatched"]),"callback_coordinates")
def display_pass(d):
    return d["verified"] is True and 1<=d["samples"]<=12 and d["matchPoints"]==36 and d["priorMarkerPoints"]==0
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["boundary"] in ("identity","hierarchy","input_dispatch","display_checkpoint","complete")
         and r["outcome"] in ("identity_rejected","hierarchy_unverified","dispatch_unverified","display_unverified","runtime_error","pass")
         and r["primaryAbi"] in ("x86_64","other") and r["kernelArch"] in ("x86_64","other"),"app_categories")
    need(all(n.integer(r[k],0,4096) for k in NUM),"app_bounds")
    need(r["firstReject"] in ("none","arm","unexpected_callback","callback_order_or_identity","local_coordinates",
         "intercept_decision","record_error","unexpected_ingress","ingress","dispatch_result","parent_owner",
         "parent_action","child_owner","cancel_without_intercept","child_up_after_intercept","child_action"),"reject_category")
    need((r["rejectedEvents"]==0)==(r["firstReject"]=="none") and r["rejectedEvents"]<=32,"reject_count")
    need(not r["stableOwnedHierarchy"] or (all(r[k] for k in FLAGS[:3]) and r["primaryAbi"]==r["kernelArch"]=="x86_64"
         and min(r["viewWidth"],r["viewHeight"])>=96),"hierarchy_identity")
    need(0<=r["injectionCallsReturned"]<=r["injectionAttempts"]<=7 and r["injectedCancelCount"]==0,"injection_scope")
    es=r["events"];ds=r["displayObservations"]
    need(type(es) is list and len(es)==r["acceptedEvents"]<=r["injectionAttempts"] and len(es)<=7
         and type(ds) is list and len(ds)<=len(CHECKPOINTS),"event_inventory")
    need(not es or r["stableOwnedHierarchy"],"event_without_hierarchy")
    for i,e in enumerate(es):event_check(e,i)
    if r["rejectedEvents"]==0:
        need(r["activeMask"]==(PLAN[len(es)-1][3] if es else 0)
             and [r[k] for k in COUNTERS]==counts(len(es)),"summary_counters")
    else:
        need(r["activeMask"]<=3 and all(r[k]<=7 for k in COUNTERS),"partial_state")
    for i,d in enumerate(ds):
        need(type(d) is dict and set(d)==DISPLAY_FIELDS and type(d["verified"]) is bool
             and type(d["step"]) is int and type(d["mask"]) is int and (d["step"],d["mask"])==CHECKPOINTS[i]
             and d["step"]<=len(es) and n.integer(d["samples"],0,12) and n.integer(d["matchPoints"],0,36)
             and n.integer(d["priorMarkerPoints"],0,18),"display_observation")
        need(not d["verified"] or display_pass(d),"display_summary")
        if i:need(display_pass(ds[i-1]),"display_after_unverified")
    return r
def through(r,step):
    return (all(r[k] is True for k in FLAGS) and r["acceptedEvents"]>=step and r["injectionCallsReturned"]>=step
         and all(display_pass(r["displayObservations"][i]) for i,(s,_) in enumerate(CHECKPOINTS)
                 if s<=step and i<len(r["displayObservations"]))
         and len(r["displayObservations"])>=sum(s<=step for s,_ in CHECKPOINTS))
def full_pass(r,code):
    return (code==-1 and r["boundary"]=="complete" and r["outcome"]=="pass"
         and through(r,7) and r["injectionAttempts"]==r["injectionCallsReturned"]==r["acceptedEvents"]==7
         and r["rejectedEvents"]==0 and r["activeMask"]==0 and [r[k] for k in COUNTERS]==[1,1,1,1,1])
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=16000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def self_test():
    from copy import deepcopy
    rows=[]
    for i,(action,id_,before,after,calls) in enumerate(PLAN):
        rows.append({"step":i+1,"injectedAction":action,"id":id_,"ingressVerified":True,"handled":True,
            "beforeMask":before,"afterMask":after,**dict(zip(COUNTERS,counts(i+1))),
            "callbacks":[{"role":role,"action":a,"id":id_,"intercepted":take,"sourceVerified":True,
                          "streamTimeVerified":True,"coordinatesFinite":True,"localCoordinatesMatched":a!=3}
                         for role,a,take in calls]})
    good={**{k:True for k in FLAGS},**dict(zip(COUNTERS,counts(7))),"boundary":"complete","outcome":"pass",
          "primaryAbi":"x86_64","kernelArch":"x86_64","viewWidth":912,"viewHeight":1600,
          "injectionAttempts":7,"injectionCallsReturned":7,"injectedCancelCount":0,"acceptedEvents":7,
          "rejectedEvents":0,"firstReject":"none","activeMask":0,"events":rows,
          "displayObservations":[{"step":s,"mask":m,"samples":1,"matchPoints":36,"priorMarkerPoints":0,"verified":True}
                                 for s,m in CHECKPOINTS]}
    def output(r,code=-1):
        return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    r,code=parse_result(output(good));assert full_pass(r,code)
    both=deepcopy(good);both["events"][2]["callbacks"][1]["localCoordinatesMatched"]=True
    r,code=parse_result(output(both));assert full_pass(r,code)
    cases=[]
    for k,v in [("appUidVerified",False),("processNameVerified",False),("process64Bit",False),("stableOwnedHierarchy",False),
                ("injectedCancelCount",1),("injectionAttempts",6),("injectionCallsReturned",6),("acceptedEvents",6),
                ("childCancels",2),("childUps",2),("parentMoves",0),("parentUps",0),("intercepts",0),("activeMask",1),
                ("primaryAbi","other"),("rejectedEvents",1),("viewWidth",95),("boundary","input_dispatch")]:
        x=deepcopy(good);x[k]=v;cases.append(x)
    for i,k,v in [(2,"injectedAction",3),(2,"afterMask",3),(2,"beforeMask",0),(2,"childCancels",0),
                  (3,"parentMoves",0),(4,"parentUps",0),(5,"id",3),(6,"childUps",0),(0,"handled",False),(1,"ingressVerified",False)]:
        x=deepcopy(good);x["events"][i][k]=v;cases.append(x)
    for i,j,k,v in [(2,0,"intercepted",False),(2,1,"action",2),(2,1,"coordinatesFinite",False),
                    (2,1,"streamTimeVerified",False),(2,1,"sourceVerified",False),(2,1,"id",9),
                    (1,1,"localCoordinatesMatched",False),(3,0,"role","child"),(4,0,"action",3),(6,1,"id",3)]:
        x=deepcopy(good);x["events"][i]["callbacks"][j][k]=v;cases.append(x)
    x=deepcopy(good);x["events"][2]["callbacks"].append(x["events"][3]["callbacks"][0]);cases.append(x)
    x=deepcopy(good);x["events"][2]["callbacks"].reverse();cases.append(x)
    for i,k,v in [(2,"verified",False),(2,"matchPoints",35),(3,"priorMarkerPoints",1),(4,"mask",0),(5,"samples",0)]:
        x=deepcopy(good);x["displayObservations"][i][k]=v;cases.append(x)
    x=deepcopy(good);x["displayObservations"].pop();cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"activeMask": 0','"activeMask": 0, "activeMask": 0')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed result accepted")
    partial=deepcopy(good)
    partial.update(boundary="input_dispatch",outcome="dispatch_unverified",injectionAttempts=3,injectionCallsReturned=3,
                   acceptedEvents=3,activeMask=2,events=rows[:3],displayObservations=good["displayObservations"][:3],
                   **dict(zip(COUNTERS,counts(3))))
    r,code=parse_result(output(partial,0));assert through(r,3) and not full_pass(r,code)
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "injectedCancelRejected":True,"triggerMoveNotParentDelivery":True,"cancelCoordinateMismatchReportedNotRequired":True,
        "cancelWithoutParentCompletionOrFreshGestureNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"InterceptActivity.java",HERE/"InterceptProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic Interception"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_parent_intercept_cancel",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "childInitialDeliveryVerified":False,"frameworkChildCancelVerified":False,
            "parentStreamCompletionVerified":False,"freshChildGestureVerified":False,
            "parentInterceptLifecycleVerified":False,"displayCheckpointsVerified":0,
            "explicitCancelInjected":False,"windowManagerCancellationVerified":False,
            "physicalTouchVerified":False,"gameInputInjected":False,"inputLatencyMeasured":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-intercept-") as tmp:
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
            stage="synthetic_intercept_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_intercept",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_intercept","-port",serial.split("-")[1],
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
                stage="install_synthetic_intercept_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="parent_interception_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["displayCheckpointsVerified"]=sum(display_pass(d) for d in app["displayObservations"])
                report["childInitialDeliveryVerified"]=through(app,2)
                report["frameworkChildCancelVerified"]=through(app,3)
                report["parentStreamCompletionVerified"]=through(app,5)
                report["freshChildGestureVerified"]=through(app,7)
                need(full_pass(app,code),"parent_interception_oracle_failed")
                report["parentInterceptLifecycleVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="owned_framework_generated_child_cancel_parent_completion_fresh_child_verified"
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
        raise SystemExit("usage: intercept_probe.py REPORT.json | --self-test")
