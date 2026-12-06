#!/usr/bin/env python3
"""Owned cross-process CPU HardwareBuffer transfer via Binder."""
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import subprocess
import struct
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
sys.path.insert(0,str(HERE.parent/"vulkan_present"))
from present_probe import prepare_ndk
COMPONENT="org.blacklab.hwtransfer/.TransferProbe"
FLAGS=("identityVerified","libraryLoaded","supported","sameBufferId","distinctWorker","requestUidVerified",
       "ownerClosed","workerClosed","clientRetained","cleanupVerified")
COUNTS={"binds":1,"connections":1,"sends":2,"replies":2,"unbinds":1,"unexpected":0}
FIELDS=set(FLAGS)|set(COUNTS)|{"outcome","phases","trace"}
NATIVE=["machine","pointerBytes","uidMatches","pidMatches","width","height","layers","format","cpuUsageVerified","descStride","lockCode","planeCount","pixelStride","rowStride","bytesWritten","bytesMatched","hash","unlockCode","acquired","released"]
PHASES=(("owner_write_1","client",1,True),("worker_read_1","worker",1,False),("worker_write_2","worker",2,True),
        ("owner_read_2","client",2,False),("worker_read_2_after_close","worker",2,False))
TRACE=["identity","library_loaded","supported","bind_returned","connected","allocated","owner_write_1_checked","transfer_sent","worker_read_1_checked","worker_write_2_checked","worker_ack","owner_read_2_checked","owner_closed","final_sent","worker_read_2_after_close_checked","worker_closed","final_ack","unbind_returned","complete"]
def checksum(g):
    h=2166136261
    for y in range(9):
        for x in range(13):
            for c in range(4):h=((h^((g*71+x*13+y*29+c*37)&255))*16777619)&0xffffffff
    return h
def expected(g,write,stride):
    return [62,8,1,1,13,9,1,1,1,stride,0,1,4,stride*4,468 if write else 0,
        0 if write else 468,0 if write else checksum(g),0,1,1]
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("pass","incomplete") and all(n.integer(r[k],0,65535) for k in COUNTS),"app_category")
    tr=r["trace"];need(type(tr) is list and len(tr)<=24 and all(type(v) is str and v in TRACE for v in tr),"trace_shape")
    phases=r["phases"];need(type(phases) is list and len(phases)<=5,"phase_inventory")
    for p in phases:
        need(type(p) is dict and set(p)=={"phase","process","native","callerAndWrapperRetained"} and type(p["phase"]) is str
             and p["process"] in ("client","worker") and type(p["callerAndWrapperRetained"]) is bool,"phase_shape")
        v=p["native"];need(type(v) is dict and set(v)==set(NATIVE) and
            all(n.integer(x,-2147483648 if k in ("lockCode","unlockCode") else 0,0xffffffff) for k,x in v.items()),"native_shape")
    return r
