#!/usr/bin/env python3
"""Owned ARM64-only app JNI Vulkan offscreen readbacks on an admitted translated x86_64 guest."""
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
PACKAGE="org.blacklab.armvulkanprobe"
COMPONENT=PACKAGE+"/.ArmVulkanProbe"
APP_FLAGS=(*n.APP_FLAGS,"nativeTidMatches","javaCallerRetained")
APP_FIELDS=set(n.APP_FIELDS)|{"nativeTidMatches","javaCallerRetained"}
def cpu_pass(r):
    return (all(r[k] is True for k in APP_FLAGS if k not in ("cpuVerified","javaCallerRetained"))
        and r["primaryAbi"] in ("x86_64","arm64-v8a") and r["kernelArch"] in ("x86_64","aarch64")
        and r["nativeMachine"]==183 and r["pointerBytes"]==8 and r["cpuIterations"]==4096
        and (r["cpuHostChecksum"],r["cpuGuestChecksum"])==n.CHECKSUMS)
def validate(r):
    need(type(r) is dict and set(r)==APP_FIELDS and all(type(r[k]) is bool for k in APP_FLAGS),"app_shape")
    need(r["boundary"] in n.BOUNDARIES and r["outcome"] in n.OUTCOMES
         and r["primaryAbi"] in ("x86_64","arm64-v8a","other")
         and r["kernelArch"] in ("x86_64","aarch64","other"),"app_category")
    need(n.integer(r["nativeMachine"],0,65535) and n.integer(r["pointerBytes"],0,16)
         and n.integer(r["cpuIterations"],0,4096)
         and all(n.integer(r[k],0,0xffffffff) for k in ("cpuHostChecksum","cpuGuestChecksum")),"cpu_bounds")
    need(type(r["draws"]) is list and len(r["draws"])<=2,"draw_count")
    stages=n.draw_stages()
    for i,d in enumerate(r["draws"]):
        need(type(d) is dict and set(d)==n.DRAW_FIELDS,"draw_shape")
        need(d["role"]==("host","guest")[i] and d["stage"] in stages
             and all(type(d[k]) is bool for k in n.DRAW_FLAGS),"draw_category")
        need(n.integer(d["returnCode"],0,2) and n.integer(d["vkResult"],-2147483648,2147483647)
             and n.integer(d["apiVersion"],0,0xffffffff) and type(d["width"]) is int and type(d["height"]) is int
             and d["width"]==d["height"]==32
             and all(n.integer(d[k],0,1024) for k in ("trianglePixels","clearPixels","otherPixels"))
             and sum(d[k] for k in ("trianglePixels","clearPixels","otherPixels"))<=1024,"draw_bounds")
        if i:need(n.draw_pass(r["draws"][0]),"second_draw_after_failed_first")
    need(r["cpuVerified"]==cpu_pass(r),"cpu_summary_mismatch")
    need(not r["draws"] or r["cpuVerified"],"draw_without_cpu_admission")
    return r
def full_pass(r,code):
    return (code==-1 and r["outcome"]=="pass" and r["boundary"]=="complete" and r["javaCallerRetained"]
            and r["cpuVerified"] and cpu_pass(r) and len(r["draws"])==2 and all(n.draw_pass(d) for d in r["draws"]))
def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=8192 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code
def selected_arm64(text):
    return re.findall(r"(?m)^\s*primaryCpuAbi=(\S+)\s*$",text)==["arm64-v8a"]
def translation_admission(abi,kernel,api,abilist,bridge):
    return abi=="x86_64" and kernel=="x86_64" and api=="35" and "arm64-v8a" in abilist.split(",") and bridge=="libndk_translation.so"
