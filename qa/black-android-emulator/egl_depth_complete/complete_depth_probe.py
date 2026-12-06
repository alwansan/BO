#!/usr/bin/env python3
"""Complete-target-only depth and texture rendering; Batch 34 remains failed."""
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
COMPONENT="org.blacklab.depthcomplete/.CompleteDepthProbe"
COUNTS={"solidDraws":5,"sampleDraws":2,"depthClears":3}
FIXED={"eglError":12288,"glError":0,"eglMajor":1,"emptyStatus":36055,"completeStatus":36053,
       "detachedStatus":36055}
FIELDS=set(COUNTS)|set(FIXED)|{"outcome","trace","draws","guards","eglMinor","clientVersion","depthBits","framebufferDepthBits"}
DRAW_FIELDS={"label","pattern","red","green","blue","other","spatialMatches","sha256"}
DRAWS=[["control",1],["depth",2],["sample",2],["preserved",2],["blue",3],["sample_blue",3]]
TRACE=["identity","config_verified","current_verified","empty_fbo_incomplete","empty_target_not_rendered","attachments_verified","programs_ready","depth_disabled_control","draw_control","depth_enabled","draw_depth","sample_default","draw_sample","depth_clear_only","draw_preserved","draw_far_after_clear","draw_blue","sample_default_again","draw_sample_blue","attachments_detached","empty_fbo_again","objects_deleted","unbound","surface_destroyed","context_destroyed","display_terminated","thread_released","no_current"]
GUARDS=[dict(operation=op,target=target,complete=True) for op,target in [["clear_control","offscreen"],["control_near","offscreen"],["control_far","offscreen"],["read_control","offscreen"],["clear_depth","offscreen"],["depth_near","offscreen"],["depth_far","offscreen"],["read_depth","offscreen"],["clear_sample","default"],["sample_sample","default"],["read_sample","default"],["clear_depth_only","offscreen"],["read_preserved","offscreen"],["blue_far","offscreen"],["read_blue","offscreen"],["clear_sample_blue","default"],["sample_sample_blue","default"],["read_sample_blue","default"]]]
COLORS=[(255,0,0,255),(0,255,0,255),(0,0,255,255)]
def expected_digest(p):
    return hashlib.sha256(bytes(v for y in range(32) for x in range(32)
        for v in COLORS[1 if p==1 else (0 if x<16 else 1) if p==2 else 2])).hexdigest()
def counts(p):
    return [512 if p==2 else 0,1024 if p==1 else 512 if p==2 else 0,1024 if p==3 else 0]
def validate(r):
    need(type(r) is dict and set(r)<=FIELDS and {"outcome","trace","draws","guards"}<=set(r),"app_shape")
    need(r["outcome"] in ("pass","incomplete"),"app_category")
    need(all(n.integer(r[k],0,65535) for k in set(r)-{"outcome","trace","draws","guards"}),"app_numbers")
    tr=r["trace"];need(type(tr) is list and len(tr)<=len(TRACE) and all(type(v) is str and v in TRACE for v in tr),"trace_shape")
    gs=r["guards"];need(type(gs) is list and len(gs)<=18,"guard_inventory")
    for g in gs:
        need(type(g) is dict and set(g)=={"operation","target","complete"} and type(g["operation"]) is str
             and g["target"] in ("offscreen","default") and type(g["complete"]) is bool,"guard_shape")
    ds=r["draws"];need(type(ds) is list and len(ds)<=6,"draw_inventory")
    for d in ds:
        need(type(d) is dict and set(d)==DRAW_FIELDS and type(d["label"]) is str
             and all(n.integer(d[k],0,1024) for k in ("pattern","red","green","blue","other","spatialMatches"))
             and type(d["sha256"]) is str and re.fullmatch(r"[0-9a-f]{64}",d["sha256"]),"draw_shape")
    return r