def full_pass(r,code):
    if not(code==-1 and r["outcome"]=="pass" and all(r[k] is True for k in FLAGS)
        and all(r[k]==v for k,v in COUNTS.items()) and r["trace"]==TRACE and len(r["phases"])==5):return False
    strides={}
    for p,(label,role,g,write) in zip(r["phases"],PHASES):
        stride=p["native"]["descStride"]
        if not 13<=stride<=4096 or strides.setdefault(role,stride)!=stride:return False
        if not(p["phase"]==label and p["process"]==role and p["callerAndWrapperRetained"] is True
               and [p["native"][k] for k in NATIVE]==expected(g,write,stride)):return False
    return True
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=12000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def self_test():
    from copy import deepcopy
    def fixture(a,b):
        return {**{k:True for k in FLAGS},**COUNTS,"outcome":"pass","trace":TRACE.copy(),"phases":[
            dict(phase=label,process=role,native=dict(zip(NATIVE,expected(g,write,a if role=="client" else b))),callerAndWrapperRetained=True)
            for label,role,g,write in PHASES]}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    good=fixture(16,16);assert full_pass(*parse_result(output(good)))
    assert full_pass(*parse_result(output(fixture(13,16))))
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for k in COUNTS:
        x=deepcopy(good);x[k]+=1;cases.append(x)
    for k in FIELDS:
        x=deepcopy(good);x.pop(k);cases.append(x)
    for i in range(19):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(18):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2]);cases.append(x)
    for i in range(5):
        x=deepcopy(good);x["phases"].pop(i);cases.append(x)
        for k in NATIVE:
            x=deepcopy(good);x["phases"][i]["native"].pop(k);cases.append(x)
            x=deepcopy(good);x["phases"][i]["native"][k]+=1;cases.append(x)
        for k,v in (("phase","wrong"),("process","client" if PHASES[i][1]=="worker" else "worker"),("callerAndWrapperRetained",False)):
            x=deepcopy(good);x["phases"][i][k]=v;cases.append(x)
        x=deepcopy(good);x["phases"][i]["native"]["rawAddress"]=123;cases.append(x)
    for stride in (12,4097):cases.append(fixture(stride,16))
    for i in range(4):
        x=deepcopy(good);x["phases"][i:i+2]=reversed(x["phases"][i:i+2]);cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"machine": 62','"machine": 62, "machine": 62',1)):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",trace=TRACE[:8],phases=good["phases"][:1],cleanupVerified=False)
    assert not full_pass(*parse_result(output(partial,0)))
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "actualRemoteTransferRequired":True,"sameBufferIdentityRequired":True,"serialBidirectionalVisibilityRequired":True,
        "postOwnerCloseRemoteReadRequired":True,"explicitRemoteCloseRequired":True,"partialNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"TransferProbe.java",HERE/"TransferService.java",HERE/"BufferOps.java"],timeout=60)
    w.run(["jar","--create","--file",jar,"-C",classes,"."],timeout=30)
    w.run([tools/"d8","--lib",android,"--min-api","29","--output",dex,jar],timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1,"dex_output")
    w.run([tools/"aapt2","link","--manifest",HERE/"AndroidManifest.xml","-I",android,
           "--min-sdk-version","29","--target-sdk-version","35","-o",unsigned],timeout=60)
    lib=root/"libblacktransfer.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/x86_64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblacktransfer.so",
           HERE/"transfer_probe.c","-landroid","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,62),
         "jni_shared_elf_identity")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/x86_64/libblacktransfer.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic HardwareBuffer Transfer"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/x86_64/libblacktransfer.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":62,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_hardware_buffer_transfer",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "crossProcessBufferTransferVerified":False,"crossProcessBidirectionalVisibilityVerified":False,
            "remoteBufferSurvivedOwnerClose":False,"remoteBufferCloseVerified":False,
            "gpuBufferImportVerified":False,"concurrentBufferAccessVerified":False,"independentHostProcessInventoryVerified":False,
            "physicalGpuVerified":False,"gameGraphicsBufferTested":False,"rawBufferIdsRetained":False,"rawPixelsRetained":False,"rawProcessIdsRetained":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-hardware-transfer-") as tmp:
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
            stage="public_ndk_inventory"
            report["ndkInventory"]={}
            need(prepare_ndk(sdk,report["ndkInventory"]),"ndk_inventory_admission_failed")
            stage="synthetic_hardware_transfer_build"
            apk,report["packageIdentity"]=build_apk(sdk,root/"build"); report["syntheticApkBuilt"]=True
            stage="adb_isolation"
            w.run(["adb","start-server"])
            need(not any(l.strip() for l in w.run(["adb","devices"]).stdout.splitlines()[1:]),
                 "unexpected_existing_adb_devices")
            env=dict(os.environ,ANDROID_AVD_HOME=str(root/"avds"))
            Path(env["ANDROID_AVD_HOME"]).mkdir()
            serial=w.SERIALS["a"]; proc=None
            try:
                stage="create_single_avd"
                w.run(["avdmanager","create","avd","--force","--name","black_hardware_transfer",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_hardware_transfer","-port",serial.split("-")[1],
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
                stage="install_synthetic_hardware_transfer_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="hardware_transfer_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                need(full_pass(app,code),"hardware_transfer_oracle_failed")
                report["crossProcessBufferTransferVerified"]=True
                report["crossProcessBidirectionalVisibilityVerified"]=True
                report["remoteBufferSurvivedOwnerClose"]=True
                report["remoteBufferCloseVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="hardware_buffer_remote_transfer_bidirectional_visibility_and_owner_close_verified"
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
        raise SystemExit("usage: transfer_probe.py REPORT.json | --self-test")
