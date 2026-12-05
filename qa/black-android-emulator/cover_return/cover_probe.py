#!/usr/bin/env python3
"""Same-instance cover/return, serialized callback accounting and composed color evidence."""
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
PACKAGE="org.blacklab.coverprobe"
COMPONENT=PACKAGE+"/.CoverProbe"
FLAGS=("appUidVerified","processNameVerified","process64Bit","coverLaunchRequested","coverFinishRequested","cleanupVerified")
FIELDS=set(FLAGS)|{"boundary","outcome","primaryAbi","kernelArch","initial","stopped","returned","cleanup","quiet","displays"}
BOOL=("sameOriginal","sameView","sameCover","sameTask","workReady","coverReady","workStarted","workResumed",
      "workDestroyed","coverDestroyed","armed","active","pending","queued","coverTraceOverflow")
NUM=("workCreations","coverCreations","token","ticks","posts","removed","activations","deactivations","violations")
STATE_FIELDS=set(BOOL)|set(NUM)|{"workTrace","coverTrace","activationBases"}
INITIAL=["create","start","resume"]
STOPPED=INITIAL+["pause","stop"]
RETURNED=STOPPED+["restart","start","resume"]
COVER_DONE=STOPPED+["destroy"]
EVENTS=set(RETURNED+COVER_DONE)
BOUNDARIES=set("identity initial initial_display cover cover_display quiet_window return return_display cleanup complete".split())
OUTCOMES=set("identity_rejected initial_unverified display_unverified cover_unverified suspension_unverified return_unverified runtime_error cleanup_unverified pass".split())
DISPLAY_FIELDS={"phase","samples","matchPoints","otherColorPoints","verified"}

def state_shape(s):
    need(type(s) is dict and set(s)==STATE_FIELDS and all(type(s[k]) is bool for k in BOOL),"state_shape")
    need(all(n.integer(s[k],0,1024) for k in NUM),"state_bounds")
    for k in ("workTrace","coverTrace"):
        need(type(s[k]) is list and len(s[k])<=24 and all(type(x) is str and x in EVENTS for x in s[k]),"lifecycle_trace")
    need(type(s["activationBases"]) is list and len(s["activationBases"])<=8
         and all(n.integer(x,0,512) for x in s["activationBases"]),"activation_bases")

def ledger(s):
    return (s["violations"]==0 and not s["coverTraceOverflow"] and s["ticks"]<=512
            and s["pending"]==s["queued"] and s["posts"]==s["ticks"]+s["removed"]+int(s["pending"])
            and s["activations"]==len(s["activationBases"]))

def identity(s):
    return s["sameOriginal"] and s["sameView"] and s["sameCover"] and s["workCreations"]==1 and not s["workDestroyed"] and s["token"]==731

def state_pass(s,phase,frozen=0):
    if s is None or not identity(s) or not ledger(s) or not s["armed"]:return False
    if phase==0:
        return (s["workReady"] and s["workStarted"] and s["workResumed"] and not s["coverReady"]
                and s["coverCreations"]==0 and not s["sameTask"] and not s["coverDestroyed"]
                and s["active"] and s["pending"] and s["activations"]==1 and s["deactivations"]==0 and s["removed"]==0
                and s["activationBases"]==[0] and s["ticks"]>=3 and s["workTrace"]==INITIAL and s["coverTrace"]==[])
    if phase==1:
        return (not s["workReady"] and not s["workStarted"] and not s["workResumed"] and s["coverReady"]
                and not s["coverDestroyed"] and s["coverCreations"]==1 and s["sameTask"]
                and not s["active"] and not s["pending"] and s["activations"]==s["deactivations"]==1 and s["removed"]==1
                and s["activationBases"]==[0] and s["ticks"]>=frozen and s["workTrace"]==STOPPED and s["coverTrace"]==INITIAL)
    return (s["workReady"] and s["workStarted"] and s["workResumed"] and not s["coverReady"]
            and s["coverDestroyed"] and s["coverCreations"]==1 and s["sameTask"]
            and s["active"] and s["pending"] and s["activations"]==2 and s["deactivations"]==1 and s["removed"]==1
            and s["activationBases"]==[0,frozen] and s["ticks"]>=frozen+3
            and s["workTrace"]==RETURNED and s["coverTrace"]==COVER_DONE)

def same_ledger(a,b):
    return all(a[k]==b[k] for k in ("ticks","posts","removed","activations","deactivations","activationBases"))

def display_pass(d):
    return d["verified"] is True and 1<=d["samples"]<=10 and d["matchPoints"]==9 and d["otherColorPoints"]==0

