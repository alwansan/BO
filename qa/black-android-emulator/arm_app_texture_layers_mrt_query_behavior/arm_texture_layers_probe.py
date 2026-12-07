#!/usr/bin/env python3
"""Independent explicit-layout MRT behavior compared with bounded output-query observations."""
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
PACKAGE="org.blacklab.armtexturelayersmrtquerybehavior"
COMPONENT=PACKAGE+"/.ArmTextureLayersProbe"
FLAGS=("identityVerified","libraryLoaded","javaCallerRetained")
FIELDS=set(FLAGS)|{"outcome","native","trace","lastCompletedPhase","nativeDiagnostic","outputQueries"}
QUERY_FIELDS={"nearestLocationCategory","nearestErrorCategory","linearLocationCategory","linearErrorCategory"}
MAX_CHECK_SITE=79
DIAGNOSTIC_FIELDS={"lastCompletedPhase","failedCheck"}
NATIVE=("machine","pointerBytes","uidMatches","pidMatches","tidMatches","displayInitialized","apiBound","rgbaPbufferConfigVerified","pbufferCreated","pbufferDimensionsVerified","contextCreated","clientVersionAdmitted","currentBindingVerified","glMajorAdmitted","arrayLimitsAdmitted","arrayTexturesCreated","allocatedLayers","allocatedLevels","arrayImmutableStorageVerified","arraySamplingStateVerified","samplerObjectsCreated","samplerParameterChecks","layerUploads","uploadedBytes","patchUploads","patchUploadedBytes","patchUpdateCalls","patchRestoreCalls","patchBoundUnitChecks","framebufferNamesGenerated","targetTexturesCreated","targetAttachmentChecks","compiledShaders","linkedProgram","samplerUniformsLocated","vertexArrayCreated","samplerBindingsVerified","samplerBindingChanges","unit0BindingChanges","unit1BindingChanges","dualUnitDraws","unitBindingChecks","samplerDraws","samplerTargetClears","samplerReadbacks","read0Matches","read0Hash","read1Matches","read1Hash","read2Matches","read2Hash","read3Matches","read3Hash","read4Matches","read4Hash","read5Matches","read5Hash","read6Matches","read6Hash","returnBytesIdentical","updatedRepeatBytesIdentical","nearestPatchChangedBytes","linearPatchChangedBytes","patchOutsideBytesIdentical","otherLayerBytesIdentical","totalByteComparisons","bindingsCleared","glObjectsDeleted","samplerObjectsDeleted","glErrorsAbsent","bindingReleased","contextDestroyed","surfaceDestroyed","displayTerminated","callerRetained","eventCount")
EXPECTED=[183,8,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,1,1,1,2,16,2,584,2,72,1,1,8,1,2,15,2,1,3,1,7,2,1,1,7,22,7,14,14,512,1077896923,512,2157514523,512,794767227,512,1481753715,512,794767227,512,1077896923,512,2157514523,1024,512,36,64,412,512,3584,1,10,2,1,1,1,1,1,1,28]
TRACE=list(range(1,29))
def valid_queries(q):
    return (type(q) is dict and set(q)==QUERY_FIELDS
        and all(n.integer(q[k],0,4 if k.endswith("LocationCategory") else 2) for k in QUERY_FIELDS)
        and (q["nearestLocationCategory"]==0)==(q["nearestErrorCategory"]==0)
        and (q["linearLocationCategory"]==0)==(q["linearErrorCategory"]==0)
        and (q["nearestLocationCategory"]==0)==(q["linearLocationCategory"]==0))

def complete_queries(q):
    return valid_queries(q) and q["nearestErrorCategory"]==q["linearErrorCategory"]==1

def locations_match(q):
    if not complete_queries(q):return None
    return q["nearestLocationCategory"]==2 and q["linearLocationCategory"]==3

