#!/usr/bin/env python3
"""Owned Linux pipe tee duplication without consuming the source."""
import ctypes
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import stat
import sys

STATES=[[0,0],[1,0],[1,1],[1,0],[1,0],[1,1],[1,0],[0,0],[1,0],[1,1],[1,0],[0,0]]
WRITES=[109,41]
REQUESTS=[37,61,64]
COPIES=[37,61,41]
SOURCE_READS=[19,90,41]
DEST_READS=[37,61,41]
SPLICE_F_NONBLOCK=2

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def reference():
    first=bytes((31*i+17)%256 for i in range(109))
    second=bytes((43*i+79)%256 for i in range(41))
    return [first,second],[first[:19],first[19:],second],[first[:37],first[19:80],second]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def matches(states,writes,requests,copies,source_reads,dest_reads,empties,src,dst):
    _,expected_src,expected_dst=reference()
    return (states==STATES and writes==WRITES and requests==REQUESTS and copies==COPIES
            and source_reads==SOURCE_READS and dest_reads==DEST_READS and empties==6
            and src==expected_src and dst==expected_dst)

def self_test():
    writes,src,dst=reference()
    assert list(map(len,writes))==WRITES and sum(WRITES)==150
    assert list(map(len,src))==SOURCE_READS and b"".join(src)==b"".join(writes)
    assert list(map(len,dst))==DEST_READS==COPIES and sum(COPIES)==139
    assert dst[0]==writes[0][:37] and dst[1]==writes[0][19:80]
    assert REQUESTS[-1]==64 and COPIES[-1]==41 and sum(SOURCE_READS)+sum(DEST_READS)==289
    assert matches(STATES,WRITES,REQUESTS,COPIES,SOURCE_READS,DEST_READS,6,src,dst)
    assert not matches(STATES,WRITES,REQUESTS,COPIES,SOURCE_READS,DEST_READS,6,src,[dst[0],writes[0][37:98],dst[2]])
    assert not matches(STATES,WRITES,REQUESTS,COPIES,SOURCE_READS,DEST_READS,6,[src[0],src[1][1:],src[2]],dst)
    assert not matches(STATES[:2]+[[0,1]]+STATES[3:],WRITES,REQUESTS,COPIES,SOURCE_READS,DEST_READS,6,src,dst)
    assert not matches(STATES,WRITES,REQUESTS,[37,61,64],SOURCE_READS,DEST_READS,6,src,dst)
    assert not matches(STATES,WRITES,REQUESTS,COPIES,SOURCE_READS,DEST_READS,5,src,dst)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":11,
        "expectedStates":STATES,"expectedWriteCounts":WRITES,"expectedTeeRequests":REQUESTS,
        "expectedTeeCounts":COPIES,"expectedSourceReadCounts":SOURCE_READS,"expectedDestinationReadCounts":DEST_READS,
        "expectedEmptyChecks":6,"expectedSourceComparedBytes":150,"expectedDestinationComparedBytes":139,
        "expectedComparedBytes":289,"expectedSourceSha256":digest(b"".join(src)),
        "expectedDestinationSha256":digest(b"".join(dst)),"hostPipeTeeExecuted":False},sort_keys=True))

def admitted():
    return (os.environ.get("GITHUB_ACTIONS")=="true"
        and os.environ.get("GITHUB_REPOSITORY")=="alwansan/BO"
        and os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator"
        and os.environ.get("RUNNER_ENVIRONMENT")=="github-hosted"
        and platform.machine()=="x86_64" and os.geteuid()!=0)

