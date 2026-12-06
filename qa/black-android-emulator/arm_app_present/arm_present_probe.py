#!/usr/bin/env python3
"""One isolated translated ARM64-only app WSI trial; bounded safe evidence."""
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
sys.path.insert(0,str(HERE.parent/"app_native"))
sys.path.insert(0,str(HERE.parent/"surface_lifecycle"))
import native_probe as n
import sdk_gate
w=n.w

PACKAGE="org.blacklab.armpresentprobe"
COMPONENT=PACKAGE+"/.ArmPresentProbe"
NOT_CALLED=-2147483648
APP_FLAGS=("appUidVerified","process64Bit","libraryLoaded","stableInitialSurface","sameSurfaceBothFrames","javaCallerRetained")
APP_FIELDS=set(APP_FLAGS)|{"boundary","outcome","primaryAbi","kernelArch","viewWidth","viewHeight",
                          "initialSurfaceChanges","nativeInit","frames"}
INIT_FLAGS=("ready","nativeUidMatches","nativePidMatches","nativeTidMatches","windowOwned","graphicsPresentQueue","fifo")
INIT_FIELDS=set(INIT_FLAGS)|{"stage","vkResult","nativeMachine","pointerBytes","windowWidth","windowHeight",
                            "extentWidth","extentHeight","apiVersion","format","colorSpace","compositeAlpha","imageCount"}
INIT_STAGES=set("""identity native_window window_extent instance android_surface physical_count physical_devices
queue_surface_support graphics_present_queue surface_capabilities surface_transform surface_extent format_count formats
rgba_format present_mode_count present_modes fifo composite_alpha image_count device swapchain swapchain_image_count
swapchain_images render_pass image_view framebuffer command_pool commands acquire_semaphore render_semaphore
submit_fence ready""".split())
FRAME_FLAGS=("commandsRecorded","presentPathComplete","displayVerified","stableSurface")
RESULT_CODES=("vkResult","acquireResult","submitResult","presentResult","perSwapchainResult","submitFenceResult")
FRAME_FIELDS=set(FRAME_FLAGS)|set(RESULT_CODES)|{"frame","stage","imageIndex","displaySamples","displayMatchPoints",
                                                "otherPalettePoints","postNativeReturnToObservedMs"}
FRAME_STAGES=set("frame_admission acquire image_index begin_commands end_commands submit present per_swapchain_present submit_fence complete".split())
BOUNDARIES=set("identity library_load initial_surface native_init first_present first_display second_present second_display complete".split())
OUTCOMES=set("identity_rejected library_unverified surface_unverified swapchain_unverified present_unverified display_unverified linkage_error runtime_error pass".split())

def need(ok,reason):
    if not ok:
        raise w.Blocked(reason)

def init_pass(v,r):
    return (v is not None and all(v[k] is True for k in INIT_FLAGS) and v["stage"]=="ready"
            and v["vkResult"]==0 and v["nativeMachine"]==183 and v["pointerBytes"]==8
            and v["windowWidth"]==v["extentWidth"]==r["viewWidth"]>=96
            and v["windowHeight"]==v["extentHeight"]==r["viewHeight"]>=96
            and v["apiVersion"]>=4194304 and v["format"] in (37,44) and v["colorSpace"]==0
            and v["compositeAlpha"] in (1,8) and 2<=v["imageCount"]<=16)

def path_pass(f,v):
    return (v is not None and f["stage"]=="complete" and f["commandsRecorded"] is True
            and f["presentPathComplete"] is True and all(f[k]==0 for k in RESULT_CODES)
            and 0<=f["imageIndex"]<v["imageCount"])

def display_pass(f,v):
    return (path_pass(f,v) and f["displayVerified"] is True and f["stableSurface"] is True
            and 1<=f["displaySamples"]<=12 and f["displayMatchPoints"]==36 and f["otherPalettePoints"]==0
            and 0<=f["postNativeReturnToObservedMs"]<=60000)

