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
PACKAGE="org.blacklab.x86programoutputresources"
COMPONENT=PACKAGE+"/.ArmTextureLayersProbe"
FLAGS=("identityVerified","libraryLoaded","javaCallerRetained")
FIELDS=set(FLAGS)|{"outcome","native","trace","lastCompletedPhase","nativeDiagnostic","outputQueries"}
QUERY_FIELDS=["uniformActiveLocationCategory","uniformActiveErrorCategory","uniformAbsentLocationCategory","uniformAbsentErrorCategory","attributeActiveLocationCategory","attributeActiveErrorCategory","attributeAbsentLocationCategory","attributeAbsentErrorCategory","fragmentActiveLocationCategory","fragmentActiveErrorCategory","fragmentAbsentLocationCategory","fragmentAbsentErrorCategory","minorVersionCategory","minorVersionErrorCategory","interfaceProcAvailabilityCategory","interfaceProcEglErrorCategory","nameProcAvailabilityCategory","nameProcEglErrorCategory","propertiesProcAvailabilityCategory","propertiesProcEglErrorCategory","indexProcAvailabilityCategory","indexProcEglErrorCategory","locationProcAvailabilityCategory","locationProcEglErrorCategory","activeResourceCountCategory","activeResourceCountErrorCategory","activeResourceIndexCategory","activeResourceIndexErrorCategory","absentResourceIndexCategory","absentResourceIndexErrorCategory","activeResourceLocationCategory","activeResourceLocationErrorCategory","absentResourceLocationCategory","absentResourceLocationErrorCategory","enumeratedNameCategory","enumeratedNameErrorCategory","propertyWrittenCountCategory","propertyTypeCategory","propertyArraySizeCategory","propertyLocationCategory","propertyNameLengthCategory","propertyErrorCategory"]
QUERY_MAX=[5,2,5,2,5,2,5,2,5,2,5,2,5,2,2,2,2,2,2,2,2,2,2,2,5,2,3,2,3,2,5,2,5,2,3,2,2,2,2,5,2,2]
QUERY_PREFIXES=["uniformActive","uniformAbsent","attributeActive","attributeAbsent","fragmentActive","fragmentAbsent"]
MAX_CHECK_SITE=64
DIAGNOSTIC_FIELDS={"lastCompletedPhase","failedCheck"}
NATIVE=tuple(["machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","mrtLimitsAdmitted","framebufferCreated","targetTexturesCreated","targetRoutingChecks","rasterStateVerified","compiledShaders","linkedPrograms","vertexArrayCreated","queryAttempts","queryNoErrorCount","initialDraws","updatedDraws","targetClears","readbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","totalByteComparisons","disabledTargetBytes","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","uniformWrites","uniformReadbackMatches","vertexBufferCreated","vertexAttributeVerified","eventCount"])
EXPECTED=[62,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,9,1,2,1,1,6,6,1,1,4,4,256,2220020165,256,1946587589,256,2373505477,256,1946587589,1024,512,1,8,1,1,1,1,1,1,2,2,1,2,28]
TRACE=list(range(1,29))
QUERY_ERROR_SITE=44
UNIFORM_CONTROL_SITE=45
ATTRIBUTE_CONTROL_SITE=46
FRAGMENT_RANGE_SITE=47
QUERY_CONTEXT_SITE=43
MINOR_SITE=36
PROC_SITE=37
RESOURCE_CONTEXT_SITE=48
RESOURCE_ERROR_SITE=49
RESOURCE_RANGE_SITE=50
def qvalues(q):return [q[k] for k in QUERY_FIELDS]

def valid_queries(q):
    if type(q) is not dict or set(q)!=set(QUERY_FIELDS):return False
    if not all(n.integer(q[k],0,m) for k,m in zip(QUERY_FIELDS,QUERY_MAX)):return False
    a=qvalues(q)
    if any((a[i]!=0)!=(a[0]!=0) for i in range(12)):return False
    if (a[12]==0)!=(a[13]==0):return False
    if any((a[i]!=0)!=(a[14]!=0) for i in range(14,24)):return False
    if a[14] and not (a[12] in (3,4) and a[13]==1):return False
    if a[0] and not capability_ready(q):return False
    if any((a[i]!=0)!=(a[24]!=0) for i in range(24,34)):return False
    if a[24] and not a[0]:return False
    enumerated=a[24]==3 and a[25]==1
    if any((a[i]!=0)!=enumerated for i in range(34,42)):return False
    return True

def capability_ready(q):
    a=qvalues(q)
    return a[12] in (3,4) and a[13]==1 and a[14:24]==[2,1]*5

def resource_no_errors(q):
    if not valid_queries(q):return False
    a=qvalues(q)
    return a[24]!=0 and all(a[i]==1 for i in range(25,34,2)) and (a[24]!=3 or (a[35]==1 and a[41]==1))

def resource_range(q):
    if not valid_queries(q):return False
    a=qvalues(q)
    return a[24] in (2,3,4) and a[30] in (1,2,3,4) and a[32] in (1,2,3,4)

