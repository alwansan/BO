#!/usr/bin/env python3
"""Single owned Android app-process native CPU/Vulkan oracle; no network probe."""
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import zipfile

HERE=Path(__file__).resolve().parent
VULKAN=HERE.parent/"vulkan"
sys.path.insert(0,str(HERE.parent/"network"))
import direct_wlan as w

PACKAGE="org.blacklab.nativeprobe"
COMPONENT=PACKAGE+"/.NativeProbe"
BUILD_TOOLS="35.0.0"
ABIS={"x86_64":("x86_64",62,"x86_64-linux-android29-clang"),
      "arm64-v8a":("aarch64",183,"aarch64-linux-android29-clang")}
SOURCE_BLOBS={"triangle.c":"841f3a06eb50f3078dbb9a27ef656dad5ecda853",
              "triangle.vert":"ee6204683c6b35830330049f6c28f1fbaa7f34e5",
              "triangle.frag":"050cead4de398ec67c22516722e6498de2668942"}
APP_FLAGS=("appUidVerified","process64Bit","libraryLoaded","nativeUidMatches",
           "nativePidMatches","cpuVerified")
APP_FIELDS=set(APP_FLAGS)|{"boundary","outcome","primaryAbi","kernelArch","nativeMachine",
                            "pointerBytes","cpuIterations","cpuHostChecksum","cpuGuestChecksum","draws"}
BOUNDARIES={"identity","library_load","jni_cpu","vulkan_host","vulkan_guest","complete"}
OUTCOMES={"identity_or_abi_rejected","cpu_mismatch","vulkan_mismatch","linkage_error","runtime_error","pass"}
DRAW_FLAGS=("centerMatches","cornersClear","drawReadbackVerified","unresolvedSubmit")
DRAW_FIELDS=set(DRAW_FLAGS)|{"role","stage","returnCode","vkResult","apiVersion","width","height",
                            "trianglePixels","clearPixels","otherPixels"}

def need(ok,reason):
    if not ok:
        raise w.Blocked(reason)

def blob_id(data):
    return hashlib.sha1(("blob %d\0"%len(data)).encode("ascii")+data).hexdigest()

def pinned_sources():
    sources={name:(VULKAN/name).read_bytes() for name in SOURCE_BLOBS}
    need(all(blob_id(data)==SOURCE_BLOBS[name] for name,data in sources.items()),"draw_source_pin_mismatch")
    return sources

def adapted_triangle(source):
    text=source.decode("utf-8")
    entry=('int main(int argc,char **argv) {\n'
           '    if (argc!=2 || (strcmp(argv[1],"host") && strcmp(argv[1],"guest"))) return 2;\n'
           '    const int host=!strcmp(argv[1],"host");')
    need(text.count(entry)==1,"draw_entry_adapter_mismatch")
    text=text.replace(entry,"static int draw_triangle(int host, draw_report *out) {")
    start_marker='    printf("{\\"role\\":'
    end_marker="    fflush(stdout);\n"
    need(text.count(start_marker)==1 and text.count(end_marker)==1,"draw_output_adapter_mismatch")
    start=text.index(start_marker); end=text.index(end_marker,start)+len(end_marker)
    text=text[:start]+"""    *out=(draw_report){
        .stage=stage,.vk_result=(int)result,.api_version=api_version,
        .width=W,.height=H,.colored=colored,.clear=clear,.other=other,
        .center=center_ok,.corners=corners_ok,.verified=ok,.submitted=submitted
    };
"""+text[end:]
    need("argv[" not in text and "int main(" not in text and "printf(" not in text
         and text.count("vkCmdDraw(cmd,3,1,0,0)")==1 and text.count("if(submitted) return 1;")==1,
         "draw_adapter_invariant")
    return text

def cpu_checksum(seed):
    x=seed
    for _ in range(4096):
        x^=(x<<13)&0xffffffff
        x^=x>>17
        x^=(x<<5)&0xffffffff
    return x

