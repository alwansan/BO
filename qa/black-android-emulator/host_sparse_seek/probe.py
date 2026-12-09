#!/usr/bin/env python3
"""Owned Linux memfd SEEK_DATA / SEEK_HOLE extent navigation."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import sys

PAGE=4096
SIZE=6*PAGE
PAGES=[[],[1,4],[1,2,4]]
OPS=[[[0,0],[1,0],[1,8209],[0,20480],[1,24576]],[[0,0],[0,4109],[1,4109],[0,8192],[1,8211],[0,16407],[1,16384],[0,20480],[1,20487],[0,24576]],[[0,0],[1,4096],[0,8223],[1,8223],[0,12288],[1,12297],[0,16384],[1,16401],[0,20480],[0,24576],[1,24576]]]
RESULTS=[[None,0,8209,None,None],[4096,4109,8192,16384,8211,16407,20480,None,20487,None],[4096,12288,8223,12288,16384,12297,16384,20480,None,None,None]]
OFFSET_ROWS=[[17,0,8209,8209,8209],[4096,4109,8192,16384,8211,16407,20480,20480,20487,20487],[4096,12288,8223,12288,16384,12297,16384,20480,20480,20480,20480]]
WRITES=[1,4,2]
START=17
QUERY_COUNT=26
ENXIO_COUNT=8

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload(page):
    return bytes((31*i+73*page+17)%251+1 for i in range(PAGE))

def reference():
    return [b"".join(payload(p) if p in used else bytes(PAGE) for p in range(6)) for used in PAGES]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def model():
    rows=[]
    for used,queries in zip(PAGES,OPS):
        row=[]
        for kind,offset in queries:
            target=kind==0
            if offset>=SIZE:
                row.append(None)
                continue
            page=offset//PAGE
            if (page in used)==target:
                row.append(offset)
                continue
            next_page=next((p for p in range(page+1,6) if (p in used)==target),None)
            row.append(next_page*PAGE if next_page is not None else (None if target else SIZE))
        rows.append(row)
    return rows

def model_offsets(rows):
    result=[]
    for row in rows:
        at=START
        positions=[]
        for value in row:
            if value is not None:at=value
            positions.append(at)
        result.append(positions)
    return result

def matches(results,offsets,images,write_pages):
    return results==RESULTS and offsets==OFFSET_ROWS and images==reference() and write_pages==WRITES

def self_test():
    images=reference()
    assert SIZE==24576 and len(images)==3
    assert model()==RESULTS
    assert model_offsets(RESULTS)==OFFSET_ROWS
    assert sum(map(len,OPS))==QUERY_COUNT==26
    assert sum(x is None for row in RESULTS for x in row)==ENXIO_COUNT==8
    assert all(len(x)==SIZE for x in images) and sum(map(len,images))==73728
    assert [x.count(0) for x in images]==[24576,16384,12288]
    assert images[1][PAGE:2*PAGE]==payload(1) and images[1][4*PAGE:5*PAGE]==payload(4)
    assert images[2][:2*PAGE]==images[1][:2*PAGE] and images[2][3*PAGE:]==images[1][3*PAGE:]
    assert images[2][2*PAGE:3*PAGE]==payload(2)
    assert matches(RESULTS,OFFSET_ROWS,images,WRITES)
    assert not matches(RESULTS[:2]+[RESULTS[1]],OFFSET_ROWS,images,WRITES)
    assert not matches(RESULTS,OFFSET_ROWS,images,[1,4,3])
    assert not matches(RESULTS,OFFSET_ROWS,images[:2]+[images[1]],WRITES)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,"hostSparseSeekExecuted":False,
        "expectedOperations":OPS,"expectedResults":RESULTS,"expectedOffsetRows":OFFSET_ROWS,
        "expectedWrittenPages":WRITES,"expectedZeroCounts":[24576,16384,12288],
        "expectedImageSha256":[digest(x) for x in images],"expectedComparedBytes":73728,
        "expectedQueryCount":QUERY_COUNT,"expectedEnxioCount":ENXIO_COUNT,"expectedWrittenBytes":3*PAGE},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_memfd_sparse_seek",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostSparseSeekVerified":False,
        "androidSparseSeekExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "diskFilesystemTested":False,"physicalAllocationMeasured":False,"physicalReclamationVerified":False,
        "holePunchTested":False,"resizeDuringObservationTested":False,"concurrentAccessTested":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,"rawPayloadRetained":False,
        "cleanupError":False,"allOwnedObjectsRetired":False,"closedDescriptors":0,
        "stage":"admission","outcome":"host_sparse_seek_blocked"}
    fd=None;results=[];offsets=[];images=[];zeros=[];written=[];errors=0
    expected=reference()
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(os.sysconf("SC_PAGE_SIZE")==PAGE,"unsupported_page_size")
        need(all(hasattr(os,k) for k in ["memfd_create","MFD_CLOEXEC","SEEK_DATA","SEEK_HOLE","pread","pwrite"]),"sparse_seek_unavailable")
        scope["pageSize"]=PAGE
        scope["stage"]="owned_setup"
        fd=os.memfd_create("black-sparse-seek",os.MFD_CLOEXEC)
        need(not os.get_inheritable(fd),"descriptor_inheritance")
        os.ftruncate(fd,SIZE)
        need(os.fstat(fd).st_size==SIZE,"initial_size")
        for stage in range(3):
            scope["stage"]="extent_stage_"+str(stage)
            need(os.lseek(fd,START,os.SEEK_SET)==START,"stage_start_offset")
            for page in ([] if stage==0 else ([1,4] if stage==1 else [2])):
                need(os.pwrite(fd,payload(page),page*PAGE)==PAGE,"short_write")
                need(os.lseek(fd,0,os.SEEK_CUR)==START,"pwrite_offset_changed")
                written.append(page)
            rr=[];oo=[]
            for j,(kind,position) in enumerate(OPS[stage]):
                previous=os.lseek(fd,0,os.SEEK_CUR)
                try:
                    value=os.lseek(fd,position,os.SEEK_DATA if kind==0 else os.SEEK_HOLE)
                except OSError as ex:
                    if ex.errno!=errno.ENXIO:raise
                    value=None;errors+=1
                    need(os.lseek(fd,0,os.SEEK_CUR)==previous,"failed_seek_changed_offset")
                actual=os.lseek(fd,0,os.SEEK_CUR)
                need(value==RESULTS[stage][j] and actual==OFFSET_ROWS[stage][j],"seek_trace_mismatch")
                rr.append(value);oo.append(actual)
            results.append(rr);offsets.append(oo)
            before=os.lseek(fd,0,os.SEEK_CUR)
            data=os.pread(fd,SIZE,0)
            need(data==expected[stage] and os.fstat(fd).st_size==SIZE and os.lseek(fd,0,os.SEEK_CUR)==before,"image_size_or_offset_mismatch")
            images.append(data);zeros.append(data.count(0))
        need(matches(results,offsets,images,written) and errors==ENXIO_COUNT,"reference_trace_mismatch")
        scope.update({"observedOperations":OPS,"observedResults":results,"observedOffsetRows":offsets,
            "observedWrittenPages":written,"observedZeroCounts":zeros,"observedImageSha256":[digest(x) for x in images],
            "expectedImageSha256":[digest(x) for x in expected],"comparedBytes":sum(map(len,images)),
            "queryCount":sum(map(len,results)),"enxioCount":errors,"writtenBytes":len(written)*PAGE,
            "fixedFileSize":SIZE,"initialSparseRangeVerified":True,"disjointDataExtentsVerified":True,
            "adjacentExtentMergeVerified":True,"trailingHoleAndEofVerified":True,
            "failedSeekOffsetPreservedVerified":True,"positionedIoOffsetPreservedVerified":True,
            "exactZeroAndDataBytesVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_sparse_seek_api_error";scope["errno"]=ex.errno
    finally:
        if fd is not None:
            try:os.close(fd);scope["closedDescriptors"]=1
            except OSError:scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=scope["closedDescriptors"]==1 and not scope["cleanupError"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_sparse_seek_oracle_pass","hostSparseSeekVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostSparseSeekVerified"] else 1)
    else:
        sys.exit(2)
