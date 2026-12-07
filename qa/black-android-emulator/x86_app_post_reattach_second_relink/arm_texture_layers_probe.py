#!/usr/bin/env python3
"""Native x86_64 sequential isolated relink of A after shared shader reattachment, B retained."""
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
PACKAGE="org.blacklab.x86secondrelink"
COMPONENT=PACKAGE+"/.ArmTextureLayersProbe"
FLAGS=("identityVerified","libraryLoaded","javaCallerRetained")
FIELDS=set(FLAGS)|{"outcome","native","trace","lastCompletedPhase","nativeDiagnostic","outputQueries"}
QUERY_FIELDS=["uniformActiveLocationCategory","uniformActiveErrorCategory","uniformAbsentLocationCategory","uniformAbsentErrorCategory","attributeActiveLocationCategory","attributeActiveErrorCategory","attributeAbsentLocationCategory","attributeAbsentErrorCategory","fragmentActiveLocationCategory","fragmentActiveErrorCategory","fragmentAbsentLocationCategory","fragmentAbsentErrorCategory","activeUniformCountCategory","activeUniformCountErrorCategory","activeUniformMaxNameLengthCategory","activeUniformMaxNameLengthErrorCategory","activeUniformReturnedLengthCategory","activeUniformSizeCategory","activeUniformTypeCategory","activeUniformNameMatchCategory","activeUniformBufferGuardCategory","activeUniformEnumerationErrorCategory","activeUniformRequeryLocationCategory","activeUniformRequeryExactLocationCategory","activeUniformRequeryErrorCategory","activeAttributeCountCategory","activeAttributeCountErrorCategory","activeAttributeMaxNameLengthCategory","activeAttributeMaxNameLengthErrorCategory","activeAttributeReturnedLengthCategory","activeAttributeSizeCategory","activeAttributeTypeCategory","activeAttributeNameMatchCategory","activeAttributeBufferGuardCategory","activeAttributeEnumerationErrorCategory","activeAttributeRequeryLocationCategory","activeAttributeRequeryExactLocationCategory","activeAttributeRequeryErrorCategory","arrayZeroLocationCategory","arrayZeroAliasCategory","arrayZeroErrorCategory","arrayOneLocationCategory","arrayOneDistinctCategory","arrayOneErrorCategory","arrayOutOfRangeLocationCategory","arrayOutOfRangeErrorCategory"]
ENUM_FIELDS=QUERY_FIELDS[12:38]
ARRAY_FIELDS=QUERY_FIELDS[38:]
ARRAY_MAX=[5,2,2,5,2,2,5,2]
ARRAY_SITE=59
ENUM_MAX=[4,2,4,2,3,2,2,2,2,2,5,2,2]
ENUM_STAGES=((0,2),(2,4),(4,10),(10,13))
ENUM_SITES=[9,10,11,12]
ENUM_CONTEXT_SITE=58
MINOR_SITE=47
QUERY_PREFIXES=["uniformActive","uniformAbsent","attributeActive","attributeAbsent","fragmentActive","fragmentAbsent"]
MAX_CHECK_SITE=143
ISOLATION_SITES=[24,25,26,27,28,75]
PAIR_SITES=[20,21,74]
RELINK_SITES=list(range(76,144))
DIAGNOSTIC_FIELDS={"lastCompletedPhase","failedCheck"}
NATIVE=tuple(["machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","mrtLimitsAdmitted","framebufferCreated","targetTexturesCreated","targetRoutingChecks","rasterStateVerified","compiledShaders","linkedPrograms","vertexArrayCreated","queryAttempts","queryNoErrorCount","initialDraws","returnedFirstProgramDraws","targetClears","readbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","totalByteComparisons","disabledTargetBytes","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","uniformWrites","uniformReadbackMatches","vertexBufferCreated","vertexAttributeVerified","activeInterfaceCountsVerified","activeInterfaceMaxNameLengthsVerified","activeInterfaceRecordsVerified","enumeratedLocationsVerified","arrayLocationsVerified","inactiveProgramElementReadbacks","bulkUniformCalls","bulkUniformElementsReadbacks","read4Matches","read4Hash","read5Matches","read5Hash","programIsolationChecks","currentProgramElementReadbacks","secondProgramDraws","secondProgramLocationsVerified","returnedFirstProgramVerified","distinctProgramsVerified","matchingShaderAttachments","read6Matches","read6Hash","read7Matches","read7Hash","read8Matches","read8Hash","read9Matches","read9Hash","read10Matches","read10Hash","read11Matches","read11Hash","read12Matches","read12Hash","read13Matches","read13Hash","preRelinkProgramStateChecks","preRelinkElementReadbacks","isolatedRelinkCalls","postRelinkProgramStateChecks","freshLocationChecks","retainedLocationChecks","zeroElementReadbacks","zeroComponentsVerified","retainedElementReadbacks","retainedBindingVerified","retainedBeforeUploadDraws","zeroBeforeUploadDraws","updatedProgramDraws","retainedAfterUploadDraws","preclearBytes","preclearHash","positiveRelinkUploads","positiveRelinkElementReadbacks","fragmentSourceChecks","sharedFragmentRecompiles","postRelinkDetachCalls","postDetachBindingChecks","postDetachProgramStateChecks","postDetachShaderStateChecks","postDetachLocationChecks","postDetachElementReadbacks","reattachCalls","reattachStateChecks","reattachShaderChecks","reattachGuardChecks","reattachADraws","reattachBDraws","read14Matches","read14Hash","read15Matches","read15Hash","read16Matches","read16Hash","read17Matches","read17Hash","secondRelinkCalls","secondRelinkStateChecks","secondRelinkShaderChecks","secondRelinkGuardChecks","secondFreshLocationChecks","secondPreclearBytes","secondPreclearHash","secondRetainedBeforeDraws","secondZeroDraws","secondPositiveDraws","secondRetainedAfterDraws","read18Matches","read18Hash","read19Matches","read19Hash","read20Matches","read20Hash","read21Matches","read21Hash","read22Matches","read22Hash","read23Matches","read23Hash","read24Matches","read24Hash","read25Matches","read25Hash","eventCount"])
EXPECTED=[62,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,53,1,2,2,1,6,6,1,1,26,26,256,2220020165,256,1946587589,256,4056601029,256,1946587589,6656,3328,1,9,1,1,1,1,1,1,4,8,1,13,2,2,2,2,1,4,4,8,256,2220020165,256,1946587589,2,4,1,1,1,1,2,256,2220020165,256,1946587589,256,2464626629,256,1946587589,256,167740357,256,1946587589,256,2220020165,256,1946587589,2,4,1,2,1,1,2,8,4,1,1,1,1,1,256,1645400517,1,2,2,1,1,2,4,4,14,28,1,4,4,4,1,1,256,2220020165,256,1946587589,256,167740357,256,1946587589,1,6,6,6,1,256,1645400517,1,1,1,1,256,167740357,256,1946587589,256,2464626629,256,1946587589,256,3043829189,256,1946587589,256,167740357,256,1946587589,29]
TRACE=list(range(1,30))
QUERY_ERROR_SITE=54
UNIFORM_CONTROL_SITE=55
ATTRIBUTE_CONTROL_SITE=56
FRAGMENT_RANGE_SITE=57
QUERY_CONTEXT_SITE=53
def enum_expected(q,group):
    return [2,1,1,1,1,1,1,1,1,1,q[QUERY_FIELDS[0 if group==0 else 4]],1,1]

def enum_values(q,group):
    return [q[k] for k in ENUM_FIELDS[group*13:(group+1)*13]]

def enum_progress(q):
    # A single contiguous prefix of complete, bounded stages. At most one failed stage.
    prior=q[QUERY_FIELDS[0]]!=0
    progress=[]
    for group in range(2):
        values=enum_values(q,group);expected=enum_expected(q,group)
        for index,(a,b) in enumerate(ENUM_STAGES):
            seen=values[a]!=0
            if any((x!=0)!=seen for x in values[a:b]) or (seen and not prior):return None
            passed=seen and values[a:b]==expected[a:b]
            if seen:progress.append((group,index,passed))
            prior=passed
    return progress

def valid_queries(q):
    if type(q) is not dict or set(q)!=set(QUERY_FIELDS):return False
    if not all(n.integer(q[k],0,5 if k.endswith("LocationCategory") else 2) for k in QUERY_FIELDS[:12]):return False
    if not all(n.integer(q[k],0,ENUM_MAX[i%13]) for i,k in enumerate(ENUM_FIELDS)):return False
    observed=q[QUERY_FIELDS[0]]!=0
    if not all((q[k+"LocationCategory"]!=0)==observed and (q[k+"ErrorCategory"]!=0)==observed for k in QUERY_PREFIXES):return False
    progress=enum_progress(q)
    if progress is None:return False
    values=[q[k] for k in ARRAY_FIELDS]
    if not all(n.integer(v,0,m) for v,m in zip(values,ARRAY_MAX)):return False
    seen=values[0]!=0
    if any((v!=0)!=seen for v in values):return False
    return not seen or (len(progress)==8 and all(stage[2] for stage in progress))

def array_locations_match(q):
    if not valid_queries(q):return None
    values=[q[k] for k in ARRAY_FIELDS]
    if not all(values):return None
    zero,alias,zero_error,one,distinct,one_error,outside,outside_error=values
    return (zero==q[QUERY_FIELDS[0]] and zero in (2,3,4) and one in (2,3,4)
        and (one!=zero or zero==4) and alias==zero_error==distinct==one_error==outside==outside_error==1)

def enumeration_match(q,group):
    if not valid_queries(q):return None
    values=enum_values(q,group)
    if not all(values):return None
    return values==enum_expected(q,group)

def group_match(q,start):
    if not valid_queries(q) or any(q[k+"ErrorCategory"]!=1 for k in QUERY_PREFIXES[start:start+2]):return None
    a,b=[q[k+"LocationCategory"] for k in QUERY_PREFIXES[start:start+2]]
    return (a in (2,3,4) if start==0 else a==3 if start==2 else a==2) and b==1

def no_query_errors(q):
    return valid_queries(q) and all(q[k+"ErrorCategory"]==1 for k in QUERY_PREFIXES)

def fragment_range(q):
    return valid_queries(q) and all(q[k+"LocationCategory"] in (1,2,3,4) for k in QUERY_PREFIXES[4:])

def linked_queries_match(q):
    return no_query_errors(q) and group_match(q,0) is True and group_match(q,2) is True and fragment_range(q)

def complete_queries(q):
    return linked_queries_match(q) and enumeration_match(q,0) is True and enumeration_match(q,1) is True and array_locations_match(q) is True

def query_diagnostic_consistent(q,phase,diag,native):
    if q is None:return diag is None and not native and phase<14
    if not valid_queries(q):return False
    observed=q[QUERY_FIELDS[0]]!=0
    progress=enum_progress(q)
    if observed and phase<14:return False
    if progress and (phase<15 or not linked_queries_match(q)):return False
    if any(q[k] for k in ARRAY_FIELDS) and (phase<15 or not linked_queries_match(q)):return False
    if phase>=15 and not linked_queries_match(q):return False
    if phase>=16 and not complete_queries(q):return False
    if native and not complete_queries(q):return False
    if diag is not None:
        site=diag["failedCheck"]
        if site==MINOR_SITE:return phase==8 and not observed
        if site==QUERY_CONTEXT_SITE:return phase==14 and not observed
        if site==QUERY_ERROR_SITE:return phase==14 and observed and not no_query_errors(q)
        if site==UNIFORM_CONTROL_SITE:return phase==14 and no_query_errors(q) and group_match(q,0) is False
        if site==ATTRIBUTE_CONTROL_SITE:return phase==14 and no_query_errors(q) and group_match(q,0) is True and group_match(q,2) is False
        if site==FRAGMENT_RANGE_SITE:return phase==14 and no_query_errors(q) and group_match(q,0) is True and group_match(q,2) is True and not fragment_range(q)
        if site==ENUM_CONTEXT_SITE:return phase==15 and not progress
        if site in ENUM_SITES:return phase==15 and bool(progress) and progress[-1][1]==ENUM_SITES.index(site) and not progress[-1][2]
        if site==ARRAY_SITE:return phase==15 and array_locations_match(q) is False
        if site in ISOLATION_SITES:return phase==19 and complete_queries(q)
        if site in PAIR_SITES:return phase==16 and complete_queries(q)
        if site in RELINK_SITES:return phase==22 and complete_queries(q)
        if phase==15 and progress:return False
        if phase==14 and observed:return False
    return True

