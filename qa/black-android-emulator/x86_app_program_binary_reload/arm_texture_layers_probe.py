#!/usr/bin/env python3
"""Native x86_64 same-program shader interface query and uniform pixel diagnostic."""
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
PACKAGE="org.blacklab.x86programbinaryreload"
COMPONENT=PACKAGE+"/.ArmTextureLayersProbe"
FLAGS=("identityVerified","libraryLoaded","javaCallerRetained")
FIELDS=set(FLAGS)|{"outcome","native","trace","lastCompletedPhase","nativeDiagnostic","outputQueries"}
QUERY_FIELDS=["uniformActiveLocationCategory","uniformActiveErrorCategory","uniformAbsentLocationCategory","uniformAbsentErrorCategory","attributeActiveLocationCategory","attributeActiveErrorCategory","attributeAbsentLocationCategory","attributeAbsentErrorCategory","fragmentActiveLocationCategory","fragmentActiveErrorCategory","fragmentAbsentLocationCategory","fragmentAbsentErrorCategory","reloadedUniformActiveLocationCategory","reloadedUniformActiveErrorCategory","reloadedUniformAbsentLocationCategory","reloadedUniformAbsentErrorCategory","reloadedAttributeActiveLocationCategory","reloadedAttributeActiveErrorCategory","reloadedAttributeAbsentLocationCategory","reloadedAttributeAbsentErrorCategory","reloadedFragmentActiveLocationCategory","reloadedFragmentActiveErrorCategory","reloadedFragmentAbsentLocationCategory","reloadedFragmentAbsentErrorCategory","binaryFormatCountCategory","binaryFormatCountErrorCategory","binaryFormatListErrorCategory","binaryHintErrorCategory","binaryHintValueCategory","binaryHintReadErrorCategory","binaryLengthCategory","binaryLengthErrorCategory","binaryAllocationCategory","binaryReturnedLengthCategory","binaryReturnedFormatCategory","binaryGetErrorCategory","binaryLoadErrorCategory","binaryLinkStatusCategory","binaryLinkStatusErrorCategory","binaryAttachedShaderCountCategory","binaryAttachedShaderErrorCategory"]
CAP_MAX=[4,2,2,2,3,2,3,2,2,3,2,2,2,3,2,3,2]
CAP_GOOD=[2,1,1,1,2,1,2,1,2,2,2,1,1,2,1,2,1]
CAP_SITES=[39,40,8,9,56,57,58,59,60,61,62]
QUERY_PREFIXES=["uniformActive","uniformAbsent","attributeActive","attributeAbsent","fragmentActive","fragmentAbsent","reloadedUniformActive","reloadedUniformAbsent","reloadedAttributeActive","reloadedAttributeAbsent","reloadedFragmentActive","reloadedFragmentAbsent"]
MAX_CHECK_SITE=79
DIAGNOSTIC_FIELDS={"lastCompletedPhase","failedCheck"}
NATIVE=tuple(["machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","mrtLimitsAdmitted","framebufferCreated","targetTexturesCreated","targetRoutingChecks","rasterStateVerified","compiledShaders","linkedPrograms","vertexArrayCreated","queryAttempts","queryNoErrorCount","initialDraws","updatedDraws","targetClears","readbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","totalByteComparisons","disabledTargetBytes","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","uniformWrites","uniformReadbackMatches","vertexBufferCreated","vertexAttributeVerified","reloadedRead0Matches","reloadedRead0Hash","reloadedRead1Matches","reloadedRead1Hash","reloadedRead2Matches","reloadedRead2Hash","reloadedRead3Matches","reloadedRead3Hash","eventCount"])
EXPECTED=[62,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,17,1,2,2,1,12,12,2,2,8,8,256,2220020165,256,1946587589,256,2373505477,256,1946587589,2048,1024,1,9,1,1,1,1,1,1,4,4,1,4,256,2220020165,256,1946587589,256,2373505477,256,1946587589,38]
TRACE=list(range(1,39))
EXPLICIT_SITES=[46,47,48,49,50]
RELOADED_SITES=[63,64,65,66,67]
MINOR_SITE=38

def valid_queries(q):
    if type(q) is not dict or set(q)!=set(QUERY_FIELDS):return False
    if not all(n.integer(q[k],0,5 if k.endswith("LocationCategory") else 2) for k in QUERY_FIELDS[:24]):return False
    if not all(n.integer(q[k],0,m) for k,m in zip(QUERY_FIELDS[24:],CAP_MAX)):return False
    if not capability_shape(q):return False
    for offset in (0,6):
        observed=q[QUERY_PREFIXES[offset]+"LocationCategory"]!=0
        if not all((q[k+"LocationCategory"]!=0)==observed and (q[k+"ErrorCategory"]!=0)==observed for k in QUERY_PREFIXES[offset:offset+6]):return False
    return q[QUERY_FIELDS[12]]==0 or q[QUERY_FIELDS[0]]!=0