def full_pass(r,code):
    if not (code==-1 and r["outcome"]=="pass" and set(r)==FIELDS
        and r["trace"]==TRACE and r["guards"]==GUARDS and r["eglMinor"] in (4,5) and r["clientVersion"] in (2,3)
        and 16<=r["depthBits"]<=32 and 16<=r["framebufferDepthBits"]<=32
        and all(r[k]==v for k,v in {**FIXED,**COUNTS}.items()) and len(r["draws"])==6):return False
    return all(d["label"]==label and d["pattern"]==p and [d["red"],d["green"],d["blue"]]==counts(p)
        and d["other"]==0 and d["spatialMatches"]==1024 and d["sha256"]==expected_digest(p)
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
    good={**COUNTS,**FIXED,"outcome":"pass","eglMinor":4,"clientVersion":3,"depthBits":16,"framebufferDepthBits":16,
        "trace":TRACE.copy(),"guards":deepcopy(GUARDS),"draws":[dict(label=l,pattern=p,red=counts(p)[0],green=counts(p)[1],blue=counts(p)[2],
          other=0,spatialMatches=1024,sha256=expected_digest(p)) for l,p in DRAWS]}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    assert full_pass(*parse_result(output(good)))
    alt=deepcopy(good);alt.update(clientVersion=2,depthBits=24,framebufferDepthBits=24);assert full_pass(*parse_result(output(alt)))
    cases=[]
    for k in FIELDS-{"trace","draws","guards"}:
        x=deepcopy(good);x.pop(k);cases.append(x)
    for k in {**FIXED,**COUNTS}:
        x=deepcopy(good);x[k]+=1;cases.append(x)
    for k,v in [("clientVersion",1),("eglMinor",3),("depthBits",0),("framebufferDepthBits",15),("outcome","incomplete")]:
        x=deepcopy(good);x[k]=v;cases.append(x)
    for i in range(len(TRACE)):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(len(TRACE)-1):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2]);cases.append(x)
    for i in range(6):
        for k in ("red","green","blue","other","spatialMatches"):
            x=deepcopy(good);x["draws"][i][k]+=1;cases.append(x)
        for k,v in [("label","wrong"),("pattern",0),("sha256","0"*64)]:
            x=deepcopy(good);x["draws"][i][k]=v;cases.append(x)
    x=deepcopy(good);x["draws"].pop();cases.append(x)
    for i in range(18):
        x=deepcopy(good);x["guards"].pop(i);cases.append(x)
        for k,value in (("operation","wrong"),("target","default" if GUARDS[i]["target"]=="offscreen" else "offscreen"),("complete",False)):
            x=deepcopy(good);x["guards"][i][k]=value;cases.append(x)
    for i in range(17):
        x=deepcopy(good);x["guards"][i:i+2]=reversed(x["guards"][i:i+2]);cases.append(x)
    x=deepcopy(good);x["guards"].append(x["guards"][0]);cases.append(x)
    x=deepcopy(good);x["incompleteClearError"]=1286;cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"solidDraws": 5','"solidDraws": 5, "solidDraws": 5')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",trace=TRACE[:9],draws=good["draws"][:1],guards=good["guards"][:4])
    assert not full_pass(*parse_result(output(partial,0)))
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "allRenderOperationsGuarded":True,"incompleteClearErrorNotTested":True,"depthDisabledControlRequired":True,"depthOcclusionRequired":True,
        "depthOnlyClearPreservationRequired":True,"separateTargetSamplingRequired":True,
        "exactSpatialDigestsRequired":True,"partialNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"CompleteDepthProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic Complete EGL Depth"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_egl_complete_depth_texture",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "incompleteFramebufferRejected":False,"incompleteClearErrorTested":False,"completeTargetGuardsVerified":False,"depthOcclusionVerified":False,"depthOnlyClearVerified":False,
            "renderToTextureVerified":False,"physicalGpuVerified":False,"gameRendererTested":False,"rawPixelsRetained":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-egl-depth-complete-") as tmp:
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
            stage="synthetic_egl_depth_complete_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_egl_depth_complete",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_egl_depth_complete","-port",serial.split("-")[1],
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
                stage="install_synthetic_egl_depth_complete_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="egl_depth_complete_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                need(full_pass(app,code),"egl_depth_complete_oracle_failed")
                report["completeTargetGuardsVerified"]=True
                report["depthOcclusionVerified"]=True
                report["depthOnlyClearVerified"]=True
                report["renderToTextureVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="egl_complete_target_depth_clear_and_render_to_texture_verified"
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
        raise SystemExit("usage: complete_depth_probe.py REPORT.json | --self-test")
