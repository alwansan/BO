#!/usr/bin/env python3
"""Owned-directory inotify create, cross-directory rename and delete oracle."""
import ctypes
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import stat
import struct
import sys
import tempfile

CREATE=0x100
DELETE=0x200
MOVED_FROM=0x40
MOVED_TO=0x80
IGNORED=0x8000
WATCH_MASK=CREATE|DELETE|MOVED_FROM|MOVED_TO
HEADER=struct.Struct("=iIII")
NAME=b"synthetic.bin"
TRACE=[["A",CREATE,"file","zero"],["A",MOVED_FROM,"file","move"],
       ["B",MOVED_TO,"file","move"],["B",DELETE,"file","zero"],
       ["A",IGNORED,"none","zero"],["B",IGNORED,"none","zero"]]
BATCHES=[1,2,1,1,1]
POLLS=[0,1,0,1,0,1,0,1,0,1,0]

def reference():
    return bytes((29*i+37)%256 for i in range(83))

def digest(data):
    return hashlib.sha256(data).hexdigest()

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def decode(data,labels):
    pos=0
    records=[]
    while pos<len(data):
        need(len(data)-pos>=HEADER.size,"short_header")
        wd,mask,cookie,n=HEADER.unpack_from(data,pos)
        pos+=HEADER.size
        need(wd in labels and n<=256 and n%4==0 and n<=len(data)-pos,"event_bounds")
        raw=data[pos:pos+n]
        pos+=n
        if n:
            zero=raw.find(b"\0")
            need(zero>=0 and raw[:zero]==NAME and all(v==0 for v in raw[zero:]),"unexpected_name")
            name="file"
        else:
            name="none"
        records.append((labels[wd],mask,name,cookie))
        need(len(records)<=6,"too_many_events")
    return records

def normalize(records):
    return [[label,mask,name,"move" if cookie else "zero"] for label,mask,name,cookie in records]

def move_pair(records):
    return (len(records)==2 and records[0][:3]==("A",MOVED_FROM,"file")
            and records[1][:3]==("B",MOVED_TO,"file")
            and records[0][3]!=0 and records[0][3]==records[1][3])

def trace_matches(trace,batches,polls,empty_checks,pair_verified,payload):
    return (trace==TRACE and batches==BATCHES and polls==POLLS and empty_checks==6
            and pair_verified is True and payload==reference())

def fixture(wd,mask,cookie,named):
    raw=NAME+b"\0" if named else b""
    raw+=b"\0"*((-len(raw))%4)
    return HEADER.pack(wd,mask,cookie,len(raw))+raw

def rejects(data,labels):
    try:
        decode(data,labels)
    except Blocked:
        return True
    return False

def self_test():
    labels={7:"A",9:"B"}
    a=fixture(7,CREATE,0,True)
    pair=fixture(7,MOVED_FROM,17,True)+fixture(9,MOVED_TO,17,True)
    b=fixture(9,DELETE,0,True)
    ia=fixture(7,IGNORED,0,False)
    ib=fixture(9,IGNORED,0,False)
    observed=normalize(decode(a+pair+b+ia+ib,labels))
    assert observed==TRACE
    assert move_pair(decode(pair,labels))
    assert not move_pair(decode(fixture(7,MOVED_FROM,17,True)+fixture(9,MOVED_TO,18,True),labels))
    assert not move_pair(decode(fixture(7,MOVED_FROM,0,True)+fixture(9,MOVED_TO,0,True),labels))
    assert rejects(a[:-1],labels)
    assert rejects(fixture(8,CREATE,0,True),labels)
    assert rejects(HEADER.pack(7,CREATE,0,4)+b"xxxx",labels)
    assert len(reference())==83 and reference()[:3]==bytes((37,66,95))
    assert trace_matches(observed,BATCHES,POLLS,6,True,reference())
    assert not trace_matches(observed,BATCHES,POLLS,6,False,reference())
    assert not trace_matches(observed,BATCHES,POLLS,5,True,reference())
    assert not trace_matches(observed,BATCHES,POLLS,6,True,reference()[:-1])
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":12,
        "expectedTrace":TRACE,"expectedBatchCounts":BATCHES,"expectedPollMasks":POLLS,
        "expectedEmptyChecks":6,"expectedMovePairs":1,"expectedComparedBytes":83,
        "expectedPayloadSha256":digest(reference()),"hostInotifyRenameExecuted":False},sort_keys=True))