CHECKSUMS=(cpu_checksum(0x12345678),cpu_checksum(0x87654321))

def draw_stages():
    source=pinned_sources()["triangle.c"].decode("utf-8")
    return set(re.findall(r'(?:TRY|NEED)\("([a-z_]+)"',source))|{"init","pixel_oracle_pass"}

def strict_pairs(pairs):
    d={}
    for key,value in pairs:
        need(key not in d,"duplicate_report_key")
        d[key]=value
    return d

def integer(value,lo,hi):
    return type(value) is int and lo<=value<=hi

def cpu_pass(r,abi):
    if abi not in ABIS:
        return False
    kernel,machine,_=ABIS[abi]
    return (all(r[k] is True for k in APP_FLAGS if k!="cpuVerified")
            and r["primaryAbi"]==abi and r["kernelArch"]==kernel
            and r["nativeMachine"]==machine and r["pointerBytes"]==8
            and r["cpuIterations"]==4096
            and (r["cpuHostChecksum"],r["cpuGuestChecksum"])==CHECKSUMS)

def draw_pass(d):
    return (d["returnCode"]==0 and d["stage"]=="pixel_oracle_pass" and d["vkResult"]==0
            and d["apiVersion"]>=4194304 and d["width"]==d["height"]==32
            and 260<=d["trianglePixels"]<=310 and d["trianglePixels"]+d["clearPixels"]==1024
            and d["otherPixels"]==0 and all(d[k] is True for k in DRAW_FLAGS[:3])
            and d["unresolvedSubmit"] is False)

def validate(r):
    need(type(r) is dict and set(r)==APP_FIELDS,"app_report_shape")
    need(all(type(r[k]) is bool for k in APP_FLAGS),"app_flag_type")
    need(r["boundary"] in BOUNDARIES and r["outcome"] in OUTCOMES
         and r["primaryAbi"] in (*ABIS,"other")
         and r["kernelArch"] in ("x86_64","aarch64","other"),"app_report_category")
    need(integer(r["nativeMachine"],0,65535) and integer(r["pointerBytes"],0,16)
         and integer(r["cpuIterations"],0,4096)
         and all(integer(r[k],0,0xffffffff) for k in ("cpuHostChecksum","cpuGuestChecksum")),
         "app_cpu_bounds")
    need(type(r["draws"]) is list and len(r["draws"])<=2,"draw_count")
    stages=draw_stages()
    for i,d in enumerate(r["draws"]):
        need(type(d) is dict and set(d)==DRAW_FIELDS,"draw_report_shape")
        need(d["role"]==("host","guest")[i] and d["stage"] in stages
             and all(type(d[k]) is bool for k in DRAW_FLAGS),"draw_report_category")
        need(integer(d["returnCode"],0,2) and integer(d["vkResult"],-2147483648,2147483647)
             and integer(d["apiVersion"],0,0xffffffff) and d["width"]==d["height"]==32
             and type(d["width"]) is int and type(d["height"]) is int
             and all(integer(d[k],0,1024) for k in ("trianglePixels","clearPixels","otherPixels"))
             and sum(d[k] for k in ("trianglePixels","clearPixels","otherPixels"))<=1024,
             "draw_report_bounds")
        if i:
            need(draw_pass(r["draws"][0]),"second_draw_after_failed_first")
    need(r["cpuVerified"]==cpu_pass(r,r["primaryAbi"]),"cpu_summary_mismatch")
    need(not r["draws"] or r["cpuVerified"],"draw_without_cpu_admission")
    return r

def full_pass(r,code,abi):
    return (code==-1 and r["outcome"]=="pass" and r["boundary"]=="complete"
            and r["cpuVerified"] and cpu_pass(r,abi) and len(r["draws"])==2
            and all(draw_pass(d) for d in r["draws"]))

