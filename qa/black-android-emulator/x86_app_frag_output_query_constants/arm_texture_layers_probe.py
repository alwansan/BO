#!/usr/bin/env python3
"""Native x86_64 comparison of Batch105 constant fragment output query/pixel diagnostic."""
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
PACKAGE="org.blacklab.x86fragoutputqueryconstants"
COMPONENT=PACKAGE+"/.ArmTextureLayersProbe"
FLAGS=("identityVerified","libraryLoaded","javaCallerRetained")
FIELDS=set(FLAGS)|{"outcome","native","trace","lastCompletedPhase","nativeDiagnostic","outputQueries"}
QUERY_FIELDS=["singleFirstLocationCategory","singleFirstErrorCategory","singleSecondAbsentLocationCategory","singleSecondAbsentErrorCategory","singleMissingLocationCategory","singleMissingErrorCategory","dualFirstLocationCategory","dualFirstErrorCategory","dualSecondLocationCategory","dualSecondErrorCategory","dualMissingLocationCategory","dualMissingErrorCategory"]
QUERY_PREFIXES=["singleFirst","singleSecondAbsent","singleMissing","dualFirst","dualSecond","dualMissing"]
EXPECTED_LOCATIONS=[2,1,1,2,3,1]
MAX_CHECK_SITE=50
DIAGNOSTIC_FIELDS={"lastCompletedPhase","failedCheck"}
NATIVE=("machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","mrtLimitsAdmitted","framebufferCreated","targetTexturesCreated","targetRoutingChecks","rasterStateVerified","compiledShaders","linkedPrograms","vertexArrayCreated","queryAttempts","queryNoErrorCount","singleDraws","dualDraws","targetClears","readbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","totalByteComparisons","singleDisabledTargetBytes","bindingsCleared","glObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","eventCount")
EXPECTED=[62,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,9,1,3,2,1,6,6,1,1,4,4,256,2220020165,256,1946587589,256,2373505477,256,3616466373,1024,256,1,9,1,1,1,1,1,1,28]
TRACE=list(range(1,29))
def valid_queries(q):
    if type(q) is not dict or set(q)!=set(QUERY_FIELDS):return False
    if not all(n.integer(q[k],0,4 if k.endswith("LocationCategory") else 2) for k in QUERY_FIELDS):return False
    attempted=[q[p+"LocationCategory"]!=0 for p in QUERY_PREFIXES]
    return (all((q[p+"LocationCategory"]==0)==(q[p+"ErrorCategory"]==0) for p in QUERY_PREFIXES)
        and attempted[:3]==[attempted[0]]*3 and attempted[3:]==[attempted[3]]*3 and (not attempted[3] or attempted[0]))

def group_complete(q,start):
    return valid_queries(q) and all(q[p+"ErrorCategory"]==1 for p in QUERY_PREFIXES[start:start+3])

def complete_queries(q):
    return group_complete(q,0) and group_complete(q,3)

def group_match(q,start):
    if not group_complete(q,start):return None
    return [q[p+"LocationCategory"] for p in QUERY_PREFIXES[start:start+3]]==EXPECTED_LOCATIONS[start:start+3]

def query_diagnostic_consistent(q,phase,diag,native):
    if q is None:return diag is None and not native and phase<15
    if not valid_queries(q):return False
    single=q["singleFirstLocationCategory"]!=0;dual=q["dualFirstLocationCategory"]!=0
    if single and phase<14 or dual and phase<19:return False
    if phase>=15 and not group_complete(q,0) or phase>=20 and not group_complete(q,3):return False
    if native and not complete_queries(q):return False
    if diag is not None:
        site=diag["failedCheck"]
        if site==38:return phase==14 and single and not group_complete(q,0) and not dual
        if site==40:return phase==19 and dual and group_complete(q,0) and not group_complete(q,3)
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
    need(query_diagnostic_consistent(r["outputQueries"],phase,diag,native),"output_query_shape_or_phase")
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

