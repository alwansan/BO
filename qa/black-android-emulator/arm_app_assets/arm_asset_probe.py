#!/usr/bin/env python3
"""Owned translated ARM64-only AAsset seek/read/buffer on packaged synthetic assets."""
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
PACKAGE="org.blacklab.armassetprobe"
COMPONENT=PACKAGE+"/.ArmAssetProbe"
FLAGS=("identityVerified","libraryLoaded")
FIELDS=set(FLAGS)|{"outcome","phases","trace"}
META=("machine","pointerBytes","uidMatches","pidMatches","flags","closes","seekSet","seekCur",
      "seekEnd","rewind","eof","tailBytes","randomLength","bufferLength","tidMatches")
EXPECTED=[183,8,1,1,32767,2,1024,1152,4023,0,0,73,4096,4096,1]
READS=[("first",0,257),("set_window",1024,257),("cur_back_window",1152,129),("tail",4023,73),
       ("rewind_window",0,137),("whole_buffer",0,4096)]
READ_FIELDS={"label","offset","length","matches","otherBytes","sha256"}
TRACE=["identity","library_loaded","begin_1","native_complete_1","bytes_verified_1",
       "begin_2","native_complete_2","bytes_verified_2","complete"]
def expected_bytes(g,offset=0,length=4096):
    return bytes((g*67+(i%257)*19+(i//257)*13)&255 for i in range(offset,offset+length))
def expected_digest(g,offset=0,length=4096):
    return hashlib.sha256(expected_bytes(g,offset,length)).hexdigest()
def asset_inventory(apk):
    names=("assets/blacklab/stored.bin","assets/blacklab/deflated.bin")
    with zipfile.ZipFile(apk) as z:
        need(all(z.namelist().count(name)==1 for name in names),"asset_entry_inventory")
        rows=[]
        for g,name,method in zip((1,2),names,(zipfile.ZIP_STORED,zipfile.ZIP_DEFLATED)):
            info=z.getinfo(name);data=z.read(name)
            need(info.compress_type==method and info.file_size==4096 and data==expected_bytes(g),"asset_entry_content")
            rows.append({"generation":g,"method":method,"size":info.file_size,"sha256":hashlib.sha256(data).hexdigest()})
        return rows
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("pass","incomplete"),"app_category")
    tr=r["trace"];need(type(tr) is list and len(tr)<=len(TRACE) and all(type(v) is str and v in TRACE for v in tr),"trace_shape")
    phases=r["phases"];need(type(phases) is list and len(phases)<=2,"phase_inventory")
    for p in phases:
        need(type(p) is dict and set(p)=={"generation","native","reads","javaCallerRetained"} and type(p["javaCallerRetained"]) is bool and n.integer(p["generation"],1,2),"phase_shape")
        native=p["native"];need(type(native) is dict and set(native)==set(META)
            and all(n.integer(native[k],-1,65535) for k in META),"native_shape")
        rows=p["reads"];need(type(rows) is list and len(rows)<=6,"read_inventory")
        for row in rows:
            need(type(row) is dict and set(row)==READ_FIELDS
                and all(n.integer(row[k],0,4096) for k in ("offset","length","matches","otherBytes"))
                and type(row["label"]) is str and type(row["sha256"]) is str and re.fullmatch(r"[0-9a-f]{64}",row["sha256"]),"read_shape")
    return r
def full_pass(r,code):
    if not (code==-1 and r["outcome"]=="pass" and all(r[k] is True for k in FLAGS)
            and r["trace"]==TRACE and len(r["phases"])==2):return False
    for g,p in enumerate(r["phases"],1):
        if p["generation"]!=g or not p["javaCallerRetained"] or [p["native"][k] for k in META]!=EXPECTED or len(p["reads"])!=6:return False
        for row,(label,offset,length) in zip(p["reads"],READS):
            if not (row["label"]==label and row["offset"]==offset and row["length"]==row["matches"]==length
                    and row["otherBytes"]==0 and row["sha256"]==expected_digest(g,offset,length)):return False
    return True
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=12000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def selected_arm64(text):
    return re.findall(r"(?m)^\s*primaryCpuAbi=(\S+)\s*$",text)==["arm64-v8a"]

def translation_admission(abi,kernel,api,abilist,bridge):
    return abi=="x86_64" and kernel=="x86_64" and api=="35" and "arm64-v8a" in abilist.split(",") and bridge=="libndk_translation.so"

def self_test():
    from copy import deepcopy
    good={**{k:True for k in FLAGS},"outcome":"pass","trace":TRACE.copy(),"phases":[]}
    for g in (1,2):
        good["phases"].append(dict(generation=g,javaCallerRetained=True,native=dict(zip(META,EXPECTED)),
            reads=[dict(label=l,offset=o,length=s,matches=s,otherBytes=0,sha256=expected_digest(g,o,s)) for l,o,s in READS]))
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    assert full_pass(*parse_result(output(good)))
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    x=deepcopy(good);x["outcome"]="incomplete";cases.append(x)
    for i in range(len(TRACE)):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(2):
        x=deepcopy(good);x["phases"][i]["generation"]+=1;cases.append(x)
        for k in META:
            x=deepcopy(good);x["phases"][i]["native"][k]+=1;cases.append(x)
        for bit in range(15):
            x=deepcopy(good);x["phases"][i]["native"]["flags"]^=1<<bit;cases.append(x)
        for j in range(6):
            for k,v in [("label","wrong"),("offset",READS[j][1]+1),("length",1),("matches",0),("otherBytes",1),("sha256","0"*64)]:
                x=deepcopy(good);x["phases"][i]["reads"][j][k]=v;cases.append(x)
        x=deepcopy(good);x["phases"][i]["reads"].pop();cases.append(x)
        x=deepcopy(good);x["phases"][i]["reads"].reverse();cases.append(x)
    x=deepcopy(good);x["phases"].pop();cases.append(x)
    x=deepcopy(good);x["phases"].reverse();cases.append(x)
    for i in range(2):
        x=deepcopy(good);x["phases"][i]["native"]["machine"]=62;cases.append(x)
        x=deepcopy(good);x["phases"][i]["native"]["tidMatches"]=0;cases.append(x)
        x=deepcopy(good);x["phases"][i]["javaCallerRetained"]=False;cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"machine": 183','"machine": 183, "machine": 183')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",phases=good["phases"][:1],trace=TRACE[:5])
    assert not full_pass(*parse_result(output(partial,0)))
    with tempfile.TemporaryDirectory() as tmp:
        apk=Path(tmp)/"fixture.zip"
        for mode in ("good","wrong_method","wrong_bytes","missing"):
            with zipfile.ZipFile(apk,"w") as z:
                z.writestr("assets/blacklab/stored.bin",expected_bytes(1),compress_type=zipfile.ZIP_STORED)
                if mode!="missing":
                    z.writestr("assets/blacklab/deflated.bin",expected_bytes(1 if mode=="wrong_bytes" else 2),
                               compress_type=zipfile.ZIP_STORED if mode=="wrong_method" else zipfile.ZIP_DEFLATED)
            if mode=="good":assert len(asset_inventory(apk))==2
            else:
                try:asset_inventory(apk)
                except w.Blocked:rejected+=1
                else:raise AssertionError("wrong asset inventory accepted")
    admitted=("x86_64","x86_64","35","x86_64,arm64-v8a","libndk_translation.so")
    assert translation_admission(*admitted)
    for i,bad in enumerate(("arm64-v8a","aarch64","34","x86_64","0")):
        changed=list(admitted);changed[i]=bad
        assert not translation_admission(*changed);rejected+=1
    assert selected_arm64("    primaryCpuAbi=arm64-v8a\n    secondaryCpuAbi=null\n")
    for bad in ("","primaryCpuAbi=x86_64\n","primaryCpuAbi=arm64-v8a\nprimaryCpuAbi=arm64-v8a\n"):
        assert not selected_arm64(bad);rejected+=1
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "arm64MachineAndCallerTidRequired":True,"x86GuestAndBridgeAdvertisementRequired":True,"arm64PackageSelectionRequired":True,
        "signedAssetInventoryRequired":True,"allSeekModesRequired":True,"nativeEofAndRewindRequired":True,
        "wholeBufferAndCloseRequired":True,"independentByteDigestsRequired":True,"partialNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"ArmAssetProbe.java"],timeout=60)
    w.run(["jar","--create","--file",jar,"-C",classes,"."],timeout=30)
    w.run([tools/"d8","--lib",android,"--min-api","29","--output",dex,jar],timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1,"dex_output")
    w.run([tools/"aapt2","link","--manifest",HERE/"AndroidManifest.xml","-I",android,
           "--min-sdk-version","29","--target-sdk-version","35","-o",unsigned],timeout=60)
    lib=root/"libblackarmassets.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackarmassets.so",
           HERE/"arm_asset_probe.c","-landroid","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,183),
         "jni_shared_elf_identity")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/arm64-v8a/libblackarmassets.so")
        z.writestr("assets/blacklab/stored.bin",expected_bytes(1),compress_type=zipfile.ZIP_STORED)
        z.writestr("assets/blacklab/deflated.bin",expected_bytes(2),compress_type=zipfile.ZIP_DEFLATED)
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic ARM App Assets"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/arm64-v8a/libblackarmassets.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":183,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_translated_arm64_native_asset_seek",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "signedAssetInventoryVerified":False,"nativeAssetRandomAccessVerified":False,
            "nativeAssetEofRewindVerified":False,"nativeAssetWholeBufferVerified":False,
            "assetPerformanceVerified":False,"zeroCopyVerified":False,"concurrentAssetAccessVerified":False,
            "gameAssetsTested":False,"rawAssetBytesRetained":False,
            "appResultObserved":False,"probeCompleted":False,"translationAdvertisementVerified":False,
            "arm64InstallAttempted":False,"installedArm64AbiSelected":False,"translatedArm64NativeAssetVerified":False,
            "nativeArmGuestBootVerified":False,"translationPerformanceVerified":False,"rawProcessIdsRetained":False,"rawThreadIdsRetained":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-arm-app-assets-") as tmp:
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
            stage="synthetic_arm_app_assets_build"
            apk,report["packageIdentity"]=build_apk(sdk,root/"build"); report["syntheticApkBuilt"]=True
            stage="signed_asset_inventory"
            report["signedAssetInventory"]=asset_inventory(apk); report["signedAssetInventoryVerified"]=True
            stage="adb_isolation"
            w.run(["adb","start-server"])
            need(not any(l.strip() for l in w.run(["adb","devices"]).stdout.splitlines()[1:]),
                 "unexpected_existing_adb_devices")
            env=dict(os.environ,ANDROID_AVD_HOME=str(root/"avds"))
            Path(env["ANDROID_AVD_HOME"]).mkdir()
            serial=w.SERIALS["a"]; proc=None
            try:
                stage="create_single_avd"
                w.run(["avdmanager","create","avd","--force","--name","black_arm_app_assets",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_arm_app_assets","-port",serial.split("-")[1],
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
                stage="translation_advertisement"
                abilist=w.adb(serial,"shell","getprop","ro.product.cpu.abilist").stdout.strip()
                bridge=w.adb(serial,"shell","getprop","ro.dalvik.vm.native.bridge").stdout.strip()
                report["translationAdmission"]={"arm64AbiAdvertised":"arm64-v8a" in abilist.split(","),
                    "bridgeMatchesExpected":bridge=="libndk_translation.so"}
                need(translation_admission(abi,kernel,api,abilist,bridge),"translation_not_admitted")
                report["translationAdvertisementVerified"]=True
                stage="install_arm64_only_synthetic_app"
                report["arm64InstallAttempted"]=True
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60,check=False)
                report["installExitCode"]=install.returncode
                report["installSuccessMarker"]="Success" in install.stdout.splitlines()
                need(install.returncode==0 and report["installSuccessMarker"],"arm64_only_install_failed")
                report["syntheticApkInstalled"]=True
                stage="selected_package_abi"
                pkg=w.adb(serial,"shell","dumpsys","package",PACKAGE,timeout=30,check=False)
                report["packageAbiQueryExitCode"]=pkg.returncode
                report["installedArm64AbiSelected"]=pkg.returncode==0 and selected_arm64(pkg.stdout)
                need(report["installedArm64AbiSelected"],"arm64_package_selection_unverified")
                stage="arm_app_assets_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                need(full_pass(app,code),"native_asset_oracle_failed")
                report["nativeAssetRandomAccessVerified"]=True
                report["nativeAssetEofRewindVerified"]=True
                report["nativeAssetWholeBufferVerified"]=True
                report["translatedArm64NativeAssetVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="arm64_app_asset_seek_eof_rewind_and_whole_buffer_via_translation_verified"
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
        raise SystemExit("usage: arm_asset_probe.py REPORT.json | --self-test")
