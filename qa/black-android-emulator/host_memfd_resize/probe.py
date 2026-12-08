#!/usr/bin/env python3
"""Owned Linux memfd resize, discarded-tail and zero-fill oracle."""
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys

SIZES=[160,320,73,320,379]
COUNTS=[160,320,73,320,379,23]
OFFSETS=[143,143,143,143,143,143,166]

def reference():
    initial=bytes((31*i+23)%256 for i in range(160))
    patch=bytes((19*i+57)%256 for i in range(27))
    prefix=initial[:73]
    grown=initial+bytes(160)
    regrown=prefix+bytes(247)
    final=prefix+bytes(279)+patch
    return [initial,grown,prefix,regrown,final,bytes(23)],patch

def digest(data):
    return hashlib.sha256(data).hexdigest()

def trace_matches(sizes,counts,offsets,hashes,eofs):
    images,_=reference()
    return (sizes==SIZES and counts==COUNTS and offsets==OFFSETS
            and hashes==[digest(x) for x in images] and eofs==2)

def self_test():
    images,patch=reference()
    hashes=[digest(x) for x in images]
    assert list(map(len,images))==COUNTS and sum(COUNTS)==1275
    assert images[1][:160]==images[0] and images[1][160:]==bytes(160)
    assert images[2]==images[0][:73] and any(images[0][73:])
    assert images[3]==images[2]+bytes(247) and images[3][73:160]!=images[0][73:]
    assert images[4][:320]==images[3] and images[4][320:352]==bytes(32) and images[4][352:]==patch
    assert trace_matches(SIZES,COUNTS,OFFSETS,hashes,2)
    assert not trace_matches(SIZES,COUNTS,OFFSETS,hashes[:3]+[hashes[1]]+hashes[4:],2)
    assert not trace_matches(SIZES,COUNTS,OFFSETS[:-1]+[143],hashes,2)
    assert not trace_matches(SIZES,COUNTS,OFFSETS,hashes,1)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":9,
        "expectedSizes":SIZES,"expectedReadCounts":COUNTS,"expectedOffsets":OFFSETS,
        "expectedComparedBytes":1275,"expectedImageSha256":hashes,
        "expectedEofChecks":2,"hostMemfdResizeExecuted":False},sort_keys=True))

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def admitted():
    return (os.environ.get("GITHUB_ACTIONS")=="true"
        and os.environ.get("GITHUB_REPOSITORY")=="alwansan/BO"
        and os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator"
        and os.environ.get("RUNNER_ENVIRONMENT")=="github-hosted"
        and platform.machine()=="x86_64" and os.geteuid()!=0)

def run(report):
    report["stage"]="host_admission"
    need(admitted(),"host_admission_rejected")
    need(all(hasattr(os,k) for k in ("memfd_create","MFD_CLOEXEC","ftruncate","pread","pwrite")),"required_api_missing")
    images,patch=reference()
    report["expectedImageSha256"]=[digest(x) for x in images]
    fd=duplicate=None

    def size(expected):
        a,b=os.fstat(fd),os.fstat(duplicate)
        report["observedSizes"].append(a.st_size)
        need(a.st_size==b.st_size==expected,"size_mismatch")

    def offset(expected):
        a,b=os.lseek(fd,0,os.SEEK_CUR),os.lseek(duplicate,0,os.SEEK_CUR)
        report["observedOffsets"].append(a)
        need(a==b==expected,"offset_mismatch")

    def compare(data,index):
        report["observedReadCounts"].append(len(data))
        report["observedImageSha256"].append(digest(data))
        need(data==images[index],"image_mismatch")
        report["comparedBytes"]+=len(data)

    def snapshot(index,expected_size):
        size(expected_size)
        compare(os.pread(duplicate,expected_size,0),index)
        offset(143)

    try:
        report["stage"]="owned_file"
        fd=os.memfd_create("black-synthetic-resize",os.MFD_CLOEXEC)
        duplicate=os.dup(fd)
        a,b=os.fstat(fd),os.fstat(duplicate)
        need(fd!=duplicate and stat.S_ISREG(a.st_mode) and stat.S_ISREG(b.st_mode)
             and (a.st_dev,a.st_ino)==(b.st_dev,b.st_ino)
             and not os.get_inheritable(fd) and not os.get_inheritable(duplicate),"file_identity_or_flags")
        report["duplicateIdentityVerified"]=True
        need(os.write(fd,images[0])==160 and os.lseek(fd,143,os.SEEK_SET)==143,"initial_data_or_seek")
        snapshot(0,160)
        report["stage"]="initial_growth"
        os.ftruncate(fd,320)
        snapshot(1,320)
        report["initialGrowthZeroFillVerified"]=True
        report["stage"]="shrink"
        os.ftruncate(duplicate,73)
        snapshot(2,73)
        need(os.read(duplicate,1)==b"","beyond_shrunk_eof_not_empty")
        report["eofChecks"]+=1
        offset(143)
        report["shrinkPreservedOffsetVerified"]=True
        report["stage"]="regrow"
        os.ftruncate(fd,320)
        snapshot(3,320)
        report["discardedTailNotRestoredVerified"]=True
        report["stage"]="positional_extension"
        need(os.pwrite(duplicate,patch,352)==27,"extension_write_incomplete")
        snapshot(4,379)
        report["gapZeroFilledAndPatchVerified"]=True
        need(os.pread(fd,1,379)==b"","positional_eof_not_empty")
        report["eofChecks"]+=1
        compare(os.read(fd,23),5)
        offset(166)
        report["sequentialReadAfterRegrowVerified"]=True
        need(trace_matches(report["observedSizes"],report["observedReadCounts"],
             report["observedOffsets"],report["observedImageSha256"],report["eofChecks"])
             and report["comparedBytes"]==1275 and report["observedImageSha256"]==report["expectedImageSha256"],"oracle_mismatch")
    finally:
        for obj in (duplicate,fd):
            if obj is not None:
                try:os.close(obj)
                except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not report["cleanupError"]
    need(report["allOwnedObjectsRetired"],"cleanup_not_verified")
    report["hostMemfdResizeVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_memfd_resize_zero_fill",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"stage":"not_started","outcome":"not_started",
        "observedSizes":[],"observedReadCounts":[],"observedOffsets":[],"observedImageSha256":[],
        "expectedImageSha256":[],"comparedBytes":0,"eofChecks":0,"duplicateIdentityVerified":False,
        "initialGrowthZeroFillVerified":False,"shrinkPreservedOffsetVerified":False,
        "discardedTailNotRestoredVerified":False,"gapZeroFilledAndPatchVerified":False,
        "sequentialReadAfterRegrowVerified":False,"allOwnedObjectsRetired":False,"cleanupError":False,
        "hostMemfdResizeVerified":False,"androidFileResizeExecuted":False,"mappedResizeTested":False,
        "diskPersistenceVerified":False,"concurrentWritersTested":False,"physicalAllocationVerified":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,"rawPayloadRetained":False,
        "privateAssetsUsed":False,"externalNetworkUsed":False,"emulatorExecuted":False,
        "sdkProvisionAttempted":False,"packageInstallAttempted":False,"permissionsChanged":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_memfd_resize_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_memfd_resize_oracle_pass":report["hostMemfdResizeVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostMemfdResizeVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
