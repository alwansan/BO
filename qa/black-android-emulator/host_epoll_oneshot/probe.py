#!/usr/bin/env python3
"""Independent host kernel epoll one-shot readiness test using only owned eventfds."""
import errno
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import sys

# Oracle is a fixed ordered logical trace, never raw fd values or measured timing.
EXPECTED = [
    ["register","A"],["register","B"],["idle","initial"],
    ["write","A",3],["event","A"],["write","A",5],["idle","A_disarmed"],
    ["write","B",7],["event","B"],["idle","both_disarmed"],
    ["rearm","A"],["event","A"],["read","A",8],["drained","A"],
    ["rearm","A"],["idle","A_empty_B_disarmed"],
    ["write","A",11],["event","A"],["rearm","B"],["event","B"],
    ["read","B",7],["drained","B"],["read","A",11],["drained","A"],
    ["rearm","B"],["rearm","A"],["idle","both_empty_rearmed"],
    ["unregister","A"],["unregister","B"],["idle","after_unregistration"],
]
def trace_hash(trace):
    return hashlib.sha256(json.dumps(trace,separators=(",",":"),ensure_ascii=True).encode("ascii")).hexdigest()

def self_test():
    assert len(EXPECTED)==30
    assert [x[1] for x in EXPECTED if x[0]=="event"]==["A","B","A","A","B"]
    assert sum(x[2] for x in EXPECTED if x[0]=="write")==26
    assert sum(x[2] for x in EXPECTED if x[0]=="read")==26
    assert [x[2] for x in EXPECTED if x[0]=="read"]==[8,7,11]
    assert sum(x[0]=="idle" for x in EXPECTED)==6
    assert sum(x[0]=="rearm" for x in EXPECTED)==5
    assert sum(x[0]=="drained" for x in EXPECTED)==3
    c=list(reversed(EXPECTED))
    assert trace_hash(c)!=trace_hash(EXPECTED)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":9,
                      "expectedTraceLength":30,"expectedTraceSha256":trace_hash(EXPECTED),
                      "hostEpollExecuted":False},sort_keys=True))

class Blocked(Exception):
    def __init__(self,code):self.code=code

def need(ok,code):
    if not ok:raise Blocked(code)

def run(report):
    owned={}
    ep=None
    registered=set()
    trace=[]
    def emit(*fields):
        event=list(fields)
        need(len(trace)<len(EXPECTED) and event==EXPECTED[len(trace)],"ordered_trace_mismatch")
        trace.append(event)
        report["observedTraceLength"]=len(trace)
    try:
        report["stage"]="api_admission"
        need(all(hasattr(os,k) for k in ("eventfd","eventfd_read","eventfd_write","EFD_NONBLOCK","EFD_CLOEXEC"))
             and all(hasattr(select,k) for k in ("epoll","EPOLLIN","EPOLLONESHOT")),
             "required_eventfd_or_epoll_api_unavailable")
        report["stage"]="owned_objects"
        ep=select.epoll()
        need(not os.get_inheritable(ep.fileno()),"epoll_cloexec_missing")
        for label in ("A","B"):
            fd=os.eventfd(0,os.EFD_NONBLOCK|os.EFD_CLOEXEC)
            owned[label]=fd
            need(not os.get_inheritable(fd) and fcntl.fcntl(fd,fcntl.F_GETFD)&fcntl.FD_CLOEXEC
                 and fcntl.fcntl(fd,fcntl.F_GETFL)&os.O_NONBLOCK,"eventfd_flags_mismatch")
        need(len(set(owned.values()))==2,"eventfd_identity_overlap")
        report["ownedEventfds"]=2
        report["descriptorFlagsVerified"]=True
        mask=select.EPOLLIN|select.EPOLLONESHOT
        def register(label):
            ep.register(owned[label],mask)
            registered.add(label)
            report["registrations"]+=1
            emit("register",label)
        def rearm(label):
            need(label in registered,"rearm_unregistered_descriptor")
            ep.modify(owned[label],mask)
            report["rearms"]+=1
            emit("rearm",label)
        def write(label,value):
            os.eventfd_write(owned[label],value)
            report["writes"]+=1
            report["writtenCounterTotal"]+=value
            emit("write",label,value)
        def ready(label):
            # A finite upper bound for waiting; no latency or scheduling claim.
            events=ep.poll(1.0,2)
            need(events==[(owned[label],select.EPOLLIN)],"unexpected_ready_set_or_mask")
            report["deliveredEvents"]+=1
            report["logicalDeliveryOrder"].append(label)
            emit("event",label)
        def idle(label):
            need(ep.poll(0,2)==[],"unexpected_ready_event")
            report["idlePolls"]+=1
            emit("idle",label)
        def read(label,expected):
            actual=os.eventfd_read(owned[label])
            need(actual==expected,"eventfd_counter_mismatch")
            report["readCounterValues"].append(actual)
            report["readCounterTotal"]+=actual
            emit("read",label,actual)
        def drained(label):
            try:
                os.eventfd_read(owned[label])
            except BlockingIOError as exc:
                need(exc.errno==errno.EAGAIN,"drain_errno_mismatch")
            else:
                raise Blocked("drained_counter_unexpectedly_readable")
            report["drainedEagainObservations"]+=1
            emit("drained",label)
        def unregister(label):
            ep.unregister(owned[label])
            registered.remove(label)
            report["unregistrations"]+=1
            emit("unregister",label)

        report["stage"]="initial_oneshot"
        register("A");register("B");idle("initial")
        write("A",3);ready("A")
        write("A",5);idle("A_disarmed")
        report["unreadDisarmedSuppressionVerified"]=True
        report["stage"]="independent_readiness"
        write("B",7);ready("B");idle("both_disarmed")
        report["independentDescriptorDeliveryVerified"]=True
        report["stage"]="rearm_unread"
        rearm("A");ready("A");read("A",8);drained("A")
        report["unreadCounterPreservedAcrossRearm"]=True
        report["stage"]="rearm_empty"
        rearm("A");idle("A_empty_B_disarmed")
        write("A",11);ready("A")
        report["emptyRearmThenNewWriteVerified"]=True
        report["stage"]="second_descriptor_rearm"
        rearm("B");ready("B");read("B",7);drained("B");read("A",11);drained("A")
        report["independentPendingCounterPreserved"]=True
        rearm("B");rearm("A");idle("both_empty_rearmed")
        report["stage"]="retirement"
        unregister("A");unregister("B");idle("after_unregistration")
        need(trace==EXPECTED and report["writtenCounterTotal"]==report["readCounterTotal"]==26,
             "final_trace_or_counter_mismatch")
        report["observedTraceSha256"]=trace_hash(trace)
        while owned:
            _,fd=owned.popitem()
            os.close(fd)
        ep.close()
        ep=None
        report["allOwnedObjectsRetired"]=True
        report["hostEpollOneshotVerified"]=True
    finally:
        if ep is not None:
            for label in registered:
                try:ep.unregister(owned[label])
                except (OSError,KeyError,ValueError):report["cleanupError"]=True
            try:ep.close()
            except OSError:report["cleanupError"]=True
        for fd in owned.values():
            try:os.close(fd)
            except OSError:report["cleanupError"]=True
        if report["cleanupError"]:
            report["hostEpollOneshotVerified"]=False

