#!/usr/bin/env python3
"""Owned AF_UNIX datagram head-length query, including a valid empty message."""
import array
import errno
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import socket
import sys
import termios

# Pairs are (FIONREAD byte count, immediate poll mask).
STATES=[[0,0],[0,1],[0,1],[37,1],[37,1],[51,1],[0,0],[23,1],[0,0]]
WRITES=[0,37,51,23]
READS=[0,37,51,23]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def reference():
    return [b"",bytes((19*i+31)%256 for i in range(37)),
            bytes((29*i+67)%256 for i in range(51)),
            bytes((37*i+101)%256 for i in range(23))]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def matches(states,writes,reads,empty_checks,peeks,payload):
    return (states==STATES and writes==WRITES and reads==READS
            and empty_checks==3 and peeks==[0,37] and payload==b"".join(reference()))

def self_test():
    rows=reference()
    payload=b"".join(rows)
    assert list(map(len,rows))==WRITES and sum(READS)==len(payload)==111
    assert STATES[0]==[0,0] and STATES[1]==STATES[2]==[0,1]
    assert STATES[3]==STATES[4]==[37,1] and STATES[5]==[51,1]
    assert matches(STATES,WRITES,READS,3,[0,37],payload)
    assert not matches(STATES[:1]+[[0,0]]+STATES[2:],WRITES,READS,3,[0,37],payload)
    assert not matches(STATES[:3]+[[88,1]]+STATES[4:],WRITES,READS,3,[0,37],payload)
    assert not matches(STATES,WRITES,[37,51,23],3,[0,37],payload)
    assert not matches(STATES,WRITES,READS,2,[0,37],payload)
    assert not matches(STATES,WRITES,READS,3,[0,36],payload)
    assert not matches(STATES,WRITES,READS,3,[0,37],payload[:-1])
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":10,
        "expectedStates":STATES,"expectedWriteCounts":WRITES,"expectedReadCounts":READS,
        "expectedEmptyChecks":3,"expectedPeekCounts":[0,37],"expectedComparedBytes":111,
        "expectedConsumedRecords":4,"expectedZeroLengthRecords":1,
        "expectedPayloadSha256":digest(payload),"hostDatagramPendingLengthExecuted":False},sort_keys=True))

def admitted():
    return (os.environ.get("GITHUB_ACTIONS")=="true"
        and os.environ.get("GITHUB_REPOSITORY")=="alwansan/BO"
        and os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator"
        and os.environ.get("RUNNER_ENVIRONMENT")=="github-hosted"
        and platform.machine()=="x86_64" and os.geteuid()!=0)