def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["boundary"] in BOUNDARIES and r["outcome"] in OUTCOMES and r["primaryAbi"] in ("x86_64","other")
         and r["kernelArch"] in ("x86_64","other"),"app_bounds")
    for k in ("initial","stopped","returned","cleanup"):
        if r[k] is not None:state_shape(r[k])
    need(not r["coverFinishRequested"] or r["coverLaunchRequested"],"cover_request_order")
    need(not r["cleanupVerified"] or (r["cleanup"] is not None and ledger(r["cleanup"])
        and not any(r["cleanup"][k] for k in ("armed","active","pending","queued"))),"cleanup_summary")
    q=r["quiet"];d=r["displays"]
    need(type(q) is list and len(q)<=3 and type(d) is list and len(d)<=3,"observation_count")
    previous=-1
    for x in q:
        need(type(x) is dict and set(x)=={"elapsedMs","state"} and n.integer(x["elapsedMs"],0,150000)
             and x["elapsedMs"]>=previous,"quiet_observation")
        previous=x["elapsedMs"];state_shape(x["state"])
    for i,x in enumerate(d):
        need(type(x) is dict and set(x)==DISPLAY_FIELDS and type(x["verified"]) is bool
             and type(x["phase"]) is int and x["phase"]==i
             and n.integer(x["samples"],0,10) and n.integer(x["matchPoints"],0,9)
             and n.integer(x["otherColorPoints"],0,9),"display_observation")
        need(not x["verified"] or display_pass(x),"display_summary")
        if i:need(display_pass(d[i-1]),"display_after_unverified")
    return r

def initial_pass(r):
    return (all(r[k] is True for k in FLAGS[:3]) and r["primaryAbi"]==r["kernelArch"]=="x86_64"
            and state_pass(r["initial"],0) and len(r["displays"])>=1 and display_pass(r["displays"][0]))

def cover_pass(r):
    return (initial_pass(r) and r["coverLaunchRequested"] and state_pass(r["stopped"],1,r["initial"]["ticks"])
            and len(r["displays"])>=2 and display_pass(r["displays"][1]))

def quiet_pass(r):
    if not cover_pass(r) or len(r["quiet"])!=3:return False
    q=r["quiet"];s=r["stopped"]
    return (all(q[i]["elapsedMs"]-q[i-1]["elapsedMs"]>=500 for i in (1,2))
            and all(state_pass(x["state"],1,s["ticks"]) and same_ledger(s,x["state"]) for x in q))

def return_pass(r):
    if not quiet_pass(r) or not r["coverFinishRequested"] or not state_pass(r["returned"],2,r["stopped"]["ticks"]):return False
    return len(r["displays"])==3 and display_pass(r["displays"][2])

def cleanup_pass(r):
    if not return_pass(r) or not r["cleanupVerified"]:return False
    s=r["cleanup"];v=r["returned"]
    return (s is not None and identity(s) and ledger(s) and s["workReady"] and s["workStarted"] and s["workResumed"]
            and s["sameTask"] and s["coverDestroyed"] and not s["coverReady"] and s["coverCreations"]==1
            and s["workTrace"]==RETURNED and s["coverTrace"]==COVER_DONE
            and not any(s[k] for k in ("armed","active","pending","queued"))
            and s["activations"]==s["deactivations"]==2 and s["activationBases"]==v["activationBases"]
            and s["ticks"]>=v["ticks"] and s["removed"]==v["removed"]+1)

def full_pass(r,code):
    return code==-1 and r["boundary"]=="complete" and r["outcome"]=="pass" and cleanup_pass(r)

def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=24000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code

