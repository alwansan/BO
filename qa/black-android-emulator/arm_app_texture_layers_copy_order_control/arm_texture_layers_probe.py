#!/usr/bin/env python3
"""Batch86: translated ARM64 direct array copy followed by fresh shader-to-2D copy."""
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
PACKAGE="org.blacklab.armtexturelayerscopyordercontrol"
COMPONENT=PACKAGE+"/.ArmTextureLayersProbe"
FLAGS=("identityVerified","libraryLoaded","javaCallerRetained")
FIELDS=set(FLAGS)|{"outcome","native","trace","lastCompletedPhase","nativeDiagnostic"}
MAX_CHECK_SITE=64
DIAGNOSTIC_FIELDS={"lastCompletedPhase","failedArm","failedLocalPhase","failedCheck"}
NATIVE=["machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","arrayLimitsAdmitted","arrayTexturesCreated","allocatedLayers","arrayImmutableStorageVerified","arraySamplingStateVerified","layerUploads","uploadedBytes","framebufferNamesGenerated","layerAttachments","layerTargetChecks","targetTexturesCreated","targetAttachmentChecks","compiledShaders","linkedProgram","samplerUniformsLocated","vertexArrayCreated","samplerBindingsVerified","samplerDraws","samplerTargetClears","layerReadbacks","samplerReadbacks","arm","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","read4Matches","read4Hash","read5Matches","read5Hash","read6Matches","read6Hash","read7Matches","read7Hash","read0Palette0Matches","read0Palette1Matches","read0Palette2Matches","read0Palette3Matches","read1Palette0Matches","read1Palette1Matches","read1Palette2Matches","read1Palette3Matches","read2Palette0Matches","read2Palette1Matches","read2Palette2Matches","read2Palette3Matches","read3Palette0Matches","read3Palette1Matches","read3Palette2Matches","read3Palette3Matches","read4Palette0Matches","read4Palette1Matches","read4Palette2Matches","read4Palette3Matches","read5Palette0Matches","read5Palette1Matches","read5Palette2Matches","read5Palette3Matches","read6Palette0Matches","read6Palette1Matches","read6Palette2Matches","read6Palette3Matches","read7Palette0Matches","read7Palette1Matches","read7Palette2Matches","read7Palette3Matches","read0SentinelBytes","read1SentinelBytes","read2SentinelBytes","read3SentinelBytes","read4SentinelBytes","read5SentinelBytes","read6SentinelBytes","read7SentinelBytes","source2DToCopyMatches","preclear2DToCopyMatches","sampleToDirectArrayMatches","sampleToArrayCopyMatches","preclearArrayToCopyMatches","directArrayToCopyMatches","source2DBeforeAfterMatches","sampleBeforeAfterMatches","totalByteComparisons","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","copyTargetTexturesCreated","copyTargetChecks","copyBindingChecks","copyTargetClears","copies","copyReadbacks","noLayerFboBeforeInitialSamplingVerified","copyPreclearReadbacks","source2DReadbacks","copy2DCalls","copyArrayCalls","copy2DChangedBytes","copyArrayChangedBytes","arrayCopyBeforePostShaderVerified","copySourceTargetChecks","postArrayShaderBefore2DCopyVerified","eventCount"]
EXPECTED=[183,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,2,512,4,1,2,1,6,2,1,2,1,2,2,2,1,2,0,256,518825605,256,518825605,256,3389604805,256,518825605,256,518825605,256,3640637381,256,518825605,256,518825605,256,128,128,128,256,128,128,128,128,192,128,256,256,128,128,128,256,128,128,128,128,192,256,128,256,128,128,128,256,128,128,128,0,0,0,0,0,0,0,0,256,128,256,256,128,256,256,256,2048,1,11,1,1,1,1,1,1,1,7,4,2,2,2,1,2,1,1,1,128,128,1,2,1,33]
EXPECTED_LAYER1=[183,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,2,512,4,1,2,1,6,2,1,2,1,2,2,2,1,2,1,256,3605143557,256,3605143557,256,3640637381,256,3605143557,256,3605143557,256,3389604805,256,3605143557,256,3605143557,128,256,192,192,128,256,192,192,128,192,256,128,128,256,192,192,128,256,192,192,128,192,128,256,128,256,192,192,128,256,192,192,0,0,0,0,0,0,0,0,256,192,256,256,192,256,256,256,2048,1,11,1,1,1,1,1,1,1,7,4,2,2,2,1,2,1,1,1,64,64,1,2,1,33]
VARIABLE_MAX=[-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,256,4294967295,256,4294967295,256,4294967295,256,4294967295,256,4294967295,256,4294967295,256,4294967295,256,4294967295,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,256,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,256,256,-1,-1,-1,-1]
EPOCHS=[[0,0,3,0,0,2,0,0],[1,1,2,1,1,3,1,1]]
PAIR_KEYS=["source2DToCopyMatches","preclear2DToCopyMatches","sampleToDirectArrayMatches","sampleToArrayCopyMatches","preclearArrayToCopyMatches","directArrayToCopyMatches","source2DBeforeAfterMatches","sampleBeforeAfterMatches"]
PAIR_INDICES=[[4,6],[5,6],[0,1],[0,3],[2,3],[1,3],[4,7],[0,4]]
ARMS=("layer0","layer1")
TRACE=list(range(1,34))+list(range(35,68))
def pixels(epoch):
    out=bytearray()
    for y in range(8):
        for x in range(8):
            out.extend(((255,0,0,255) if x<4 else (0,255,0,255)) if epoch==0 else ((0,0,255,255) if y<4 else (255,255,255,255)) if epoch==1 else (255,0,255,255) if epoch==2 else (0,255,255,255))
    return out
