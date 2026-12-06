#!/usr/bin/env python3
"""Batch76: bounded direct-vs-sampler observations, separate from Batch75 acceptance."""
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
PACKAGE="org.blacklab.armtexturelayersdiag"
COMPONENT=PACKAGE+"/.ArmTextureLayersProbe"
FLAGS=("identityVerified","libraryLoaded","javaCallerRetained")
FIELDS=set(FLAGS)|{"outcome","native","trace","lastCompletedPhase","nativeDiagnostic"}
MAX_CHECK_SITE=55
DIAGNOSTIC_FIELDS={"lastCompletedPhase","failedCheck"}
NATIVE=("machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","arrayLimitsAdmitted","arrayTexturesCreated","allocatedLayers","arrayImmutableStorageVerified","arraySamplingStateVerified","layerUploads","uploadedBytes","framebufferNamesGenerated","layerAttachments","layerTargetChecks","layerPatchClears","patchedLayer","patchedPixels","targetTexturesCreated","targetAttachmentChecks","compiledShaders","linkedProgram","samplerUniformsLocated","vertexArrayCreated","samplerBindingsVerified","samplerDraws","samplerTargetClears","layerReadbacks","samplerReadbacks","firstLayerMatches","firstLayerHash","secondLayerMatches","secondLayerHash","patchedLayerMatches","patchedLayerHash","retainedLayerMatches","retainedLayerHash","sampleFirstMatches","sampleFirstHash","samplePatchedMatches","samplePatchedHash","sampleReturnMatches","sampleReturnHash","retainedLayerBytesIdentical","patchLeftBytesIdentical","patchChangedBytes","patchUnchangedBytes","sampledBytesIdenticalToDirect","totalByteComparisons","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","read0Palette0Matches","read0Palette1Matches","read0Palette2Matches","read1Palette0Matches","read1Palette1Matches","read1Palette2Matches","read2Palette0Matches","read2Palette1Matches","read2Palette2Matches","read3Palette0Matches","read3Palette1Matches","read3Palette2Matches","read4Palette0Matches","read4Palette1Matches","read4Palette2Matches","read5Palette0Matches","read5Palette1Matches","read5Palette2Matches","read6Palette0Matches","read6Palette1Matches","read6Palette2Matches","read0SentinelBytes","read1SentinelBytes","read2SentinelBytes","read3SentinelBytes","read4SentinelBytes","read5SentinelBytes","read6SentinelBytes","sampleFirstDirectMatches","samplePatchedDirectMatches","sampleReturnDirectMatches","eventCount")
EXPECTED=[183,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,2,512,2,3,8,1,1,32,1,7,2,1,2,1,3,3,3,4,3,256,518825605,256,3605143557,256,3629234917,256,518825605,256,518825605,256,3629234917,256,518825605,256,128,64,192,768,1792,1,8,1,1,1,1,1,1,256,128,160,128,256,192,160,192,256,256,128,160,256,128,160,160,192,256,256,128,160,0,0,0,0,0,0,0,256,256,256,32]
TRACE=list(range(1,33))
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("diagnostic_complete","incomplete"),"app_category")
    tr=r["trace"];need(type(tr) is list and len(tr)<=32 and all(n.integer(v,1,32) for v in tr),"trace_shape")
    native=r["native"];need(type(native) is dict and set(native)<=set(NATIVE)
        and all(n.integer(v,0,0xffffffff) for v in native.values()),"native_shape")
    phase=r["lastCompletedPhase"];diag=r["nativeDiagnostic"]
    need(n.integer(phase,-1,32),"last_native_phase_shape")
    if diag is not None:
        need(type(diag) is dict and set(diag)==DIAGNOSTIC_FIELDS
             and n.integer(diag["lastCompletedPhase"],0,32) and diag["lastCompletedPhase"]==phase
             and n.integer(diag["failedCheck"],1,MAX_CHECK_SITE)
             and r["outcome"]=="incomplete" and not native and not tr
             and all(r[k] is True for k in FLAGS),"native_diagnostic_shape")
    if r["outcome"]=="incomplete":
        need(not native and not tr,"incomplete_counters_rejected")
    else:
        need(complete_fields(r),"invalid_complete_diagnostic")
    return r