def self_test():
    from copy import deepcopy
    initial={**{k:False for k in BOOL},**{k:0 for k in NUM},"workTrace":INITIAL,"coverTrace":[],"activationBases":[0]}
    initial.update(sameOriginal=True,sameView=True,sameCover=True,workReady=True,workStarted=True,workResumed=True,
                   armed=True,active=True,pending=True,queued=True,workCreations=1,token=731,ticks=3,posts=4,activations=1)
    stopped=dict(initial,sameTask=True,workReady=False,workStarted=False,workResumed=False,coverReady=True,
                 active=False,pending=False,queued=False,coverCreations=1,ticks=5,posts=6,removed=1,
                 deactivations=1,workTrace=STOPPED,coverTrace=INITIAL)
    returned=dict(stopped,workReady=True,workStarted=True,workResumed=True,coverReady=False,coverDestroyed=True,
                  active=True,pending=True,queued=True,ticks=9,posts=11,activations=2,activationBases=[0,5],
                  workTrace=RETURNED,coverTrace=COVER_DONE)
    cleanup=dict(returned,armed=False,active=False,pending=False,queued=False,removed=2,deactivations=2)
    good={**{k:True for k in FLAGS},"boundary":"complete","outcome":"pass","primaryAbi":"x86_64","kernelArch":"x86_64",
          "initial":initial,"stopped":stopped,"returned":returned,"cleanup":cleanup,
          "quiet":[{"elapsedMs":i*550,"state":deepcopy(stopped)} for i in range(3)],
          "displays":[{"phase":i,"samples":1,"matchPoints":9,"otherColorPoints":0,"verified":True} for i in range(3)]}
    def output(r,code=-1):
        return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    r,code=parse_result(output(good));assert full_pass(r,code)
    changes=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;changes.append(x)
    for stage,k,value in [
        ("initial","workReady",False),("initial","ticks",2),("initial","posts",5),("initial","queued",False),
        ("initial","activationBases",[1]),("stopped","workStarted",True),("stopped","workResumed",True),
        ("stopped","coverReady",False),("stopped","sameTask",False),("stopped","active",True),
        ("stopped","pending",True),("stopped","workTrace",INITIAL+["pause"]),
        ("stopped","deactivations",0),("returned","sameOriginal",False),("returned","sameView",False),
        ("returned","sameCover",False),("returned","workCreations",2),("returned","token",730),
        ("returned","coverDestroyed",False),("returned","workTrace",INITIAL),("returned","activations",3),
        ("returned","activationBases",[0,4]),("returned","ticks",7),("returned","violations",1),
        ("cleanup","queued",True),("cleanup","removed",1),("cleanup","deactivations",1),
        ("cleanup","armed",True),("cleanup","workTrace",STOPPED)]:
        x=deepcopy(good);x[stage][k]=value;changes.append(x)
    for i,k,value in [(0,"coverReady",False),(1,"posts",7),(2,"ticks",6),(2,"removed",2),
                      (2,"violations",1),(2,"queued",True)]:
        x=deepcopy(good);x["quiet"][i]["state"][k]=value;changes.append(x)
    # Balanced ledgers can still conceal additional removals; reject them.
    for stage in ("initial","stopped","returned"):
        x=deepcopy(good);x[stage]["removed"]+=1;x[stage]["posts"]+=1;changes.append(x)
    x=deepcopy(good);x["quiet"][2]["elapsedMs"]=900;changes.append(x)
    x=deepcopy(good);x["quiet"][1]["elapsedMs"]=100;changes.append(x)
    x=deepcopy(good);x["quiet"].pop();changes.append(x)
    for i,k,value in [(0,"matchPoints",8),(1,"otherColorPoints",1),(2,"verified",False),(2,"samples",0),(2,"phase",1)]:
        x=deepcopy(good);x["displays"][i][k]=value;changes.append(x)
    x=deepcopy(good);x["displays"].pop();changes.append(x)
    rejected=0
    for x in changes:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:
            assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)+output(good),
                output(good).replace('"cleanupVerified": true','"cleanupVerified": true, "cleanupVerified": true')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(boundary="return",outcome="return_unverified",
        returned=None,cleanup=None,cleanupVerified=False,displays=good["displays"][:2])
    r,code=parse_result(output(partial,0));assert quiet_pass(r) and not full_pass(r,code)
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "pauseWithoutStopNotPromoted":True,"quietWithoutReturnNotPromoted":True,
        "duplicateCallbackLedgerRejected":True,"returnWithoutDisplayNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"WorkActivity.java",HERE/"CoverActivity.java",HERE/"CoverProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic Cover"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_cover_return_work",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "initialPeriodicWorkVerified":False,"opaqueOwnedCoverVerified":False,"stoppedWorkSuspensionVerified":False,
            "sameInstanceReturnVerified":False,"callbackRetirementVerified":False,"coverReturnLifecycleVerified":False,
            "appWideBackgroundRestrictionVerified":False,"externalHomeNavigationAttempted":False,
            "gameWorkSuspended":False,"activityRecreationAttempted":False,"performanceMeasured":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-cover-") as tmp:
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
            stage="synthetic_cover_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_cover",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_cover","-port",serial.split("-")[1],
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
                stage="install_synthetic_cover_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="cover_return_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=180,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["initialPeriodicWorkVerified"]=initial_pass(app)
                report["opaqueOwnedCoverVerified"]=cover_pass(app)
                report["stoppedWorkSuspensionVerified"]=quiet_pass(app)
                report["sameInstanceReturnVerified"]=return_pass(app)
                report["callbackRetirementVerified"]=cleanup_pass(app)
                need(full_pass(app,code),"cover_return_oracle_failed")
                report["coverReturnLifecycleVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="owned_activity_cover_suspend_same_instance_return_and_callback_retirement_verified"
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
        raise SystemExit("usage: cover_probe.py REPORT.json | --self-test")
