#!/usr/bin/env python3
"""Owned non-shared EGL pbuffer generations, exact textured draw and context retirement."""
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
COMPONENT="org.blacklab.eglprobe/.EglProbe"
PALETTES=[[(255,0,0,255),(0,255,0,255),(0,0,255,255),(255,255,0,255)],
          [(0,255,255,255),(255,0,255,255),(255,255,255,255),(0,0,0,255)]]
def expected_digest(gen):
    # Independent host pixel construction, not a hash copied from guest.
    return hashlib.sha256(bytes(v for y in range(32) for x in range(32)
        for v in PALETTES[gen-1][(2 if y>=16 else 0)+(1 if x>=16 else 0)])).hexdigest()
APP_FLAGS=("appIdentityVerified","initialNoCurrent","displayInitialized","apiBound","pbufferConfig","es2Config",
           "configVerified","displayTerminated","threadReleased","finalNoCurrent")
APP_FIELDS=set(APP_FLAGS)|{"boundary","outcome","generations","eglMajor","eglMinor","rgbaBits","sampleBuffers","eglError"}
GEN_FLAGS=("noShareRequested","contextCreated","surfaceCreated","currentVerified","dimensionsVerified","vertexCompiled",
           "fragmentCompiled","programLinked","textureUploaded","drawReturned","readbackReturned","liveObjectsBeforeRetirement",
           "drawVerified","unbindReturned","noCurrentAfterUnbind","surfaceDestroyed","contextDestroyed","retired")
GEN_FIELDS=set(GEN_FLAGS)|{"generation","stage","outcome","priorObjectsAbsent","clientVersion","glMajor","glMinor",
                         "width","height","eglError","glError","quadrantMatches","otherPixels","previousPalettePixels","sha256"}
EGL_SUCCESS=12288
def gen_shape(g,i):
    need(type(g) is dict and set(g)==GEN_FIELDS and all(type(g[k]) is bool for k in GEN_FLAGS),"generation_shape")
    need(type(g["generation"]) is int and g["generation"]==i and g["stage"] in
         ("context","surface","current","namespace","program","texture","draw","readback","retirement","complete")
         and g["outcome"] in ("incomplete","generation_failed","retirement_failed","pass"),"generation_category")
    need(g["priorObjectsAbsent"] is None or type(g["priorObjectsAbsent"]) is bool and i==2,"namespace_shape")
    need(all(n.integer(g[k],-1,4096) for k in ("clientVersion","glMajor","glMinor","width","height","otherPixels","previousPalettePixels"))
         and n.integer(g["eglError"],0,65535) and n.integer(g["glError"],0,65535),"generation_bounds")
    q=g["quadrantMatches"]
    need(type(q) is list and (not q or len(q)==4 and all(n.integer(v,0,256) for v in q)),"quadrant_shape")
    need(g["sha256"] is None or type(g["sha256"]) is str and re.fullmatch(r"[0-9a-f]{64}",g["sha256"]),"digest_shape")
    need(not g["drawVerified"] or draw_pass(g,i),"draw_summary")
    need(not g["retired"] or all(g[k] for k in ("unbindReturned","noCurrentAfterUnbind","surfaceDestroyed","contextDestroyed")),
         "retirement_summary")
def draw_pass(g,i):
    return (all(g[k] is True for k in GEN_FLAGS[:13]) and g["priorObjectsAbsent"] is (None if i==1 else True)
         and g["clientVersion"] in (2,3) and g["glMajor"] in (2,3) and 0<=g["glMinor"]<=9
         and g["width"]==g["height"]==32 and g["glError"]==0
         and g["quadrantMatches"]==[256]*4 and g["otherPixels"]==0
         and g["previousPalettePixels"]==(-1 if i==1 else 0) and g["sha256"]==expected_digest(i))
def generation_pass(g,i):
    return (g["stage"]=="complete" and g["outcome"]=="pass" and draw_pass(g,i)
         and all(g[k] is True for k in GEN_FLAGS[13:]) and g["eglError"]==EGL_SUCCESS)
def config_pass(r):
    return (all(r[k] is True for k in APP_FLAGS[:7]) and r["eglMajor"]==1 and r["eglMinor"] in (4,5)
         and r["rgbaBits"]==[8]*4 and r["sampleBuffers"]==0)
def validate(r):
    need(type(r) is dict and set(r)==APP_FIELDS and all(type(r[k]) is bool for k in APP_FLAGS),"app_shape")
    need(r["boundary"] in ("identity","display","config","generation_1","generation_2","display_retirement","complete")
         and r["outcome"] in ("identity_rejected","display_unverified","config_unverified","generation_unverified",
         "runtime_error","display_retirement_failed","pass"),"app_category")
    need(all(n.integer(r[k],-1,128) for k in ("eglMajor","eglMinor","sampleBuffers"))
         and n.integer(r["eglError"],0,65535),"app_bounds")
    need(type(r["rgbaBits"]) is list and len(r["rgbaBits"]) in (0,4)
         and all(n.integer(v,0,128) for v in r["rgbaBits"]),"config_shape")
    need(not r["configVerified"] or config_pass(r),"config_summary")
    rows=r["generations"]
    need(type(rows) is list and len(rows)<=2 and (not rows or config_pass(r)),"generation_inventory")
    for i,g in enumerate(rows,1):
        gen_shape(g,i)
        if i==2:need(generation_pass(rows[0],1),"second_before_first_retired")
    need(not r["displayTerminated"] or r["displayInitialized"],"display_retirement")
    return r
