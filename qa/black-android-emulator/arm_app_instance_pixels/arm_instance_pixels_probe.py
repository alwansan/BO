#!/usr/bin/env python3
"""Owned native ES3 instance divisors and zero-instance draw."""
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
PACKAGE="org.blacklab.arminstancepixelsprobe"
COMPONENT=PACKAGE+"/.ArmInstancePixelsProbe"
FLAGS=("identityVerified","libraryLoaded","javaCallerRetained")
FIELDS=set(FLAGS)|{"outcome","native","trace","lastCompletedPhase","nativeDiagnostic"}
MAX_CHECK_SITE=54
DIAGNOSTIC_FIELDS={"lastCompletedPhase","failedCheck","attributeIndex","attributeProperty"}
NATIVE=("machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","compiledShaders","linkedProgram","targetTextureCreated","framebufferComplete","vertexArrayCreated","initialNonDivisorAttributeStateVerified","vertexBuffersCreated","positionBytesUploaded","instanceOffsetBytesUploaded","instanceColorBytesUploaded","attributeSetups","initialDivisorSetups","divisorChanges","nonDivisorAttributeCaptureChecks","globalArrayBufferZeroChecks","requestedDivisor2Draws","requestedDivisor1Draws","zeroInstanceDraws","instancedDrawCommands","instancesRequested","readbacks","firstMatches","firstHash","secondMatches","secondHash","zeroMatches","zeroHash","returnMatches","returnHash","totalByteComparisons","divisorChangeChangedBytes","divisorChangeUnchangedBytes","returnBytesIdentical","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","divisorQueries","divisorQueryMatches","divisorQueryCategory0","divisorQueryCategory1","divisorQueryCategory2","divisorQueryCategory3","divisorQueryCategory4","divisorQueryCategory5","divisorQueryCategory6","divisorQueryCategory7","divisorQueryCategory8","divisorQueryCategory9","divisorQueryCategory10","divisorQueryCategory11","divisorQueryCategory12","divisorQueryCategory13","divisorQueryCategory14","divisorQueryCategory15","divisorQueryCategory16","divisorQueryCategory17","eventCount")
EXPECTED=[183,8,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,1,1,3,32,32,64,3,3,2,12,4,2,1,1,4,12,4,256,1360160389,256,1336155205,256,2464626629,256,1360160389,1024,96,160,256,9,1,1,1,1,1,1,18,18,2,2,2,2,3,4,2,3,4,2,3,3,2,3,3,2,3,4,41]
TRACE=list(range(1,42))
EXPECTED_MAP=dict(zip(NATIVE,EXPECTED))
QUERY_FIELDS=tuple("divisorQueryCategory"+str(i) for i in range(18))
QUERY_EXPECTED=[2,2,2,2,3,4,2,3,4,2,3,3,2,3,3,2,3,4]
PIXEL_FIELDS=["firstMatches","firstHash","secondMatches","secondHash","zeroMatches","zeroHash","returnMatches","returnHash","returnBytesIdentical","divisorChangeChangedBytes","divisorChangeUnchangedBytes"]
VARIABLE_FIELDS=set(PIXEL_FIELDS)|{"divisorQueryMatches"}|set(QUERY_FIELDS)
MATCH_FIELDS=("firstMatches","secondMatches","zeroMatches","returnMatches")
def observed_complete(r):
    v=r["native"]
    if not (all(r[k] is True for k in FLAGS) and r["trace"]==TRACE and r["lastCompletedPhase"]==41 and r["nativeDiagnostic"] is None
            and set(v)==set(NATIVE) and all(v[k]==EXPECTED_MAP[k] for k in NATIVE if k not in VARIABLE_FIELDS)):return False
    q=[v[k] for k in QUERY_FIELDS]
    if not all(n.integer(x,1,5) for x in q) or v["divisorQueryMatches"]!=sum(x==y for x,y in zip(q,QUERY_EXPECTED)):return False
    if not all(n.integer(v[k],0,256) for k in (*MATCH_FIELDS,"returnBytesIdentical","divisorChangeChangedBytes","divisorChangeUnchangedBytes")):return False
    if v["divisorChangeChangedBytes"]+v["divisorChangeUnchangedBytes"]!=256:return False
    if any(v[k]==256 and v[k.replace("Matches","Hash")]!=EXPECTED_MAP[k.replace("Matches","Hash")] for k in MATCH_FIELDS):return False
    if v["firstMatches"]==256 and v["returnMatches"]==256 and v["returnBytesIdentical"]!=256:return False
    if v["firstMatches"]==256 and v["secondMatches"]==256 and v["divisorChangeChangedBytes"]!=96:return False
    return True