def fnv(data):
    h=2166136261
    for b in data:h=((h^b)*16777619)&0xffffffff
    return h
def same(a,b):
    return sum(x==y for x,y in zip(a,b))
def expected_value(k,i,arm):
    return (EXPECTED if arm==0 else EXPECTED_LAYER1)[i]
def valid_arm(v,arm):
    if type(v) is not dict or set(v)!=set(NATIVE):return False
    for i,k in enumerate(NATIVE):
        maximum=VARIABLE_MAX[i]
        if not n.integer(v[k],0,0xffffffff):return False
        if maximum>=0:
            if v[k]>maximum:return False
        elif v[k]!=expected_value(k,i,arm):return False
    palettes=[pixels(p) for p in range(4)]
    for i,epoch in enumerate(EPOCHS[arm]):
        row=[v[f"read{i}Palette{p}Matches"] for p in range(4)]
        if row[epoch]!=v[f"read{i}Matches"]:return False
        if any(x+v[f"read{i}SentinelBytes"]>256 for x in row):return False
        for p in range(4):
            if row[p]==256 and (v[f"read{i}Hash"]!=fnv(palettes[p]) or row!=[same(palettes[p],q) for q in palettes]):return False
        for a in range(4):
            for b in range(a+1,4):
                d=256-same(palettes[a],palettes[b])
                if abs(row[a]-row[b])>d or row[a]+row[b]>512-d:return False
    for (a,b),k in zip(PAIR_INDICES,PAIR_KEYS):
        d=256-v[k]
        if any(abs(v[f"read{a}Palette{p}Matches"]-v[f"read{b}Palette{p}Matches"])>d for p in range(4)):return False
        if abs(v[f"read{a}SentinelBytes"]-v[f"read{b}SentinelBytes"])>d:return False
        if d==0 and v[f"read{a}Hash"]!=v[f"read{b}Hash"]:return False
        if v[f"read{a}Matches"]==256 and v[f"read{b}Matches"]==256 and v[k]!=same(palettes[EPOCHS[arm][a]],palettes[EPOCHS[arm][b]]):return False
    return v["copy2DChangedBytes"]+v["preclear2DToCopyMatches"]==256 and v["copyArrayChangedBytes"]+v["preclearArrayToCopyMatches"]==256
def complete_fields(r):
    v=r["native"]
    return (r["outcome"]=="diagnostic_complete" and all(r[k] is True for k in FLAGS) and r["trace"]==TRACE
        and type(v) is dict and set(v)==set(ARMS) and all(valid_arm(v[name],i) for i,name in enumerate(ARMS))
        and r["lastCompletedPhase"]==67 and r["nativeDiagnostic"] is None)
