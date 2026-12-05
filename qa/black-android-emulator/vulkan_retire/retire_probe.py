#!/usr/bin/env python3
"""Two admitted WSI generations; explicit present fences or stop before swapchain."""
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import struct
import subprocess
import sys
import tempfile
import zipfile

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent/"vulkan_present"))
import present_probe as prior
n=prior.n
w=prior.w
sdk_gate=prior.sdk_gate
prepare_ndk=prior.prepare_ndk
need=prior.need

PACKAGE="org.blacklab.retireprobe"
COMPONENT=PACKAGE+"/.PresentProbe"
APP_FLAGS=("appUidVerified","process64Bit","libraryLoaded","recreateRequested","oldActivityRetired",
           "oldActivityDestroyed","oldSurfaceDestroyed","newActivityDistinct","newSurfaceDistinct","newViewDistinct")
APP_FIELDS=set(APP_FLAGS)|{"boundary","outcome","primaryAbi","kernelArch","activityCreations","generations"}
GEN_FIELDS={"generation","viewWidth","viewHeight","surfaceChanges","nativeInit","frame","retirement"}
CAP_FLAGS=("instanceExtensionsObserved","surfaceCapabilities2","surfaceMaintenanceExt","deviceExtensionsObserved",
           "swapchainExt","swapchainMaintenanceExt","featureObserved","featureSupported","featureEnabled")
INIT_FIELDS=prior.INIT_FIELDS|set(CAP_FLAGS)|{"generation","loaderApiVersion"}
INIT_STAGES=prior.INIT_STAGES|set("""loader_version instance_extension_count instance_extensions
instance_maintenance_extensions physical_api_version device_extension_count device_extensions
device_maintenance_extension maintenance_feature present_fence""".split())
FRAME_FIELDS=prior.FRAME_FIELDS|{"presentFenceResult"}
RETIRE_FLAGS=("destroyCallsReturned","windowReferenceReleased","retired")
RETIRE_FIELDS=set(RETIRE_FLAGS)|{"generation","stage","submitFenceStatus","presentFenceStatus"}
BOUNDARIES=set("identity library_load initial_surface generation_init generation_present generation_display generation_retire recreate second_surface complete".split())
OUTCOMES=set("identity_rejected library_unverified surface_unverified maintenance_or_swapchain_unverified present_unverified display_unverified retirement_unverified recreation_unverified linkage_error runtime_error pass".split())

def init_pass(g):
    v=g["nativeInit"]
    return (v is not None and v["generation"]==g["generation"] and all(v[k] is True for k in CAP_FLAGS)
            and v["loaderApiVersion"]>=4198400 and v["apiVersion"]>=4198400
            and prior.init_pass(v,g))

def frame_pass(g):
    f=g["frame"]
    return (init_pass(g) and f is not None and f["frame"]==g["generation"]
            and f["presentFenceResult"]==0 and prior.path_pass(f,g["nativeInit"]))

def display_pass(g):
    return frame_pass(g) and prior.display_pass(g["frame"],g["nativeInit"])

def retired_pass(g):
    t=g["retirement"]
    return (display_pass(g) and t is not None and t["generation"]==g["generation"]
            and t["stage"]=="retired" and t["submitFenceStatus"]==t["presentFenceStatus"]==0
            and all(t[k] is True for k in RETIRE_FLAGS))

