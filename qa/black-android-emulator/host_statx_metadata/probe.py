#!/usr/bin/env python3
"""Compare Linux statx basic metadata on owned synthetic files only."""
import ctypes as C
import fcntl
import hashlib
import json
import os
import platform
import stat
import struct
import sys
import tempfile
from pathlib import Path

BASIC=0x7ff
EMPTY=0x1000
NOFOLLOW=0x100
VIEWS=["a-relative","a-descriptor","b-relative","b-descriptor","alias-follow","alias-nofollow"]
ROWS=[[97,97,83,83,97,1],[120,120,83,83,120,1],[120,120,83,83,120,1]]
GROUPS=[0,0,1,1,0,2]
TYPES=["regular"]*5+["symlink"]
OFFSETS=[11,29]
COMPARED=586

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def digest(b):
    return hashlib.sha256(b).hexdigest()

def model():
    a=data(17,97); b=data(59,83)
    return [(a,b),(a+data(113,23),b),(a+data(113,23),b[:19]+data(149,13)+b[32:])]

def reference():
    images=model()
    return dict(expectedViews=VIEWS,expectedSizes=ROWS,expectedIdentityGroups=[GROUPS]*3,
        expectedTypes=[TYPES]*3,expectedOffsets=[OFFSETS]*3,
        expectedMetadataComparisons=18,expectedFullReadbacks=6,expectedComparedBytes=COMPARED,
        expectedImageSha256=[[digest(x) for x in pair] for pair in images],
        expectedClosedDescriptors=3,expectedPatchBytes=[23,13])

