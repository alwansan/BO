#!/usr/bin/env python3
"""Linux flock ownership, duplicate lifetime and shared/exclusive compatibility."""
import errno
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

TRACE=[
 ["A","EX","acquired"],["B","EX","blocked"],["C","SH","blocked"],
 ["A","CLOSE","closed"],["B","EX","blocked"],["D","CLOSE","closed"],
 ["B","EX","acquired"],["C","SH","blocked"],["B","UN","released"],
 ["B","SH","acquired"],["C","SH","acquired"],["E","EX","blocked"],
 ["B","UN","released"],["E","EX","blocked"],["C","UN","released"],
 ["E","EX","acquired"],["E","UN","released"]]
OFFSETS=[[11,11,0,0,0],[29,29,0,0,0]]

def reference():
    return bytes((31*i+41)%256 for i in range(96))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def trace_matches(trace,offsets,payload):
    return trace==TRACE and offsets==OFFSETS and payload==reference()

def self_test():
    payload=reference()
    assert len(payload)==96 and payload[:3]==bytes((41,72,103))
    assert len(TRACE)==17 and sum(r[2]=="blocked" for r in TRACE)==6
    assert sum(r[2]=="acquired" and r[1]=="EX" for r in TRACE)==3
    assert sum(r[2]=="acquired" and r[1]=="SH" for r in TRACE)==2
    assert sum(r[2]=="released" for r in TRACE)==4 and sum(r[2]=="closed" for r in TRACE)==2
    assert trace_matches(TRACE,OFFSETS,payload)
    assert not trace_matches(TRACE[:4]+[["B","EX","acquired"]]+TRACE[5:],OFFSETS,payload)
    assert not trace_matches(TRACE[:13]+[["E","EX","acquired"]]+TRACE[14:],OFFSETS,payload)
    assert not trace_matches(TRACE,[[11,11,0,0,0],[29,11,0,0,0]],payload)
    assert not trace_matches(TRACE,OFFSETS,payload[:-1]+bytes([payload[-1]^1]))
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":10,
        "expectedTrace":TRACE,"expectedOffsets":OFFSETS,"expectedComparedBytes":96,
        "expectedPayloadSha256":digest(payload),"expectedBlocked":6,
        "expectedExclusiveAcquired":3,"expectedSharedAcquired":2,
        "expectedUnlocks":4,"expectedWriterCloses":2,"hostFlockDescriptionExecuted":False},sort_keys=True))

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
    need(all(hasattr(fcntl,k) for k in ("flock","LOCK_EX","LOCK_SH","LOCK_UN","LOCK_NB"))
         and hasattr(os,"O_NOFOLLOW") and hasattr(os,"pread"),"required_api_missing")
    root=os.environ.get("RUNNER_TEMP")
    need(bool(root) and os.path.isabs(root) and os.path.isdir(root),"runner_temp_unavailable")
    payload=reference()
    report["expectedPayloadSha256"]=digest(payload)
    tmp=None
    fds={}
    path=None

    def observe(row):
        report["observedTrace"].append(row)
        idx=len(report["observedTrace"])-1
        need(idx<len(TRACE) and row==TRACE[idx],"lock_trace_mismatch")

    def lock(name,mode):
        flag=fcntl.LOCK_EX if mode=="EX" else fcntl.LOCK_SH
        try:
            fcntl.flock(fds[name],flag|fcntl.LOCK_NB)
        except OSError as exc:
            if exc.errno not in (errno.EAGAIN,errno.EWOULDBLOCK):
                raise
            report["blockedAttempts"]+=1
            observe([name,mode,"blocked"])
            return
        report["exclusiveAcquired" if mode=="EX" else "sharedAcquired"]+=1
        observe([name,mode,"acquired"])

    def unlock(name):
        fcntl.flock(fds[name],fcntl.LOCK_UN)
        report["unlocks"]+=1
        observe([name,"UN","released"])

    def close_owned(name):
        fd=fds.pop(name)
        os.close(fd)
        report["ownerCloseEvents"]+=1
        observe([name,"CLOSE","closed"])

    def offsets(expected):
        observed=[os.lseek(fds[k],0,os.SEEK_CUR) for k in ("A","D","B","C","E")]
        report["observedOffsets"].append(observed)
        need(observed==expected,"file_description_offset_mismatch")

    try:
        report["stage"]="owned_file"
        tmp=tempfile.TemporaryDirectory(prefix="black-flock-",dir=root)
        path=Path(tmp.name)/"synthetic.bin"
        flags=os.O_RDWR|os.O_CLOEXEC|os.O_NOFOLLOW
        fds["A"]=os.open(path,flags|os.O_CREAT|os.O_EXCL,0o600)
        need(os.write(fds["A"],payload)==len(payload),"initial_write_incomplete")
        need(os.lseek(fds["A"],11,os.SEEK_SET)==11,"initial_seek")
        fds["D"]=os.dup(fds["A"])
        for name in ("B","C","E"):
            fds[name]=os.open(path,flags)
        states=[os.fstat(fd) for fd in fds.values()]
        need(len(set(fds.values()))==5 and all(stat.S_ISREG(s.st_mode) and s.st_size==96 for s in states)
             and len({(s.st_dev,s.st_ino) for s in states})==1
             and all(not os.get_inheritable(fd) for fd in fds.values()),"file_identity_or_flags")
        report["ownedFileIdentityVerified"]=True
        offsets(OFFSETS[0])
        need(os.lseek(fds["D"],29,os.SEEK_SET)==29,"duplicate_seek")
        offsets(OFFSETS[1])
        report["duplicateAndIndependentOffsetsVerified"]=True

        report["stage"]="exclusive_and_duplicate_lifetime"
        lock("A","EX")
        lock("B","EX")
        lock("C","SH")
        close_owned("A")
        lock("B","EX")
        report["duplicateRetainsExclusiveVerified"]=True
        close_owned("D")
        lock("B","EX")
        report["lastDuplicateCloseReleasesVerified"]=True
        lock("C","SH")
        unlock("B")

        report["stage"]="shared_compatibility"
        lock("B","SH")
        lock("C","SH")
        report["independentSharedCoexistenceVerified"]=True
        lock("E","EX")
        unlock("B")
        lock("E","EX")
        report["remainingSharedBlocksExclusiveVerified"]=True
        unlock("C")
        lock("E","EX")
        report["allSharedReleasedAllowsExclusiveVerified"]=True
        unlock("E")

        report["stage"]="content_readback"
        after=os.pread(fds["E"],96,0)
        report["comparedBytes"]=len(after)
        report["observedPayloadSha256"]=digest(after)
        need(os.fstat(fds["E"]).st_size==96 and os.lseek(fds["E"],0,os.SEEK_CUR)==0
             and trace_matches(report["observedTrace"],report["observedOffsets"],after)
             and report["observedPayloadSha256"]==report["expectedPayloadSha256"]
             and report["blockedAttempts"]==6 and report["exclusiveAcquired"]==3
             and report["sharedAcquired"]==2 and report["unlocks"]==4 and report["ownerCloseEvents"]==2,
             "oracle_mismatch")
        report["contentUnchangedVerified"]=True
    finally:
        for name,fd in list(fds.items()):
            try:
                os.close(fd)
                del fds[name]
            except OSError:report["cleanupError"]=True
        if tmp is not None:
            try:
                tmp.cleanup()
                report["temporaryDirectoryRetired"]=not os.path.lexists(tmp.name)
            except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not fds and report["temporaryDirectoryRetired"] and not report["cleanupError"]
    need(report["allOwnedObjectsRetired"],"cleanup_not_verified")
    report["hostFlockDescriptionVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_file_flock_description",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"stage":"not_started","outcome":"not_started",
        "observedTrace":[],"observedOffsets":[],"expectedPayloadSha256":None,"observedPayloadSha256":None,
        "comparedBytes":0,"blockedAttempts":0,"exclusiveAcquired":0,"sharedAcquired":0,"unlocks":0,"ownerCloseEvents":0,
        "ownedFileIdentityVerified":False,"duplicateAndIndependentOffsetsVerified":False,
        "duplicateRetainsExclusiveVerified":False,"lastDuplicateCloseReleasesVerified":False,
        "independentSharedCoexistenceVerified":False,"remainingSharedBlocksExclusiveVerified":False,
        "allSharedReleasedAllowsExclusiveVerified":False,"contentUnchangedVerified":False,
        "temporaryDirectoryRetired":False,"allOwnedObjectsRetired":False,"cleanupError":False,
        "hostFlockDescriptionVerified":False,"androidFlockExecuted":False,"crossProcessLocksTested":False,
        "lockUpgradeTested":False,"mandatoryLocksTested":False,"networkFilesystemTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"rawFilePathsRetained":False,"privateAssetsUsed":False,
        "externalNetworkUsed":False,"emulatorExecuted":False,"sdkProvisionAttempted":False,"packageInstallAttempted":False,
        "permissionsChanged":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_flock_description_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_flock_description_oracle_pass":report["hostFlockDescriptionVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostFlockDescriptionVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