def resource_match(q):
    if not resource_no_errors(q) or not resource_range(q):return None
    a=qvalues(q)
    return a[24:34]==[3,1,2,1,1,1,2,1,1,1] and a[34:42]==[1,1,1,1,1,2,1,1]

def enumeration_match(q):
    if not valid_queries(q) or q["activeResourceCountErrorCategory"]!=1:return None
    a=qvalues(q)
    if a[24]!=3:return False
    if a[35]!=1 or a[41]!=1:return None
    return a[34:42]==[1,1,1,1,1,2,1,1]

def resource_index_match(q):
    if not valid_queries(q) or q["activeResourceIndexErrorCategory"]!=1 or q["absentResourceIndexErrorCategory"]!=1:return None
    return q["activeResourceIndexCategory"]==2 and q["absentResourceIndexCategory"]==1

def resource_location_match(q):
    if not valid_queries(q) or q["activeResourceLocationErrorCategory"]!=1 or q["absentResourceLocationErrorCategory"]!=1:return None
    return q["activeResourceLocationCategory"]==2 and q["absentResourceLocationCategory"]==1

def location_category_agreement(q):
    if not valid_queries(q) or any(q[k]!=1 for k in ("fragmentActiveErrorCategory","fragmentAbsentErrorCategory","activeResourceLocationErrorCategory","absentResourceLocationErrorCategory")):return None
    return [q["fragmentActiveLocationCategory"],q["fragmentAbsentLocationCategory"]]==[q["activeResourceLocationCategory"],q["absentResourceLocationCategory"]]

def group_match(q,start):
    if not valid_queries(q) or any(q[k+"ErrorCategory"]!=1 for k in QUERY_PREFIXES[start:start+2]):return None
    a,b=[q[k+"LocationCategory"] for k in QUERY_PREFIXES[start:start+2]]
    return (a in (2,3,4) if start==0 else a==3 if start==2 else a==2) and b==1

def no_query_errors(q):
    return valid_queries(q) and all(q[k+"ErrorCategory"]==1 for k in QUERY_PREFIXES)

def fragment_range(q):
    return valid_queries(q) and all(q[k+"LocationCategory"] in (1,2,3,4) for k in QUERY_PREFIXES[4:])

def legacy_controls(q):
    return no_query_errors(q) and group_match(q,0) is True and group_match(q,2) is True and fragment_range(q)

def complete_queries(q):
    return legacy_controls(q) and capability_ready(q) and resource_no_errors(q) and resource_range(q)

def query_diagnostic_consistent(q,phase,diag,native):
    if q is None:return diag is None and not native and phase<8
    if not valid_queries(q):return False
    a=qvalues(q);observed=a[0]!=0;resources=a[24]!=0
    if (a[12] and phase<8) or (observed and phase<14):return False
    if phase>=9 and not capability_ready(q):return False
    if resources and (phase<14 or not legacy_controls(q)):return False
    if phase>=15 and not complete_queries(q):return False
    if native and not complete_queries(q):return False
    if diag is not None:
        site=diag["failedCheck"]
        if site==MINOR_SITE:return phase==8 and a[12]!=0 and not (a[12] in (3,4) and a[13]==1) and a[14]==0
        if site==PROC_SITE:return phase==8 and a[14]!=0 and not capability_ready(q)
        if site==QUERY_CONTEXT_SITE:return phase==14 and not observed
        if site==QUERY_ERROR_SITE:return phase==14 and observed and not no_query_errors(q) and not resources
        if site==UNIFORM_CONTROL_SITE:return phase==14 and no_query_errors(q) and group_match(q,0) is False and not resources
        if site==ATTRIBUTE_CONTROL_SITE:return phase==14 and no_query_errors(q) and group_match(q,0) is True and group_match(q,2) is False and not resources
        if site==FRAGMENT_RANGE_SITE:return phase==14 and no_query_errors(q) and group_match(q,0) is True and group_match(q,2) is True and not fragment_range(q) and not resources
        if site==RESOURCE_CONTEXT_SITE:return phase==14 and legacy_controls(q) and not resources
        if site==RESOURCE_ERROR_SITE:return phase==14 and resources and not resource_no_errors(q)
        if site==RESOURCE_RANGE_SITE:return phase==14 and resource_no_errors(q) and not resource_range(q)
        if phase==14 and observed:return site==3 and legacy_controls(q) and not resources
    return True

def validate(r):
    need(type(r) is dict and set(r)==FIELDS and all(type(r[k]) is bool for k in FLAGS),"app_shape")
    need(r["outcome"] in ("pass","incomplete"),"app_category")
    tr=r["trace"];need(type(tr) is list and len(tr)<=28 and all(n.integer(v,1,28) for v in tr),"trace_shape")
    native=r["native"];need(type(native) is dict and set(native)<=set(NATIVE)
        and all(n.integer(v,0,0xffffffff) for v in native.values()),"native_shape")
    phase=r["lastCompletedPhase"];diag=r["nativeDiagnostic"]
    need(n.integer(phase,-1,28),"last_native_phase_shape")
    if diag is not None:
        need(type(diag) is dict and set(diag)==DIAGNOSTIC_FIELDS
             and n.integer(diag["lastCompletedPhase"],0,28) and diag["lastCompletedPhase"]==phase
             and n.integer(diag["failedCheck"],1,MAX_CHECK_SITE)
             and r["outcome"]=="incomplete" and not native and not tr
             and all(r[k] is True for k in FLAGS),"native_diagnostic_shape")
    need(query_diagnostic_consistent(r["outputQueries"],phase,diag,native),"interface_query_shape_or_phase")
    return r

