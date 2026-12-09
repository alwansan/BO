#!/usr/bin/env python3
"""Owned Linux file range collapse and insertion."""
import ctypes
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

PAGE=4096
SEEDS=[17,59,113,149,193]
TAIL_SEED=227
TAIL_SIZE=17
COLLAPSE=0x08
INSERT=0x20
OPS=[["collapse",4096,4096],["insert",8192,4096],["collapse",12288,8192],["insert",4096,4096]]
ROWS=[[0,1,2,3,4],[0,2,3,4],[0,2,-1,3,4],[0,2,-1],[0,-1,2,-1]]
SIZES=[20497,16401,20497,12305,16401]
ZERO_COUNTS=[0,0,4096,4096,8192]
OFFSETS=[37,19000]
COMPARED=172202

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def model():
    initial=b"".join(payload(seed,PAGE) for seed in SEEDS)+payload(TAIL_SEED,TAIL_SIZE)
    images=[initial]
    image=initial
    for kind,offset,length in OPS:
        assert offset%PAGE==length%PAGE==0 and 0<=offset<len(image) and length>0
        if kind=="collapse":
            assert offset+length<len(image)
            image=image[:offset]+image[offset+length:]
        else:
            image=image[:offset]+bytes(length)+image[offset:]
        images.append(image)
    return images

def tags_for(image):
    pages=[payload(seed,PAGE) for seed in SEEDS]
    need(image[-TAIL_SIZE:]==payload(TAIL_SEED,TAIL_SIZE) and
         (len(image)-TAIL_SIZE)%PAGE==0,"tail_or_length")
    tags=[]
    for off in range(0,len(image)-TAIL_SIZE,PAGE):
        data=image[off:off+PAGE]
        if data==bytes(PAGE):
            tags.append(-1)
        else:
            need(data in pages,"unknown_page")
            tags.append(pages.index(data))
    return tags

def matches(rows,sizes,zeros,hashes,compared,offsets):
    images=model()
    return (rows==ROWS and sizes==SIZES and zeros==ZERO_COUNTS and
            hashes==[[digest(x)]*2 for x in images] and compared==COMPARED and
            offsets==[OFFSETS]*len(SIZES))