def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("diagnostic_complete","incomplete"),"app_category")
    tr=r["trace"];need(type(tr) is list and len(tr)<=66 and all(n.integer(v,1,67) for v in tr),"trace_shape")
    phase=r["lastCompletedPhase"];diag=r["nativeDiagnostic"]
    need(n.integer(phase,-1,67),"last_native_phase_shape")
    if diag is not None:
        need(type(diag) is dict and set(diag)==DIAGNOSTIC_FIELDS and n.integer(diag["lastCompletedPhase"],0,67)
             and diag["lastCompletedPhase"]==phase and n.integer(diag["failedArm"],0,1)
             and n.integer(diag["failedLocalPhase"],0,33) and phase==34*diag["failedArm"]+diag["failedLocalPhase"]
             and n.integer(diag["failedCheck"],1,MAX_CHECK_SITE) and r["outcome"]=="incomplete"
             and all(r[k] is True for k in FLAGS),"native_diagnostic_shape")
    if r["outcome"]=="incomplete":
        need(r["native"]=={} and tr==[],"incomplete_counters_rejected")
    else:need(complete_fields(r),"invalid_complete_diagnostic")
    return r
def diagnostic_pass(r,code):
    return code==-1 and complete_fields(r)
def exact_arm(v,arm):
    return valid_arm(v,arm) and all(v[k]==expected_value(k,i,arm) for i,k in enumerate(NATIVE))
def exact_reads(v,arm,indices):
    return valid_arm(v,arm) and all(v[f"read{i}Matches"]==256 for i in indices)
def source2d_exact(v,arm):
    return exact_reads(v,arm,(4,7))
def direct_exact(v,arm):
    return exact_reads(v,arm,(1,))
def preclears_exact(v,arm):
    return exact_reads(v,arm,(2,5))
def copy2d_exact(v,arm):
    return exact_reads(v,arm,(4,5,6,7))
def copy_array_exact(v,arm):
    return exact_reads(v,arm,(0,2,3))
def post_array_sampling_exact(v,arm):
    return exact_reads(v,arm,(4,))
def initial_sampling_exact(v,arm):
    return exact_reads(v,arm,(0,))
def full_pass(r,code):
    return diagnostic_pass(r,code) and all(exact_arm(r["native"][name],i) for i,name in enumerate(ARMS))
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
    valid=len(markers)<=71 and own_codes==len(markers)
    for i in markers[:71]:
        match=re.fullmatch(r"INSTRUMENTATION_STATUS: blacklabCheckpoint=(0|[1-9][0-9]?)",lines[i])
        if (not match or i+1>=len(lines) or lines[i+1]!="INSTRUMENTATION_STATUS_CODE: 100"
                or int(match.group(1))!=len(checkpoints) or int(match.group(1))>70):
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

def comparable_guest_admission(abi,kernel,api,abilist,bridge):
    # Same guest configuration as Batch85; ARM64-only ELF, selected package ABI and completed JNI observation are separately required.
    return abi=="x86_64" and kernel=="x86_64" and api=="35" and {"x86_64","arm64-v8a"}<=set(abilist.split(",")) and bridge=="libndk_translation.so"