def admitted():
    return (os.environ.get("GITHUB_ACTIONS")=="true"
        and os.environ.get("GITHUB_REPOSITORY")=="alwansan/BO"
        and os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator"
        and os.environ.get("RUNNER_ENVIRONMENT")=="github-hosted"
        and platform.machine()=="x86_64" and os.geteuid()!=0)

def run(report):
    report["stage"]="host_admission"
    need(admitted(),"host_admission_rejected")
    root=os.environ.get("RUNNER_TEMP")
    need(bool(root) and os.path.isabs(root) and os.path.isdir(root),"runner_temp_unavailable")
    libc=ctypes.CDLL(None,use_errno=True)
    init=libc.inotify_init1
    init.argtypes=[ctypes.c_int]
    init.restype=ctypes.c_int
    add=libc.inotify_add_watch
    add.argtypes=[ctypes.c_int,ctypes.c_char_p,ctypes.c_uint32]
    add.restype=ctypes.c_int
    remove=libc.inotify_rm_watch
    remove.argtypes=[ctypes.c_int,ctypes.c_int]
    remove.restype=ctypes.c_int

    def checked(ret):
        if ret<0:raise OSError(ctypes.get_errno(),"inotify call failed")
        return ret

    tmp=None
    fd=None
    poller=None
    registered=False
    watches={}
    labels={}
    payload=reference()
    report["expectedPayloadSha256"]=digest(payload)

    def poll(expected):
        events=poller.poll(0)
        need(not events or (len(events)==1 and events[0][0]==fd),"unexpected_poll_descriptor")
        mask=events[0][1] if events else 0
        report["observedPollMasks"].append(mask)
        need(mask==expected,"poll_mismatch")

    def empty():
        poll(0)
        try:
            os.read(fd,4096)
        except BlockingIOError as exc:
            need(exc.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"unexpected_empty_errno")
            report["emptyChecks"]+=1
            return
        raise Blocked("queue_not_empty")

    def batch(index):
        poll(select.POLLIN)
        data=os.read(fd,4096)
        records=decode(data,labels)
        report["observedBatchCounts"].append(len(records))
        need(len(records)==BATCHES[index],"batch_count_mismatch")
        normal=normalize(records)
        start=len(report["observedTrace"])
        report["observedTrace"].extend(normal)
        need(normal==TRACE[start:start+len(normal)],"event_trace_mismatch")
        if index==1:
            need(move_pair(records),"rename_cookie_mismatch")
            report["matchedMovePairs"]+=1
            report["renamePairCookieMatchedVerified"]=True
        else:
            need(all(r[3]==0 for r in records),"unexpected_cookie")
        empty()

    try:
        report["stage"]="owned_directories"
        tmp=tempfile.TemporaryDirectory(prefix="black-inotify-",dir=root)
        left,right=Path(tmp.name)/"A",Path(tmp.name)/"B"
        left.mkdir()
        right.mkdir()
        original=left/os.fsdecode(NAME)
        moved=right/os.fsdecode(NAME)
        sa,sb=left.stat(),right.stat()
        need(stat.S_ISDIR(sa.st_mode) and stat.S_ISDIR(sb.st_mode)
             and sa.st_dev==sb.st_dev and sa.st_ino!=sb.st_ino,"directory_identity")
        report["ownedDistinctDirectoriesVerified"]=True
        fd=checked(init(os.O_NONBLOCK|os.O_CLOEXEC))
        need(not os.get_blocking(fd) and not os.get_inheritable(fd),"descriptor_flags")
        report["inotifyFlagsVerified"]=True
        for label,path in (("A",left),("B",right)):
            wd=checked(add(fd,os.fsencode(path),WATCH_MASK))
            need(wd not in labels,"watch_identity")
            watches[label]=wd
            labels[wd]=label
        report["distinctWatchesVerified"]=True
        poller=select.poll()
        poller.register(fd,select.POLLIN)
        registered=True
        empty()

        report["stage"]="create"
        with original.open("xb") as handle:
            need(handle.write(payload)==83,"payload_write")
        before=original.stat()
        need(stat.S_ISREG(before.st_mode) and before.st_size==83,"created_file_shape")
        batch(0)
        report["createEventVerified"]=True

        report["stage"]="rename"
        os.rename(original,moved)
        batch(1)
        after=moved.stat()
        need(not original.exists() and (before.st_dev,before.st_ino,before.st_size)==
             (after.st_dev,after.st_ino,after.st_size),"renamed_identity")
        report["renameIdentityVerified"]=True
        with moved.open("rb") as handle:
            observed=handle.read(84)
        report["comparedBytes"]=len(observed)
        report["observedPayloadSha256"]=digest(observed)
        need(observed==payload,"renamed_payload_mismatch")
        report["renamedPayloadVerified"]=True

        report["stage"]="delete"
        moved.unlink()
        batch(2)
        need(not moved.exists(),"deleted_file_present")
        report["deleteEventVerified"]=True

        report["stage"]="retire_watches"
        for i,label in enumerate(("A","B"),start=3):
            wd=watches[label]
            checked(remove(fd,wd))
            del watches[label]
            batch(i)
            report["ignoredEvents"]+=1
        report["watchRemovalVerified"]=report["ignoredEvents"]==2
        need(trace_matches(report["observedTrace"],report["observedBatchCounts"],
             report["observedPollMasks"],report["emptyChecks"],
             report["renamePairCookieMatchedVerified"],observed)
             and report["matchedMovePairs"]==1 and report["watchRemovalVerified"]
             and report["comparedBytes"]==83
             and report["observedPayloadSha256"]==report["expectedPayloadSha256"],"oracle_mismatch")
    finally:
        if fd is not None:
            for label,wd in list(watches.items()):
                try:
                    checked(remove(fd,wd))
                    del watches[label]
                except OSError:report["cleanupError"]=True
            if registered:
                try:
                    poller.unregister(fd)
                    registered=False
                    report["pollRegistrationRetired"]=True
                except (OSError,KeyError,ValueError):report["cleanupError"]=True
            try:os.close(fd)
            except OSError:report["cleanupError"]=True
        if tmp is not None:
            try:
                tmp.cleanup()
                report["temporaryDirectoryRetired"]=not os.path.lexists(tmp.name)
            except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not watches and not registered and report["temporaryDirectoryRetired"] and not report["cleanupError"]
    need(report["allOwnedObjectsRetired"] and report["pollRegistrationRetired"],"cleanup_not_verified")
    report["hostInotifyRenameVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_directory_inotify_rename",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"stage":"not_started","outcome":"not_started",
        "observedTrace":[],"observedBatchCounts":[],"observedPollMasks":[],"emptyChecks":0,
        "matchedMovePairs":0,"ignoredEvents":0,"comparedBytes":0,"expectedPayloadSha256":None,"observedPayloadSha256":None,
        "ownedDistinctDirectoriesVerified":False,"inotifyFlagsVerified":False,"distinctWatchesVerified":False,
        "createEventVerified":False,"renamePairCookieMatchedVerified":False,"renameIdentityVerified":False,
        "renamedPayloadVerified":False,"deleteEventVerified":False,"watchRemovalVerified":False,
        "temporaryDirectoryRetired":False,"pollRegistrationRetired":False,"allOwnedObjectsRetired":False,"cleanupError":False,
        "hostInotifyRenameVerified":False,"androidInotifyExecuted":False,"queueOverflowTested":False,
        "concurrentMutationsTested":False,"recursiveWatchTested":False,"crossFilesystemRenameTested":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,"rawWatchIdsRetained":False,
        "rawRenameCookiesRetained":False,"rawPathsRetained":False,"rawPayloadRetained":False,
        "privateAssetsUsed":False,"externalNetworkUsed":False,"emulatorExecuted":False,
        "sdkProvisionAttempted":False,"packageInstallAttempted":False,"permissionsChanged":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_inotify_rename_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError,struct.error):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_inotify_rename_oracle_pass":report["hostInotifyRenameVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostInotifyRenameVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