def exact_pixels(r):
    return observed_complete(r) and all(r["native"][k]==EXPECTED_MAP[k] for k in PIXEL_FIELDS)

def query_matches(r):
    return observed_complete(r) and r["native"]["divisorQueryMatches"]==18
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("pass","incomplete"),"app_category")
    tr=r["trace"];need(type(tr) is list and len(tr)<=41 and all(n.integer(v,1,41) for v in tr),"trace_shape")
    native=r["native"];need(type(native) is dict and set(native)<=set(NATIVE)
        and all(n.integer(v,0,0xffffffff) for v in native.values()),"native_shape")
    phase=r["lastCompletedPhase"];diag=r["nativeDiagnostic"]
    need(n.integer(phase,-1,41),"last_native_phase_shape")
    if diag is not None:
        need(type(diag) is dict and set(diag)==DIAGNOSTIC_FIELDS
             and n.integer(diag["lastCompletedPhase"],0,41) and diag["lastCompletedPhase"]==phase
             and n.integer(diag["failedCheck"],1,MAX_CHECK_SITE)
             and n.integer(diag["attributeIndex"],0,3) and n.integer(diag["attributeProperty"],0,8)
             and ((diag["attributeIndex"]==3)==(diag["attributeProperty"]==0))
             and r["outcome"]=="incomplete" and not native and not tr
             and all(r[k] is True for k in FLAGS),"native_diagnostic_shape")
    return r

def full_pass(r,code):
    return code==-1 and r["outcome"]=="pass" and exact_pixels(r)
def cardinality(values):
    return "none" if not values else "one" if len(values)==1 else "multiple"

def classify_instrumentation(output):
    # Store only bounded status categories and a contiguous own-app checkpoint prefix.
    # No stdout, stack, process IDs, raw GL names or pixel data are retained.
    lines=output.splitlines()
    report_lines=[s for s in lines if s.startswith("INSTRUMENTATION_RESULT: reportJson=")]
    code_lines=[s for s in lines if s.startswith("INSTRUMENTATION_CODE:")]
    markers=[i for i,s in enumerate(lines) if s.startswith("INSTRUMENTATION_STATUS: blacklabCheckpoint=")]
    own_codes=sum(s=="INSTRUMENTATION_STATUS_CODE: 100" for s in lines)
    checkpoints=[]
    valid=len(markers)<=45 and own_codes==len(markers)
    for i in markers[:45]:
        match=re.fullmatch(r"INSTRUMENTATION_STATUS: blacklabCheckpoint=(0|[1-9][0-9]?)",lines[i])
        if (not match or i+1>=len(lines) or lines[i+1]!="INSTRUMENTATION_STATUS_CODE: 100"
                or int(match.group(1))!=len(checkpoints) or int(match.group(1))>44):
            valid=False;break
        checkpoints.append(int(match.group(1)))
    if not valid:checkpoints=[]
    code_class=cardinality(code_lines)
    if code_class=="one":
        line=code_lines[0]
        code_class=("success" if line=="INSTRUMENTATION_CODE: -1" else "canceled" if line=="INSTRUMENTATION_CODE: 0"
                    else "other" if re.fullmatch(r"INSTRUMENTATION_CODE: -?[0-9]+",line) else "malformed")
    report_class=cardinality(report_lines)
    if report_class=="one":
        line=report_lines[0]
        if len(line)>12000+len("INSTRUMENTATION_RESULT: reportJson=") or not re.fullmatch(r"INSTRUMENTATION_RESULT: reportJson=\{.*\}",line):
            report_class="malformed_or_oversize"
        else:report_class="single_candidate"
    return {"reportMarkerCategory":report_class,"completionCodeCategory":code_class,
        "checkpointSequenceValid":valid,"checkpointCount":len(checkpoints),
        "lastCheckpoint":checkpoints[-1] if checkpoints else None,
        "lastNativePhase":checkpoints[-1]-3 if checkpoints and checkpoints[-1]>=3 else None,
        "processCrashMarkerObserved":any(s in ("INSTRUMENTATION_RESULT: shortMsg=Process crashed.","INSTRUMENTATION_RESULT: shortMsg=Process crashed") for s in lines),
        "instrumentationFailedMarkerObserved":any(s.startswith("INSTRUMENTATION_FAILED:") for s in lines),
        "rawOutputRetained":False}

