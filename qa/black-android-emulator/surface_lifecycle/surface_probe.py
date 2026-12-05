#!/usr/bin/env python3
"""One owned stock x86_64 Activity/SurfaceView lifecycle probe; aggregates only."""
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
sys.path.insert(0,str(HERE.parent/"app_native"))
import native_probe as n
w=n.w

PACKAGE="org.blacklab.surfaceprobe"
COMPONENT=PACKAGE+"/.SurfaceProbe"
LIFECYCLE=("recreateRequested","oldActivityPaused","oldActivityDestroyed","oldSurfaceDestroyed",
           "oldStateSaved","newActivityDistinct","newSurfaceViewDistinct","restoredTokenVerified")
FLAGS=("appUidVerified","process64Bit",*LIFECYCLE)
FIELDS=set(FLAGS)|{"boundary","outcome","primaryAbi","kernelArch","activityCreations","phases"}
PHASE_FLAGS=("stateRestored","drawError","resumedFocused","surfaceVerified","displayVerified","geometryStable")
BOUNDS={"generation":(1,2),"surfaceCreatedCount":(0,32),"surfaceDestroyedCount":(0,32),
        "postedFrames":(0,1),"viewWidth":(0,8192),"viewHeight":(0,8192),
        "copyAttempts":(0,4),"copyResult":(-3,5),"surfaceMatchPoints":(0,36),
        "surfaceOtherPalettePoints":(0,36),"displaySamples":(0,12),"displayMatchPoints":(0,36),
        "displayOtherPalettePoints":(0,36),"postToSurfaceObservedMs":(-1,60000),
        "postToDisplayObservedMs":(-1,90000)}
BOUNDARIES={"identity","initial_launch","first_surface","first_display","recreate",
            "second_surface","second_display","complete"}
OUTCOMES={"identity_rejected","launch_or_surface_unverified","display_unverified","lifecycle_unverified",
          "runtime_error","pass"}

def need(ok,reason):
    if not ok:
        raise w.Blocked(reason)

def surface_pass(p):
    return (p["surfaceCreatedCount"]==1 and p["surfaceDestroyedCount"]==0
            and p["postedFrames"]==1 and p["drawError"] is False and p["resumedFocused"] is True
            and p["viewWidth"]>=96 and p["viewHeight"]>=96 and 1<=p["copyAttempts"]<=4
            and p["copyResult"]==0 and p["surfaceMatchPoints"]==36
            and p["surfaceOtherPalettePoints"]==0 and p["postToSurfaceObservedMs"]>=0)

def phase_pass(p,generation):
    return (p["generation"]==generation and p["stateRestored"] is (generation==2)
            and p["surfaceVerified"] is True and surface_pass(p)
            and p["displayVerified"] is True and p["geometryStable"] is True
            and 1<=p["displaySamples"]<=12 and p["displayMatchPoints"]==36
            and p["displayOtherPalettePoints"]==0
            and p["postToDisplayObservedMs"]>=p["postToSurfaceObservedMs"]>=0)

def validate(r):
    need(type(r) is dict and set(r)==FIELDS,"app_report_shape")
    need(all(type(r[k]) is bool for k in FLAGS),"app_flag_type")
    need(r["boundary"] in BOUNDARIES and r["outcome"] in OUTCOMES
         and r["primaryAbi"] in ("x86_64","other") and r["kernelArch"] in ("x86_64","other")
         and n.integer(r["activityCreations"],0,32),"app_report_category")
    phases=r["phases"]
    need(type(phases) is list and len(phases)<=2,"phase_count")
    for i,p in enumerate(phases):
        need(type(p) is dict and set(p)==set(BOUNDS)|set(PHASE_FLAGS),"phase_shape")
        need(all(type(p[k]) is bool for k in PHASE_FLAGS)
             and all(n.integer(p[k],lo,hi) for k,(lo,hi) in BOUNDS.items())
             and p["generation"]==i+1,"phase_bounds")
        need(not p["surfaceVerified"] or surface_pass(p),"surface_summary_mismatch")
        need(not p["displayVerified"] or phase_pass(p,i+1),"display_summary_mismatch")
        if i:
            need(phase_pass(phases[0],1) and r["recreateRequested"],"second_generation_without_first")
    return r

def full_pass(r,code):
    return (code==-1 and r["outcome"]=="pass" and r["boundary"]=="complete"
            and all(r[k] is True for k in FLAGS) and r["primaryAbi"]==r["kernelArch"]=="x86_64"
            and r["activityCreations"]==2 and len(r["phases"])==2
            and all(phase_pass(p,i+1) for i,p in enumerate(r["phases"])))