def validate_init(v,g):
    need(type(v) is dict and set(v)==INIT_FIELDS and
         all(type(v[k]) is bool for k in (*prior.INIT_FLAGS,*CAP_FLAGS)),"init_shape")
    need(v["stage"] in INIT_STAGES and n.integer(v["generation"],1,2) and v["generation"]==g["generation"]
         and n.integer(v["loaderApiVersion"],0,0xffffffff)
         and n.integer(v["vkResult"],-2147483648,2147483647)
         and n.integer(v["nativeMachine"],0,65535) and n.integer(v["pointerBytes"],0,16)
         and all(n.integer(v[k],-1,8192) for k in ("windowWidth","windowHeight"))
         and all(n.integer(v[k],0,16384) for k in ("extentWidth","extentHeight"))
         and n.integer(v["apiVersion"],0,0xffffffff)
         and all(n.integer(v[k],-1,0x7fffffff) for k in ("format","colorSpace","compositeAlpha"))
         and n.integer(v["imageCount"],0,1024),"init_bounds")
    need(not(v["surfaceCapabilities2"] or v["surfaceMaintenanceExt"]) or v["instanceExtensionsObserved"],"instance_observation")
    need(not(v["swapchainExt"] or v["swapchainMaintenanceExt"]) or v["deviceExtensionsObserved"],"device_observation")
    need(not v["featureObserved"] or (v["deviceExtensionsObserved"] and v["swapchainMaintenanceExt"] and v["swapchainExt"]),"feature_observation")
    need(not v["featureSupported"] or v["featureObserved"],"feature_support")
    need(not v["featureEnabled"] or v["featureSupported"],"feature_enable")
    need(not v["ready"] or init_pass(g),"init_summary")

def validate_frame(f,g):
    need(type(f) is dict and set(f)==FRAME_FIELDS and all(type(f[k]) is bool for k in prior.FRAME_FLAGS),"frame_shape")
    need(f["stage"] in prior.FRAME_STAGES|{"present_fence"} and n.integer(f["frame"],1,2)
         and f["frame"]==g["generation"] and n.integer(f["imageIndex"],-1,15)
         and all(n.integer(f[k],-2147483648,2147483647) for k in (*prior.RESULT_CODES,"presentFenceResult"))
         and n.integer(f["displaySamples"],0,12)
         and all(n.integer(f[k],0,36) for k in ("displayMatchPoints","otherPalettePoints"))
         and n.integer(f["postNativeReturnToObservedMs"],-1,60000),"frame_bounds")
    need(not f["presentPathComplete"] or frame_pass(g),"frame_summary")
    need(not f["displayVerified"] or display_pass(g),"display_summary")

def validate(r):
    need(type(r) is dict and set(r)==APP_FIELDS and all(type(r[k]) is bool for k in APP_FLAGS),"app_shape")
    need(r["boundary"] in BOUNDARIES and r["outcome"] in OUTCOMES and r["primaryAbi"] in ("x86_64","other")
         and r["kernelArch"] in ("x86_64","other") and n.integer(r["activityCreations"],0,32),"app_bounds")
    gs=r["generations"]
    need(type(gs) is list and len(gs)<=2,"generation_count")
    for i,g in enumerate(gs):
        need(type(g) is dict and set(g)==GEN_FIELDS and n.integer(g["generation"],1,2)
             and g["generation"]==i+1 and all(n.integer(g[k],96,4096) for k in ("viewWidth","viewHeight"))
             and n.integer(g["surfaceChanges"],1,128),"generation_shape")
        v,f,t=g["nativeInit"],g["frame"],g["retirement"]
        if v is not None: validate_init(v,g)
        if f is not None:
            need(init_pass(g),"frame_without_feature_admission")
            validate_frame(f,g)
        if t is not None:
            need(display_pass(g),"retirement_without_both_fences_and_display")
            need(type(t) is dict and set(t)==RETIRE_FIELDS and all(type(t[k]) is bool for k in RETIRE_FLAGS)
                 and n.integer(t["generation"],1,2) and t["generation"]==i+1
                 and t["stage"] in ("retire_admission","submit_status","present_status","retired")
                 and all(n.integer(t[k],-2147483648,2147483647) for k in ("submitFenceStatus","presentFenceStatus")),
                 "retirement_shape")
            need(not any(t[k] for k in RETIRE_FLAGS) or retired_pass(g),"retirement_summary")
        if i:
            need(retired_pass(gs[0]) and all(r[k] is True for k in APP_FLAGS[3:]) and r["activityCreations"]==2,
                 "second_generation_without_retirement")
    if r["recreateRequested"]:
        need(bool(gs) and retired_pass(gs[0]),"recreation_without_retirement")
    return r

