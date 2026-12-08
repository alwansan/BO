#!/usr/bin/env python3
"""Linux owned memfd-to-local-stream sendfile offset and EOF oracle."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import socket
import stat
import sys

SIZE=256
TIMEOUT=5.0
COUNTS=[47,29,11,0,16,0]
OFFSETS=[13,42,42,42,256,256]

def reference():
    source=bytes((43*i+19)%256 for i in range(SIZE))
    chunks=[source[31:78],source[13:42],source[245:],b"",source[240:],b""]
    return source,chunks

def digest(data):
    return hashlib.sha256(data).hexdigest()

def trace_matches(counts,offsets,observed,source_after):
    source,chunks=reference()
    return (counts==COUNTS and offsets==OFFSETS and
            observed==b"".join(chunks) and source_after==source)

def self_test():
    source,chunks=reference()
    stream=b"".join(chunks)
    assert len(source)==256 and source[:3]==bytes((19,62,105))
    assert list(map(len,chunks))==COUNTS and len(stream)==103
    assert trace_matches(COUNTS,OFFSETS,stream,source)
    assert not trace_matches([47,29,11,1,16,0],OFFSETS,stream,source)
    assert not trace_matches(COUNTS,[78,42,42,42,256,256],stream,source)
    assert not trace_matches(COUNTS,OFFSETS,stream[:-1]+bytes([stream[-1]^1]),source)
    assert not trace_matches(COUNTS,OFFSETS,stream,source[:-1]+bytes([source[-1]^1]))
    assert chunks[0]==source[31:78] and chunks[1]==source[13:42] and chunks[2]==source[245:] and chunks[4]==source[240:]
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":8,
        "expectedSendCounts":COUNTS,"expectedFileOffsets":OFFSETS,
        "expectedStreamComparedBytes":103,"expectedSourceComparedBytes":256,
        "expectedStreamSha256":digest(stream),"expectedSourceSha256":digest(source),
        "hostSendfileOffsetsExecuted":False},sort_keys=True))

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
    need(all(hasattr(os,k) for k in ("memfd_create","MFD_CLOEXEC","sendfile","pread","read")),"required_api_missing")
    source,chunks=reference()
    report["expectedSourceSha256"]=digest(source)
    report["expectedStreamSha256"]=digest(b"".join(chunks))
    fd=sender=receiver=None
    observed=bytearray()

    def receive_exact(expected):
        got=bytearray()
        while len(got)<len(expected):
            data=receiver.recv(len(expected)-len(got))
            need(bool(data),"premature_stream_eof")
            got.extend(data)
        need(bytes(got)==expected,"stream_payload_mismatch")
        observed.extend(got)
        report["streamComparedBytes"]+=len(got)

    def require_empty_stream():
        try:
            # Bypass Python socket timeout pre-poll; the timeout socket FD is nonblocking.
            os.read(receiver.fileno(),1)
        except BlockingIOError as exc:
            need(exc.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"unexpected_empty_errno")
            report["emptyLiveStreamChecks"]+=1
            return
        raise Blocked("unexpected_stream_data_or_eof")

    def transfer(offset,count,index):
        sent=os.sendfile(sender.fileno(),fd,offset,count)
        report["observedSendCounts"].append(sent)
        pos=os.lseek(fd,0,os.SEEK_CUR)
        report["observedFileOffsets"].append(pos)
        need(sent==COUNTS[index] and pos==OFFSETS[index],"sendfile_count_or_offset_mismatch")
        if sent:
            receive_exact(chunks[index])
        else:
            require_empty_stream()
            report["zeroAtFileEofChecks"]+=1

    try:
        report["stage"]="owned_objects"
        fd=os.memfd_create("black-synthetic-sendfile",os.MFD_CLOEXEC)
        need(os.write(fd,source)==SIZE,"source_write_incomplete")
        st=os.fstat(fd)
        need(stat.S_ISREG(st.st_mode) and st.st_size==SIZE and not os.get_inheritable(fd),"source_shape_or_flags")
        report["ownedAnonymousSourceVerified"]=True
        sender,receiver=socket.socketpair(socket.AF_UNIX,socket.SOCK_STREAM)
        sender.setblocking(False)
        receiver.settimeout(TIMEOUT)
        need(not os.get_blocking(receiver.fileno()),"receiver_fd_not_nonblocking")
        need(all(s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_STREAM and
                 not os.get_inheritable(s.fileno()) for s in (sender,receiver)),"socket_shape_or_flags")
        report["anonymousLocalStreamVerified"]=True
        need(os.lseek(fd,13,os.SEEK_SET)==13,"initial_offset")
        report["stage"]="explicit_and_implicit_offsets"
        transfer(31,47,0)
        transfer(None,29,1)
        report["explicitPreservedAndImplicitAdvancedVerified"]=True
        transfer(245,32,2)
        transfer(256,8,3)
        report["explicitShortTailAndZeroVerified"]=True
        need(os.lseek(fd,240,os.SEEK_SET)==240,"tail_seek")
        report["stage"]="implicit_tail_and_eof"
        transfer(None,32,4)
        transfer(None,8,5)
        report["implicitShortTailAndZeroVerified"]=True
        sender.shutdown(socket.SHUT_WR)
        need(receiver.recv(1)==b"","missing_stream_eof_after_shutdown")
        report["streamEofAfterShutdownVerified"]=True
        after=os.pread(fd,SIZE,0)
        need(after==source and os.fstat(fd).st_size==SIZE and os.lseek(fd,0,os.SEEK_CUR)==SIZE,"source_changed")
        report["sourceComparedBytes"]=len(after)
        report["sourceUnchangedVerified"]=True
        report["observedSourceSha256"]=digest(after)
        report["observedStreamSha256"]=digest(observed)
        need(trace_matches(report["observedSendCounts"],report["observedFileOffsets"],bytes(observed),after)
             and report["streamComparedBytes"]==103 and report["sourceComparedBytes"]==256
             and report["zeroAtFileEofChecks"]==2 and report["emptyLiveStreamChecks"]==2
             and report["observedStreamSha256"]==report["expectedStreamSha256"]
             and report["observedSourceSha256"]==report["expectedSourceSha256"],"oracle_mismatch")
    finally:
        for channel in (receiver,sender):
            if channel is not None:
                try:channel.close()
                except OSError:report["cleanupError"]=True
        if fd is not None:
            try:os.close(fd)
            except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not report["cleanupError"]
    need(report["allOwnedObjectsRetired"],"cleanup_not_verified")
    report["hostSendfileOffsetsVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_memfd_sendfile_local_stream",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "stage":"not_started","outcome":"not_started","observedSendCounts":[],"observedFileOffsets":[],
        "streamComparedBytes":0,"sourceComparedBytes":0,"zeroAtFileEofChecks":0,"emptyLiveStreamChecks":0,
        "expectedStreamSha256":None,"observedStreamSha256":None,"expectedSourceSha256":None,"observedSourceSha256":None,
        "ownedAnonymousSourceVerified":False,"anonymousLocalStreamVerified":False,
        "explicitPreservedAndImplicitAdvancedVerified":False,"explicitShortTailAndZeroVerified":False,
        "implicitShortTailAndZeroVerified":False,"streamEofAfterShutdownVerified":False,"sourceUnchangedVerified":False,
        "allOwnedObjectsRetired":False,"cleanupError":False,"hostSendfileOffsetsVerified":False,
        "androidSendfileExecuted":False,"zeroCopyPerformanceVerified":False,"concurrentTransfersTested":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,"rawPayloadRetained":False,
        "privateAssetsUsed":False,"externalNetworkUsed":False,"emulatorExecuted":False,
        "sdkProvisionAttempted":False,"packageInstallAttempted":False,"permissionsChanged":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_sendfile_offsets_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except TimeoutError:report["outcome"]="bounded_stream_timeout"
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_sendfile_offsets_oracle_pass":report["hostSendfileOffsetsVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostSendfileOffsetsVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
