#!/usr/bin/env python3
"""Owned Linux file: punch ranges, preserve size, rewrite and observe exact bytes."""
import ctypes
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

SIZE=12401
FIRST=(1021,8237)
SECOND=(4128,23)
PATCH_AT=4109
PATCH_SIZE=73
OFFSETS=[47,113]
ZERO_COUNTS=[0,8237,8164,8187]
FALLOC_FL_KEEP_SIZE=1
FALLOC_FL_PUNCH_HOLE=2

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def reference():
    source=bytes((31*i+13)%251+1 for i in range(SIZE))
    patch=bytes((43*i+79)%251+1 for i in range(PATCH_SIZE))
    first=source[:FIRST[0]]+bytes(FIRST[1])+source[FIRST[0]+FIRST[1]:]
    rewritten=first[:PATCH_AT]+patch+first[PATCH_AT+PATCH_SIZE:]
    second=rewritten[:SECOND[0]]+bytes(SECOND[1])+rewritten[SECOND[0]+SECOND[1]:]
    return [source,first,rewritten,second],patch

def digest(data):
    return hashlib.sha256(data).hexdigest()

def matches(images,sizes,offsets,zeros):
    ref,_=reference()
    return images==[[x,x] for x in ref] and sizes==[[SIZE,SIZE]]*4 and offsets==[OFFSETS]*4 and zeros==[[z,z] for z in ZERO_COUNTS]

def self_test():
    images,patch=reference()
    assert len(images)==4 and all(len(x)==SIZE for x in images)
    assert images[0].count(0)==0 and len(patch)==73 and patch.count(0)==0
    assert images[1][:1021]==images[0][:1021] and images[1][9258:]==images[0][9258:]
    assert images[1][1021:9258]==bytes(8237)
    assert images[2][4109:4182]==patch and images[2][:4109]==images[1][:4109] and images[2][4182:]==images[1][4182:]
    assert images[3][4128:4151]==bytes(23) and images[3][4109:4128]==patch[:19] and images[3][4151:4182]==patch[42:]
    assert [x.count(0) for x in images]==ZERO_COUNTS
    good=[[x,x] for x in images]; sizes=[[SIZE,SIZE]]*4; offsets=[OFFSETS]*4; zeros=[[z,z] for z in ZERO_COUNTS]
    assert matches(good,sizes,offsets,zeros)
    assert not matches(good[:1]+[[images[1],images[0]]]+good[2:],sizes,offsets,zeros)
    assert not matches(good,sizes[:3]+[[SIZE-1,SIZE]],offsets,zeros)
    assert not matches(good,sizes,offsets[:2]+[[47,114]]+offsets[3:],zeros)
    assert not matches(good,sizes,offsets,zeros[:3]+[[8187,8164]])
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":12,"hostPunchHoleExecuted":False,
        "expectedSizePairs":sizes,"expectedOffsets":offsets,"expectedZeroCounts":zeros,
        "expectedImageSha256":[digest(x) for x in images],"expectedComparedBytes":SIZE*8,
        "expectedPunchRanges":[list(FIRST),list(SECOND)],"expectedPatchBytes":PATCH_SIZE},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_file_punch_hole_keep_size",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostPunchHoleVerified":False,
        "androidPunchHoleExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "physicalAllocationVerified":False,"crashPersistenceTested":False,"concurrentWritersTested":False,
        "crossFilesystemTested":False,"timingPerformanceVerified":False,"rawPathsRetained":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"cleanupError":False,
        "allOwnedObjectsRetired":False,"temporaryDirectoryRetired":False,"closedDescriptors":0,
        "stage":"admission","outcome":"host_punch_hole_blocked"}
    temp=None;fds=[];images=[];sizes=[];offsets=[];zeros=[];punches=[]
    expected,patch=reference()
    def snapshot():
        pair=[]; sp=[]; op=[]; zp=[]
        for fd in fds:
            data=os.pread(fd,SIZE,0)
            need(len(data)==SIZE,"short_read")
            pair.append(data);sp.append(os.fstat(fd).st_size)
            op.append(os.lseek(fd,0,os.SEEK_CUR));zp.append(data.count(0))
        stage=len(images)
        need(pair==[expected[stage]]*2 and sp==[SIZE,SIZE] and op==OFFSETS and zp==[ZERO_COUNTS[stage]]*2,"image_size_offset_mismatch")
        images.append(pair);sizes.append(sp);offsets.append(op);zeros.append(zp)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-hole-",dir=runner)
        path=os.path.join(temp.name,"synthetic.bin")
        fds.append(os.open(path,os.O_CREAT|os.O_EXCL|os.O_RDWR|os.O_CLOEXEC,0o600))
        need(os.write(fds[0],expected[0])==SIZE,"short_initial_write")
        fds.append(os.open(path,os.O_RDONLY|os.O_CLOEXEC))
        a,b=[os.fstat(fd) for fd in fds]
        need(stat.S_ISREG(a.st_mode) and (a.st_dev,a.st_ino)==(b.st_dev,b.st_ino),"owned_file_identity")
        for fd,offset in zip(fds,OFFSETS):
            need(os.lseek(fd,offset,os.SEEK_SET)==offset,"initial_offset")
        libc=ctypes.CDLL(None,use_errno=True)
        fallocate=getattr(libc,"fallocate",None)
        need(fallocate is not None,"fallocate_unavailable")
        fallocate.argtypes=[ctypes.c_int,ctypes.c_int,ctypes.c_longlong,ctypes.c_longlong]
        fallocate.restype=ctypes.c_int
        def punch(region):
            rc=fallocate(fds[0],FALLOC_FL_KEEP_SIZE|FALLOC_FL_PUNCH_HOLE,*region)
            if rc!=0:
                raise OSError(ctypes.get_errno(),"owned_punch_failed")
            punches.append(list(region))
        scope["stage"]="initial_image";snapshot()
        scope["stage"]="first_punch";punch(FIRST);snapshot()
        scope["stage"]="rewrite";need(os.pwrite(fds[0],patch,PATCH_AT)==PATCH_SIZE,"short_patch");snapshot()
        scope["stage"]="second_punch";punch(SECOND);snapshot()
        need(matches(images,sizes,offsets,zeros),"reference_trace_mismatch")
        scope.update({"observedPunchRanges":punches,"observedSizePairs":sizes,"observedOffsets":offsets,
            "observedZeroCounts":zeros,"observedImageSha256":[[digest(x) for x in pair] for pair in images],
            "expectedImageSha256":[digest(x) for x in expected],"patchBytes":PATCH_SIZE,
            "comparedBytes":sum(len(x) for pair in images for x in pair),
            "sameOwnedFileIndependentOpensVerified":True,"sizePreservedVerified":True,
            "offsetsPreservedVerified":True,"exactRangeZeroVerified":True,"outsideRangePreservedVerified":True,
            "rewriteInsidePunchedRangeVerified":True,"overlappingSecondPunchVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_file_os_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(fds):
            try:os.close(fd);scope["closedDescriptors"]+=1
            except OSError:scope["cleanupError"]=True
        if temp is not None:
            try:
                temp.cleanup();scope["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError:scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=not scope["cleanupError"] and scope["closedDescriptors"]==2 and scope["temporaryDirectoryRetired"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_punch_hole_oracle_pass","hostPunchHoleVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostPunchHoleVerified"] else 1)
    else:
        sys.exit(2)