def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("pass","incomplete"),"app_category")
    tr=r["trace"];need(type(tr) is list and len(tr)<=29 and all(n.integer(v,1,29) for v in tr),"trace_shape")
    native=r["native"];need(type(native) is dict and set(native)<=set(NATIVE)
        and all(n.integer(v,0,0xffffffff) for v in native.values()),"native_shape")
    phase=r["lastCompletedPhase"];diag=r["nativeDiagnostic"]
    need(n.integer(phase,-1,29),"last_native_phase_shape")
    if diag is not None:
        need(type(diag) is dict and set(diag)==DIAGNOSTIC_FIELDS
             and n.integer(diag["lastCompletedPhase"],0,29) and diag["lastCompletedPhase"]==phase
             and n.integer(diag["failedCheck"],1,MAX_CHECK_SITE)
             and r["outcome"]=="incomplete" and not native and not tr
             and all(r[k] is True for k in FLAGS),"native_diagnostic_shape")
    need(query_diagnostic_consistent(r["outputQueries"],phase,diag,native),"interface_query_shape_or_phase")
    return r

def full_pass(r,code):
    v=r["native"]
    return (code==-1 and r["outcome"]=="pass" and all(r[k] is True for k in FLAGS) and r["trace"]==TRACE
        and set(v)==set(NATIVE) and [v[k] for k in NATIVE]==EXPECTED
        and r["lastCompletedPhase"]==29 and r["nativeDiagnostic"] is None and complete_queries(r["outputQueries"]))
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
    valid=len(markers)<=33 and own_codes==len(markers)
    for i in markers[:33]:
        match=re.fullmatch(r"INSTRUMENTATION_STATUS: blacklabCheckpoint=(0|[1-9][0-9]?)",lines[i])
        if (not match or i+1>=len(lines) or lines[i+1]!="INSTRUMENTATION_STATUS_CODE: 100"
                or int(match.group(1))!=len(checkpoints) or int(match.group(1))>32):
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
def selected_x86_64(text):
    return re.findall(r"(?m)^\s*primaryCpuAbi=(\S+)\s*$",text)==["x86_64"]

def native_guest_admission(abi,kernel,api,abilist):
    return abi=="x86_64" and kernel=="x86_64" and api=="35" and abilist.split(",")[0]=="x86_64"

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
    return len(names)==len(set(names)) and set(re.findall(r"\bF_[A-Z0-9_]+\b",source)).issubset(names)

