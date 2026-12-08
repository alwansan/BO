#!/usr/bin/env python3
"""Compare epoll edge-triggered and level-triggered readiness on one owned pipe."""
import errno
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import stat
import sys

PAIRS=[[0,0],[1,1],[0,1],[0,1],[0,0],[1,1],[0,0]]
WRITES=[64,35]
READS=[17,47,35]

def reference():
    return bytes((37*i+11)%256 for i in range(64)),bytes((23*i+91)%256 for i in range(35))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def trace_matches(pairs,writes,reads,payload,eagain):
    a,b=reference()
    return (pairs==PAIRS and writes==WRITES and reads==READS and
            payload==a+b and eagain==3)

def self_test():
    a,b=reference()
    assert len(a)==64 and len(b)==35 and a[:3]==bytes((11,48,85))
    assert a[:17]+a[17:]==a and sum(WRITES)==sum(READS)==99
    assert len(PAIRS)==7 and sum(row[0] for row in PAIRS)==2 and sum(row[1] for row in PAIRS)==4
    assert trace_matches(PAIRS,WRITES,READS,a+b,3)
    assert not trace_matches(PAIRS[:2]+[[1,1]]+PAIRS[3:],WRITES,READS,a+b,3)
    assert not trace_matches(PAIRS[:3]+[[0,0]]+PAIRS[4:],WRITES,READS,a+b,3)
    assert not trace_matches(PAIRS,WRITES,[18,46,35],a+b,3)
    assert not trace_matches(PAIRS,WRITES,READS,a+b[:-1]+bytes([b[-1]^1]),3)
    assert not trace_matches(PAIRS,WRITES,READS,a+b,2)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":9,
        "expectedPairedPollMasks":PAIRS,"expectedWriteCounts":WRITES,"expectedReadCounts":READS,
        "expectedComparedBytes":99,"expectedPayloadSha256":digest(a+b),"expectedEagainChecks":3,
        "expectedEdgeEvents":2,"expectedLevelEvents":4,"hostEpollEdgeLevelExecuted":False},sort_keys=True))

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
    need(hasattr(os,"pipe2") and hasattr(select,"epoll") and hasattr(select,"EPOLLET")
         and select.EPOLLIN==1,"required_api_missing")
    a,b=reference()
    report["expectedPayloadSha256"]=digest(a+b)
    reader=writer=edge=level=None
    edge_registered=level_registered=False
    payload=bytearray()

    def one_poll(poller):
        events=poller.poll(0,1)
        need(not events or (len(events)==1 and events[0][0]==reader),"unexpected_descriptor")
        return events[0][1] if events else 0

    def pair(index):
        row=[one_poll(edge),one_poll(level)]
        report["observedPairedPollMasks"].append(row)
        need(row==PAIRS[index],"readiness_mask_mismatch")

    def empty():
        try:
            os.read(reader,1)
        except BlockingIOError as exc:
            need(exc.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"unexpected_empty_errno")
            report["eagainChecks"]+=1
            return
        raise Blocked("empty_live_pipe_not_eagain")

    def write(data):
        n=os.write(writer,data)
        report["observedWriteCounts"].append(n)
        need(n==len(data),"short_write")

    def read(n,expected):
        data=os.read(reader,n)
        report["observedReadCounts"].append(len(data))
        need(data==expected,"payload_mismatch")
        payload.extend(data)
        report["comparedBytes"]+=len(data)

    try:
        report["stage"]="owned_objects"
        reader,writer=os.pipe2(os.O_NONBLOCK|os.O_CLOEXEC)
        sa,sb=os.fstat(reader),os.fstat(writer)
        need(stat.S_ISFIFO(sa.st_mode) and stat.S_ISFIFO(sb.st_mode) and (sa.st_dev,sa.st_ino)==(sb.st_dev,sb.st_ino)
             and all(not os.get_inheritable(fd) and fcntl.fcntl(fd,fcntl.F_GETFL)&os.O_NONBLOCK for fd in (reader,writer))
             and os.fpathconf(writer,"PC_PIPE_BUF")>=64,"pipe_identity_flags_or_capacity")
        edge,level=select.epoll(),select.epoll()
        need(edge.fileno()!=level.fileno() and all(not os.get_inheritable(e.fileno()) for e in (edge,level)),"epoll_identity_or_flags")
        report["ownedPipeAndPollersVerified"]=True
        edge.register(reader,select.EPOLLIN|select.EPOLLET)
        edge_registered=True
        level.register(reader,select.EPOLLIN)
        level_registered=True
        report["stage"]="initial_readiness"
        pair(0)
        empty()
        write(a)
        pair(1)
        pair(2)
        report["levelRepeatsWithoutNewInputVerified"]=True
        report["stage"]="partial_drain"
        read(17,a[:17])
        pair(3)
        report["partialReadEdgeSilentLevelReadyVerified"]=True
        read(47,a[17:])
        pair(4)
        empty()
        report["bothIdleAfterDrainVerified"]=True
        report["stage"]="second_input"
        write(b)
        pair(5)
        report["newDataReactivatesEdgeVerified"]=True
        read(35,b)
        pair(6)
        empty()
        report["finalDrainVerified"]=True
        report["observedPayloadSha256"]=digest(payload)
        report["edgeEvents"]=sum(row[0]==select.EPOLLIN for row in report["observedPairedPollMasks"])
        report["levelEvents"]=sum(row[1]==select.EPOLLIN for row in report["observedPairedPollMasks"])
        need(trace_matches(report["observedPairedPollMasks"],report["observedWriteCounts"],report["observedReadCounts"],
             bytes(payload),report["eagainChecks"]) and report["comparedBytes"]==99
             and report["edgeEvents"]==2 and report["levelEvents"]==4
             and report["observedPayloadSha256"]==report["expectedPayloadSha256"],"oracle_mismatch")
    finally:
        for poller,registered in ((edge,edge_registered),(level,level_registered)):
            if registered:
                try:
                    poller.unregister(reader)
                    report["registrationsRetired"]+=1
                except (OSError,KeyError,ValueError):report["cleanupError"]=True
            if poller is not None:
                try:poller.close()
                except OSError:report["cleanupError"]=True
        for fd in (writer,reader):
            if fd is not None:
                try:os.close(fd)
                except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not report["cleanupError"] and report["registrationsRetired"]==int(edge_registered)+int(level_registered)
    need(report["allOwnedObjectsRetired"] and report["registrationsRetired"]==2,"cleanup_not_verified")
    report["hostEpollEdgeLevelVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_pipe_epoll_edge_level",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "stage":"not_started","outcome":"not_started","observedPairedPollMasks":[],"observedWriteCounts":[],"observedReadCounts":[],
        "expectedPayloadSha256":None,"observedPayloadSha256":None,"comparedBytes":0,"eagainChecks":0,
        "edgeEvents":0,"levelEvents":0,"registrationsRetired":0,"ownedPipeAndPollersVerified":False,
        "levelRepeatsWithoutNewInputVerified":False,"partialReadEdgeSilentLevelReadyVerified":False,
        "bothIdleAfterDrainVerified":False,"newDataReactivatesEdgeVerified":False,"finalDrainVerified":False,
        "allOwnedObjectsRetired":False,"cleanupError":False,"hostEpollEdgeLevelVerified":False,
        "androidEpollExecuted":False,"concurrentWritersTested":False,"newWriteWhileUnreadTested":False,
        "hangupSemanticsTested":False,"oneShotRearmTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"privateAssetsUsed":False,
        "externalNetworkUsed":False,"emulatorExecuted":False,"sdkProvisionAttempted":False,"packageInstallAttempted":False,
        "permissionsChanged":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_epoll_edge_level_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_epoll_edge_level_oracle_pass":report["hostEpollEdgeLevelVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostEpollEdgeLevelVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