def full_pass(r,code):
    return (code==-1 and r["boundary"]=="complete" and r["outcome"]=="pass"
            and all(r[k] is True for k in APP_FLAGS) and r["primaryAbi"]==r["kernelArch"]=="x86_64"
            and r["activityCreations"]==2 and len(r["generations"])==2 and all(retired_pass(g) for g in r["generations"]))

def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=12000 and len(codes)==1 and codes[0] in ("-1","0"),"report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_code_mismatch")
    return r,code

def self_test():
    init={**{k:True for k in (*prior.INIT_FLAGS,*CAP_FLAGS)},"stage":"ready","vkResult":0,
          "generation":1,"loaderApiVersion":4198400,"nativeMachine":62,"pointerBytes":8,
          "windowWidth":640,"windowHeight":900,"extentWidth":640,"extentHeight":900,
          "apiVersion":4206592,"format":37,"colorSpace":0,"compositeAlpha":1,"imageCount":3}
    frame={**{k:True for k in prior.FRAME_FLAGS},**{k:0 for k in (*prior.RESULT_CODES,"presentFenceResult")},
           "frame":1,"stage":"complete","imageIndex":0,"displaySamples":1,"displayMatchPoints":36,
           "otherPalettePoints":0,"postNativeReturnToObservedMs":100}
    retired={**{k:True for k in RETIRE_FLAGS},"generation":1,"stage":"retired","submitFenceStatus":0,"presentFenceStatus":0}
    g={"generation":1,"viewWidth":640,"viewHeight":900,"surfaceChanges":1,"nativeInit":init,"frame":frame,"retirement":retired}
    second=dict(g,generation=2,nativeInit=dict(init,generation=2),frame=dict(frame,frame=2),retirement=dict(retired,generation=2))
    good={**{k:True for k in APP_FLAGS},"boundary":"complete","outcome":"pass","primaryAbi":"x86_64",
          "kernelArch":"x86_64","activityCreations":2,"generations":[g,second]}
    def output(r,code=-1):
        return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    value,code=parse_result(output(good));assert full_pass(value,code)
    cases=[dict(good,**{k:False}) for k in APP_FLAGS]
    cases.extend(dict(good,generations=[g,dict(second,nativeInit=dict(second["nativeInit"],**{k:False}))]) for k in CAP_FLAGS)
    cases.extend(dict(good,generations=[g,dict(second,frame=dict(second["frame"],**change))]) for change in (
        {"presentFenceResult":2},{"submitFenceResult":2},{"presentResult":-4},{"displayMatchPoints":35},
        {"otherPalettePoints":1},{"frame":1}))
    cases.extend(dict(good,generations=[g,dict(second,retirement=dict(second["retirement"],**change))]) for change in (
        {"presentFenceStatus":1},{"submitFenceStatus":1},{"destroyCallsReturned":False},
        {"windowReferenceReleased":False},{"retired":False},{"generation":1}))
    cases.extend((dict(good,generations=[g]),dict(good,generations=[dict(g,retirement=None),second]),
                  dict(good,generations=[g,dict(second,retirement=None)]),dict(good,activityCreations=3)))
    rejected=0
    for changed in cases:
        try: r,code=parse_result(output(changed))
        except w.Blocked: rejected+=1
        else:
            assert not full_pass(r,code);rejected+=1
    for malformed in (output(good,0),output(good)+output(good),
                      output(good).replace('"activityCreations": 2','"activityCreations": 2, "activityCreations": 2')):
        try: parse_result(malformed)
        except w.Blocked: rejected+=1
        else: raise AssertionError("malformed report accepted")
    partial=dict(good,**{k:False for k in APP_FLAGS[3:]},activityCreations=1,
                 boundary="generation_init",outcome="maintenance_or_swapchain_unverified",
                 generations=[dict(g,nativeInit=dict(init,ready=False,stage="instance_maintenance_extensions",
                     vkResult=-3,surfaceMaintenanceExt=False,deviceExtensionsObserved=False,swapchainExt=False,
                     swapchainMaintenanceExt=False,featureObserved=False,featureSupported=False,featureEnabled=False,
                     imageCount=0),frame=None,retirement=None)])
    value,code=parse_result(output(partial,0))
    assert not full_pass(value,code) and not init_pass(value["generations"][0])
    pending=dict(good,**{k:False for k in APP_FLAGS[3:]},activityCreations=1,boundary="generation_present",
                 outcome="present_unverified",generations=[dict(g,frame=dict(frame,stage="present_fence",
                   vkResult=2,presentFenceResult=2,presentPathComplete=False,displayVerified=False,
                   stableSurface=False,displaySamples=0,displayMatchPoints=0,postNativeReturnToObservedMs=-1),retirement=None)])
    value,code=parse_result(output(pending,0))
    assert not full_pass(value,code) and not retired_pass(value["generations"][0])
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
                      "unsupportedFeatureNotPromoted":True,"unresolvedPresentNotRetired":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"PresentActivity.java",HERE/"PresentProbe.java"],timeout=60)
    w.run(["jar","--create","--file",jar,"-C",classes,"."],timeout=30)
    w.run([tools/"d8","--lib",android,"--min-api","29","--output",dex,jar],timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1,"dex_output")
    w.run([tools/"aapt2","link","--manifest",HERE/"AndroidManifest.xml","-I",android,
           "--min-sdk-version","29","--target-sdk-version","35","-o",unsigned],timeout=60)
    lib=root/"libblackretire.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/x86_64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackretire.so",
           HERE/"retire_probe.c","-lvulkan","-landroid","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,62),
         "jni_shared_elf_identity")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/x86_64/libblackretire.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Vulkan Retirement"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/x86_64/libblackretire.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":62,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_vulkan_present_retirement",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "admittedGenerations":0,"presentPathFrames":0,"composedFrames":0,"retiredGenerations":0,
            "activityRecreationAttempted":False,"freshSurfaceVerified":False,"presentResourceTeardownVerified":False,
            "swapchainRecreationVerified":False,"maintenanceFeatureEnabled":False,
            "appResultObserved":False,"probeCompleted":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-retire-") as tmp:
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
            stage="synthetic_retirement_build"
            apk,report["packageIdentity"]=build_apk(sdk,root/"build")
            report["syntheticApkBuilt"]=True
            stage="adb_isolation"
            w.run(["adb","start-server"])
            need(not any(l.strip() for l in w.run(["adb","devices"]).stdout.splitlines()[1:]),
                 "unexpected_existing_adb_devices")
            env=dict(os.environ,ANDROID_AVD_HOME=str(root/"avds"))
            Path(env["ANDROID_AVD_HOME"]).mkdir()
            serial=w.SERIALS["a"]; proc=None
            try:
                stage="create_single_avd"
                w.run(["avdmanager","create","avd","--force","--name","black_retire",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_retire","-port",serial.split("-")[1],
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
                stage="install_synthetic_retirement_app"
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticApkInstalled"]=True
                stage="retirement_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=230,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                gs=app["generations"]
                report["admittedGenerations"]=sum(init_pass(g) for g in gs)
                report["maintenanceFeatureEnabled"]=any(g["nativeInit"] is not None and g["nativeInit"]["featureEnabled"] for g in gs)
                report["presentPathFrames"]=sum(frame_pass(g) for g in gs)
                report["composedFrames"]=sum(display_pass(g) for g in gs)
                report["retiredGenerations"]=sum(retired_pass(g) for g in gs)
                report["activityRecreationAttempted"]=app["recreateRequested"]
                report["freshSurfaceVerified"]=all(app[k] is True for k in APP_FLAGS[3:]) and app["activityCreations"]==2
                need(full_pass(app,code),"present_retirement_oracle_failed")
                report["presentResourceTeardownVerified"]=True
                report["swapchainRecreationVerified"]=True
                report["vulkanPresentationVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="explicit_present_fence_retirement_and_recreation_verified"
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
        raise SystemExit("usage: retire_probe.py REPORT.json | --self-test")