EPOCHS=(0,1,2,0,0,2,0)
MATCH_KEYS=("firstLayerMatches","secondLayerMatches","patchedLayerMatches","retainedLayerMatches","sampleFirstMatches","samplePatchedMatches","sampleReturnMatches")
HASH_KEYS=("firstLayerHash","secondLayerHash","patchedLayerHash","retainedLayerHash","sampleFirstHash","samplePatchedHash","sampleReturnHash")
PAIR_KEYS=("sampleFirstDirectMatches","samplePatchedDirectMatches","sampleReturnDirectMatches")
def pixels(epoch):
    out=bytearray()
    for y in range(8):
        for x in range(8):
            out.extend(((255,0,0,255) if x<4 else (0,255,0,255)) if epoch==0 else (255,255,0,255) if epoch==2 and x>=4 else (0,0,255,255) if y<4 else (255,255,255,255))
    return out
def fnv(data):
    h=2166136261
    for b in data:h=((h^b)*16777619)&0xffffffff
    return h
def same(a,b):
    return sum(x==y for x,y in zip(a,b))
def complete_fields(r):
    v=r["native"]
    if not (r["outcome"]=="diagnostic_complete" and all(r[k] is True for k in FLAGS) and r["trace"]==TRACE
            and set(v)==set(NATIVE) and r["lastCompletedPhase"]==32 and r["nativeDiagnostic"] is None):
        return False
    for i,k in enumerate(NATIVE):
        if 38<=i<=56 or 66<=i<len(NATIVE)-1:
            maximum=0xffffffff if k.endswith("Hash") else 128 if k=="patchLeftBytesIdentical" else 768 if k=="sampledBytesIdenticalToDirect" else 256
            if not n.integer(v[k],0,maximum):return False
        elif v[k]!=EXPECTED[i]:return False
    palettes=[pixels(p) for p in range(3)]
    for i,epoch in enumerate(EPOCHS):
        row=[v[f"read{i}Palette{p}Matches"] for p in range(3)]
        if v[MATCH_KEYS[i]]!=row[epoch]:return False
        if any(row[p]+v[f"read{i}SentinelBytes"]>256 for p in range(3)):return False
        for p in range(3):
            if row[p]==256 and (v[HASH_KEYS[i]]!=fnv(palettes[p]) or row!=[same(palettes[p],q) for q in palettes]):return False
        for a in range(3):
            for b in range(a+1,3):
                d=256-same(palettes[a],palettes[b])
                if abs(row[a]-row[b])>d or row[a]+row[b]>512-d:return False
    if v["patchChangedBytes"]+v["patchUnchangedBytes"]!=256 or v["patchLeftBytesIdentical"]>v["patchUnchangedBytes"] or v["patchUnchangedBytes"]-v["patchLeftBytesIdentical"]>128:return False
    if v["sampledBytesIdenticalToDirect"]!=sum(v[k] for k in PAIR_KEYS):return False
    for a,b,k in ((0,3,"retainedLayerBytesIdentical"),(1,2,"patchUnchangedBytes"),(4,0,PAIR_KEYS[0]),(5,2,PAIR_KEYS[1]),(6,3,PAIR_KEYS[2])):
        d=256-v[k]
        for p in range(3):
            if abs(v[f"read{a}Palette{p}Matches"]-v[f"read{b}Palette{p}Matches"])>d:return False
        if abs(v[f"read{a}SentinelBytes"]-v[f"read{b}SentinelBytes"])>d:return False
        if d==0 and v[HASH_KEYS[a]]!=v[HASH_KEYS[b]]:return False
    return True
def diagnostic_pass(r,code):
    return code==-1 and complete_fields(r)
