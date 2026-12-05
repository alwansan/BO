#!/usr/bin/env python3
"""Owned ImageReader capacity rejection, release and fresh image readback."""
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
COMPONENT="org.blacklab.imageprobe/.ImageProbe"
FLAGS=("identityVerified","configVerified","initialEmpty","limitRejected","retainedBUnchanged","recovered","finalEmpty","writerClosed","readerClosed")
COUNTS=("queued","acquired","closed","limitExceptions")
FIELDS=set(FLAGS+COUNTS)|{"outcome","maxImages","width","height","format","trace","reads"}
TRACE=["identity","config","initial_empty","queue_1","acquire_1","read_A","queue_2","acquire_2","read_B",
       "limit_exception","close_A","queue_3","acquire_3","read_C","reread_B","close_B","close_C","final_empty",
       "writer_closed","reader_closed"]
READS=[("read_A",1),("read_B",2),("read_C",3),("reread_B",2)]
READ_FIELDS={"label","generation","width","height","format","planes","pixelStride","rowStride","matches","otherPixels","sha256"}
def expected_digest(g):
    return hashlib.sha256(bytes(v for y in range(8) for x in range(8) for v in
        ((g*53+x*11+y*3)&255,(g*67+x*5+y*17)&255,(g*79+x*19+y*7)&255,255))).hexdigest()
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("pass","incomplete") and [r[k] for k in ("maxImages","width","height","format")]==[2,8,8,1],"app_category")
    need(all(n.integer(r[k],0,4) for k in COUNTS),"app_bounds")
    trace=r["trace"]
    need(type(trace) is list and len(trace)<=len(TRACE) and all(type(v) is str and v in TRACE for v in trace),"trace_shape")
    rows=r["reads"]
    need(type(rows) is list and len(rows)<=4,"read_inventory")
    for row in rows:
        need(type(row) is dict and set(row)==READ_FIELDS and (row["label"],row["generation"]) in READS
            and all(n.integer(row[k],0,65536) for k in ("width","height","format","planes","pixelStride","rowStride","matches","otherPixels"))
            and type(row["sha256"]) is str and re.fullmatch(r"[0-9a-f]{64}",row["sha256"]),"read_shape")
    return r
def full_pass(r,code):
    if not (code==-1 and r["outcome"]=="pass" and all(r[k] is True for k in FLAGS)
        and [r[k] for k in COUNTS]==[3,3,3,1] and r["trace"]==TRACE and len(r["reads"])==4):return False
    for row,(label,g) in zip(r["reads"],READS):
        if not (row["label"]==label and row["generation"]==g and
            [row[k] for k in ("width","height","format","planes","pixelStride","matches","otherPixels")]==[8,8,1,1,4,64,0]
            and 32<=row["rowStride"]<=65536 and row["sha256"]==expected_digest(g)):return False
    return r["reads"][1]["sha256"]==r["reads"][3]["sha256"] and r["reads"][1]["rowStride"]==r["reads"][3]["rowStride"]
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=12000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def self_test():
    from copy import deepcopy
    good={**{k:True for k in FLAGS},**dict(zip(COUNTS,[3,3,3,1])),
          "outcome":"pass","maxImages":2,"width":8,"height":8,"format":1,"trace":TRACE.copy(),
          "reads":[dict(label=l,generation=g,width=8,height=8,format=1,planes=1,pixelStride=4,rowStride=64,
             matches=64,otherPixels=0,sha256=expected_digest(g)) for l,g in READS]}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    r,code=parse_result(output(good));assert full_pass(r,code) and len({expected_digest(g) for g in (1,2,3)})==3
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for k in COUNTS:
        x=deepcopy(good);x[k]-=1;cases.append(x)
    for k,v in [("maxImages",3),("width",7),("height",7),("format",2),("outcome","incomplete")]:
        x=deepcopy(good);x[k]=v;cases.append(x)
    for index in (2,9,10,11,12,14,17,18,19):
        x=deepcopy(good);x["trace"].pop(index);cases.append(x)
    x=deepcopy(good);x["trace"][10:12]=reversed(x["trace"][10:12]);cases.append(x)
    for i,k,v in [(0,"generation",2),(0,"label","read_C"),(1,"sha256",expected_digest(1)),
          (2,"sha256",expected_digest(2)),(3,"sha256",expected_digest(3)),(3,"rowStride",32),
          (0,"rowStride",31),(0,"pixelStride",3),(0,"planes",2),(2,"width",7),(2,"height",7),
          (2,"format",2),(2,"matches",63),(2,"otherPixels",1)]:
        x=deepcopy(good);x["reads"][i][k]=v;cases.append(x)
    x=deepcopy(good);x["reads"].pop();cases.append(x)
    x=deepcopy(good);x["reads"].reverse();cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"maxImages": 2','"maxImages": 2, "maxImages": 2')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",trace=TRACE[:10],reads=good["reads"][:2],
        queued=2,acquired=2,closed=0,recovered=False,finalEmpty=False,retainedBUnchanged=False)
    assert not full_pass(*parse_result(output(partial,0)))
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "capacityExceptionRequired":True,"releaseBeforeThirdQueueRequired":True,"retainedReadRequired":True,
        "independentDigestsRequired":True,"partialNotPromoted":True,"expectedDigests":[expected_digest(g) for g in (1,2,3)]}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"ImageProbe.java"],timeout=60)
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
           "-validity","2","-dname","CN=BLACK Lab Synthetic Image Queue"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    return signed

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_image_queue_release",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "imageQueueCapacityVerified":False,"releaseRecoveryVerified":False,"retainedImageUnchangedVerified":False,
            "producerStallMeasured":False,"cameraTested":False,"mediaCodecTested":False,"rawPixelsRetained":False,
            "windowPresentationVerified":False,"gameRendererTested":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-image-") as tmp:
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
            stage="synthetic_image_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_image",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_image","-port",serial.split("-")[1],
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
                stage="install_synthetic_image_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="image_queue_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                need(full_pass(app,code),"image_queue_recovery_oracle_failed")
                report["imageQueueCapacityVerified"]=True
                report["releaseRecoveryVerified"]=True
                report["retainedImageUnchangedVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="image_reader_limit_exception_release_and_fresh_readback_verified"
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
        raise SystemExit("usage: image_probe.py REPORT.json | --self-test")