def diagnostic_consistent(app,status):
    phase=app["lastCompletedPhase"]
    return (status["checkpointSequenceValid"] and
        (status["lastNativePhase"]==phase if phase>=0 else status["lastNativePhase"] is None))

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

def enum_identifiers_distinct(source):
    # This probe deliberately has two simple file-scope enum declarations.
    # Check the complete shared identifier namespace, not only report fields.
    groups=re.findall(r"\benum\s*\{([^{}]*)\}\s*;",source)
    if len(groups)!=2:return False
    names=[]
    for group in groups:
        for part in group.split(","):
            match=re.fullmatch(r"\s*([A-Z][A-Z0-9_]*)\s*(?:=\s*\d+\s*)?",part)
            if not match:return False
            names.append(match.group(1))
    return len(names)==len(set(names))

def self_test():
    from copy import deepcopy
    good={**{k:True for k in FLAGS},"outcome":"pass","trace":TRACE.copy(),"native":dict(zip(NATIVE,EXPECTED)),"lastCompletedPhase":41,"nativeDiagnostic":None}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    assert full_pass(*parse_result(output(good)))
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    x=deepcopy(good);x["outcome"]="incomplete";cases.append(x)
    for k in NATIVE:
        x=deepcopy(good);x["native"].pop(k);cases.append(x)
        x=deepcopy(good);x["native"][k]+=1;cases.append(x)
    for i in range(41):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(40):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2]);cases.append(x)
    x=deepcopy(good);x["native"]["rawGlName"]=4;cases.append(x)
    x=deepcopy(good);x["native"]["rawTid"]=123;cases.append(x)
    x=deepcopy(good);x["native"]["instancedDrawCommands"]=True;cases.append(x)
    for key,value in (("machine",62),("tidMatches",0)):
        x=deepcopy(good);x["native"][key]=value;cases.append(x)
    source=(HERE/"arm_instance_pixels_probe.c").read_text()
    assert enum_identifiers_distinct(source)
    assert source.count("SIDE=8")==1
    collision=source.replace("SIDE=8","F_MACHINE=8")
    assert not enum_identifiers_distinct(collision)
    rejected=1
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"machine": 183','"machine": 183, "machine": 183')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",trace=[],native={},lastCompletedPhase=-1)
    assert not full_pass(*parse_result(output(partial,0)))
    admitted=("x86_64","x86_64","35","x86_64,arm64-v8a","libndk_translation.so")
    assert translation_admission(*admitted)
    for i,bad in enumerate(("arm64-v8a","aarch64","34","x86_64","0")):
        changed=list(admitted);changed[i]=bad
        assert not translation_admission(*changed);rejected+=1
    assert selected_arm64("    primaryCpuAbi=arm64-v8a\n    secondaryCpuAbi=null\n")
    for bad in ("","primaryCpuAbi=x86_64\n","primaryCpuAbi=arm64-v8a\nprimaryCpuAbi=arm64-v8a\n"):
        assert not selected_arm64(bad);rejected+=1
    # The final report and streamed checkpoints are separate evidence channels.
    def checkpoint_output(values):
        return "".join("INSTRUMENTATION_STATUS: blacklabCheckpoint="+str(v)+"\nINSTRUMENTATION_STATUS_CODE: 100\n" for v in values)
    complete_status=classify_instrumentation(checkpoint_output(range(45))+output(good))
    assert complete_status["checkpointSequenceValid"] and complete_status["checkpointCount"]==45 and complete_status["lastNativePhase"]==41
    assert complete_status["reportMarkerCategory"]=="single_candidate" and complete_status["completionCodeCategory"]=="success"
    assert diagnostic_consistent(good,complete_status)
    stopped=classify_instrumentation(checkpoint_output(range(23))+"INSTRUMENTATION_RESULT: shortMsg=Process crashed.\nINSTRUMENTATION_CODE: 0\n")
    assert stopped["lastNativePhase"]==19 and stopped["checkpointCount"]==23 and stopped["processCrashMarkerObserved"] and stopped["reportMarkerCategory"]=="none"
    failed=deepcopy(partial);failed.update(lastCompletedPhase=19,nativeDiagnostic={"lastCompletedPhase":19,"failedCheck":7,"attributeIndex":2,"attributeProperty":6})
    app,code=parse_result(output(failed,0))
    assert not full_pass(app,code) and diagnostic_consistent(app,stopped)
    for seq in ([1],[0,2],[0,0],[0,1,45],list(range(46))):
        status=classify_instrumentation(checkpoint_output(seq))
        assert not status["checkpointSequenceValid"] and status["lastCheckpoint"] is None
        rejected+=1
    for broken in ("INSTRUMENTATION_STATUS: blacklabCheckpoint=0\n","INSTRUMENTATION_STATUS_CODE: 100\n",
                   "INSTRUMENTATION_STATUS: blacklabCheckpoint=00\nINSTRUMENTATION_STATUS_CODE: 100\n"):
        assert not classify_instrumentation(broken)["checkpointSequenceValid"];rejected+=1
    assert classify_instrumentation("INSTRUMENTATION_CODE: -2\n")["completionCodeCategory"]=="other"
    assert classify_instrumentation("INSTRUMENTATION_CODE: nope\n")["completionCodeCategory"]=="malformed"
    assert classify_instrumentation(output(good)*2)["reportMarkerCategory"]=="multiple"
    assert classify_instrumentation("INSTRUMENTATION_RESULT: reportJson=bad\n")["reportMarkerCategory"]=="malformed_or_oversize"
    for key,value in (("lastCompletedPhase",18),("failedCheck",0),("failedCheck",MAX_CHECK_SITE+1),("attributeIndex",3),("attributeProperty",9)):
        x=deepcopy(failed);x["nativeDiagnostic"][key]=value
        try:parse_result(output(x,0))
        except w.Blocked:rejected+=1
        else:raise AssertionError("invalid diagnostic accepted")
    x=deepcopy(failed);x["native"]={"machine":183}
    try:parse_result(output(x,0))
    except w.Blocked:rejected+=1
    else:raise AssertionError("partial native counters promoted")
    assert not diagnostic_consistent(good,stopped);rejected+=1
    assert not diagnostic_consistent(failed,complete_status);rejected+=1
    for key,value in (("lastCompletedPhase",40),("nativeDiagnostic",failed["nativeDiagnostic"])):
        x=deepcopy(good);x[key]=value
        try:app,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(app,code);rejected+=1
    # Independent query and pixel oracles; category zero is never "not observed".
    query_mismatch=deepcopy(good)
    query_mismatch["native"]["divisorQueryCategory4"]=2
    query_mismatch["native"]["divisorQueryMatches"]=17
    assert full_pass(*parse_result(output(query_mismatch))) and not query_matches(query_mismatch)
    bad_pixels=deepcopy(query_mismatch);bad_pixels["outcome"]="incomplete"
    bad_pixels["native"].update(firstMatches=128,firstHash=12345,returnBytesIdentical=128,divisorChangeChangedBytes=128,divisorChangeUnchangedBytes=128)
    assert observed_complete(bad_pixels) and not exact_pixels(bad_pixels)
    assert not full_pass(*parse_result(output(bad_pixels,0)))
    for key,value in (("divisorQueryMatches",18),("divisorQueryCategory4",0),("divisorQueryCategory4",6),("divisorQueries",17)):
        x=deepcopy(query_mismatch);x["native"][key]=value
        assert not full_pass(*parse_result(output(x)));rejected+=1
    for key,value in (("firstMatches",257),("divisorChangeUnchangedBytes",129),("returnBytesIdentical",257)):
        x=deepcopy(bad_pixels);x["native"][key]=value
        assert not observed_complete(x);rejected+=1
    x=deepcopy(good);x["native"]["firstHash"]+=1
    assert not observed_complete(x);rejected+=1
    # Every strict check site has one stable ID; query differences are observations.
    check_ids=[int(x) for x in re.findall(r"\brequire_check\((\d+),",source)]
    assert sorted(check_ids)==list(range(1,MAX_CHECK_SITE+1))
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "arm64MachineAndCallerTidRequired":True,"x86GuestAndBridgeAdvertisementRequired":True,"arm64PackageSelectionRequired":True,
        "pbufferAndCurrentContextRequired":True,"es3FramebufferAndProgramRequired":True,"independentQueryAndPixelOraclesVerified":True,"pixelMismatchNotPromoted":True,"divisorTransitionsAndExactFourReadbacksRequired":True,
        "instanceBufferAndContextRetirementRequired":True,"enumNamespaceCollisionRejected":True,"boundedCheckpointClassifierVerified":True,"failedAssertionDiagnosticVerified":True,"partialNotPromoted":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"ArmInstancePixelsProbe.java"],timeout=60)
    w.run(["jar","--create","--file",jar,"-C",classes,"."],timeout=30)
    w.run([tools/"d8","--lib",android,"--min-api","29","--output",dex,jar],timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1,"dex_output")
    w.run([tools/"aapt2","link","--manifest",HERE/"AndroidManifest.xml","-I",android,
           "--min-sdk-version","29","--target-sdk-version","35","-o",unsigned],timeout=60)
    lib=root/"libblackarminstancepixels.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackarminstancepixels.so",
           HERE/"arm_instance_pixels_probe.c","-lEGL","-lGLESv3","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,183),
         "jni_shared_elf_identity")
    dynamic=w.run([compiler.parent/"llvm-readelf","-d",lib],timeout=30).stdout
    needed=re.findall(r"\(NEEDED\).*?\[([^\]]+)\]",dynamic)
    need(needed.count("libEGL.so")==1 and needed.count("libGLESv3.so")==1,"egl_gles3_dependencies_missing_or_ambiguous")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/arm64-v8a/libblackarminstancepixels.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Translated ARM64 ES3 Instancing"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/arm64-v8a/libblackarminstancepixels.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":183,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,"eglGles3DependenciesVerified":True,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_translated_arm64_instance_pixel_semantics",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "nativeEs3PbufferContextVerified":False,"nativeDivisorQueriesMatchRequests":False,"functionalInstanceObservationComplete":False,
            "nativeInstancedPixelSemanticsVerified":False,"nativeZeroInstancePixelsVerified":False,"nativeFunctionalRetirementVerified":False,"batch71AcceptanceVerified":False,
            "nativeWindowPresentationVerified":False,"physicalGpuVerified":False,"crossContextSharingVerified":False,"arbitraryVertexFormatsVerified":False,"indexedInstancingVerified":False,"indirectInstancingVerified":False,"instancePerformanceVerified":False,"generalEs3CompatibilityVerified":False,
            "gameInstancePathTested":False,"rawGlNamesRetained":False,"rawPixelBytesRetained":False,
            "appResultObserved":False,"probeCompleted":False,"translationAdvertisementVerified":False,
            "instrumentationDiagnosticEnabled":True,"rawInstrumentationOutputRetained":False,
            "arm64InstallAttempted":False,"installedArm64AbiSelected":False,"translatedArm64InstancePixelSemanticsVerified":False,
            "nativeArmGuestBootVerified":False,"translationPerformanceVerified":False,"rawProcessIdsRetained":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-arm-instance-") as tmp:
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
            stage="synthetic_native_instance_pixel_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_arm_instance_pixels",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_arm_instance_pixels","-port",serial.split("-")[1],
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
                stage="native_instance_pixel_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                report["instrumentationTransportExitZero"]=result.returncode==0
                report["instrumentationStatus"]=classify_instrumentation(result.stdout)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["checkpointReportConsistent"]=diagnostic_consistent(app,report["instrumentationStatus"])
                need(report["checkpointReportConsistent"],"checkpoint_report_mismatch")
                need(observed_complete(app),"native_instance_pixel_observation_incomplete")
                need(report["instrumentationStatus"]["checkpointCount"]==45,"complete_checkpoint_sequence_required")
                need((code==-1)==exact_pixels(app),"pixel_result_code_mismatch")
                report["functionalInstanceObservationComplete"]=True
                report["nativeEs3PbufferContextVerified"]=True
                report["nativeDivisorQueriesMatchRequests"]=query_matches(app)
                report["nativeZeroInstancePixelsVerified"]=app["native"]["zeroMatches"]==256
                report["nativeFunctionalRetirementVerified"]=True
                report["probeCompleted"]=True
                need(full_pass(app,code),"native_instance_pixel_mismatch")
                report["nativeInstancedPixelSemanticsVerified"]=True
                report["translatedArm64InstancePixelSemanticsVerified"]=True
                report["outcome"]="arm64_app_native_instance_pixel_semantics_via_translation_verified"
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
        raise SystemExit("usage: arm_instance_pixels_probe.py REPORT.json | --self-test")
