#!/usr/bin/env python3
"""Positive posix_fallocate content/size continuity on one owned regular file."""
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

INITIAL=4109
ALLOCATIONS=[[17,97],[4093,93],[5003,71]]
PATCHES=[[113,4997,31],[149,4089,29]]
ACTIONS=[["snap",0],["allocate",0],["snap",1],["allocate",1],["snap",2],
         ["allocate",2],["snap",3],["patch",0],["snap",4],["patch",1],["snap",5]]
SIZES=[4109,4109,4186,5074,5074,5074]
ZEROS=[0,0,77,965,934,925]
POSITIONS=[37,6000]
COMPARED=55252
PATCHED=60

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def sha(b): return hashlib.sha256(b).hexdigest()

def model():
    b=bytearray(data(17,INITIAL));images=[]
    for kind,i in ACTIONS:
        if kind=="allocate":
            off,n=ALLOCATIONS[i]
            assert off>=0 and n>0
            if off+n>len(b): b.extend(bytes(off+n-len(b)))
        elif kind=="patch":
            seed,off,n=PATCHES[i]
            assert 0<=off<off+n<=len(b)
            b[off:off+n]=data(seed,n)
        else:
            assert i==len(images)
            images.append(bytes(b))
    return images

def reference():
    images=model()
    return dict(expectedActions=ACTIONS,expectedAllocationSpecs=ALLOCATIONS,expectedPatchSpecs=PATCHES,
        expectedSizes=SIZES,expectedZeroCounts=ZEROS,expectedOffsets=[POSITIONS]*6,
        expectedImageSha256=[[sha(b),sha(b)] for b in images],
        expectedAllocationCalls=3,expectedPatchCalls=2,expectedPatchBytes=PATCHED,
        expectedFullReadbacks=12,expectedComparedBytes=COMPARED,expectedClosedDescriptors=3)

def self_test():
    m=model();r=reference()
    assert len(m)==6
    assert [len(b) for b in m]==SIZES
    assert [b.count(0) for b in m]==ZEROS
    assert m[0]==m[1]==data(17,INITIAL)
    assert m[2][:INITIAL]==m[0] and m[2][INITIAL:]==bytes(77)
    assert m[3][:4186]==m[2] and m[3][4186:]==bytes(888)
    assert m[3][:INITIAL]==m[0] and m[3][INITIAL:]==bytes(965)
    assert m[4][4997:5028]==data(113,31)
    assert m[4][:4997]==m[3][:4997] and m[4][5028:]==m[3][5028:]
    assert m[5][4089:4118]==data(149,29)
    assert m[5][:4089]==m[4][:4089] and m[5][4118:]==m[4][4118:]
    assert sum(n for _,_,n in PATCHES)==PATCHED
    assert r["expectedOffsets"]==[POSITIONS]*6 and POSITIONS[1]>max(SIZES)
    assert sum(map(len,m))*2==COMPARED and r["expectedFullReadbacks"]==12
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=14,hostPosixFallocateExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_posix_fallocate",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostPosixFallocateVerified=False,androidPosixFallocateExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,physicalAllocationMeasured=False,spaceReservationGuaranteeTested=False,
        concurrentMutationTested=False,mappedFileTested=False,crossFilesystemTested=False,crashPersistenceTested=False,
        deniedOperationsTested=False,timingPerformanceVerified=False,rawDescriptorsRetained=False,
        rawInodesRetained=False,rawPathsRetained=False,rawPayloadRetained=False,cleanupError=False,
        allOwnedObjectsRetired=False,temporaryDirectoryRetired=False,closedDescriptors=0,
        stage="admission",outcome="host_posix_fallocate_blocked")
    owned=[];temp=None;images=model()
    actions=[];allocations=[];patches=[];sizes=[];zeros=[];offsets=[];hashes=[]
    full=compared=written=0
    def add(fd):
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec");return fd
    def snap(i):
        nonlocal full,compared
        ss=[];zz=[];pp=[];hh=[]
        for j,fd in enumerate([a,b]):
            st=os.fstat(fd)
            need(stat.S_ISREG(st.st_mode) and (st.st_dev,st.st_ino)==identity,"same_owned_file")
            need((st.st_mode,st.st_uid,st.st_gid)==metadata,"unchanged_metadata")
            need(fcntl.fcntl(fd,fcntl.F_GETFL)==flags[j] and not os.get_inheritable(fd),"unchanged_flags")
            got=os.pread(fd,len(images[i])+1,0)
            need(got==images[i] and st.st_size==len(got),"exact_file_image")
            ss.append(st.st_size);zz.append(got.count(0));pp.append(os.lseek(fd,0,os.SEEK_CUR));hh.append(sha(got))
            full+=1;compared+=len(got)
        need(ss==[SIZES[i]]*2 and zz==[ZEROS[i]]*2 and pp==POSITIONS,"exact_snapshot")
        sizes.append(ss[0]);zeros.append(zz[0]);offsets.append(pp);hashes.append(hh)
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(hasattr(os,"posix_fallocate"),"posix_fallocate_unavailable")
        runner=os.environ.get("RUNNER_TEMP");need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-posix-fallocate-",dir=runner)
        root=add(os.open(temp.name,os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC))
        a=add(os.open("file",os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_NOFOLLOW|os.O_CLOEXEC,0o600,dir_fd=root))
        need(os.write(a,images[0])==INITIAL,"fixture_write")
        b=add(os.open("file",os.O_RDONLY|os.O_NOFOLLOW|os.O_CLOEXEC,dir_fd=root))
        st=os.fstat(a);identity=(st.st_dev,st.st_ino);metadata=(st.st_mode,st.st_uid,st.st_gid)
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in [a,b]]
        need(os.lseek(a,POSITIONS[0],os.SEEK_SET)==POSITIONS[0] and os.lseek(b,POSITIONS[1],os.SEEK_SET)==POSITIONS[1],"initial_offsets")
        for kind,i in ACTIONS:
            r["stage"]=kind+"_"+str(i)
            if kind=="allocate":
                off,n=ALLOCATIONS[i]
                os.posix_fallocate(a,off,n);allocations.append([off,n])
            elif kind=="patch":
                seed,off,n=PATCHES[i]
                got=os.pwrite(a,data(seed,n),off);need(got==n,"exact_patch")
                written+=got;patches.append([seed,off,got])
            else:
                snap(i)
            actions.append([kind,i])
        ref=reference()
        need(actions==ACTIONS and allocations==ALLOCATIONS and patches==PATCHES and sizes==SIZES and zeros==ZEROS and
            offsets==ref["expectedOffsets"] and hashes==ref["expectedImageSha256"] and
            full==12 and compared==COMPARED and written==PATCHED,"exact_accounting")
        r.update(observedActions=actions,observedAllocationSpecs=allocations,observedPatchSpecs=patches,
            observedSizes=sizes,observedZeroCounts=zeros,observedOffsets=offsets,observedImageSha256=hashes,
            allocationCalls=len(allocations),patchCalls=len(patches),patchBytes=written,
            fullReadbacks=full,comparedBytes=compared,interiorAllocationPreservedDataVerified=True,
            exactLogicalExtensionVerified=True,zeroFilledGapVerified=True,
            postAllocationPatchVerified=True,sameFileVisibilityVerified=True,unchangedMetadataOffsetsFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_posix_fallocate_api_error",errno=ex.errno)
    finally:
        for fd in reversed(owned):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedDescriptors"]==3 and r["temporaryDirectoryRetired"] and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_posix_fallocate_oracle_pass",hostPosixFallocateVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostPosixFallocateVerified"] else 1)
    else: sys.exit(2)