def full_pass(r,code):
    return diagnostic_pass(r,code) and [r["native"][k] for k in NATIVE]==EXPECTED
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
    valid=len(markers)<=36 and own_codes==len(markers)
    for i in markers[:36]:
        match=re.fullmatch(r"INSTRUMENTATION_STATUS: blacklabCheckpoint=(0|[1-9][0-9]?)",lines[i])
        if (not match or i+1>=len(lines) or lines[i+1]!="INSTRUMENTATION_STATUS_CODE: 100"
                or int(match.group(1))!=len(checkpoints) or int(match.group(1))>35):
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
    need((code==-1)==(r["outcome"]=="diagnostic_complete"),"instrumentation_code_mismatch")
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
    def fixture(images):
        v=dict(zip(NATIVE,EXPECTED))
        for i,epoch in enumerate(EPOCHS):
            v[MATCH_KEYS[i]]=same(images[i],pixels(epoch))
            v[HASH_KEYS[i]]=fnv(images[i])
            for p in range(3):v[f"read{i}Palette{p}Matches"]=same(images[i],pixels(p))
            v[f"read{i}SentinelBytes"]=images[i].count(165)
        v["retainedLayerBytesIdentical"]=same(images[0],images[3])
        v["patchLeftBytesIdentical"]=sum(images[1][i]==images[2][i] for i in range(256) if (i//4)%8<4)
        v["patchUnchangedBytes"]=same(images[1],images[2])
        v["patchChangedBytes"]=256-v["patchUnchangedBytes"]
        for k,(a,b) in zip(PAIR_KEYS,((4,0),(5,2),(6,3))):v[k]=same(images[a],images[b])
        v["sampledBytesIdenticalToDirect"]=sum(v[k] for k in PAIR_KEYS)
        return {**{k:True for k in FLAGS},"outcome":"diagnostic_complete","trace":TRACE.copy(),"native":v,"lastCompletedPhase":32,"nativeDiagnostic":None}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    def checkpoints(values):return "".join("INSTRUMENTATION_STATUS: blacklabCheckpoint="+str(i)+"\nINSTRUMENTATION_STATUS_CODE: 100\n" for i in values)
    images=[pixels(e) for e in EPOCHS]
    good=fixture(images)
    assert [good["native"][k] for k in NATIVE]==EXPECTED and full_pass(*parse_result(output(good)))
    alias=images.copy();alias[1]=pixels(0)
    mismatch=fixture(alias)
    assert diagnostic_pass(*parse_result(output(mismatch))) and not full_pass(*parse_result(output(mismatch)))
    sentinel=images.copy();sentinel[5]=bytearray([165]*256)
    assert diagnostic_pass(*parse_result(output(fixture(sentinel)))) and not full_pass(*parse_result(output(fixture(sentinel))))
    zero=images.copy();zero[1]=bytearray(256)
    assert diagnostic_pass(*parse_result(output(fixture(zero)))) and not full_pass(*parse_result(output(fixture(zero))))
    source=(HERE/"arm_texture_layers_probe.c").read_text()
    assert enum_identifiers_distinct(source) and not enum_identifiers_distinct(source.replace("SIDE=8","F_MACHINE=8"))
    assert [int(x) for x in re.findall(r"\brequire_check\((\d+),",source)]==list(range(1,MAX_CHECK_SITE+1))
    source_map=json.loads((HERE/"diagnostic_sites.json").read_text())
    assert [x["id"] for x in source_map["checks"]]==list(range(1,MAX_CHECK_SITE+1))
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for i,k in enumerate(NATIVE):
        x=deepcopy(good);x["native"].pop(k);cases.append(x)
        x=deepcopy(good);x["native"][k]=0x100000000 if k.endswith("Hash") else 769;cases.append(x)
    for i in range(32):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(31):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2]);cases.append(x)
    for k,value in (("rawGlName",4),("rawPixelBytes",[165]),("samplerDraws",True),("read1Palette1Matches",255),("read0SentinelBytes",1),("sampledBytesIdenticalToDirect",767),("patchChangedBytes",63),("secondLayerHash",1)):
        x=deepcopy(good);x["native"][k]=value;cases.append(x)
    x=deepcopy(mismatch);x["native"]["read1Palette0Matches"]=257;cases.append(x)
    x=deepcopy(good);x["outcome"]="incomplete";cases.append(x)
    rejected=1
    for x in cases:
        try:parse_result(output(x))
        except w.Blocked:rejected+=1
        else:raise AssertionError("invalid diagnostic accepted")
    for bad in (output(good,0),output(good)*2,output(good).replace('"machine": 183','"machine": 183, "machine": 183')):
        try:parse_result(bad)
        except (w.Blocked,ValueError):rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",trace=[],native={},lastCompletedPhase=16,nativeDiagnostic={"lastCompletedPhase":16,"failedCheck":1})
    assert not diagnostic_pass(*parse_result(output(partial,0)))
    stopped=classify_instrumentation(checkpoints(range(20))+output(partial,0))
    assert stopped["lastNativePhase"]==16 and diagnostic_consistent(partial,stopped)
    status=classify_instrumentation(checkpoints(range(36))+output(good))
    assert status["checkpointSequenceValid"] and status["checkpointCount"]==36 and status["lastNativePhase"]==32 and diagnostic_consistent(good,status)
    assert not diagnostic_consistent(good,stopped);rejected+=1
    for seq in ([1],[0,2],[0,0],list(range(37))):
        assert not classify_instrumentation(checkpoints(seq))["checkpointSequenceValid"];rejected+=1
    for bad in ("INSTRUMENTATION_STATUS_CODE: 100\n","INSTRUMENTATION_STATUS: blacklabCheckpoint=0\n"):
        assert not classify_instrumentation(bad)["checkpointSequenceValid"];rejected+=1
    for key,value in (("lastCompletedPhase",17),("failedCheck",0),("failedCheck",MAX_CHECK_SITE+1)):
        x=deepcopy(partial);x["nativeDiagnostic"][key]=value
        try:parse_result(output(x,0))
        except w.Blocked:rejected+=1
        else:raise AssertionError("invalid diagnostic accepted")
    x=deepcopy(partial);x["native"]={"machine":183}
    try:parse_result(output(x,0))
    except w.Blocked:rejected+=1
    else:raise AssertionError("incomplete native counters accepted")
    admitted=("x86_64","x86_64","35","x86_64,arm64-v8a","libndk_translation.so")
    assert translation_admission(*admitted)
    for i,bad in enumerate(("arm64-v8a","aarch64","34","x86_64","0")):
        changed=list(admitted);changed[i]=bad
        assert not translation_admission(*changed);rejected+=1
    assert selected_arm64("    primaryCpuAbi=arm64-v8a\n    secondaryCpuAbi=null\n")
    for bad in ("","primaryCpuAbi=x86_64\n","primaryCpuAbi=arm64-v8a\nprimaryCpuAbi=arm64-v8a\n"):
        assert not selected_arm64(bad);rejected+=1
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "independentPaletteMatrixVerified":True,"pixelMismatchCompletionAcceptedWithoutExactPass":True,
        "sentinelAndPairComparisonBoundsVerified":True,"strictOperationGuardsRequired":True,
        "originalBatch75AcceptanceNotPromoted":True,"enumNamespaceCollisionRejected":True,
        "boundedCheckpointClassifierVerified":True,"failedAssertionDiagnosticVerified":True}))