def validate(r):
    need(type(r) is dict and set(r)==APP_FIELDS and all(type(r[k]) is bool for k in APP_FLAGS),"app_report_shape")
    need(r["boundary"] in BOUNDARIES and r["outcome"] in OUTCOMES
         and r["primaryAbi"] in ("x86_64","other") and r["kernelArch"] in ("x86_64","other")
         and all(n.integer(r[k],0,4096) for k in ("viewWidth","viewHeight"))
         and n.integer(r["initialSurfaceChanges"],0,128),"app_report_category")
    v=r["nativeInit"]
    if v is not None:
        need(type(v) is dict and set(v)==INIT_FIELDS and all(type(v[k]) is bool for k in INIT_FLAGS),"native_init_shape")
        need(v["stage"] in INIT_STAGES and n.integer(v["vkResult"],-2147483648,2147483647)
             and n.integer(v["nativeMachine"],0,65535) and n.integer(v["pointerBytes"],0,16)
             and all(n.integer(v[k],-1,8192) for k in ("windowWidth","windowHeight"))
             and all(n.integer(v[k],0,16384) for k in ("extentWidth","extentHeight"))
             and n.integer(v["apiVersion"],0,0xffffffff)
             and all(n.integer(v[k],-1,0x7fffffff) for k in ("format","colorSpace","compositeAlpha"))
             and n.integer(v["imageCount"],0,1024),"native_init_bounds")
        need(not v["ready"] or init_pass(v,r),"native_init_summary")
    frames=r["frames"]
    need(type(frames) is list and len(frames)<=2,"frame_count")
    need(not frames or (r["stableInitialSurface"] and init_pass(v,r)),"frames_without_admission")
    for i,f in enumerate(frames):
        need(type(f) is dict and set(f)==FRAME_FIELDS and all(type(f[k]) is bool for k in FRAME_FLAGS),"frame_report_shape")
        need(f["stage"] in FRAME_STAGES and n.integer(f["frame"],1,2) and f["frame"]==i+1
             and n.integer(f["imageIndex"],-1,15)
             and all(n.integer(f[k],-2147483648,2147483647) for k in RESULT_CODES)
             and n.integer(f["displaySamples"],0,12)
             and all(n.integer(f[k],0,36) for k in ("displayMatchPoints","otherPalettePoints"))
             and n.integer(f["postNativeReturnToObservedMs"],-1,60000),"frame_report_bounds")
        need(not f["presentPathComplete"] or path_pass(f,v),"present_summary_mismatch")
        need(not f["displayVerified"] or display_pass(f,v),"display_summary_mismatch")
        if i:
            need(display_pass(frames[0],v),"second_frame_without_first_observation")
    return r

def full_pass(r,code):
    v=r["nativeInit"]
    return (code==-1 and r["boundary"]=="complete" and r["outcome"]=="pass"
            and all(r[k] is True for k in APP_FLAGS) and r["primaryAbi"]==r["kernelArch"]=="x86_64"
            and r["initialSurfaceChanges"]>=1 and init_pass(v,r) and len(r["frames"])==2
            and all(display_pass(f,v) for f in r["frames"]))

def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=8192 and len(codes)==1 and codes[0] in ("-1","0"),
         "instrumentation_report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs))
    code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_result_code_mismatch")
    return r,code

def selected_arm64(text):
    return re.findall(r"(?m)^\s*primaryCpuAbi=(\S+)\s*$",text)==["arm64-v8a"]

def translation_admission(abi,kernel,api,abilist,bridge):
    return abi=="x86_64" and kernel=="x86_64" and api=="35" and "arm64-v8a" in abilist.split(",") and bridge=="libndk_translation.so"

def self_test():
    init={**{k:True for k in INIT_FLAGS},"stage":"ready","vkResult":0,"nativeMachine":183,"pointerBytes":8,
          "windowWidth":640,"windowHeight":900,"extentWidth":640,"extentHeight":900,
          "apiVersion":4194304,"format":37,"colorSpace":0,"compositeAlpha":1,"imageCount":3}
    frame={**{k:True for k in FRAME_FLAGS},**{k:0 for k in RESULT_CODES},"frame":1,"stage":"complete",
           "imageIndex":0,"displaySamples":2,"displayMatchPoints":36,"otherPalettePoints":0,
           "postNativeReturnToObservedMs":100}
    second=dict(frame,frame=2,imageIndex=1)
    good={**{k:True for k in APP_FLAGS},"boundary":"complete","outcome":"pass","primaryAbi":"x86_64",
          "kernelArch":"x86_64","viewWidth":640,"viewHeight":900,"initialSurfaceChanges":1,
          "nativeInit":init,"frames":[frame,second]}
    def output(r,code=-1):
        return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    value,code=parse_result(output(good));assert full_pass(value,code)
    cases=[dict(good,**{k:False}) for k in APP_FLAGS]
    cases.extend(dict(good,nativeInit=dict(init,**change)) for change in (
        {"nativeUidMatches":False},{"nativePidMatches":False},{"nativeTidMatches":False},{"windowOwned":False},{"nativeMachine":62},
        {"graphicsPresentQueue":False},{"extentHeight":901},{"fifo":False},{"format":0},{"imageCount":1}))
    cases.extend(dict(good,frames=[frame,dict(second,**change)]) for change in (
        {"frame":1},{"imageIndex":3},{"acquireResult":2},{"submitResult":-4},{"presentResult":1000001003},
        {"perSwapchainResult":-1000001004},{"submitFenceResult":2},{"commandsRecorded":False},
        {"displaySamples":0},{"displayMatchPoints":35},{"otherPalettePoints":1},{"stableSurface":False},
        {"postNativeReturnToObservedMs":-1},{"presentPathComplete":False}))
    cases.extend((dict(good,frames=[frame]),dict(good,frames=[dict(frame,displayVerified=False),second]),
                  dict(good,primaryAbi="other")))
    rejected=0
    for changed in cases:
        try:
            r,code=parse_result(output(changed))
        except w.Blocked:
            rejected+=1
        else:
            assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)+output(good),
                output(good).replace('"imageCount": 3','"imageCount": 3, "imageCount": 3')):
        try:
            parse_result(bad)
        except w.Blocked:
            rejected+=1
        else:
            raise AssertionError("malformed report accepted")
    partial=dict(good,boundary="second_display",outcome="display_unverified",sameSurfaceBothFrames=False,
                 frames=[frame,dict(second,displayVerified=False,stableSurface=False,displayMatchPoints=0,
                                   otherPalettePoints=36,postNativeReturnToObservedMs=-1)])
    r,code=parse_result(output(partial,0))
    assert path_pass(r["frames"][1],init) and display_pass(r["frames"][0],init) and not full_pass(r,code)
    admitted=("x86_64","x86_64","35","x86_64,arm64-v8a","libndk_translation.so")
    assert translation_admission(*admitted)
    for i,bad in enumerate(("arm64-v8a","aarch64","34","x86_64","0")):
        changed=list(admitted);changed[i]=bad
        assert not translation_admission(*changed);rejected+=1
    assert selected_arm64("    primaryCpuAbi=arm64-v8a\n    secondaryCpuAbi=null\n")
    for bad in ("","primaryCpuAbi=x86_64\n","primaryCpuAbi=arm64-v8a\nprimaryCpuAbi=arm64-v8a\n"):
        assert not selected_arm64(bad);rejected+=1
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
                      "presentWithoutDisplayNotPromoted":True,"arm64MachineAndCallerRequired":True,
                      "x86GuestAndBridgeAdvertisementRequired":True,"arm64PackageSelectionRequired":True}))