def full_pass(r,code):
    return (code==-1 and r["boundary"]=="complete" and r["outcome"]=="pass" and config_pass(r)
         and r["eglError"]==EGL_SUCCESS and len(r["generations"])==2
         and all(generation_pass(g,i) for i,g in enumerate(r["generations"],1))
         and all(r[k] is True for k in APP_FLAGS[7:]))
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=12000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def self_test():
    from copy import deepcopy
    def gen(i):
        return {**{k:True for k in GEN_FLAGS},"generation":i,"stage":"complete","outcome":"pass",
            "priorObjectsAbsent":None if i==1 else True,"clientVersion":2,"glMajor":3,"glMinor":0,
            "width":32,"height":32,"eglError":EGL_SUCCESS,"glError":0,"quadrantMatches":[256]*4,"otherPixels":0,
            "previousPalettePixels":-1 if i==1 else 0,"sha256":expected_digest(i)}
    good={**{k:True for k in APP_FLAGS},"boundary":"complete","outcome":"pass","eglMajor":1,"eglMinor":4,
          "rgbaBits":[8]*4,"sampleBuffers":0,"eglError":EGL_SUCCESS,"generations":[gen(1),gen(2)]}
    def output(r,code=-1):
        return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    r,code=parse_result(output(good));assert full_pass(r,code) and expected_digest(1)!=expected_digest(2)
    cases=[]
    for k in APP_FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for k,v in [("rgbaBits",[5,6,5,0]),("sampleBuffers",1),("eglMajor",2),("eglMinor",3),
                ("eglError",12289),("boundary","generation_2")]:
        x=deepcopy(good);x[k]=v;cases.append(x)
    for k in GEN_FLAGS:
        x=deepcopy(good);x["generations"][1][k]=False;cases.append(x)
    for i,k,v in [(0,"retired",False),(0,"contextDestroyed",False),(0,"priorObjectsAbsent",True),
                  (1,"priorObjectsAbsent",False),(1,"priorObjectsAbsent",None),(1,"generation",1),
                  (1,"glError",1282),(1,"eglError",12294),(1,"clientVersion",1),(1,"glMajor",1),
                  (1,"width",31),(1,"quadrantMatches",[255,256,256,256]),(1,"otherPixels",1),
                  (1,"previousPalettePixels",1),(1,"sha256",expected_digest(1)),(1,"stage","readback")]:
        x=deepcopy(good);x["generations"][i][k]=v;cases.append(x)
    x=deepcopy(good);x["generations"].pop();cases.append(x)
    x=deepcopy(good);x["generations"].reverse();cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"eglMajor": 1','"eglMajor": 1, "eglMajor": 1')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(boundary="generation_2",outcome="generation_unverified")
    partial["generations"]=partial["generations"][:1]
    r,code=parse_result(output(partial,0));assert generation_pass(r["generations"][0],1) and not full_pass(r,code)
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "secondContextRequiresFirstRetirement":True,"freshNamespaceRequired":True,"exactIndependentDigestRequired":True,
        "drawWithoutRetirementNotPromoted":True,"expectedDigests":[expected_digest(1),expected_digest(2)]}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"EglProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic EGL"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_egl_context_retirement",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "firstTexturedDrawVerified":False,"firstContextRetired":False,"freshNamespaceVerified":False,
            "secondTexturedDrawVerified":False,"secondContextRetired":False,"displayThreadRetirementVerified":False,
            "eglContextRecreationVerified":False,"windowPresentationVerified":False,"composedDisplayVerified":False,
            "spontaneousContextLossVerified":False,"gpuMemoryReclamationVerified":False,"hardwareGpuVerified":False,
            "rawPixelsRetained":False,"gameRendererTested":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-egl-") as tmp:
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
            stage="synthetic_egl_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_egl",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_egl","-port",serial.split("-")[1],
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
                stage="install_synthetic_egl_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="egl_context_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                rows=app["generations"]
                if rows:
                    report["firstTexturedDrawVerified"]=draw_pass(rows[0],1)
                    report["firstContextRetired"]=generation_pass(rows[0],1)
                if len(rows)==2:
                    report["freshNamespaceVerified"]=rows[1]["priorObjectsAbsent"] is True
                    report["secondTexturedDrawVerified"]=draw_pass(rows[1],2)
                    report["secondContextRetired"]=generation_pass(rows[1],2)
                report["displayThreadRetirementVerified"]=all(app[k] is True for k in APP_FLAGS[7:])
                need(full_pass(app,code),"egl_context_retirement_oracle_failed")
                report["eglContextRecreationVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="two_nonshared_egl_context_textured_draws_and_explicit_retirement_verified"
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
        raise SystemExit("usage: egl_probe.py REPORT.json | --self-test")
