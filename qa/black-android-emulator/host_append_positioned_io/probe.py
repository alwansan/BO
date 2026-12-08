#!/usr/bin/env python3
"""Owned Linux O_APPEND versus ordinary positioned I/O, no flag mutation."""
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

SIZES=[64,77,77,88,88,105]
OFFSETS=[[12,5],[12,77],[19,77],[19,77],[19,77],[19,105]]
COUNTS=[13,7,11,9,17]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def pattern(n,step,seed):
    return bytes((step*i+seed)%256 for i in range(n))

def reference():
    initial=pattern(64,23,19)
    r1,p1,r2,p2,r3=[pattern(n,step,seed) for n,step,seed in
                    [(13,31,41),(7,17,61),(11,37,83),(9,43,103),(17,47,127)]]
    a=initial+r1
    b=a[:12]+p1+a[19:]
    c=b+r2
    d=c[:40]+p2+c[49:]
    e=d+r3
    return [initial,a,b,c,d,e],[r1,p1,r2,p2,r3]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def matches(counts,sizes,offsets,images,flags):
    expected,_=reference()
    return (counts==COUNTS and sizes==SIZES and offsets==OFFSETS
            and images==expected and flags==[[False,True]]*6)

def self_test():
    images,writes=reference()
    assert list(map(len,images))==SIZES and list(map(len,writes))==COUNTS
    assert sum(SIZES)==499 and sum(COUNTS)==57 and sum(COUNTS[::2])==41
    assert images[1]==images[0]+writes[0]
    assert images[2]==images[1][:12]+writes[1]+images[1][19:]
    assert images[3]==images[2]+writes[2]
    assert images[4]==images[3][:40]+writes[3]+images[3][49:]
    assert images[5]==images[4]+writes[4]
    assert matches(COUNTS,SIZES,OFFSETS,images,[[False,True]]*6)
    assert not matches(COUNTS,SIZES,OFFSETS[:3]+[[19,88]]+OFFSETS[4:],images,[[False,True]]*6)
    assert not matches(COUNTS,SIZES,OFFSETS,images[:3]+[images[2][:2]+writes[2]+images[2][13:]]+images[4:],[[False,True]]*6)
    assert not matches(COUNTS,SIZES,OFFSETS,images,[[False,True]]*5+[[False,False]])
    assert not matches(COUNTS,SIZES,OFFSETS,images[:-1]+[images[-1][:-1]+bytes([images[-1][-1]^1])],[[False,True]]*6)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":12,
        "expectedWriteCounts":COUNTS,"expectedSizes":SIZES,"expectedOffsets":OFFSETS,
        "expectedAppendFlags":[[False,True]]*6,"expectedImageSha256":[digest(x) for x in images],
        "expectedComparedBytes":499,"expectedWrittenBytes":57,"expectedAppendedBytes":41,
        "expectedOverwrittenBytes":16,"hostAppendPositionedIoExecuted":False},sort_keys=True))

def admitted():
    return (os.environ.get("GITHUB_ACTIONS")=="true"
        and os.environ.get("GITHUB_REPOSITORY")=="alwansan/BO"
        and os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator"
        and os.environ.get("RUNNER_ENVIRONMENT")=="github-hosted"
        and platform.machine()=="x86_64" and os.geteuid()!=0)

