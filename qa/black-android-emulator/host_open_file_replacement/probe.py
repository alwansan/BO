#!/usr/bin/env python3
"""Ordered replacement and unlink lifetime of two newly created synthetic files."""
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

ROLES=["old","stage","old","fresh","old","fresh","stage","fresh","old"]
LENGTHS=[67,91,67,91,67,91,91,91,67]
LINKS=[[1,1],[0,1,1],[0,0,0]]
OFFSETS=[[11,23],[11,23,0],[11,23,0],[11,23,0]]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def reference():
    old=bytes((17*i+13)%256 for i in range(67))
    new=bytes((31*i+59)%256 for i in range(91))
    patch=bytes((43*i+97)%256 for i in range(13))
    changed=old[:17]+patch+old[30:]
    return old,new,patch,changed

def digest(data):
    return hashlib.sha256(data).hexdigest()

def expected_reads():
    old,new,_,changed=reference()
    return [old,new,old,new,changed,new,new,new,changed]

def matches(roles,lengths,links,offsets,data):
    return (roles==ROLES and lengths==LENGTHS and links==LINKS
            and offsets==OFFSETS and data==b"".join(expected_reads()))

def self_test():
    old,new,patch,changed=reference()
    reads=expected_reads()
    combined=b"".join(reads)
    assert len(old)==67 and len(new)==91 and len(patch)==13
    assert old!=changed and changed[:17]==old[:17] and changed[17:30]==patch and changed[30:]==old[30:]
    assert [len(x) for x in reads]==LENGTHS and len(combined)==723
    assert matches(ROLES,LENGTHS,LINKS,OFFSETS,combined)
    assert not matches(ROLES,LENGTHS,[[1,1],[1,1,1],[0,0,0]],OFFSETS,combined)
    assert not matches(ROLES,LENGTHS,LINKS,[[11,23],[11,23,0],[30,23,0],[11,23,0]],combined)
    assert not matches(ROLES,LENGTHS,LINKS,OFFSETS,combined[:-1]+bytes([combined[-1]^1]))
    assert not matches(ROLES,LENGTHS,LINKS,OFFSETS,old+new+old+new+old+new+new+new+old)
    assert not matches(ROLES[:-1]+["fresh"],LENGTHS,LINKS,OFFSETS,combined)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":9,
        "expectedRoles":ROLES,"expectedReadCounts":LENGTHS,"expectedLinkCounts":LINKS,
        "expectedOffsets":OFFSETS,"expectedComparedBytes":723,"expectedReadbacks":9,
        "expectedPayloadSha256":digest(combined),"hostOpenFileReplacementExecuted":False},sort_keys=True))

def admitted():
    return (os.environ.get("GITHUB_ACTIONS")=="true"
        and os.environ.get("GITHUB_REPOSITORY")=="alwansan/BO"
        and os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator"
        and os.environ.get("RUNNER_ENVIRONMENT")=="github-hosted"
        and platform.machine()=="x86_64" and os.geteuid()!=0)