def query_diagnostic_consistent(q,phase,diag,native):
    if q is None:return diag is None and not native and phase<14
    if not valid_queries(q):return False
    observed=q["nearestLocationCategory"]!=0
    if observed and phase<13:return False
    if (phase>=14 or native) and not complete_queries(q):return False
    if diag is not None:
        site=diag["failedCheck"]
        if 53<=site<=60 and not observed:return False
        if site==53:return phase==13 and q["nearestErrorCategory"]==2
        if site==55:return phase==13 and q["nearestErrorCategory"]==1 and q["linearErrorCategory"]==2
        if site in (54,56):return False
        if site in (57,58,59,60) and not complete_queries(q):return False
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
    good={**{k:True for k in FLAGS},"outcome":"pass","trace":TRACE.copy(),"native":dict(zip(NATIVE,EXPECTED)),"lastCompletedPhase":28,"nativeDiagnostic":None,"outputQueries":{"nearestLocationCategory":2,"nearestErrorCategory":1,"linearLocationCategory":3,"linearErrorCategory":1}}
    def output(r,code=-1):return "INSTRUMENTATION_RESULT: reportJson="+json.dumps(r)+"\nINSTRUMENTATION_CODE: "+str(code)+"\n"
    def checkpoints(values):return "".join("INSTRUMENTATION_STATUS: blacklabCheckpoint="+str(i)+"\nINSTRUMENTATION_STATUS_CODE: 100\n" for i in values)
    assert full_pass(*parse_result(output(good)))
    # A strict location match is not a prerequisite for the distinct behavioral result.
    assert locations_match(good["outputQueries"]) is True
    for nearest in range(1,5):
        for linear in range(1,5):
            x=deepcopy(good);x["outputQueries"].update(nearestLocationCategory=nearest,linearLocationCategory=linear)
            assert full_pass(*parse_result(output(x)))
            assert locations_match(x["outputQueries"])==(nearest==2 and linear==3)
    q=good["outputQueries"]
    early={"nearestLocationCategory":0,"nearestErrorCategory":0,"linearLocationCategory":0,"linearErrorCategory":0}
    assert query_diagnostic_consistent(early,12,{"failedCheck":41},{})
    assert not query_diagnostic_consistent(q,12,{"failedCheck":41},{})
    assert not query_diagnostic_consistent(early,14,{"failedCheck":61},{})
    for site,nearest_error,linear_error in ((53,2,1),(53,2,2),(55,1,2)):
        x=deepcopy(good);x.update(outcome="incomplete",native={},trace=[],lastCompletedPhase=13,nativeDiagnostic={"lastCompletedPhase":13,"failedCheck":site})
        x["outputQueries"].update(nearestErrorCategory=nearest_error,linearErrorCategory=linear_error)
        assert not full_pass(*parse_result(output(x,0))) and locations_match(x["outputQueries"]) is None
    query_cases=[]
    for k,value in (("nearestLocationCategory",5),("linearLocationCategory",-1),("nearestErrorCategory",3),("linearErrorCategory",True),("nearestLocationCategory",0),("linearErrorCategory",0),("nearestErrorCategory",2),("linearErrorCategory",2)):
        x=deepcopy(good);x["outputQueries"][k]=value;query_cases.append(x)
    for k in QUERY_FIELDS:
        x=deepcopy(good);x["outputQueries"].pop(k);query_cases.append(x)
    x=deepcopy(good);x["outputQueries"]=None;query_cases.append(x)
    x=deepcopy(good);x["outputQueries"]["rawLocation"]=7;query_cases.append(x)
    x=deepcopy(good);x["outputQueries"]=early;query_cases.append(x)
    for x in query_cases:
        try:parse_result(output(x))
        except w.Blocked:pass
        else:raise AssertionError("invalid or incomplete output queries accepted")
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
        java_source.replace("2157514523L","399059433",1),
        java_source.replace("2157514523L","2157514523",1),
        java_source.replace('"machine","pointerBytes"','"pointerBytes","machine"',1),
        java_source.replace("EXPECTED={183,8,","EXPECTED={183,",1),
        java_source.replace("EXPECTED={183,8,","EXPECTED={183,8,8,",1),
    )
    for mutant in java_mutations:
        assert mutant!=java_source and not java_oracle_matches(mutant)
    # Independent spatial RGBA byte oracle, not raw output or driver state.
    def pixels(epoch):
        layer=epoch%2;phase=epoch//2
        def rgba(l,x,y):
            base=(16+112*l+4*x,32+112*l+4*y,48+128*l+4*x+4*y,64+48*l+4*x+8*y)
            if phase and l==0 and 2<=x<5 and 2<=y<5:
                return tuple(v+d for v,d in zip(base,(16,32,48,64)))
            return base
        def combined(x,y):
            a=rgba(layer,x,y);nx=min(x+1,7);ny=min(y+1,7)
            p,q,r,s=rgba(1-layer,x,y),rgba(1-layer,nx,y),rgba(1-layer,x,ny),rgba(1-layer,nx,ny)
            sums=[9*p[k]+3*q[k]+3*r[k]+s[k] for k in range(4)]
            assert all(v%16==0 for v in sums)
            return a,tuple(v//16 for v in sums)
        return bytes(b for output in range(2) for y in range(8) for x in range(8) for b in combined(x,y)[output])
    def fnv(data):
        h=2166136261
        for b in data:h=((h^b)*16777619)&0xffffffff
        return h
    v=good["native"];sequence=[0,1,2,3,2,0,1]
    images=[pixels(e) for e in sequence]
    assert [fnv(img) for img in images]==[v[f"read{i}Hash"] for i in range(7)]
    assert len(set(images))==4 and v["totalByteComparisons"]==7*512
    assert v["layerUploads"]==2 and v["allocatedLevels"]==1
    assert v["patchUploads"]==2 and v["patchUploadedBytes"]==2*3*3*4 and v["uploadedBytes"]==512+v["patchUploadedBytes"]
    assert v["patchUpdateCalls"]==1 and v["patchRestoreCalls"]==1 and v["patchBoundUnitChecks"]==8
    assert v["samplerBindingChanges"]==2 and v["unit0BindingChanges"]==v["unit1BindingChanges"]==1
    assert v["dualUnitDraws"]==7 and v["unitBindingChecks"]==14+8
    assert v["samplerObjectsCreated"]==2 and v["samplerParameterChecks"]==2*(1+len(sequence))==16 and v["samplerObjectsDeleted"]==2
    assert v["returnBytesIdentical"]==sum(a==b for i,j in ((0,5),(1,6)) for a,b in zip(images[i],images[j]))==1024
    assert v["updatedRepeatBytesIdentical"]==sum(a==b for a,b in zip(images[2],images[4]))==512
    assert v["nearestPatchChangedBytes"]==sum(a!=b for a,b in zip(images[0],images[2]))==36
    assert v["linearPatchChangedBytes"]==sum(a!=b for a,b in zip(images[1],images[3]))==64
    assert v["otherLayerBytesIdentical"]==sum(a==b for i,(a,b) in enumerate(zip(images[0],images[2])) if i>=256)+sum(a==b for i,(a,b) in enumerate(zip(images[1],images[3])) if i<256)==512
    assert v["patchOutsideBytesIdentical"]==512-v["nearestPatchChangedBytes"]-v["linearPatchChangedBytes"]==412
    source=(HERE/"arm_texture_layers_probe.c").read_text()
    assert enum_identifiers_distinct(source) and source.count("SIDE=8")==1
    assert not enum_identifiers_distinct(source.replace("SIDE=8","F_MACHINE=8"))
    assert [int(x) for x in re.findall(r"\brequire_check\((\d+),",source)]==list(range(1,MAX_CHECK_SITE+1))
    source_map=json.loads((HERE/"diagnostic_sites.json").read_text())
    assert [x["id"] for x in source_map["checks"]]==list(range(1,MAX_CHECK_SITE+1))
    assert source_map["priorBatch103FailedCheck"]==54 and source_map["outputQueryChecks"]==list(range(53,57))
    assert source_map["locationCategories"]=={"notAttempted":0,"minusOne":1,"zero":2,"one":3,"other":4} and source_map["errorCategories"]=={"notAttempted":0,"noError":1,"error":2}
    assert source_map["layerPhaseSequence"]==[[0,0],[1,0],[0,1],[1,1],[0,1],[0,0],[1,0]] and source_map["fixedSamplerBindings"]==[1,2] and source_map["patchBox"]==[2,2,0,3,3,1] and source_map["hashes"]==[fnv(pixels(e)) for e in sequence]
    assert source_map["observedSourceChannels"]==[0,1,2,3] and source_map["alphaBase"]==[64,48,4,8] and source_map["patchDelta"]==[16,32,48,64]
    assert source_map["pairBytes"]==512 and source_map["drawAttachmentIndices"]==[0,1] and source_map["readbackCount"]==v["samplerReadbacks"]==14 and v["samplerTargetClears"]==14 and v["targetTexturesCreated"]==2 and v["glObjectsDeleted"]==10
    assert source_map["attachmentHashes"]==[[fnv(img[:256]),fnv(img[256:])] for img in images] and all(v[f"read{i}Matches"]==512 for i in range(7))
    for before,after,field,counts in ((0,2,"nearestChangedOutputChannels",[9,9,9,9]),(1,3,"linearChangedOutputChannels",[16,16,16,16])):
        assert source_map[field]==counts==[sum(a!=b for i,(a,b) in enumerate(zip(images[before],images[after])) if i%4==k) for k in range(4)]
    def rgba_mrt_source_ok(s):
        calls=re.findall(r"draw_sample\(&s,fb\[0\],dest,source,vao,program,samplers,unit0Location,unit1Location,layerLocation,(\d+),(\d+),images\[(\d+)\],(\d+),F_READ_(\d+)_MATCHES\)",s)
        return (calls==[(str(e%2),str(e//2),str(i),str(e),str(i)) for i,e in enumerate(sequence)]
            and all(t in s for t in ("glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,2,2,0,3,3,1,GL_RGBA,GL_UNSIGNED_BYTE,patch)","const GLuint unit=restore?0:1;","texel(q,0,x+2,y+2);","if(!restore){q[0]+=16;q[1]+=32;q[2]+=48;q[3]+=64;}","phase==(s->v[F_PATCH_UPLOADS]==1)","get_int(GL_ACTIVE_TEXTURE)==(GLint)(GL_TEXTURE0+u)&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&get_int(GL_TEXTURE_BINDING_2D)==0&&(GLuint)get_int(GL_SAMPLER_BINDING)==samplers[u]&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL)==0","glBindTexture(GL_TEXTURE_2D_ARRAY,source);glBindSampler(u,samplers[u]);gl_ok();","glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+u,GL_TEXTURE_2D,dest[u],0)","glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_NEAREST);","const GLint filter=u==0?GL_NEAREST:GL_LINEAR;","images[0][i]==images[5][i]&&images[1][i]==images[6][i]","images[2][i]==images[4][i]","a==nearest&&b==linear","glDeleteSamplers(2,samplers);","glUniform1i(unit0Location,0);glUniform1i(unit1Location,1);","s.v[F_PATCH_BOUND_UNIT_CHECKS]==8","s.v[F_OTHER_LAYER_BYTES_IDENTICAL]==512","patch_layer(&s,source,samplers,0);\n    s.v[F_READ_2_HASH]","patch_layer(&s,source,samplers,1);\n    s.v[F_READ_5_HASH]","verify_sampler(s,samplers[0],GL_NEAREST);verify_sampler(s,samplers[1],GL_LINEAR);","out[3]=(GLubyte)(64+48*layer+4*x+8*y);","glDisable(GL_DITHER);glDisable(GL_BLEND);","q[0]=(GLubyte)(a[0]+16*nearest);","q[1]=(GLubyte)(a[1]+32*nearest);","q[2]=(GLubyte)(a[2]+48*nearest);","q[3]=(GLubyte)(a[3]+64*nearest);","r[0]=(GLubyte)(b[0]+dx+weight);","r[1]=(GLubyte)(b[1]+dy+2*weight);","r[2]=(GLubyte)(b[2]+dx+dy+3*weight);","r[3]=(GLubyte)(b[3]+dx+2*dy+4*weight);","layout(location=1) out vec4 linearColor;","get_int(GL_MAX_DRAW_BUFFERS)>=2&&get_int(GL_MAX_COLOR_ATTACHMENTS)>=2","source!=dest[0]&&source!=dest[1]&&dest[0]!=dest[1]","get_int(GL_DRAW_BUFFER1)==GL_COLOR_ATTACHMENT1","(GLuint)attach_value(attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==dest[u]","glDrawBuffers(2,colors)","const GLenum colors[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1}","glReadBuffer(GL_COLOR_ATTACHMENT0+u)","get_int(GL_READ_BUFFER)==(GLint)(GL_COLOR_ATTACHMENT0+u)","glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,out+u*PIXEL_BYTES)","glClearBufferfv(GL_COLOR,0,clear0)","glClearBufferfv(GL_COLOR,1,clear1)","const int nearest=attachment==0&&in_patch(x,y),linear=attachment==1&&coverage(x)>0&&coverage(y)>0;","glDeleteTextures(3,textures)","!glIsTexture(dest[0])&&!glIsTexture(dest[1])","s.v[F_SAMPLER_READBACKS]==14&&s.v[F_SAMPLER_TARGET_CLEARS]==14","s.v[F_TOTAL_BYTE_COMPARISONS]==3584","uniform highp sampler2DArray uUnit0;uniform highp sampler2DArray uUnit1;uniform int uLayer;layout(location=0) out vec4 nearestColor;layout(location=1) out vec4 linearColor;void main(){vec2 uv=(gl_FragCoord.xy+vec2(0.25))/8.0;nearestColor=textureLod(uUnit0,vec3(uv,float(uLayer)),0.0);linearColor=textureLod(uUnit1,vec3(uv,float(1-uLayer)),0.0);}","glTexStorage3D(GL_TEXTURE_2D_ARRAY,1,GL_RGBA8,SIDE,SIDE,LAYERS)","GLubyte images[7][PAIR_BYTES]","glTexStorage2D(GL_TEXTURE_2D,1,GL_RGBA8,SIDE,SIDE)","glDrawArrays(GL_TRIANGLES,0,3)","++s->v[F_SAMPLER_READBACKS];","glReadBuffer(GL_COLOR_ATTACHMENT0);gl_ok();\n    uint32_t hash","    GLint unit0Location=glGetUniformLocation(program,\"uUnit0\");\n    require_check(44,glGetError()==GL_NO_ERROR);require_check(45,unit0Location>=0);\n    GLint unit1Location=glGetUniformLocation(program,\"uUnit1\");\n    require_check(46,glGetError()==GL_NO_ERROR);require_check(47,unit1Location>=0);\n    GLint layerLocation=glGetUniformLocation(program,\"uLayer\");\n    require_check(48,glGetError()==GL_NO_ERROR);require_check(49,layerLocation>=0);\n    require_check(50,unit0Location!=unit1Location);\n    require_check(51,unit0Location!=layerLocation);\n    require_check(52,unit1Location!=layerLocation);\n    /* Observe both names before evaluating either query. Pixel behavior is a separate acceptance, not Batch103. */\n    observe_output_query(program,\"nearestColor\",0);\n    observe_output_query(program,\"linearColor\",2);\n    require_check(53,diagnostic.queries[1]==1);\n    require_check(54,diagnostic.queries[0]>=1&&diagnostic.queries[0]<=4);\n    require_check(55,diagnostic.queries[3]==1);\n    require_check(56,diagnostic.queries[2]>=1&&diagnostic.queries[2]<=4);","/* Locations: 0 not attempted, 1 minus one, 2 zero, 3 one, 4 other. Errors: 0 not attempted, 1 no error, 2 error. */\nstatic jlong location_category(GLint v){return v==-1?1:v==0?2:v==1?3:4;}\nstatic void observe_output_query(GLuint program,const GLchar *name,int offset){\n    GLint v=glGetFragDataLocation(program,name);\n    diagnostic.queries[offset]=location_category(v);\n    diagnostic.queries[offset+1]=glGetError()==GL_NO_ERROR?1:2;\n}\n","    jlong values[2+QUERY_FIELDS]={diagnostic.lastPhase,diagnostic.failedCheck};\n    memcpy(values+2,diagnostic.queries,sizeof(diagnostic.queries));\n    jlongArray result=(*env)->NewLongArray(env,2+QUERY_FIELDS);\n    if(result!=NULL)(*env)->SetLongArrayRegion(env,result,0,2+QUERY_FIELDS,values);","    memcpy(s.v+F_FIELD_COUNT+TRACE_SIZE,diagnostic.queries,sizeof(diagnostic.queries));\n    jlongArray out=(*env)->NewLongArray(env,F_FIELD_COUNT+TRACE_SIZE+QUERY_FIELDS);\n    if(out!=NULL)(*env)->SetLongArrayRegion(env,out,0,F_FIELD_COUNT+TRACE_SIZE+QUERY_FIELDS,s.v);","memset(diagnostic.queries,0,sizeof(diagnostic.queries));","jlong v[F_FIELD_COUNT+TRACE_SIZE+QUERY_FIELDS];","int lastPhase,failedCheck;jlong queries[QUERY_FIELDS];"))
            and all(s.count(t)==n for t,n in (("glFramebufferTexture2D(",1),("glTexSubImage3D(",2),("glTexParameteri(",6),("glBindSampler(",2),("glGenSamplers(",1),("glDeleteSamplers(",1),("glSamplerParameteri(",4),("textureLod(",2),("glClearBufferfv(",2),("glReadPixels(",1),("glDrawArrays(",1),("verify_units(s,source,samplers);s->v[F_PATCH_BOUND_UNIT_CHECKS]+=2;",2),("glGetFragDataLocation(",1),("glGetUniformLocation(",3),("observe_output_query(program,",2)))
            and "glFramebufferTextureLayer(" not in s and "glGenerateMipmap(" not in s and "texelFetch(" not in s)
    assert rgba_mrt_source_ok(source)
    for old,new in (("layerLocation,1,0,images[1]","layerLocation,1,1,images[1]"),("glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,2,2,0,3,3,1,GL_RGBA,GL_UNSIGNED_BYTE,patch)","glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,2,2,1,3,3,1,GL_RGBA,GL_UNSIGNED_BYTE,patch)"),("glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,2,2,0,3,3,1,GL_RGBA,GL_UNSIGNED_BYTE,patch)","glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,2,2,0,3,3,2,GL_RGBA,GL_UNSIGNED_BYTE,patch)"),("glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,2,2,0,3,3,1,GL_RGBA,GL_UNSIGNED_BYTE,patch)","glTexSubImage3D(GL_TEXTURE_2D_ARRAY,0,1,2,0,3,3,1,GL_RGBA,GL_UNSIGNED_BYTE,patch)"),("uniform highp sampler2DArray uUnit0;uniform highp sampler2DArray uUnit1;uniform int uLayer;layout(location=0) out vec4 nearestColor;layout(location=1) out vec4 linearColor;void main(){vec2 uv=(gl_FragCoord.xy+vec2(0.25))/8.0;nearestColor=textureLod(uUnit0,vec3(uv,float(uLayer)),0.0);linearColor=textureLod(uUnit1,vec3(uv,float(1-uLayer)),0.0);}","uniform highp sampler2DArray uUnit0;uniform highp sampler2DArray uUnit1;uniform int uLayer;layout(location=0) out vec4 nearestColor;layout(location=1) out vec4 linearColor;void main(){vec2 uv=(gl_FragCoord.xy+vec2(0.25))/8.0;nearestColor=textureLod(uUnit0,vec3(uv,float(uLayer)),0.0);linearColor=textureLod(uUnit0,vec3(uv,float(1-uLayer)),0.0);}"),("const GLuint unit=restore?0:1;","const GLuint unit=0;"),("texel(q,0,x+2,y+2);","texel(q,1,x+2,y+2);"),("if(!restore){q[0]+=16;q[1]+=32;q[2]+=48;q[3]+=64;}","if(restore){q[0]+=16;q[1]+=32;q[2]+=48;q[3]+=64;}"),("phase==(s->v[F_PATCH_UPLOADS]==1)","phase==0"),("get_int(GL_ACTIVE_TEXTURE)==(GLint)(GL_TEXTURE0+u)&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&get_int(GL_TEXTURE_BINDING_2D)==0&&(GLuint)get_int(GL_SAMPLER_BINDING)==samplers[u]&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL)==0","get_int(GL_ACTIVE_TEXTURE)==(GLint)(GL_TEXTURE0+u)&&(GLuint)get_int(GL_TEXTURE_BINDING_2D_ARRAY)==source&&get_int(GL_TEXTURE_BINDING_2D)==0&&(GLuint)get_int(GL_SAMPLER_BINDING)==samplers[0]&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER)==GL_NEAREST&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T)==GL_CLAMP_TO_EDGE&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_BASE_LEVEL)==0&&tex_value(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAX_LEVEL)==0"),("glBindTexture(GL_TEXTURE_2D_ARRAY,source);glBindSampler(u,samplers[u]);gl_ok();","glBindTexture(GL_TEXTURE_2D_ARRAY,source);glBindSampler(u,samplers[0]);gl_ok();"),("glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+u,GL_TEXTURE_2D,dest[u],0)","glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,dest[u],0)"),("glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_NEAREST);","glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_NEAREST);"),("const GLint filter=u==0?GL_NEAREST:GL_LINEAR;","const GLint filter=u==0?GL_NEAREST:GL_NEAREST;"),("images[0][i]==images[5][i]&&images[1][i]==images[6][i]","images[0][i]==images[5][i]&&images[1][i]==images[1][i]"),("images[2][i]==images[4][i]","images[2][i]==images[2][i]"),("a==nearest&&b==linear","a==nearest&&a==linear"),("glDeleteSamplers(2,samplers);","glDeleteSamplers(1,samplers);"),("glUniform1i(unit0Location,0);glUniform1i(unit1Location,1);","glUniform1i(unit0Location,0);glUniform1i(unit1Location,0);"),("s.v[F_PATCH_BOUND_UNIT_CHECKS]==8","s.v[F_PATCH_BOUND_UNIT_CHECKS]==4"),("s.v[F_OTHER_LAYER_BYTES_IDENTICAL]==512","s.v[F_OTHER_LAYER_BYTES_IDENTICAL]==256"),("patch_layer(&s,source,samplers,0);\n    s.v[F_READ_2_HASH]","patch_layer(&s,source,samplers,1);\n    s.v[F_READ_2_HASH]"),("patch_layer(&s,source,samplers,1);\n    s.v[F_READ_5_HASH]","patch_layer(&s,source,samplers,0);\n    s.v[F_READ_5_HASH]"),("verify_sampler(s,samplers[0],GL_NEAREST);verify_sampler(s,samplers[1],GL_LINEAR);","verify_sampler(s,samplers[0],GL_NEAREST);verify_sampler(s,samplers[1],GL_NEAREST);"),("out[3]=(GLubyte)(64+48*layer+4*x+8*y);","out[3]=255;"),("glDisable(GL_DITHER);glDisable(GL_BLEND);","glDisable(GL_DITHER);glEnable(GL_BLEND);"),("q[0]=(GLubyte)(a[0]+16*nearest);","q[0]=(GLubyte)(a[0]);"),("q[1]=(GLubyte)(a[1]+32*nearest);","q[1]=(GLubyte)(a[0]+32*nearest);"),("q[2]=(GLubyte)(a[2]+48*nearest);","q[2]=(GLubyte)(a[2]);"),("q[3]=(GLubyte)(a[3]+64*nearest);","q[3]=(GLubyte)(255);"),("r[0]=(GLubyte)(b[0]+dx+weight);","r[0]=(GLubyte)(b[0]+dx);"),("r[1]=(GLubyte)(b[1]+dy+2*weight);","r[1]=(GLubyte)(b[1]+dy);"),("r[2]=(GLubyte)(b[2]+dx+dy+3*weight);","r[2]=(GLubyte)(b[2]+dx+dy);"),("r[3]=(GLubyte)(b[3]+dx+2*dy+4*weight);","r[3]=(GLubyte)(b[3]+dx+2*dy);"),("layout(location=1) out vec4 linearColor;","layout(location=0) out vec4 linearColor;"),("get_int(GL_MAX_DRAW_BUFFERS)>=2&&get_int(GL_MAX_COLOR_ATTACHMENTS)>=2","get_int(GL_MAX_DRAW_BUFFERS)>=1&&get_int(GL_MAX_COLOR_ATTACHMENTS)>=1"),("source!=dest[0]&&source!=dest[1]&&dest[0]!=dest[1]","source!=dest[0]&&source!=dest[1]"),("get_int(GL_DRAW_BUFFER1)==GL_COLOR_ATTACHMENT1","get_int(GL_DRAW_BUFFER1)==GL_COLOR_ATTACHMENT0"),("(GLuint)attach_value(attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==dest[u]","(GLuint)attach_value(attachment,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==dest[0]"),("glDrawBuffers(2,colors)","glDrawBuffers(1,colors)"),("const GLenum colors[2]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1}","const GLenum colors[2]={GL_COLOR_ATTACHMENT0,GL_NONE}"),("glReadBuffer(GL_COLOR_ATTACHMENT0+u)","glReadBuffer(GL_COLOR_ATTACHMENT0)"),("get_int(GL_READ_BUFFER)==(GLint)(GL_COLOR_ATTACHMENT0+u)","get_int(GL_READ_BUFFER)==GL_COLOR_ATTACHMENT0"),("glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,out+u*PIXEL_BYTES)","glReadPixels(0,0,SIDE,SIDE,GL_RGBA,GL_UNSIGNED_BYTE,out)"),("glClearBufferfv(GL_COLOR,0,clear0)","glClearBufferfv(GL_COLOR,0,clear1)"),("glClearBufferfv(GL_COLOR,1,clear1)","glClearBufferfv(GL_COLOR,0,clear1)"),("const int nearest=attachment==0&&in_patch(x,y),linear=attachment==1&&coverage(x)>0&&coverage(y)>0;","const int nearest=in_patch(x,y),linear=coverage(x)>0&&coverage(y)>0;"),("glDeleteTextures(3,textures)","glDeleteTextures(2,textures)"),("!glIsTexture(dest[0])&&!glIsTexture(dest[1])","!glIsTexture(dest[0])"),("s.v[F_SAMPLER_READBACKS]==14&&s.v[F_SAMPLER_TARGET_CLEARS]==14","s.v[F_SAMPLER_READBACKS]==7&&s.v[F_SAMPLER_TARGET_CLEARS]==7"),("s.v[F_TOTAL_BYTE_COMPARISONS]==3584","s.v[F_TOTAL_BYTE_COMPARISONS]==1792"),("glGetUniformLocation(program,\"uUnit0\")","glGetUniformLocation(program,\"uUnit1\")"),("glGetUniformLocation(program,\"uUnit1\")","glGetUniformLocation(program,\"uUnit0\")"),("glGetUniformLocation(program,\"uLayer\")","glGetUniformLocation(program,\"uUnit0\")"),("require_check(44,glGetError()==GL_NO_ERROR)","require_check(44,1)"),("require_check(45,unit0Location>=0)","require_check(45,1)"),("require_check(46,glGetError()==GL_NO_ERROR)","require_check(46,1)"),("require_check(47,unit1Location>=0)","require_check(47,1)"),("require_check(48,glGetError()==GL_NO_ERROR)","require_check(48,1)"),("require_check(49,layerLocation>=0)","require_check(49,1)"),("require_check(50,unit0Location!=unit1Location)","require_check(50,1)"),("require_check(51,unit0Location!=layerLocation)","require_check(51,1)"),("require_check(52,unit1Location!=layerLocation)","require_check(52,1)"),("observe_output_query(program,\"nearestColor\",0);","observe_output_query(program,\"linearColor\",0);"),("observe_output_query(program,\"linearColor\",2);","observe_output_query(program,\"nearestColor\",2);"),("observe_output_query(program,\"linearColor\",2);","observe_output_query(program,\"linearColor\",0);"),("return v==-1?1:v==0?2:v==1?3:4;","return v==-1?2:v==0?2:v==1?3:4;"),("diagnostic.queries[offset]=location_category(v);","diagnostic.queries[offset]=2;"),("diagnostic.queries[offset+1]=glGetError()==GL_NO_ERROR?1:2;","diagnostic.queries[offset+1]=1;"),("require_check(53,diagnostic.queries[1]==1)","require_check(53,1)"),("require_check(54,diagnostic.queries[0]>=1&&diagnostic.queries[0]<=4)","require_check(54,diagnostic.queries[0]==2)"),("require_check(55,diagnostic.queries[3]==1)","require_check(55,1)"),("require_check(56,diagnostic.queries[2]>=1&&diagnostic.queries[2]<=4)","require_check(56,diagnostic.queries[2]==3)"),("memcpy(values+2,diagnostic.queries,sizeof(diagnostic.queries));","memset(values+2,0,sizeof(diagnostic.queries));"),("memcpy(s.v+F_FIELD_COUNT+TRACE_SIZE,diagnostic.queries,sizeof(diagnostic.queries));","memset(s.v+F_FIELD_COUNT+TRACE_SIZE,0,sizeof(diagnostic.queries));"),("memset(diagnostic.queries,0,sizeof(diagnostic.queries));","memset(diagnostic.queries,1,sizeof(diagnostic.queries));")):
        assert source.count(old)==1
        mutant=source.replace(old,new,1)
        assert mutant!=source and not rgba_mrt_source_ok(mutant)
    cases=[]
    for k in FLAGS:
        x=deepcopy(good);x[k]=False;cases.append(x)
    x=deepcopy(good);x["outcome"]="incomplete";cases.append(x)
    for k in NATIVE:
        x=deepcopy(good);x["native"].pop(k);cases.append(x)
        x=deepcopy(good);x["native"][k]+=1;cases.append(x)
    for i in range(28):
        x=deepcopy(good);x["trace"].pop(i);cases.append(x)
    for i in range(27):
        x=deepcopy(good);x["trace"][i:i+2]=reversed(x["trace"][i:i+2]);cases.append(x)
    x=deepcopy(good);x["native"]["rawGlName"]=4;cases.append(x)
    x=deepcopy(good);x["native"]["rawPixelBytes"]=[165];cases.append(x)
    x=deepcopy(good);x["native"]["samplerDraws"]=True;cases.append(x)
    rejected=1
    for x in cases:
        try:r,code=parse_result(output(x))
        except w.Blocked:rejected+=1
        else:assert not full_pass(r,code);rejected+=1
    for bad in (output(good,0),output(good)*2,output(good).replace('"machine": 183','"machine": 183, "machine": 183')):
        try:parse_result(bad)
        except w.Blocked:rejected+=1
        else:raise AssertionError("malformed report accepted")
    partial=deepcopy(good);partial.update(outcome="incomplete",trace=[],native={},lastCompletedPhase=16,nativeDiagnostic={"lastCompletedPhase":16,"failedCheck":1})
    assert not full_pass(*parse_result(output(partial,0)))
    stopped=classify_instrumentation(checkpoints(range(20))+output(partial,0))
    assert stopped["lastNativePhase"]==16 and diagnostic_consistent(partial,stopped)
    status=classify_instrumentation(checkpoints(range(32))+output(good))
    assert status["checkpointSequenceValid"] and status["checkpointCount"]==32 and status["lastNativePhase"]==28 and diagnostic_consistent(good,status)
    assert not diagnostic_consistent(good,stopped);rejected+=1
    for seq in ([1],[0,2],[0,0],list(range(len(TRACE)+5))):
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
    print(json.dumps({"oracleSelfTestPassed":True,"negativeControlsRejected":rejected+81+len(query_cases),
        "arm64MachineAndCallerTidRequired":True,"x86GuestAndBridgeAdvertisementRequired":True,"arm64PackageSelectionRequired":True,
        "pbufferAndCurrentContextRequired":True,"arrayStorageAndUploadAdmissionRequired":True,
        "layerAndPatchPhaseSequenceRequired":True,"independentRgbaMrtOracleVerified":True,"twoDistinctDrawAttachmentsAndReadSelectionRequired":True,"boundedOutputQueryCategoriesAndBothAttemptsRequired":True,"queryErrorsRejectedAndLocationMatchSeparateFromPixelBehavior":True,"variableAlphaAndAllFourObservedChannelsRequired":True,"javaPythonExpectedFieldsAndValuesRequired":True,"fixedDualUnitBindingsAcrossUploadsRequired":True,"observedPatchFootprintAndRestorationRequired":True,"noArrayFboOrGeneratedMipmapsRequired":True,
        "textureLayerFramebufferProgramAndContextRetirementRequired":True,"enumNamespaceCollisionRejected":True,
        "boundedCheckpointClassifierVerified":True,"failedAssertionDiagnosticVerified":True,"partialNotPromoted":True}))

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
    lib=root/"libblackarmtexturemrtquerybehavior.so"
    compiler=sdk/"ndk"/w.NDK/"toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang"
    w.run([compiler,"-std=c11","-O2","-Wall","-Wextra","-Werror","-fPIC","-shared",
           "-fvisibility=hidden","-Wl,--no-undefined","-Wl,-soname,libblackarmtexturemrtquerybehavior.so",
           HERE/"arm_texture_layers_probe.c","-lEGL","-lGLESv3","-o",lib],timeout=90)
    native=lib.read_bytes()
    need(native[:6]==b"\x7fELF\x02\x01" and struct.unpack_from("<HH",native,16)==(3,183),
         "jni_shared_elf_identity")
    dynamic=w.run([compiler.parent/"llvm-readelf","-d",lib],timeout=30).stdout
    needed=re.findall(r"\(NEEDED\).*?\[([^\]]+)\]",dynamic)
    need(needed.count("libEGL.so")==1 and needed.count("libGLESv3.so")==1,"egl_gles3_dependencies_missing_or_ambiguous")
    with zipfile.ZipFile(unsigned,"a",compression=zipfile.ZIP_DEFLATED) as z:
        z.write(dex/"classes.dex","classes.dex")
        z.write(lib,"lib/arm64-v8a/libblackarmtexturemrtquerybehavior.so")
    w.run([tools/"zipalign","-f","4",unsigned,aligned],timeout=30)
    key=root/"ephemeral.p12"; password=secrets.token_hex(16)
    w.run(["keytool","-genkeypair","-storetype","PKCS12","-keystore",key,"-storepass",password,
           "-keypass",password,"-alias","synthetic","-keyalg","RSA","-keysize","2048",
           "-validity","2","-dname","CN=BLACK Lab Synthetic Translated ARM64 ES3 Texture Layers"],timeout=60)
    w.run([tools/"apksigner","sign","--ks",key,"--ks-key-alias","synthetic",
           "--ks-pass","pass:"+password,"--key-pass","pass:"+password,"--out",signed,aligned],timeout=60)
    w.run([tools/"apksigner","verify","--verbose",signed],timeout=30)
    with zipfile.ZipFile(signed) as z:
        name="lib/arm64-v8a/libblackarmtexturemrtquerybehavior.so"
        need([x for x in z.namelist() if x.startswith("lib/") and not x.endswith("/")]==[name]
             and z.read(name)==native and z.read("classes.dex")== (dex/"classes.dex").read_bytes(),
             "signed_apk_abi_only_identity")
    return signed,{"elfMachine":183,"elfClassBits":64,"elfType":3,"nativeLibraryEntries":1,"eglGles3DependenciesVerified":True,
                   "librarySha256":hashlib.sha256(native).hexdigest(),
                   "apkSha256":hashlib.sha256(signed.read_bytes()).hexdigest()}

def probe(path):
    report={"schema":1,"evidenceKind":"owned_single_x86_64_app_translated_arm64_texture_layers_rgba_mrt",
            "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
            "gameApkBuilt":False,"gameApkInstalled":False,"privateAssetsUsed":False,"externalProbeTargets":False,
            "sharedGameplayVerified":False,"physicalPhonePairVerified":False,"nativeArm64Verified":False,
            "vulkanPresentationVerified":False,"physicalDisplayVerified":False,
            "screenshotsRetained":False,"syntheticApkBuilt":False,"syntheticApkInstalled":False,
            "nativeEs3PbufferContextVerified":False,"nativeArrayLayerStorageVerified":False,"nativeLayerAttachmentSwitchingVerified":False,"nativeSelectiveLayerUpdateVerified":False,"nativeArraySamplerPixelsVerified":False,"nativeTextureLayerRetirementVerified":False,
            "nativeWindowPresentationVerified":False,"physicalGpuVerified":False,"crossContextSharingVerified":False,"arbitraryVertexFormatsVerified":False,"arrayMipmappingVerified":False,"arrayFilteringVerified":False,"textureLayerPerformanceVerified":False,"generalEs3CompatibilityVerified":False,
            "gameTextureLayerPathTested":False,"rawGlNamesRetained":False,"rawPixelBytesRetained":False,
            "appResultObserved":False,"probeCompleted":False,"translationAdvertisementVerified":False,
            "instrumentationDiagnosticEnabled":True,"rawInstrumentationOutputRetained":False,
            "arm64InstallAttempted":False,"installedArm64AbiSelected":False,"translatedArm64RgbaMrtBehaviorVerified":False,"arrayRgbaMrtBehaviorRestorationVerified":False,"batch75AcceptanceRemainsFalse":True,"batch93ExactAcceptanceRemainsFalse":True,"batch94ExplicitLodAcceptanceUnchanged":True,"batch95GeneratedLodAcceptanceUnchanged":True,"batch96LinearAcceptanceUnchanged":True,"batch97TrilinearAcceptanceUnchanged":True,"batch98ImplicitLodAcceptanceUnchanged":True,"batch99SamplerOverrideAcceptanceUnchanged":True,"batch100MultiUnitSamplerAcceptanceUnchanged":True,"batch101BoundSubimageAcceptanceUnchanged":True,"batch102BaSubimageAcceptanceUnchanged":True,"batch103ExactAcceptanceRemainsFalse":True,"outputLocationQueriesObserved":False,"fragmentOutputLocationPairMatchesDeclaredLayout":None,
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
                q=app["outputQueries"]
                report["outputLocationQueriesObserved"]=valid_queries(q) and q["nearestLocationCategory"]!=0
                report["fragmentOutputLocationPairMatchesDeclaredLayout"]=locations_match(q)
                report["instrumentationResultCode"]=code
                report["appResultObserved"]=True
                report["checkpointReportConsistent"]=diagnostic_consistent(app,report["instrumentationStatus"])
                need(report["checkpointReportConsistent"],"checkpoint_report_mismatch")
                need(full_pass(app,code),"native_texture_layers_oracle_failed")
                need(report["instrumentationStatus"]["checkpointCount"]==32,"complete_checkpoint_sequence_required")
                report["nativeEs3PbufferContextVerified"]=True
                report["nativeArrayLayerStorageVerified"]=True
                report["nativeArraySamplerPixelsVerified"]=True
                report["nativeTextureLayerRetirementVerified"]=True
                report["probeCompleted"]=True
                report["translatedArm64RgbaMrtBehaviorVerified"]=True
                report["arrayRgbaMrtBehaviorRestorationVerified"]=True
                report["outcome"]="arm64_app_array_rgba_mrt_behavior_restoration_via_translation_verified"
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