def self_test():
    from copy import deepcopy
    from itertools import product
    good={**{k:True for k in FLAGS},"outcome":"pass","trace":TRACE.copy(),"native":dict(zip(NATIVE,EXPECTED)),"lastCompletedPhase":29,"nativeDiagnostic":None,"outputQueries":{"uniformActiveLocationCategory":2,"uniformActiveErrorCategory":1,"uniformAbsentLocationCategory":1,"uniformAbsentErrorCategory":1,"attributeActiveLocationCategory":3,"attributeActiveErrorCategory":1,"attributeAbsentLocationCategory":1,"attributeAbsentErrorCategory":1,"fragmentActiveLocationCategory":2,"fragmentActiveErrorCategory":1,"fragmentAbsentLocationCategory":1,"fragmentAbsentErrorCategory":1,"activeUniformCountCategory":2,"activeUniformCountErrorCategory":1,"activeUniformMaxNameLengthCategory":1,"activeUniformMaxNameLengthErrorCategory":1,"activeUniformReturnedLengthCategory":1,"activeUniformSizeCategory":1,"activeUniformTypeCategory":1,"activeUniformNameMatchCategory":1,"activeUniformBufferGuardCategory":1,"activeUniformEnumerationErrorCategory":1,"activeUniformRequeryLocationCategory":2,"activeUniformRequeryExactLocationCategory":1,"activeUniformRequeryErrorCategory":1,"activeAttributeCountCategory":2,"activeAttributeCountErrorCategory":1,"activeAttributeMaxNameLengthCategory":1,"activeAttributeMaxNameLengthErrorCategory":1,"activeAttributeReturnedLengthCategory":1,"activeAttributeSizeCategory":1,"activeAttributeTypeCategory":1,"activeAttributeNameMatchCategory":1,"activeAttributeBufferGuardCategory":1,"activeAttributeEnumerationErrorCategory":1,"activeAttributeRequeryLocationCategory":3,"activeAttributeRequeryExactLocationCategory":1,"activeAttributeRequeryErrorCategory":1,"arrayZeroLocationCategory":2,"arrayZeroAliasCategory":1,"arrayZeroErrorCategory":1,"arrayOneLocationCategory":3,"arrayOneDistinctCategory":1,"arrayOneErrorCategory":1,"arrayOutOfRangeLocationCategory":1,"arrayOutOfRangeErrorCategory":1}}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    def checkpoints(values):return "".join("INSTRUMENTATION_STATUS: blacklabCheckpoint="+str(i)+"\nINSTRUMENTATION_STATUS_CODE: 100\n" for i in values)
    assert full_pass(*parse_result(output(good)))
    java=(HERE/"ArmTextureLayersProbe.java").read_text()
    def java_oracle(s):
        f=re.findall(r'static final String\[\] FIELDS=\{([^{}]+)\};',s)
        q=re.findall(r'static final String\[\] QUERY_FIELDS=\{([^{}]+)\};',s)
        e=re.findall(r'static final long\[\] EXPECTED=\{([^{}]+)\};',s)
        if len(f)!=1 or len(q)!=1 or len(e)!=1:return False
        names=re.findall(r'"([A-Za-z][A-Za-z0-9]*)"',f[0])
        queries=re.findall(r'"([A-Za-z][A-Za-z0-9]*)"',q[0])
        tokens=[v.strip() for v in e[0].split(",")]
        return (tuple(names)==NATIVE and queries==QUERY_FIELDS and len(tokens)==len(EXPECTED)
            and all(re.fullmatch(r'(0|[1-9][0-9]*)(L)?',v) for v in tokens)
            and [int(v.rstrip("L")) for v in tokens]==EXPECTED
            and all(v<=2147483647 or t.endswith("L") for v,t in zip(EXPECTED,tokens)))
    assert java_oracle(java)
    rejected=0
    for old,new in (("2220020165L","2220020165"),("2220020165L","399059433"),('"machine","pointerBytes"','"pointerBytes","machine"'),("EXPECTED={62,8,","EXPECTED={62,8,8,"),('"uniformActiveLocationCategory"','"fakeCategory"')):
        mutant=java.replace(old,new,1);assert mutant!=java and not java_oracle(mutant);rejected+=1
    colors=[[32,96,160,224],[8,40,72,104],[112,48,176,208],[8,40,72,104],[32,96,160,224],[8,40,72,104],[32,96,160,224],[8,40,72,104],[0,0,0,255],[8,40,72,104],[120,104,24,255],[8,40,72,104],[32,96,160,224],[8,40,72,104],[32,96,160,224],[8,40,72,104],[120,104,24,255],[8,40,72,104],[120,104,24,255],[8,40,72,104],[0,0,0,255],[8,40,72,104],[200,152,44,255],[8,40,72,104],[120,104,24,255],[8,40,72,104]]
    def fnv(data):
        h=2166136261
        for b in data:h=((h^b)*16777619)&0xffffffff
        return h
    images=[bytes(color)*64 for color in colors];v=good["native"]
    assert images[0]==images[4]==images[6]==images[12]==images[14] and images[10]==images[16]==images[18]==images[24] and images[20]==images[8] and images[22]!=images[0] and images[22]!=images[10] and images[8]==bytes([0,0,0,255])*64 and all(images[1]==images[i] for i in range(1,26,2)) and all(a!=b for a,b in zip(images[0],images[2])) and images[10]!=images[0] and images[10]!=images[2]
    assert [fnv(img) for img in images]==[v[f"read{i}Hash"] for i in range(26)]
    assert all(v[f"read{i}Matches"]==256 for i in range(26)) and v["totalByteComparisons"]==6656 and v["disabledTargetBytes"]==3328
    assert v["compiledShaders"]==2 and v["linkedPrograms"]==2 and v["initialDraws"]==v["returnedFirstProgramDraws"]==v["secondProgramDraws"]==v["retainedBeforeUploadDraws"]==v["zeroBeforeUploadDraws"]==v["updatedProgramDraws"]==v["retainedAfterUploadDraws"]==1
    assert v["readbacks"]==v["targetClears"]==26 and v["queryAttempts"]==v["queryNoErrorCount"]==6
    assert v["uniformWrites"]==4 and v["uniformReadbackMatches"]==8 and v["bulkUniformCalls"]==4 and v["bulkUniformElementsReadbacks"]==8 and v["vertexAttributeVerified"]==13 and v["programIsolationChecks"]==2 and v["currentProgramElementReadbacks"]==4 and v["secondProgramLocationsVerified"]==1 and v["returnedFirstProgramVerified"]==1 and v["glErrorsAbsent"]==1 and v["arrayLocationsVerified"]==1 and v["inactiveProgramElementReadbacks"]==4 and v["vertexBufferCreated"]==1 and v["targetRoutingChecks"]==53 and v["glObjectsDeleted"]==9 and v["distinctProgramsVerified"]==1 and v["matchingShaderAttachments"]==2 and v["preRelinkProgramStateChecks"]==2 and v["preRelinkElementReadbacks"]==4 and v["isolatedRelinkCalls"]==1 and v["postRelinkProgramStateChecks"]==2 and v["freshLocationChecks"]==1 and v["retainedLocationChecks"]==1 and v["zeroElementReadbacks"]==2 and v["zeroComponentsVerified"]==8 and v["retainedElementReadbacks"]==4 and v["retainedBindingVerified"]==1 and v["retainedBeforeUploadDraws"]==1 and v["zeroBeforeUploadDraws"]==1 and v["updatedProgramDraws"]==1 and v["retainedAfterUploadDraws"]==1 and v["preclearBytes"]==256 and v["preclearHash"]==1645400517 and v["positiveRelinkUploads"]==1 and v["positiveRelinkElementReadbacks"]==2 and v["fragmentSourceChecks"]==2 and v["sharedFragmentRecompiles"]==1 and v["postRelinkDetachCalls"]==1 and v["postDetachBindingChecks"]==2 and v["postDetachProgramStateChecks"]==4 and v["postDetachShaderStateChecks"]==4 and v["postDetachLocationChecks"]==14 and v["postDetachElementReadbacks"]==28 and v["reattachCalls"]==1 and v["reattachStateChecks"]==4 and v["reattachShaderChecks"]==4 and v["reattachGuardChecks"]==4 and v["reattachADraws"]==1 and v["reattachBDraws"]==1 and v["secondRelinkCalls"]==1 and v["secondRelinkStateChecks"]==6 and v["secondRelinkShaderChecks"]==6 and v["secondRelinkGuardChecks"]==6 and v["secondFreshLocationChecks"]==1 and v["secondPreclearBytes"]==256 and v["secondPreclearHash"]==1645400517 and v["secondRetainedBeforeDraws"]==1 and v["secondZeroDraws"]==1 and v["secondPositiveDraws"]==1 and v["secondRetainedAfterDraws"]==1
    assert v["activeInterfaceCountsVerified"]==v["activeInterfaceMaxNameLengthsVerified"]==v["activeInterfaceRecordsVerified"]==v["enumeratedLocationsVerified"]==2
    source=(HERE/"arm_texture_layers_probe.c").read_text()
    source_map=json.loads((HERE/"diagnostic_sites.json").read_text())
    def source_checks(s):
        items=[]
        for m in re.finditer(r"\brequire_check\((\d+),",s):
            start=m.end();end=start;depth=1
            while end<len(s) and depth:
                if s[end]=="(":depth+=1
                elif s[end]==")":depth-=1
                end+=1
            if depth:raise AssertionError("unclosed check")
            items.append({"id":int(m[1]),"expression":re.sub(r"\s+","",s[start:end-1])})
        return items
    baseline_bytes=(HERE.parent/"x86_app_post_relink_shader_reattach"/"arm_texture_layers_probe.c").read_bytes()
    assert hashlib.sha1(b"blob "+str(len(baseline_bytes)).encode("ascii")+b"\x00"+baseline_bytes).hexdigest()=="fd581e921f507d56b7d497842d5537451e7778f3"
    expected_source=baseline_bytes.decode("utf-8")
    replacements=[["/* Batch137 reattach same live shared fragment to inactive B without relink or upload; draw both retained executables. */","/* Batch138 sequential relink of previously retained A after same live shader reattachment; B remains current and retains arrays. */"],["F_READ_17_HASH, F_EVENT_COUNT, F_FIELD_COUNT","F_READ_17_HASH, F_SECOND_RELINK_CALLS, F_SECOND_RELINK_STATE_CHECKS, F_SECOND_RELINK_SHADER_CHECKS, F_SECOND_RELINK_GUARD_CHECKS, F_SECOND_FRESH_LOCATION_CHECKS, F_SECOND_PRECLEAR_BYTES, F_SECOND_PRECLEAR_HASH, F_SECOND_RETAINED_BEFORE_DRAWS, F_SECOND_ZERO_DRAWS, F_SECOND_POSITIVE_DRAWS, F_SECOND_RETAINED_AFTER_DRAWS, F_READ_18_MATCHES, F_READ_18_HASH, F_READ_19_MATCHES, F_READ_19_HASH, F_READ_20_MATCHES, F_READ_20_HASH, F_READ_21_MATCHES, F_READ_21_HASH, F_READ_22_MATCHES, F_READ_22_HASH, F_READ_23_MATCHES, F_READ_23_HASH, F_READ_24_MATCHES, F_READ_24_HASH, F_READ_25_MATCHES, F_READ_25_HASH, F_EVENT_COUNT, F_FIELD_COUNT"],["static void verify_isolated_preclear(State *s){","static void verify_second_relink_pair(State *s,GLuint a,GLuint b,GLuint vert,GLuint frag,GLuint current,int writes){\n    require_check(131,a!=b&&glIsProgram(a)&&glIsProgram(b)&&(GLuint)get_int(GL_CURRENT_PROGRAM)==current&&(current==a||current==b)&&s->v[F_REATTACH_CALLS]==1&&s->v[F_POST_RELINK_DETACH_CALLS]==1&&s->v[F_ISOLATED_RELINK_CALLS]==1&&s->v[F_SECOND_RELINK_CALLS]==1&&s->v[F_UNIFORM_WRITES]==writes&&(writes==3||writes==4));gl_ok();\n    const GLuint programs[2]={a,b},shaders[2]={vert,frag};\n    const GLenum types[2]={GL_VERTEX_SHADER,GL_FRAGMENT_SHADER};\n    for(int j=0;j<2;j++){\n        GLint linked=0,flag=-1,attachedCount=-1,compiled=0,deleted=-1,type=-1;\n        GLsizei count=-1;const GLuint canary=UINT32_C(0xA5A5A5A5);\n        GLuint storage[4]={canary,0,0,canary};GLuint *attached=storage+1;\n        glGetProgramiv(programs[j],GL_LINK_STATUS,&linked);gl_ok();\n        glGetProgramiv(programs[j],GL_DELETE_STATUS,&flag);gl_ok();\n        glGetProgramiv(programs[j],GL_ATTACHED_SHADERS,&attachedCount);gl_ok();\n        glGetAttachedShaders(programs[j],2,&count,attached);gl_ok();\n        require_check(132,linked==GL_TRUE&&flag==GL_FALSE&&attachedCount==2&&count==2&&vert!=frag&&((attached[0]==vert&&attached[1]==frag)||(attached[0]==frag&&attached[1]==vert)));gl_ok();\n        ++s->v[F_SECOND_RELINK_STATE_CHECKS];\n        require_check(133,storage[0]==canary&&storage[3]==canary);gl_ok();++s->v[F_SECOND_RELINK_GUARD_CHECKS];\n        glGetShaderiv(shaders[j],GL_COMPILE_STATUS,&compiled);gl_ok();\n        glGetShaderiv(shaders[j],GL_DELETE_STATUS,&deleted);gl_ok();\n        glGetShaderiv(shaders[j],GL_SHADER_TYPE,&type);gl_ok();\n        require_check(134,glIsShader(shaders[j])&&compiled==GL_TRUE&&deleted==GL_FALSE&&type==(GLint)types[j]);gl_ok();++s->v[F_SECOND_RELINK_SHADER_CHECKS];\n    }\n}\nstatic void verify_second_preclear(State *s){\n    require_check(135,get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0&&get_int(GL_PIXEL_PACK_BUFFER_BINDING)==0&&get_int(GL_PACK_ALIGNMENT)==1&&get_int(GL_PACK_ROW_LENGTH)==0&&get_int(GL_PACK_SKIP_PIXELS)==0&&get_int(GL_PACK_SKIP_ROWS)==0);gl_ok();\n    const GLubyte expected[4]={240,192,144,96};\n    GLubyte pixels[PIXEL_BYTES];memset(pixels,165,sizeof(pixels));glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,pixels);gl_ok();\n    uint32_t h=UINT32_C(2166136261);\n    for(int i=0;i<PIXEL_BYTES;i++){require_check(136,pixels[i]==expected[i%4]);h=(h^pixels[i])*UINT32_C(16777619);++s->v[F_SECOND_PRECLEAR_BYTES];}\n    s->v[F_SECOND_PRECLEAR_HASH]=h;\n}\nstatic void verify_isolated_preclear(State *s){"],["updated==4?preclear:clear0","(updated==4||updated==10)?preclear:clear0"],["if(updated==4)verify_isolated_preclear(s);","if(updated==4)verify_isolated_preclear(s);if(updated==10)verify_second_preclear(s);"],["if(updated<3){glUseProgram(program);gl_ok();}else{require_check(81,","if(updated<3){glUseProgram(program);gl_ok();}else if(updated>=9){require_check(137,(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&s->v[F_ISOLATED_RELINK_CALLS]==1&&s->v[F_SECOND_RELINK_CALLS]==1&&s->v[F_UNIFORM_WRITES]==(updated<11?3:4)&&s->v[F_SECOND_FRESH_LOCATION_CHECKS]==1&&(updated!=10||s->v[F_SECOND_PRECLEAR_BYTES]==PIXEL_BYTES));gl_ok();}else{require_check(81,"],["updated==8?F_REATTACH_B_DRAWS:","updated==12?F_SECOND_RETAINED_AFTER_DRAWS:updated==11?F_SECOND_POSITIVE_DRAWS:updated==10?F_SECOND_ZERO_DRAWS:updated==9?F_SECOND_RETAINED_BEFORE_DRAWS:updated==8?F_REATTACH_B_DRAWS:"],["    require_check(130,(GLuint)get_int(GL_CURRENT_PROGRAM)==otherProgram&&s.v[F_REATTACH_B_DRAWS]==1&&s.v[F_REATTACH_CALLS]==1&&s.v[F_UNIFORM_WRITES]==3&&s.v[F_ISOLATED_RELINK_CALLS]==1);gl_ok();\n","    require_check(130,(GLuint)get_int(GL_CURRENT_PROGRAM)==otherProgram&&s.v[F_REATTACH_B_DRAWS]==1&&s.v[F_REATTACH_CALLS]==1&&s.v[F_UNIFORM_WRITES]==3&&s.v[F_ISOLATED_RELINK_CALLS]==1);gl_ok();\n    require_check(138,(GLuint)get_int(GL_CURRENT_PROGRAM)==otherProgram&&s.v[F_SECOND_RELINK_CALLS]==0&&s.v[F_REATTACH_CALLS]==1&&s.v[F_REATTACH_STATE_CHECKS]==4&&s.v[F_POST_DETACH_LOCATION_CHECKS]==8&&s.v[F_POST_DETACH_ELEMENT_READBACKS]==16&&s.v[F_UNIFORM_WRITES]==3);gl_ok();\n    glLinkProgram(program);gl_ok();++s.v[F_SECOND_RELINK_CALLS];\n    GLint aBase=glGetUniformLocation(program,\"tint\");gl_ok();\n    GLint aZero=glGetUniformLocation(program,\"tint[0]\");gl_ok();\n    GLint aOne=glGetUniformLocation(program,\"tint[1]\");gl_ok();\n    GLint aPosition=glGetAttribLocation(program,\"position\");gl_ok();\n    require_check(139,aBase==aZero&&aZero>=0&&aOne>=0&&aZero!=aOne&&aPosition==1);gl_ok();++s.v[F_SECOND_FRESH_LOCATION_CHECKS];\n    verify_second_relink_pair(&s,program,otherProgram,vert,frag,otherProgram,3);\n    verify_detached_locations_and_elements(&s,program,aBase,aZero,aOne,aPosition,zeros,zeros);\n    verify_detached_locations_and_elements(&s,otherProgram,newBase,newZero,newOne,newPosition,newFirst,newSecond);\n    draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,9);\n    verify_targets(&s,fb,targets,1);\n    s.v[F_READ_18_HASH]=read_target(&s,0,newColor,F_READ_18_MATCHES);\n    s.v[F_READ_19_HASH]=read_target(&s,1,guard,F_READ_19_MATCHES);\n    s.v[F_DISABLED_TARGET_BYTES]+=s.v[F_READ_19_MATCHES];\n    verify_targets(&s,fb,targets,1);\n    require_check(140,(GLuint)get_int(GL_CURRENT_PROGRAM)==otherProgram&&s.v[F_SECOND_RETAINED_BEFORE_DRAWS]==1&&s.v[F_UNIFORM_WRITES]==3);gl_ok();\n    glUseProgram(program);gl_ok();\n    draw_case(&s,fb,targets,vao,program,vbo,(GLuint)aPosition,10);\n    verify_targets(&s,fb,targets,1);\n    s.v[F_READ_20_HASH]=read_target(&s,0,zeroColor,F_READ_20_MATCHES);\n    s.v[F_READ_21_HASH]=read_target(&s,1,guard,F_READ_21_MATCHES);\n    s.v[F_DISABLED_TARGET_BYTES]+=s.v[F_READ_21_MATCHES];\n    verify_targets(&s,fb,targets,1);\n    require_check(141,(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&s.v[F_SECOND_ZERO_DRAWS]==1&&s.v[F_SECOND_PRECLEAR_BYTES]==PIXEL_BYTES&&s.v[F_UNIFORM_WRITES]==3);gl_ok();\n    const GLubyte aFirst[4]={16,128,44,60},aSecond[4]={200,152,88,216},aColor[4]={200,152,44,255};\n    set_bulk_uniform(&s,program,aBase,aZero,aOne,aFirst,aSecond);\n    verify_second_relink_pair(&s,program,otherProgram,vert,frag,program,4);\n    verify_detached_locations_and_elements(&s,program,aBase,aZero,aOne,aPosition,aFirst,aSecond);\n    verify_detached_locations_and_elements(&s,otherProgram,newBase,newZero,newOne,newPosition,newFirst,newSecond);\n    draw_case(&s,fb,targets,vao,program,vbo,(GLuint)aPosition,11);\n    verify_targets(&s,fb,targets,1);\n    s.v[F_READ_22_HASH]=read_target(&s,0,aColor,F_READ_22_MATCHES);\n    s.v[F_READ_23_HASH]=read_target(&s,1,guard,F_READ_23_MATCHES);\n    s.v[F_DISABLED_TARGET_BYTES]+=s.v[F_READ_23_MATCHES];\n    verify_targets(&s,fb,targets,1);\n    require_check(142,(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&s.v[F_SECOND_POSITIVE_DRAWS]==1&&s.v[F_UNIFORM_WRITES]==4);gl_ok();\n    glUseProgram(otherProgram);gl_ok();\n    verify_second_relink_pair(&s,program,otherProgram,vert,frag,otherProgram,4);\n    verify_detached_locations_and_elements(&s,program,aBase,aZero,aOne,aPosition,aFirst,aSecond);\n    verify_detached_locations_and_elements(&s,otherProgram,newBase,newZero,newOne,newPosition,newFirst,newSecond);\n    draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,12);\n    verify_targets(&s,fb,targets,1);\n    s.v[F_READ_24_HASH]=read_target(&s,0,newColor,F_READ_24_MATCHES);\n    s.v[F_READ_25_HASH]=read_target(&s,1,guard,F_READ_25_MATCHES);\n    s.v[F_DISABLED_TARGET_BYTES]+=s.v[F_READ_25_MATCHES];\n    verify_targets(&s,fb,targets,1);\n    require_check(143,(GLuint)get_int(GL_CURRENT_PROGRAM)==otherProgram&&s.v[F_SECOND_RETAINED_AFTER_DRAWS]==1&&s.v[F_UNIFORM_WRITES]==4&&s.v[F_SECOND_RELINK_CALLS]==1&&s.v[F_ISOLATED_RELINK_CALLS]==1);gl_ok();\n"],["    require_check(64,s.v[F_QUERY_ATTEMPTS]==6&&s.v[F_QUERY_NO_ERROR_COUNT]==6&&s.v[F_INITIAL_DRAWS]==1&&s.v[F_RETURNED_FIRST_PROGRAM_DRAWS]==1&&s.v[F_SECOND_PROGRAM_DRAWS]==1&&s.v[F_READBACKS]==18&&s.v[F_TARGET_CLEARS]==18&&s.v[F_TOTAL_BYTE_COMPARISONS]==4608&&s.v[F_DISABLED_TARGET_BYTES]==2304&&s.v[F_TARGET_ROUTING_CHECKS]==37&&s.v[F_VERTEX_BUFFER_CREATED]==1&&s.v[F_VERTEX_ATTRIBUTE_VERIFIED]==9&&s.v[F_ARRAY_LOCATIONS_VERIFIED]==1&&s.v[F_UNIFORM_WRITES]==3&&s.v[F_UNIFORM_READBACK_MATCHES]==6&&s.v[F_INACTIVE_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_BULK_UNIFORM_CALLS]==3&&s.v[F_BULK_UNIFORM_ELEMENTS_READBACKS]==6&&s.v[F_PROGRAM_ISOLATION_CHECKS]==2&&s.v[F_CURRENT_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_SECOND_PROGRAM_LOCATIONS_VERIFIED]==1&&s.v[F_RETURNED_FIRST_PROGRAM_VERIFIED]==1&&s.v[F_DISTINCT_PROGRAMS_VERIFIED]==1&&s.v[F_MATCHING_SHADER_ATTACHMENTS]==2&&s.v[F_LINKED_PROGRAMS]==2&&s.v[F_PRE_RELINK_PROGRAM_STATE_CHECKS]==2&&s.v[F_PRE_RELINK_ELEMENT_READBACKS]==4&&s.v[F_ISOLATED_RELINK_CALLS]==1&&s.v[F_POST_RELINK_PROGRAM_STATE_CHECKS]==2&&s.v[F_FRESH_LOCATION_CHECKS]==1&&s.v[F_RETAINED_LOCATION_CHECKS]==1&&s.v[F_ZERO_ELEMENT_READBACKS]==2&&s.v[F_ZERO_COMPONENTS_VERIFIED]==8&&s.v[F_RETAINED_ELEMENT_READBACKS]==4&&s.v[F_RETAINED_BINDING_VERIFIED]==1&&s.v[F_RETAINED_BEFORE_UPLOAD_DRAWS]==1&&s.v[F_ZERO_BEFORE_UPLOAD_DRAWS]==1&&s.v[F_UPDATED_PROGRAM_DRAWS]==1&&s.v[F_RETAINED_AFTER_UPLOAD_DRAWS]==1&&s.v[F_PRECLEAR_BYTES]==PIXEL_BYTES&&s.v[F_PRECLEAR_HASH]==UINT32_C(1645400517)&&s.v[F_POSITIVE_RELINK_UPLOADS]==1&&s.v[F_POSITIVE_RELINK_ELEMENT_READBACKS]==2&&s.v[F_FRAGMENT_SOURCE_CHECKS]==2&&s.v[F_SHARED_FRAGMENT_RECOMPILES]==1&&s.v[F_POST_RELINK_DETACH_CALLS]==1&&s.v[F_POST_DETACH_BINDING_CHECKS]==2&&s.v[F_POST_DETACH_PROGRAM_STATE_CHECKS]==4&&s.v[F_POST_DETACH_SHADER_STATE_CHECKS]==4&&s.v[F_POST_DETACH_LOCATION_CHECKS]==8&&s.v[F_POST_DETACH_ELEMENT_READBACKS]==16&&s.v[F_READ_6_MATCHES]==PIXEL_BYTES&&s.v[F_READ_7_MATCHES]==PIXEL_BYTES&&s.v[F_READ_8_MATCHES]==PIXEL_BYTES&&s.v[F_READ_9_MATCHES]==PIXEL_BYTES&&s.v[F_READ_10_MATCHES]==PIXEL_BYTES&&s.v[F_READ_11_MATCHES]==PIXEL_BYTES&&s.v[F_READ_12_MATCHES]==PIXEL_BYTES&&s.v[F_READ_13_MATCHES]==PIXEL_BYTES&&s.v[F_REATTACH_CALLS]==1&&s.v[F_REATTACH_STATE_CHECKS]==4&&s.v[F_REATTACH_SHADER_CHECKS]==4&&s.v[F_REATTACH_GUARD_CHECKS]==4&&s.v[F_REATTACH_A_DRAWS]==1&&s.v[F_REATTACH_B_DRAWS]==1&&s.v[F_READ_14_MATCHES]==256&&s.v[F_READ_15_MATCHES]==256&&s.v[F_READ_16_MATCHES]==256&&s.v[F_READ_17_MATCHES]==256&&eglGetCurrentContext()==ctx);mark(&s,23);","    require_check(64,s.v[F_QUERY_ATTEMPTS]==6&&s.v[F_QUERY_NO_ERROR_COUNT]==6&&s.v[F_INITIAL_DRAWS]==1&&s.v[F_RETURNED_FIRST_PROGRAM_DRAWS]==1&&s.v[F_SECOND_PROGRAM_DRAWS]==1&&s.v[F_READBACKS]==26&&s.v[F_TARGET_CLEARS]==26&&s.v[F_TOTAL_BYTE_COMPARISONS]==6656&&s.v[F_DISABLED_TARGET_BYTES]==3328&&s.v[F_TARGET_ROUTING_CHECKS]==53&&s.v[F_VERTEX_BUFFER_CREATED]==1&&s.v[F_VERTEX_ATTRIBUTE_VERIFIED]==13&&s.v[F_ARRAY_LOCATIONS_VERIFIED]==1&&s.v[F_UNIFORM_WRITES]==4&&s.v[F_UNIFORM_READBACK_MATCHES]==8&&s.v[F_INACTIVE_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_BULK_UNIFORM_CALLS]==4&&s.v[F_BULK_UNIFORM_ELEMENTS_READBACKS]==8&&s.v[F_PROGRAM_ISOLATION_CHECKS]==2&&s.v[F_CURRENT_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_SECOND_PROGRAM_LOCATIONS_VERIFIED]==1&&s.v[F_RETURNED_FIRST_PROGRAM_VERIFIED]==1&&s.v[F_DISTINCT_PROGRAMS_VERIFIED]==1&&s.v[F_MATCHING_SHADER_ATTACHMENTS]==2&&s.v[F_LINKED_PROGRAMS]==2&&s.v[F_PRE_RELINK_PROGRAM_STATE_CHECKS]==2&&s.v[F_PRE_RELINK_ELEMENT_READBACKS]==4&&s.v[F_ISOLATED_RELINK_CALLS]==1&&s.v[F_POST_RELINK_PROGRAM_STATE_CHECKS]==2&&s.v[F_FRESH_LOCATION_CHECKS]==1&&s.v[F_RETAINED_LOCATION_CHECKS]==1&&s.v[F_ZERO_ELEMENT_READBACKS]==2&&s.v[F_ZERO_COMPONENTS_VERIFIED]==8&&s.v[F_RETAINED_ELEMENT_READBACKS]==4&&s.v[F_RETAINED_BINDING_VERIFIED]==1&&s.v[F_RETAINED_BEFORE_UPLOAD_DRAWS]==1&&s.v[F_ZERO_BEFORE_UPLOAD_DRAWS]==1&&s.v[F_UPDATED_PROGRAM_DRAWS]==1&&s.v[F_RETAINED_AFTER_UPLOAD_DRAWS]==1&&s.v[F_PRECLEAR_BYTES]==PIXEL_BYTES&&s.v[F_PRECLEAR_HASH]==UINT32_C(1645400517)&&s.v[F_POSITIVE_RELINK_UPLOADS]==1&&s.v[F_POSITIVE_RELINK_ELEMENT_READBACKS]==2&&s.v[F_FRAGMENT_SOURCE_CHECKS]==2&&s.v[F_SHARED_FRAGMENT_RECOMPILES]==1&&s.v[F_POST_RELINK_DETACH_CALLS]==1&&s.v[F_POST_DETACH_BINDING_CHECKS]==2&&s.v[F_POST_DETACH_PROGRAM_STATE_CHECKS]==4&&s.v[F_POST_DETACH_SHADER_STATE_CHECKS]==4&&s.v[F_POST_DETACH_LOCATION_CHECKS]==14&&s.v[F_POST_DETACH_ELEMENT_READBACKS]==28&&s.v[F_READ_6_MATCHES]==PIXEL_BYTES&&s.v[F_READ_7_MATCHES]==PIXEL_BYTES&&s.v[F_READ_8_MATCHES]==PIXEL_BYTES&&s.v[F_READ_9_MATCHES]==PIXEL_BYTES&&s.v[F_READ_10_MATCHES]==PIXEL_BYTES&&s.v[F_READ_11_MATCHES]==PIXEL_BYTES&&s.v[F_READ_12_MATCHES]==PIXEL_BYTES&&s.v[F_READ_13_MATCHES]==PIXEL_BYTES&&s.v[F_REATTACH_CALLS]==1&&s.v[F_REATTACH_STATE_CHECKS]==4&&s.v[F_REATTACH_SHADER_CHECKS]==4&&s.v[F_REATTACH_GUARD_CHECKS]==4&&s.v[F_REATTACH_A_DRAWS]==1&&s.v[F_REATTACH_B_DRAWS]==1&&s.v[F_READ_14_MATCHES]==256&&s.v[F_READ_15_MATCHES]==256&&s.v[F_READ_16_MATCHES]==256&&s.v[F_READ_17_MATCHES]==256&&s.v[F_SECOND_RELINK_CALLS]==1&&s.v[F_SECOND_RELINK_STATE_CHECKS]==6&&s.v[F_SECOND_RELINK_SHADER_CHECKS]==6&&s.v[F_SECOND_RELINK_GUARD_CHECKS]==6&&s.v[F_SECOND_FRESH_LOCATION_CHECKS]==1&&s.v[F_SECOND_PRECLEAR_BYTES]==256&&s.v[F_SECOND_PRECLEAR_HASH]==1645400517&&s.v[F_SECOND_RETAINED_BEFORE_DRAWS]==1&&s.v[F_SECOND_ZERO_DRAWS]==1&&s.v[F_SECOND_POSITIVE_DRAWS]==1&&s.v[F_SECOND_RETAINED_AFTER_DRAWS]==1&&s.v[F_READ_18_MATCHES]==256&&s.v[F_READ_19_MATCHES]==256&&s.v[F_READ_20_MATCHES]==256&&s.v[F_READ_21_MATCHES]==256&&s.v[F_READ_22_MATCHES]==256&&s.v[F_READ_23_MATCHES]==256&&s.v[F_READ_24_MATCHES]==256&&s.v[F_READ_25_MATCHES]==256&&eglGetCurrentContext()==ctx);mark(&s,23);"],["Java_org_blacklab_x86shaderreattach_ArmTextureLayersProbe_observe","Java_org_blacklab_x86secondrelink_ArmTextureLayersProbe_observe"]]
    for old,new in replacements:
        assert expected_source.count(old)==1
        expected_source=expected_source.replace(old,new)
    def source_guard(s):
        return (s==expected_source and enum_identifiers_distinct(s) and source_checks(s)==source_map["checks"]
            and s.count("link_program(&s,vert,frag)")==2 and s.count("glLinkProgram(")==3 and s.count("glLinkProgram(otherProgram);")==1 and s.count("enumerate_active(&s,program,")==2 and s.count("set_bulk_uniform(&s,")==4 and s.count("glUniform4fv(")==1 and s.count("glUniform4fv(base,2,rgba)")==1
            and s.count("verify_program_isolation(&s,")==2 and s.count("draw_case(&s,")==13 and s.count("verify_program_pair(&s,")==1 and s.count("relink_pair_state(&s,")==2 and s.count("relink_read_elements(&s,")==6 and s.count("set_bulk_uniform(&s,otherProgram,")==2
            and s.count("glShaderSource(frag,1,&fsNext,NULL)")==1 and s.count("glCompileShader(frag)")==1 and s.count("verify_fragment_source(&s,frag,")==2 and s.index("verify_fragment_source(&s,frag,fs);")<s.index("glShaderSource(frag,1,&fsNext,NULL)")<s.index("glCompileShader(frag)")<s.index("verify_fragment_source(&s,frag,fsNext);")<s.index("glLinkProgram(otherProgram);")
            and s.index("s.v[F_READ_5_HASH]=read_target")<s.index("relink_pair_state(&s,program,otherProgram,vert,frag,0)")<s.index("glLinkProgram(otherProgram);")<s.index("relink_pair_state(&s,program,otherProgram,vert,frag,1)")<s.index("relink_read_elements(&s,otherProgram,newZero,newOne,zeros,zeros,1)")<s.index("draw_case(&s,fb,targets,vao,program,vbo,(GLuint)retainedPosition,3);")<s.index("s.v[F_READ_7_HASH]=read_target")<s.index("draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,4);")<s.index("s.v[F_READ_9_HASH]=read_target")<s.index("set_bulk_uniform(&s,otherProgram,newBase,newZero,newOne,newFirst,newSecond)")<s.index("s.v[F_READ_11_HASH]=read_target")<s.index("s.v[F_READ_13_HASH]=read_target")
            and "glUseProgram(" not in s[s.index("verify_fragment_source(&s,frag,fs);"):s.index("draw_case(&s,fb,targets,vao,program,vbo,(GLuint)retainedPosition,3);")] and "set_bulk_uniform(" not in s[s.index("verify_fragment_source(&s,frag,fs);"):s.index("draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,4);")] and s.count("if(updated<3){glUseProgram(program);gl_ok();}")==1 and s.count("if(updated==4)verify_isolated_preclear(s);")==1 and s.count("glLinkProgram(program);")==1 and s.count("glDetachShader(")==1 and s.count("glDetachShader(otherProgram,frag);")==1
            and s.count("verify_detached_pair(&s,")==2 and s.count("verify_detached_locations_and_elements(&s,")==14
            and s.count("const GLsizei capacity=2-j;")==1 and s.count("glGetAttachedShaders(programs[j],capacity,&count,attached);")==1 and s.count("storage[1+capacity]=canary;")==1 and s.count("storage[0]==canary&&storage[1+capacity]==canary&&storage[3]==canary")==4
            and s.index("set_bulk_uniform(&s,otherProgram,newBase,newZero,newOne,newFirst,newSecond)")<s.index("glDetachShader(otherProgram,frag);")<s.index("verify_detached_pair(&s,program,otherProgram,vert,frag,otherProgram);")<s.index("draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,5);")<s.index("s.v[F_READ_13_HASH]=read_target")<s.index("verify_detached_pair(&s,program,otherProgram,vert,frag,program);")
            and "glUseProgram(" not in s[s.index("glDetachShader(otherProgram,frag);"):s.index("draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,5);")] and "set_bulk_uniform(" not in s[s.index("glDetachShader(otherProgram,frag);"):s.index("draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,5);")]
            and s.count("glAttachShader(otherProgram,frag);")==1 and s.count("verify_reattached_pair(&s,")==2
            and s.index("s.v[F_READ_13_HASH]=read_target")<s.index("glAttachShader(otherProgram,frag);")<s.index("verify_reattached_pair(&s,program,otherProgram,vert,frag,program);")<s.index("draw_case(&s,fb,targets,vao,program,vbo,(GLuint)retainedPosition,7);")<s.index("s.v[F_READ_15_HASH]=read_target")<s.index("verify_reattached_pair(&s,program,otherProgram,vert,frag,otherProgram);")<s.index("draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,8);")<s.index("s.v[F_READ_17_HASH]=read_target")
            and "glUseProgram(" not in s[s.index("glAttachShader(otherProgram,frag);"):s.index("draw_case(&s,fb,targets,vao,program,vbo,(GLuint)retainedPosition,7);")] and "set_bulk_uniform(" not in s[s.index("glAttachShader(otherProgram,frag);"):s.index("s.v[F_READ_17_HASH]=read_target")] and "glLinkProgram(" not in s[s.index("glAttachShader(otherProgram,frag);"):s.index("s.v[F_READ_17_HASH]=read_target")]
            and s.count("verify_second_relink_pair(&s,")==3 and s.count("if(updated==10)verify_second_preclear(s);")==1
            and s.index("s.v[F_READ_17_HASH]=read_target")<s.index("glLinkProgram(program);")<s.index("verify_second_relink_pair(&s,program,otherProgram,vert,frag,otherProgram,3);")<s.index("draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,9);")<s.index("draw_case(&s,fb,targets,vao,program,vbo,(GLuint)aPosition,10);")<s.index("s.v[F_READ_21_HASH]=read_target")<s.index("set_bulk_uniform(&s,program,aBase,aZero,aOne,aFirst,aSecond);")<s.index("draw_case(&s,fb,targets,vao,program,vbo,(GLuint)aPosition,11);")<s.index("draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,12);")<s.index("s.v[F_READ_25_HASH]=read_target")
            and "glUseProgram(" not in s[s.index("glLinkProgram(program);"):s.index("draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,9);")] and "set_bulk_uniform(" not in s[s.index("glLinkProgram(program);"):s.index("draw_case(&s,fb,targets,vao,program,vbo,(GLuint)aPosition,10);")]
            and "glUniform4f(" not in s and "glUniform1i(" not in s and "gl_VertexID" not in s and "eglGetProcAddress" not in s)
    assert source_guard(source)
    assert sorted(x["id"] for x in source_map["checks"])==list(range(1,MAX_CHECK_SITE+1))
    assert [int(x) for x in re.findall(r"mark\(&s,(\d+)\)",source)]==TRACE
    for x in source_map["checks"]:
        marker="require_check("+str(x["id"])+","
        mutant=source.replace(marker,"require_check(999,",1);assert not source_guard(mutant);rejected+=1
    for old,new in [["GL_ACTIVE_UNIFORMS:GL_ACTIVE_ATTRIBUTES","GL_ACTIVE_ATTRIBUTES:GL_ACTIVE_UNIFORMS"],["glGetActiveUniform(program,0,maximum","glGetActiveUniform(program,1,maximum"],["maximum<=64);","maximum<=128);"],["memcmp(name,expected,expectedLength+1)==0","memcmp(name,expected,expectedLength)==0"],["for(int i=maximum;i<64;i++)","for(int i=64;i<64;i++)"],["location==original&&location>=0","location>=0"],["uniform vec4 tint[2]","uniform vec4 tint"],["size==(kind==0?2:1)","size==1"],["one!=zero&&outside==-1","one>=0&&outside==-1"],["GLuint otherProgram=link_program(&s,vert,frag);","GLuint otherProgram=program;"],["a!=b&&glIsProgram(a)","glIsProgram(a)"],["glGetAttachedShaders(programs[i],2,&count,attached)","glGetAttachedShaders(programs[0],2,&count,attached)"],["linked==GL_TRUE&&count==2","count==2"],["glGetUniformLocation(otherProgram,\"tint[1]\")","glGetUniformLocation(program,\"tint[1]\")"],["otherOne!=otherZero","otherOne>=0"],["set_bulk_uniform(&s,otherProgram,otherBase,otherZero,otherOne,otherFirst,otherSecond);",";"],["verify_program_isolation(&s,otherProgram,program,","verify_program_isolation(&s,program,program,"],["glGetUniformfv(current,locations[j],got)","glGetUniformfv(inactive,locations[j],got)"],["require_check(28,got[i]==(GLfloat)expected[j][i]/255.0f)","require_check(28,1)"],["verify_other_element(s,inactive,inactiveZero,otherFirst)","verify_other_element(s,current,zero,first)"],["verify_other_element(s,inactive,inactiveOne,otherSecond);",";"],["require_check(24,got[i]==(GLfloat)color[i]/255.0f)","require_check(24,1)"],["draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)otherPosition,2)","draw_case(&s,fb,targets,vao,program,vbo,(GLuint)position,2)"],["verify_program_isolation(&s,program,otherProgram,","verify_program_isolation(&s,otherProgram,otherProgram,"],["s.v[F_READ_4_HASH]=read_target(&s,0,initial,F_READ_4_MATCHES)","s.v[F_READ_4_HASH]=read_target(&s,0,otherColor,F_READ_4_MATCHES)"],["glUniform4fv(base,2,rgba)","glUniform4fv(base,1,rgba)"],["rgba[4+i]=(GLfloat)second[i]","rgba[4+i]=(GLfloat)first[i]"],["glDeleteProgram(otherProgram);",";"],["relink_pair_state(&s,program,otherProgram,vert,frag,1);",";"],["require_check(78,got[i]==(GLfloat)expected[j][i]/255.0f)","require_check(78,1)"],["require_check(80,pixels[i]==expected[i%4])","require_check(80,1)"],["if(updated==4)verify_isolated_preclear(s);",";"],["if(updated<3){glUseProgram(program);gl_ok();}","if(updated<=3){glUseProgram(program);gl_ok();}"],["s.v[F_READ_10_HASH]=read_target(&s,0,newColor,F_READ_10_MATCHES)","s.v[F_READ_10_HASH]=read_target(&s,0,initial,F_READ_10_MATCHES)"],["s.v[F_READ_13_HASH]=read_target(&s,1,guard,F_READ_13_MATCHES)","s.v[F_READ_13_HASH]=read_target(&s,0,guard,F_READ_13_MATCHES)"],["s.v[F_RETAINED_ELEMENT_READBACKS]==4","s.v[F_RETAINED_ELEMENT_READBACKS]==2"],["F_UPDATED_PROGRAM_DRAWS,","F_UPDATED_PROGRAMDRAWS,"],["get_int(GL_CURRENT_PROGRAM)==a&&s->v[F_UNIFORM_WRITES]==2","get_int(GL_CURRENT_PROGRAM)==b&&s->v[F_UNIFORM_WRITES]==2"],["    relink_pair_state(&s,program,otherProgram,vert,frag,0);","    glUseProgram(otherProgram);gl_ok();\n    relink_pair_state(&s,program,otherProgram,vert,frag,0);"],["glShaderSource(frag,1,&fsNext,NULL);","glShaderSource(frag,1,&fs,NULL);"],["glCompileShader(frag);gl_ok();++s.v[F_SHARED_FRAGMENT_RECOMPILES];","gl_ok();++s.v[F_SHARED_FRAGMENT_RECOMPILES];"],["verify_fragment_source(&s,frag,fsNext);","verify_fragment_source(&s,frag,fs);"],["verify_fragment_source(&s,frag,fs);",";"],["memcmp(got,expected,expectedLength+1)==0","1"],["vec4(tint[1].rg,tint[0].b,1.0)","vec4(tint[0].rg,tint[1].ba)"],["zeroColor[4]={0,0,0,255}","zeroColor[4]={0,0,0,0}"],["newColor[4]={120,104,24,255}","newColor[4]={144,80,192,240}"],["glLinkProgram(otherProgram);gl_ok();","glLinkProgram(program);gl_ok();"],["glLinkProgram(otherProgram);gl_ok();","gl_ok();"],["verify_fragment_source(&s,frag,fsNext);","verify_fragment_source(&s,frag,fsNext);glUseProgram(otherProgram);"],["newZero=glGetUniformLocation(otherProgram,\"tint[0]\")","newZero=otherZero"],["retainedZero==zero&&retainedOne==one","retainedZero>=0&&retainedOne>=0"],["relink_read_elements(&s,otherProgram,newZero,newOne,zeros,zeros,1)","relink_read_elements(&s,otherProgram,newZero,newOne,otherFirst,otherSecond,1)"],["relink_read_elements(&s,program,retainedZero,retainedOne,first,second,2)","relink_read_elements(&s,program,retainedZero,retainedOne,otherFirst,otherSecond,2)"],["draw_case(&s,fb,targets,vao,program,vbo,(GLuint)retainedPosition,3);","glUseProgram(program);gl_ok();draw_case(&s,fb,targets,vao,program,vbo,(GLuint)retainedPosition,3);"],["s.v[F_READ_6_HASH]=read_target(&s,0,initial,F_READ_6_MATCHES)","s.v[F_READ_6_HASH]=read_target(&s,0,zeroColor,F_READ_6_MATCHES)"],["s.v[F_READ_8_HASH]=read_target(&s,0,zeroColor,F_READ_8_MATCHES)","s.v[F_READ_8_HASH]=read_target(&s,0,zeros,F_READ_8_MATCHES)"],["set_bulk_uniform(&s,otherProgram,newBase,newZero,newOne,newFirst,newSecond);","set_bulk_uniform(&s,program,retainedBase,retainedZero,retainedOne,newFirst,newSecond);"],["s.v[F_READ_12_HASH]=read_target(&s,0,initial,F_READ_12_MATCHES)","s.v[F_READ_12_HASH]=read_target(&s,0,newColor,F_READ_12_MATCHES)"],["glDetachShader(otherProgram,frag);","glDetachShader(program,frag);"],["glDetachShader(otherProgram,frag);","glDetachShader(otherProgram,vert);"],["glDetachShader(otherProgram,frag);",";"],["glDetachShader(otherProgram,frag);gl_ok();","glDetachShader(otherProgram,frag);gl_ok();glLinkProgram(otherProgram);"],["compiled==GL_TRUE&&deleted==GL_FALSE","compiled==GL_TRUE"],["foundZero==zero&&foundOne==one","foundZero>=0&&foundOne>=0"],["require_check(99,got[i]==(GLfloat)expected[j][i]/255.0f)","require_check(99,1)"],["verify_detached_pair(&s,program,otherProgram,vert,frag,otherProgram);","verify_detached_pair(&s,program,otherProgram,vert,frag,program);"],["verify_detached_pair(&s,program,otherProgram,vert,frag,program);",";"],["verify_detached_locations_and_elements(&s,otherProgram,newBase,newZero,newOne,newPosition,newFirst,newSecond);",";"],["    draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,5);","    glUseProgram(otherProgram);gl_ok();draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)newPosition,5);"],["require_check(100,linked==GL_TRUE);","require_check(100,1);"],["require_check(101,flag==GL_FALSE);","require_check(101,1);"],["require_check(102,attachedCount==2);","require_check(102,1);"],["require_check(103,count==2);","require_check(103,1);"],["require_check(104,((attached[0]==vert&&attached[1]==frag)||(attached[0]==frag&&attached[1]==vert)));","require_check(104,1);"],["require_check(105,linked==GL_TRUE);","require_check(105,1);"],["require_check(106,flag==GL_FALSE);","require_check(106,1);"],["require_check(107,attachedCount==1);","require_check(107,1);"],["require_check(108,count==1);","require_check(108,1);"],["require_check(109,attached[0]==vert);","require_check(109,1);"],["require_check(111,linked==GL_TRUE);","require_check(111,1);"],["require_check(112,flag==GL_FALSE);","require_check(112,1);"],["require_check(113,attachedCount==2);","require_check(113,1);"],["require_check(114,count==2);","require_check(114,1);"],["require_check(115,((attached[0]==vert&&attached[1]==frag)||(attached[0]==frag&&attached[1]==vert)));","require_check(115,1);"],["require_check(116,linked==GL_TRUE);","require_check(116,1);"],["require_check(117,flag==GL_FALSE);","require_check(117,1);"],["require_check(118,attachedCount==1);","require_check(118,1);"],["require_check(119,count==1);","require_check(119,1);"],["require_check(120,attached[0]==vert);","require_check(120,1);"],["require_check(96,vert!=frag);","require_check(96,1);"],["        if(current==b){","        if(current==a){"],["require_check(104,((attached[0]==vert&&attached[1]==frag)||(attached[0]==frag&&attached[1]==vert)));","require_check(104,attached[0]==vert);"],["const GLsizei capacity=2-j;","const GLsizei capacity=2;"],["glGetAttachedShaders(programs[j],capacity,&count,attached);","glGetAttachedShaders(programs[j],2,&count,attached);"],["storage[1+capacity]=canary;","storage[1+capacity]=0;"],["GLuint *attached=storage+1;","GLuint *attached=storage;"],["require_check(110,storage[0]==canary&&storage[1+capacity]==canary&&storage[3]==canary);","require_check(110,1);"],["require_check(121,storage[0]==canary&&storage[1+capacity]==canary&&storage[3]==canary);","require_check(121,1);"],["require_check(122,storage[0]==canary&&storage[1+capacity]==canary&&storage[3]==canary);","require_check(122,1);"],["require_check(123,storage[0]==canary&&storage[1+capacity]==canary&&storage[3]==canary);","require_check(123,1);"],["glAttachShader(otherProgram,frag);","glAttachShader(program,frag);"],["glAttachShader(otherProgram,frag);",";"],["glAttachShader(otherProgram,frag);gl_ok();","glAttachShader(otherProgram,frag);gl_ok();glLinkProgram(otherProgram);"],["require_check(126,storage[0]==canary&&storage[3]==canary);","require_check(126,1);"],["verify_reattached_pair(&s,program,otherProgram,vert,frag,program);",";"],["verify_reattached_pair(&s,program,otherProgram,vert,frag,otherProgram);",";"],["draw_case(&s,fb,targets,vao,program,vbo,(GLuint)retainedPosition,7);","glUseProgram(program);gl_ok();draw_case(&s,fb,targets,vao,program,vbo,(GLuint)retainedPosition,7);"],["s.v[F_READ_14_HASH]=read_target(&s,0,initial,F_READ_14_MATCHES)","s.v[F_READ_14_HASH]=read_target(&s,0,newColor,F_READ_14_MATCHES)"],["s.v[F_READ_16_HASH]=read_target(&s,0,newColor,F_READ_16_MATCHES)","s.v[F_READ_16_HASH]=read_target(&s,0,initial,F_READ_16_MATCHES)"],["glLinkProgram(program);","glLinkProgram(otherProgram);"],["glLinkProgram(program);",";"],["glLinkProgram(program);gl_ok();","glLinkProgram(program);gl_ok();glUseProgram(program);"],["verify_second_relink_pair(&s,program,otherProgram,vert,frag,otherProgram,3);",";"],["verify_detached_locations_and_elements(&s,program,aBase,aZero,aOne,aPosition,zeros,zeros);","verify_detached_locations_and_elements(&s,program,aBase,aZero,aOne,aPosition,first,second);"],["if(updated==10)verify_second_preclear(s);",";"],["set_bulk_uniform(&s,program,aBase,aZero,aOne,aFirst,aSecond);",";"],["s.v[F_READ_20_HASH]=read_target(&s,0,zeroColor,F_READ_20_MATCHES)","s.v[F_READ_20_HASH]=read_target(&s,0,initial,F_READ_20_MATCHES)"],["s.v[F_READ_22_HASH]=read_target(&s,0,aColor,F_READ_22_MATCHES)","s.v[F_READ_22_HASH]=read_target(&s,0,newColor,F_READ_22_MATCHES)"],["s.v[F_READ_24_HASH]=read_target(&s,0,newColor,F_READ_24_MATCHES)","s.v[F_READ_24_HASH]=read_target(&s,0,aColor,F_READ_24_MATCHES)"],["require_check(133,storage[0]==canary&&storage[3]==canary);","require_check(133,1);"]]:
        mutant=source.replace(old,new,1);assert mutant!=source and not source_guard(mutant);rejected+=1
    assert source_map["enumerationFields"]==ENUM_FIELDS and source_map["enumerationSites"]==ENUM_SITES and source_map["enumerationContextSite"]==ENUM_CONTEXT_SITE and source_map["minorSite"]==MINOR_SITE
    assert source_map["nativeFields"]==list(NATIVE) and source_map["expectedNativeValues"]==EXPECTED
    assert source_map["expectedColors"]==colors and source_map["hashes"]==[fnv(img) for img in images]
    assert source_map["queryFields"]==QUERY_FIELDS and source_map["readAttachmentSequence"]==[0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1]
    assert source_map["arrayQueryFields"]==ARRAY_FIELDS and source_map["arrayQueryMaxima"]==ARRAY_MAX and source_map["arrayQuerySite"]==ARRAY_SITE
    assert source_map["expectedEnumeration"][0]=={"name":"tint[0]","count":1,"maxNameLength":8,"length":7,"size":2,"type":"GL_FLOAT_VEC4"}
    assert source_map["arrayQueryNames"]==["tint[0]","tint[1]","tint[2]"]
    assert source_map["bulkUpload"]=={"count":2,"componentCount":8,"baseAliasRequired":True,"locationsQueriedSeparately":True,"bulkCalls":4,"bulkElementsReadbacks":8,"indexedCalls":0,"sites":[22,23]}
    assert source_map["baselineBatch126CBlob"]=="7753f9abb08b3c7ae5935a6065d680d16586a4af" and source_map["baselineBatch130CBlob"]=="d5b2dd118ffad925928bc7929b477e8e82c705e9" and source_map["baselineBatch131CBlob"]=="d39a140934c9ca788a1132122437b84b1327c187" and source_map["baselineBatch132CBlob"]=="c59595b730fb436735aba83a7345536ae15689a5" and source_map["baselineBatch134CBlob"]=="baf294a61e0e135a8298b2fab04d951139151199" and source_map["baselineBatch135CBlob"]=="ad961e90c8c109394af1c6863a34f0108711fede" and source_map["baselineBatch135DCBlob"]=="8a957fa42d333d8728cbdbb21d83198b2914e4d7" and source_map["baselineBatch136CBlob"]=="78a91da25f70ab2128aee41ae9aef5f4fffbfcaa" and source_map["baselineBatch137CBlob"]=="fd581e921f507d56b7d497842d5537451e7778f3"
    assert source_map["secondRelink"]=={"relinkedProgram":"A","currentDuringRelink":"B","sameOriginalAttachments":True,"secondRelinkCalls":1,"firstRelinkCalls":1,"sourceRecompileCallsTotal":1,"postLinkStateChecks":6,"shaderChecks":6,"guardChecks":6,"freshLocationChecks":1,"additionalLocationChecks":6,"additionalFullElementReadbacks":12,"zeroComponents":8,"preclearBytes":256,"preclearHash":1645400517,"newAFirst":[16,128,44,60],"newASecond":[200,152,88,216],"newAColor":[200,152,44,255],"retainedBColor":[120,104,24,255],"zeroAColor":[0,0,0,255],"drawSequence":["B-retained","A-zero","A-updated","B-retained"],"noRebindBeforeBRetainedDraw":True,"noUploadBeforeAZeroDraw":True,"sites":[131,132,133,134,135,136,137,138,139,140,141,142,143],"phase":22}
    assert colors[22]==source_map["secondRelink"]["newASecond"][:2]+source_map["secondRelink"]["newAFirst"][2:3]+[255] and colors[18]==colors[24]==source_map["secondRelink"]["retainedBColor"] and colors[20]==source_map["secondRelink"]["zeroAColor"]
    assert source_map["postReattach"]=={"reattachedProgram":"B","currentAtReattach":"A","sameLiveFragment":True,"reattachCalls":1,"attachmentCountsA":2,"attachmentCountsB":2,"exactCapacityBoth":2,"programStateChecks":4,"shaderStateChecks":4,"guardChecks":4,"additionalLocationChecks":4,"additionalElementReadbacks":8,"drawSequence":["A","B"],"noRelinkOrUpload":True,"immediateADrawWithoutRebind":True,"sites":[124,125,126,127,128,129,130],"phase":22}
    assert source_map["exactCapacityDiagnostic"]=={"priorRun":47941368367,"priorSite":110,"priorMaxCount":2,"priorReturnedCount":1,"priorTailWasNonzero":True,"priorAcceptanceRemainsFalse":True,"requestedCapacityA":2,"requestedCapacityB":1,"actualCountAndIdentityRequired":True,"guardBeforeAndAfterRequestedCapacity":True,"guardSites":[110,121,122,123],"rawHandlesRetained":False,"phase":22}
    assert source_map["postRelinkDetach"]=={"detachedProgram":"B","detachedShader":"fragment","currentAtDetach":"B","detachCalls":1,"stages":["before-B-updated-draw","after-final-A-draw"],"attachmentCountsA":2,"attachmentCountsB":1,"retainedShaderObjects":2,"bothLinkedUnflagged":True,"bothShadersCompiledUnflagged":True,"postDetachBindingChecks":2,"postDetachProgramStateChecks":4,"postDetachShaderStateChecks":4,"postDetachLocationChecks":4,"postDetachElementReadbacks":8,"uniformWritesAtDetach":3,"relinkCallsAtDetach":1,"noRebindOrUploadBeforeBUpdatedDraw":True,"noLaterRelink":True,"sites":[94,95,96,97,98,99],"phase":22}
    assert source_map["sharedFragmentRecompile"]=={"sameShaderObject":True,"sourceChecks":2,"recompileCalls":1,"oldExpression":"vec4(tint[0].rg,tint[1].ba)","newExpression":"vec4(tint[1].rg,tint[0].b,1.0)","zeroUniformDraw":[0,0,0,255],"updatedDraw":[120,104,24,255],"sites":[91,92,93],"phase":22,"retainedADraw":[32,96,160,224],"retainedAIfNewExecutable":[56,64,12,255]}
    assert source_map["isolatedRelink"]=={"relinkedProgram":"B","currentDuringRelink":"A","sharedShaders":2,"relinkCalls":1,"preRelinkProgramStateChecks":2,"postRelinkProgramStateChecks":2,"preRelinkElementReadbacks":4,"postRelinkLocationsFresh":True,"retainedLocationsEqual":True,"zeroElementReadbacks":2,"zeroComponents":8,"retainedElementReadbacks":4,"positiveRelinkUploads":1,"positiveRelinkElementReadbacks":2,"preclearColor":[240,192,144,96],"preclearBytes":256,"preclearHash":1645400517,"newFirst":[144,80,24,40],"newSecond":[120,104,192,240],"drawSequence":["A","B","A","A-retained","B-zero","B-updated","A"],"phase":22,"sites":[76,77,78,79,80,81,82,83,84,85,86,87,88,89,90],"noAUploadOrRelinkAfterInitialUpload":True}
    assert source_map["programIsolation"]=={"distinctPrograms":2,"sharedAttachedShaders":2,"attachmentIdentityChecks":2,"secondProgramLocationSite":74,"secondProgramLocationsIndependentlyQueried":True,"programSequence":["A","B","A"],"isolationChecks":2,"currentElementReadbacks":4,"inactiveElementReadbacks":4,"returnSite":75,"noUploadOnReturn":True,"sites":[24,25,26,27,28],"phase":19}
    assert source_map["uniformElementColors"]=={"first":[32,96,12,20],"second":[56,64,160,224],"otherFirst":[112,48,28,36],"otherSecond":[80,72,176,208]}
    elements=source_map["uniformElementColors"]
    assert colors[0]==elements["first"][:2]+elements["second"][2:] and colors[2]==elements["otherFirst"][:2]+elements["otherSecond"][2:] and colors[4]==colors[6]==colors[12]==colors[0] and colors[8]==[0,0,0,255] and colors[10]==source_map['isolatedRelink']['newSecond'][:2]+source_map['isolatedRelink']['newFirst'][2:3]+[255] and fnv(bytes(source_map['isolatedRelink']['preclearColor'])*64)==v['preclearHash']
    assert source_map["sharedFragmentRecompile"]["retainedAIfNewExecutable"]==elements["second"][:2]+elements["first"][2:3]+[255] and colors[6]==source_map["sharedFragmentRecompile"]["retainedADraw"]!=source_map["sharedFragmentRecompile"]["retainedAIfNewExecutable"]
    assert all(a>0 and b>0 and a!=b for a,b in zip(elements["first"]+elements["second"],elements["otherFirst"]+elements["otherSecond"]))
    assert source_map["queryNames"]==["tint","missingUniform","position","missingAttribute","firstColor","missingColor"]
    assert source_map["querySites"]==[QUERY_CONTEXT_SITE,QUERY_ERROR_SITE,UNIFORM_CONTROL_SITE,ATTRIBUTE_CONTROL_SITE,FRAGMENT_RANGE_SITE]
    observed=accepted=fragment_exact=0
    for locations in product(range(1,5),repeat=6):
        x=deepcopy(good)
        for k,loc in zip(QUERY_PREFIXES,locations):x["outputQueries"][k+"LocationCategory"]=loc
        x["outputQueries"]["activeUniformRequeryLocationCategory"]=locations[0]
        x["outputQueries"]["activeAttributeRequeryLocationCategory"]=locations[2]
        x["outputQueries"]["arrayZeroLocationCategory"]=locations[0]
        x["outputQueries"]["arrayOneLocationCategory"]=3 if locations[0]==2 else 2
        should_pass=locations[0] in (2,3,4) and locations[1:4]==(1,3,1)
        assert full_pass(x,-1)==should_pass
        if should_pass:
            assert full_pass(*parse_result(output(x)))
            assert group_match(x["outputQueries"],4)==(locations[4:]==(2,1))
        observed+=1;accepted+=int(should_pass);fragment_exact+=int(should_pass and locations[4:]==(2,1))
    assert (observed,accepted,fragment_exact)==(4096,48,3)
    early={k:0 for k in QUERY_FIELDS}
    linked_only={**good["outputQueries"],**{k:0 for k in ENUM_FIELDS+ARRAY_FIELDS}}
    assert query_diagnostic_consistent(early,13,{"failedCheck":1},{})
    assert not query_diagnostic_consistent(good["outputQueries"],13,{"failedCheck":1},{})
    assert not query_diagnostic_consistent(early,15,{"failedCheck":1},{})
    assert query_diagnostic_consistent(early,8,{"failedCheck":MINOR_SITE},{})
    assert query_diagnostic_consistent(linked_only,15,{"failedCheck":ENUM_CONTEXT_SITE},{})
    assert not query_diagnostic_consistent(linked_only,16,{"failedCheck":1},{})
    for site,key,bad in ((QUERY_ERROR_SITE,"fragmentActiveErrorCategory",2),(UNIFORM_CONTROL_SITE,"uniformActiveLocationCategory",1),(ATTRIBUTE_CONTROL_SITE,"attributeActiveLocationCategory",2),(FRAGMENT_RANGE_SITE,"fragmentActiveLocationCategory",5)):
        x=deepcopy(good);x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=14,nativeDiagnostic={"lastCompletedPhase":14,"failedCheck":site},outputQueries=deepcopy(linked_only))
        x["outputQueries"][key]=bad
        assert not full_pass(*parse_result(output(x,0)))
        assert not query_diagnostic_consistent(x["outputQueries"],15,x["nativeDiagnostic"],{})
    enum_negative_prefixes=0
    for group in range(2):
        for index,(a,b) in enumerate(ENUM_STAGES):
            for i in range(a,b):
                for bad in range(1,ENUM_MAX[i]+1):
                    key=ENUM_FIELDS[group*13+i]
                    if bad==good["outputQueries"][key]:continue
                    q=deepcopy(linked_only)
                    for k in ENUM_FIELDS[:group*13+b]:q[k]=good["outputQueries"][k]
                    q[key]=bad
                    x=deepcopy(good);x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=15,nativeDiagnostic={"lastCompletedPhase":15,"failedCheck":ENUM_SITES[index]},outputQueries=q)
                    assert not full_pass(*parse_result(output(x,0)))
                    assert not query_diagnostic_consistent(q,16,x["nativeDiagnostic"],{})
                    assert not query_diagnostic_consistent(q,15,{"failedCheck":ENUM_SITES[(index+1)%4]},{})
                    enum_negative_prefixes+=1;rejected+=1
    assert enum_negative_prefixes==42
    array_cases=array_valid=0
    for zero,one,alias,distinct,outside in product(range(1,5),range(1,5),(1,2),(1,2),range(1,5)):
        q=deepcopy(good["outputQueries"])
        q.update(arrayZeroLocationCategory=zero,arrayOneLocationCategory=one,arrayZeroAliasCategory=alias,arrayOneDistinctCategory=distinct,arrayOutOfRangeLocationCategory=outside)
        should=zero==2 and one in (3,4) and alias==distinct==outside==1
        assert array_locations_match(q)==should
        x=deepcopy(good);x["outputQueries"]=q
        assert full_pass(x,-1)==should
        if should:assert full_pass(*parse_result(output(x)))
        array_cases+=1;array_valid+=int(should)
    assert (array_cases,array_valid)==(256,2)
    enum_only={**good["outputQueries"],**{k:0 for k in ARRAY_FIELDS}}
    assert array_locations_match(enum_only) is None and not query_diagnostic_consistent(enum_only,16,None,{})
    for k in ARRAY_FIELDS:
        q=deepcopy(good["outputQueries"]);q[k]=2 if q[k]==1 else 1
        assert array_locations_match(q) is False
        x=deepcopy(good);x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=15,nativeDiagnostic={"lastCompletedPhase":15,"failedCheck":ARRAY_SITE},outputQueries=q)
        assert not full_pass(*parse_result(output(x,0)))
        assert not query_diagnostic_consistent(q,16,x["nativeDiagnostic"],{})
        assert not query_diagnostic_consistent(q,15,{"failedCheck":ENUM_SITES[-1]},{});rejected+=1
    for site in ISOLATION_SITES:
        x=deepcopy(good);x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=19,nativeDiagnostic={"lastCompletedPhase":19,"failedCheck":site})
        assert not full_pass(*parse_result(output(x,0)))
        for phase in (18,20):
            assert not query_diagnostic_consistent(x["outputQueries"],phase,{"failedCheck":site},{})
            rejected+=1
    for site in PAIR_SITES:
        x=deepcopy(good);x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=16,nativeDiagnostic={"lastCompletedPhase":16,"failedCheck":site})
        assert not full_pass(*parse_result(output(x,0)))
        for phase in (15,17):
            assert not query_diagnostic_consistent(x["outputQueries"],phase,{"failedCheck":site},{})
            rejected+=1
    for site in RELINK_SITES:
        x=deepcopy(good);x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=22,nativeDiagnostic={"lastCompletedPhase":22,"failedCheck":site})
        assert not full_pass(*parse_result(output(x,0)))
        for phase in (21,23):
            assert not query_diagnostic_consistent(x["outputQueries"],phase,{"failedCheck":site},{})
            rejected+=1
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for k in NATIVE:
        x=deepcopy(good);x["native"].pop(k);cases.append(x)
        x=deepcopy(good);x["native"][k]+=1;cases.append(x)
    for i in range(29):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(28):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2]);cases.append(x)
    for k in QUERY_FIELDS:
        x=deepcopy(good);x["outputQueries"].pop(k);cases.append(x)
        for bad in (-1,6,True,0):
            x=deepcopy(good);x["outputQueries"][k]=bad;cases.append(x)
    for k in QUERY_PREFIXES:
        x=deepcopy(good);x["outputQueries"][k+"ErrorCategory"]=2;cases.append(x)
        x=deepcopy(good);x["outputQueries"][k+"LocationCategory"]=5;cases.append(x)
    for k,bad in (("uniformActiveLocationCategory",1),("uniformAbsentLocationCategory",2),("attributeActiveLocationCategory",2),("attributeAbsentLocationCategory",2)):
        x=deepcopy(good);x["outputQueries"][k]=bad;cases.append(x)
    for value in (None,early,{**good["outputQueries"],"rawLocation":7},{**good["outputQueries"],"rawGlName":7}):
        x=deepcopy(good);x["outputQueries"]=value;cases.append(x)
    x=deepcopy(good);x["native"]["rawPixelBytes"]=[165];cases.append(x)
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"machine": 62','"machine": 62, "machine": 62')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    status=classify_instrumentation(checkpoints(range(33))+output(good))
    assert status["checkpointSequenceValid"] and status["checkpointCount"]==33 and status["lastNativePhase"]==29 and diagnostic_consistent(good,status)
    for seq in ([1],[0,2],[0,0],list(range(34))):
        assert not classify_instrumentation(checkpoints(seq))["checkpointSequenceValid"];rejected+=1
    for bad in ("INSTRUMENTATION_STATUS_CODE: 100\n","INSTRUMENTATION_STATUS: blacklabCheckpoint=0\n"):
        assert not classify_instrumentation(bad)["checkpointSequenceValid"];rejected+=1
    admitted=("x86_64","x86_64","35","x86_64,arm64-v8a")
    assert native_guest_admission(*admitted) and native_guest_admission("x86_64","x86_64","35","x86_64")
    for i,bad in enumerate(("arm64-v8a","aarch64","34","arm64-v8a,x86_64")):
        changed=list(admitted);changed[i]=bad
        assert not native_guest_admission(*changed);rejected+=1
    assert selected_x86_64("    primaryCpuAbi=x86_64\n    secondaryCpuAbi=null\n")
    for bad in ("","primaryCpuAbi=arm64-v8a\n","primaryCpuAbi=x86_64\nprimaryCpuAbi=x86_64\n","primaryCpuAbi=x86_64\nprimaryCpuAbi=arm64-v8a\n"):
        assert not selected_x86_64(bad);rejected+=1
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,"queryCategoryCombinationsChecked":observed,"validControlCombinations":accepted,"fragmentExactWithValidControls":fragment_exact,"twoDistinctProgramObjectsAndVertexBufferRequired":True,"batch137SourcePinned":True,"secondIsolatedRelinkAWhileBCurrentRequired":True,"retainedBExecutableAndArraysBeforeAndAfterAUploadRequired":True,"secondIndependentPreclearAndZeroAComponentsRequired":True,"sameLiveFragmentReattachWithoutRelinkOrUploadRequired":True,"bothExecutablesAndArraysRetainedAfterReattachRequired":True,"originalDetachFailureArchived":True,"localizedTailFailureArchived":True,"exactRequestedCapacityAndOutsideCanariesRequired":True,"allFunctionalDetachPredicatesRetained":True,"oneSharedFragmentDetachFromCurrentBAfterUploadRequired":True,"bothLinkedExecutablesAndUniformArraysRetainedAfterDetachRequired":True,"exactAttachmentSetsAndLiveUnflaggedShadersRequired":True,"sharedFragmentRecompileAndExactSourceReadbackRequired":True,"currentAOldExecutableBeforeRebindAndNewBExecutableRequired":True,"activeInterfaceEnumerationRequired":True,"enumerationNegativePrefixesChecked":enum_negative_prefixes,"enumeratedNameRequeryRequired":True,"arrayLocationCombinationsChecked":array_cases,"validArrayLocationCombinations":array_valid,"arrayElementIsolationRequired":True,"bulkUniformCountTwoRequired":True,"bulkReadbacksBothElementsRequired":True,"sameShaderAttachmentIdentityRequired":True,"independentSecondProgramLocationsRequired":True,"currentAndInactiveProgramBothElementReadbacksRequired":True,"noUploadOnReturnRequired":True,"abaPixelOracleRequired":True,"inactiveOnlyRelinkRequired":True,"noRebindBeforeRetainedADrawAndNoUploadBeforeBZeroDrawRequired":True,"currentProgramBindingAndLocationsRetainedRequired":True,"bothOriginalAttachmentSetsRequired":True,"freshRelinkLocationsRequired":True,"zeroBeforeUploadAndIndependentPreclearRequired":True,"retainedAFullElementsAndPixelsRequired":True,"positiveBUploadAndPixelsRequired":True,"undeclaredNativeIdentifiersRejected":True,"pixelOracleIndependentOfFragmentQueryMatch":True,"partialNotPromoted":True}))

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
    lib=root/"libblackx86secondrelink.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/x86_64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackx86secondrelink.so",
           HERE/"arm_texture_layers_probe.c","-lEGL","-lGLESv3","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,62),
         "jni_shared_elf_identity")
    dynamic=w.run([compiler.parent/"llvm-readelf","-d",lib],timeout=30).stdout
    needed=re.findall(r"\(NEEDED\).*?\[([^\]]+)\]",dynamic)
    need(needed.count("libEGL.so")==1 and needed.count("libGLESv3.so")==1,"egl_gles3_dependencies_missing_or_ambiguous")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/x86_64/libblackx86secondrelink.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Native x86_64 Shader Interface Queries"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/x86_64/libblackx86secondrelink.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":62,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,"eglGles3DependenciesVerified":True,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_native_x86_64_post_reattach_second_relink",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "nativeEs3PbufferContextVerified":False,"nativeArrayLayerStorageVerified":False,"nativeLayerAttachmentSwitchingVerified":False,"nativeSelectiveLayerUpdateVerified":False,"nativeArraySamplerPixelsVerified":False,"nativeTextureLayerRetirementVerified":False,"postReattachSecondRelinkResourceRetirementVerified":False,
            "nativeWindowPresentationVerified":False,"physicalGpuVerified":False,"crossContextSharingVerified":False,"arbitraryVertexFormatsVerified":False,"arrayMipmappingVerified":False,"arrayFilteringVerified":False,"textureLayerPerformanceVerified":False,"generalEs3CompatibilityVerified":False,
            "gameTextureLayerPathTested":False,"rawGlNamesRetained":False,"rawPixelBytesRetained":False,
            "appResultObserved":False,"probeCompleted":False,"translationAdvertisementVerified":False,
            "instrumentationDiagnosticEnabled":True,"rawInstrumentationOutputRetained":False,
            "arm64InstallAttempted":False,"installedArm64AbiSelected":False,"translatedArm64PostReattachSecondRelinkVerified":False,"nativeX86GuestAdmissionVerified":False,"x86InstallAttempted":False,"installedX86AbiSelected":False,"nativeX86UniformDrivenOutputBehaviorVerified":False,"nativeX86PostReattachSecondRelinkVerified":False,"uniformUpdateAndDisabledTargetPixelsVerified":False,"batch75AcceptanceRemainsFalse":True,"batch93ExactAcceptanceRemainsFalse":True,"batch94ExplicitLodAcceptanceUnchanged":True,"batch95GeneratedLodAcceptanceUnchanged":True,"batch96LinearAcceptanceUnchanged":True,"batch97TrilinearAcceptanceUnchanged":True,"batch98ImplicitLodAcceptanceUnchanged":True,"batch99SamplerOverrideAcceptanceUnchanged":True,"batch100MultiUnitSamplerAcceptanceUnchanged":True,"batch101BoundSubimageAcceptanceUnchanged":True,"batch102BaSubimageAcceptanceUnchanged":True,"batch103ExactAcceptanceRemainsFalse":True,"batch104MrtBehaviorAcceptanceUnchanged":True,"batch105ConstantOutputBehaviorAcceptanceUnchanged":True,"batch105QueryMismatchAcceptanceUnchanged":True,"batch106NativeX86ComparisonAcceptanceUnchanged":True,"batch107CallRouteComparisonAcceptanceUnchanged":True,"uniformQueriesMatch":None,"attributeQueriesMatch":None,"fragmentQueriesMatchDeclaredAndAbsent":None,"allSixQueriesObserved":False,"allSixQueriesNoError":None,"batch108ShaderInterfaceComparisonAcceptanceUnchanged":True,"batch109Gles31CapabilityAcceptanceRemainsFalse":True,"batch110FragmentLayoutComparisonAcceptanceUnchanged":True,"batch111FragmentQueryTimingAcceptanceUnchanged":True,"batch112ProgramBinaryCapabilityAcceptanceRemainsFalse":True,"batch113ProgramLinkStateAcceptanceUnchanged":True,"batch114ProgramRelinkNamesAcceptanceUnchanged":True,"batch115UniformRelinkNamesAcceptanceUnchanged":True,"activeUniformEnumerationMatches":None,"activeAttributeEnumerationMatches":None,"uniformArrayLocationsMatch":None,"batch116ActiveInterfaceEnumerationAcceptanceUnchanged":True,"batch117UniformArrayLocationsAcceptanceUnchanged":True,"batch118UniformArrayBulkAcceptanceUnchanged":True,"batch119UniformIgnoredLocationAcceptanceUnchanged":True,"batch120UniformInvalidTypeAcceptanceUnchanged":True,"batch121NegativeCountAcceptanceRemainsFalse":True,"batch122UniformProgramRebindAcceptanceUnchanged":True,"batch123UniformScalarComponentsAcceptanceUnchanged":True,"batch124UniformDefaultZeroAcceptanceUnchanged":True,"batch125UniformRelinkResetAcceptanceUnchanged":True,"batch126UniformProgramIsolationAcceptanceUnchanged":True,"batch127UniformInactiveProgramDeleteAcceptanceUnchanged":True,"batch128UniformCurrentProgramDeleteAcceptanceUnchanged":True,"batch129ShaderDeferredDeleteAcceptanceUnchanged":True,"batch130UniformIsolatedRelinkAcceptanceUnchanged":True,"batch131UniformCurrentRelinkAcceptanceUnchanged":True,"batch132SharedShaderRecompileAcceptanceUnchanged":True,"batch133ShaderRecompileRetentionAcceptanceUnchanged":True,"batch134InactiveShaderRelinkAcceptanceUnchanged":True,"batch135FirstAttemptAcceptanceRemainsFalse":True,"batch135DiagnosticAcceptanceRemainsFalse":True,"batch136ExactCapacityAcceptanceUnchanged":True,"batch137ReattachAcceptanceUnchanged":True,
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
            stage="synthetic_shader_interface_build"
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
                w.run(["avdmanager","create","avd","--force","--name","black_arm_instance",
                       "--package",w.IMAGE,"--device","pixel_2"],timeout=60,env=env,input_data="no\n")
                stage="boot_single_avd"
                args=["emulator","-avd","black_arm_instance","-port",serial.split("-")[1],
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
                stage="native_x86_guest_admission"
                abilist=w.adb(serial,"shell","getprop","ro.product.cpu.abilist").stdout.strip()
                bridge=w.adb(serial,"shell","getprop","ro.dalvik.vm.native.bridge").stdout.strip()
                report["nativeX86GuestAdmission"]={"x86PrimaryAbiAdvertised":abilist.split(",")[0]=="x86_64",
                    "arm64AbiAlsoAdvertised":"arm64-v8a" in abilist.split(","),
                    "bridgeMatchesBatch105Environment":bridge=="libndk_translation.so"}
                need(native_guest_admission(abi,kernel,api,abilist),"native_x86_guest_not_admitted")
                report["nativeX86GuestAdmissionVerified"]=True
                stage="install_x86_only_synthetic_app"
                report["x86InstallAttempted"]=True
                install=w.adb(serial,"install","--no-streaming",str(apk),timeout=60,check=False)
                report["installExitCode"]=install.returncode
                report["installSuccessMarker"]="Success" in install.stdout.splitlines()
                need(install.returncode==0 and report["installSuccessMarker"],"x86_only_install_failed")
                report["syntheticApkInstalled"]=True
                stage="selected_package_abi"
                pkg=w.adb(serial,"shell","dumpsys","package",PACKAGE,timeout=30,check=False)
                report["packageAbiQueryExitCode"]=pkg.returncode
                report["installedX86AbiSelected"]=pkg.returncode==0 and selected_x86_64(pkg.stdout)
                need(report["installedX86AbiSelected"],"x86_package_selection_unverified")
                stage="native_post_reattach_second_relink_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                report["instrumentationTransportExitZero"]=result.returncode==0
                report["instrumentationStatus"]=classify_instrumentation(result.stdout)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                q=app["outputQueries"]
                report["allSixQueriesObserved"]=valid_queries(q) and q[QUERY_FIELDS[0]]!=0
                if report["allSixQueriesObserved"]:
                    report["allSixQueriesNoError"]=no_query_errors(q)
                report["uniformQueriesMatch"]=group_match(q,0)
                report["attributeQueriesMatch"]=group_match(q,2)
                report["fragmentQueriesMatchDeclaredAndAbsent"]=group_match(q,4)
                report["activeUniformEnumerationMatches"]=enumeration_match(q,0)
                report["activeAttributeEnumerationMatches"]=enumeration_match(q,1)
                report["uniformArrayLocationsMatch"]=array_locations_match(q)
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["checkpointReportConsistent"]=diagnostic_consistent(app,report["instrumentationStatus"])
                need(report["checkpointReportConsistent"],"checkpoint_report_mismatch")
                need(full_pass(app,code),"native_post_reattach_second_relink_oracle_failed")
                need(report["instrumentationStatus"]["checkpointCount"]==33,"complete_checkpoint_sequence_required")
                report["nativeEs3PbufferContextVerified"]=True
                report["postReattachSecondRelinkResourceRetirementVerified"]=True
                report["probeCompleted"]=True
                report["nativeX86UniformDrivenOutputBehaviorVerified"]=True
                report["nativeX86PostReattachSecondRelinkVerified"]=True
                report["uniformUpdateAndDisabledTargetPixelsVerified"]=True
                report["outcome"]="x86_64_app_post_reattach_second_relink_and_uniform_pixels_native_guest_verified"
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