def run(report):
    report["stage"]="host_admission"
    need(admitted(),"host_admission_rejected")
    need(hasattr(os,"pipe2"),"required_api_missing")
    libc=ctypes.CDLL(None,use_errno=True)
    tee=libc.tee
    tee.argtypes=[ctypes.c_int,ctypes.c_int,ctypes.c_size_t,ctypes.c_uint]
    tee.restype=ctypes.c_ssize_t
    writes,expected_src,expected_dst=reference()
    report["expectedSourceSha256"]=digest(b"".join(expected_src))
    report["expectedDestinationSha256"]=digest(b"".join(expected_dst))
    owned=[]
    registered=[]
    poller=None
    src=[]
    dst=[]

    def state(index):
        events=poller.poll(0)
        masks={fd:mask for fd,mask in events}
        need(len(masks)==len(events) and set(masks).issubset({sr,dr}),"poll_descriptor")
        pair=[masks.get(sr,0),masks.get(dr,0)]
        report["observedStates"].append(pair)
        need(pair==STATES[index],"state_mismatch")

    def empty(fd):
        try:
            os.read(fd,128)
        except BlockingIOError as exc:
            need(exc.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"unexpected_empty_errno")
            report["emptyChecks"]+=1
            return
        raise Blocked("pipe_not_empty")

    def empty_both():
        empty(sr)
        empty(dr)

    def write(index):
        n=os.write(sw,writes[index])
        report["observedWriteCounts"].append(n)
        need(n==WRITES[index],"write_count")

    def duplicate(index):
        requested=REQUESTS[index]
        report["observedTeeRequests"].append(requested)
        n=tee(sr,dw,requested,SPLICE_F_NONBLOCK)
        if n<0:raise OSError(ctypes.get_errno(),"owned tee failed")
        report["observedTeeCounts"].append(n)
        need(n==COPIES[index],"tee_count")
        report["duplicatedBytes"]+=n

    def read_source(index):
        data=os.read(sr,SOURCE_READS[index])
        report["observedSourceReadCounts"].append(len(data))
        need(data==expected_src[index],"source_data_mismatch")
        src.append(data)
        report["sourceComparedBytes"]+=len(data)

    def read_destination(index):
        data=os.read(dr,128)
        report["observedDestinationReadCounts"].append(len(data))
        need(data==expected_dst[index],"destination_data_mismatch")
        dst.append(data)
        report["destinationComparedBytes"]+=len(data)

    try:
        report["stage"]="owned_pipe_pairs"
        sr,sw=os.pipe2(os.O_NONBLOCK|os.O_CLOEXEC)
        owned.extend((sr,sw))
        dr,dw=os.pipe2(os.O_NONBLOCK|os.O_CLOEXEC)
        owned.extend((dr,dw))
        stats=[os.fstat(fd) for fd in owned]
        ids=[(s.st_dev,s.st_ino) for s in stats]
        need(len(set(owned))==4 and all(stat.S_ISFIFO(s.st_mode) for s in stats)
             and ids[0]==ids[1] and ids[2]==ids[3] and ids[0]!=ids[2]
             and all(not os.get_blocking(fd) and not os.get_inheritable(fd) for fd in owned)
             and all(os.fpathconf(fd,"PC_PIPE_BUF")>=109 for fd in owned),"pipe_identity_or_flags")
        report["distinctOwnedPipesVerified"]=True
        poller=select.poll()
        for fd in (sr,dr):
            poller.register(fd,select.POLLIN)
            registered.append(fd)
        state(0)
        empty_both()

        report["stage"]="first_prefix_duplicate"
        write(0)
        state(1)
        duplicate(0)
        state(2)
        read_destination(0)
        state(3)
        read_source(0)
        state(4)
        report["firstDuplicateSourcePrefixPreservedVerified"]=True

        report["stage"]="advanced_source_head"
        duplicate(1)
        state(5)
        read_destination(1)
        state(6)
        read_source(1)
        state(7)
        empty_both()
        need(b"".join(src)==writes[0],"first_source_full_image")
        report["secondDuplicateStartsAtAdvancedSourceHeadVerified"]=True
        report["firstSourceFullyPreservedVerified"]=True

        report["stage"]="short_duplicate_and_reactivation"
        write(1)
        state(8)
        duplicate(2)
        state(9)
        read_destination(2)
        state(10)
        read_source(2)
        state(11)
        empty_both()
        report["shortDuplicatePreservesFullSourceVerified"]=True
        report["freshDataAfterDrainVerified"]=True
        report["observedSourceSha256"]=digest(b"".join(src))
        report["observedDestinationSha256"]=digest(b"".join(dst))
        report["comparedBytes"]=report["sourceComparedBytes"]+report["destinationComparedBytes"]
        need(matches(report["observedStates"],report["observedWriteCounts"],report["observedTeeRequests"],
             report["observedTeeCounts"],report["observedSourceReadCounts"],report["observedDestinationReadCounts"],
             report["emptyChecks"],src,dst)
             and report["duplicatedBytes"]==139 and report["sourceComparedBytes"]==150
             and report["destinationComparedBytes"]==139 and report["comparedBytes"]==289
             and report["observedSourceSha256"]==report["expectedSourceSha256"]
             and report["observedDestinationSha256"]==report["expectedDestinationSha256"],"oracle_mismatch")
    finally:
        for fd in list(registered):
            try:
                poller.unregister(fd)
                registered.remove(fd)
                report["retiredRegistrations"]+=1
            except (OSError,KeyError,ValueError):report["cleanupError"]=True
        for fd in list(owned):
            try:
                os.close(fd)
                owned.remove(fd)
                report["closedDescriptors"]+=1
            except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not registered and not owned and not report["cleanupError"]
    need(report["allOwnedObjectsRetired"] and report["retiredRegistrations"]==2
         and report["closedDescriptors"]==4,"cleanup_not_verified")
    report["hostPipeTeeVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_pipe_tee_duplication",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"stage":"not_started","outcome":"not_started",
        "observedStates":[],"observedWriteCounts":[],"observedTeeRequests":[],"observedTeeCounts":[],
        "observedSourceReadCounts":[],"observedDestinationReadCounts":[],"emptyChecks":0,
        "duplicatedBytes":0,"sourceComparedBytes":0,"destinationComparedBytes":0,"comparedBytes":0,
        "expectedSourceSha256":None,"observedSourceSha256":None,"expectedDestinationSha256":None,"observedDestinationSha256":None,
        "distinctOwnedPipesVerified":False,"firstDuplicateSourcePrefixPreservedVerified":False,
        "secondDuplicateStartsAtAdvancedSourceHeadVerified":False,"firstSourceFullyPreservedVerified":False,
        "shortDuplicatePreservesFullSourceVerified":False,"freshDataAfterDrainVerified":False,
        "retiredRegistrations":0,"closedDescriptors":0,"allOwnedObjectsRetired":False,"cleanupError":False,
        "hostPipeTeeVerified":False,"androidPipeTeeExecuted":False,"spliceTransferTested":False,
        "vmspliceTested":False,"physicalZeroCopyVerified":False,"concurrentWritersTested":False,
        "pipeCapacityLimitTested":False,"writerClosureTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"privateAssetsUsed":False,"externalNetworkUsed":False,
        "emulatorExecuted":False,"sdkProvisionAttempted":False,"packageInstallAttempted":False,"permissionsChanged":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_pipe_tee_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError,ctypes.ArgumentError):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_pipe_tee_oracle_pass":report["hostPipeTeeVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostPipeTeeVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