def full_pass(r,code):
    v=r["native"]
    return (code==-1 and r["outcome"]=="pass" and all(r[k] is True for k in FLAGS) and r["trace"]==TRACE
        and set(v)==set(NATIVE) and [v[k] for k in NATIVE]==EXPECTED
        and r["lastCompletedPhase"]==28 and r["nativeDiagnostic"] is None and complete_queries(r["outputQueries"]))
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
    valid=len(markers)<=32 and own_codes==len(markers)
    for i in markers[:32]:
        match=re.fullmatch(r"INSTRUMENTATION_STATUS: blacklabCheckpoint=(0|[1-9][0-9]?)",lines[i])
        if (not match or i+1>=len(lines) or lines[i+1]!="INSTRUMENTATION_STATUS_CODE: 100"
                or int(match.group(1))!=len(checkpoints) or int(match.group(1))>31):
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
    good={**{k:True for k in FLAGS},"outcome":"pass","trace":TRACE.copy(),"native":dict(zip(NATIVE,EXPECTED)),"lastCompletedPhase":28,"nativeDiagnostic":None,"outputQueries":{"uniformActiveLocationCategory":2,"uniformActiveErrorCategory":1,"uniformAbsentLocationCategory":1,"uniformAbsentErrorCategory":1,"attributeActiveLocationCategory":3,"attributeActiveErrorCategory":1,"attributeAbsentLocationCategory":1,"attributeAbsentErrorCategory":1,"fragmentActiveLocationCategory":2,"fragmentActiveErrorCategory":1,"fragmentAbsentLocationCategory":1,"fragmentAbsentErrorCategory":1,"minorVersionCategory":4,"minorVersionErrorCategory":1,"interfaceProcAvailabilityCategory":2,"interfaceProcEglErrorCategory":1,"nameProcAvailabilityCategory":2,"nameProcEglErrorCategory":1,"propertiesProcAvailabilityCategory":2,"propertiesProcEglErrorCategory":1,"indexProcAvailabilityCategory":2,"indexProcEglErrorCategory":1,"locationProcAvailabilityCategory":2,"locationProcEglErrorCategory":1,"activeResourceCountCategory":3,"activeResourceCountErrorCategory":1,"activeResourceIndexCategory":2,"activeResourceIndexErrorCategory":1,"absentResourceIndexCategory":1,"absentResourceIndexErrorCategory":1,"activeResourceLocationCategory":2,"activeResourceLocationErrorCategory":1,"absentResourceLocationCategory":1,"absentResourceLocationErrorCategory":1,"enumeratedNameCategory":1,"enumeratedNameErrorCategory":1,"propertyWrittenCountCategory":1,"propertyTypeCategory":1,"propertyArraySizeCategory":1,"propertyLocationCategory":2,"propertyNameLengthCategory":1,"propertyErrorCategory":1}}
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
    colors=[[32,96,160,224],[8,40,72,104],[48,112,176,208],[8,40,72,104]]
    def fnv(data):
        h=2166136261
        for b in data:h=((h^b)*16777619)&0xffffffff
        return h
    images=[bytes(color)*64 for color in colors];v=good["native"]
    assert images[1]==images[3] and all(a!=b for a,b in zip(images[0],images[2]))
    assert [fnv(img) for img in images]==[v[f"read{i}Hash"] for i in range(4)]
    assert all(v[f"read{i}Matches"]==256 for i in range(4)) and v["totalByteComparisons"]==1024 and v["disabledTargetBytes"]==512
    assert v["compiledShaders"]==2 and v["linkedPrograms"]==1 and v["initialDraws"]==v["updatedDraws"]==1
    assert v["readbacks"]==v["targetClears"]==4 and v["queryAttempts"]==v["queryNoErrorCount"]==6
    assert v["uniformWrites"]==v["uniformReadbackMatches"]==v["vertexAttributeVerified"]==2 and v["vertexBufferCreated"]==1 and v["targetRoutingChecks"]==9 and v["glObjectsDeleted"]==8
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
    critical=["layout(location=1) in vec2 position;void main(){gl_Position=vec4(position,0.0,1.0);}","uniform vec4 tint;layout(location=0) out vec4 firstColor;void main(){firstColor=tint;}","GLint v=kind==0?glGetUniformLocation(program,name):kind==1?glGetAttribLocation(program,name):glGetFragDataLocation(program,name);","GLint uniform=observe_query(&s,program,\"tint\",0,0);","GLint missingUniform=observe_query(&s,program,\"missingUniform\",0,2);","GLint position=observe_query(&s,program,\"position\",1,4);","GLint missingAttribute=observe_query(&s,program,\"missingAttribute\",1,6);","(void)observe_query(&s,program,\"firstColor\",2,8);","(void)observe_query(&s,program,\"missingColor\",2,10);","diagnostic.queries[offset]=location_category(v);","diagnostic.queries[offset+1]=glGetError()==GL_NO_ERROR?1:2;","glBufferData(GL_ARRAY_BUFFER,sizeof(vertices),vertices,GL_STATIC_DRAW);","glVertexAttribPointer((GLuint)position,2,GL_FLOAT,GL_FALSE,2*sizeof(GLfloat),NULL);","glEnableVertexAttribArray((GLuint)position);","glUniform4fv(location,1,rgba);","glGetUniformfv(program,location,got);","set_uniform(&s,program,uniform,initial);","set_uniform(&s,program,uniform,updated);","draw_case(&s,fb,targets,vao,program,vbo,(GLuint)position,0);","draw_case(&s,fb,targets,vao,program,vbo,(GLuint)position,1);","glDrawArrays(GL_TRIANGLES,0,3);","read_target(&s,0,initial,F_READ_0_MATCHES);","read_target(&s,0,updated,F_READ_2_MATCHES);","read_target(&s,1,guard,F_READ_1_MATCHES);","read_target(&s,1,guard,F_READ_3_MATCHES);","const GLfloat vertices[6]={-1.0f,-1.0f,3.0f,-1.0f,-1.0f,3.0f};","const GLubyte initial[4]={32,96,160,224},guard[4]={8,40,72,104},updated[4]={48,112,176,208};","glDeleteBuffers(1,&vbo);","glDeleteProgram(program);","memcpy(values+2,diagnostic.queries,sizeof(diagnostic.queries));","memcpy(s.v+F_FIELD_COUNT+TRACE_SIZE,diagnostic.queries,sizeof(diagnostic.queries));"]
    baseline_bytes=(HERE.parent/"x86_app_shader_interface_queries"/"arm_texture_layers_probe.c").read_bytes()
    assert hashlib.sha1(b"blob "+str(len(baseline_bytes)).encode("ascii")+b"\x00"+baseline_bytes).hexdigest()=="e8317c23595d70afa3d629638d8cbeb9f3828d8a"
    baseline=baseline_bytes.decode("utf-8")
    replacements=[["/* Batch108: active/absent uniform, vertex attribute and fragment output queries in one linked program. */","/* Batch109: same-program legacy fragment output versus GLES 3.1 resource interface observations. */"],["#include <GLES3/gl3.h>","#include <GLES3/gl31.h>"],["QUERY_FIELDS=12","QUERY_FIELDS=42"],["static void fail_check(int site)","typedef void (GL_APIENTRYP InterfaceProc)(GLuint,GLenum,GLenum,GLint *);\ntypedef void (GL_APIENTRYP NameProc)(GLuint,GLenum,GLuint,GLsizei,GLsizei *,GLchar *);\ntypedef void (GL_APIENTRYP PropertiesProc)(GLuint,GLenum,GLuint,GLsizei,const GLenum *,GLsizei,GLsizei *,GLint *);\ntypedef GLuint (GL_APIENTRYP IndexProc)(GLuint,GLenum,const GLchar *);\ntypedef GLint (GL_APIENTRYP ResourceLocationProc)(GLuint,GLenum,const GLchar *);\nstatic jlong index_category(GLuint value){return value==GL_INVALID_INDEX?1:value==0?2:3;}\nstatic void fail_check(int site)"],["    gl_ok();s.v[F_GL_MAJOR_ADMITTED]=1;mark(&s,8);","    gl_ok();s.v[F_GL_MAJOR_ADMITTED]=1;mark(&s,8);\n    GLint glMinor=-999;glGetIntegerv(GL_MINOR_VERSION,&glMinor);\n    diagnostic.queries[12]=location_category(glMinor);\n    diagnostic.queries[13]=glGetError()==GL_NO_ERROR?1:2;\n    require_check(90,diagnostic.queries[13]==1&&glMinor>=1);\n    egl_ok();\n    InterfaceProc resourceInterface=(InterfaceProc)eglGetProcAddress(\"glGetProgramInterfaceiv\");\n    diagnostic.queries[14]=resourceInterface==NULL?1:2;\n    diagnostic.queries[15]=eglGetError()==EGL_SUCCESS?1:2;\n    NameProc resourceName=(NameProc)eglGetProcAddress(\"glGetProgramResourceName\");\n    diagnostic.queries[16]=resourceName==NULL?1:2;\n    diagnostic.queries[17]=eglGetError()==EGL_SUCCESS?1:2;\n    PropertiesProc resourceProperties=(PropertiesProc)eglGetProcAddress(\"glGetProgramResourceiv\");\n    diagnostic.queries[18]=resourceProperties==NULL?1:2;\n    diagnostic.queries[19]=eglGetError()==EGL_SUCCESS?1:2;\n    IndexProc resourceIndex=(IndexProc)eglGetProcAddress(\"glGetProgramResourceIndex\");\n    diagnostic.queries[20]=resourceIndex==NULL?1:2;\n    diagnostic.queries[21]=eglGetError()==EGL_SUCCESS?1:2;\n    ResourceLocationProc resourceLocation=(ResourceLocationProc)eglGetProcAddress(\"glGetProgramResourceLocation\");\n    diagnostic.queries[22]=resourceLocation==NULL?1:2;\n    diagnostic.queries[23]=eglGetError()==EGL_SUCCESS?1:2;\n    require_check(91,resourceInterface!=NULL&&resourceName!=NULL&&resourceProperties!=NULL&&resourceIndex!=NULL&&resourceLocation!=NULL&&diagnostic.queries[15]==1&&diagnostic.queries[17]==1&&diagnostic.queries[19]==1&&diagnostic.queries[21]==1&&diagnostic.queries[23]==1);"],["    require_check(45,diagnostic.queries[8]<=4&&diagnostic.queries[10]<=4);mark(&s,15);","    require_check(45,diagnostic.queries[8]<=4&&diagnostic.queries[10]<=4);\n    require_check(92,eglGetCurrentContext()==ctx&&glIsProgram(program));gl_ok();\n    GLint outputCount=-999;\n    resourceInterface(program,GL_PROGRAM_OUTPUT,GL_ACTIVE_RESOURCES,&outputCount);\n    diagnostic.queries[24]=location_category(outputCount);\n    diagnostic.queries[25]=glGetError()==GL_NO_ERROR?1:2;\n    GLuint activeIndex=resourceIndex(program,GL_PROGRAM_OUTPUT,\"firstColor\");\n    diagnostic.queries[26]=index_category(activeIndex);\n    diagnostic.queries[27]=glGetError()==GL_NO_ERROR?1:2;\n    GLuint absentIndex=resourceIndex(program,GL_PROGRAM_OUTPUT,\"missingColor\");\n    diagnostic.queries[28]=index_category(absentIndex);\n    diagnostic.queries[29]=glGetError()==GL_NO_ERROR?1:2;\n    GLint activeLocation=resourceLocation(program,GL_PROGRAM_OUTPUT,\"firstColor\");\n    diagnostic.queries[30]=location_category(activeLocation);\n    diagnostic.queries[31]=glGetError()==GL_NO_ERROR?1:2;\n    GLint absentLocation=resourceLocation(program,GL_PROGRAM_OUTPUT,\"missingColor\");\n    diagnostic.queries[32]=location_category(absentLocation);\n    diagnostic.queries[33]=glGetError()==GL_NO_ERROR?1:2;\n    /* Enumerate index zero only when exactly one active output is reported. */\n    if(outputCount==1&&diagnostic.queries[25]==1){\n        GLchar name[32];memset(name,127,sizeof(name));GLsizei length=-1;\n        resourceName(program,GL_PROGRAM_OUTPUT,0,(GLsizei)sizeof(name),&length,name);\n        diagnostic.queries[35]=glGetError()==GL_NO_ERROR?1:2;\n        diagnostic.queries[34]=length>=0&&length<(GLsizei)sizeof(name)&&name[length]=='\\0'?(length==10&&memcmp(name,\"firstColor\",10)==0?1:2):3;\n        const GLenum props[4]={GL_TYPE,GL_ARRAY_SIZE,GL_LOCATION,GL_NAME_LENGTH};\n        GLint values[4]={-999,-999,-999,-999};GLsizei written=-1;\n        resourceProperties(program,GL_PROGRAM_OUTPUT,0,4,props,4,&written,values);\n        diagnostic.queries[41]=glGetError()==GL_NO_ERROR?1:2;\n        diagnostic.queries[36]=written==4?1:2;\n        diagnostic.queries[37]=values[0]==GL_FLOAT_VEC4?1:2;\n        diagnostic.queries[38]=values[1]==1?1:2;\n        diagnostic.queries[39]=location_category(values[2]);\n        diagnostic.queries[40]=values[3]==11?1:2;\n    }\n    require_check(93,diagnostic.queries[25]==1&&diagnostic.queries[27]==1&&diagnostic.queries[29]==1&&diagnostic.queries[31]==1&&diagnostic.queries[33]==1&&(outputCount!=1||(diagnostic.queries[35]==1&&diagnostic.queries[41]==1)));\n    require_check(94,outputCount>=0&&activeLocation>=-1&&absentLocation>=-1);mark(&s,15);"],["Java_org_blacklab_x86shaderinterfacequeries_ArmTextureLayersProbe_observe","Java_org_blacklab_x86programoutputresources_ArmTextureLayersProbe_observe"]]
    expected_source=baseline
    for old,new in replacements:
        assert expected_source.count(old)==1
        expected_source=expected_source.replace(old,new,1)
    counter=iter(range(1,MAX_CHECK_SITE+1))
    expected_source=re.sub(r"\brequire_check\(\d+,",lambda m:"require_check("+str(next(counter))+",",expected_source)
    assert next(counter,None) is None
    critical+=["eglGetProcAddress(\"glGetProgramInterfaceiv\")","eglGetProcAddress(\"glGetProgramResourceName\")","eglGetProcAddress(\"glGetProgramResourceiv\")","eglGetProcAddress(\"glGetProgramResourceIndex\")","eglGetProcAddress(\"glGetProgramResourceLocation\")","resourceInterface(program,GL_PROGRAM_OUTPUT,GL_ACTIVE_RESOURCES,&outputCount);","resourceIndex(program,GL_PROGRAM_OUTPUT,\"firstColor\")","resourceIndex(program,GL_PROGRAM_OUTPUT,\"missingColor\")","resourceLocation(program,GL_PROGRAM_OUTPUT,\"firstColor\")","resourceLocation(program,GL_PROGRAM_OUTPUT,\"missingColor\")","if(outputCount==1&&diagnostic.queries[25]==1)","resourceName(program,GL_PROGRAM_OUTPUT,0,(GLsizei)sizeof(name),&length,name);","resourceProperties(program,GL_PROGRAM_OUTPUT,0,4,props,4,&written,values);","const GLenum props[4]={GL_TYPE,GL_ARRAY_SIZE,GL_LOCATION,GL_NAME_LENGTH};"]
    def source_guard(s):
        return (s==expected_source and enum_identifiers_distinct(s) and source_checks(s)==source_map["checks"] and all(s.count(x)==1 for x in critical)
            and s.count("link_program(&s,")==1 and "gl_VertexID" not in s)
    assert source_guard(source)
    assert [x["id"] for x in source_map["checks"]]==list(range(1,MAX_CHECK_SITE+1))
    for x in critical:
        mutant=source.replace(x,"/* removed */",1);assert mutant!=source and not source_guard(mutant);rejected+=1
    for x in source_map["checks"]:
        marker="require_check("+str(x["id"])+","
        mutant=source.replace(marker,"require_check(999,",1);assert not source_guard(mutant);rejected+=1
    assert source_map["nativeFields"]==list(NATIVE) and source_map["expectedNativeValues"]==EXPECTED
    assert source_map["expectedColors"]==colors and source_map["hashes"]==[fnv(img) for img in images]
    assert source_map["queryFields"]==QUERY_FIELDS and source_map["readAttachmentSequence"]==[0,1,0,1]
    assert source_map["queryNames"]==["tint","missingUniform","position","missingAttribute","firstColor","missingColor"]
    assert source_map["querySites"]==[QUERY_CONTEXT_SITE,QUERY_ERROR_SITE,UNIFORM_CONTROL_SITE,ATTRIBUTE_CONTROL_SITE,FRAGMENT_RANGE_SITE]
    assert source_map["capabilitySites"]==[MINOR_SITE,PROC_SITE]
    assert source_map["resourceSites"]==[RESOURCE_CONTEXT_SITE,RESOURCE_ERROR_SITE,RESOURCE_RANGE_SITE]
    baseline_map_bytes=(HERE.parent/"x86_app_shader_interface_queries"/"diagnostic_sites.json").read_bytes()
    assert hashlib.sha1(b"blob "+str(len(baseline_map_bytes)).encode("ascii")+b"\x00"+baseline_map_bytes).hexdigest()=="729a1fd982d4035cc6c97257087b18c6039217a5"
    baseline_map=json.loads(baseline_map_bytes)
    assert [x["expression"] for x in source_map["checks"] if x["id"] not in source_map["capabilitySites"]+source_map["resourceSites"]]==[x["expression"] for x in baseline_map["checks"]]
    assert source_map["queryMax"]==QUERY_MAX
    observed=accepted=fragment_exact=0
    for locations in product(range(1,5),repeat=6):
        x=deepcopy(good)
        for k,loc in zip(QUERY_PREFIXES,locations):x["outputQueries"][k+"LocationCategory"]=loc
        should_pass=locations[0] in (2,3,4) and locations[1:4]==(1,3,1)
        assert full_pass(x,-1)==should_pass
        if should_pass:
            assert full_pass(*parse_result(output(x)))
            assert group_match(x["outputQueries"],4)==(locations[4:]==(2,1))
        observed+=1;accepted+=int(should_pass);fragment_exact+=int(should_pass and locations[4:]==(2,1))
    assert (observed,accepted,fragment_exact)==(4096,48,3)
    early={k:0 for k in QUERY_FIELDS}
    ready=deepcopy(early)
    for k in QUERY_FIELDS[12:24]:ready[k]=good["outputQueries"][k]
    assert query_diagnostic_consistent(early,7,{"failedCheck":1},{})
    assert query_diagnostic_consistent(ready,13,{"failedCheck":1},{})
    assert not query_diagnostic_consistent(early,13,{"failedCheck":1},{})
    for version in (1,2,5):
        q=deepcopy(early);q["minorVersionCategory"]=version;q["minorVersionErrorCategory"]=1
        assert query_diagnostic_consistent(q,8,{"failedCheck":MINOR_SITE},{})
        assert not query_diagnostic_consistent(q,9,{"failedCheck":MINOR_SITE},{})
    for k in QUERY_FIELDS[14:24]:
        q=deepcopy(ready);q[k]=1 if k.endswith("AvailabilityCategory") else 2
        assert query_diagnostic_consistent(q,8,{"failedCheck":PROC_SITE},{})
        assert not query_diagnostic_consistent(q,9,{"failedCheck":PROC_SITE},{})
    assert resource_match(good["outputQueries"]) is True and enumeration_match(good["outputQueries"]) is True
    assert resource_index_match(good["outputQueries"]) is True and resource_location_match(good["outputQueries"]) is True
    assert location_category_agreement(good["outputQueries"]) is True
    q=deepcopy(good["outputQueries"]);q["fragmentActiveLocationCategory"]=1
    assert resource_match(q) is True and location_category_agreement(q) is False
    for count in (2,4):
        x=deepcopy(good);q=x["outputQueries"];q["activeResourceCountCategory"]=count
        for k in QUERY_FIELDS[34:]:q[k]=0
        assert full_pass(*parse_result(output(x))) and resource_match(q) is False and enumeration_match(q) is False
    for k,bad in (("activeResourceIndexCategory",1),("absentResourceIndexCategory",2),("activeResourceLocationCategory",1),("absentResourceLocationCategory",2),("enumeratedNameCategory",2),("propertyTypeCategory",2),("propertyArraySizeCategory",2),("propertyLocationCategory",1),("propertyNameLengthCategory",2),("propertyWrittenCountCategory",2)):
        x=deepcopy(good);x["outputQueries"][k]=bad
        assert full_pass(*parse_result(output(x))) and resource_match(x["outputQueries"]) is False
    for k,bad,site in (("activeResourceCountErrorCategory",2,RESOURCE_ERROR_SITE),("activeResourceLocationErrorCategory",2,RESOURCE_ERROR_SITE),("propertyErrorCategory",2,RESOURCE_ERROR_SITE),("activeResourceLocationCategory",5,RESOURCE_RANGE_SITE)):
        x=deepcopy(good);q=x["outputQueries"];q[k]=bad
        if k=="activeResourceCountErrorCategory":
            for key in QUERY_FIELDS[34:]:q[key]=0
        x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=14,nativeDiagnostic={"lastCompletedPhase":14,"failedCheck":site})
        assert not full_pass(*parse_result(output(x,0)))
        assert not query_diagnostic_consistent(q,15,x["nativeDiagnostic"],{})
    assert not query_diagnostic_consistent(good["outputQueries"],13,{"failedCheck":1},{})
    assert not query_diagnostic_consistent(early,15,{"failedCheck":1},{})
    for site,key,bad in ((QUERY_ERROR_SITE,"fragmentActiveErrorCategory",2),(UNIFORM_CONTROL_SITE,"uniformActiveLocationCategory",1),(ATTRIBUTE_CONTROL_SITE,"attributeActiveLocationCategory",2),(FRAGMENT_RANGE_SITE,"fragmentActiveLocationCategory",5)):
        x=deepcopy(good);x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=14,nativeDiagnostic={"lastCompletedPhase":14,"failedCheck":site})
        x["outputQueries"][key]=bad
        for k in QUERY_FIELDS[24:]:x["outputQueries"][k]=0
        assert not full_pass(*parse_result(output(x,0)))
        assert not query_diagnostic_consistent(x["outputQueries"],15,x["nativeDiagnostic"],{})
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    for k in NATIVE:
        x=deepcopy(good);x["native"].pop(k);cases.append(x)
        x=deepcopy(good);x["native"][k]+=1;cases.append(x)
    for i in range(28):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(27):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2]);cases.append(x)
    for k in QUERY_FIELDS:
        x=deepcopy(good);x["outputQueries"].pop(k);cases.append(x)
        for bad in (-1,6,True,0):
            x=deepcopy(good);x["outputQueries"][k]=bad;cases.append(x)
    for k in QUERY_FIELDS[13:]:
        if k.endswith("ErrorCategory"):
            x=deepcopy(good);x["outputQueries"][k]=2;cases.append(x)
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
    status=classify_instrumentation(checkpoints(range(32))+output(good))
    assert status["checkpointSequenceValid"] and status["checkpointCount"]==32 and status["lastNativePhase"]==28 and diagnostic_consistent(good,status)
    for seq in ([1],[0,2],[0,0],list(range(33))):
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
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,"queryCategoryCombinationsChecked":observed,"validControlCombinations":accepted,"fragmentExactWithValidControls":fragment_exact,"sameProgramUniformUpdateAndVertexBufferRequired":True,"pixelOracleIndependentOfFragmentQueryMatch":True,"partialNotPromoted":True,"batch108RenderSourcePinned":True,"gles31AndFiveProceduresRequired":True,"resourceMatchIndependentOfPixelBehavior":True}))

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
    lib=root/"libblackx86programoutputresources.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/x86_64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackx86programoutputresources.so",
           HERE/"arm_texture_layers_probe.c","-lEGL","-lGLESv3","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,62),
         "jni_shared_elf_identity")
    dynamic=w.run([compiler.parent/"llvm-readelf","-d",lib],timeout=30).stdout
    needed=re.findall(r"\(NEEDED\).*?\[([^\]]+)\]",dynamic)
    need(needed.count("libEGL.so")==1 and needed.count("libGLESv3.so")==1,"egl_gles3_dependencies_missing_or_ambiguous")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/x86_64/libblackx86programoutputresources.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Native x86_64 Shader Interface Queries"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/x86_64/libblackx86programoutputresources.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":62,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,"eglGles3DependenciesVerified":True,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_native_x86_64_program_output_resource_comparison",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "nativeEs3PbufferContextVerified":False,"nativeArrayLayerStorageVerified":False,"nativeLayerAttachmentSwitchingVerified":False,"nativeSelectiveLayerUpdateVerified":False,"nativeArraySamplerPixelsVerified":False,"nativeTextureLayerRetirementVerified":False,"programOutputResourceRetirementVerified":False,
            "nativeWindowPresentationVerified":False,"physicalGpuVerified":False,"crossContextSharingVerified":False,"arbitraryVertexFormatsVerified":False,"arrayMipmappingVerified":False,"arrayFilteringVerified":False,"textureLayerPerformanceVerified":False,"generalEs3CompatibilityVerified":False,
            "gameTextureLayerPathTested":False,"rawGlNamesRetained":False,"rawPixelBytesRetained":False,
            "appResultObserved":False,"probeCompleted":False,"translationAdvertisementVerified":False,
            "instrumentationDiagnosticEnabled":True,"rawInstrumentationOutputRetained":False,
            "arm64InstallAttempted":False,"installedArm64AbiSelected":False,"translatedArm64ProgramOutputResourceBehaviorVerified":False,"nativeX86GuestAdmissionVerified":False,"x86InstallAttempted":False,"installedX86AbiSelected":False,"nativeX86UniformDrivenOutputBehaviorVerified":False,"nativeX86ProgramOutputResourceComparisonVerified":False,"uniformUpdateAndDisabledTargetPixelsVerified":False,"batch75AcceptanceRemainsFalse":True,"batch93ExactAcceptanceRemainsFalse":True,"batch94ExplicitLodAcceptanceUnchanged":True,"batch95GeneratedLodAcceptanceUnchanged":True,"batch96LinearAcceptanceUnchanged":True,"batch97TrilinearAcceptanceUnchanged":True,"batch98ImplicitLodAcceptanceUnchanged":True,"batch99SamplerOverrideAcceptanceUnchanged":True,"batch100MultiUnitSamplerAcceptanceUnchanged":True,"batch101BoundSubimageAcceptanceUnchanged":True,"batch102BaSubimageAcceptanceUnchanged":True,"batch103ExactAcceptanceRemainsFalse":True,"batch104MrtBehaviorAcceptanceUnchanged":True,"batch105ConstantOutputBehaviorAcceptanceUnchanged":True,"batch105QueryMismatchAcceptanceUnchanged":True,"batch106NativeX86ComparisonAcceptanceUnchanged":True,"batch107CallRouteComparisonAcceptanceUnchanged":True,"uniformQueriesMatch":None,"attributeQueriesMatch":None,"fragmentQueriesMatchDeclaredAndAbsent":None,"allSixQueriesObserved":False,"allSixQueriesNoError":None,"batch108ShaderInterfaceComparisonAcceptanceUnchanged":True,"gles31CapabilityAdmitted":None,"resourceQueriesNoError":None,"resourceEnumerationMatches":None,"resourceIndexMatches":None,"resourceLocationMatches":None,"resourceInterfaceExactMatch":None,"legacyAndResourceLocationCategoriesAgree":None,"rawProcAddressesRetained":False,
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
                stage="native_program_output_resource_instrumentation"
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
                if valid_queries(q) and q["minorVersionCategory"]!=0:
                    report["gles31CapabilityAdmitted"]=capability_ready(q)
                if valid_queries(q) and q["activeResourceCountCategory"]!=0:
                    report["resourceQueriesNoError"]=resource_no_errors(q)
                report["resourceEnumerationMatches"]=enumeration_match(q)
                report["resourceIndexMatches"]=resource_index_match(q)
                report["resourceLocationMatches"]=resource_location_match(q)
                report["resourceInterfaceExactMatch"]=resource_match(q)
                report["legacyAndResourceLocationCategoriesAgree"]=location_category_agreement(q)
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["checkpointReportConsistent"]=diagnostic_consistent(app,report["instrumentationStatus"])
                need(report["checkpointReportConsistent"],"checkpoint_report_mismatch")
                if app["nativeDiagnostic"] is not None and app["nativeDiagnostic"]["failedCheck"] in (MINOR_SITE,PROC_SITE):
                    need(False,"gles31_resource_interface_capability_not_admitted")
                need(full_pass(app,code),"native_program_output_resource_oracle_failed")
                need(report["instrumentationStatus"]["checkpointCount"]==32,"complete_checkpoint_sequence_required")
                report["nativeEs3PbufferContextVerified"]=True
                report["programOutputResourceRetirementVerified"]=True
                report["probeCompleted"]=True
                report["nativeX86UniformDrivenOutputBehaviorVerified"]=True
                report["nativeX86ProgramOutputResourceComparisonVerified"]=True
                report["uniformUpdateAndDisabledTargetPixelsVerified"]=True
                report["outcome"]="x86_64_app_program_output_resource_comparison_and_uniform_pixels_native_guest_verified"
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