def run(report):
    report["stage"]="host_admission"
    need(admitted(),"host_admission_rejected")
    need(hasattr(termios,"FIONREAD") and hasattr(socket,"MSG_PEEK")
         and hasattr(socket.socket,"recvmsg") and array.array("i").itemsize==4,
         "required_api_missing")
    rows=reference()
    report["expectedPayloadSha256"]=digest(b"".join(rows))
    sender=receiver=poller=None
    registered=False
    observed=bytearray()

    def state(index):
        value=array.array("i",[-1])
        ret=fcntl.ioctl(receiver.fileno(),termios.FIONREAD,value,True)
        need(ret==0 and value[0]>=0,"pending_length_query")
        events=poller.poll(0)
        need(not events or (len(events)==1 and events[0][0]==receiver.fileno()),"poll_descriptor")
        mask=events[0][1] if events else 0
        pair=[value[0],mask]
        report["observedStates"].append(pair)
        need(pair==STATES[index],"state_mismatch")

    def empty():
        try:
            receiver.recvmsg(64)
        except BlockingIOError as exc:
            need(exc.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"empty_errno")
            report["emptyChecks"]+=1
            return
        raise Blocked("unexpected_record")

    def send(index):
        n=sender.send(rows[index])
        report["observedWriteCounts"].append(n)
        need(n==len(rows[index]),"send_count")

    def receive(index,peek=False):
        data,anc,flags,_=receiver.recvmsg(64,0,socket.MSG_PEEK if peek else 0)
        need(not anc and not flags&(socket.MSG_TRUNC|socket.MSG_CTRUNC),"message_shape")
        need(data==rows[index],"payload_mismatch")
        if peek:
            report["observedPeekCounts"].append(len(data))
        else:
            report["observedReadCounts"].append(len(data))
            report["consumedRecords"]+=1
            report["zeroLengthRecords"]+=int(len(data)==0)
            report["comparedBytes"]+=len(data)
            observed.extend(data)

    try:
        report["stage"]="owned_socketpair"
        sender,receiver=socket.socketpair(socket.AF_UNIX,socket.SOCK_DGRAM)
        for channel in (sender,receiver):
            channel.setblocking(False)
        need(sender.fileno()!=receiver.fileno() and all(
            s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_DGRAM
            and not os.get_blocking(s.fileno()) and not os.get_inheritable(s.fileno())
            for s in (sender,receiver)),"socket_flags_or_identity")
        report["ownedDatagramPairVerified"]=True
        poller=select.poll()
        poller.register(receiver.fileno(),select.POLLIN)
        registered=True
        state(0)
        empty()

        report["stage"]="zero_length_head"
        send(0)
        send(1)
        send(2)
        state(1)
        report["zeroLengthHeadDistinguishedFromEmptyVerified"]=True
        receive(0,True)
        state(2)
        report["zeroLengthPeekPreservesRecordVerified"]=True
        receive(0)
        state(3)
        report["zeroLengthConsumedRevealsNextVerified"]=True

        report["stage"]="positive_head_lengths"
        receive(1,True)
        state(4)
        report["positivePeekPreservesRecordVerified"]=True
        receive(1)
        state(5)
        report["headLengthNotQueuedTotalVerified"]=True
        receive(2)
        state(6)
        empty()
        report["drainedQueueVerified"]=True

        report["stage"]="fresh_record"
        send(3)
        state(7)
        receive(3)
        state(8)
        empty()
        report["freshRecordAfterDrainVerified"]=True
        report["observedPayloadSha256"]=digest(observed)
        need(matches(report["observedStates"],report["observedWriteCounts"],
             report["observedReadCounts"],report["emptyChecks"],report["observedPeekCounts"],bytes(observed))
             and report["comparedBytes"]==111 and report["consumedRecords"]==4
             and report["zeroLengthRecords"]==1
             and report["observedPayloadSha256"]==report["expectedPayloadSha256"],"oracle_mismatch")
    finally:
        if registered:
            try:
                poller.unregister(receiver.fileno())
                registered=False
                report["pollRegistrationRetired"]=True
            except (OSError,KeyError,ValueError):report["cleanupError"]=True
        for channel in (receiver,sender):
            if channel is not None:
                try:channel.close()
                except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not registered and not report["cleanupError"]
    need(report["allOwnedObjectsRetired"] and report["pollRegistrationRetired"],"cleanup_not_verified")
    report["hostDatagramPendingLengthVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_datagram_pending_length",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"stage":"not_started","outcome":"not_started",
        "observedStates":[],"observedWriteCounts":[],"observedReadCounts":[],"observedPeekCounts":[],
        "emptyChecks":0,"comparedBytes":0,"consumedRecords":0,"zeroLengthRecords":0,
        "expectedPayloadSha256":None,"observedPayloadSha256":None,"ownedDatagramPairVerified":False,
        "zeroLengthHeadDistinguishedFromEmptyVerified":False,"zeroLengthPeekPreservesRecordVerified":False,
        "zeroLengthConsumedRevealsNextVerified":False,"positivePeekPreservesRecordVerified":False,
        "headLengthNotQueuedTotalVerified":False,"drainedQueueVerified":False,"freshRecordAfterDrainVerified":False,
        "pollRegistrationRetired":False,"allOwnedObjectsRetired":False,"cleanupError":False,
        "hostDatagramPendingLengthVerified":False,"androidDatagramPendingLengthExecuted":False,
        "inetUdpTested":False,"streamLengthSemanticsTested":False,"concurrentSendersTested":False,
        "queueCapacityTested":False,"timingPerformanceVerified":False,"rawDescriptorsRetained":False,
        "rawPayloadRetained":False,"privateAssetsUsed":False,"externalNetworkUsed":False,"emulatorExecuted":False,
        "sdkProvisionAttempted":False,"packageInstallAttempted":False,"permissionsChanged":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_datagram_pending_length_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_datagram_pending_length_oracle_pass":report["hostDatagramPendingLengthVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostDatagramPendingLengthVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