def self_test():
    images=model()
    sizes=list(map(len,images));zeros=[x.count(0) for x in images]
    rows=[tags_for(x) for x in images]
    hashes=[[digest(x)]*2 for x in images]
    assert len(OPS)==4 and len(images)==5
    assert all(off%PAGE==n%PAGE==0 for _,off,n in OPS)
    assert all(x>0 for x in images[0])
    assert rows==ROWS
    assert sizes==SIZES
    assert zeros==ZERO_COUNTS
    assert len(set(digest(payload(s,PAGE)) for s in SEEDS))==5
    assert all(x[-TAIL_SIZE:]==images[0][-TAIL_SIZE:] for x in images)
    assert sum(sizes)*2==COMPARED
    assert sum(n for k,_,n in OPS if k=="collapse")==12288
    assert sum(n for k,_,n in OPS if k=="insert")==8192
    assert OFFSETS[1]>min(sizes)
    assert matches(rows,sizes,zeros,hashes,COMPARED,[OFFSETS]*5)
    assert not matches(rows,sizes,zeros,hashes,COMPARED-1,[OFFSETS]*5)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostFallocateRangeShiftExecuted":False,"expectedOperations":OPS,
        "expectedRows":rows,"expectedSizes":sizes,"expectedZeroCounts":zeros,
        "expectedImageSha256":hashes,"expectedComparedBytes":COMPARED,
        "expectedOffsets":[OFFSETS]*5,"expectedFullReadbacks":10,
        "expectedCollapsedBytes":12288,"expectedInsertedBytes":8192,
        "expectedClosedDescriptors":2},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_fallocate_range_shift",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostFallocateRangeShiftVerified":False,"androidFallocateRangeShiftExecuted":False,
        "emulatorExecuted":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "physicalAllocationMeasured":False,"concurrentMutationTested":False,
        "mappedFileTested":False,"crossFilesystemTested":False,"crashPersistenceTested":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,"rawPathsRetained":False,
        "rawInodesRetained":False,"rawPayloadRetained":False,"cleanupError":False,
        "allOwnedObjectsRetired":False,"temporaryDirectoryRetired":False,
        "closedDescriptors":0,"stage":"admission","outcome":"host_fallocate_range_shift_blocked"}
    owned=[];temp=None;rows=[];sizes=[];zeros=[];hashes=[];offsets=[]
    compared=0;collapsed=0;inserted=0;calls=0
    images=model()
    def ident(st):
        return (st.st_dev,st.st_ino)
    def close(fd):
        owned.remove(fd)
        try:
            os.close(fd);scope["closedDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True;raise
    def acquire(path,flags):
        fd=os.open(path,flags|os.O_CLOEXEC|os.O_NOFOLLOW)
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec")
        return fd
    def snapshot(step):
        nonlocal compared
        wanted=images[step];digests=[];positions=[];observed_rows=[];observed_zeros=[]
        for slot,fd in enumerate(fds):
            st=os.fstat(fd)
            need(ident(st)==ident(initial) and st.st_mode==initial.st_mode and
                 st.st_uid==initial.st_uid and st.st_gid==initial.st_gid and
                 st.st_size==len(wanted),"identity_mode_owner_size")
            need(fcntl.fcntl(fd,fcntl.F_GETFL)==initial_flags[slot],"unchanged_flags")
            got=os.pread(fd,len(wanted)+1,0)
            need(got==wanted,"exact_shifted_image")
            observed_rows.append(tags_for(got));observed_zeros.append(got.count(0))
            digests.append(digest(got));compared+=len(got)
            positions.append(os.lseek(fd,0,os.SEEK_CUR))
        need(observed_rows==[ROWS[step]]*2 and observed_zeros==[ZERO_COUNTS[step]]*2
             and positions==OFFSETS,"range_reference_and_offsets")
        rows.append(observed_rows[0]);sizes.append(len(wanted));zeros.append(observed_zeros[0])
        hashes.append(digests);offsets.append(positions)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(ctypes.sizeof(ctypes.c_longlong)==8 and ctypes.sizeof(ctypes.c_void_p)==8,
             "unsupported_offset_abi")
        libc=ctypes.CDLL(None,use_errno=True)
        need(hasattr(libc,"fallocate"),"fallocate_unavailable")
        fallocate=libc.fallocate
        fallocate.argtypes=[ctypes.c_int,ctypes.c_int,ctypes.c_longlong,ctypes.c_longlong]
        fallocate.restype=ctypes.c_int
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-fallocate-range-shift-",dir=runner)
        path=os.path.join(temp.name,"file")
        a=acquire(path,os.O_RDWR|os.O_CREAT|os.O_EXCL)
        need(os.write(a,images[0])==len(images[0]),"fixture_write")
        b=acquire(path,os.O_RDWR)
        fds=[a,b];initial=os.fstat(a)
        need(stat.S_ISREG(initial.st_mode) and ident(initial)==ident(os.fstat(b)) and
             a!=b,"owned_regular_file")
        initial_flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        fs=os.fstatvfs(a)
        scope["filesystemBlockSize"]=fs.f_bsize
        scope["filesystemFragmentSize"]=fs.f_frsize
        need(fs.f_bsize==PAGE and fs.f_frsize==PAGE,"unsupported_filesystem_alignment")
        for fd,off in zip(fds,OFFSETS):
            need(os.lseek(fd,off,os.SEEK_SET)==off,"initial_offsets")
        snapshot(0)
        for step,(kind,off,n) in enumerate(OPS):
            scope["stage"]="range_"+str(step)+"_"+kind
            fd=fds[step%2]
            rc=fallocate(fd,COLLAPSE if kind=="collapse" else INSERT,off,n)
            if rc!=0:
                raise OSError(ctypes.get_errno(),"fallocate_range_shift")
            calls+=1
            if kind=="collapse":
                collapsed+=n
            else:
                inserted+=n
            snapshot(step+1)
        need(matches(rows,sizes,zeros,hashes,compared,offsets) and calls==4 and
             collapsed==12288 and inserted==8192,"exact_accounting")
        scope.update({"observedOperations":OPS,"observedRows":rows,"observedSizes":sizes,
            "observedZeroCounts":zeros,"observedImageSha256":hashes,"observedOffsets":offsets,
            "comparedBytes":compared,"fullReadbacks":2*len(sizes),"fallocateCalls":calls,
            "collapsedBytes":collapsed,"insertedBytes":inserted,
            "collapseShiftVerified":True,"insertZeroRangeShiftVerified":True,
            "tailPreservedVerified":True,"sameFileVisibilityVerified":True,
            "independentOffsetsUnchangedVerified":True,"offsetBeyondEofPreservedVerified":True,
            "unchangedFlagsModeOwnerVerified":True,"cloexecVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_fallocate_api_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(owned[:]):
            try:
                close(fd)
            except OSError:
                scope["cleanupError"]=True
        if temp is not None:
            try:
                temp.cleanup();scope["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError:
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=(scope["closedDescriptors"]==2 and
            scope["temporaryDirectoryRetired"] and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_fallocate_range_shift_oracle_pass",hostFallocateRangeShiftVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostFallocateRangeShiftVerified"] else 1)
    else:
        sys.exit(2)
