#!/usr/bin/env python3
"""Independent Linux anonymous pipe writer lifetime and EOF oracle."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import stat
import fcntl
import sys

EXPECTED_POLLS=[0,1,1,0,1,17,16,16]
EXPECTED_WRITES=[43,77,31]
EXPECTED_READS=[29,91,31,0,0]

def reference():
    a=bytes((17*i+31)%256 for i in range(43))
    b=bytes((29*i+79)%256 for i in range(77))
    c=bytes((37*i+113)%256 for i in range(31))
    return a,b,c

def digest(data):
    return hashlib.sha256(data).hexdigest()

def self_test():
    a,b,c=reference()
    expected=a+b+c
    assert (len(a),len(b),len(c))==(43,77,31)
    assert a[:3]==bytes((31,48,65)) and b[:3]==bytes((79,108,137)) and c[:3]==bytes((113,150,187))
    assert len(expected)==151
    assert expected[:29]==a[:29]
    assert expected[29:120]==a[29:]+b
    assert expected[120:]==c
    assert sum(EXPECTED_WRITES)==sum(EXPECTED_READS)==151
    assert EXPECTED_POLLS==[0,1,1,0,1,17,16,16] and len(set(map(digest,(a,b,c))))==3
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":8,
        "expectedComparedBytes":151,"expectedPayloadSha256":digest(expected),
        "expectedPollMasks":EXPECTED_POLLS,"expectedWriteCounts":EXPECTED_WRITES,
        "expectedReadCounts":EXPECTED_READS,"hostPipeWriterLifetimeExecuted":False},sort_keys=True))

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
    need(hasattr(os,"pipe2") and hasattr(select,"poll"),"required_api_missing")
    need(select.POLLIN==1 and select.POLLHUP==16,"linux_poll_constants_mismatch")
    a,b,c=reference()
    expected=a+b+c
    report["expectedPayloadSha256"]=digest(expected)
    reader=writer=duplicate=None
    poller=None
    registered=False
    observed=bytearray()

    def poll(expected_mask):
        events=poller.poll(0)
        need(not events or (len(events)==1 and events[0][0]==reader),"unexpected_poll_descriptor")
        mask=events[0][1] if events else 0
        report["observedPollMasks"].append(mask)
        need(mask==expected_mask,"readiness_mask_mismatch")

    def empty_live_writer():
        try:
            os.read(reader,1)
        except BlockingIOError as exc:
            need(exc.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"unexpected_nonblocking_errno")
            report["liveWriterEagainChecks"]+=1
            return
        raise Blocked("empty_pipe_with_live_writer_did_not_eagain")

    def write(fd,data):
        count=os.write(fd,data)
        report["observedWriteCounts"].append(count)
        need(count==len(data),"short_pipe_write")

    def read(size,reference_bytes):
        data=os.read(reader,size)
        report["observedReadCounts"].append(len(data))
        need(data==reference_bytes,"pipe_payload_or_eof_mismatch")
        observed.extend(data)
        report["comparedBytes"]+=len(data)

    try:
        report["stage"]="pipe_creation"
        reader,writer=os.pipe2(os.O_NONBLOCK|os.O_CLOEXEC)
        duplicate=os.dup(writer)
        stats=[os.fstat(fd) for fd in (reader,writer,duplicate)]
        need(len({reader,writer,duplicate})==3 and all(stat.S_ISFIFO(s.st_mode) for s in stats)
             and len({(s.st_dev,s.st_ino) for s in stats})==1,"owned_pipe_identity_mismatch")
        report["samePipeIdentityVerified"]=True
        need(all(not os.get_inheritable(fd) and fcntl.fcntl(fd,fcntl.F_GETFL)&os.O_NONBLOCK
                 for fd in (reader,writer,duplicate)),"descriptor_flags_mismatch")
        report["nonblockingCloexecVerified"]=True
        need(os.fpathconf(writer,"PC_PIPE_BUF")>=120,"pipe_buf_admission")
        report["smallWritesWithinPipeBuf"]=True
        poller=select.poll()
        poller.register(reader,select.POLLIN)
        registered=True
        report["stage"]="live_writer_sequence"
        poll(0)
        empty_live_writer()
        write(writer,a)
        write(duplicate,b)
        poll(select.POLLIN)
        read(29,expected[:29])
        os.close(writer)
        writer=None
        report["originalWriterClosed"]=True
        poll(select.POLLIN)
        read(91,expected[29:120])
        poll(0)
        empty_live_writer()
        report["duplicateKeptPipeLiveVerified"]=True
        write(duplicate,c)
        poll(select.POLLIN)
        report["stage"]="last_writer_close"
        os.close(duplicate)
        duplicate=None
        report["lastWriterClosed"]=True
        poll(select.POLLIN|select.POLLHUP)
        report["bufferedDataAndHangupVerified"]=True
        read(31,expected[120:])
        poll(select.POLLHUP)
        read(1,b"")
        read(1,b"")
        poll(select.POLLHUP)
        report["drainedEofVerified"]=True
        report["observedPayloadSha256"]=digest(observed)
        need(bytes(observed)==expected and report["observedPayloadSha256"]==report["expectedPayloadSha256"]
             and report["comparedBytes"]==151 and report["liveWriterEagainChecks"]==2
             and report["observedPollMasks"]==EXPECTED_POLLS
             and report["observedWriteCounts"]==EXPECTED_WRITES
             and report["observedReadCounts"]==EXPECTED_READS,"complete_oracle_mismatch")
    finally:
        if registered:
            try:
                poller.unregister(reader)
                registered=False
                report["pollRegistrationRetired"]=True
            except (OSError,KeyError,ValueError):
                report["cleanupError"]=True
        for fd in (duplicate,writer,reader):
            if fd is not None:
                try:os.close(fd)
                except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not registered and not report["cleanupError"]
    need(report["allOwnedObjectsRetired"],"cleanup_not_verified")
    report["hostPipeWriterLifetimeVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_anonymous_pipe_writer_lifetime",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),
        "sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "stage":"not_started","outcome":"not_started",
        "observedPollMasks":[],"observedWriteCounts":[],"observedReadCounts":[],
        "comparedBytes":0,"liveWriterEagainChecks":0,"expectedPayloadSha256":None,"observedPayloadSha256":None,
        "samePipeIdentityVerified":False,"nonblockingCloexecVerified":False,"smallWritesWithinPipeBuf":False,
        "originalWriterClosed":False,"duplicateKeptPipeLiveVerified":False,"lastWriterClosed":False,
        "bufferedDataAndHangupVerified":False,"drainedEofVerified":False,
        "pollRegistrationRetired":False,"allOwnedObjectsRetired":False,"cleanupError":False,
        "hostPipeWriterLifetimeVerified":False,"androidPipeExecuted":False,
        "concurrentWritersTested":False,"atomicMultiwriterOrderingVerified":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"privateAssetsUsed":False,
        "externalNetworkUsed":False,"emulatorExecuted":False,"sdkProvisionAttempted":False,
        "packageInstallAttempted":False,"permissionsChanged":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_pipe_writer_lifetime_oracle_pass"
    except Blocked as exc:
        report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):
        report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_pipe_writer_lifetime_oracle_pass":
        report["hostPipeWriterLifetimeVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostPipeWriterLifetimeVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