def self_test():
    images=model();r=reference()
    assert len(images)==3
    assert len(VIEWS)==6 and len(set(VIEWS))==6
    assert len(GROUPS)==6 and len(set(GROUPS))==3
    assert GROUPS==[0,0,1,1,0,2]
    assert TYPES==["regular"]*5+["symlink"]
    assert ROWS==[[len(a),len(a),len(b),len(b),len(a),1] for a,b in images]
    assert images[1][0][:97]==images[0][0]
    assert images[1][0][97:]==data(113,23)
    assert images[1][1]==images[0][1]
    assert images[2][0]==images[1][0]
    assert images[2][1][19:32]==data(149,13)
    assert images[2][1][:19]==images[1][1][:19] and images[2][1][32:]==images[1][1][32:]
    assert sum(len(x) for pair in images for x in pair)==586
    assert r["expectedMetadataComparisons"]==3*len(VIEWS) and r["expectedFullReadbacks"]==3*2
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=14,hostStatxMetadataExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_statx_metadata",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostStatxMetadataVerified=False,androidStatxMetadataExecuted=False,emulatorExecuted=False,
        guestBootObserved=False,nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,
        historicalRootCauseVerified=False,externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,
        packageInstallAttempted=False,sdkProvisionAttempted=False,concurrentMutationTested=False,
        crossFilesystemTested=False,crashPersistenceTested=False,timingPerformanceVerified=False,
        extendedStatxFieldsTested=False,rawDescriptorsRetained=False,rawInodesRetained=False,rawPathsRetained=False,
        rawTimestampsRetained=False,rawOwnerIdsRetained=False,rawPayloadRetained=False,cleanupError=False,
        allOwnedObjectsRetired=False,temporaryDirectoryRetired=False,closedDescriptors=0,
        stage="admission",outcome="host_statx_metadata_blocked")
    owned=[];temp=None; rows=[]; groups=[]; types=[]; offsets=[]; hashes=[]; masks=[]
    comparisons=0; compared=0; patches=[]; images=model()
    def add(fd):
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec");return fd
    def observed(dirfd,path,flags,expected):
        nonlocal comparisons
        # Linux UAPI statx is 256 bytes; the basic fields have fixed offsets.
        buf=C.create_string_buffer(256)
        if statx(dirfd,path,flags,BASIC,C.byref(buf))!=0:
            raise OSError(C.get_errno(),"statx")
        b=buf.raw
        u32=lambda off:struct.unpack_from("<I",b,off)[0]
        u64=lambda off:struct.unpack_from("<Q",b,off)[0]
        ts=lambda off:struct.unpack_from("<q",b,off)[0]*1000000000+u32(off+8)
        mode=struct.unpack_from("<H",b,28)[0]
        need(u32(0)&BASIC==BASIC,"basic_mask")
        need((u32(4),u32(16),u32(20),u32(24),mode,u64(32),u64(40),u64(48))==
            (expected.st_blksize,expected.st_nlink,expected.st_uid,expected.st_gid,expected.st_mode,
             expected.st_ino,expected.st_size,expected.st_blocks),"basic_fields")
        need((ts(64),ts(96),ts(112))==(expected.st_atime_ns,expected.st_ctime_ns,expected.st_mtime_ns),"timestamp_parity")
        need((u32(136),u32(140),u32(128),u32(132))==
            (os.major(expected.st_dev),os.minor(expected.st_dev),os.major(expected.st_rdev),os.minor(expected.st_rdev)),"device_parity")
        comparisons+=1
        return ((u32(136),u32(140),u64(32)),u64(40),"symlink" if stat.S_ISLNK(mode) else "regular" if stat.S_ISREG(mode) else "other",u32(0)&BASIC)
    def snap(i):
        nonlocal compared
        spec=[(root,b"a",0,os.stat("a",dir_fd=root)),(a,b"",EMPTY,os.fstat(a)),
            (root,b"b",0,os.stat("b",dir_fd=root)),(b,b"",EMPTY,os.fstat(b)),
            (root,b"l",0,os.stat("l",dir_fd=root)),(root,b"l",NOFOLLOW,os.stat("l",dir_fd=root,follow_symlinks=False))]
        results=[observed(*item) for item in spec]
        ids=[]; g=[]
        for ident,_,_,_ in results:
            if ident not in ids: ids.append(ident)
            g.append(ids.index(ident))
        z=[x[1] for x in results];t=[x[2] for x in results];m=[x[3] for x in results]
        need(g==GROUPS and z==ROWS[i] and t==TYPES and m==[BASIC]*6,"normalized_metadata")
        o=[os.lseek(fd,0,os.SEEK_CUR) for fd in [a,b]]
        need(o==OFFSETS,"unchanged_offsets")
        need([fcntl.fcntl(fd,fcntl.F_GETFL) for fd in [root,a,b]]==initial_flags,"unchanged_status_flags")
        hs=[]
        for fd,want in zip([a,b],images[i]):
            got=os.pread(fd,len(want)+1,0);need(got==want,"exact_file_image")
            hs.append(digest(got));compared+=len(got)
        rows.append(z);groups.append(g);types.append(t);masks.append(m);offsets.append(o);hashes.append(hs)
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"] and sys.byteorder=="little","unsupported_host_scope")
        need(C.sizeof(C.c_void_p)==8 and C.sizeof(C.c_long)==8,"unsupported_abi")
        libc=C.CDLL(None,use_errno=True);need(hasattr(libc,"statx"),"statx_unavailable")
        statx=libc.statx;statx.argtypes=[C.c_int,C.c_char_p,C.c_int,C.c_uint,C.c_void_p];statx.restype=C.c_int
        runner=os.environ.get("RUNNER_TEMP");need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-statx-",dir=runner)
        root=add(os.open(temp.name,os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC))
        flags=os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_NOFOLLOW|os.O_CLOEXEC
        a=add(os.open("a",flags,0o600,dir_fd=root));b=add(os.open("b",flags,0o600,dir_fd=root))
        need(os.write(a,images[0][0])==97 and os.write(b,images[0][1])==83,"fixture_write")
        os.symlink("a","l",dir_fd=root)
        initial_flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in [root,a,b]]
        need(os.lseek(a,11,os.SEEK_SET)==11 and os.lseek(b,29,os.SEEK_SET)==29,"initial_offsets")
        r["stage"]="initial_snapshot";snap(0)
        r["stage"]="append_snapshot";patches.append(os.pwrite(a,data(113,23),97));need(patches[-1]==23,"append");snap(1)
        r["stage"]="overwrite_snapshot";patches.append(os.pwrite(b,data(149,13),19));need(patches[-1]==13,"patch");snap(2)
        ref=reference();need(comparisons==18 and compared==586 and hashes==ref["expectedImageSha256"],"exact_accounting")
        r.update(observedViews=VIEWS,observedSizes=rows,observedIdentityGroups=groups,observedTypes=types,
            observedBasicMasks=masks,observedOffsets=offsets,observedImageSha256=hashes,metadataComparisons=comparisons,
            fullReadbacks=6,comparedBytes=compared,patchBytes=patches,basicFieldParityVerified=True,
            descriptorEmptyPathVerified=True,relativeDirectoryLookupVerified=True,symlinkFollowNoFollowVerified=True,
            timestampDeviceParityVerified=True,unchangedOffsetsStatusFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_statx_api_error",errno=ex.errno)
    finally:
        for fd in reversed(owned):
            try:
                os.close(fd);r["closedDescriptors"]+=1
            except OSError:
                r["cleanupError"]=True
        if temp is not None:
            try:
                temp.cleanup();r["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError:
                r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedDescriptors"]==3 and r["temporaryDirectoryRetired"] and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_statx_metadata_oracle_pass",hostStatxMetadataVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostStatxMetadataVerified"] else 1)
    else:
        sys.exit(2)