def self_test():
    from copy import deepcopy
    n.adapted_triangle(n.pinned_sources()["triangle.c"])
    assert n.CHECKSUMS==(4142101520,2425424578)
    d={"role":"host","stage":"pixel_oracle_pass","returnCode":0,"vkResult":0,"apiVersion":4194304,
       "width":32,"height":32,"trianglePixels":288,"clearPixels":736,"otherPixels":0,
       "centerMatches":True,"cornersClear":True,"drawReadbackVerified":True,"unresolvedSubmit":False}
    good={"boundary":"complete","outcome":"pass","primaryAbi":"x86_64","kernelArch":"x86_64",
          "nativeMachine":183,"pointerBytes":8,"cpuIterations":4096,"cpuHostChecksum":n.CHECKSUMS[0],
          "cpuGuestChecksum":n.CHECKSUMS[1],"draws":[d,dict(d,role="guest")],**{k:True for k in APP_FLAGS}}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    assert full_pass(*parse_result(output(good)))
    alt=deepcopy(good);alt.update(primaryAbi="arm64-v8a",kernelArch="aarch64");assert full_pass(*parse_result(output(alt)))
    cases=[]
    for k in APP_FIELDS:
        x=deepcopy(good);x.pop(k);cases.append(x)
    for k in APP_FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for k,val in (("nativeMachine",62),("pointerBytes",4),("cpuIterations",0),("cpuHostChecksum",0),("cpuGuestChecksum",0),
                  ("primaryAbi","other"),("kernelArch","other"),("boundary","vulkan_guest"),("outcome","vulkan_mismatch")):
        x=deepcopy(good);x[k]=val;cases.append(x)
    x=deepcopy(good);x["draws"].pop();cases.append(x)
    for i in range(2):
        for k in n.DRAW_FIELDS:
            x=deepcopy(good);x["draws"][i].pop(k);cases.append(x)
        for k,val in (("role","wrong"),("stage","raw_string"),("returnCode",1),("vkResult",-1),("apiVersion",0),("width",31),("height",31),
                      ("trianglePixels",259),("clearPixels",735),("otherPixels",1),("centerMatches",False),("cornersClear",False),
                      ("drawReadbackVerified",False),("unresolvedSubmit",True)):
            x=deepcopy(good);x["draws"][i][k]=val;cases.append(x)
    rejected=0
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"nativeMachine": 183','"nativeMachine": 183, "nativeMachine": 183')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(boundary="vulkan_guest",outcome="vulkan_mismatch",javaCallerRetained=False)
    partial["draws"][1].update(returnCode=1,stage="fence_wait",vkResult=2,trianglePixels=0,clearPixels=0,centerMatches=False,cornersClear=False,drawReadbackVerified=False,unresolvedSubmit=True)
    p,code=parse_result(output(partial,0));assert cpu_pass(p) and n.draw_pass(p["draws"][0]) and not full_pass(p,code)
    accepted=("x86_64","x86_64","35","x86_64,arm64-v8a","libndk_translation.so")
    assert translation_admission(*accepted)
    for i,bad in enumerate(("arm64-v8a","aarch64","34","x86_64","0")):
        x=list(accepted);x[i]=bad;assert not translation_admission(*x);rejected+=1
    assert selected_arm64("    primaryCpuAbi=arm64-v8a\n    secondaryCpuAbi=null\n")
    for bad in ("","    primaryCpuAbi=x86_64\n","primaryCpuAbi=arm64-v8a\nprimaryCpuAbi=arm64-v8a\n"):
        assert not selected_arm64(bad);rejected+=1
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,"sourcePinsVerified":True,
        "x86GuestAndBridgeAdvertisementRequired":True,"arm64PackageSelectionRequired":True,"arm64CpuAndIdentityRequired":True,
        "twoDrawReadbacksRequired":True,"failedFirstDrawStopsSecond":True,"partialNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    sources=n.pinned_sources()
    (root/"triangle_for_jni.inc").write_text(n.adapted_triangle(sources["triangle.c"]))
    glslc=sdk/"ndk"/w.NDK/"shader-tools/linux-x86_64/glslc"
    need(glslc.is_file() and os.access(glslc,os.X_OK),"shader_compiler_missing")
    with (root/"shader_words.h").open("w") as f:
        f.write("#include <stdint.h>\n")
        for label,name in (("vertex_words","triangle.vert"),("fragment_words","triangle.frag")):
            spv=root/(name+".spv")
            w.run([glslc,"--target-env=vulkan1.0",n.VULKAN/name,"-o",spv],timeout=45)
            data=spv.read_bytes()
            need(len(data)>=20 and len(data)%4==0 and data[:4]==b"\x03\x02\x23\x07","shader_binary")
            words=struct.unpack("<"+"I"*(len(data)//4),data)
            f.write("static const uint32_t "+label+"[]={"+",".join(hex(x) for x in words)+"};\n")
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"ArmVulkanProbe.java"],timeout=60)
    w.run(["jar","--create","--file",jar,"-C",classes,"."],timeout=30)
    w.run([tools/"d8","--lib",android,"--min-api","29","--output",dex,jar],timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1,"dex_output")
    w.run([tools/"aapt2","link","--manifest",HERE/"AndroidManifest.xml","-I",android,
           "--min-sdk-version","29","--target-sdk-version","35","-o",unsigned],timeout=60)
    lib=root/"libblackarmvulkan.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackarmvulkan.so",
           "-I"+str(root),HERE/"arm_vulkan_probe.c","-lvulkan","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,183),
         "jni_shared_elf_identity")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/arm64-v8a/libblackarmvulkan.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic ARM App Vulkan"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/arm64-v8a/libblackarmvulkan.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":183,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_translated_arm64_vulkan",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "translatedArm64VulkanAppCpuVerified":False,"translatedArm64VulkanReadbackVerified":False,"translatedArm64VulkanCallerVerified":False,
            "windowPresentationVerified":False,"nativeArmGuestBootVerified":False,"translationPerformanceVerified":False,
            "gameRendererTested":False,"rawThreadIdsRetained":False,"rawProcessIdsRetained":False,
            "translationAdvertisementVerified":False,"arm64InstallAttempted":False,"installedArm64AbiSelected":False,"appResultObserved":False,"probeCompleted":False,"drawSourceBlobs":n.SOURCE_BLOBS,"rawPixelsRetained":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-arm-app-vulkan-") as tmp:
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
            stage="synthetic_arm_app_vulkan_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_arm_app_vulkan",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_arm_app_vulkan","-port",serial.split("-")[1],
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
                stage="arm_app_vulkan_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["translatedArm64VulkanAppCpuVerified"]=app["cpuVerified"] and cpu_pass(app)
                need(full_pass(app,code),"arm_app_vulkan_oracle_failed")
                report["translatedArm64VulkanReadbackVerified"]=True
                report["translatedArm64VulkanCallerVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="arm64_app_offscreen_vulkan_via_translation_verified"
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
        raise SystemExit("usage: arm_vulkan_probe.py REPORT.json | --self-test")