def run(report):
    report["stage"]="host_admission"
    need(admitted(),"host_admission_rejected")
    need(all(hasattr(os,k) for k in ("pread","pwrite","replace","O_NOFOLLOW","O_CLOEXEC")),"required_api_missing")
    root=os.environ.get("RUNNER_TEMP")
    need(bool(root) and os.path.isabs(root) and os.path.isdir(root),"runner_temp_unavailable")
    old,new,patch,changed=reference()
    report["expectedPayloadSha256"]=digest(b"".join(expected_reads()))
    tmp=None
    fds={}
    observed=bytearray()
    flags=os.O_RDWR|os.O_CLOEXEC|os.O_NOFOLLOW

    def identity(s):
        return (s.st_dev,s.st_ino)

    def create(role,path,data):
        fds[role]=os.open(path,flags|os.O_CREAT|os.O_EXCL,0o600)
        fd=fds[role]
        need(os.write(fd,data)==len(data),"initial_write")
        s=os.fstat(fd)
        need(stat.S_ISREG(s.st_mode) and s.st_size==len(data) and s.st_nlink==1
             and not os.get_inheritable(fd),"initial_file_shape")
        return s

    def readback(role,expected):
        data=os.pread(fds[role],len(expected)+1,0)
        need(data==expected,"readback_mismatch")
        report["observedRoles"].append(role)
        report["observedReadCounts"].append(len(data))
        report["comparedBytes"]+=len(data)
        observed.extend(data)

    def link_counts(roles,expected):
        counts=[os.fstat(fds[r]).st_nlink for r in roles]
        need(counts==expected,"link_count_mismatch")
        report["observedLinkCounts"].append(counts)

    def offsets(roles,expected):
        values=[os.lseek(fds[r],0,os.SEEK_CUR) for r in roles]
        need(values==expected,"offset_mismatch")
        report["observedOffsets"].append(values)

    try:
        report["stage"]="owned_files"
        tmp=tempfile.TemporaryDirectory(prefix="black-open-replacement-",dir=root)
        target=Path(tmp.name)/"target.bin"
        stage=Path(tmp.name)/"stage.bin"
        oldstat=create("old",target,old)
        newstat=create("stage",stage,new)
        need(oldstat.st_dev==newstat.st_dev and identity(oldstat)!=identity(newstat),"distinct_file_identity")
        need(identity(target.stat())==identity(oldstat) and identity(stage.stat())==identity(newstat),"initial_path_identity")
        report["distinctOwnedFilesVerified"]=True
        need(os.lseek(fds["old"],11,os.SEEK_SET)==11 and os.lseek(fds["stage"],23,os.SEEK_SET)==23,"initial_seek")
        readback("old",old)
        readback("stage",new)
        link_counts(["old","stage"],LINKS[0])
        offsets(["old","stage"],OFFSETS[0])

        report["stage"]="replace_open_target"
        os.replace(stage,target)
        need(not os.path.lexists(stage) and identity(target.stat())==identity(newstat),"replacement_path_identity")
        fds["fresh"]=os.open(target,flags)
        fresh=os.fstat(fds["fresh"])
        need(identity(fresh)==identity(newstat) and fresh.st_size==91 and not os.get_inheritable(fds["fresh"])
             and len(set(fds.values()))==3,"fresh_file_identity")
        need(identity(os.fstat(fds["old"]))==identity(oldstat)
             and identity(os.fstat(fds["stage"]))==identity(newstat),"open_file_identity_changed")
        report["replacementIdentityVerified"]=True
        link_counts(["old","stage","fresh"],LINKS[1])
        readback("old",old)
        readback("fresh",new)
        offsets(["old","stage","fresh"],OFFSETS[1])
        report["oldOpenDescriptorSurvivesReplacementVerified"]=True

        report["stage"]="isolated_old_write"
        need(os.pwrite(fds["old"],patch,17)==13,"patch_write")
        readback("old",changed)
        readback("fresh",new)
        need(identity(target.stat())==identity(newstat) and os.fstat(fds["old"]).st_size==67
             and os.fstat(fds["fresh"]).st_size==91,"patch_identity_or_size")
        offsets(["old","stage","fresh"],OFFSETS[2])
        report["oldInodePatchIsolatedVerified"]=True

        report["stage"]="unlink_new_target"
        target.unlink()
        need(not os.path.lexists(target) and not os.path.lexists(stage),"path_still_present")
        link_counts(["old","stage","fresh"],LINKS[2])
        need(identity(os.fstat(fds["old"]))==identity(oldstat)
             and all(identity(os.fstat(fds[r]))==identity(newstat) for r in ("stage","fresh")),"unlinked_identity")
        readback("stage",new)
        readback("fresh",new)
        readback("old",changed)
        offsets(["old","stage","fresh"],OFFSETS[3])
        report["unlinkedDescriptorsReadableVerified"]=True
        report["allNamesAbsentVerified"]=True
        report["positionalIoPreservesOffsetsVerified"]=True
        report["readbacks"]=len(report["observedReadCounts"])
        report["observedPayloadSha256"]=digest(observed)
        need(matches(report["observedRoles"],report["observedReadCounts"],report["observedLinkCounts"],
                     report["observedOffsets"],bytes(observed))
             and report["comparedBytes"]==723 and report["readbacks"]==9
             and report["observedPayloadSha256"]==report["expectedPayloadSha256"],"oracle_mismatch")
    finally:
        for role,fd in list(fds.items()):
            try:
                os.close(fd)
                del fds[role]
                report["closedDescriptors"]+=1
            except OSError:report["cleanupError"]=True
        if tmp is not None:
            try:
                tmp.cleanup()
                report["temporaryDirectoryRetired"]=not os.path.lexists(tmp.name)
            except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not fds and report["temporaryDirectoryRetired"] and not report["cleanupError"]
    need(report["allOwnedObjectsRetired"] and report["closedDescriptors"]==3,"cleanup_not_verified")
    report["hostOpenFileReplacementVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_open_file_replacement_unlink",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"stage":"not_started","outcome":"not_started",
        "observedRoles":[],"observedReadCounts":[],"observedLinkCounts":[],"observedOffsets":[],
        "comparedBytes":0,"readbacks":0,"closedDescriptors":0,"expectedPayloadSha256":None,"observedPayloadSha256":None,
        "distinctOwnedFilesVerified":False,"replacementIdentityVerified":False,
        "oldOpenDescriptorSurvivesReplacementVerified":False,"oldInodePatchIsolatedVerified":False,
        "unlinkedDescriptorsReadableVerified":False,"allNamesAbsentVerified":False,"positionalIoPreservesOffsetsVerified":False,
        "temporaryDirectoryRetired":False,"allOwnedObjectsRetired":False,"cleanupError":False,"hostOpenFileReplacementVerified":False,
        "androidFileReplacementExecuted":False,"crashPersistenceTested":False,"atomicVisibilityUnderConcurrencyTested":False,
        "crossFilesystemReplacementTested":False,"physicalReclamationVerified":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawInodesRetained":False,"rawPathsRetained":False,"rawPayloadRetained":False,
        "privateAssetsUsed":False,"externalNetworkUsed":False,"emulatorExecuted":False,
        "sdkProvisionAttempted":False,"packageInstallAttempted":False,"permissionsChanged":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_open_file_replacement_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_open_file_replacement_oracle_pass":report["hostOpenFileReplacementVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostOpenFileReplacementVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
