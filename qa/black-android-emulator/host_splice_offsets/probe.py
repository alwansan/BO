#!/usr/bin/env python3
"""Owned Linux splice: memfd -> pipe -> memfd, explicit and implicit offsets."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import sys

# Direction (0 source to pipe, 1 pipe to destination), request, explicit offset.
OPS=[[0,43,37],[1,19,None],[1,24,77],[0,31,None],[1,31,None],[0,64,155],[1,18,120],[0,16,173]]
COUNTS=[43,19,24,31,31,18,18,0]
OFFSETS=[[11,23],[11,23],[11,42],[11,42],[42,42],[42,73],[42,73],[42,73],[42,73]]
READY=[0,1,1,0,1,0,1,0,0]
DEST_SIZES=[101,101,101,101,138]
EMPTY_STAGES={0,3,5,7,8}
DEST_STAGES={0,2,3,5,7}
SOURCE_SIZE=173

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def replace_at(image,offset,data):
    return image[:offset]+bytes(max(0,offset-len(image)))+data+image[offset+len(data):]

def reference():
    source=bytes((29*i+17)%251+1 for i in range(SOURCE_SIZE))
    base=bytes((47*i+71)%251+1 for i in range(101))
    a=replace_at(base,23,source[37:56])
    b=replace_at(a,77,source[56:80])
    c=replace_at(b,42,source[11:42])
    d=replace_at(c,120,source[155:173])
    return source,[base,a,b,c,d]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def matches(counts,offsets,ready,images,sources,empties):
    source,expected=reference()
    return counts==COUNTS and offsets==OFFSETS and ready==READY and images==expected and sources==[source,source] and empties==5

def self_test():
    source,images=reference()
    assert list(map(len,images))==DEST_SIZES and len(source)==SOURCE_SIZE
    assert images[1][23:42]==source[37:56] and images[1][:23]==images[0][:23] and images[1][42:]==images[0][42:]
    assert images[2][77:101]==source[56:80] and images[2][:77]==images[1][:77]
    assert images[3][42:73]==source[11:42] and images[3][:42]==images[2][:42] and images[3][73:]==images[2][73:]
    assert images[4][:101]==images[3] and images[4][101:120]==bytes(19) and images[4][120:138]==source[155:]
    assert sum(COUNTS[i] for i,op in enumerate(OPS) if op[0]==0)==92
    assert sum(COUNTS[i] for i,op in enumerate(OPS) if op[0]==1)==92
    assert sum(DEST_SIZES)+2*SOURCE_SIZE==888
    assert len(OFFSETS)==len(READY)==len(OPS)+1 and len(EMPTY_STAGES)==5
    assert matches(COUNTS,OFFSETS,READY,images,[source,source],5)
    assert not matches(COUNTS,OFFSETS,READY,images[:4]+[images[3]],[source,source],5)
    assert not matches(COUNTS,OFFSETS[:4]+[[11,42]]+OFFSETS[5:],READY,images,[source,source],5)
    assert not matches(COUNTS,OFFSETS,READY[:3]+[1]+READY[4:],images,[source,source],5)
    assert not matches(COUNTS,OFFSETS,READY,images,[source,source],4)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,"hostSpliceOffsetsExecuted":False,
        "expectedOperations":OPS,"expectedCounts":COUNTS,"expectedOffsets":OFFSETS,"expectedReadiness":READY,
        "expectedDestinationSizes":DEST_SIZES,"expectedDestinationSha256":[digest(x) for x in images],
        "expectedSourceSha256":digest(source),"expectedComparedBytes":888,"expectedMovedBytes":92,
        "expectedEmptyChecks":5},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_splice_offsets",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostSpliceOffsetsVerified":False,
        "androidSpliceOffsetsExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "physicalZeroCopyVerified":False,"concurrentAccessTested":False,"diskPersistenceTested":False,
        "pipeCapacityLimitTested":False,"vmspliceTested":False,"teeTested":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,"rawPayloadRetained":False,
        "cleanupError":False,"allOwnedObjectsRetired":False,"closedDescriptors":0,
        "stage":"admission","outcome":"host_splice_offsets_blocked"}
    fds=[];poller=None;registered=False;reader=None
    counts=[];offsets=[];ready=[];images=[];sources=[];empties=0
    source,expected=reference()
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(all(hasattr(os,k) for k in ["splice","memfd_create","MFD_CLOEXEC","SPLICE_F_NONBLOCK","pipe2"]),"splice_unavailable")
        scope["stage"]="owned_descriptors"
        src=os.memfd_create("black-splice-source",os.MFD_CLOEXEC);fds.append(src)
        dst=os.memfd_create("black-splice-destination",os.MFD_CLOEXEC);fds.append(dst)
        reader,writer=os.pipe2(os.O_CLOEXEC|os.O_NONBLOCK);fds.extend([reader,writer])
        need(all(not os.get_inheritable(fd) for fd in fds),"descriptor_inheritance")
        need(not os.get_blocking(reader) and not os.get_blocking(writer),"pipe_flags")
        need(os.write(src,source)==len(source) and os.write(dst,expected[0])==len(expected[0]),"initial_write")
        need(os.lseek(src,11,os.SEEK_SET)==11 and os.lseek(dst,23,os.SEEK_SET)==23,"initial_offsets")
        poller=select.poll();poller.register(reader,select.POLLIN);registered=True
        def observe_source():
            need(os.fstat(src).st_size==SOURCE_SIZE,"source_size")
            data=os.pread(src,SOURCE_SIZE,0)
            need(data==source,"source_mismatch")
            sources.append(data)
        def observe(stage):
            nonlocal empties
            current=[os.lseek(src,0,os.SEEK_CUR),os.lseek(dst,0,os.SEEK_CUR)]
            need(current==OFFSETS[stage],"offset_mismatch")
            offsets.append(current)
            events=poller.poll(0)
            need(events==([(reader,select.POLLIN)] if READY[stage] else []),"readiness_mismatch")
            ready.append(int(bool(events)))
            if stage in EMPTY_STAGES:
                try:
                    os.read(reader,1)
                except BlockingIOError as ex:
                    need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"empty_errno")
                    empties+=1
                else:
                    raise Blocked("empty_pipe_not_eagain")
            if stage in DEST_STAGES:
                i=len(images)
                size=os.fstat(dst).st_size
                need(size==DEST_SIZES[i],"destination_size")
                data=os.pread(dst,size,0)
                need(data==expected[i],"destination_image")
                images.append(data)
        observe_source();observe(0)
        for i,(direction,request,explicit) in enumerate(OPS):
            scope["stage"]="splice_"+str(i+1)
            if direction==0:
                count=os.splice(src,writer,request,offset_src=explicit,flags=os.SPLICE_F_NONBLOCK)
            else:
                count=os.splice(reader,dst,request,offset_dst=explicit,flags=os.SPLICE_F_NONBLOCK)
            need(count==COUNTS[i],"transfer_count")
            counts.append(count)
            observe(i+1)
        observe_source()
        need(matches(counts,offsets,ready,images,sources,empties),"reference_trace_mismatch")
        scope.update({"observedOperations":OPS,"observedCounts":counts,"observedOffsets":offsets,"observedReadiness":ready,
            "observedDestinationSizes":[len(x) for x in images],"observedDestinationSha256":[digest(x) for x in images],
            "expectedDestinationSha256":[digest(x) for x in expected],"observedSourceSha256":[digest(x) for x in sources],
            "expectedSourceSha256":digest(source),"comparedBytes":sum(map(len,images))+sum(map(len,sources)),
            "sourceToPipeBytes":sum(counts[i] for i,op in enumerate(OPS) if op[0]==0),
            "pipeToDestinationBytes":sum(counts[i] for i,op in enumerate(OPS) if op[0]==1),
            "emptyChecks":empties,"spliceCalls":len(counts),
            "explicitOffsetsPreservedVerified":True,"implicitOffsetsAdvancedVerified":True,
            "partialPipeConsumptionVerified":True,"sourceEofShortAndZeroVerified":True,
            "sourcePreservedVerified":True,"destinationGapZeroVerified":True,
            "destinationImagesVerified":True,"retiredPollRegistrations":0})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except (OSError,ValueError) as ex:
        scope["failureCategory"]="owned_splice_api_error"
        if isinstance(ex,OSError):scope["errno"]=ex.errno
    finally:
        if registered:
            try:
                poller.unregister(reader);scope["retiredPollRegistrations"]=1
            except (OSError,KeyError,ValueError):
                scope["cleanupError"]=True
        for fd in reversed(fds):
            try:
                os.close(fd);scope["closedDescriptors"]+=1
            except OSError:
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=scope["closedDescriptors"]==4 and scope.get("retiredPollRegistrations")==1 and not scope["cleanupError"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_splice_offsets_oracle_pass","hostSpliceOffsetsVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostSpliceOffsetsVerified"] else 1)
    else:
        sys.exit(2)
