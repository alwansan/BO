#!/usr/bin/env python3
"""Native x86_64 fragment highp reflection and faceforward orientation classification."""
import hashlib
import json
import math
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
PACKAGE="org.blacklab.x86reflectfaceforwarddraw"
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
MAX_CHECK_SITE=104
ISOLATION_SITES=[24,25,26,27,28,75,*range(76,87),96]
PAIR_SITES=[20,21,74]
DIAGNOSTIC_FIELDS={"lastCompletedPhase","failedCheck"}
NATIVE=tuple(["machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","mrtLimitsAdmitted","framebufferCreated","targetTexturesCreated","targetRoutingChecks","rasterStateVerified","compiledShaders","linkedPrograms","vertexArrayCreated","queryAttempts","queryNoErrorCount","initialDraws","returnedFirstProgramDraws","targetClears","readbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","totalByteComparisons","disabledTargetBytes","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","uniformWrites","uniformReadbackMatches","vertexBufferCreated","vertexAttributeVerified","activeInterfaceCountsVerified","activeInterfaceMaxNameLengthsVerified","activeInterfaceRecordsVerified","enumeratedLocationsVerified","arrayLocationsVerified","inactiveProgramElementReadbacks","bulkUniformCalls","bulkUniformElementsReadbacks","read4Matches","read4Hash","read5Matches","read5Hash","programIsolationChecks","currentProgramElementReadbacks","secondProgramDraws","secondProgramLocationsVerified","returnedFirstProgramVerified","distinctProgramsVerified","matchingShaderAttachments","reflectFaceforwardStages","reflectFaceforwardBindingChecks","reflectFaceforwardStoreStateChecks","reflectFaceforwardPointerChecks","reflectFaceforwardReadCalls","reflectFaceforwardMapStateChecks","reflectFaceforwardUnmaps","reflectFaceforwardPostUnmappedChecks","reflectFaceforwardReadBytes","reflectFaceforwardCompletionChecks","reflectFaceforwardDisabledDraws","reflectFaceforwardEnabledDraws","reflectFaceforwardDrawPointerChecks","reflectFaceforwardDrawVertices","reflectFaceforwardCoveredPixels","reflectFaceforwardClearedPixels","reflectFaceforwardPreclearChecks","reflectFaceforwardDrawStateChecks","reflectFaceforwardRestoreChecks","reflectFaceforwardAttachmentChecks","reflectFaceforwardSeedClears","reflectFaceforwardSeedStateChecks","reflectFaceforwardRetired","reflectFaceforwardClassificationDraws","reflectFaceforwardClassificationVertices","reflectFaceforwardClassificationStateChecks","eventCount"])
EXPECTED=[62,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,13,1,2,2,1,6,6,1,1,6,6,256,2220020165,256,1946587589,256,2599275717,256,1946587589,1536,768,1,10,1,1,1,1,1,1,2,4,1,3,2,2,2,2,1,4,2,4,256,2220020165,256,1946587589,2,4,1,1,1,1,2,2,4,2,2,2,2,2,2,96,2,2,1,3,18,25,39,3,3,3,2,2,3,1,1,6,1,29]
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
        if site in (90,*range(97,105)):return phase==9 and not observed
        if site in (91,92,93):return phase==10 and not observed
        if site in (94,95):return phase==(22 if site==94 else 23) and complete_queries(q)
        if site in ISOLATION_SITES:return phase==19 and complete_queries(q)
        if site in PAIR_SITES:return phase==16 and complete_queries(q)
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
    return len(names)==len(set(names))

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
    for old,new in (("2220020165L","2220020165"),("2220020165L","399059433"),("\"machine\",\"pointerBytes\"","\"pointerBytes\",\"machine\""),("EXPECTED={62,8,","EXPECTED={62,8,8,"),("\"uniformActiveLocationCategory\"","\"fakeCategory\""),("2599275717","2599275716"),("EXPECTED={62,8,","EXPECTED={62,9,")):
        mutant=java.replace(old,new,1);assert mutant!=java and not java_oracle(mutant);rejected+=1
    colors=[[32,96,160,224],[8,40,72,104],[112,48,176,208],[8,40,72,104],[32,96,160,224],[8,40,72,104]]
    def fnv(data):
        h=2166136261
        for b in data:h=((h^b)*16777619)&0xffffffff
        return h
    images=[bytes(color)*64 for color in colors];v=good["native"]
    destination=[16,64,128,240]
    initial,patch,reference=46,208,99
    vertices=[(-1,-1),(1.125,-1),(-1,1.125),(-1,1.125),(1.125,1.125),(1.125,-1)]
    def cross(a,b,c):return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
    triangles=[vertices[:3],vertices[3:]]
    assert cross(*triangles[0])>0 and cross(*triangles[1])<0
    def contains(t,p):
        edges=[cross(t[i],t[(i+1)%3],p) for i in range(3)]
        return all(e>0 for e in edges) or all(e<0 for e in edges)
    points=[((x+.5)/4-1,(y+.5)/4-1) for y in range(8) for x in range(8)]
    faces=[tuple(contains(t,q) for t in triangles) for q in points]
    assert all(a!=b for a,b in faces) and sum(a for a,b in faces)==36
    weights=[1.75+0.5*x for x,y in vertices]
    assert all(w>0 and abs(x)<w and abs(y)<w for (x,y),w in zip(vertices,weights))
    projected=[(x/w,y/w) for (x,y),w in zip(vertices,weights)]
    projected_triangles=[projected[:3],projected[3:]]
    assert cross(*projected_triangles[0])>0 and cross(*projected_triangles[1])<0
    assert all(abs(cross(t[i],t[(i+1)%3],p))>1e-9 for t in projected_triangles for p in points for i in range(3))
    projected_faces=[tuple(contains(t,p) for t in projected_triangles) for p in points]
    assert all(not(a and b) for a,b in projected_faces)
    accepted_pixels=[a or b for a,b in projected_faces]
    inverse=[7*(2*x-7)>=-2*(23-2*x) and 28*(2*x-7)<=9*(23-2*x) and 7*(2*y-7)>=-2*(23-2*x) and 28*(2*y-7)<=9*(23-2*x) for y in range(8) for x in range(8)]
    assert accepted_pixels==inverse
    assert sum(a for a,b in projected_faces)==17 and sum(b for a,b in projected_faces)==8
    assert accepted_pixels.count(True)==25 and accepted_pixels.count(False)==39
    assert [sum(accepted_pixels[y*8:(y+1)*8]) for y in range(8)]==[0,2,5,5,5,5,3,0]
    def inputs(x,y):
        a=(x-3,y-3,x-y);j=(x+y)%3;k=(x+2*y+1)%3;l=(2*x+y+2)%3
        n=tuple((1 if x%2==0 else -1) if i==j else 0 for i in range(3))
        r=tuple((1 if y%2==0 else -1) if i==k else 0 for i in range(3))
        f=tuple((1 if (x+y)%2==0 else -1) if i==l else 0 for i in range(3))
        return a,n,r,f,j,k,l
    def dot(a,b):return sum(u*v for u,v in zip(a,b))
    def model(x,y,variant=0):
        a,n,r,f,_,_,_=inputs(x,y);d=dot(a,n);e=dot(a,r)
        p=tuple(u-2*d*v for u,v in zip(a,n));q=tuple(v if e<0 else -v for v in f)
        return (p+q,a+q,tuple(u-d*v for u,v in zip(a,n))+q,tuple(u+2*d*v for u,v in zip(a,n))+q,p+tuple(v if e<=0 else -v for v in f),p+tuple(-v if e<0 else v for v in f),p+tuple(v if d<0 else -v for v in f),p+tuple(v if e<0 else -v for v in r))[variant]
    def score(values):
        a,b,c,d,e,f=values
        return a+2*b-c+2*d-3*e+4*f
    classes=[];samples=[];scores=[];lane_samples=[];all_values=[];result_signs=[[0]*3 for _ in range(6)];dot_signs=[0]*3
    for i,face in enumerate(projected_faces):
        x=i%8;y=i//8;samples.append((x,y));values=model(x,y)
        a,n,r,f,j,k,l=inputs(x,y)
        assert all(isinstance(v,int) and abs(v)<=7 for col in (a,n,r,f) for v in col)
        assert all(dot(v,v)==1 for v in (n,r,f))
        z=a[k]*(1 if y%2==0 else -1)
        closed=tuple(-v if i==j else v for i,v in enumerate(a))+tuple((1 if z<0 else -1)*(1 if (x+y)%2==0 else -1) if i==l else 0 for i in range(3))
        assert values==closed and dot(a,a)==dot(values[:3],values[:3]) and dot(a,r)==z
        value_score=score(values)
        assert value_score== (-(x-3) if j==0 else x-3)+2*(-(y-3) if j==1 else y-3)-(-(x-y) if j==2 else x-y)+(2 if l==0 else -3 if l==1 else 4)*(1 if (x+y)%2==0 else -1)*(1 if z<0 else -1)
        all_values.append(values)
        if not any(face):
            classes.append(0);continue
        scores.append(value_score);lane_samples.append(values);dot_signs[int(z>0)-int(z<0)+1]+=1
        for lane,n in enumerate(values):
            result_signs[lane][int(n>0)-int(n<0)+1]+=1
        classes.append(2 if value_score>=-1 else 1)
    assert [classes.count(k) for k in range(3)]==[39,7,18]
    assert [min(scores),max(scores)]==[-10,13] and [sum(n< -1 for n in scores),scores.count(-1),sum(n> -1 for n in scores)]==[7,3,15]
    assert [[min(values[lane] for values in lane_samples),max(values[lane] for values in lane_samples)] for lane in range(6)]==[[-2,2],[-3,3],[-5,4],[-1,1],[-1,1],[-1,1]]
    assert [[min(values[lane] for values in all_values),max(values[lane] for values in all_values)] for lane in range(6)]==[[-4,4],[-4,4],[-7,7],[-1,1],[-1,1],[-1,1]]
    assert result_signs==[[11,5,9],[9,5,11],[11,5,9],[4,17,4],[5,17,3],[5,16,4]] and dot_signs==[12,2,11]
    assert max(abs(v) for x,y in samples for col in inputs(x,y)[:4] for v in col)==7
    palette=[destination,colors[2],[176,48,112,208]]
    def class_image(cs):return b''.join(bytes(palette[k]) for k in cs)
    alternatives=[fnv(class_image([0 if not k else 2 if score(model(*sample,variant))>=-1 else 1 for k,sample in zip(classes,samples)])) for variant in range(1,8)]
    assert alternatives==[3066110149,401529029,483062469,1139626693,3855697093,406247365,2524325573]
    assert len(set(alternatives+[fnv(class_image(classes))]))==8
    assert fnv(class_image(classes))==2599275717 and fnv(class_image([1 if k else 0 for k in classes]))==1877114053 and fnv(class_image([2 if k else 0 for k in classes]))==3133780933
    images[2]=class_image(classes)
    assert images[0]==images[4] and images[1]==images[3]==images[5] and all(a!=b for a,b in zip(images[0],images[2]))
    assert [fnv(img) for img in images]==[v[f"read{i}Hash"] for i in range(6)]
    assert all(v[f"read{i}Matches"]==256 for i in range(6)) and v["totalByteComparisons"]==1536 and v["disabledTargetBytes"]==768
    assert v["compiledShaders"]==2 and v["linkedPrograms"]==2 and v["initialDraws"]==v["returnedFirstProgramDraws"]==v["secondProgramDraws"]==1
    assert v["readbacks"]==v["targetClears"]==6 and v["queryAttempts"]==v["queryNoErrorCount"]==6
    assert v["uniformWrites"]==2 and v["uniformReadbackMatches"]==4 and v["bulkUniformCalls"]==2 and v["bulkUniformElementsReadbacks"]==4 and v["vertexAttributeVerified"]==3 and v["programIsolationChecks"]==2 and v["currentProgramElementReadbacks"]==4 and v["secondProgramLocationsVerified"]==1 and v["returnedFirstProgramVerified"]==1 and v["glErrorsAbsent"]==1 and v["arrayLocationsVerified"]==1 and v["inactiveProgramElementReadbacks"]==4 and v["vertexBufferCreated"]==1 and v["targetRoutingChecks"]==13 and v["glObjectsDeleted"]==10 and v["distinctProgramsVerified"]==1 and v["matchingShaderAttachments"]==2 and v["reflectFaceforwardStages"]==2 and v["reflectFaceforwardBindingChecks"]==4 and v["reflectFaceforwardStoreStateChecks"]==2 and v["reflectFaceforwardPointerChecks"]==2 and v["reflectFaceforwardReadCalls"]==2 and v["reflectFaceforwardMapStateChecks"]==2 and v["reflectFaceforwardUnmaps"]==2 and v["reflectFaceforwardPostUnmappedChecks"]==2 and v["reflectFaceforwardReadBytes"]==96 and v["reflectFaceforwardCompletionChecks"]==2 and v["reflectFaceforwardDisabledDraws"]==2 and v["reflectFaceforwardEnabledDraws"]==1 and v["reflectFaceforwardDrawPointerChecks"]==3 and v["reflectFaceforwardDrawVertices"]==18 and v["reflectFaceforwardCoveredPixels"]==25 and v["reflectFaceforwardClearedPixels"]==39 and v["reflectFaceforwardPreclearChecks"]==3 and v["reflectFaceforwardDrawStateChecks"]==3 and v["reflectFaceforwardRestoreChecks"]==3 and v["reflectFaceforwardAttachmentChecks"]==2 and v["reflectFaceforwardSeedClears"]==2 and v["reflectFaceforwardSeedStateChecks"]==3 and v["reflectFaceforwardRetired"]==1 and v["reflectFaceforwardClassificationDraws"]==1 and v["reflectFaceforwardClassificationVertices"]==6 and v["reflectFaceforwardClassificationStateChecks"]==1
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
    baseline_bytes=(HERE.parent/"x86_app_uniform_program_isolation"/"arm_texture_layers_probe.c").read_bytes()
    assert hashlib.sha1(b"blob "+str(len(baseline_bytes)).encode("ascii")+b"\x00"+baseline_bytes).hexdigest()=="7753f9abb08b3c7ae5935a6065d680d16586a4af"
    expected_source=baseline_bytes.decode("utf-8")
    replacements=[["/* Batch126 two distinct linked programs with identical shaders and isolated uniform arrays across A-B-A draws. */","/* Batch210 highp reflection and faceforward orientation with small signed integral matrix entries. */"],["F_MATCHING_SHADER_ATTACHMENTS, F_EVENT_COUNT, F_FIELD_COUNT","F_MATCHING_SHADER_ATTACHMENTS, F_REFLECT_FACEFORWARD_STAGES, F_REFLECT_FACEFORWARD_BINDING_CHECKS, F_REFLECT_FACEFORWARD_STORE_STATE_CHECKS, F_REFLECT_FACEFORWARD_POINTER_CHECKS, F_REFLECT_FACEFORWARD_READ_CALLS, F_REFLECT_FACEFORWARD_MAP_STATE_CHECKS, F_REFLECT_FACEFORWARD_UNMAPS, F_REFLECT_FACEFORWARD_POST_UNMAPPED_CHECKS, F_REFLECT_FACEFORWARD_READ_BYTES, F_REFLECT_FACEFORWARD_COMPLETION_CHECKS, F_REFLECT_FACEFORWARD_DISABLED_DRAWS, F_REFLECT_FACEFORWARD_ENABLED_DRAWS, F_REFLECT_FACEFORWARD_DRAW_POINTER_CHECKS, F_REFLECT_FACEFORWARD_DRAW_VERTICES, F_REFLECT_FACEFORWARD_COVERED_PIXELS, F_REFLECT_FACEFORWARD_CLEARED_PIXELS, F_REFLECT_FACEFORWARD_PRECLEAR_CHECKS, F_REFLECT_FACEFORWARD_DRAW_STATE_CHECKS, F_REFLECT_FACEFORWARD_RESTORE_CHECKS, F_REFLECT_FACEFORWARD_ATTACHMENT_CHECKS, F_REFLECT_FACEFORWARD_SEED_CLEARS, F_REFLECT_FACEFORWARD_SEED_STATE_CHECKS, F_REFLECT_FACEFORWARD_RETIRED, F_REFLECT_FACEFORWARD_CLASSIFICATION_DRAWS, F_REFLECT_FACEFORWARD_CLASSIFICATION_VERTICES, F_REFLECT_FACEFORWARD_CLASSIFICATION_STATE_CHECKS, F_EVENT_COUNT, F_FIELD_COUNT"],["static void verify_program_isolation(State *s,","static void verify_reflect_faceforward_draw_store(State *s,GLuint a,GLuint b,GLuint current,GLuint vao,GLuint vbo,GLuint index,int restore){\n    const GLfloat expected[12]={ -1.0f,-1.0f,1.125f,-1.0f,-1.0f,1.125f,-1.0f,1.125f,1.125f,1.125f,1.125f,-1.0f };\n    require_check(76,sizeof(GLfloat)==4&&sizeof(expected)==48&&SIDE==8&&a!=b&&restore==(int)s->v[F_REFLECT_FACEFORWARD_STAGES]&&current==(restore?a:b)&&(GLuint)get_int(GL_CURRENT_PROGRAM)==current&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&get_int(GL_ARRAY_BUFFER_BINDING)==0&&glIsBuffer(vbo)&&s->v[F_UNIFORM_WRITES]==2&&s->v[F_LINKED_PROGRAMS]==2);gl_ok();++s->v[F_REFLECT_FACEFORWARD_BINDING_CHECKS];\n    void *pointer=(void *)(uintptr_t)1;glGetVertexAttribPointerv(index,GL_VERTEX_ATTRIB_ARRAY_POINTER,&pointer);gl_ok();\n    require_check(77,pointer==NULL&&(GLuint)attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)==vbo&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_ENABLED)==GL_TRUE&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_SIZE)==2&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_TYPE)==GL_FLOAT&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_STRIDE)==8&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED)==GL_FALSE);++s->v[F_REFLECT_FACEFORWARD_POINTER_CHECKS];\n    glBindBuffer(GL_ARRAY_BUFFER,vbo);gl_ok();\n    GLint mapped=-1,size=-1,usage=-1,flags=-1;GLint64 offset=-1,length=-1;\n    glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_MAPPED,&mapped);gl_ok();glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&size);gl_ok();glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_USAGE,&usage);gl_ok();\n    require_check(84,(GLuint)get_int(GL_ARRAY_BUFFER_BINDING)==vbo&&mapped==GL_FALSE&&size==48&&usage==GL_STATIC_DRAW);++s->v[F_REFLECT_FACEFORWARD_STORE_STATE_CHECKS];\n    const void *ptr=glMapBufferRange(GL_ARRAY_BUFFER,0,sizeof(expected),GL_MAP_READ_BIT);gl_ok();\n    require_check(78,ptr!=NULL);\n    glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_MAPPED,&mapped);gl_ok();glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_ACCESS_FLAGS,&flags);gl_ok();glGetBufferParameteri64v(GL_ARRAY_BUFFER,GL_BUFFER_MAP_OFFSET,&offset);gl_ok();glGetBufferParameteri64v(GL_ARRAY_BUFFER,GL_BUFFER_MAP_LENGTH,&length);gl_ok();\n    require_check(79,mapped==GL_TRUE&&flags==GL_MAP_READ_BIT&&offset==0&&length==48);++s->v[F_REFLECT_FACEFORWARD_MAP_STATE_CHECKS];\n    if(restore){require_check(81,memcmp(ptr,expected,sizeof(expected))==0);}\n    else{require_check(80,memcmp(ptr,expected,sizeof(expected))==0);}\n    ++s->v[F_REFLECT_FACEFORWARD_READ_CALLS];s->v[F_REFLECT_FACEFORWARD_READ_BYTES]+=sizeof(expected);\n    require_check(82,glUnmapBuffer(GL_ARRAY_BUFFER)==GL_TRUE);gl_ok();++s->v[F_REFLECT_FACEFORWARD_UNMAPS];\n    mapped=-1;glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_MAPPED,&mapped);gl_ok();\n    require_check(83,mapped==GL_FALSE);++s->v[F_REFLECT_FACEFORWARD_POST_UNMAPPED_CHECKS];\n    glBindBuffer(GL_ARRAY_BUFFER,0);gl_ok();\n    require_check(85,get_int(GL_ARRAY_BUFFER_BINDING)==0&&(GLuint)get_int(GL_CURRENT_PROGRAM)==current&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&glIsBuffer(vbo)&&(GLuint)attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)==vbo&&s->v[F_UNIFORM_WRITES]==2&&s->v[F_LINKED_PROGRAMS]==2);gl_ok();++s->v[F_REFLECT_FACEFORWARD_BINDING_CHECKS];\n    require_check(86,s->v[F_REFLECT_FACEFORWARD_READ_CALLS]==restore+1&&s->v[F_REFLECT_FACEFORWARD_READ_BYTES]==(restore+1)*48&&s->v[F_REFLECT_FACEFORWARD_DISABLED_DRAWS]==1&&s->v[F_REFLECT_FACEFORWARD_ENABLED_DRAWS]==restore);++s->v[F_REFLECT_FACEFORWARD_COMPLETION_CHECKS];++s->v[F_REFLECT_FACEFORWARD_STAGES];\n}\nstatic void verify_program_isolation(State *s,"],["    glDrawBuffers(outputs,colors);glUseProgram(program);glBindVertexArray(vao);","    glDrawBuffers(outputs,colors);glBindVertexArray(vao);"],["const GLfloat vertices[6]={-1.0f,-1.0f,3.0f,-1.0f,-1.0f,3.0f};","const GLfloat vertices[12]={ -1.0f,-1.0f,1.125f,-1.0f,-1.0f,1.125f,-1.0f,1.125f,1.125f,1.125f,1.125f,-1.0f };"],["    verify_program_isolation(&s,otherProgram,program,otherZero,otherOne,zero,one,otherFirst,otherSecond,first,second);","    verify_reflect_faceforward_draw_store(&s,program,otherProgram,otherProgram,vao,vbo,(GLuint)position,0);\n    verify_program_isolation(&s,otherProgram,program,otherZero,otherOne,zero,one,otherFirst,otherSecond,first,second);"],["    verify_program_isolation(&s,program,otherProgram,zero,one,otherZero,otherOne,first,second,otherFirst,otherSecond);mark(&s,20);","    verify_reflect_faceforward_draw_store(&s,program,otherProgram,program,vao,vbo,(GLuint)position,1);\n    verify_program_isolation(&s,program,otherProgram,zero,one,otherZero,otherOne,first,second,otherFirst,otherSecond);mark(&s,20);"],["    for(int i=0;i<PIXEL_BYTES;i++){require_check(31,pixels[i]==color[i%4]);h=(h^pixels[i])*UINT32_C(16777619);++s->v[field];++s->v[F_TOTAL_BYTE_COMPARISONS];}","    const GLubyte clear[4]={16,64,128,240};\n    for(int i=0;i<PIXEL_BYTES;i++){\n        const int channel=i%4,pixel=i/4,x=pixel%SIDE,y=pixel/SIDE,covered=(7*(2*x-7)>=-2*(23-2*x)&&28*(2*x-7)<=9*(23-2*x)&&7*(2*y-7)>=-2*(23-2*x)&&28*(2*y-7)<=9*(23-2*x));\n        const int j=(x+y)%3,k=(x+2*y+1)%3,l=(2*x+y+2)%3;\n        const int z=(k==0?x-3:k==1?y-3:x-y)*(y%2==0?1:-1);\n        const int selected=(j==0?-(x-3):x-3)+2*(j==1?-(y-3):y-3)-(j==2?-(x-y):x-y)+(l==0?2:l==1?-3:4)*((x+y)%2==0?1:-1)*(z<0?1:-1)>=-1;\n        const int colorChannel=field==F_READ_2_MATCHES&&covered&&selected&&(channel==0||channel==2)?2-channel:channel;\n        const GLubyte expected=field==F_READ_2_MATCHES&&!covered?clear[channel]:color[colorChannel];\n        require_check(31,pixels[i]==expected);\n        if(field==F_READ_2_MATCHES&&channel==3)++s->v[covered?F_REFLECT_FACEFORWARD_COVERED_PIXELS:F_REFLECT_FACEFORWARD_CLEARED_PIXELS];\n        h=(h^pixels[i])*UINT32_C(16777619);++s->v[field];++s->v[F_TOTAL_BYTE_COMPARISONS];\n    }"],["    require_check(29,(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&glIsProgram(program)&&glIsVertexArray(vao));\n    verify_vertex(s,vbo,vao,index);glDrawArrays(GL_TRIANGLES,0,3);gl_ok();++s->v[updated==2?F_SECOND_PROGRAM_DRAWS:updated==1?F_RETURNED_FIRST_PROGRAM_DRAWS:F_INITIAL_DRAWS];","    const int tested=updated==2;\n    if(tested){\n        glGetBooleanv(GL_COLOR_WRITEMASK,mask);gl_ok();\n        void *writePointer=(void *)(uintptr_t)1;glGetVertexAttribPointerv(index,GL_VERTEX_ATTRIB_ARRAY_POINTER,&writePointer);gl_ok();GLfloat depthRange[2]={-1.0f,-1.0f};glGetFloatv(GL_DEPTH_RANGE,depthRange);gl_ok();GLfloat factor=-1.0f,units=-1.0f;glGetFloatv(GL_POLYGON_OFFSET_FACTOR,&factor);gl_ok();glGetFloatv(GL_POLYGON_OFFSET_UNITS,&units);gl_ok();\n        require_check(96,!glIsEnabled(GL_STENCIL_TEST)&&!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_DRAWS]==0&&s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_VERTICES]==0&&depthRange[0]==0.0f&&depthRange[1]==1.0f&&!glIsEnabled(GL_POLYGON_OFFSET_FILL)&&factor==0.0f&&units==0.0f&&!glIsEnabled(GL_SCISSOR_TEST)&&!glIsEnabled(GL_CULL_FACE)&&!glIsEnabled(GL_BLEND)&&mask[0]&&mask[1]&&mask[2]&&mask[3]&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP&&(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&get_int(GL_ARRAY_BUFFER_BINDING)==0&&writePointer==NULL&&(GLuint)attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING)==vbo&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_ENABLED)==GL_TRUE&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_SIZE)==2&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_TYPE)==GL_FLOAT&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_STRIDE)==8&&attrib_value(index,GL_VERTEX_ATTRIB_ARRAY_NORMALIZED)==GL_FALSE);gl_ok();++s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_STATE_CHECKS];\n    }\n    glGetIntegerv(GL_VIEWPORT,box);gl_ok();glGetBooleanv(GL_COLOR_WRITEMASK,mask);gl_ok();\n    GLfloat readRange[2]={-1.0f,-1.0f};glGetFloatv(GL_DEPTH_RANGE,readRange);gl_ok();GLint restoredScissor[4]={-1,-1,-1,-1};glGetIntegerv(GL_SCISSOR_BOX,restoredScissor);gl_ok();GLfloat readFactor=-1.0f,readUnits=-1.0f;glGetFloatv(GL_POLYGON_OFFSET_FACTOR,&readFactor);gl_ok();glGetFloatv(GL_POLYGON_OFFSET_UNITS,&readUnits);gl_ok();\n    require_check(88,!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&readRange[0]==0.0f&&readRange[1]==1.0f&&!glIsEnabled(GL_POLYGON_OFFSET_FILL)&&readFactor==0.0f&&readUnits==0.0f&&!glIsEnabled(GL_SCISSOR_TEST)&&restoredScissor[0]==0&&restoredScissor[1]==0&&restoredScissor[2]==SIDE&&restoredScissor[3]==SIDE&&box[0]==0&&box[1]==0&&box[2]==SIDE&&box[3]==SIDE&&!glIsEnabled(GL_BLEND)&&mask[0]==GL_TRUE&&mask[1]==GL_TRUE&&mask[2]==GL_TRUE&&mask[3]==GL_TRUE&&get_int(GL_BLEND_SRC_RGB)==GL_ONE&&get_int(GL_BLEND_DST_RGB)==GL_ZERO&&get_int(GL_BLEND_SRC_ALPHA)==GL_ONE&&get_int(GL_BLEND_DST_ALPHA)==GL_ZERO&&get_int(GL_BLEND_EQUATION_RGB)==GL_FUNC_ADD&&get_int(GL_BLEND_EQUATION_ALPHA)==GL_FUNC_ADD&&!glIsEnabled(GL_CULL_FACE)&&get_int(GL_FRONT_FACE)==GL_CCW&&get_int(GL_CULL_FACE_MODE)==GL_BACK&&!glIsEnabled(GL_STENCIL_TEST)&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP);gl_ok();++s->v[F_REFLECT_FACEFORWARD_DRAW_STATE_CHECKS];\n    void *pointer=(void *)(uintptr_t)1;glGetVertexAttribPointerv(index,GL_VERTEX_ATTRIB_ARRAY_POINTER,&pointer);gl_ok();\n    require_check(29,(GLuint)get_int(GL_CURRENT_PROGRAM)==program&&(GLuint)get_int(GL_VERTEX_ARRAY_BINDING)==vao&&glIsProgram(program)&&glIsVertexArray(vao)&&get_int(GL_ARRAY_BUFFER_BINDING)==0&&pointer==NULL&&(updated==0||updated==1||updated==2)&&(tested==0||tested==1));++s->v[F_REFLECT_FACEFORWARD_DRAW_POINTER_CHECKS];\n    verify_vertex(s,vbo,vao,index);glDrawArrays(GL_TRIANGLES,0,6);gl_ok();\n    if(tested){++s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_DRAWS];s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_VERTICES]+=6;}\n    glGetIntegerv(GL_VIEWPORT,box);gl_ok();glGetBooleanv(GL_COLOR_WRITEMASK,mask);gl_ok();\n    glGetFloatv(GL_DEPTH_RANGE,readRange);gl_ok();glGetIntegerv(GL_SCISSOR_BOX,restoredScissor);gl_ok();glGetFloatv(GL_POLYGON_OFFSET_FACTOR,&readFactor);gl_ok();glGetFloatv(GL_POLYGON_OFFSET_UNITS,&readUnits);gl_ok();\n    require_check(89,!glIsEnabled(GL_POLYGON_OFFSET_FILL)&&readFactor==0.0f&&readUnits==0.0f&&restoredScissor[0]==0&&restoredScissor[1]==0&&restoredScissor[2]==SIDE&&restoredScissor[3]==SIDE&&readRange[0]==0.0f&&readRange[1]==1.0f&&!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&!glIsEnabled(GL_SCISSOR_TEST)&&box[0]==0&&box[1]==0&&box[2]==SIDE&&box[3]==SIDE&&!glIsEnabled(GL_BLEND)&&mask[0]==GL_TRUE&&mask[1]==GL_TRUE&&mask[2]==GL_TRUE&&mask[3]==GL_TRUE&&get_int(GL_BLEND_SRC_RGB)==GL_ONE&&get_int(GL_BLEND_DST_RGB)==GL_ZERO&&get_int(GL_BLEND_SRC_ALPHA)==GL_ONE&&get_int(GL_BLEND_DST_ALPHA)==GL_ZERO&&get_int(GL_BLEND_EQUATION_RGB)==GL_FUNC_ADD&&get_int(GL_BLEND_EQUATION_ALPHA)==GL_FUNC_ADD&&!glIsEnabled(GL_CULL_FACE)&&get_int(GL_FRONT_FACE)==GL_CCW&&get_int(GL_CULL_FACE_MODE)==GL_BACK&&glIsEnabled(GL_STENCIL_TEST)==GL_FALSE&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP);gl_ok();++s->v[F_REFLECT_FACEFORWARD_RESTORE_CHECKS];++s->v[tested?F_REFLECT_FACEFORWARD_ENABLED_DRAWS:F_REFLECT_FACEFORWARD_DISABLED_DRAWS];s->v[F_REFLECT_FACEFORWARD_DRAW_VERTICES]+=6;++s->v[updated==2?F_SECOND_PROGRAM_DRAWS:updated==1?F_RETURNED_FIRST_PROGRAM_DRAWS:F_INITIAL_DRAWS];"],["require_check(64,s.v[F_QUERY_ATTEMPTS]==6&&s.v[F_QUERY_NO_ERROR_COUNT]==6&&s.v[F_INITIAL_DRAWS]==1&&s.v[F_RETURNED_FIRST_PROGRAM_DRAWS]==1&&s.v[F_SECOND_PROGRAM_DRAWS]==1&&s.v[F_READBACKS]==6&&s.v[F_TARGET_CLEARS]==6&&s.v[F_TOTAL_BYTE_COMPARISONS]==1536&&s.v[F_DISABLED_TARGET_BYTES]==768&&s.v[F_TARGET_ROUTING_CHECKS]==13&&s.v[F_VERTEX_BUFFER_CREATED]==1&&s.v[F_VERTEX_ATTRIBUTE_VERIFIED]==3&&s.v[F_ARRAY_LOCATIONS_VERIFIED]==1&&s.v[F_UNIFORM_WRITES]==2&&s.v[F_UNIFORM_READBACK_MATCHES]==4&&s.v[F_INACTIVE_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_BULK_UNIFORM_CALLS]==2&&s.v[F_BULK_UNIFORM_ELEMENTS_READBACKS]==4&&s.v[F_PROGRAM_ISOLATION_CHECKS]==2&&s.v[F_CURRENT_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_SECOND_PROGRAM_LOCATIONS_VERIFIED]==1&&s.v[F_RETURNED_FIRST_PROGRAM_VERIFIED]==1&&s.v[F_DISTINCT_PROGRAMS_VERIFIED]==1&&s.v[F_MATCHING_SHADER_ATTACHMENTS]==2&&s.v[F_LINKED_PROGRAMS]==2&&eglGetCurrentContext()==ctx);mark(&s,23);","require_check(64,s.v[F_QUERY_ATTEMPTS]==6&&s.v[F_QUERY_NO_ERROR_COUNT]==6&&s.v[F_INITIAL_DRAWS]==1&&s.v[F_RETURNED_FIRST_PROGRAM_DRAWS]==1&&s.v[F_SECOND_PROGRAM_DRAWS]==1&&s.v[F_READBACKS]==6&&s.v[F_TARGET_CLEARS]==6&&s.v[F_TOTAL_BYTE_COMPARISONS]==1536&&s.v[F_DISABLED_TARGET_BYTES]==768&&s.v[F_TARGET_ROUTING_CHECKS]==13&&s.v[F_VERTEX_BUFFER_CREATED]==1&&s.v[F_VERTEX_ATTRIBUTE_VERIFIED]==3&&s.v[F_ARRAY_LOCATIONS_VERIFIED]==1&&s.v[F_UNIFORM_WRITES]==2&&s.v[F_UNIFORM_READBACK_MATCHES]==4&&s.v[F_INACTIVE_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_BULK_UNIFORM_CALLS]==2&&s.v[F_BULK_UNIFORM_ELEMENTS_READBACKS]==4&&s.v[F_PROGRAM_ISOLATION_CHECKS]==2&&s.v[F_CURRENT_PROGRAM_ELEMENT_READBACKS]==4&&s.v[F_SECOND_PROGRAM_LOCATIONS_VERIFIED]==1&&s.v[F_RETURNED_FIRST_PROGRAM_VERIFIED]==1&&s.v[F_DISTINCT_PROGRAMS_VERIFIED]==1&&s.v[F_MATCHING_SHADER_ATTACHMENTS]==2&&s.v[F_LINKED_PROGRAMS]==2&&s.v[F_REFLECT_FACEFORWARD_STAGES]==2&&s.v[F_REFLECT_FACEFORWARD_BINDING_CHECKS]==4&&s.v[F_REFLECT_FACEFORWARD_STORE_STATE_CHECKS]==2&&s.v[F_REFLECT_FACEFORWARD_POINTER_CHECKS]==2&&s.v[F_REFLECT_FACEFORWARD_READ_CALLS]==2&&s.v[F_REFLECT_FACEFORWARD_MAP_STATE_CHECKS]==2&&s.v[F_REFLECT_FACEFORWARD_UNMAPS]==2&&s.v[F_REFLECT_FACEFORWARD_POST_UNMAPPED_CHECKS]==2&&s.v[F_REFLECT_FACEFORWARD_READ_BYTES]==96&&s.v[F_REFLECT_FACEFORWARD_COMPLETION_CHECKS]==2&&s.v[F_REFLECT_FACEFORWARD_DISABLED_DRAWS]==2&&s.v[F_REFLECT_FACEFORWARD_ENABLED_DRAWS]==1&&s.v[F_REFLECT_FACEFORWARD_DRAW_POINTER_CHECKS]==3&&s.v[F_REFLECT_FACEFORWARD_DRAW_VERTICES]==18&&s.v[F_REFLECT_FACEFORWARD_COVERED_PIXELS]==25&&s.v[F_REFLECT_FACEFORWARD_CLEARED_PIXELS]==39&&s.v[F_REFLECT_FACEFORWARD_PRECLEAR_CHECKS]==3&&s.v[F_REFLECT_FACEFORWARD_DRAW_STATE_CHECKS]==3&&s.v[F_REFLECT_FACEFORWARD_RESTORE_CHECKS]==3&&s.v[F_REFLECT_FACEFORWARD_ATTACHMENT_CHECKS]==2&&s.v[F_REFLECT_FACEFORWARD_SEED_CLEARS]==2&&s.v[F_REFLECT_FACEFORWARD_SEED_STATE_CHECKS]==3&&s.v[F_REFLECT_FACEFORWARD_CLASSIFICATION_DRAWS]==1&&s.v[F_REFLECT_FACEFORWARD_CLASSIFICATION_VERTICES]==6&&s.v[F_REFLECT_FACEFORWARD_CLASSIFICATION_STATE_CHECKS]==1&&eglGetCurrentContext()==ctx);mark(&s,23);"],["Java_org_blacklab_x86uniformprogramisolation_ArmTextureLayersProbe_observe","Java_org_blacklab_x86reflectfaceforwarddraw_ArmTextureLayersProbe_observe"],["    const GLfloat clear0[4]={0,0,0,0},guard[4]={8.0f/255.0f,40.0f/255.0f,72.0f/255.0f,104.0f/255.0f};","    GLint box[4]={-1,-1,-1,-1};GLboolean mask[4]={GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE};glGetIntegerv(GL_VIEWPORT,box);gl_ok();glGetBooleanv(GL_COLOR_WRITEMASK,mask);gl_ok();\n    require_check(87,!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&!glIsEnabled(GL_SCISSOR_TEST)&&box[0]==0&&box[1]==0&&box[2]==SIDE&&box[3]==SIDE&&!glIsEnabled(GL_BLEND)&&mask[0]==GL_TRUE&&mask[1]==GL_TRUE&&mask[2]==GL_TRUE&&mask[3]==GL_TRUE&&get_int(GL_BLEND_SRC_RGB)==GL_ONE&&get_int(GL_BLEND_DST_RGB)==GL_ZERO&&get_int(GL_BLEND_SRC_ALPHA)==GL_ONE&&get_int(GL_BLEND_DST_ALPHA)==GL_ZERO&&get_int(GL_BLEND_EQUATION_RGB)==GL_FUNC_ADD&&get_int(GL_BLEND_EQUATION_ALPHA)==GL_FUNC_ADD&&!glIsEnabled(GL_CULL_FACE)&&get_int(GL_FRONT_FACE)==GL_CCW&&get_int(GL_CULL_FACE_MODE)==GL_BACK&&glIsEnabled(GL_STENCIL_TEST)==GL_FALSE&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP);gl_ok();++s->v[F_REFLECT_FACEFORWARD_PRECLEAR_CHECKS];\n    const GLfloat clear0[4]={16.0f/255.0f,64.0f/255.0f,128.0f/255.0f,240.0f/255.0f},guard[4]={8.0f/255.0f,40.0f/255.0f,72.0f/255.0f,104.0f/255.0f};"],["glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glViewport(0,0,SIDE,SIDE);","glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glViewport(0,0,SIDE,SIDE);glScissor(0,0,SIDE,SIDE);glFrontFace(GL_CCW);glCullFace(GL_BACK);gl_ok();"],["    const GLenum colors[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};glDrawBuffers(2,colors);glReadBuffer(GL_COLOR_ATTACHMENT0);glBindTexture(GL_TEXTURE_2D,0);gl_ok();","    GLuint reflectFaceforwardRb=0;glGenRenderbuffers(1,&reflectFaceforwardRb);gl_ok();glBindRenderbuffer(GL_RENDERBUFFER,reflectFaceforwardRb);gl_ok();\n    glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,SIDE,SIDE);gl_ok();\n    GLint rw=-1,rh=-1,rf=-1,rbits=-1,dbits=-1;glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_WIDTH,&rw);gl_ok();glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_HEIGHT,&rh);gl_ok();glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_INTERNAL_FORMAT,&rf);gl_ok();glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_STENCIL_SIZE,&rbits);gl_ok();glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_DEPTH_SIZE,&dbits);gl_ok();\n    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,reflectFaceforwardRb);gl_ok();\n    glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,reflectFaceforwardRb);gl_ok();\n    require_check(90,reflectFaceforwardRb!=0&&glIsRenderbuffer(reflectFaceforwardRb)&&(GLuint)get_int(GL_RENDERBUFFER_BINDING)==reflectFaceforwardRb);gl_ok();\n    require_check(97,rw==SIDE&&rh==SIDE);gl_ok();\n    require_check(98,rf==GL_DEPTH24_STENCIL8);gl_ok();\n    require_check(99,rbits==8);gl_ok();\n    require_check(100,dbits==24);gl_ok();\n    require_check(101,attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER);gl_ok();\n    require_check(102,(GLuint)attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==reflectFaceforwardRb);gl_ok();\n    require_check(103,attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER);gl_ok();\n    require_check(104,(GLuint)attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==reflectFaceforwardRb);gl_ok();++s.v[F_REFLECT_FACEFORWARD_ATTACHMENT_CHECKS];\n    glBindRenderbuffer(GL_RENDERBUFFER,0);gl_ok();\n    const GLenum colors[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};glDrawBuffers(2,colors);glReadBuffer(GL_COLOR_ATTACHMENT0);glBindTexture(GL_TEXTURE_2D,0);gl_ok();"],["    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);","    glStencilFunc(GL_ALWAYS,0,0xffu);gl_ok();glStencilMask(0xffu);gl_ok();glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP);gl_ok();glDepthFunc(GL_LESS);gl_ok();glDepthMask(GL_TRUE);gl_ok();glDepthRangef(0.0f,1.0f);gl_ok();\n    GLint seedBox[4]={-1,-1,-1,-1};glGetIntegerv(GL_SCISSOR_BOX,seedBox);gl_ok();\n    require_check(91,!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&get_int(GL_STENCIL_BITS)==8&&get_int(GL_RENDERBUFFER_BINDING)==0&&!glIsEnabled(GL_SCISSOR_TEST)&&seedBox[0]==0&&seedBox[1]==0&&seedBox[2]==SIDE&&seedBox[3]==SIDE&&glIsEnabled(GL_STENCIL_TEST)==GL_FALSE&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP);gl_ok();++s.v[F_REFLECT_FACEFORWARD_SEED_STATE_CHECKS];\n    const GLint baseStencil=46,patchStencil=208;const GLfloat baseDepth=0.25f,patchDepth=0.75f;glClearBufferfv(GL_DEPTH,0,&baseDepth);gl_ok();glClearBufferiv(GL_STENCIL,0,&baseStencil);gl_ok();++s.v[F_REFLECT_FACEFORWARD_SEED_CLEARS];\n    glScissor(1,2,5,3);gl_ok();glEnable(GL_SCISSOR_TEST);gl_ok();glGetIntegerv(GL_SCISSOR_BOX,seedBox);gl_ok();\n    require_check(92,!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&glIsEnabled(GL_SCISSOR_TEST)&&seedBox[0]==1&&seedBox[1]==2&&seedBox[2]==5&&seedBox[3]==3&&glIsEnabled(GL_STENCIL_TEST)==GL_FALSE&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP);gl_ok();++s.v[F_REFLECT_FACEFORWARD_SEED_STATE_CHECKS];\n    glClearBufferfv(GL_DEPTH,0,&patchDepth);gl_ok();glClearBufferiv(GL_STENCIL,0,&patchStencil);gl_ok();++s.v[F_REFLECT_FACEFORWARD_SEED_CLEARS];\n    glDisable(GL_SCISSOR_TEST);gl_ok();glScissor(0,0,SIDE,SIDE);gl_ok();glStencilMask(0xffu);gl_ok();glGetIntegerv(GL_SCISSOR_BOX,seedBox);gl_ok();\n    require_check(93,!glIsEnabled(GL_DEPTH_TEST)&&get_int(GL_DEPTH_BITS)==24&&get_int(GL_DEPTH_FUNC)==GL_LESS&&get_int(GL_DEPTH_WRITEMASK)==GL_TRUE&&!glIsEnabled(GL_SCISSOR_TEST)&&seedBox[0]==0&&seedBox[1]==0&&seedBox[2]==SIDE&&seedBox[3]==SIDE&&glIsEnabled(GL_STENCIL_TEST)==GL_FALSE&&get_int(GL_STENCIL_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_REF)==0&&get_int(GL_STENCIL_VALUE_MASK)==0xff&&get_int(GL_STENCIL_WRITEMASK)==0xff&&get_int(GL_STENCIL_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_PASS_DEPTH_PASS)==GL_KEEP&&get_int(GL_STENCIL_BACK_FUNC)==GL_ALWAYS&&get_int(GL_STENCIL_BACK_REF)==0&&get_int(GL_STENCIL_BACK_VALUE_MASK)==0xff&&get_int(GL_STENCIL_BACK_WRITEMASK)==0xff&&get_int(GL_STENCIL_BACK_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_FAIL)==GL_KEEP&&get_int(GL_STENCIL_BACK_PASS_DEPTH_PASS)==GL_KEEP&&s.v[F_REFLECT_FACEFORWARD_SEED_CLEARS]==2);gl_ok();++s.v[F_REFLECT_FACEFORWARD_SEED_STATE_CHECKS];\n    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);glPixelStorei(GL_PACK_ALIGNMENT,1);"],["    require_check(64,s.v[F_QUERY_ATTEMPTS]==6","    require_check(94,get_int(GL_RENDERBUFFER_BINDING)==0&&glIsRenderbuffer(reflectFaceforwardRb)&&attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER&&(GLuint)attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==reflectFaceforwardRb&&attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER&&(GLuint)attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==reflectFaceforwardRb&&get_int(GL_STENCIL_BITS)==8&&get_int(GL_DEPTH_BITS)==24&&glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);gl_ok();++s.v[F_REFLECT_FACEFORWARD_ATTACHMENT_CHECKS];\n    require_check(64,s.v[F_QUERY_ATTEMPTS]==6"],["    s.v[F_GL_OBJECTS_DELETED]=9;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,24);","    glDeleteRenderbuffers(1,&reflectFaceforwardRb);gl_ok();require_check(95,!glIsRenderbuffer(reflectFaceforwardRb)&&get_int(GL_RENDERBUFFER_BINDING)==0);gl_ok();s.v[F_REFLECT_FACEFORWARD_RETIRED]=1;\n    s.v[F_GL_OBJECTS_DELETED]=10;s.v[F_GL_ERRORS_ABSENT]=1;mark(&s,24);"],["layout(location=1) in vec2 position;void main(){gl_Position=vec4(position,0.0,1.0);}","layout(location=1) in vec2 position;uniform highp vec4 tint[2];void main(){float w=tint[0].r>0.25?1.75+0.5*position.x:1.0;gl_Position=vec4(position,0.0,w);}"],["precision highp float;uniform vec4 tint[2];layout(location=0) out vec4 firstColor;void main(){firstColor=vec4(tint[0].rg,tint[1].ba);}","precision highp float;precision highp int;uniform vec4 tint[2];layout(location=0) out vec4 firstColor;void main(){int x=int(gl_FragCoord.x),y=int(gl_FragCoord.y);vec3 a=vec3(ivec3(x-3,y-3,x-y));int j=(x+y)%3,k=(x+2*y+1)%3,l=(2*x+y+2)%3;vec3 n=vec3(0.0),r=vec3(0.0),f=vec3(0.0);n[j]=x%2==0?1.0:-1.0;r[k]=y%2==0?1.0:-1.0;f[l]=(x+y)%2==0?1.0:-1.0;ivec3 p=ivec3(reflect(a,n));ivec3 q=ivec3(faceforward(f,a,r));bool selected=p.x+2*p.y-p.z+2*q.x-3*q.y+4*q.z>=-1;firstColor=vec4(tint[0].rg,tint[1].ba);if(tint[0].r>0.25&&selected)firstColor=vec4(tint[1].b,tint[0].g,tint[0].r,tint[1].a);}"]]
    for old,new in replacements:
        assert expected_source.count(old)==1
        expected_source=expected_source.replace(old,new)
    def source_guard(s):
        return (s==expected_source and enum_identifiers_distinct(s) and source_checks(s)==source_map["checks"]
            and s.count("link_program(&s,vert,frag)")==2 and s.count("enumerate_active(&s,program,")==2 and s.count("set_bulk_uniform(&s,")==2 and s.count("glUniform4fv(")==1 and s.count("glUniform4fv(base,2,rgba)")==1
            and s.count("verify_program_isolation(&s,")==2 and s.count("draw_case(&s,")==3 and s.count("verify_program_pair(&s,")==1
            and s.index("set_bulk_uniform(&s,program,")<s.index("draw_case(&s,")<s.index("set_bulk_uniform(&s,otherProgram,")<s.index("verify_program_isolation(&s,otherProgram,program,")<s.index("draw_case(&s,fb,targets,vao,otherProgram,")<s.index("verify_program_isolation(&s,program,otherProgram,")<s.index("draw_case(&s,fb,targets,vao,program,vbo,(GLuint)position,1)")
            and s.count("verify_reflect_faceforward_draw_store(&s,")==2 and s.count("glMapBufferRange(GL_ARRAY_BUFFER,0,sizeof(expected),GL_MAP_READ_BIT)")==1 and s.count("glUnmapBuffer(GL_ARRAY_BUFFER)")==1 and s.count("glBufferData(")==1 and s.count("glGenBuffers(")==1 and s.count("glVertexAttribPointer(")==1 and s.count("glGetVertexAttribPointerv(")==3 and s.count("glDrawArrays(GL_TRIANGLES,0,6)")==1 and s.count("glEnable(GL_SCISSOR_TEST)")==1 and s.count("glDisable(GL_SCISSOR_TEST)")==2 and s.count("glClearBufferiv(GL_STENCIL,0,")==2 and s.count("glScissor(1,2,5,3)")==1 and s.count("glStencilMask(0x0fu)")==0 and s.count("glStencilMaskSeparate(")==0 and s.count("glStencilOpSeparate(")==0 and s.count("glStencilOp(GL_KEEP,GL_KEEP,GL_REPLACE)")==0 and s.count("glEnable(GL_DEPTH_TEST)")==0 and s.count("glDisable(GL_DEPTH_TEST)")==1 and s.count("glDepthMask(GL_FALSE)")==0 and s.count("glDepthMask(GL_TRUE)")==1 and s.count("glDepthFunc(GL_LESS)")==1 and s.count("glClearBufferfv(GL_DEPTH,0,")==2 and s.count("glDepthRangef(0.0f,1.0f)")==1 and s.count("glStencilMask(0xffu)")==2 and s.count("glStencilFunc(GL_EQUAL,99,0xffu)")==0 and s.count("glStencilOp(GL_KEEP,GL_KEEP,GL_INVERT)")==0 and s.count("glStencilFunc(GL_NEVER,")==0 and s.count("glStencilFuncSeparate(")==0 and s.count("glDrawArrays(GL_TRIANGLES,0,3)")==0 and s.count("glStencilFunc(GL_ALWAYS,0,0xffu)")==1 and s.count("glStencilFunc(GL_ALWAYS,99,0xffu)")==0 and s.count("glFrontFace(GL_CCW)")==1 and s.count("glCullFace(GL_BACK)")==1 and "glBlendFuncSeparate(" not in s and "glBlendEquationSeparate(" not in s and s.count("glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE)")==1 and s.count("glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE)")==0 and s.count("glGetBooleanv(GL_COLOR_WRITEMASK,mask)")==4 and s.count("glViewport(0,0,SIDE,SIDE)")==1 and s.count("glGetIntegerv(GL_VIEWPORT,box)")==3 and s.count("glEnable(GL_CULL_FACE)")==0 and s.count("glDisable(GL_CULL_FACE)")==1 and s.count("glEnable(GL_STENCIL_TEST)")==0 and s.count("glDisable(GL_STENCIL_TEST)")==1 and s.count("glGenRenderbuffers(")==1 and s.count("glRenderbufferStorage(")==1 and s.count("glFramebufferRenderbuffer(")==2 and s.count("glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,reflectFaceforwardRb)")==1 and s.count("glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,reflectFaceforwardRb)")==1 and s.count("glDeleteRenderbuffers(")==1 and "glEnable(GL_BLEND)" not in s and "GL_MAP_WRITE_BIT" not in s and "glBufferSubData(" not in s and "glCopyBufferSubData(" not in s and "glFlushMappedBufferRange(" not in s and s.count("glDrawArrays(GL_TRIANGLES,pass*3,3)")==0 and s.count("glDepthMask(pass==0?GL_TRUE:GL_FALSE)")==0 and s.count("glDepthFunc(GL_ALWAYS)")==0 and s.count("glDepthRangef(0.5f,0.75f)")==0 and s.count("glGetFloatv(GL_DEPTH_RANGE,readRange)")==2 and s.count("glGetFloatv(GL_DEPTH_RANGE,depthRange)")==1 and s.count("glStencilMask(0u)")==0 and s.count("glDepthFunc(GL_EQUAL)")==0 and s.count("get_int(GL_DEPTH_FUNC)==(tested?GL_EQUAL:GL_LESS)")==0 and s.count("for(int pass=0;pass<2;++pass)")==0 and s.count("glDepthMask(pass==0?GL_FALSE:GL_TRUE)")==0 and s.count("glScissor(pass==0?0:4,pass==0?1:3,pass==0?4:3,3)")==0 and s.count("glClearBufferfv(GL_DEPTH,0,&value)")==0 and s.count("glGetIntegerv(GL_SCISSOR_BOX,clearBox)")==0 and s.count("glGetIntegerv(GL_SCISSOR_BOX,restoredScissor)")==2 and s.count("glScissor(0,0,SIDE,SIDE)")==2 and s.count("glDepthRangef(0.875f,0.125f)")==0 and s.count("gl_Position=vec4(position,position.x*0.875,1.0)")==0 and s.count("gl_Position=vec4(position,0.0,1.0)")==0 and s.count("glDepthRangef(0.125f,0.875f)")==0 and s.count("gl_FragDepth=gl_FragCoord.y*0.125;")==0 and s.count("gl_FragDepth=")==0 and s.count("firstColor=vec4(tint[0].rg,tint[1].ba);gl_FragDepth=gl_FragCoord.y*0.125;")==0 and s.count("glPolygonOffset(2.0f,0.0f)")==0 and s.count("glPolygonOffset(0.0f,0.0f)")==0 and s.count("glEnable(GL_POLYGON_OFFSET_FILL)")==0 and s.count("glDisable(GL_POLYGON_OFFSET_FILL)")==0 and s.count("glGetFloatv(GL_POLYGON_OFFSET_FACTOR,")==3 and s.count("glGetFloatv(GL_POLYGON_OFFSET_UNITS,")==3 and s.count("glDepthRangef(0.0f,0.25f)")==0 and s.count("if(gl_FragCoord.z<0.375&&(gl_FragCoord.x<3.0||gl_FragCoord.y>=4.0))discard;")==0 and s.count("discard;")==0 and s.count("if(gl_FragCoord.z<0.375&&(gl_FragCoord.x<3.0||gl_FragCoord.y>=4.0))discard;firstColor=vec4(tint[0].rg,tint[1].ba);")==0 and s.count("glStencilFunc(GL_EQUAL,46,0xffu)")==0 and s.count("glStencilOp(GL_KEEP,GL_KEEP,GL_KEEP)")==1 and s.count("if(gl_FragCoord.z<0.375&&(gl_FragCoord.x>=5.0||gl_FragCoord.y<2.0))discard;")==0 and s.count("if(gl_FragCoord.z<0.375&&(gl_FragCoord.x>=5.0||gl_FragCoord.y<2.0))discard;firstColor=vec4(tint[0].rg,tint[1].ba);")==0 and s.count("layout(location=1) in vec2 position;uniform highp vec4 tint[2];void main(){float z=tint[0].r>0.25?1.5*position.x+0.75*position.y+0.125:0.0;gl_Position=vec4(position,z,1.0);}")==0 and s.count("uniform highp vec4 tint[2];")==1 and s.count("gl_Position=vec4(position,z,1.0)")==0 and s.count("tint[0].r>0.25?1.5*position.x+0.75*position.y+0.125:0.0")==0 and s.count("layout(location=1) in vec2 position;uniform highp vec4 tint[2];void main(){float w=tint[0].r>0.25?1.75+0.5*position.x:1.0;gl_Position=vec4(position,0.0,w);}")==1 and s.count("gl_Position=vec4(position,0.0,w)")==1 and s.count("tint[0].r>0.25?1.75+0.5*position.x:1.0")==1 and s.count("covered=(7*(2*x-7)>=-2*(23-2*x)&&28*(2*x-7)<=9*(23-2*x)&&7*(2*y-7)>=-2*(23-2*x)&&28*(2*y-7)<=9*(23-2*x))")==1 and s.count("layout(location=1) in vec2 position;uniform highp vec4 tint[2];smooth out highp float sourceX;void main(){float w=tint[0].r>0.25?1.75+0.5*position.x:1.0;sourceX=position.x;gl_Position=vec4(position,0.0,w);}")==0 and s.count("precision highp float;uniform vec4 tint[2];smooth in highp float sourceX;layout(location=0) out vec4 firstColor;void main(){firstColor=vec4(tint[0].rg,tint[1].ba);if(tint[0].r>0.25&&sourceX>0.0)firstColor=vec4(tint[1].b,tint[0].g,tint[0].r,tint[1].a);}")==0 and s.count("smooth out highp float sourceX;")==0 and s.count("smooth in highp float sourceX;")==0 and s.count("sourceX=position.x;")==0 and s.count("tint[0].r>0.25&&sourceX>0.0")==0 and s.count("firstColor=vec4(tint[1].b,tint[0].g,tint[0].r,tint[1].a);")==1 and s.count("field==F_READ_2_MATCHES&&covered&&x>=4&&(channel==0||channel==2)?2-channel:channel")==0 and s.count("flat out highp float")==0 and s.count("flat in highp float")==0 and s.count("gl_FrontFacing")==0 and s.count("glFrontFace(GL_CW)")==0 and s.count("gl_FragCoord.w")==0 and s.count("precision highp int;")==1 and s.count("dFdx(")==0 and s.count("dFdy(")==0 and s.count("fwidth(")==0 and s.count("int x=int(gl_FragCoord.x),y=int(gl_FragCoord.y);vec3 a=vec3(ivec3(x-3,y-3,x-y));int j=(x+y)%3,k=(x+2*y+1)%3,l=(2*x+y+2)%3;vec3 n=vec3(0.0),r=vec3(0.0),f=vec3(0.0);n[j]=x%2==0?1.0:-1.0;r[k]=y%2==0?1.0:-1.0;f[l]=(x+y)%2==0?1.0:-1.0;ivec3 p=ivec3(reflect(a,n));ivec3 q=ivec3(faceforward(f,a,r));bool selected=p.x+2*p.y-p.z+2*q.x-3*q.y+4*q.z>=-1;")==1 and s.count("tint[0].r>0.25&&selected")==1 and s.count("const int j=(x+y)%3,k=(x+2*y+1)%3,l=(2*x+y+2)%3;\n        const int z=(k==0?x-3:k==1?y-3:x-y)*(y%2==0?1:-1);\n        const int selected=(j==0?-(x-3):x-3)+2*(j==1?-(y-3):y-3)-(j==2?-(x-y):x-y)+(l==0?2:l==1?-3:4)*((x+y)%2==0?1:-1)*(z<0?1:-1)>=-1;")==1 and s.count("field==F_READ_2_MATCHES&&covered&&selected&&(channel==0||channel==2)?2-channel:channel")==1 and s.count("vec3 a=vec3(ivec3(x-3,y-3,x-y));")==1 and s.count("int j=(x+y)%3,k=(x+2*y+1)%3,l=(2*x+y+2)%3;vec3 n=vec3(0.0),r=vec3(0.0),f=vec3(0.0);n[j]=x%2==0?1.0:-1.0;r[k]=y%2==0?1.0:-1.0;f[l]=(x+y)%2==0?1.0:-1.0;")==1 and s.count("ivec3 p=ivec3(reflect(a,n));")==1 and s.count("ivec3 q=ivec3(faceforward(f,a,r));")==1 and s.count("p.x+2*p.y-p.z+2*q.x-3*q.y+4*q.z>=-1;")==1
            and s.index("const int tested=updated==2;")<s.index("require_check(96,")<s.index("require_check(88,")<s.index("require_check(29,")<s.index("glDrawArrays(GL_TRIANGLES,0,6)")<s.index("if(tested){++s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_DRAWS]")<s.index("require_check(89,")<s.index("s->v[F_REFLECT_FACEFORWARD_DRAW_VERTICES]+=6;")
            and s.index("set_bulk_uniform(&s,otherProgram,")<s.index("verify_reflect_faceforward_draw_store(&s,program,otherProgram,otherProgram,vao,vbo,(GLuint)position,0);")<s.index("verify_program_isolation(&s,otherProgram,program,otherZero,otherOne,zero,one,otherFirst,otherSecond,first,second);")<s.index("draw_case(&s,fb,targets,vao,otherProgram,")<s.index("verify_reflect_faceforward_draw_store(&s,program,otherProgram,program,vao,vbo,(GLuint)position,1);")<s.index("verify_program_isolation(&s,program,otherProgram,zero,one,otherZero,otherOne,first,second,otherFirst,otherSecond);mark(&s,20);")
            and "glUseProgram(" not in s[s.index("static void draw_case("):s.index("\n}",s.index("static void draw_case("))] and s.count("glLinkProgram(")==1 and s.count("glShaderSource(")==1 and s.count("glCompileShader(")==1
            and "glUniform4f(" not in s and "glUniform1i(" not in s and "gl_VertexID" not in s and "eglGetProcAddress" not in s)
    assert source_guard(source)
    assert sorted(x["id"] for x in source_map["checks"])==list(range(1,MAX_CHECK_SITE+1))
    assert [int(x) for x in re.findall(r"mark\(&s,(\d+)\)",source)]==TRACE
    for x in source_map["checks"]:
        marker="require_check("+str(x["id"])+","
        mutant=source.replace(marker,"require_check(999,",1);assert not source_guard(mutant);rejected+=1
    for old,new in [["GL_ACTIVE_UNIFORMS:GL_ACTIVE_ATTRIBUTES","GL_ACTIVE_ATTRIBUTES:GL_ACTIVE_UNIFORMS"],["glGetActiveUniform(program,0,maximum","glGetActiveUniform(program,1,maximum"],["maximum<=64);","maximum<=128);"],["memcmp(name,expected,expectedLength+1)==0","memcmp(name,expected,expectedLength)==0"],["for(int i=maximum;i<64;i++)","for(int i=64;i<64;i++)"],["location==original&&location>=0","location>=0"],["uniform vec4 tint[2]","uniform vec4 tint"],["size==(kind==0?2:1)","size==1"],["one!=zero&&outside==-1","one>=0&&outside==-1"],["GLuint otherProgram=link_program(&s,vert,frag);","GLuint otherProgram=program;"],["a!=b&&glIsProgram(a)","glIsProgram(a)"],["glGetAttachedShaders(programs[i],2,&count,attached)","glGetAttachedShaders(programs[0],2,&count,attached)"],["linked==GL_TRUE&&count==2","count==2"],["glGetUniformLocation(otherProgram,\"tint[1]\")","glGetUniformLocation(program,\"tint[1]\")"],["otherOne!=otherZero","otherOne>=0"],["set_bulk_uniform(&s,otherProgram,otherBase,otherZero,otherOne,otherFirst,otherSecond);",";"],["verify_program_isolation(&s,otherProgram,program,","verify_program_isolation(&s,program,program,"],["glGetUniformfv(current,locations[j],got)","glGetUniformfv(inactive,locations[j],got)"],["require_check(28,got[i]==(GLfloat)expected[j][i]/255.0f)","require_check(28,1)"],["verify_other_element(s,inactive,inactiveZero,otherFirst)","verify_other_element(s,current,zero,first)"],["verify_other_element(s,inactive,inactiveOne,otherSecond);",";"],["require_check(24,got[i]==(GLfloat)color[i]/255.0f)","require_check(24,1)"],["draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)otherPosition,2)","draw_case(&s,fb,targets,vao,program,vbo,(GLuint)position,2)"],["verify_program_isolation(&s,program,otherProgram,","verify_program_isolation(&s,otherProgram,otherProgram,"],["s.v[F_READ_4_HASH]=read_target(&s,0,initial,F_READ_4_MATCHES)","s.v[F_READ_4_HASH]=read_target(&s,0,otherColor,F_READ_4_MATCHES)"],["glUniform4fv(base,2,rgba)","glUniform4fv(base,1,rgba)"],["rgba[4+i]=(GLfloat)second[i]","rgba[4+i]=(GLfloat)first[i]"],["glDeleteProgram(otherProgram);",";"],["glDrawBuffers(outputs,colors);glBindVertexArray(vao);","glDrawBuffers(outputs,colors);glUseProgram(program);glBindVertexArray(vao);"],["const GLfloat vertices[12]={ -1.0f,-1.0f,1.125f,-1.0f,-1.0f,1.125f,-1.0f,1.125f,1.125f,1.125f,1.125f,-1.0f };","const GLfloat vertices[12]={0};"],["get_int(GL_ARRAY_BUFFER_BINDING)==0&&pointer==NULL","pointer==NULL"],["pointer==NULL&&(updated==0","(updated==0"],["glVertexAttribPointer((GLuint)position,2,GL_FLOAT,GL_FALSE,2*sizeof(GLfloat),NULL);","glVertexAttribPointer((GLuint)position,2,GL_FLOAT,GL_FALSE,2*sizeof(GLfloat),(const void *)(uintptr_t)8);"],["mapped==GL_FALSE&&size==48&&usage==GL_STATIC_DRAW","size==48"],["glMapBufferRange(GL_ARRAY_BUFFER,0,sizeof(expected),GL_MAP_READ_BIT)","glMapBufferRange(GL_ARRAY_BUFFER,0,16,GL_MAP_READ_BIT)"],["flags==GL_MAP_READ_BIT&&offset==0&&length==48","length==48"],["glUnmapBuffer(GL_ARRAY_BUFFER)==GL_TRUE","1"],["require_check(83,mapped==GL_FALSE);","require_check(83,1);"],["require_check(80,memcmp(ptr,expected,sizeof(expected))==0);","require_check(80,1);"],["require_check(81,memcmp(ptr,expected,sizeof(expected))==0);","require_check(81,1);"],["s->v[F_REFLECT_FACEFORWARD_DISABLED_DRAWS]==1&&s->v[F_REFLECT_FACEFORWARD_ENABLED_DRAWS]==restore","1"],["s->v[F_REFLECT_FACEFORWARD_DRAW_VERTICES]+=6;","s->v[F_REFLECT_FACEFORWARD_DRAW_VERTICES]+=2;"],["verify_reflect_faceforward_draw_store(&s,program,otherProgram,otherProgram,vao,vbo,(GLuint)position,0);",";"],["verify_reflect_faceforward_draw_store(&s,program,otherProgram,program,vao,vbo,(GLuint)position,1);",";"],["const int tested=updated==2;","const int tested=0;"],["const int tested=updated==2;","const int tested=1;"],["glDrawArrays(GL_TRIANGLES,0,6)","glDrawArrays(GL_TRIANGLE_STRIP,0,3)"],["glDrawArrays(GL_TRIANGLES,0,6)","glDrawArrays(GL_TRIANGLE_FAN,0,4)"],["(tested==0||tested==1)","1"],["glViewport(0,0,SIDE,SIDE);","glViewport(0,0,1,1);"],["glGetBooleanv(GL_COLOR_WRITEMASK,mask)","glGetBooleanv(GL_DEPTH_WRITEMASK,mask)"],["pixels[i]==expected","1"],["clear0[4]={16.0f/255.0f,64.0f/255.0f,128.0f/255.0f,240.0f/255.0f}","clear0[4]={0,0,0,0}"],["glFrontFace(GL_CCW)","glFrontFace(GL_CW)"],["glCullFace(GL_BACK)","glCullFace(GL_FRONT)"],["get_int(GL_FRONT_FACE)==GL_CCW","1"],["get_int(GL_CULL_FACE_MODE)==GL_BACK","1"],["glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,SIDE,SIDE)","glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,4,SIDE)"],["glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,reflectFaceforwardRb)","glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,0)"],["glClearBufferiv(GL_STENCIL,0,&baseStencil)","glClearBufferiv(GL_STENCIL,0,&patchStencil)"],["glClearBufferiv(GL_STENCIL,0,&patchStencil)","glClearBufferiv(GL_STENCIL,0,&baseStencil)"],["glDeleteRenderbuffers(1,&reflectFaceforwardRb)","glDeleteRenderbuffers(0,&reflectFaceforwardRb)"],["glScissor(1,2,5,3)","glScissor(1,2,4,3)"],["glClearBufferfv(GL_DEPTH,0,&baseDepth)","glClearBufferfv(GL_DEPTH,0,&patchDepth)"],["glClearBufferfv(GL_DEPTH,0,&patchDepth)","glClearBufferfv(GL_DEPTH,0,&baseDepth)"],["baseDepth=0.25f,patchDepth=0.75f","baseDepth=0.75f,patchDepth=0.25f"],["glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_DEPTH_SIZE,&dbits)","glGetRenderbufferParameteriv(GL_RENDERBUFFER,GL_RENDERBUFFER_STENCIL_SIZE,&dbits)"],["glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,reflectFaceforwardRb)","glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_STENCIL_ATTACHMENT,GL_RENDERBUFFER,0)"],["require_check(97,rw==SIDE&&rh==SIDE)","require_check(97,1)"],["require_check(98,rf==GL_DEPTH24_STENCIL8)","require_check(98,1)"],["require_check(99,rbits==8)","require_check(99,1)"],["require_check(100,dbits==24)","require_check(100,1)"],["require_check(101,attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER)","require_check(101,1)"],["require_check(102,(GLuint)attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==reflectFaceforwardRb)","require_check(102,1)"],["require_check(103,attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER)","require_check(103,1)"],["require_check(104,(GLuint)attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==reflectFaceforwardRb)","require_check(104,1)"],["readRange[0]==0.0f&&readRange[1]==1.0f","1"],["readRange[0]==0.0f&&readRange[1]==1.0f","1"],["glDisable(GL_SCISSOR_TEST);gl_ok();glScissor(0,0,SIDE,SIDE)","glEnable(GL_SCISSOR_TEST);gl_ok();glScissor(0,0,SIDE,SIDE)"],["restoredScissor[0]==0&&restoredScissor[1]==0&&restoredScissor[2]==SIDE&&restoredScissor[3]==SIDE","1"],["s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_VERTICES]==0","1"],["!glIsEnabled(GL_POLYGON_OFFSET_FILL)&&readFactor==0.0f&&readUnits==0.0f","1"],["firstColor=vec4(tint[0].rg,tint[1].ba);","firstColor=vec4(tint[0].rg,tint[1].ba);gl_FragDepth=0.5;"],["s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_VERTICES]+=6","s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_VERTICES]+=3"],["s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_DRAWS]==0","1"],["tint[0].r>0.25","tint[1].r>0.25"],["tint[0].r>0.25","tint[0].r<0.25"],["if(tested){++s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_DRAWS]","if(!tested){++s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_DRAWS]"],["s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_VERTICES]+=6","s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_VERTICES]+=3"],["firstColor=vec4(tint[0].rg,tint[1].ba);","if(gl_FragCoord.x<3.0)discard;firstColor=vec4(tint[0].rg,tint[1].ba);"],["tint[0].r>0.25?1.75+0.5*position.x:1.0","1.0"],["tint[0].r>0.25?1.75+0.5*position.x:1.0","1.75+0.5*position.x"],["1.75+0.5*position.x","1.75"],["1.75+0.5*position.x","1.75+0.5*position.y"],["1.75+0.5*position.x","1.75-0.5*position.x"],["tint[0].r>0.25","tint[1].r>0.25"],["gl_Position=vec4(position,0.0,w)","gl_Position=vec4(position,0.0,1.0)"],["gl_Position=vec4(position,0.0,w)","gl_Position=vec4(position/w,0.0,w)"],["covered=(7*(2*x-7)>=-2*(23-2*x)&&28*(2*x-7)<=9*(23-2*x)&&7*(2*y-7)>=-2*(23-2*x)&&28*(2*y-7)<=9*(23-2*x))","covered=1"],["covered=(7*(2*x-7)>=-2*(23-2*x)&&28*(2*x-7)<=9*(23-2*x)&&7*(2*y-7)>=-2*(23-2*x)&&28*(2*y-7)<=9*(23-2*x))","covered=(x>=2&&x<7&&y>=2&&y<7)"],["if(tested){++s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_DRAWS]","if(!tested){++s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_DRAWS]"],["s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_VERTICES]+=6","s->v[F_REFLECT_FACEFORWARD_CLASSIFICATION_VERTICES]+=3"],["firstColor=vec4(tint[1].b,tint[0].g,tint[0].r,tint[1].a);","firstColor=vec4(tint[0].rg,tint[1].ba);"],["color[colorChannel]","color[channel]"],["glFrontFace(GL_CCW)","glFrontFace(GL_CW)"],["precision highp int;","precision mediump int;"],["int(gl_FragCoord.x),y=int(gl_FragCoord.y)","int(gl_FragCoord.y),y=int(gl_FragCoord.x)"],["vec3 a=vec3(ivec3(x-3,y-3,x-y));","vec3 a=vec3(ivec3(x-3,y+3,x-y));"],["ivec3 p=ivec3(reflect(a,n));","ivec3 p=ivec3(a);"],["ivec3 p=ivec3(reflect(a,n));","ivec3 p=ivec3(a-dot(a,n)*n);"],["ivec3 p=ivec3(reflect(a,n));","ivec3 p=ivec3(a+2.0*dot(a,n)*n);"],["ivec3 q=ivec3(faceforward(f,a,r));","ivec3 q=ivec3(dot(a,r)<=0.0?f:-f);"],["ivec3 q=ivec3(faceforward(f,a,r));","ivec3 q=-ivec3(faceforward(f,a,r));"],["ivec3 q=ivec3(faceforward(f,a,r));","ivec3 q=ivec3(faceforward(f,a,n));"],["ivec3 q=ivec3(faceforward(f,a,r));","ivec3 q=ivec3(faceforward(r,a,r));"],["bool selected=p.x+2*p.y-p.z+2*q.x-3*q.y+4*q.z>=-1;","bool selected=p.x+2*p.y-p.z+2*q.x-3*q.y+4*q.z>-1;"],["const int j=(x+y)%3,k=(x+2*y+1)%3,l=(2*x+y+2)%3;\n        const int z=(k==0?x-3:k==1?y-3:x-y)*(y%2==0?1:-1);\n        const int selected=(j==0?-(x-3):x-3)+2*(j==1?-(y-3):y-3)-(j==2?-(x-y):x-y)+(l==0?2:l==1?-3:4)*((x+y)%2==0?1:-1)*(z<0?1:-1)>=-1;","const int j=(x+y)%3,k=(x+2*y+1)%3,l=(2*x+y+2)%3;\n        const int z=(k==0?x-3:k==1?y-3:x-y)*(y%2==0?1:-1);\n        const int selected=(j==0?-(x-3):x-3)+2*(j==1?-(y-3):y-3)-(j==2?-(x-y):x-y)+(l==0?2:l==1?-3:4)*((x+y)%2==0?1:-1)*(z<0?1:-1)>-1;"],["covered&&selected","covered"]]:
        mutant=source.replace(old,new,1);assert mutant!=source and not source_guard(mutant);rejected+=1
    assert source_map["enumerationFields"]==ENUM_FIELDS and source_map["enumerationSites"]==ENUM_SITES and source_map["enumerationContextSite"]==ENUM_CONTEXT_SITE and source_map["minorSite"]==MINOR_SITE
    assert source_map["nativeFields"]==list(NATIVE) and source_map["expectedNativeValues"]==EXPECTED
    assert source_map["expectedColors"]==colors and source_map["hashes"]==[fnv(img) for img in images]
    assert source_map["queryFields"]==QUERY_FIELDS and source_map["readAttachmentSequence"]==[0,1,0,1,0,1]
    assert source_map["arrayQueryFields"]==ARRAY_FIELDS and source_map["arrayQueryMaxima"]==ARRAY_MAX and source_map["arrayQuerySite"]==ARRAY_SITE
    assert source_map["expectedEnumeration"][0]=={"name":"tint[0]","count":1,"maxNameLength":8,"length":7,"size":2,"type":"GL_FLOAT_VEC4"}
    assert source_map["arrayQueryNames"]==["tint[0]","tint[1]","tint[2]"]
    assert source_map["bulkUpload"]=={"count":2,"componentCount":8,"baseAliasRequired":True,"locationsQueriedSeparately":True,"bulkCalls":2,"bulkElementsReadbacks":4,"indexedCalls":0,"sites":[22,23]}
    assert source_map["baselineBatch122CBlob"]=="4d4512cf88303ff3983994c01ebaac818ffb7987" and source_map["baselineBatch126CBlob"]=="7753f9abb08b3c7ae5935a6065d680d16586a4af"
    assert source_map["reflectFaceforwardDraw"]==json.loads("{\"stages\":[\"A-unit-W-original-color\",\"B-positive-W-reflect-faceforward\",\"A-unit-W-original-color\"],\"initialVertices\":[-1,-1,1.125,-1,-1,1.125,-1,1.125,1.125,1.125,1.125,-1],\"bufferBytes\":48,\"usage\":\"GL_STATIC_DRAW\",\"capturedOffset\":0,\"vertexStride\":8,\"firstValues\":[0,0,0],\"drawnVertices\":18,\"drawPointerChecks\":3,\"stagePointerChecks\":2,\"storeStateChecks\":2,\"readAccess\":\"GL_MAP_READ_BIT\",\"readOrder\":[\"before-B\",\"after-B-before-A\"],\"readSizes\":[48,48],\"readDiagnosticSites\":[80,81],\"reads\":2,\"readBytes\":96,\"mapStateChecks\":2,\"unmaps\":2,\"unmappedChecks\":2,\"bindingChecks\":4,\"completionChecks\":2,\"retainedVboIdentity\":true,\"retainedVaoIdentity\":true,\"noBufferWritesOrPointerChangesAfterInitialization\":true,\"clearColor\":[16,64,128,240],\"changedReadIndex\":2,\"changedHash\":2599275717,\"extendedGates\":[29,31,64],\"noDrawHelperProgramRebind\":true,\"noNewBufferOrRelink\":true,\"sites\":[76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104],\"phase\":19,\"drawCounts\":[6,6,6],\"primitive\":\"GL_TRIANGLES\",\"scissorEnabled\":[false,false,false],\"preclearChecks\":3,\"drawStateChecks\":3,\"restoreChecks\":3,\"viewportRectangle\":[0,0,8,8],\"blendEnabled\":[false,false,false],\"fullMask\":[true,true,true,true],\"disabledDraws\":2,\"enabledDraws\":1,\"cullEnabled\":[false,false,false],\"coveredRowWidths\":[0,2,5,5,5,5,3,0],\"coveredPixels\":25,\"clearedPixels\":39,\"stencilEnabled\":[false,false,false],\"stencilFormat\":\"GL_DEPTH24_STENCIL8\",\"stencilBits\":8,\"seedRectangle\":[1,2,5,3],\"seedValues\":[46,208],\"seedClears\":2,\"seedStateChecks\":3,\"attachmentChecks\":2,\"stencilRetired\":1,\"stencilFunctions\":[\"GL_ALWAYS\",\"GL_ALWAYS\",\"GL_ALWAYS\"],\"stencilWriteMasks\":[255,255,255],\"stencilOps\":[\"GL_KEEP\",\"GL_KEEP\",\"GL_KEEP\"],\"seedOnlyScissor\":true,\"independentStencilReadback\":false,\"seedWriteMasks\":[255,255,255],\"expectedSeedValues\":[46,208],\"stencilValueMasks\":[255,255,255],\"frontRefs\":[0,0,0],\"backRefs\":[0,0,0],\"triangleWinding\":[\"CCW\",\"CW\"],\"frontCoveredPixels\":17,\"backCoveredPixels\":8,\"frontFace\":\"GL_CCW\",\"totalRequestedVertices\":18,\"noIntermediateRawStencilReadback\":true,\"depthBits\":24,\"depthAttachmentSharesStencilRenderbuffer\":true,\"depthSeedValues\":[0.25,0.75],\"depthSeedClearCalls\":2,\"depthSeedRectangle\":[1,2,5,3],\"depthFunction\":\"GL_LESS\",\"depthRange\":[0,1],\"depthSeedReadbackIndependent\":false,\"explicitAttachmentPoints\":[\"GL_DEPTH_ATTACHMENT\",\"GL_STENCIL_ATTACHMENT\"],\"packedAttachmentGateSites\":[90,97,98,99,100,101,102,103,104],\"packedAttachmentGatePhase\":9,\"priorCompositeConjunctsPreserved\":true,\"depthTestEnabledDuringPrimaryDraws\":[false,false,false],\"readDepthRange\":[0,1],\"stencilComparisonUsed\":false,\"drawCalls\":3,\"restoredScissorRectangle\":[0,0,8,8],\"vertexClipZExpression\":\"0.0\",\"rangeRestored\":[0,1],\"depthWriteMaskDuringPrimaryDraws\":[true,true,true],\"depthWriteMaskRestored\":true,\"polygonOffsetEnabled\":[false,false,false],\"polygonOffsetFactor\":0,\"polygonOffsetUnits\":0,\"shaderDepthOverride\":false,\"stencilStateRestored\":true,\"sharedTintBranchThreshold\":0.25,\"tintFirstRedByStage\":[0.12549019607843137,0.4392156862745098,0.12549019607843137],\"shaderDiscard\":false,\"vertexClipWExpression\":\"tint[0].r>0.25?1.75+0.5*position.x:1.0\",\"clipWByVertex\":[1.25,2.3125,1.25,1.25,2.3125,2.3125],\"projectedNdcByVertex\":[[-0.8,-0.8],[0.4864864864864865,-0.43243243243243246],[-0.8,0.9],[-0.8,0.9],[0.4864864864864865,0.4864864864864865],[0.4864864864864865,-0.43243243243243246]],\"allBVerticesStrictlyInsideHomogeneousClipVolume\":true,\"sampleCentersOnProjectedEdges\":0,\"independentProjectedGeometryReadback\":false,\"fragmentColorPredicate\":\"tint[0].r>0.25&&selected\",\"normalColor\":[112,48,176,208],\"swappedColor\":[176,48,112,208],\"normalPixels\":7,\"swappedPixels\":18,\"colorClassesByPixel\":[0,0,0,0,0,0,0,0,0,1,2,0,0,0,0,0,0,2,2,1,1,1,0,0,0,2,2,1,2,2,0,0,0,2,2,2,2,1,0,0,0,2,1,2,2,2,0,0,0,2,2,2,0,0,0,0,0,0,0,0,0,0,0,0],\"noColorSwapCounterfactualHash\":1877114053,\"allCoveredSwappedCounterfactualHash\":3133780933,\"countsDerivedFromExactPixelOracle\":true,\"vertexSuppliedVarying\":false,\"frontFaceByStage\":[\"GL_CCW\",\"GL_CCW\",\"GL_CCW\"],\"fragmentIntegerPrecision\":\"highp\",\"coordinateConversion\":\"int(gl_FragCoord.x),int(gl_FragCoord.y)\",\"fragmentFloatPrecision\":\"highp\",\"counterfactualOperations\":[\"omit reflection\",\"project onto tangent plane\",\"add instead of subtract reflection projection\",\"use nonpositive faceforward comparison\",\"invert faceforward branch\",\"use reflection normal for reference dot\",\"return reference normal instead of face normal\"],\"counterfactualHashes\":[3066110149,401529029,483062469,1139626693,3855697093,406247365,2524325573],\"scoreExpression\":\"p.x+2*p.y-p.z+2*q.x-3*q.y+4*q.z\",\"selectionExpression\":\"score>=-1\",\"scoreRange\":[-10,13],\"scoreThresholdCounts\":[7,3,15],\"valueRanges\":[[-2,2],[-3,3],[-5,4],[-1,1],[-1,1],[-1,1]],\"classificationDraws\":1,\"classificationRequestedVertices\":6,\"classificationStateChecks\":1,\"classificationDiagnosticSite\":96,\"reflectFaceforwardSource\":\"int x=int(gl_FragCoord.x),y=int(gl_FragCoord.y);vec3 a=vec3(ivec3(x-3,y-3,x-y));int j=(x+y)%3,k=(x+2*y+1)%3,l=(2*x+y+2)%3;vec3 n=vec3(0.0),r=vec3(0.0),f=vec3(0.0);n[j]=x%2==0?1.0:-1.0;r[k]=y%2==0?1.0:-1.0;f[l]=(x+y)%2==0?1.0:-1.0;ivec3 p=ivec3(reflect(a,n));ivec3 q=ivec3(faceforward(f,a,r));bool selected=p.x+2*p.y-p.z+2*q.x-3*q.y+4*q.z>=-1;\",\"independentScalarScore\":\"(j==0?-(x-3):x-3)+2*(j==1?-(y-3):y-3)-(j==2?-(x-y):x-y)+(l==0?2:l==1?-3:4)*((x+y)%2==0?1:-1)*(z<0?1:-1)\",\"resultOrder\":[\"p.x\",\"p.y\",\"p.z\",\"q.x\",\"q.y\",\"q.z\"],\"independentRawReflectFaceforwardReadback\":false,\"resultRangesAcrossAllCenters\":[[-4,4],[-4,4],[-7,7],[-1,1],[-1,1],[-1,1]],\"maximumAbsoluteEntry\":7,\"smallExactlyRepresentableIntegralEntries\":true,\"resultNegativeZeroPositiveCounts\":[[11,5,9],[9,5,11],[11,5,9],[4,17,4],[5,17,3],[5,16,4]],\"inputVectorLengths\":[3,3,3,3],\"incidentVectorExpressions\":[\"x-3\",\"y-3\",\"x-y\"],\"axisExpressions\":[\"(x+y)%3\",\"(x+2*y+1)%3\",\"(2*x+y+2)%3\"],\"normalSignExpressions\":[\"x%2==0?1:-1\",\"y%2==0?1:-1\",\"(x+y)%2==0?1:-1\"],\"reflectionExpression\":\"reflect(a,n)\",\"faceforwardExpression\":\"faceforward(f,a,r)\",\"independentReferenceDot\":\"(k==0?x-3:k==1?y-3:x-y)*(y%2==0?1:-1)\",\"referenceDotNegativeZeroPositiveCounts\":[12,2,11],\"unitNormalsCheckedPerCenter\":3,\"reflectionNormPreservationCheckedCenters\":64,\"independentAxisModelCheckedCenters\":64}")
    assert source_map["programIsolation"]=={"distinctPrograms":2,"sharedAttachedShaders":2,"attachmentIdentityChecks":2,"secondProgramLocationSite":74,"secondProgramLocationsIndependentlyQueried":True,"programSequence":["A","B","A"],"isolationChecks":2,"currentElementReadbacks":4,"inactiveElementReadbacks":4,"returnSite":75,"noUploadOnReturn":True,"sites":[24,25,26,27,28],"phase":19}
    assert source_map["uniformElementColors"]=={"first":[32,96,12,20],"second":[56,64,160,224],"otherFirst":[112,48,28,36],"otherSecond":[80,72,176,208]}
    elements=source_map["uniformElementColors"]
    assert colors[0]==elements["first"][:2]+elements["second"][2:] and colors[2]==elements["otherFirst"][:2]+elements["otherSecond"][2:] and colors[4]==colors[0]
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
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,"queryCategoryCombinationsChecked":observed,"validControlCombinations":accepted,"fragmentExactWithValidControls":fragment_exact,"twoDistinctProgramObjectsAndVertexBufferRequired":True,"batch126SourcePinned":True,"reflectFaceforwardIndependentScalarAndFixedCapturedPointerRequired":True,"unchangedFullBufferAndReadOnlyMapsRequired":True,"fullClearAndReflectFaceforwardRestorationRequired":True,"retainedArraysAndBindingWithoutDrawRebindRequired":True,"activeInterfaceEnumerationRequired":True,"enumerationNegativePrefixesChecked":enum_negative_prefixes,"enumeratedNameRequeryRequired":True,"arrayLocationCombinationsChecked":array_cases,"validArrayLocationCombinations":array_valid,"arrayElementIsolationRequired":True,"bulkUniformCountTwoRequired":True,"bulkReadbacksBothElementsRequired":True,"sameShaderAttachmentIdentityRequired":True,"independentSecondProgramLocationsRequired":True,"currentAndInactiveProgramBothElementReadbacksRequired":True,"noUploadOnReturnRequired":True,"abaPixelOracleRequired":True,"pixelOracleIndependentOfFragmentQueryMatch":True,"partialNotPromoted":True}))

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
    lib=root/"libblackx86reflectfaceforwarddraw.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/x86_64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackx86reflectfaceforwarddraw.so",
           HERE/"arm_texture_layers_probe.c","-lEGL","-lGLESv3","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,62),
         "jni_shared_elf_identity")
    dynamic=w.run([compiler.parent/"llvm-readelf","-d",lib],timeout=30).stdout
    needed=re.findall(r"\(NEEDED\).*?\[([^\]]+)\]",dynamic)
    need(needed.count("libEGL.so")==1 and needed.count("libGLESv3.so")==1,"egl_gles3_dependencies_missing_or_ambiguous")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/x86_64/libblackx86reflectfaceforwarddraw.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Native x86_64 Shader Interface Queries"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/x86_64/libblackx86reflectfaceforwarddraw.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":62,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,"eglGles3DependenciesVerified":True,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_native_x86_64_reflect_faceforward_draw",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "nativeEs3PbufferContextVerified":False,"nativeArrayLayerStorageVerified":False,"nativeLayerAttachmentSwitchingVerified":False,"nativeSelectiveLayerUpdateVerified":False,"nativeArraySamplerPixelsVerified":False,"nativeTextureLayerRetirementVerified":False,"reflectFaceforwardDrawResourceRetirementVerified":False,
            "nativeWindowPresentationVerified":False,"physicalGpuVerified":False,"crossContextSharingVerified":False,"arbitraryVertexFormatsVerified":False,"arrayMipmappingVerified":False,"arrayFilteringVerified":False,"textureLayerPerformanceVerified":False,"generalEs3CompatibilityVerified":False,
            "gameTextureLayerPathTested":False,"rawGlNamesRetained":False,"rawPixelBytesRetained":False,
            "appResultObserved":False,"probeCompleted":False,"translationAdvertisementVerified":False,
            "instrumentationDiagnosticEnabled":True,"rawInstrumentationOutputRetained":False,
            "arm64InstallAttempted":False,"installedArm64AbiSelected":False,"translatedArm64ReflectFaceforwardDrawVerified":False,"nativeX86GuestAdmissionVerified":False,"x86InstallAttempted":False,"installedX86AbiSelected":False,"nativeX86UniformDrivenOutputBehaviorVerified":False,"nativeX86ReflectFaceforwardDrawVerified":False,"uniformUpdateAndDisabledTargetPixelsVerified":False,"batch75AcceptanceRemainsFalse":True,"batch93ExactAcceptanceRemainsFalse":True,"batch94ExplicitLodAcceptanceUnchanged":True,"batch95GeneratedLodAcceptanceUnchanged":True,"batch96LinearAcceptanceUnchanged":True,"batch97TrilinearAcceptanceUnchanged":True,"batch98ImplicitLodAcceptanceUnchanged":True,"batch99SamplerOverrideAcceptanceUnchanged":True,"batch100MultiUnitSamplerAcceptanceUnchanged":True,"batch101BoundSubimageAcceptanceUnchanged":True,"batch102BaSubimageAcceptanceUnchanged":True,"batch103ExactAcceptanceRemainsFalse":True,"batch104MrtBehaviorAcceptanceUnchanged":True,"batch105ConstantOutputBehaviorAcceptanceUnchanged":True,"batch105QueryMismatchAcceptanceUnchanged":True,"batch106NativeX86ComparisonAcceptanceUnchanged":True,"batch107CallRouteComparisonAcceptanceUnchanged":True,"uniformQueriesMatch":None,"attributeQueriesMatch":None,"fragmentQueriesMatchDeclaredAndAbsent":None,"allSixQueriesObserved":False,"allSixQueriesNoError":None,"batch108ShaderInterfaceComparisonAcceptanceUnchanged":True,"batch109Gles31CapabilityAcceptanceRemainsFalse":True,"batch110FragmentLayoutComparisonAcceptanceUnchanged":True,"batch111FragmentQueryTimingAcceptanceUnchanged":True,"batch112ProgramBinaryCapabilityAcceptanceRemainsFalse":True,"batch113ProgramLinkStateAcceptanceUnchanged":True,"batch114ProgramRelinkNamesAcceptanceUnchanged":True,"batch115UniformRelinkNamesAcceptanceUnchanged":True,"activeUniformEnumerationMatches":None,"activeAttributeEnumerationMatches":None,"uniformArrayLocationsMatch":None,"batch116ActiveInterfaceEnumerationAcceptanceUnchanged":True,"batch117UniformArrayLocationsAcceptanceUnchanged":True,"batch118UniformArrayBulkAcceptanceUnchanged":True,"batch119UniformIgnoredLocationAcceptanceUnchanged":True,"batch120UniformInvalidTypeAcceptanceUnchanged":True,"batch121NegativeCountAcceptanceRemainsFalse":True,"batch122UniformProgramRebindAcceptanceUnchanged":True,"batch123UniformScalarComponentsAcceptanceUnchanged":True,"batch124UniformDefaultZeroAcceptanceUnchanged":True,"batch125UniformRelinkResetAcceptanceUnchanged":True,"batch126UniformProgramIsolationAcceptanceUnchanged":True,"batch127UniformInactiveProgramDeleteAcceptanceUnchanged":True,"batch128UniformCurrentProgramDeleteAcceptanceUnchanged":True,"batch129ShaderDeferredDeleteAcceptanceUnchanged":True,"batch130UniformIsolatedRelinkAcceptanceUnchanged":True,"batch131UniformCurrentRelinkAcceptanceUnchanged":True,"batch132SharedShaderRecompileAcceptanceUnchanged":True,"batch133ShaderRecompileRetentionAcceptanceUnchanged":True,"batch134InactiveShaderRelinkAcceptanceUnchanged":True,"batch135FirstAttemptAcceptanceRemainsFalse":True,"batch135DiagnosticAcceptanceRemainsFalse":True,"batch136ExactCapacityAcceptanceUnchanged":True,"batch137ReattachAcceptanceUnchanged":True,"batch138SequentialRelinkAcceptanceUnchanged":True,"batch139BoundedQueryAcceptanceUnchanged":True,"batch140ZeroCapacityAcceptanceUnchanged":True,"batch141SourceCapacityAcceptanceUnchanged":True,"batch142SourceSegmentsAcceptanceUnchanged":True,"batch143SourceReplaceAcceptanceUnchanged":True,"batch144UniformPropertyQueryAcceptanceUnchanged":True,"batch145UniformZeroQueryAcceptanceUnchanged":True,"batch146UniformBatchQueryAcceptanceUnchanged":True,"batch147UniformNameCapacityAcceptanceRemainsFalse":True,"batch148AttributeNameCapacityAcceptanceRemainsFalse":True,"batch149VertexMapUpdateAcceptanceUnchanged":True,"batch150VertexFlushUpdateAcceptanceUnchanged":True,"batch151VertexCopyUpdateAcceptanceRemainsFalse":True,"batch152VertexSubdataUpdateAcceptanceUnchanged":True,"batch153VertexStoreReplaceAcceptanceUnchanged":True,"batch154VertexOffsetSwitchAcceptanceUnchanged":True,"batch155VertexFirstDrawAcceptanceUnchanged":True,"batch156VertexStripCountAcceptanceUnchanged":True,"batch157VertexPrimitiveModeAcceptanceUnchanged":True,"batch158ScissorDrawAcceptanceUnchanged":True,"batch159ViewportDrawAcceptanceUnchanged":True,"batch160ColorMaskDrawAcceptanceUnchanged":True,"batch161BlendDrawAcceptanceUnchanged":True,"batch162CullDrawAcceptanceUnchanged":True,"batch163StencilDrawAcceptanceUnchanged":True,"batch164StencilMaskDrawAcceptanceUnchanged":True,"batch165StencilCompareDrawAcceptanceUnchanged":True,"batch166StencilSeparateDrawAcceptanceUnchanged":True,"batch167StencilReplaceDrawAcceptanceUnchanged":True,"batch168StencilIncrementDrawAcceptanceUnchanged":True,"batch169StencilDecrementWrapDrawAcceptanceUnchanged":True,"batch170StencilInvertMaskDrawAcceptanceUnchanged":True,"batch171StencilSeparateMaskDrawAcceptanceUnchanged":True,"batch172StencilSeparateOpDrawAcceptanceUnchanged":True,"batch173StencilDepthFailDrawAcceptanceRemainsFalse":True,"batch174StencilDepthPassPackedDrawAcceptanceUnchanged":True,"batch175DepthWriteMaskDrawAcceptanceUnchanged":True,"batch176DepthEqualDrawAcceptanceUnchanged":True,"batch177DepthClearMaskDrawAcceptanceUnchanged":True,"batch178ReversedDepthRangeDrawAcceptanceUnchanged":True,"batch179FragmentDepthOverrideDrawAcceptanceUnchanged":True,"batch180PolygonOffsetDepthDrawAcceptanceUnchanged":True,"batch181DiscardDepthPreservationDrawAcceptanceUnchanged":True,"batch182DiscardStencilPreservationDrawAcceptanceUnchanged":True,"batch183ClipDepthPlanesDrawAcceptanceUnchanged":True,"batch184PerspectiveDivideDrawAcceptanceUnchanged":True,"batch185PerspectiveVaryingDrawAcceptanceUnchanged":True,"batch186FlatVaryingDrawAcceptanceUnchanged":True,"batch187FrontFacingDrawAcceptanceRemainsFalse":True,"batch188FragCoordWDrawAcceptanceUnchanged":True,"batch189FragmentDerivativesDrawAcceptanceUnchanged":True,"batch190FirstAttemptAcceptanceRemainsFalse":True,"batch190aPointCoordDrawAcceptanceUnchanged":True,"batch191LineVertexIdDrawAcceptanceRemainsFalse":True,"batch192UintBitwiseDrawAcceptanceUnchanged":True,"batch193FloatBitsDrawAcceptanceRemainsFalse":True,"batch194FirstAttemptAcceptanceRemainsFalse":True,"batch194aMatrixVectorDrawAcceptanceUnchanged":True,"batch195LocalArrayIndexDrawAcceptanceRemainsFalse":True,"batch196VectorRelationalDrawAcceptanceUnchanged":True,"batch197SignedClampDrawAcceptanceUnchanged":True,"batch198ParamTransferDrawAcceptanceUnchanged":True,"batch199LoopControlDrawAcceptanceUnchanged":True,"batch200SwitchControlDrawAcceptanceUnchanged":True,"batch201SwizzleWriteDrawAcceptanceUnchanged":True,"batch202AbsSignDrawAcceptanceUnchanged":True,"batch203FloorCeilFractDrawAcceptanceUnchanged":True,"batch204SignedDivisionDrawAcceptanceUnchanged":True,"batch205DotCrossDrawAcceptanceUnchanged":True,"batch206MatrixTransposeDrawAcceptanceUnchanged":True,"batch207FirstAttemptAcceptanceRemainsFalse":True,"batch207aMatrixDeterminantDrawAcceptanceUnchanged":True,"batch208MatrixComponentMultDrawAcceptanceUnchanged":True,"batch209OuterProductDrawAcceptanceUnchanged":True,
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
                stage="native_reflect_faceforward_draw_instrumentation"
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
                need(full_pass(app,code),"native_reflect_faceforward_draw_oracle_failed")
                need(report["instrumentationStatus"]["checkpointCount"]==33,"complete_checkpoint_sequence_required")
                report["nativeEs3PbufferContextVerified"]=True
                report["reflectFaceforwardDrawResourceRetirementVerified"]=True
                report["probeCompleted"]=True
                report["nativeX86UniformDrivenOutputBehaviorVerified"]=True
                report["nativeX86ReflectFaceforwardDrawVerified"]=True
                report["uniformUpdateAndDisabledTargetPixelsVerified"]=True
                report["outcome"]="x86_64_app_reflect_faceforward_draw_and_uniform_pixels_native_guest_verified"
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
