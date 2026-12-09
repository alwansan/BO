#!/usr/bin/env python3
"""Positive Linux openat2 resolution on owned relative paths only."""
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

SYS_OPENAT2=437  # Linux x86_64 only
NO_XDEV=1
NO_MAGICLINKS=2
NO_SYMLINKS=4
BENEATH=8
IN_ROOT=16
# Labels are logical fixture slots, not retained raw runtime paths.
SPECS=[("a","direct-a",0,BENEATH|NO_SYMLINKS),
       ("sub/b","direct-b",1,BENEATH|NO_SYMLINKS),
       ("alias","alias-b",1,BENEATH|NO_MAGICLINKS),
       ("sub/../a","parent-a",0,BENEATH|NO_SYMLINKS),
       ("a","in-root-a",0,IN_ROOT|NO_SYMLINKS),
       ("sub/b","same-mount-b",1,BENEATH|NO_XDEV)]
SLOTS=[0,1,1,0,0,1]
OFFSETS=[7,11,13,17,19,23]
PATCH_OFFSET=19
PATCH_BYTES=13
COMPARED=1170  # 1080 full-image bytes + 90 sequential prefix bytes

class Blocked(Exception):
    pass

class OpenHow(C.Structure):
    _fields_=[("flags",C.c_uint64),("mode",C.c_uint64),("resolve",C.c_uint64)]

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def digest(b):
    return hashlib.sha256(b).hexdigest()

def model():
    a=data(17,97);b=data(59,83)
    patched=b[:PATCH_OFFSET]+data(113,PATCH_BYTES)+b[PATCH_OFFSET+PATCH_BYTES:]
    return [[a,b],[a,patched]]

def reference():
    images=model()
    return dict(expectedLabels=[x[1] for x in SPECS],expectedResolveMasks=[x[3] for x in SPECS],
        expectedIdentityGroups=SLOTS,expectedSizes=[[len(row[x]) for x in SLOTS] for row in images],
        expectedImageSha256=[[digest(row[x]) for x in SLOTS] for row in images],
        expectedOffsets=[OFFSETS]*2,expectedOpenCalls=6,expectedFullReadbacks=12,
        expectedSequentialReads=6,expectedSequentialBytes=sum(OFFSETS),expectedComparedBytes=COMPARED,
        expectedPatchBytes=PATCH_BYTES,expectedClosedDescriptors=9)