def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=8192 and len(codes)==1 and codes[0] in ("-1","0"),
         "instrumentation_report_missing_or_ambiguous")
    report=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs))
    code=int(codes[0])
    need((code==-1)==(report["outcome"]=="pass"),"instrumentation_result_code_mismatch")
    return report,code

def self_test():
    p={"generation":1,"stateRestored":False,"surfaceCreatedCount":1,"surfaceDestroyedCount":0,
       "postedFrames":1,"drawError":False,"resumedFocused":True,"viewWidth":640,"viewHeight":900,
       "copyAttempts":1,"copyResult":0,"surfaceMatchPoints":36,"surfaceOtherPalettePoints":0,
       "displaySamples":1,"displayMatchPoints":36,"displayOtherPalettePoints":0,
       "postToSurfaceObservedMs":120,"postToDisplayObservedMs":250,"surfaceVerified":True,
       "displayVerified":True,"geometryStable":True}
    second=dict(p,generation=2,stateRestored=True)
    good={**{k:True for k in FLAGS},"boundary":"complete","outcome":"pass","primaryAbi":"x86_64",
          "kernelArch":"x86_64","activityCreations":2,"phases":[p,second]}
    def output(r,code=-1):
        return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    report,code=parse_result(output(good))
    assert full_pass(report,code)
    rejected=0
    cases=[dict(good,**{k:False}) for k in FLAGS]
    cases.extend([dict(good,activityCreations=3),dict(good,primaryAbi="other"),
                  dict(good,phases=[p]),dict(good,phases=[second,p])])
    cases.extend(dict(good,phases=[p,dict(second,**change)]) for change in (
        {"stateRestored":False},{"surfaceCreatedCount":2},{"surfaceDestroyedCount":1},
        {"postedFrames":0},{"drawError":True},{"resumedFocused":False},
        {"copyResult":3},{"copyAttempts":5},{"surfaceMatchPoints":35},{"surfaceOtherPalettePoints":1},
        {"displaySamples":13},{"displayMatchPoints":35},{"displayOtherPalettePoints":36},
        {"geometryStable":False},{"postToDisplayObservedMs":119},{"displayVerified":1}))
    for change in cases:
        try:
            value,code=parse_result(output(change))
        except w.Blocked:
            rejected+=1
        else:
            assert not full_pass(value,code)
            rejected+=1
    for malformed in (output(good,0),output(good)+output(good),
                      output(good).replace('"activityCreations": 2','"activityCreations": 2, "activityCreations": 2')):
        try:
            parse_result(malformed)
        except w.Blocked:
            rejected+=1
        else:
            raise AssertionError("malformed result accepted")
    partial=dict(good,boundary="second_display",outcome="display_unverified",
                 phases=[p,dict(second,displayVerified=False,geometryStable=False,
                                displayMatchPoints=0,displayOtherPalettePoints=36,
                                postToDisplayObservedMs=-1)])
    value,code=parse_result(output(partial,0))
    assert phase_pass(value["phases"][0],1) and surface_pass(value["phases"][1]) and not full_pass(value,code)
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
                      "partialResultNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"ProbeActivity.java",HERE/"SurfaceProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic Surface"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_surface_recreate",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "firstSurfaceVerified":False,"firstComposedDisplayVerified":False,"recreatedSurfaceVerified":False,
            "recreatedComposedDisplayVerified":False,"activityRecreationVerified":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-surface-") as tmp:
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
            stage="public_sdk"
            report["publicSdkInstallExitCode"]=w.stable_sdk_install(
                sdk,[w.IMAGE,"platforms;android-35","build-tools;"+n.BUILD_TOOLS],420).returncode
            need(report["publicSdkInstallExitCode"]==0,"sdk_provision_failed")
            stage="synthetic_surface_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_surface",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_surface","-port",serial.split("-")[1],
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
                stage="install_synthetic_surface_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="surface_lifecycle_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                phases=app["phases"]
                if phases:
                    report["firstSurfaceVerified"]=phases[0]["surfaceVerified"] and surface_pass(phases[0])
                    report["firstComposedDisplayVerified"]=phase_pass(phases[0],1)
                if len(phases)==2:
                    report["recreatedSurfaceVerified"]=phases[1]["surfaceVerified"] and surface_pass(phases[1])
                    report["recreatedComposedDisplayVerified"]=phase_pass(phases[1],2)
                report["activityRecreationVerified"]=(app["activityCreations"]==2
                    and all(app[k] is True for k in LIFECYCLE) and len(phases)==2 and phases[1]["stateRestored"])
                need(full_pass(app,code),"surface_lifecycle_oracle_failed")
                report["probeCompleted"]=True
                report["outcome"]="surface_and_composed_display_recreation_verified"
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
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(probe(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: surface_probe.py REPORT.json | --self-test")