def parse_result(output):
    items=re.findall(r"(?m)^INSTRUMENTATION_RESULT: reportJson=(\{[^\r\n]*\})\r?$",output)
    codes=re.findall(r"(?m)^INSTRUMENTATION_CODE: (-?\d+)\r?$",output)
    need(len(items)==1 and len(items[0])<=8192 and len(codes)==1 and codes[0] in ("-1","0"),
         "instrumentation_report_missing_or_ambiguous")
    r=validate(json.loads(items[0],object_pairs_hook=strict_pairs))
    code=int(codes[0])
    need((code==-1)==(r["outcome"]=="pass"),"instrumentation_result_code_mismatch")
    return r,code

def self_test():
    sources=pinned_sources()
    adapted_triangle(sources["triangle.c"])
    assert CHECKSUMS==(4142101520,2425424578)
    d={"role":"host","stage":"pixel_oracle_pass","returnCode":0,"vkResult":0,"apiVersion":4194304,
       "width":32,"height":32,"trianglePixels":288,"clearPixels":736,"otherPixels":0,
       "centerMatches":True,"cornersClear":True,"drawReadbackVerified":True,"unresolvedSubmit":False}
    good={"boundary":"complete","outcome":"pass","primaryAbi":"x86_64","kernelArch":"x86_64",
          "nativeMachine":62,"pointerBytes":8,"cpuIterations":4096,"cpuHostChecksum":CHECKSUMS[0],
          "cpuGuestChecksum":CHECKSUMS[1],"draws":[d,dict(d,role="guest")],
          **{k:True for k in APP_FLAGS}}
    def output(r,code=-1):
        return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    report,code=parse_result(output(good))
    assert full_pass(report,code,"x86_64") and not full_pass(report,code,"arm64-v8a")
    arm=dict(good,primaryAbi="arm64-v8a",kernelArch="aarch64",nativeMachine=183)
    report,code=parse_result(output(arm))
    assert full_pass(report,code,"arm64-v8a") and not full_pass(report,code,"x86_64")
    rejected=0
    for changed in (dict(good,appUidVerified=False),dict(good,nativePidMatches=False),
                    dict(good,process64Bit=False),dict(good,nativeMachine=183),
                    dict(good,cpuHostChecksum=0),dict(good,cpuIterations=0),
                    dict(good,draws=[dict(d,otherPixels=1),dict(d,role="guest")]),
                    dict(good,draws=[dict(d,unresolvedSubmit=True),dict(d,role="guest")]),
                    dict(good,draws=[d]),dict(good,draws=[d,dict(d,role="guest",cornersClear=False)]),
                    dict(good,draws=[d,dict(d,role="guest",vkResult=-1)]),
                    dict(good,draws=[d,dict(d,role="guest",trianglePixels=259,clearPixels=765)]),
                    dict(good,draws=[d,dict(d,role="guest",centerMatches=1)]),
                    dict(good,draws=[d,dict(d,role="guest",stage="raw_string")])):
        try:
            r,code=parse_result(output(changed))
        except w.Blocked:
            rejected+=1
        else:
            assert not full_pass(r,code,"x86_64")
            rejected+=1
    for bad in (output(good,0),output(good)+output(good),
                output(good).replace('"nativeMachine": 62','"nativeMachine": 62, "nativeMachine": 62')):
        try:
            parse_result(bad)
        except w.Blocked:
            rejected+=1
        else:
            raise AssertionError("malformed instrumentation result accepted")
    # A genuine partial result is retained, not promoted to full success.
    partial=dict(good,boundary="vulkan_guest",outcome="vulkan_mismatch",
                 draws=[d,dict(d,role="guest",returnCode=1,stage="fence_wait",vkResult=2,
                               trianglePixels=0,clearPixels=0,centerMatches=False,cornersClear=False,
                               drawReadbackVerified=False,unresolvedSubmit=True)])
    report,code=parse_result(output(partial,0))
    assert cpu_pass(report,"x86_64") and draw_pass(report["draws"][0]) and not full_pass(report,code,"x86_64")
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
                      "partialResultNotPromoted":True,"sourcePinsVerified":True}))