def main(output):
    if (os.environ.get("GITHUB_ACTIONS")!="true"
        or os.environ.get("GITHUB_REPOSITORY")!="alwansan/BO"
        or os.environ.get("GITHUB_REF")!="refs/heads/qa/black-android-emulator"
        or os.environ.get("RUNNER_ENVIRONMENT")!="github-hosted"
        or platform.machine()!="x86_64" or os.geteuid()==0):
        raise SystemExit("exact non-root hosted x86_64 lab branch required")
    report={"schema":1,"evidenceKind":"host_linux_eventfd_epoll_oneshot",
            "run":os.environ["GITHUB_RUN_ID"],"sourceRevision":os.environ["GITHUB_SHA"],
            "hostMachine":"x86_64","nonRoot":True,"ownedEventfds":0,"descriptorFlagsVerified":False,
            "registrations":0,"rearms":0,"unregistrations":0,"writes":0,"writtenCounterTotal":0,
            "readCounterTotal":0,"readCounterValues":[],"deliveredEvents":0,"logicalDeliveryOrder":[],
            "idlePolls":0,"drainedEagainObservations":0,"observedTraceLength":0,"observedTraceSha256":None,
            "unreadDisarmedSuppressionVerified":False,"independentDescriptorDeliveryVerified":False,
            "unreadCounterPreservedAcrossRearm":False,"emptyRearmThenNewWriteVerified":False,
            "independentPendingCounterPreserved":False,"allOwnedObjectsRetired":False,
            "hostEpollOneshotVerified":False,"cleanupError":False,
            "emulatorExecuted":False,"sdkProvisionAttempted":False,"packageInstallAttempted":False,
            "permissionsChanged":False,"androidLooperExecuted":False,"externalNetworkUsed":False,
            "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
            "sharedGameplayVerified":False,"privateAssetsUsed":False,"rawDescriptorsRetained":False,
            "timingPerformanceVerified":False,"historicalRootCauseVerified":False,
            "stage":"not_started","outcome":"not_started"}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_epoll_oneshot_oracle_pass" if report["hostEpollOneshotVerified"] else "cleanup_not_verified"
    except Blocked as exc:
        report["outcome"]=exc.code
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError):
        report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_epoll_oneshot_oracle_pass":
        report["hostEpollOneshotVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostEpollOneshotVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
