#!/usr/bin/env python3
"""Owned ES3 uniform buffer ranges, reflected std140 layout and partial update."""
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
COMPONENT="org.blacklab.uniformrange/.UniformRangeProbe"
FIELDS=["eglError","glError","eglMajor","eglMinor","clientVersion","identityVerified","configVerified","currentVerified","width","height","programLinked","uniformBlockBytes","uniformMembers","leftOffset","rightOffset","memberLayoutVerified","fragmentBlockVerified","offsetAlignment","rangeAOffset","rangeBOffset","bufferBytes","initialUploadBytes","buffersAllocated","vaosCreated","rangeBindings","blockRemaps","blockBindingChecks","indexedRangeChecks","genericUnboundChecks","subDataUpdates","subDataBytes","completeGuards","clears","draws","readCommands","firstPixelsMatched","firstHash","secondPixelsMatched","secondHash","updatedPixelsMatched","updatedHash","returnPixelsMatched","returnHash","rangeBindingsCleared","bufferDeleted","vaoDeleted","programDeleted","unbound","surfaceDestroyed","contextDestroyed","displayTerminated","threadReleased","noCurrent","eventCount"]
def checksum(g):
    h=2166136261
    for y in range(8):
        for x in range(8):
            color=((255,0,0,255) if g==1 else (0,0,255,255) if g==2 else (255,255,0,255)) if x<4 else ((0,255,0,255) if g==1 else (255,255,255,255))
            for b in color:h=((h^b)*16777619)&0xffffffff
    return h
EXPECTED=[12288,0,1,4,3,1,1,1,8,8,1,32,2,0,16,1,1,16,4096,8192,8224,8224,1,1,2,3,4,8,4,1,16,12,4,4,4,64,checksum(1),64,checksum(2),64,checksum(3),64,checksum(1),2,1,1,1,1,1,1,1,1,1,19]
TRACE=list(range(1,20))
def validate(r):
    need(type(r) is dict and set(r)=={"outcome","observed","trace"} and r["outcome"] in ("pass","incomplete"),"app_shape")
    v=r["observed"];need(type(v) is dict and set(v)<=set(FIELDS) and all(n.integer(x,0,0xffffffff) for x in v.values()),"observation_shape")
    t=r["trace"];need(type(t) is list and len(t)<=19 and all(n.integer(x,1,19) for x in t),"trace_shape")
    return r
def full_pass(r,code):
    v=r["observed"]
    return (code==-1 and r["outcome"]=="pass" and r["trace"]==TRACE and set(v)==set(FIELDS)
        and all(v[k] in (4,5) if k=="eglMinor" else (0<v[k]<=4096 and 4096%v[k]==0 and 8192%v[k]==0) if k=="offsetAlignment" else v[k]==want for k,want in zip(FIELDS,EXPECTED)))
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=12000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def self_test():
    from copy import deepcopy
    good={"outcome":"pass","observed":dict(zip(FIELDS,EXPECTED)),"trace":TRACE.copy()}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    assert full_pass(*parse_result(output(good)))
    alt=deepcopy(good);alt["observed"].update(eglMinor=5,offsetAlignment=256);assert full_pass(*parse_result(output(alt)))
    cases=[]
    for k in FIELDS:
        x=deepcopy(good);x["observed"].pop(k);cases.append(x)
        x=deepcopy(good);x["observed"][k]=6 if k in ("eglMinor","offsetAlignment") else x["observed"][k]+1;cases.append(x)
    for i in range(19):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(18):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2]);cases.append(x)
    x=deepcopy(good);x["observed"]["rawBufferId"]=1;cases.append(x)
    x=deepcopy(good);x["observed"]["draws"]=True;cases.append(x)
    x=deepcopy(good);x["outcome"]="incomplete";cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"glError": 0','"glError": 0, "glError": 0')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial={"outcome":"incomplete","observed":{},"trace":[]}
    assert not full_pass(*parse_result(output(partial,0)))
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "completeTargetsRequired":True,"std140ReflectionRequired":True,"alignedIndexedRangesRequired":True,
        "partialUpdateAndOriginalRangeRequired":True,"exactPixelDigestsRequired":True,"cleanupRequired":True,"partialNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"UniformRangeProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic EGL Uniform Range"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_egl_uniform_range",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "incompleteFramebufferRejected":False,"incompleteClearErrorTested":False,"completeTargetGuardsVerified":False,"uniformBlockLayoutVerified":False,"uniformRangeBindingVerified":False,
            "uniformRangePartialUpdateVerified":False,"physicalGpuVerified":False,"gameRendererTested":False,"rawPixelsRetained":False,"rawGlHandlesRetained":False,"physicalGpuPerformanceVerified":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-egl-uniform-range-") as tmp:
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
            stage="synthetic_egl_uniform_range_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_egl_uniform_range",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_egl_uniform_range","-port",serial.split("-")[1],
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
                stage="install_synthetic_egl_uniform_range_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="egl_uniform_range_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                need(full_pass(app,code),"egl_uniform_range_oracle_failed")
                report["completeTargetGuardsVerified"]=True
                report["uniformBlockLayoutVerified"]=True
                report["uniformRangeBindingVerified"]=True
                report["uniformRangePartialUpdateVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="egl_uniform_range_reflection_indexed_binding_and_update_verified"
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
        raise SystemExit("usage: uniform_range_probe.py REPORT.json | --self-test")