def build_packages(sdk,root):
    sources=pinned_sources()
    root.mkdir()
    ndk=sdk/"ndk"/w.NDK
    tools=sdk/"build-tools"/BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    llvm=ndk/"toolchains/llvm/prebuilt/linux-x86_64/bin"
    glslc=ndk/"shader-tools/linux-x86_64/glslc"
    (root/"triangle_for_jni.inc").write_text(adapted_triangle(sources["triangle.c"]))
    with (root/"shader_words.h").open("w") as f:
        f.write("#include <stdint.h>\n")
        for label,name in (("vertex_words","triangle.vert"),("fragment_words","triangle.frag")):
            spv=root/(name+".spv")
            w.run([glslc,"--target-env=vulkan1.0",VULKAN/name,"-o",spv],timeout=45)
            data=spv.read_bytes()
            need(len(data)>=20 and len(data)%4==0 and data[:4]==b"\x03\x02\x23\x07","shader_binary")
            words=struct.unpack("<"+"I"*(len(data)//4),data)
            f.write("static const uint32_t "+label+"[]={"+",".join(hex(x) for x in words)+"};\n")
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar=root/"classes.jar"
    w.run(["javac","--release","8","-classpath",android,"-d",classes,HERE/"NativeProbe.java"],timeout=60)
    w.run(["jar","--create","--file",jar,"-C",classes,"."],timeout=30)
    w.run([tools/"d8","--lib",android,"--min-api","29","--output",dex,jar],timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1,"dex_output")
    key=root/"ephemeral.p12"
    password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048","-validity","30",
           "-dname","CN=BLACK Lab Synthetic Native"],timeout=60)
    packages,identity={},{}
    for abi,(_,machine,compiler) in ABIS.items():
        sub=root/abi; sub.mkdir()
        lib=sub/"libblackappnative.so"
        w.run([llvm/compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
               "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackappnative.so",
               "-I"+str(root),HERE/"native_probe.c","-lvulkan","-o",lib],timeout=90)
        native=lib.read_bytes()
        need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,machine),
             "jni_shared_elf_identity")
        unsigned,aligned,signed=sub/"unsigned.apk",sub/"aligned.apk",root/(abi+".apk")
        w.run([tools/"aapt2","link","--manifest",HERE/"AndroidManifest.xml","-I",android,
               "--min-sdk-version","29","--target-sdk-version","35","-o",unsigned],timeout=60)
        libname="lib/"+abi+"/libblackappnative.so"
        with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
            z.write(dex/"classes.dex","classes.dex")
            z.write(lib,libname)
        w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
        w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
               "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
        w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
        with zipfile.ZipFile(signed) as z:
            need([n for n in z.namelist() if n.startswith("lib/") and not n.endswith("/")]==[libname]
                 and z.read(libname)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
                 "signed_apk_abi_only_identity")
        packages[abi]=signed
        identity[abi]={"elfMachine":machine,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,
                       "librarySha256":hashlib.sha256(native).hexdigest(),
                       "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}
    return packages,identity

def wait_boot(serial,proc):
    deadline=time.monotonic()+220
    while time.monotonic()<deadline:
        need(proc.poll() is None,"emulator_exited_before_boot")
        try:
            if w.adb(serial,"shell","getprop","sys.boot_completed",timeout=6).stdout.strip()=="1":
                w.adb(serial,"shell","cmd","package","list","packages",timeout=12)
                return
        except (w.Blocked,subprocess.TimeoutExpired):
            pass
        time.sleep(2)
    raise w.Blocked("android_boot_timeout")

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_process_jni_vulkan",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "arm64RuntimeAttempted":False,"syntheticApksBuilt":False,"syntheticX86ApkInstalled":False,
            "appNativeCpuVerified":False,"appVulkanDrawVerified":False,"appResultObserved":False,
            "probeCompleted":False,"drawSourceBlobs":SOURCE_BLOBS,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-app-native-") as tmp:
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
            stage="public_sdk"
            report["publicSdkInstallExitCode"]=w.stable_sdk_install(
                sdk,[w.IMAGE,"platforms;android-35","build-tools;"+BUILD_TOOLS,"ndk;"+w.NDK],420).returncode
            need(report["publicSdkInstallExitCode"]==0,"sdk_provision_failed")
            stage="synthetic_native_build"
            packages,report["packageIdentity"]=build_packages(sdk,root/"build")
            report["syntheticApksBuilt"]=True
            stage="adb_isolation"
            w.run(["adb","start-server"])
            need(not any(l.strip() for l in w.run(["adb","devices"]).stdout.splitlines()[1:]),
                 "unexpected_existing_adb_devices")
            env=dict(os.environ,ANDROID_AVD_HOME=str(root/"avds"))
            Path(env["ANDROID_AVD_HOME"]).mkdir()
            serial=w.SERIALS["a"]; proc=None
            try:
                stage="create_single_avd"
                w.run(["avdmanager","create","avd","--force","--name","black_app_native",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_app_native","-port",serial.split("-")[1],
                      "-accel","on","-no-window","-gpu","swiftshader_indirect","-no-snapshot",
                      "-wipe-data","-no-audio","-no-boot-anim","-cores","2","-memory","2048"]
                with (root/"boot.log").open("wb") as log:
                    proc=subprocess.Popen(args,env=env,stdout=log,stderr=subprocess.STDOUT)
                wait_boot(serial,proc)
                devices=[l for l in w.run(["adb","devices"]).stdout.splitlines()[1:] if l.strip()]
                need(devices==[serial+"\tdevice"],"single_owned_device_not_confirmed")
                stage="guest_identity"
                abi=w.adb(serial,"shell","getprop","ro.product.cpu.abi").stdout.strip()
                kernel=w.adb(serial,"shell","uname","-m").stdout.strip()
                api=w.adb(serial,"shell","getprop","ro.build.version.sdk").stdout.strip()
                with (root/"boot.log").open("rb") as f:
                    banner=w.parse_version(f.read(262144).decode("utf-8",errors="replace"))
                report["guestIdentity"]={"abi":abi if abi in ABIS else "other",
                    "kernel":kernel if kernel in ("x86_64","aarch64") else "other",
                    "api":35 if api=="35" else None,"bootRuntimeMatches":banner==version}
                need(abi=="x86_64" and kernel=="x86_64" and api=="35" and banner==version,
                     "guest_abi_runtime_mismatch")
                stage="install_x86_synthetic_app"
                install=w.adb(serial,"install","--no-streaming",str(packages["x86_64"]),timeout=60)
                need("Success" in install.stdout.splitlines(),"synthetic_install_failed")
                report["syntheticX86ApkInstalled"]=True
                stage="app_native_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=100,check=False)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["appNativeCpuVerified"]=app["cpuVerified"] and cpu_pass(app,"x86_64")
                report["appVulkanDrawVerified"]=full_pass(app,code,"x86_64")
                need(report["appNativeCpuVerified"] and report["appVulkanDrawVerified"],
                     "app_native_oracle_failed")
                report["probeCompleted"]=True
                report["outcome"]="app_jni_cpu_and_vulkan_verified"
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

def build_only(out):
    # Explicit local packaging for a future admitted device; no SDK install or run.
    need(not out.exists(),"build_output_already_exists")
    with tempfile.TemporaryDirectory(prefix="black-app-native-build-") as tmp:
        packages,identity=build_packages(w.sdk_tools(),Path(tmp)/"build")
        out.mkdir(parents=True)
        for abi,path in packages.items():
            shutil.copyfile(path,out/(abi+".apk"))
        (out/"identity.json").write_text(json.dumps(identity,indent=2)+"\n")
        print(json.dumps({"buildOnly":True,"packageIdentity":identity,"runtimeVerified":False},indent=2))

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==3 and sys.argv[1]=="--build-only":
        build_only(Path(sys.argv[2]))
    elif len(sys.argv)==2:
        raise SystemExit(probe(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: native_probe.py REPORT.json | --self-test | --build-only OUTDIR")