def arm64_shared_elf(native):
    return len(native)>=64 and native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,183)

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
    def fixture(images,arm):
        v={k:expected_value(k,i,arm) for i,k in enumerate(NATIVE)}
        for i,epoch in enumerate(EPOCHS[arm]):
            v[f"read{i}Matches"]=same(images[i],pixels(epoch))
            v[f"read{i}Hash"]=fnv(images[i])
            for p in range(4):v[f"read{i}Palette{p}Matches"]=same(images[i],pixels(p))
            v[f"read{i}SentinelBytes"]=images[i].count(165)
        for (a,b),k in zip(PAIR_INDICES,PAIR_KEYS):v[k]=same(images[a],images[b])
        v["copy2DChangedBytes"]=256-v["preclear2DToCopyMatches"];v["copyArrayChangedBytes"]=256-v["preclearArrayToCopyMatches"]
        return v
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    def checkpoints(values):return "".join("INSTRUMENTATION_STATUS: blacklabCheckpoint="+str(i)+"\nINSTRUMENTATION_STATUS_CODE: 100\n" for i in values)
    images=[[pixels(e) for e in epochs] for epochs in EPOCHS]
    good={**{k:True for k in FLAGS},"outcome":"diagnostic_complete","trace":TRACE.copy(),"native":{name:fixture(images[i],i) for i,name in enumerate(ARMS)},"lastCompletedPhase":67,"nativeDiagnostic":None}
    assert full_pass(*parse_result(output(good)))
    alias=images[1].copy();alias[1]=pixels(0)
    mismatch=deepcopy(good);mismatch["native"]["layer1"]=fixture(alias,1)
    assert diagnostic_pass(*parse_result(output(mismatch))) and not full_pass(*parse_result(output(mismatch)))
    assert exact_arm(mismatch["native"]["layer0"],0) and not exact_arm(mismatch["native"]["layer1"],1)
    assert source2d_exact(mismatch["native"]["layer1"],1) and not direct_exact(mismatch["native"]["layer1"],1) and copy2d_exact(mismatch["native"]["layer1"],1) and copy_array_exact(mismatch["native"]["layer1"],1)
    alias_copy=images[1].copy();alias_copy[1]=pixels(0);alias_copy[3]=pixels(0)
    alias_both=deepcopy(good);alias_both["native"]["layer1"]=fixture(alias_copy,1)
    assert diagnostic_pass(*parse_result(output(alias_both))) and not full_pass(*parse_result(output(alias_both)))
    assert copy2d_exact(alias_both["native"]["layer1"],1) and post_array_sampling_exact(alias_both["native"]["layer1"],1)
    assert not direct_exact(alias_both["native"]["layer1"],1) and not copy_array_exact(alias_both["native"]["layer1"],1)
    assert alias_both["native"]["layer1"]["directArrayToCopyMatches"]==256
    wrong=images[0].copy();wrong[3]=wrong[2]
    v=fixture(wrong,0)
    assert preclears_exact(v,0) and copy2d_exact(v,0) and not copy_array_exact(v,0) and v["copyArrayChangedBytes"]==0 and post_array_sampling_exact(v,0)
    wrong=images[0].copy();wrong[6]=wrong[5]
    v=fixture(wrong,0)
    assert preclears_exact(v,0) and not copy2d_exact(v,0) and copy_array_exact(v,0) and v["copy2DChangedBytes"]==0
    wrong=images[1].copy();wrong[2]=pixels(0)
    assert not preclears_exact(fixture(wrong,1),1) and not copy_array_exact(fixture(wrong,1),1)
    post_shader_wrong=images[1].copy()
    for i in (4,6,7):post_shader_wrong[i]=pixels(0)
    v=fixture(post_shader_wrong,1)
    assert initial_sampling_exact(v,1) and direct_exact(v,1) and copy_array_exact(v,1) and not post_array_sampling_exact(v,1) and not copy2d_exact(v,1)
    retained_wrong=images[1].copy();retained_wrong[7]=pixels(0)
    v=fixture(retained_wrong,1)
    assert post_array_sampling_exact(v,1) and not source2d_exact(v,1) and not copy2d_exact(v,1)
    sentinel=images[1].copy();sentinel[7]=bytearray([165]*256)
    mismatch["native"]["layer1"]=fixture(sentinel,1)
    assert diagnostic_pass(*parse_result(output(mismatch))) and not full_pass(*parse_result(output(mismatch)))
    source=(HERE/"arm_texture_layers_probe.c").read_text()
    assert enum_identifiers_distinct(source) and not enum_identifiers_distinct(source.replace("SIDE=8","F_MACHINE=8"))
    assert sorted(int(x) for x in re.findall(r"\brequire_check\((\d+),",source))==list(range(1,MAX_CHECK_SITE+1))
    assert [int(x) for x in re.findall(r"\bmark\(&s,(\d+)\)",source)]==list(range(1,34))
    source_map=json.loads((HERE/"diagnostic_sites.json").read_text())
    assert [x["id"] for x in source_map["checks"]]==list(range(1,MAX_CHECK_SITE+1))
    assert source_map["readbackEpochs"]==["sample2D_initial","directArray","preclearArray","copyArray","sample2D_afterArrayCopy","preclear2D","copy2D","source2D_retained_after2DCopy"]
    assert source_map["expectedPaletteEpochsByArm"]==EPOCHS and source_map["pairIndices"]==PAIR_INDICES
    ordered=["attach_layer(&s,layerFbo,source,arm)","F_READ_1_HASH]=read_layer","F_READ_3_HASH]=copy_source","require_check(63,","F_READ_4_HASH]=draw_sample","require_check(64,","F_READ_6_HASH]=copy_source","F_READ_7_HASH]=read_pixels"]
    positions=[source.index(x) for x in ordered]
    assert positions==sorted(positions) and len(set(positions))==len(positions)
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for name in ARMS:
        x=deepcopy(good);x["native"].pop(name);cases.append(x)
        for k in NATIVE:
            x=deepcopy(good);x["native"][name].pop(k);cases.append(x)
            x=deepcopy(good);x["native"][name][k]=0x100000000;cases.append(x)
        for k,value in (("rawGlName",4),("rawPixelBytes",[165]),("samplerDraws",True),("read1Palette1Matches",255),("read0SentinelBytes",1),("read1Hash",1),("source2DToCopyMatches",257),("layerAttachments",4),("copyBindingChecks",3),("copySourceTargetChecks",1),("copyTargetChecks",4),("copyTargetClears",1),("copies",1),("copyReadbacks",1),("noLayerFboBeforeInitialSamplingVerified",0),("copyPreclearReadbacks",1),("source2DReadbacks",0),("copy2DCalls",0),("copyArrayCalls",0),("arrayCopyBeforePostShaderVerified",0),("postArrayShaderBefore2DCopyVerified",0),("copy2DChangedBytes",0),("copyArrayChangedBytes",0)):
            x=deepcopy(good);x["native"][name][k]=value;cases.append(x)
    x=deepcopy(good);x["native"]["layer0"],x["native"]["layer1"]=x["native"]["layer1"],x["native"]["layer0"];cases.append(x)
    for i in range(len(TRACE)):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(len(TRACE)-1):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2]);cases.append(x)
    rejected=1
    for x in cases:
        try:parse_result(output(x))
        except w.Blocked:rejected+=1
        else:raise AssertionError("invalid diagnostic accepted")
    for bad in (output(good,0),output(good)*2,output(good).replace('"machine": 183','"machine": 183, "machine": 183',1)):
        try:parse_result(bad)
        except (w.Blocked,ValueError):rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",trace=[],native={},lastCompletedPhase=50,nativeDiagnostic={"lastCompletedPhase":50,"failedArm":1,"failedLocalPhase":16,"failedCheck":1})
    assert not diagnostic_pass(*parse_result(output(partial,0)))
    stopped=classify_instrumentation(checkpoints(range(54))+output(partial,0))
    assert stopped["lastNativePhase"]==50 and diagnostic_consistent(partial,stopped)
    status=classify_instrumentation(checkpoints(range(71))+output(good))
    assert status["checkpointSequenceValid"] and status["checkpointCount"]==71 and status["lastNativePhase"]==67 and diagnostic_consistent(good,status)
    assert not diagnostic_consistent(good,stopped);rejected+=1
    for seq in ([1],[0,2],[0,0],list(range(72))):
        assert not classify_instrumentation(checkpoints(seq))["checkpointSequenceValid"];rejected+=1
    for bad in ("INSTRUMENTATION_STATUS_CODE: 100\n","INSTRUMENTATION_STATUS: blacklabCheckpoint=0\n"):
        assert not classify_instrumentation(bad)["checkpointSequenceValid"];rejected+=1
    for key,value in (("lastCompletedPhase",51),("failedArm",0),("failedLocalPhase",17),("failedCheck",0),("failedCheck",MAX_CHECK_SITE+1)):
        x=deepcopy(partial);x["nativeDiagnostic"][key]=value
        try:parse_result(output(x,0))
        except w.Blocked:rejected+=1
        else:raise AssertionError("invalid diagnostic accepted")
    x=deepcopy(partial);x["native"]={"layer0":good["native"]["layer0"]}
    try:parse_result(output(x,0))
    except w.Blocked:rejected+=1
    else:raise AssertionError("incomplete arms accepted")
    admitted=("x86_64","x86_64","35","x86_64,arm64-v8a","libndk_translation.so")
    assert comparable_guest_admission(*admitted)
    for i,bad in enumerate(("arm64-v8a","aarch64","34","x86_64","0")):
        changed=list(admitted);changed[i]=bad
        assert not comparable_guest_admission(*changed);rejected+=1
    assert not comparable_guest_admission("x86_64","x86_64","35","arm64-v8a","libndk_translation.so");rejected+=1
    assert selected_arm64("    primaryCpuAbi=arm64-v8a\n    secondaryCpuAbi=null\n")
    for bad in ("","primaryCpuAbi=x86_64\n","primaryCpuAbi=arm64-v8a\nprimaryCpuAbi=arm64-v8a\n"):
        assert not selected_arm64(bad);rejected+=1
    elf=bytearray(64);elf[:6]=b"\x7fELF\x02\x01";struct.pack_into("<HH",elf,16,3,183)
    assert arm64_shared_elf(elf)
    for off,value in ((4,1),(5,2),(16,2),(18,62)):
        changed=bytearray(elf);changed[off]=value
        assert not arm64_shared_elf(changed);rejected+=1
    assert not arm64_shared_elf(elf[:19]);rejected+=1
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "twoFreshContextArmReportsRequired":True,"bothLayerControlsRequired":True,"source2DDirectArrayCopyAndPostArraySamplingSeparated":True,"distinctCopyReadFramebufferAndDestinationTextureGuardsRequired":True,"measuredPreclearAndChangedBytesRequired":True,"copySourceTargetChecksRequired":True,"arrayCopyBeforePostShaderAndShaderBefore2DCopyRequired":True,
        "independentPaletteMatrixVerified":True,"pixelMismatchCompletionAcceptedWithoutExactPass":True,
        "sentinelAndPairComparisonBoundsVerified":True,"strictOperationGuardsRequired":True,
        "priorAcceptanceNotPromoted":True,"translatedArm64ElfAndPackageAdmissionRequired":True,"comparableGuestConfigurationRequired":True,"enumNamespaceCollisionRejected":True,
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
    lib=root/"libblackarmtexturelayerscopyordercontrol.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang"
    need(compiler.is_file() and os.access(compiler,os.X_OK),"arm64_compiler_unavailable")
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackarmtexturelayerscopyordercontrol.so",
           HERE/"arm_texture_layers_probe.c","-lEGL","-lGLESv3","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(arm64_shared_elf(native),
         "jni_shared_elf_identity")
    dynamic=w.run([compiler.parent/"llvm-readelf","-d",lib],timeout=30).stdout
    needed=re.findall(r"\(NEEDED\).*?\[([^\]]+)\]",dynamic)
    need(needed.count("libEGL.so")==1 and needed.count("libGLESv3.so")==1,"egl_gles3_dependencies_missing_or_ambiguous")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/arm64-v8a/libblackarmtexturelayerscopyordercontrol.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Translated ARM64 ES3 Texture Layers"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/arm64-v8a/libblackarmtexturelayerscopyordercontrol.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":183,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,"eglGles3DependenciesVerified":True,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_translated_arm64_texture_layers_copy_order_control",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "nativeEs3PbufferContextVerified":False,"nativeArrayLayerStorageVerified":False,"nativeLayerAttachmentSwitchingVerified":False,"nativeSelectiveLayerUpdateVerified":False,"nativeArraySamplerPixelsVerified":False,"nativeTextureLayerRetirementVerified":False,
            "nativeWindowPresentationVerified":False,"physicalGpuVerified":False,"crossContextSharingVerified":False,"arbitraryVertexFormatsVerified":False,"arrayMipmappingVerified":False,"arrayFilteringVerified":False,"textureLayerPerformanceVerified":False,"generalEs3CompatibilityVerified":False,
            "gameTextureLayerPathTested":False,"rawGlNamesRetained":False,"rawPixelBytesRetained":False,
            "appResultObserved":False,"probeCompleted":False,"diagnosticCompleted":False,"batch86Layer0Exact":False,"batch86Layer1Exact":False,"batch86BothExact":False,"batch75AcceptanceRemainsFalse":True,"batch76ExactAcceptanceRemainsFalse":True,"batch77ExactAcceptanceRemainsFalse":True,"batch78ExactAcceptanceRemainsFalse":True,"batch79ExactAcceptanceRemainsFalse":True,"batch80ExactAcceptanceRemainsFalse":True,"batch81ExactAcceptanceRemainsFalse":True,"batch82ExactAcceptanceRemainsFalse":True,"batch83ExactAcceptanceRemainsFalse":True,"batch84ExactAcceptanceRemainsFalse":True,"batch85ExactAcceptanceRemainsFalse":True,"allOperationGuardsCompleted":False,"comparableGuestConfigurationVerified":False,"translatedArm64CopyOrderControlCompleted":False,"translationCausationEstablished":False,"batch86Source2DExact":False,"batch86DirectArrayExact":False,"batch86PreclearsExact":False,"batch86Copy2DExact":False,"batch86CopyArrayExact":False,"batch86PostArraySamplingExact":False,"batch86InitialSamplingExact":False,"batch86PerArmStageExact":{},
            "instrumentationDiagnosticEnabled":True,"rawInstrumentationOutputRetained":False,
            "arm64InstallAttempted":False,"installedArm64AbiSelected":False,"batch86ExactTextureLayersVerified":False,
            "nativeArmGuestBootVerified":False,"translationPerformanceVerified":False,"rawProcessIdsRetained":False,
            "libpulseRepair":{"attempted":False,"installAttempted":False,"verified":False}}
    rc=1; stage="host_admission"
    try:
        need(w.hosted_repair_allowed(),"exact_hosted_lab_branch_required")
        need(Path("/dev/kvm").is_char_device(),"kvm_device_missing")
        with tempfile.TemporaryDirectory(prefix="black-arm-layer-copy-order-control-") as tmp:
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
                w.run(["avdmanager","create","avd","--force","--name","black_arm_layer_copy_order_control",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_arm_layer_copy_order_control","-port",serial.split("-")[1],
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
                stage="comparable_guest_configuration"
                abilist=w.adb(serial,"shell","getprop","ro.product.cpu.abilist").stdout.strip()
                bridge=w.adb(serial,"shell","getprop","ro.dalvik.vm.native.bridge").stdout.strip()
                report["comparableGuestConfiguration"]={"x86_64AbiAdvertised":"x86_64" in abilist.split(","),"arm64AbiAdvertised":"arm64-v8a" in abilist.split(","),
                    "bridgeMatchesExpected":bridge=="libndk_translation.so"}
                need(comparable_guest_admission(abi,kernel,api,abilist,bridge),"comparable_guest_configuration_not_admitted")
                report["comparableGuestConfigurationVerified"]=True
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
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=240,check=False)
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
                need(status["checkpointCount"]==71 and not status["processCrashMarkerObserved"] and not status["instrumentationFailedMarkerObserved"] and status["completionCodeCategory"]=="success" and status["reportMarkerCategory"]=="single_candidate","complete_checkpoint_sequence_required")
                exact=full_pass(app,code)
                report["diagnosticCompleted"]=True
                report["translatedArm64CopyOrderControlCompleted"]=True
                report["allOperationGuardsCompleted"]=True
                report["batch86Layer0Exact"]=exact_arm(app["native"]["layer0"],0)
                report["batch86Layer1Exact"]=exact_arm(app["native"]["layer1"],1)
                report["batch86BothExact"]=exact
                report["nativeEs3PbufferContextVerified"]=True
                report["nativeArrayLayerStorageVerified"]=True
                report["nativeLayerAttachmentSwitchingVerified"]=True
                per_arm={name:{"source2DExact":source2d_exact(app["native"][name],i),"directArrayExact":direct_exact(app["native"][name],i),"preclearsExact":preclears_exact(app["native"][name],i),"copy2DExact":copy2d_exact(app["native"][name],i),"copyArrayExact":copy_array_exact(app["native"][name],i),"postArraySamplingExact":post_array_sampling_exact(app["native"][name],i),"initialSamplingExact":initial_sampling_exact(app["native"][name],i)} for i,name in enumerate(ARMS)}
                report["batch86PerArmStageExact"]=per_arm
                for key in ("source2DExact","directArrayExact","preclearsExact","copy2DExact","copyArrayExact","postArraySamplingExact","initialSamplingExact"):
                    report["batch86"+key[0].upper()+key[1:]]=all(v[key] for v in per_arm.values())
                report["nativeArraySamplerPixelsVerified"]=all(exact_reads(app["native"][name],i,(0,4)) for i,name in enumerate(ARMS))
                report["nativeTextureLayerRetirementVerified"]=True
                report["probeCompleted"]=True
                report["batch86ExactTextureLayersVerified"]=exact
                report["outcome"]="translated_arm64_texture_layer_copy_order_control_completed_both_exact" if exact else "translated_arm64_texture_layer_copy_order_control_completed_pixel_mismatch"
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