def same_render_source(baseline,candidate):
    expected=baseline
    replacements=(("/* Batch105: owned constant single and dual fragment outputs; bounded query observations. */","/* Batch106: native x86_64 comparison of Batch105 constant single and dual fragment outputs. */"),("#if !defined(__aarch64__)\n#error This probe is intentionally AArch64 only.","#if !defined(__x86_64__)\n#error This comparison is intentionally x86_64 only."),("s.v[F_MACHINE]=183;","s.v[F_MACHINE]=62;"),("Java_org_blacklab_armfragoutputqueryconstants_ArmTextureLayersProbe_observe","Java_org_blacklab_x86fragoutputqueryconstants_ArmTextureLayersProbe_observe"))
    for old,new in replacements:
        if expected.count(old)!=1:return False
        expected=expected.replace(old,new,1)
    return candidate==expected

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
    good={**{k:True for k in FLAGS},"outcome":"pass","trace":TRACE.copy(),"native":dict(zip(NATIVE,EXPECTED)),"lastCompletedPhase":28,"nativeDiagnostic":None,"outputQueries":{"singleFirstLocationCategory":2,"singleFirstErrorCategory":1,"singleSecondAbsentLocationCategory":1,"singleSecondAbsentErrorCategory":1,"singleMissingLocationCategory":1,"singleMissingErrorCategory":1,"dualFirstLocationCategory":2,"dualFirstErrorCategory":1,"dualSecondLocationCategory":3,"dualSecondErrorCategory":1,"dualMissingLocationCategory":1,"dualMissingErrorCategory":1}}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    def checkpoints(values):return "".join("INSTRUMENTATION_STATUS: blacklabCheckpoint="+str(i)+"\nINSTRUMENTATION_STATUS_CODE: 100\n" for i in values)
    assert full_pass(*parse_result(output(good)))
    # Reject cross-language acceptance drift before provisioning a guest.
    java_source=(HERE/"ArmTextureLayersProbe.java").read_text()
    def java_oracle_matches(s):
        f=re.findall(r'static final String\[\] FIELDS=\{([^{}]+)\};',s)
        e=re.findall(r'static final long\[\] EXPECTED=\{([^{}]+)\};',s)
        if len(f)!=1 or len(e)!=1:return False
        names=re.findall(r'"([A-Za-z][A-Za-z0-9]*)"',f[0])
        if ",".join('"'+k+'"' for k in names)!=re.sub(r'\s+','',f[0]) or tuple(names)!=NATIVE:return False
        tokens=[v.strip() for v in e[0].split(",")]
        if len(tokens)!=len(EXPECTED) or any(not re.fullmatch(r'(0|[1-9][0-9]*)(L)?',v) for v in tokens):return False
        values=[int(v.rstrip("L")) for v in tokens]
        return values==EXPECTED and all(v<=2147483647 or t.endswith("L") for v,t in zip(values,tokens))
    assert java_oracle_matches(java_source)
    java_mutations=(
        java_source.replace("2220020165L","399059433",1),
        java_source.replace("2220020165L","2220020165",1),
        java_source.replace('"machine","pointerBytes"','"pointerBytes","machine"',1),
        java_source.replace("EXPECTED={62,8,","EXPECTED={62,",1),
        java_source.replace("EXPECTED={62,8,","EXPECTED={62,8,8,",1),
    )
    for mutant in java_mutations:
        assert mutant!=java_source and not java_oracle_matches(mutant)
    # Independent constant-output byte oracle.
    colors=[[32,96,160,224],[8,40,72,104],[48,112,176,208],[192,64,128,16]]
    def fnv(data):
        h=2166136261
        for b in data:h=((h^b)*16777619)&0xffffffff
        return h
    images=[bytes(color)*64 for color in colors]
    v=good["native"]
    assert len(set(images))==4 and [fnv(img) for img in images]==[v[f"read{i}Hash"] for i in range(4)]
    assert all(v[f"read{i}Matches"]==256 for i in range(4)) and v["totalByteComparisons"]==1024 and v["singleDisabledTargetBytes"]==256
    assert v["singleDraws"]==v["dualDraws"]==1 and v["readbacks"]==v["targetClears"]==4 and v["queryAttempts"]==v["queryNoErrorCount"]==6 and v["targetRoutingChecks"]==9 and v["glObjectsDeleted"]==9
    source=(HERE/"arm_texture_layers_probe.c").read_text()
    baseline_path=HERE.parent/"arm_app_frag_output_query_constants"/"arm_texture_layers_probe.c"
    baseline_bytes=baseline_path.read_bytes()
    assert hashlib.sha1(b"blob "+str(len(baseline_bytes)).encode("ascii")+b"\x00"+baseline_bytes).hexdigest()=="56c83ac423cc2c08cb508453b707a614f840ef5a"
    baseline=baseline_bytes.decode("utf-8")
    assert same_render_source(baseline,source)
    comparison_mutants=(
        source.replace("s.v[F_MACHINE]=62;","s.v[F_MACHINE]=183;",1),
        source.replace("#if !defined(__x86_64__)","#if !defined(__aarch64__)",1),
        source.replace("32.0,96.0,160.0,224.0","33.0,96.0,160.0,224.0",1),
        source.replace('observe_output_query(&s,p1,"secondColor",8);','observe_output_query(&s,p1,"firstColor",8);',1),
        source.replace("glDrawBuffers(outputs,colors)","glDrawBuffers(1,colors)",1),
        source.replace("Java_org_blacklab_x86fragoutputqueryconstants_","Java_org_blacklab_armfragoutputqueryconstants_",1),
    )
    for mutant in comparison_mutants:
        assert mutant!=source and not same_render_source(baseline,mutant)
    assert enum_identifiers_distinct(source)
    assert [int(x) for x in re.findall(r"\brequire_check\((\d+),",source)]==list(range(1,MAX_CHECK_SITE+1))
    source_map=json.loads((HERE/"diagnostic_sites.json").read_text())
    baseline_map_bytes=(HERE.parent/"arm_app_frag_output_query_constants"/"diagnostic_sites.json").read_bytes()
    assert hashlib.sha1(b"blob "+str(len(baseline_map_bytes)).encode("ascii")+b"\x00"+baseline_map_bytes).hexdigest()=="a45b72ea37cc55798dd23686494a8f6df23fa1c4"
    baseline_map=json.loads(baseline_map_bytes)
    baseline_map["description"]="Batch106 native x86_64 comparison of Batch105 constant output query and independent RGBA8 pixels"
    baseline_map["expectedNativeValues"][0]=62
    baseline_map.update(comparisonBatch105SourceRevision="5e686b4be178364a2f1621d9b8461f4065b16a99",comparisonBatch105CBlob="56c83ac423cc2c08cb508453b707a614f840ef5a",libraryElfMachine=62)
    assert source_map==baseline_map
    assert [x["id"] for x in source_map["checks"]]==list(range(1,MAX_CHECK_SITE+1))
    assert source_map["expectedColors"]==colors and source_map["hashes"]==[fnv(img) for img in images] and source_map["nativeFields"]==list(NATIVE) and source_map["expectedNativeValues"]==EXPECTED
    assert source_map["drawOutputCounts"]==[1,2] and source_map["readAttachmentSequence"]==[0,1,0,1] and source_map["queryNames"]==["firstColor","secondColor","missingColor"]*2 and source_map["queryExpectedLocationCategories"]==EXPECTED_LOCATIONS
    assert source_map["queryErrorChecks"]==[38,40]
    def source_ok(s):
        return (all(t in s for t in ("glGetFragDataLocation(program,name)","diagnostic.queries[offset]=location_category(v);","diagnostic.queries[offset+1]=glGetError()==GL_NO_ERROR?1:2;","return v==-1?1:v==0?2:v==1?3:4;","memcpy(values+2,diagnostic.queries,sizeof(diagnostic.queries));","memcpy(s.v+F_FIELD_COUNT+TRACE_SIZE,diagnostic.queries,sizeof(diagnostic.queries));","memset(diagnostic.queries,0,sizeof(diagnostic.queries));","glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE)","glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+u,GL_TEXTURE_2D,targets[u],0)","get_int(GL_DRAW_BUFFER1)==(count==2?GL_COLOR_ATTACHMENT1:GL_NONE)","(GLuint)attachment_value(a,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==targets[u]","glDrawBuffers(outputs,colors)","glClearBufferfv(GL_COLOR,0,clear0)","glClearBufferfv(GL_COLOR,1,guard)","glDrawArrays(GL_TRIANGLES,0,3)","glReadBuffer(GL_COLOR_ATTACHMENT0+attachment)","get_int(GL_READ_BUFFER)==(GLint)(GL_COLOR_ATTACHMENT0+attachment)","glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,pixels)","pixels[i]==color[i%4]","glDisable(GL_DITHER);glDisable(GL_BLEND);","layout(location=0) out vec4 firstColor;void main(){firstColor=vec4(32.0,96.0,160.0,224.0)/255.0;}","layout(location=0) out vec4 firstColor;layout(location=1) out vec4 secondColor;void main(){firstColor=vec4(48.0,112.0,176.0,208.0)/255.0;secondColor=vec4(192.0,64.0,128.0,16.0)/255.0;}","const GLubyte single0[4]={32,96,160,224},singleGuard[4]={8,40,72,104},dual0[4]={48,112,176,208},dual1[4]={192,64,128,16};","draw_case(&s,fb,targets,vao,p0,1)","draw_case(&s,fb,targets,vao,p1,2)","read_target(&s,0,single0,F_READ_0_MATCHES)","read_target(&s,1,singleGuard,F_READ_1_MATCHES)","read_target(&s,0,dual0,F_READ_2_MATCHES)","read_target(&s,1,dual1,F_READ_3_MATCHES)","s.v[F_SINGLE_DISABLED_TARGET_BYTES]=s.v[F_READ_1_MATCHES];","glDeleteTextures(2,targets)","!glIsProgram(p0)&&!glIsProgram(p1)","s.v[F_TOTAL_BYTE_COMPARISONS]==1024","s.v[F_QUERY_ATTEMPTS]==6","s.v[F_QUERY_NO_ERROR_COUNT]==6","require_check(38,diagnostic.queries[1]==1&&diagnostic.queries[3]==1&&diagnostic.queries[5]==1)","require_check(40,diagnostic.queries[7]==1&&diagnostic.queries[9]==1&&diagnostic.queries[11]==1)","observe_output_query(&s,p0,\"firstColor\",0);","observe_output_query(&s,p0,\"secondColor\",2);","observe_output_query(&s,p0,\"missingColor\",4);","observe_output_query(&s,p1,\"firstColor\",6);","observe_output_query(&s,p1,\"secondColor\",8);","observe_output_query(&s,p1,\"missingColor\",10);")) and all(t not in s for t in ("GL_TEXTURE_2D_ARRAY","glTexSubImage","glTexStorage3D","textureLod(","texture(","glBindSampler(","glGetUniformLocation(","glFramebufferTextureLayer("))
            and all(s.count(t)==n for t,n in (("glGetFragDataLocation(",1),("observe_output_query(&s,",6),("glReadPixels(",1),("glDrawArrays(",1),("glClearBufferfv(",2),("read_target(&s,",4),("draw_case(&s,",2))))
    assert source_ok(source)
    for old,new in (("glGetFragDataLocation(program,name)","XlGetFragDataLocation(program,name)"),("diagnostic.queries[offset]=location_category(v);","Xiagnostic.queries[offset]=location_category(v);"),("diagnostic.queries[offset+1]=glGetError()==GL_NO_ERROR?1:2;","Xiagnostic.queries[offset+1]=glGetError()==GL_NO_ERROR?1:2;"),("return v==-1?1:v==0?2:v==1?3:4;","Xeturn v==-1?1:v==0?2:v==1?3:4;"),("memcpy(values+2,diagnostic.queries,sizeof(diagnostic.queries));","Xemcpy(values+2,diagnostic.queries,sizeof(diagnostic.queries));"),("memcpy(s.v+F_FIELD_COUNT+TRACE_SIZE,diagnostic.queries,sizeof(diagnostic.queries));","Xemcpy(s.v+F_FIELD_COUNT+TRACE_SIZE,diagnostic.queries,sizeof(diagnostic.queries));"),("memset(diagnostic.queries,0,sizeof(diagnostic.queries));","Xemset(diagnostic.queries,0,sizeof(diagnostic.queries));"),("glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE)","XlTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE)"),("glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+u,GL_TEXTURE_2D,targets[u],0)","XlFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+u,GL_TEXTURE_2D,targets[u],0)"),("get_int(GL_DRAW_BUFFER1)==(count==2?GL_COLOR_ATTACHMENT1:GL_NONE)","Xet_int(GL_DRAW_BUFFER1)==(count==2?GL_COLOR_ATTACHMENT1:GL_NONE)"),("(GLuint)attachment_value(a,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==targets[u]","(XLuint)attachment_value(a,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==targets[u]"),("glDrawBuffers(outputs,colors)","XlDrawBuffers(outputs,colors)"),("glClearBufferfv(GL_COLOR,0,clear0)","XlClearBufferfv(GL_COLOR,0,clear0)"),("glClearBufferfv(GL_COLOR,1,guard)","XlClearBufferfv(GL_COLOR,1,guard)"),("glDrawArrays(GL_TRIANGLES,0,3)","XlDrawArrays(GL_TRIANGLES,0,3)"),("glReadBuffer(GL_COLOR_ATTACHMENT0+attachment)","XlReadBuffer(GL_COLOR_ATTACHMENT0+attachment)"),("get_int(GL_READ_BUFFER)==(GLint)(GL_COLOR_ATTACHMENT0+attachment)","Xet_int(GL_READ_BUFFER)==(GLint)(GL_COLOR_ATTACHMENT0+attachment)"),("glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,pixels)","XlReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,pixels)"),("pixels[i]==color[i%4]","Xixels[i]==color[i%4]"),("glDisable(GL_DITHER);glDisable(GL_BLEND);","XlDisable(GL_DITHER);glDisable(GL_BLEND);"),("layout(location=0) out vec4 firstColor;void main(){firstColor=vec4(32.0,96.0,160.0,224.0)/255.0;}","Xayout(location=0) out vec4 firstColor;void main(){firstColor=vec4(32.0,96.0,160.0,224.0)/255.0;}"),("layout(location=0) out vec4 firstColor;layout(location=1) out vec4 secondColor;void main(){firstColor=vec4(48.0,112.0,176.0,208.0)/255.0;secondColor=vec4(192.0,64.0,128.0,16.0)/255.0;}","Xayout(location=0) out vec4 firstColor;layout(location=1) out vec4 secondColor;void main(){firstColor=vec4(48.0,112.0,176.0,208.0)/255.0;secondColor=vec4(192.0,64.0,128.0,16.0)/255.0;}"),("const GLubyte single0[4]={32,96,160,224},singleGuard[4]={8,40,72,104},dual0[4]={48,112,176,208},dual1[4]={192,64,128,16};","Xonst GLubyte single0[4]={32,96,160,224},singleGuard[4]={8,40,72,104},dual0[4]={48,112,176,208},dual1[4]={192,64,128,16};"),("draw_case(&s,fb,targets,vao,p0,1)","Xraw_case(&s,fb,targets,vao,p0,1)"),("draw_case(&s,fb,targets,vao,p1,2)","Xraw_case(&s,fb,targets,vao,p1,2)"),("read_target(&s,0,single0,F_READ_0_MATCHES)","Xead_target(&s,0,single0,F_READ_0_MATCHES)"),("read_target(&s,1,singleGuard,F_READ_1_MATCHES)","Xead_target(&s,1,singleGuard,F_READ_1_MATCHES)"),("read_target(&s,0,dual0,F_READ_2_MATCHES)","Xead_target(&s,0,dual0,F_READ_2_MATCHES)"),("read_target(&s,1,dual1,F_READ_3_MATCHES)","Xead_target(&s,1,dual1,F_READ_3_MATCHES)"),("s.v[F_SINGLE_DISABLED_TARGET_BYTES]=s.v[F_READ_1_MATCHES];","X.v[F_SINGLE_DISABLED_TARGET_BYTES]=s.v[F_READ_1_MATCHES];"),("glDeleteTextures(2,targets)","XlDeleteTextures(2,targets)"),("!glIsProgram(p0)&&!glIsProgram(p1)","!XlIsProgram(p0)&&!glIsProgram(p1)"),("s.v[F_TOTAL_BYTE_COMPARISONS]==1024","X.v[F_TOTAL_BYTE_COMPARISONS]==1024"),("s.v[F_QUERY_ATTEMPTS]==6","X.v[F_QUERY_ATTEMPTS]==6"),("s.v[F_QUERY_NO_ERROR_COUNT]==6","X.v[F_QUERY_NO_ERROR_COUNT]==6"),("require_check(38,diagnostic.queries[1]==1&&diagnostic.queries[3]==1&&diagnostic.queries[5]==1)","Xequire_check(38,diagnostic.queries[1]==1&&diagnostic.queries[3]==1&&diagnostic.queries[5]==1)"),("require_check(40,diagnostic.queries[7]==1&&diagnostic.queries[9]==1&&diagnostic.queries[11]==1)","Xequire_check(40,diagnostic.queries[7]==1&&diagnostic.queries[9]==1&&diagnostic.queries[11]==1)"),("observe_output_query(&s,p0,\"firstColor\",0);","Xbserve_output_query(&s,p0,\"firstColor\",0);"),("observe_output_query(&s,p0,\"secondColor\",2);","Xbserve_output_query(&s,p0,\"secondColor\",2);"),("observe_output_query(&s,p0,\"missingColor\",4);","Xbserve_output_query(&s,p0,\"missingColor\",4);"),("observe_output_query(&s,p1,\"firstColor\",6);","Xbserve_output_query(&s,p1,\"firstColor\",6);"),("observe_output_query(&s,p1,\"secondColor\",8);","Xbserve_output_query(&s,p1,\"secondColor\",8);"),("observe_output_query(&s,p1,\"missingColor\",10);","Xbserve_output_query(&s,p1,\"missingColor\",10);")):
        assert source.count(old)==1
        mutant=source.replace(old,new,1)
        assert mutant!=source and not source_ok(mutant)
    rejected=48+len(comparison_mutants)
    from itertools import product
    observed=0;exact=0
    for locations in product(range(1,5),repeat=6):
        x=deepcopy(good)
        for p,loc in zip(QUERY_PREFIXES,locations):x["outputQueries"][p+"LocationCategory"]=loc
        assert full_pass(*parse_result(output(x)))
        assert group_match(x["outputQueries"],0)==(list(locations[:3])==EXPECTED_LOCATIONS[:3])
        assert group_match(x["outputQueries"],3)==(list(locations[3:])==EXPECTED_LOCATIONS[3:])
        observed+=1;exact+=int(group_match(x["outputQueries"],0) and group_match(x["outputQueries"],3))
    assert observed==4096 and exact==1
    early={k:0 for k in QUERY_FIELDS}
    assert query_diagnostic_consistent(early,13,{"failedCheck":1},{})
    assert not query_diagnostic_consistent(good["outputQueries"],13,{"failedCheck":1},{})
    single=deepcopy(good["outputQueries"])
    for p in QUERY_PREFIXES[3:]:
        single[p+"LocationCategory"]=single[p+"ErrorCategory"]=0
    assert query_diagnostic_consistent(single,17,{"failedCheck":1},{})
    assert not query_diagnostic_consistent(single,20,{"failedCheck":1},{})
    for phase,site,q,p in ((14,38,single,"singleFirst"),(19,40,good["outputQueries"],"dualFirst")):
        x=deepcopy(good);x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=phase,nativeDiagnostic={"lastCompletedPhase":phase,"failedCheck":site},outputQueries=deepcopy(q))
        x["outputQueries"][p+"ErrorCategory"]=2
        assert not full_pass(*parse_result(output(x,0)))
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
        for bad in (-1,5,True,0):
            x=deepcopy(good);x["outputQueries"][k]=bad;cases.append(x)
    for p in QUERY_PREFIXES:
        x=deepcopy(good);x["outputQueries"][p+"ErrorCategory"]=2;cases.append(x)
    for value in (None,early,single,{**good["outputQueries"],"rawLocation":7}):
        x=deepcopy(good);x["outputQueries"]=value;cases.append(x)
    x=deepcopy(good);x["native"]["rawPixelBytes"]=[165];cases.append(x)
    x=deepcopy(good);x["native"]["rawGlName"]=4;cases.append(x)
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
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected,
        "constantSingleAndDualOutputOracleVerified":True,"sixQueryCategoriesAndAbsentControlsRequired":True,
        "queryCategoryCombinationsChecked":observed,"exactDeclaredAndAbsentCombinationCount":exact,
        "disabledSecondAttachmentSentinelRequired":True,"noTextureSamplingOrUploadsRequired":True,
        "javaPythonExpectedFieldsAndValuesRequired":True,"independentPixelBehaviorAndQueryMatchRequired":True,
        "boundedCheckpointClassifierVerified":True,"partialNotPromoted":True,"nativeX86GuestAndPackageAbiRequired":True,"batch105RenderSourceExactExceptArchitectureAndJniRequired":True}))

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
    lib=root/"libblackx86fragoutputqueryconstants.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/x86_64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackx86fragoutputqueryconstants.so",
           HERE/"arm_texture_layers_probe.c","-lEGL","-lGLESv3","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,62),
         "jni_shared_elf_identity")
    dynamic=w.run([compiler.parent/"llvm-readelf","-d",lib],timeout=30).stdout
    needed=re.findall(r"\(NEEDED\).*?\[([^\]]+)\]",dynamic)
    need(needed.count("libEGL.so")==1 and needed.count("libGLESv3.so")==1,"egl_gles3_dependencies_missing_or_ambiguous")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/x86_64/libblackx86fragoutputqueryconstants.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Native x86_64 Constant Fragment Outputs"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/x86_64/libblackx86fragoutputqueryconstants.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":62,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,"eglGles3DependenciesVerified":True,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_native_x86_64_constant_fragment_output_query",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "nativeEs3PbufferContextVerified":False,"nativeArrayLayerStorageVerified":False,"nativeLayerAttachmentSwitchingVerified":False,"nativeSelectiveLayerUpdateVerified":False,"nativeArraySamplerPixelsVerified":False,"nativeTextureLayerRetirementVerified":False,"constantOutputResourceRetirementVerified":False,
            "nativeWindowPresentationVerified":False,"physicalGpuVerified":False,"crossContextSharingVerified":False,"arbitraryVertexFormatsVerified":False,"arrayMipmappingVerified":False,"arrayFilteringVerified":False,"textureLayerPerformanceVerified":False,"generalEs3CompatibilityVerified":False,
            "gameTextureLayerPathTested":False,"rawGlNamesRetained":False,"rawPixelBytesRetained":False,
            "appResultObserved":False,"probeCompleted":False,"translationAdvertisementVerified":False,
            "instrumentationDiagnosticEnabled":True,"rawInstrumentationOutputRetained":False,
            "arm64InstallAttempted":False,"installedArm64AbiSelected":False,"translatedArm64ConstantFragmentOutputBehaviorVerified":False,"nativeX86GuestAdmissionVerified":False,"x86InstallAttempted":False,"installedX86AbiSelected":False,"nativeX86ConstantFragmentOutputBehaviorVerified":False,"constantSingleDualOutputPixelsVerified":False,"batch75AcceptanceRemainsFalse":True,"batch93ExactAcceptanceRemainsFalse":True,"batch94ExplicitLodAcceptanceUnchanged":True,"batch95GeneratedLodAcceptanceUnchanged":True,"batch96LinearAcceptanceUnchanged":True,"batch97TrilinearAcceptanceUnchanged":True,"batch98ImplicitLodAcceptanceUnchanged":True,"batch99SamplerOverrideAcceptanceUnchanged":True,"batch100MultiUnitSamplerAcceptanceUnchanged":True,"batch101BoundSubimageAcceptanceUnchanged":True,"batch102BaSubimageAcceptanceUnchanged":True,"batch103ExactAcceptanceRemainsFalse":True,"batch104MrtBehaviorAcceptanceUnchanged":True,"batch105ConstantOutputBehaviorAcceptanceUnchanged":True,"batch105QueryMismatchAcceptanceUnchanged":True,"singleOutputQueriesObserved":False,"dualOutputQueriesObserved":False,"singleDeclaredAndAbsentLocationsMatch":None,"dualDeclaredAndAbsentLocationsMatch":None,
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
            stage="synthetic_constant_fragment_output_build"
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
                stage="native_constant_fragment_output_instrumentation"
                result=w.adb(serial,"shell","am","instrument","-w","-r",COMPONENT,timeout=150,check=False)
                report["instrumentationTransportExitZero"]=result.returncode==0
                report["instrumentationStatus"]=classify_instrumentation(result.stdout)
                need(result.returncode==0,"instrumentation_transport_failed")
                app,code=parse_result(result.stdout)
                report["application"]=app
                q=app["outputQueries"]
                report["singleOutputQueriesObserved"]=valid_queries(q) and q["singleFirstLocationCategory"]!=0
                report["dualOutputQueriesObserved"]=valid_queries(q) and q["dualFirstLocationCategory"]!=0
                report["singleDeclaredAndAbsentLocationsMatch"]=group_match(q,0)
                report["dualDeclaredAndAbsentLocationsMatch"]=group_match(q,3)
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["checkpointReportConsistent"]=diagnostic_consistent(app,report["instrumentationStatus"])
                need(report["checkpointReportConsistent"],"checkpoint_report_mismatch")
                need(full_pass(app,code),"native_constant_fragment_output_oracle_failed")
                need(report["instrumentationStatus"]["checkpointCount"]==32,"complete_checkpoint_sequence_required")
                report["nativeEs3PbufferContextVerified"]=True
                report["constantOutputResourceRetirementVerified"]=True
                report["probeCompleted"]=True
                report["nativeX86ConstantFragmentOutputBehaviorVerified"]=True
                report["constantSingleDualOutputPixelsVerified"]=True
                report["outcome"]="x86_64_app_constant_fragment_output_pixels_and_query_observations_native_guest_verified"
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