def self_test():
    images=model();ref=reference()
    assert len(SPECS)==6
    assert len(set(x[1] for x in SPECS))==6
    assert all(not x[0].startswith("/") for x in SPECS)
    assert [x[2] for x in SPECS]==SLOTS
    assert SLOTS.count(0)==SLOTS.count(1)==3
    assert [x[3] for x in SPECS]==[12,12,10,12,20,9]
    assert all(not (x[3]&BENEATH and x[3]&IN_ROOT) for x in SPECS)
    assert ref["expectedSizes"]==[[97,83,83,97,97,83]]*2
    assert images[0][0]==images[1][0]
    assert images[0][1][:19]==images[1][1][:19] and images[0][1][32:]==images[1][1][32:]
    assert images[1][1][19:32]==data(113,13)
    assert images[0][1]!=images[1][1]
    assert sum(OFFSETS)==90 and all(0<n<83 for n in OFFSETS)
    assert sum(len(row[x]) for row in images for x in SLOTS)+sum(OFFSETS)==COMPARED
    print(json.dumps(dict(ref,oracleSelfTestPassed=True,fixtureAssertions=14,hostOpenat2PositiveExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_openat2_positive",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostOpenat2PositiveVerified=False,androidOpenat2PositiveExecuted=False,emulatorExecuted=False,
        guestBootObserved=False,nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,
        historicalRootCauseVerified=False,externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,
        packageInstallAttempted=False,sdkProvisionAttempted=False,deniedOperationsTested=False,
        escapePreventionVerified=False,concurrentMutationTested=False,crossFilesystemTested=False,
        crashPersistenceTested=False,timingPerformanceVerified=False,rawDescriptorsRetained=False,
        rawInodesRetained=False,rawPathsRetained=False,rawPayloadRetained=False,cleanupError=False,
        allOwnedObjectsRetired=False,temporaryDirectoryRetired=False,closedDescriptors=0,
        stage="admission",outcome="host_openat2_positive_blocked")
    owned=[];temp=None;fds=[];groups=[];masks=[];labels=[];sizes=[];hashes=[];positions=[]
    sequential=0;compared=0;calls=0;images=model()
    def add(fd):
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec");return fd
    def ident(fd):
        st=os.fstat(fd);need(stat.S_ISREG(st.st_mode),"regular_file")
        return st.st_dev,st.st_ino
    def snap(i):
        nonlocal compared
        z=[];h=[];o=[]
        for j,fd in enumerate(fds):
            need(ident(fd)==ids[SLOTS[j]],"identity")
            need(fcntl.fcntl(fd,fcntl.F_GETFL)==initial_flags[j],"status_flags")
            st=os.fstat(fd);want=images[i][SLOTS[j]]
            need(st.st_size==len(want),"size")
            got=os.pread(fd,len(want)+1,0);need(got==want,"exact_image")
            z.append(st.st_size);h.append(digest(got));compared+=len(got)
            o.append(os.lseek(fd,0,os.SEEK_CUR))
        need(o==OFFSETS,"independent_offsets")
        sizes.append(z);hashes.append(h);positions.append(o)
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"] and sys.byteorder=="little","unsupported_host_scope")
        need(C.sizeof(C.c_void_p)==8 and C.sizeof(C.c_long)==8 and C.sizeof(OpenHow)==24,"unsupported_abi")
        libc=C.CDLL(None,use_errno=True);need(hasattr(libc,"syscall"),"syscall_unavailable")
        syscall=libc.syscall;syscall.restype=C.c_long
        runner=os.environ.get("RUNNER_TEMP");need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-openat2-",dir=runner)
        root=add(os.open(temp.name,os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC))
        os.mkdir("sub",dir_fd=root)
        setup=os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_NOFOLLOW|os.O_CLOEXEC
        a=add(os.open("a",setup,0o600,dir_fd=root));b=add(os.open("sub/b",setup,0o600,dir_fd=root))
        need(os.write(a,images[0][0])==97 and os.write(b,images[0][1])==83,"fixture_write")
        os.symlink("sub/b","alias",dir_fd=root)
        ids=[ident(a),ident(b)];need(ids[0]!=ids[1] and ids[0][0]==ids[1][0]==os.fstat(root).st_dev,"owned_identity")
        for j,(path,label,slot,mask) in enumerate(SPECS):
            r["stage"]="open_"+str(j)
            how=OpenHow(os.O_RDONLY|os.O_CLOEXEC,0,mask)
            fd=syscall(C.c_long(SYS_OPENAT2),C.c_int(root),C.c_char_p(path.encode()),C.byref(how),C.c_size_t(C.sizeof(how)))
            if fd<0: raise OSError(C.get_errno(),"openat2")
            fd=add(int(fd));fds.append(fd);calls+=1
            need(ident(fd)==ids[slot] and os.lseek(fd,0,os.SEEK_CUR)==0,"fresh_owned_description")
            need(fcntl.fcntl(fd,fcntl.F_GETFL)&os.O_ACCMODE==os.O_RDONLY,"read_only")
            groups.append(ids.index(ident(fd)));labels.append(label);masks.append(mask)
        initial_flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        r["stage"]="sequential_reads"
        for j,fd in enumerate(fds):
            need(os.lseek(fd,0,os.SEEK_CUR)==0,"other_open_did_not_advance")
            got=os.read(fd,OFFSETS[j]);need(got==images[0][SLOTS[j]][:OFFSETS[j]],"prefix")
            compared+=len(got);sequential+=len(got)
        r["stage"]="initial_snapshot";snap(0)
        r["stage"]="patch_snapshot";need(os.pwrite(b,data(113,PATCH_BYTES),PATCH_OFFSET)==PATCH_BYTES,"valid_patch");snap(1)
        ref=reference()
        need(calls==6 and groups==SLOTS and sizes==ref["expectedSizes"] and hashes==ref["expectedImageSha256"] and compared==COMPARED and sequential==90,"exact_accounting")
        r.update(observedLabels=labels,observedResolveMasks=masks,observedIdentityGroups=groups,observedSizes=sizes,
            observedImageSha256=hashes,observedOffsets=positions,openCalls=calls,fullReadbacks=12,
            sequentialReads=6,sequentialBytes=sequential,comparedBytes=compared,patchBytes=PATCH_BYTES,
            positiveResolutionVerified=True,independentOffsetsVerified=True,aliasIdentityVerified=True,
            sameObjectPatchVisibilityVerified=True,unchangedStatusFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_openat2_api_error",errno=ex.errno)
    finally:
        for fd in reversed(owned):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedDescriptors"]==9 and r["temporaryDirectoryRetired"] and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_openat2_positive_oracle_pass",hostOpenat2PositiveVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostOpenat2PositiveVerified"] else 1)
    else: sys.exit(2)