def build_apk(sdk,root):
    root.mkdir()
    tools=sdk/"build-tools"/n.BUILD_TOOLS
    android=sdk/"platforms/android-35/android.jar"
    classes,dex=root/"classes",root/"dex"
    classes.mkdir(); dex.mkdir()
    jar,unsigned,aligned,signed=(root/name for name in ("classes.jar","unsigned.apk","aligned.apk","synthetic.apk"))
    w.run(["javac","--release","8","-classpath",android,"-d",classes,
           HERE/"ArmTextureLayersProbe.java"],timeout=60)
    w.run(["jar","--create","--file",jar,"-C",classes,"."],timeout=30)
    w.run([tools/"d8","--lib",android,"--min-api","29","--output",dex,jar],timeout=90)
    need((dex/"classes.dex").is_file() and len(list(dex.glob("classes*.dex")))==1,"dex_output")
    w.run([tools/"aapt2","link","--manifest",HERE/"AndroidManifest.xml","-I",android,
           "--min-sdk-version","29","--target-sdk-version","35","-o",unsigned],timeout=60)
    lib=root/"libblackarmtexturelayersdiag.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackarmtexturelayersdiag.so",
           HERE/"arm_texture_layers_probe.c","-lEGL","-lGLESv3","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,183),
         "jni_shared_elf_identity")
    dynamic=w.run([compiler.parent/"llvm-readelf","-d",lib],timeout=30).stdout
    needed=re.findall(r"\(NEEDED\).*?\[([^\]]+)\]",dynamic)
    need(needed.count("libEGL.so")==1 and needed.count("libGLESv3.so")==1,"egl_gles3_dependencies_missing_or_ambiguous")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/arm64-v8a/libblackarmtexturelayersdiag.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Translated ARM64 ES3 Texture Layers"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/arm64-v8a/libblackarmtexturelayersdiag.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":183,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,"eglGles3DependenciesVerified":True,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_translated_arm64_texture_layers_diagnostic",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "nativeEs3PbufferContextVerified":False,"nativeArrayLayerStorageVerified":False,"nativeLayerAttachmentSwitchingVerified":False,"nativeSelectiveLayerUpdateVerified":False,"nativeArraySamplerPixelsVerified":False,"nativeTextureLayerRetirementVerified":False,
            "nativeWindowPresentationVerified":False,"physicalGpuVerified":False,"crossContextSharingVerified":False,"arbitraryVertexFormatsVerified":False,"arrayMipmappingVerified":False,"arrayFilteringVerified":False,"textureLayerPerformanceVerified":False,"generalEs3CompatibilityVerified":False,
            "gameTextureLayerPathTested":False,"rawGlNamesRetained":False,"rawPixelBytesRetained":False,
            "appResultObserved":False,"probeCompleted":False,"diagnosticCompleted":False,"batch76ExactPixelOraclePassed":False,"batch75AcceptanceRemainsFalse":True,"allOperationGuardsCompleted":False,"translationAdvertisementVerified":False,
            "instrumentationDiagnosticEnabled":True,"rawInstrumentationOutputRetained":False,
            "arm64InstallAttempted":False,"installedArm64AbiSelected":False,"batch76ExactTextureLayersVerified":False,
            "nativeArmGuestBootVerified":False,"translationPerformanceVerified":False,"rawProcessIdsRetained":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-arm-layer-diagnostic-") as tmp:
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
            stage="synthetic_native_texture_layers_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_arm_layer_diagnostic",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_arm_layer_diagnostic","-port",serial.split("-")[1],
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
                stage="native_texture_layers_instrumentation"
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
                need(diagnostic_pass(app,code),"native_texture_layers_diagnostic_incomplete")
                status=report["instrumentationStatus"]
                need(status["checkpointCount"]==36 and not status["processCrashMarkerObserved"] and not status["instrumentationFailedMarkerObserved"] and status["completionCodeCategory"]=="success" and status["reportMarkerCategory"]=="single_candidate","complete_checkpoint_sequence_required")
                exact=full_pass(app,code)
                report["diagnosticCompleted"]=True
                report["allOperationGuardsCompleted"]=True
                report["batch76ExactPixelOraclePassed"]=exact
                report["nativeEs3PbufferContextVerified"]=True
                report["nativeArrayLayerStorageVerified"]=True
                report["nativeLayerAttachmentSwitchingVerified"]=True
                report["nativeSelectiveLayerUpdateVerified"]=exact
                report["nativeArraySamplerPixelsVerified"]=exact
                report["nativeTextureLayerRetirementVerified"]=True
                report["probeCompleted"]=True
                report["batch76ExactTextureLayersVerified"]=exact
                report["outcome"]="texture_layer_diagnostic_completed_exact_match" if exact else "texture_layer_diagnostic_completed_pixel_mismatch"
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
        raise SystemExit("usage: arm_texture_layers_probe.py REPORT.json | --self-test")
