#!/usr/bin/env python3
"""Owned regular-file logical ZERO_RANGE semantics, no allocation claims."""
import ctypes as C
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

PAGE=4096
INITIAL=12305
ZERO=0x10
KEEP=0x01
OPS=[["zero-keep",4093,4109],["zero-keep",12291,37],["zero-extend",12300,47],["patch",4100,31]]
SIZES=[12305,12305,12305,12347,12347]
ZEROS=[0,4109,4123,4165,4134]
OFFSETS=[37,14000]
COMPARED=123218

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def sha(b): return hashlib.sha256(b).hexdigest()

def model():
    buf=bytearray(data(17,INITIAL))
    out=[bytes(buf)]
    for op,off,n in OPS:
        if op=="zero-keep":
            stop=min(off+n,len(buf))
            buf[off:stop]=bytes(stop-off)
        elif op=="zero-extend":
            if off+n>len(buf):
                buf.extend(bytes(off+n-len(buf)))
            buf[off:off+n]=bytes(n)
        else:
            buf[off:off+n]=data(113,n)
        out.append(bytes(buf))
    return out

def reference():
    images=model()
    return dict(expectedOperations=OPS,expectedSizes=SIZES,expectedZeroCounts=ZEROS,
        expectedOffsets=[OFFSETS]*5,expectedImageSha256=[[sha(x),sha(x)] for x in images],
        expectedZeroRangeCalls=3,expectedPatchBytes=31,expectedFullReadbacks=10,
        expectedComparedBytes=COMPARED,expectedClosedDescriptors=3)

def self_test():
    m=model();r=reference()
    assert len(m)==5
    assert [len(x) for x in m]==SIZES
    assert [x.count(0) for x in m]==ZEROS
    assert all(x!=0 for x in m[0])
    assert m[1][:4093]==m[0][:4093] and m[1][8202:]==m[0][8202:]
    assert m[1][4093:8202]==bytes(4109)
    assert m[2][:12291]==m[1][:12291] and m[2][12291:]==bytes(14)
    assert len(m[2])==INITIAL and len(m[3])==12347
    assert m[3][:12300]==m[2][:12300] and m[3][12300:]==bytes(47)
    assert m[4][4100:4131]==data(113,31)
    assert m[4][:4100]==m[3][:4100] and m[4][4131:]==m[3][4131:]
    assert r["expectedOffsets"]==[[37,14000]]*5 and max(SIZES)<14000
    assert sum(SIZES)*2==COMPARED and r["expectedFullReadbacks"]==10
    assert sum(op.startswith("zero") for op,_,_ in OPS)==3
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=14,hostZeroRangeExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_zero_range",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostZeroRangeVerified=False,androidZeroRangeExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,physicalAllocationMeasured=False,mappedFileTested=False,deniedOperationsTested=False,
        concurrentMutationTested=False,crossFilesystemTested=False,crashPersistenceTested=False,timingPerformanceVerified=False,
        rawDescriptorsRetained=False,rawInodesRetained=False,rawPathsRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,temporaryDirectoryRetired=False,closedDescriptors=0,
        stage="admission",outcome="host_zero_range_blocked")
    owned=[];temp=None;operations=[];sizes=[];zeros=[];offsets=[];hashes=[]
    calls=0;patch=0;full=0;compared=0;images=model()
    def add(fd):
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec");return fd
    def snap(i):
        nonlocal full,compared
        hs=[];zs=[];oset=[];ss=[]
        for j,fd in enumerate([a,b]):
            st=os.fstat(fd)
            need(stat.S_ISREG(st.st_mode) and (st.st_dev,st.st_ino)==identity,"same_owned_file")
            need((st.st_mode,st.st_uid,st.st_gid)==metadata,"unchanged_metadata")
            need(fcntl.fcntl(fd,fcntl.F_GETFL)==flags[j] and not os.get_inheritable(fd),"unchanged_flags")
            got=os.pread(fd,len(images[i])+1,0)
            need(got==images[i] and st.st_size==len(got),"exact_file_image")
            hs.append(sha(got));zs.append(got.count(0));ss.append(len(got));oset.append(os.lseek(fd,0,os.SEEK_CUR))
            full+=1;compared+=len(got)
        need(zs==[ZEROS[i]]*2 and ss==[SIZES[i]]*2 and oset==OFFSETS,"logical_snapshot")
        sizes.append(ss[0]);zeros.append(zs[0]);offsets.append(oset);hashes.append(hs)
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(C.sizeof(C.c_longlong)==8 and C.sizeof(C.c_void_p)==8,"unsupported_abi")
        libc=C.CDLL(None,use_errno=True);need(hasattr(libc,"fallocate"),"fallocate_unavailable")
        fallocate=libc.fallocate;fallocate.argtypes=[C.c_int,C.c_int,C.c_longlong,C.c_longlong];fallocate.restype=C.c_int
        runner=os.environ.get("RUNNER_TEMP");need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-zero-range-",dir=runner)
        root=add(os.open(temp.name,os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC))
        a=add(os.open("file",os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_NOFOLLOW|os.O_CLOEXEC,0o600,dir_fd=root))
        need(os.write(a,images[0])==INITIAL,"fixture_write")
        b=add(os.open("file",os.O_RDONLY|os.O_NOFOLLOW|os.O_CLOEXEC,dir_fd=root))
        st=os.fstat(a);identity=(st.st_dev,st.st_ino);metadata=(st.st_mode,st.st_uid,st.st_gid)
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in [a,b]]
        need(os.lseek(a,OFFSETS[0],os.SEEK_SET)==OFFSETS[0] and os.lseek(b,OFFSETS[1],os.SEEK_SET)==OFFSETS[1],"initial_offsets")
        r["stage"]="initial_snapshot";snap(0)
        for i,(op,off,n) in enumerate(OPS):
            r["stage"]=op+"_"+str(i)
            if op.startswith("zero"):
                mode=ZERO|(KEEP if op=="zero-keep" else 0)
                if fallocate(a,mode,off,n)!=0: raise OSError(C.get_errno(),"fallocate_zero_range")
                calls+=1
            else:
                got=os.pwrite(a,data(113,n),off);need(got==n,"valid_patch");patch+=got
            operations.append([op,off,n]);snap(i+1)
        ref=reference()
        need(operations==OPS and sizes==SIZES and zeros==ZEROS and hashes==ref["expectedImageSha256"] and
             calls==3 and patch==31 and full==10 and compared==COMPARED,"exact_accounting")
        r.update(observedOperations=operations,observedSizes=sizes,observedZeroCounts=zeros,
            observedOffsets=offsets,observedImageSha256=hashes,zeroRangeCalls=calls,patchBytes=patch,
            fullReadbacks=full,comparedBytes=compared,keepSizeVerified=True,extensionVerified=True,
            exactZeroIntervalsVerified=True,patchWithinZeroRangeVerified=True,sameFileVisibilityVerified=True,
            unchangedMetadataOffsetsFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_zero_range_api_error",errno=ex.errno)
    finally:
        for fd in reversed(owned):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedDescriptors"]==3 and r["temporaryDirectoryRetired"] and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_zero_range_oracle_pass",hostZeroRangeVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostZeroRangeVerified"] else 1)
    else: sys.exit(2)