def group_match(q,start):
    if not valid_queries(q) or any(q[k+"ErrorCategory"]!=1 for k in QUERY_PREFIXES[start:start+2]):return None
    a,b=[q[k+"LocationCategory"] for k in QUERY_PREFIXES[start:start+2]]
    kind=start%6
    return (a in (2,3,4) if kind==0 else a==3 if kind==2 else a==2) and b==1

def no_query_errors(q,offset=0):
    return valid_queries(q) and all(q[k+"ErrorCategory"]==1 for k in QUERY_PREFIXES[offset:offset+6])

def fragment_range(q,offset=0):
    return valid_queries(q) and all(q[k+"LocationCategory"] in (1,2,3,4) for k in QUERY_PREFIXES[offset+4:offset+6])

def complete_case(q,offset):
    return no_query_errors(q,offset) and group_match(q,offset) is True and group_match(q,offset+2) is True and fragment_range(q,offset)

def cap_values(q):return [q[k] for k in QUERY_FIELDS[24:]]

# Each operation has an atomic category group and may run only after admitted prerequisites.
CAP_GROUPS=((0,2),(2,3),(3,4),(4,6),(6,8),(8,9),(9,12),(12,13),(13,15),(15,17))
CAP_PHASES=(8,8,13,13,22,22,22,22,23,23)
def capability_shape(q):
    a=cap_values(q);prior=True
    for start,end in CAP_GROUPS:
        observed=a[start]!=0
        if any((x!=0)!=observed for x in a[start:end]) or (observed and not prior):return False
        prior=observed and a[start:end]==CAP_GOOD[start:end]
    return True

def capability_ready(q):
    return valid_queries(q) and cap_values(q)==CAP_GOOD

def complete_queries(q):
    return complete_case(q,0) and complete_case(q,6) and capability_ready(q)

def fragment_categories_agree(q):
    if not valid_queries(q) or group_match(q,4) is None or group_match(q,10) is None:return None
    return [q[k+"LocationCategory"] for k in QUERY_PREFIXES[4:6]]==[q[k+"LocationCategory"] for k in QUERY_PREFIXES[10:12]]

def query_diagnostic_consistent(q,phase,diag,native):
    if q is None:return diag is None and not native and phase<14
    if not valid_queries(q):return False
    observed=[q[QUERY_FIELDS[i]]!=0 for i in (0,12)]
    a=cap_values(q)
    # Load result is emitted before phase23, and checked just after that checkpoint.
    for (start,end),threshold in zip(CAP_GROUPS,CAP_PHASES):
        if a[start]!=0 and phase<threshold:return False
        if phase>threshold and (start!=12 or phase>23) and a[start:end]!=CAP_GOOD[start:end]:return False
    if observed[0] and a[:6]!=CAP_GOOD[:6]:return False
    if observed[1] and a!=CAP_GOOD:return False
    if a[6]!=0 and not complete_case(q,0):return False
    if diag is not None and diag["failedCheck"] in CAP_SITES:
        which=CAP_SITES.index(diag["failedCheck"])
        if which==5: # destination creation, before allocation
            return phase==22 and a[:8]==CAP_GOOD[:8] and not any(a[8:])
        group=which if which<5 else which-1
        start,end=CAP_GROUPS[group]
        expected_phase=23 if group==7 else CAP_PHASES[group]
        return phase==expected_phase and a[:start]==CAP_GOOD[:start] and a[start]!=0 and a[start:end]!=CAP_GOOD[start:end] and not any(a[end:])
    if observed[0] and phase<14:return False
    if observed[1] and (phase<24 or not complete_case(q,0)):return False
    if phase>=15 and not complete_case(q,0):return False
    if phase>=25 and not complete_case(q,6):return False
    if native and not complete_queries(q):return False
    if diag is not None:
        site=diag["failedCheck"]
        if site==MINOR_SITE:return phase==8 and not any(observed)
        for index,(offset,sites,expected_phase) in enumerate(((0,EXPLICIT_SITES,14),(6,RELOADED_SITES,24))):
            if site not in sites:continue
            if phase!=expected_phase:return False
            if index==0 and observed[1]:return False
            if site==sites[0]:return not observed[index]
            if site==sites[1]:return observed[index] and not no_query_errors(q,offset)
            if site==sites[2]:return no_query_errors(q,offset) and group_match(q,offset) is False
            if site==sites[3]:return no_query_errors(q,offset) and group_match(q,offset) is True and group_match(q,offset+2) is False
            if site==sites[4]:return no_query_errors(q,offset) and group_match(q,offset) is True and group_match(q,offset+2) is True and not fragment_range(q,offset)
        if phase in (14,24) and observed[phase==24]:return False
    return True

