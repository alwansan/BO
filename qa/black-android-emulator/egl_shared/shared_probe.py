#!/usr/bin/env python3
"""Owned shared EGL contexts, texture update and surviving context."""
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
COMPONENT="org.blacklab.eglshared/.SharedProbe"
PALETTES=[[(255,0,0,255),(0,255,0,255),(0,0,255,255),(255,255,0,255)],
          [(0,255,255,255),(255,0,255,255),(255,255,255,255),(0,0,0,255)]]
def expected_digest(gen):
    # Independent host pixel construction, not a hash copied from guest.
    return hashlib.sha256(bytes(v for y in range(32) for x in range(32)
        for v in PALETTES[gen-1][(2 if y>=16 else 0)+(1 if x>=16 else 0)])).hexdigest()
COUNTS={"allocations":1,"initialUploads":1,"updates":1,"binds":4,"unbinds":4,"contextDestroys":2,"surfaceDestroys":2}
FIELDS=set(COUNTS)|{"outcome","trace","draws","eglError","glError","eglMajor","eglMinor","clientA","clientB"}
DRAW_FIELDS={"label","palette","quadrantMatches","otherPixels","oppositePixels","sha256"}
DRAWS=[("a1",1),("b1",1),("b2",2),("a2",2),("b3",2)]
TRACE=["identity","config_verified","created_a","bind_a1","objects_created","draw_a1","unbind_a1","created_shared_b","bind_b1","b_initial_program_zero","b_shared_objects_live","draw_b1","texture_updated_b","draw_b2","unbind_b1","bind_a2","draw_a2","unbind_a2","surface_a_destroyed","context_a_destroyed","bind_b3","b_surviving_objects_live","draw_b3","unbind_b3","surface_b_destroyed","context_b_destroyed","display_terminated","thread_released","no_current"]
def validate(r):
    need(type(r) is dict and set(r)<=FIELDS and {"outcome","trace","draws"}<=set(r),"app_shape")
    need(r["outcome"] in ("pass","incomplete"),"app_category")
    need(all(n.integer(r[k],0,65535) for k in set(r)-{"outcome","trace","draws"}),"app_numbers")
    tr=r["trace"];need(type(tr) is list and len(tr)<=len(TRACE) and all(type(v) is str and v in TRACE for v in tr),"trace_shape")
    ds=r["draws"];need(type(ds) is list and len(ds)<=5,"draw_inventory")
    for d in ds:
        need(type(d) is dict and set(d)==DRAW_FIELDS and type(d["label"]) is str
             and all(n.integer(d[k],0,1024) for k in ("palette","otherPixels","oppositePixels"))
             and type(d["quadrantMatches"]) is list and len(d["quadrantMatches"])==4
             and all(n.integer(v,0,1024) for v in d["quadrantMatches"])
             and type(d["sha256"]) is str and re.fullmatch(r"[0-9a-f]{64}",d["sha256"]),"draw_shape")
    return r
def full_pass(r,code):
    if not (code==-1 and r["outcome"]=="pass" and set(r)==FIELDS
        and r["trace"]==TRACE and r["eglMajor"]==1 and r["eglMinor"] in (4,5)
        and r["clientA"] in (2,3) and r["clientB"]==r["clientA"]
        and r["eglError"]==12288 and r["glError"]==0 and all(r[k]==v for k,v in COUNTS.items())
        and len(r["draws"])==5):return False
    return all(d["label"]==label and d["palette"]==p and d["quadrantMatches"]==[256]*4
               and d["otherPixels"]==d["oppositePixels"]==0 and d["sha256"]==expected_digest(p)
               for d,(label,p) in zip(r["draws"],DRAWS))
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=12000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def self_test():
    from copy import deepcopy
    good={**COUNTS,"outcome":"pass","eglMajor":1,"eglMinor":4,"clientA":3,"clientB":3,
          "eglError":12288,"glError":0,"trace":TRACE.copy(),"draws":[dict(label=l,palette=p,quadrantMatches=[256]*4,
             otherPixels=0,oppositePixels=0,sha256=expected_digest(p)) for l,p in DRAWS]}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    assert full_pass(*parse_result(output(good)))
    alt=deepcopy(good);alt.update(clientA=2,clientB=2);assert full_pass(*parse_result(output(alt)))
    cases=[]
    for k in FIELDS-{"trace","draws"}:
        x=deepcopy(good);x.pop(k);cases.append(x)
    for k in COUNTS:
        x=deepcopy(good);x[k]+=1;cases.append(x)
    for k,v in [("clientA",2),("clientB",2),("eglError",12289),("glError",1),("outcome","incomplete")]:
        x=deepcopy(good);x[k]=v;cases.append(x)
    for i in range(len(TRACE)):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(len(TRACE)-1):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2]);cases.append(x)
    for i in range(5):
        for k,v in [("label","wrong"),("palette",0),("quadrantMatches",[255,256,256,256]),
                    ("otherPixels",1),("oppositePixels",1),("sha256","0"*64)]:
            x=deepcopy(good);x["draws"][i][k]=v;cases.append(x)
    x=deepcopy(good);x["draws"].pop();cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"allocations": 1','"allocations": 1, "allocations": 1')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",trace=TRACE[:7],draws=good["draws"][:1])
    assert not full_pass(*parse_result(output(partial,0)))
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "sharedObjectHandoffRequired":True,"singleAllocationAndUpdateRequired":True,"survivingContextReadbackRequired":True,
        "exactPixelDigestsRequired":True,"partialNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"SharedProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic Shared EGL"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_egl_shared_context",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "eglSharedObjectVisibilityVerified":False,"eglSharedTextureUpdateVerified":False,"eglSurvivingContextVerified":False,
            "concurrentContextExecutionVerified":False,"physicalGpuVerified":False,"gameRendererTested":False,"rawPixelsRetained":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-egl-shared-") as tmp:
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
            stage="synthetic_egl_shared_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_egl_shared",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_egl_shared","-port",serial.split("-")[1],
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
                stage="install_synthetic_egl_shared_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="egl_shared_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                need(full_pass(app,code),"egl_shared_oracle_failed")
                report["eglSharedObjectVisibilityVerified"]=True
                report["eglSharedTextureUpdateVerified"]=True
                report["eglSurvivingContextVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="egl_shared_texture_update_surviving_context_readback_verified"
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
        raise SystemExit("usage: shared_probe.py REPORT.json | --self-test")