def ndk_inventory(sdk):
    root=sdk/"ndk"/w.NDK
    compiler=root/"toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang"
    if not root.exists() and not root.is_symlink():
        return {"state":"absent","revisionMatches":False,"compilerExecutable":False}
    revision=False
    try:
        revision=bool(re.search(r"(?m)^\s*Pkg\.Revision\s*=\s*"+re.escape(w.NDK)+r"\s*$",
                               (root/"source.properties").read_text()))
    except OSError:
        pass
    executable=(root.is_dir() and root.resolve().is_relative_to(sdk.resolve())
                and compiler.is_file() and compiler.resolve().is_relative_to(root.resolve())
                and os.access(compiler,os.X_OK))
    return {"state":"present" if revision and executable else "incomplete",
            "revisionMatches":revision,"compilerExecutable":executable}

def prepare_ndk(sdk,report):
    report["before"]=ndk_inventory(sdk)
    report["install"]=None
    report["after"]=None
    if report["before"]["state"]=="incomplete":
        return False
    if report["before"]["state"]=="absent":
        report["install"]=sdk_gate.install_absent(sdk,"ndk;"+w.NDK)
        report["after"]=ndk_inventory(sdk)
        return report["install"]["exitCode"]==0 and report["after"]["state"]=="present"
    return True

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"ArmPresentActivity.java",HERE/"ArmPresentProbe.java"],timeout=60)
    w.run(["jar","--create","--file",jar,"-C",classes,"."],timeout=30)
    w.run([tools/"d8","--lib",android,"--min-api","29","--output",dex,jar],timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1,"dex_output")
    w.run([tools/"aapt2","link","--manifest",HERE/"AndroidManifest.xml","-I",android,
           "--min-sdk-version","29","--target-sdk-version","35","-o",unsigned],timeout=60)
    lib=root/"libblackarmpresent.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackarmpresent.so",
           HERE/"arm_present_probe.c","-lvulkan","-landroid","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,183),
         "jni_shared_elf_identity")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/arm64-v8a/libblackarmpresent.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic ARM Vulkan Present"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/arm64-v8a/libblackarmpresent.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":183,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_translated_arm64_vulkan_swapchain",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "swapchainReady":False,"presentPathFrames":0,"composedFrames":0,
            "activityRecreationAttempted":False,"presentResourceTeardownVerified":False,
            "appResultObserved":False,"probeCompleted":False,"translationAdvertisementVerified":False,
            "arm64InstallAttempted":False,"installedArm64AbiSelected":False,"translatedArm64VulkanPresentationVerified":False,
            "nativeArmGuestBootVerified":False,"translationPerformanceVerified":False,"gameRendererTested":False,
            "rawProcessIdsRetained":False,"rawThreadIdsRetained":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-arm-present-") as tmp:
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
            stage="synthetic_arm_present_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_arm_present",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_arm_present","-port",serial.split("-")[1],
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
                stage="swapchain_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                v=app["nativeInit"]
                report["swapchainReady"]=init_pass(v,app)
                report["presentPathFrames"]=sum(path_pass(f,v) for f in app["frames"])
                report["composedFrames"]=sum(display_pass(f,v) for f in app["frames"])
                need(full_pass(app,code),"swapchain_presentation_oracle_failed")
                report["vulkanPresentationVerified"]=True
                report["translatedArm64VulkanPresentationVerified"]=True
                report["probeCompleted"]=True
                report["outcome"]="arm64_app_vulkan_swapchain_composed_frames_via_translation_verified"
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
        raise SystemExit("usage: arm_present_probe.py REPORT.json | --self-test")