def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("pass","incomplete"),"app_category")
    tr=r["trace"];need(type(tr) is list and len(tr)<=38 and all(n.integer(v,1,38) for v in tr),"trace_shape")
    native=r["native"];need(type(native) is dict and set(native)<=set(NATIVE)
        and all(n.integer(v,0,0xffffffff) for v in native.values()),"native_shape")
    phase=r["lastCompletedPhase"];diag=r["nativeDiagnostic"]
    need(n.integer(phase,-1,38),"last_native_phase_shape")
    if diag is not None:
        need(type(diag) is dict and set(diag)==DIAGNOSTIC_FIELDS
             and n.integer(diag["lastCompletedPhase"],0,38) and diag["lastCompletedPhase"]==phase
             and n.integer(diag["failedCheck"],1,MAX_CHECK_SITE)
             and r["outcome"]=="incomplete" and not native and not tr
             and all(r[k] is True for k in FLAGS),"native_diagnostic_shape")
    need(query_diagnostic_consistent(r["outputQueries"],phase,diag,native),"interface_query_shape_or_phase")
    return r

def full_pass(r,code):
    v=r["native"]
    return (code==-1 and r["outcome"]=="pass" and all(r[k] is True for k in FLAGS) and r["trace"]==TRACE
        and set(v)==set(NATIVE) and [v[k] for k in NATIVE]==EXPECTED
        and r["lastCompletedPhase"]==38 and r["nativeDiagnostic"] is None and complete_queries(r["outputQueries"]))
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
    valid=len(markers)<=42 and own_codes==len(markers)
    for i in markers[:42]:
        match=re.fullmatch(r"INSTRUMENTATION_STATUS: blacklabCheckpoint=(0|[1-9][0-9]?)",lines[i])
        if (not match or i+1>=len(lines) or lines[i+1]!="INSTRUMENTATION_STATUS_CODE: 100"
                or int(match.group(1))!=len(checkpoints) or int(match.group(1))>41):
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
    good={**{k:True for k in FLAGS},"outcome":"pass","trace":TRACE.copy(),"native":dict(zip(NATIVE,EXPECTED)),"lastCompletedPhase":38,"nativeDiagnostic":None,"outputQueries":{"uniformActiveLocationCategory":2,"uniformActiveErrorCategory":1,"uniformAbsentLocationCategory":1,"uniformAbsentErrorCategory":1,"attributeActiveLocationCategory":3,"attributeActiveErrorCategory":1,"attributeAbsentLocationCategory":1,"attributeAbsentErrorCategory":1,"fragmentActiveLocationCategory":2,"fragmentActiveErrorCategory":1,"fragmentAbsentLocationCategory":1,"fragmentAbsentErrorCategory":1,"reloadedUniformActiveLocationCategory":2,"reloadedUniformActiveErrorCategory":1,"reloadedUniformAbsentLocationCategory":1,"reloadedUniformAbsentErrorCategory":1,"reloadedAttributeActiveLocationCategory":3,"reloadedAttributeActiveErrorCategory":1,"reloadedAttributeAbsentLocationCategory":1,"reloadedAttributeAbsentErrorCategory":1,"reloadedFragmentActiveLocationCategory":2,"reloadedFragmentActiveErrorCategory":1,"reloadedFragmentAbsentLocationCategory":1,"reloadedFragmentAbsentErrorCategory":1,"binaryFormatCountCategory":2,"binaryFormatCountErrorCategory":1,"binaryFormatListErrorCategory":1,"binaryHintErrorCategory":1,"binaryHintValueCategory":2,"binaryHintReadErrorCategory":1,"binaryLengthCategory":2,"binaryLengthErrorCategory":1,"binaryAllocationCategory":2,"binaryReturnedLengthCategory":2,"binaryReturnedFormatCategory":2,"binaryGetErrorCategory":1,"binaryLoadErrorCategory":1,"binaryLinkStatusCategory":2,"binaryLinkStatusErrorCategory":1,"binaryAttachedShaderCountCategory":2,"binaryAttachedShaderErrorCategory":1}}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    def checkpoints(values):return "".join("INSTRUMENTATION_STATUS: blacklabCheckpoint="+str(i)+"\nINSTRUMENTATION_STATUS_CODE: 100\n" for i in values)
    assert full_pass(*parse_result(output(good)))
    java=(HERE/"ArmTextureLayersProbe.java").read_text()
    def java_oracle(s):
        f=re.findall(r'static final String\[\] FIELDS=\{([^{}]+)\};',s)
        q=re.findall(r'static final String\[\] QUERY_FIELDS=\{([^{}]+)\};',s)
        e=re.findall(r'static final long\[\] EXPECTED=\{([^{}]+)\};',s)
        if len(f)!=1 or len(q)!=1 or len(e)!=1:return False
        names=re.findall(r'"([A-Za-z][A-Za-z0-9]*)"',f[0]);queries=re.findall(r'"([A-Za-z][A-Za-z0-9]*)"',q[0]);tokens=[v.strip() for v in e[0].split(",")]
        return (tuple(names)==NATIVE and queries==QUERY_FIELDS and len(tokens)==len(EXPECTED)
            and all(re.fullmatch(r'(0|[1-9][0-9]*)(L)?',v) for v in tokens)
            and [int(v.rstrip("L")) for v in tokens]==EXPECTED
            and all(v<=2147483647 or t.endswith("L") for v,t in zip(EXPECTED,tokens)))
    assert java_oracle(java)
    rejected=0
    for old,new in (("2220020165L","2220020165"),("2220020165L","399059433"),('"machine","pointerBytes"','"pointerBytes","machine"'),("EXPECTED={62,8,","EXPECTED={62,8,8,"),('"reloadedFragmentActiveLocationCategory"','"fakeCategory"')):
        mutant=java.replace(old,new,1);assert mutant!=java and not java_oracle(mutant);rejected+=1
    colors=[[32,96,160,224],[8,40,72,104],[48,112,176,208],[8,40,72,104]]
    def fnv(data):
        h=2166136261
        for b in data:h=((h^b)*16777619)&0xffffffff
        return h
    images=[bytes(color)*64 for color in colors];v=good["native"]
    assert images[1]==images[3] and all(a!=b for a,b in zip(images[0],images[2]))
    hashes=[fnv(img) for img in images]
    for prefix in ("","reloaded"):
        names=[prefix+("Read" if prefix else "read")+str(i) for i in range(4)]
        assert [v[name+"Hash"] for name in names]==hashes and all(v[name+"Matches"]==256 for name in names)
    assert v["totalByteComparisons"]==2048 and v["disabledTargetBytes"]==1024 and v["compiledShaders"]==2 and v["linkedPrograms"]==2
    assert v["initialDraws"]==v["updatedDraws"]==2 and v["readbacks"]==v["targetClears"]==8 and v["queryAttempts"]==v["queryNoErrorCount"]==12
    assert v["uniformWrites"]==v["uniformReadbackMatches"]==v["vertexAttributeVerified"]==4 and v["vertexBufferCreated"]==1 and v["targetRoutingChecks"]==17 and v["glObjectsDeleted"]==9
    source=(HERE/"arm_texture_layers_probe.c").read_text()
    source_map=json.loads((HERE/"diagnostic_sites.json").read_text())
    baseline_bytes=(HERE.parent/"x86_app_fragment_layout_comparison"/"arm_texture_layers_probe.c").read_bytes()
    assert hashlib.sha1(b"blob "+str(len(baseline_bytes)).encode("ascii")+b"\x00"+baseline_bytes).hexdigest()=="0fa3d3e215e7c930ce71e5ae32caeb22c8f8c587"
    expected_source=baseline_bytes.decode("utf-8").replace("implicit","reloaded").replace("Implicit","Reloaded").replace("IMPLICIT","RELOADED")
    replacements=[["/* Batch110: explicit versus linker-assigned single output in one ES3.0 context. */","/* Batch112: source-linked versus binary-reloaded program in one ES3.0 context. */"],["TRACE_SIZE=38, PIXEL_BYTES=256, QUERY_FIELDS=24","TRACE_SIZE=38, PIXEL_BYTES=256, QUERY_FIELDS=41, MAX_BINARY_BYTES=1048576, MAX_BINARY_FORMATS=64"],["GLuint p=glCreateProgram();require_check(7,p!=0);glAttachShader(p,vert);glAttachShader(p,frag);glLinkProgram(p);","GLuint p=glCreateProgram();require_check(7,p!=0);glAttachShader(p,vert);glAttachShader(p,frag);gl_ok();\n    glProgramParameteri(p,GL_PROGRAM_BINARY_RETRIEVABLE_HINT,GL_TRUE);\n    diagnostic.queries[27]=glGetError()==GL_NO_ERROR?1:2;\n    require_check(90,diagnostic.queries[27]==1);\n    GLint hint=-1;glGetProgramiv(p,GL_PROGRAM_BINARY_RETRIEVABLE_HINT,&hint);\n    diagnostic.queries[28]=hint==GL_TRUE?2:hint==GL_FALSE?1:3;\n    diagnostic.queries[29]=glGetError()==GL_NO_ERROR?1:2;\n    require_check(90,diagnostic.queries[28]==2&&diagnostic.queries[29]==1);\n    glLinkProgram(p);"],["    require_check(36,get_int(GL_MINOR_VERSION)==0);","    require_check(36,get_int(GL_MINOR_VERSION)==0);\n    GLint formatCount=-1;glGetIntegerv(GL_NUM_PROGRAM_BINARY_FORMATS,&formatCount);\n    diagnostic.queries[24]=formatCount==0?1:formatCount>0&&formatCount<=MAX_BINARY_FORMATS?2:formatCount>MAX_BINARY_FORMATS?3:4;\n    diagnostic.queries[25]=glGetError()==GL_NO_ERROR?1:2;\n    require_check(90,diagnostic.queries[24]==2&&diagnostic.queries[25]==1);\n    GLint formats[MAX_BINARY_FORMATS]={0};glGetIntegerv(GL_PROGRAM_BINARY_FORMATS,formats);\n    diagnostic.queries[26]=glGetError()==GL_NO_ERROR?1:2;\n    require_check(90,diagnostic.queries[26]==1);"],["    const GLchar *reloadedFs=\"#version 300 es\\nprecision highp float;uniform vec4 tint;out vec4 firstColor;void main(){firstColor=tint;}\";\n    GLuint reloadedFrag=shader(&s,GL_FRAGMENT_SHADER,reloadedFs);mark(&s,23);\n    GLuint reloadedProgram=link_program(&s,vert,reloadedFrag);mark(&s,24);\n","    GLint capacity=-1;glGetProgramiv(program,GL_PROGRAM_BINARY_LENGTH,&capacity);\n    diagnostic.queries[30]=capacity<=0?1:capacity<=MAX_BINARY_BYTES?2:3;\n    diagnostic.queries[31]=glGetError()==GL_NO_ERROR?1:2;\n    require_check(91,diagnostic.queries[30]==2&&diagnostic.queries[31]==1);\n    GLuint reloadedProgram=glCreateProgram();gl_ok();require_check(92,reloadedProgram!=0&&reloadedProgram!=program&&glIsProgram(reloadedProgram));gl_ok();\n    void *binary=calloc(1,(size_t)capacity);\n    diagnostic.queries[32]=binary==NULL?1:2;\n    require_check(93,binary!=NULL);\n    GLsizei returned=-1;GLenum format=0;\n    glGetProgramBinary(program,capacity,&returned,&format,binary);\n    diagnostic.queries[35]=glGetError()==GL_NO_ERROR?1:2;\n    diagnostic.queries[33]=returned<=0?1:returned<=capacity?2:3;\n    int listed=0;for(int i=0;i<formatCount;i++)listed|=(format==(GLenum)formats[i]);\n    diagnostic.queries[34]=listed?2:1;\n    int retrieved=diagnostic.queries[33]==2&&diagnostic.queries[34]==2&&diagnostic.queries[35]==1;\n    if(!retrieved){free(binary);binary=NULL;}\n    require_check(94,retrieved&&binary!=NULL);\n    glProgramBinary(reloadedProgram,format,binary,returned);\n    diagnostic.queries[36]=glGetError()==GL_NO_ERROR?1:2;\n    free(binary);binary=NULL;mark(&s,23);\n    require_check(95,diagnostic.queries[36]==1);\n    GLint loaded=-1;glGetProgramiv(reloadedProgram,GL_LINK_STATUS,&loaded);\n    diagnostic.queries[37]=loaded==GL_TRUE?2:loaded==GL_FALSE?1:3;\n    diagnostic.queries[38]=glGetError()==GL_NO_ERROR?1:2;\n    require_check(96,diagnostic.queries[37]==2&&diagnostic.queries[38]==1);\n    GLint attached=-1;glGetProgramiv(reloadedProgram,GL_ATTACHED_SHADERS,&attached);\n    diagnostic.queries[39]=attached==0?2:attached>0?1:3;\n    diagnostic.queries[40]=glGetError()==GL_NO_ERROR?1:2;\n    require_check(97,diagnostic.queries[39]==2&&diagnostic.queries[40]==1);\n    ++s.v[F_LINKED_PROGRAMS];mark(&s,24);\n"],["&&reloadedProgram!=program&&reloadedFrag!=frag","&&reloadedProgram!=program"],["glDeleteShader(frag);glDeleteShader(reloadedFrag);","glDeleteShader(frag);"],["&&!glIsProgram(reloadedProgram)&&!glIsShader(reloadedFrag)","&&!glIsProgram(reloadedProgram)"],["s.v[F_GL_OBJECTS_DELETED]=10;","s.v[F_GL_OBJECTS_DELETED]=9;"],["Java_org_blacklab_x86fragmentlayoutcomparison_ArmTextureLayersProbe_observe","Java_org_blacklab_x86programbinaryreload_ArmTextureLayersProbe_observe"]]
    for old,new in replacements:
        assert expected_source.count(old)==1
        expected_source=expected_source.replace(old,new,1)
    counter=iter(range(1,MAX_CHECK_SITE+1))
    expected_source=re.sub(r"\brequire_check\(\d+,",lambda m:"require_check("+str(next(counter))+",",expected_source)
    assert next(counter,None) is None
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
    def source_guard(s):
        return (s==expected_source and enum_identifiers_distinct(s) and source_checks(s)==source_map["checks"]
            and s.count("link_program(&s,")==1 and s.count("glProgramBinary(reloadedProgram,format,binary,returned);")==1 and "gl_VertexID" not in s and "eglGetProcAddress" not in s)
    assert source_guard(source)
    assert [x["id"] for x in source_map["checks"]]==list(range(1,MAX_CHECK_SITE+1))
    for x in source_map["checks"]:
        marker="require_check("+str(x["id"])+","
        mutant=source.replace(marker,"require_check(999,",1);assert not source_guard(mutant);rejected+=1
    for old,new in (("GL_NUM_PROGRAM_BINARY_FORMATS","GL_NUM_EXTENSIONS"),("formatCount<=MAX_BINARY_FORMATS","formatCount>MAX_BINARY_FORMATS"),("GL_PROGRAM_BINARY_RETRIEVABLE_HINT,GL_TRUE","GL_PROGRAM_BINARY_RETRIEVABLE_HINT,GL_FALSE"),("capacity<=MAX_BINARY_BYTES","capacity>MAX_BINARY_BYTES"),("returned<=capacity","returned>capacity"),("listed?2:1","listed?1:2"),("glProgramBinary(reloadedProgram,format,binary,returned);","glProgramBinary(program,format,binary,returned);"),("free(binary);binary=NULL;mark(&s,23);","mark(&s,23);"),("reloadedProgram,\"firstColor\",2,20","program,\"firstColor\",2,20"),("reloadedProgram,reloadedUniform,updated","program,uniform,updated"),("F_RELOADED_READ_3_HASH]=read_target(&s,1,guard","F_RELOADED_READ_3_HASH]=read_target(&s,0,guard"),("get_int(GL_MINOR_VERSION)==0","get_int(GL_MINOR_VERSION)>=0")):
        mutant=source.replace(old,new,1);assert mutant!=source and not source_guard(mutant);rejected+=1
    assert source.count("shader(&s,")==2 and source.count("glLinkProgram(p);")==1
    assert source_map["capabilitySites"]==CAP_SITES and source_map["capabilityFields"]==QUERY_FIELDS[24:] and source_map["capabilityMax"]==CAP_MAX and source_map["capabilityAdmittedValues"]==CAP_GOOD
    assert source_map["nativeFields"]==list(NATIVE) and source_map["expectedNativeValues"]==EXPECTED
    assert source_map["expectedColors"]==colors*2 and source_map["hashes"]==hashes*2 and source_map["queryFields"]==QUERY_FIELDS
    assert source_map["explicitSites"]==EXPLICIT_SITES and source_map["reloadedSites"]==RELOADED_SITES and source_map["minorSite"]==MINOR_SITE
    observed=accepted=fragment_exact=0
    for offset in (0,6):
        for locations in product(range(1,5),repeat=6):
            x=deepcopy(good)
            for k,loc in zip(QUERY_PREFIXES[offset:offset+6],locations):x["outputQueries"][k+"LocationCategory"]=loc
            should_pass=locations[0] in (2,3,4) and locations[1:4]==(1,3,1)
            assert full_pass(x,-1)==should_pass
            if should_pass:
                assert full_pass(*parse_result(output(x)))
                assert group_match(x["outputQueries"],offset+4)==(locations[4:]==(2,1))
            observed+=1;accepted+=int(should_pass);fragment_exact+=int(should_pass and locations[4:]==(2,1))
    assert (observed,accepted,fragment_exact)==(8192,96,6)
    for a,b in product(range(1,5),repeat=2):
        x=deepcopy(good);q=x["outputQueries"];q["fragmentActiveLocationCategory"]=a;q["reloadedFragmentActiveLocationCategory"]=b
        assert full_pass(*parse_result(output(x))) and fragment_categories_agree(q)==(a==b)
    early={k:0 for k in QUERY_FIELDS}
    def partial(groups,source_queries=False,reloaded_queries=False):
        q=deepcopy(early)
        for k in QUERY_FIELDS[:12] if source_queries else ():q[k]=good["outputQueries"][k]
        for k in QUERY_FIELDS[12:24] if reloaded_queries else ():q[k]=good["outputQueries"][k]
        for k in QUERY_FIELDS[24:24+groups]:q[k]=good["outputQueries"][k]
        return q
    explicit_only=partial(6,True)
    assert query_diagnostic_consistent(early,7,{"failedCheck":1},{})
    assert query_diagnostic_consistent(partial(3),12,{"failedCheck":1},{})
    assert query_diagnostic_consistent(partial(6),13,{"failedCheck":1},{})
    assert not query_diagnostic_consistent(early,15,{"failedCheck":1},{})
    assert query_diagnostic_consistent(explicit_only,21,{"failedCheck":1},{})
    assert not query_diagnostic_consistent(explicit_only,25,{"failedCheck":1},{})
    assert query_diagnostic_consistent(early,8,{"failedCheck":MINOR_SITE},{})
    for group,(start,end) in enumerate(CAP_GROUPS):
        q=partial(end,start>=6)
        key=QUERY_FIELDS[24+start]
        q[key]=1 if CAP_GOOD[start]!=1 else 2
        site=CAP_SITES[group if group<5 else group+1]
        phase=23 if group==7 else CAP_PHASES[group]
        x=deepcopy(good);x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=phase,nativeDiagnostic={"lastCompletedPhase":phase,"failedCheck":site},outputQueries=q)
        assert query_diagnostic_consistent(q,phase,x["nativeDiagnostic"],{})
        assert not full_pass(*parse_result(output(x,0)))
        assert not query_diagnostic_consistent(q,phase+1,x["nativeDiagnostic"],{})
        rejected+=1
    assert query_diagnostic_consistent(partial(8,True),22,{"failedCheck":CAP_SITES[5]},{})
    for offset,sites,phase in ((0,EXPLICIT_SITES,14),(6,RELOADED_SITES,24)):
        for site,key,bad in ((sites[1],QUERY_PREFIXES[offset+4]+"ErrorCategory",2),(sites[2],QUERY_PREFIXES[offset]+"LocationCategory",1),(sites[3],QUERY_PREFIXES[offset+2]+"LocationCategory",2),(sites[4],QUERY_PREFIXES[offset+4]+"LocationCategory",5)):
            x=deepcopy(good);x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=phase,nativeDiagnostic={"lastCompletedPhase":phase,"failedCheck":site})
            if offset==0:x["outputQueries"]=deepcopy(explicit_only)
            x["outputQueries"][key]=bad
            assert not full_pass(*parse_result(output(x,0)))
            assert not query_diagnostic_consistent(x["outputQueries"],phase+1,x["nativeDiagnostic"],{})
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for k in NATIVE:
        x=deepcopy(good);x["native"].pop(k);cases.append(x)
        x=deepcopy(good);x["native"][k]+=1;cases.append(x)
    for i in range(38):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(37):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2]);cases.append(x)
    for k in QUERY_FIELDS:
        x=deepcopy(good);x["outputQueries"].pop(k);cases.append(x)
        for bad in (-1,6,True,0):
            x=deepcopy(good);x["outputQueries"][k]=bad;cases.append(x)
    for k in QUERY_PREFIXES:
        x=deepcopy(good);x["outputQueries"][k+"ErrorCategory"]=2;cases.append(x)
        x=deepcopy(good);x["outputQueries"][k+"LocationCategory"]=5;cases.append(x)
    for offset in (0,6):
        for k,bad in ((QUERY_PREFIXES[offset],1),(QUERY_PREFIXES[offset+1],2),(QUERY_PREFIXES[offset+2],2),(QUERY_PREFIXES[offset+3],2)):
            x=deepcopy(good);x["outputQueries"][k+"LocationCategory"]=bad;cases.append(x)
    for value in (None,early,explicit_only,{**good["outputQueries"],"rawLocation":7},{**good["outputQueries"],"rawGlName":7}):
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
    status=classify_instrumentation(checkpoints(range(42))+output(good))
    assert status["checkpointSequenceValid"] and status["checkpointCount"]==42 and status["lastNativePhase"]==38 and diagnostic_consistent(good,status)
    for seq in ([1],[0,2],[0,0],list(range(43))):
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
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,"queryCategoryCombinationsChecked":observed,"validControlCombinations":accepted,"fragmentExactWithOtherCaseFixed":fragment_exact,"batch110SourcePinned":True,"binaryFormatLengthAndLoadedLinkStatusRequired":True,"bothProgramsIndependentQueriesAndPixelsRequired":True,"fragmentCategoryAgreementSeparateFromExactLocation":True,"partialNotPromoted":True}))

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
    lib=root/"libblackx86programbinaryreload.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/x86_64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackx86programbinaryreload.so",
           HERE/"arm_texture_layers_probe.c","-lEGL","-lGLESv3","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,62),
         "jni_shared_elf_identity")
    dynamic=w.run([compiler.parent/"llvm-readelf","-d",lib],timeout=30).stdout
    needed=re.findall(r"\(NEEDED\).*?\[([^\]]+)\]",dynamic)
    need(needed.count("libEGL.so")==1 and needed.count("libGLESv3.so")==1,"egl_gles3_dependencies_missing_or_ambiguous")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/x86_64/libblackx86programbinaryreload.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Native x86_64 Shader Interface Queries"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/x86_64/libblackx86programbinaryreload.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":62,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,"eglGles3DependenciesVerified":True,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_native_x86_64_program_binary_reload",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "nativeEs3PbufferContextVerified":False,"nativeArrayLayerStorageVerified":False,"nativeLayerAttachmentSwitchingVerified":False,"nativeSelectiveLayerUpdateVerified":False,"nativeArraySamplerPixelsVerified":False,"nativeTextureLayerRetirementVerified":False,"programBinaryResourceRetirementVerified":False,
            "nativeWindowPresentationVerified":False,"physicalGpuVerified":False,"crossContextSharingVerified":False,"arbitraryVertexFormatsVerified":False,"arrayMipmappingVerified":False,"arrayFilteringVerified":False,"textureLayerPerformanceVerified":False,"generalEs3CompatibilityVerified":False,
            "gameTextureLayerPathTested":False,"rawGlNamesRetained":False,"rawPixelBytesRetained":False,
            "appResultObserved":False,"probeCompleted":False,"translationAdvertisementVerified":False,
            "instrumentationDiagnosticEnabled":True,"rawInstrumentationOutputRetained":False,
            "arm64InstallAttempted":False,"installedArm64AbiSelected":False,"translatedArm64ProgramBinaryReloadBehaviorVerified":False,"nativeX86GuestAdmissionVerified":False,"x86InstallAttempted":False,"installedX86AbiSelected":False,"nativeX86UniformDrivenOutputBehaviorVerified":False,"nativeX86ProgramBinaryReloadVerified":False,"uniformUpdateAndDisabledTargetPixelsVerified":False,"batch75AcceptanceRemainsFalse":True,"batch93ExactAcceptanceRemainsFalse":True,"batch94ExplicitLodAcceptanceUnchanged":True,"batch95GeneratedLodAcceptanceUnchanged":True,"batch96LinearAcceptanceUnchanged":True,"batch97TrilinearAcceptanceUnchanged":True,"batch98ReloadedLodAcceptanceUnchanged":True,"batch99SamplerOverrideAcceptanceUnchanged":True,"batch100MultiUnitSamplerAcceptanceUnchanged":True,"batch101BoundSubimageAcceptanceUnchanged":True,"batch102BaSubimageAcceptanceUnchanged":True,"batch103ExactAcceptanceRemainsFalse":True,"batch104MrtBehaviorAcceptanceUnchanged":True,"batch105ConstantOutputBehaviorAcceptanceUnchanged":True,"batch105QueryMismatchAcceptanceUnchanged":True,"batch106NativeX86ComparisonAcceptanceUnchanged":True,"batch107CallRouteComparisonAcceptanceUnchanged":True,"uniformQueriesMatch":None,"attributeQueriesMatch":None,"fragmentQueriesMatchDeclaredAndAbsent":None,"allSixQueriesObserved":False,"allSixQueriesNoError":None,"batch108ShaderInterfaceComparisonAcceptanceUnchanged":True,"batch109Gles31CapabilityAcceptanceRemainsFalse":True,"batch110FragmentLayoutComparisonAcceptanceUnchanged":True,"batch111FragmentQueryTimingAcceptanceUnchanged":True,"programBinaryFormatCapabilityAdmitted":None,"programBinaryReloadLinkAdmitted":None,"rawProgramBinaryRetained":False,"reloadedSixQueriesObserved":False,"reloadedSixQueriesNoError":None,"reloadedUniformQueriesMatch":None,"reloadedAttributeQueriesMatch":None,"reloadedFragmentQueriesMatchDeclaredAndAbsent":None,"explicitAndReloadedFragmentLocationCategoriesAgree":None,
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
                stage="native_program_binary_instrumentation"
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
                report["reloadedSixQueriesObserved"]=valid_queries(q) and q[QUERY_FIELDS[12]]!=0
                if report["reloadedSixQueriesObserved"]:
                    report["reloadedSixQueriesNoError"]=no_query_errors(q,6)
                report["reloadedUniformQueriesMatch"]=group_match(q,6)
                report["reloadedAttributeQueriesMatch"]=group_match(q,8)
                report["reloadedFragmentQueriesMatchDeclaredAndAbsent"]=group_match(q,10)
                report["explicitAndReloadedFragmentLocationCategoriesAgree"]=fragment_categories_agree(q)
                if valid_queries(q):
                    a=cap_values(q)
                    if a[0]!=0:report["programBinaryFormatCapabilityAdmitted"]=a[:3]==CAP_GOOD[:3]
                    if a[12]!=0:report["programBinaryReloadLinkAdmitted"]=a[12:]==CAP_GOOD[12:]
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["checkpointReportConsistent"]=diagnostic_consistent(app,report["instrumentationStatus"])
                need(report["checkpointReportConsistent"],"checkpoint_report_mismatch")
                if app["nativeDiagnostic"] is not None and app["nativeDiagnostic"]["failedCheck"] in CAP_SITES:
                    need(False,"program_binary_capability_or_reload_not_admitted")
                need(full_pass(app,code),"native_program_binary_oracle_failed")
                need(report["instrumentationStatus"]["checkpointCount"]==42,"complete_checkpoint_sequence_required")
                report["nativeEs3PbufferContextVerified"]=True
                report["programBinaryResourceRetirementVerified"]=True
                report["probeCompleted"]=True
                report["nativeX86UniformDrivenOutputBehaviorVerified"]=True
                report["nativeX86ProgramBinaryReloadVerified"]=True
                report["uniformUpdateAndDisabledTargetPixelsVerified"]=True
                report["outcome"]="x86_64_app_program_binary_reload_and_uniform_pixels_native_guest_verified"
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