def run(report):
    report["stage"]="host_admission"
    need(admitted(),"host_admission_rejected")
    need(all(hasattr(os,k) for k in ("pwrite","pread","O_APPEND","O_CLOEXEC","O_NOFOLLOW"))
         and hasattr(fcntl,"F_GETFL"),"required_api_missing")
    root=os.environ.get("RUNNER_TEMP")
    need(bool(root) and os.path.isabs(root) and os.path.isdir(root),"runner_temp_unavailable")
    expected,writes=reference()
    report["expectedImageSha256"]=[digest(x) for x in expected]
    tmp=None
    normal=append=None
    images=[]

    def snapshot(index):
        size=os.fstat(normal).st_size
        other=os.fstat(append)
        data=os.pread(normal,SIZES[index]+1,0)
        offsets=[os.lseek(fd,0,os.SEEK_CUR) for fd in (normal,append)]
        flags=[bool(fcntl.fcntl(fd,fcntl.F_GETFL)&os.O_APPEND) for fd in (normal,append)]
        report["observedSizes"].append(size)
        report["observedOffsets"].append(offsets)
        report["observedAppendFlags"].append(flags)
        report["observedImageSha256"].append(digest(data))
        need(size==other.st_size==SIZES[index] and data==expected[index]
             and offsets==OFFSETS[index] and flags==[False,True],"image_size_offset_or_flag_mismatch")
        images.append(data)
        report["comparedBytes"]+=len(data)

    def write(index,fd,position=None):
        data=writes[index]
        n=os.write(fd,data) if position is None else os.pwrite(fd,data,position)
        report["observedWriteCounts"].append(n)
        need(n==COUNTS[index],"write_count_mismatch")
        report["writtenBytes"]+=n
        snapshot(index+1)
        if index in (0,2,4):
            report["appendedBytes"]+=n
        else:
            report["overwrittenBytes"]+=n

    try:
        report["stage"]="owned_file"
        tmp=tempfile.TemporaryDirectory(prefix="black-append-io-",dir=root)
        path=Path(tmp.name)/"owned.bin"
        flags=os.O_RDWR|os.O_CLOEXEC|os.O_NOFOLLOW
        normal=os.open(path,flags|os.O_CREAT|os.O_EXCL,0o600)
        need(os.write(normal,expected[0])==64,"initial_write")
        append=os.open(path,flags|os.O_APPEND)
        a,b=os.fstat(normal),os.fstat(append)
        need(normal!=append and stat.S_ISREG(a.st_mode) and stat.S_ISREG(b.st_mode)
             and (a.st_dev,a.st_ino)==(b.st_dev,b.st_ino) and a.st_nlink==b.st_nlink==1
             and not os.get_inheritable(normal) and not os.get_inheritable(append),"owned_file_identity_or_flags")
        report["sameOwnedFileIndependentOpensVerified"]=True
        need(os.lseek(normal,12,os.SEEK_SET)==12 and os.lseek(append,5,os.SEEK_SET)==5,"initial_seek")
        snapshot(0)

        report["stage"]="append_write_after_seek"
        write(0,append)
        report["appendWriteIgnoresSeekVerified"]=True

        report["stage"]="normal_write"
        write(1,normal)
        report["ordinaryWriteUsesOwnOffsetVerified"]=True

        report["stage"]="linux_append_pwrite"
        # Linux pwrite with O_APPEND writes at EOF despite the explicit offset.
        # This is intentionally Linux-specific, not portable POSIX semantics.
        write(2,append,2)
        report["linuxAppendPwriteAtEofVerified"]=True
        report["appendPwritePreservesCurrentOffsetVerified"]=True

        report["stage"]="normal_pwrite"
        write(3,normal,40)
        report["ordinaryPwriteUsesExplicitOffsetVerified"]=True
        report["ordinaryPwritePreservesCurrentOffsetVerified"]=True

        report["stage"]="append_after_second_seek"
        need(os.lseek(append,3,os.SEEK_SET)==3,"second_seek")
        write(4,append)
        report["secondAppendUsesCurrentEofVerified"]=True
        report["independentOffsetsAndFlagsVerified"]=True
        need(matches(report["observedWriteCounts"],report["observedSizes"],report["observedOffsets"],
                     images,report["observedAppendFlags"])
             and report["comparedBytes"]==499 and report["writtenBytes"]==57
             and report["appendedBytes"]==41 and report["overwrittenBytes"]==16
             and report["observedImageSha256"]==report["expectedImageSha256"],"oracle_mismatch")
    finally:
        for fd in (append,normal):
            if fd is not None:
                try:
                    os.close(fd)
                    report["closedDescriptors"]+=1
                except OSError:report["cleanupError"]=True
        if tmp is not None:
            try:
                tmp.cleanup()
                report["temporaryDirectoryRetired"]=not os.path.lexists(tmp.name)
            except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not report["cleanupError"] and report["temporaryDirectoryRetired"] and report["closedDescriptors"]==2
    need(report["allOwnedObjectsRetired"],"cleanup_not_verified")
    report["hostAppendPositionedIoVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_append_positioned_io",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"stage":"not_started","outcome":"not_started",
        "observedWriteCounts":[],"observedSizes":[],"observedOffsets":[],"observedAppendFlags":[],
        "observedImageSha256":[],"expectedImageSha256":[],"comparedBytes":0,"writtenBytes":0,
        "appendedBytes":0,"overwrittenBytes":0,"closedDescriptors":0,"sameOwnedFileIndependentOpensVerified":False,
        "appendWriteIgnoresSeekVerified":False,"ordinaryWriteUsesOwnOffsetVerified":False,
        "linuxAppendPwriteAtEofVerified":False,"appendPwritePreservesCurrentOffsetVerified":False,
        "ordinaryPwriteUsesExplicitOffsetVerified":False,"ordinaryPwritePreservesCurrentOffsetVerified":False,
        "secondAppendUsesCurrentEofVerified":False,"independentOffsetsAndFlagsVerified":False,
        "temporaryDirectoryRetired":False,"allOwnedObjectsRetired":False,"cleanupError":False,
        "hostAppendPositionedIoVerified":False,"androidAppendPositionedIoExecuted":False,
        "portablePosixBehaviorVerified":False,"concurrentWritersTested":False,"atomicAppendUnderConcurrencyVerified":False,
        "statusFlagsChangedAfterOpen":False,"crashPersistenceTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPathsRetained":False,"rawPayloadRetained":False,
        "privateAssetsUsed":False,"externalNetworkUsed":False,"emulatorExecuted":False,
        "sdkProvisionAttempted":False,"packageInstallAttempted":False,"permissionsChanged":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_append_positioned_io_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_append_positioned_io_oracle_pass":report["hostAppendPositionedIoVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostAppendPositionedIoVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
