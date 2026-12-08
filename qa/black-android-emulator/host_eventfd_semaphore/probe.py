#!/usr/bin/env python3
"""Host-only differential eventfd semaphore/counter consumption oracle."""
import errno
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import sys

EXPECTED = [["ready",["S","C"]],["read","S",1],["ready",["S","C"]],["read","C",3],["ready",["S"]],["write","S",2],["write","C",2],["ready",["S","C"]],["read","S",1],["read","C",2],["ready",["S"]],["read","S",1],["read","S",1],["read","S",1],["ready",[]],["drain","S"],["drain","C"],["write","S",4],["write","C",4],["ready",["S","C"]],["read","C",4],["read","S",1],["ready",["S"]],["read","S",1],["read","S",1],["read","S",1],["ready",[]],["drain","S"],["drain","C"]]

def digest(trace):
    return hashlib.sha256(json.dumps(trace,separators=(",",":"),ensure_ascii=True).encode("ascii")).hexdigest()

def self_test():
    assert len(EXPECTED)==29
    counts={"S":3,"C":3}
    totals={"S":0,"C":0}
    reads={"S":0,"C":0}
    readiness=0
    drained=0
    for item in EXPECTED:
        kind=item[0]
        if kind=="ready":
            assert item[1]==[label for label in ("S","C") if counts[label]>0]
            readiness+=1
        elif kind=="write":
            counts[item[1]]+=item[2]
        elif kind=="read":
            label,value=item[1:]
            assert counts[label]>0 and value==(1 if label=="S" else counts[label])
            counts[label]-=value
            totals[label]+=value
            reads[label]+=1
        else:
            assert kind=="drain" and counts[item[1]]==0
            drained+=1
    assert counts=={"S":0,"C":0}
    assert totals=={"S":9,"C":9}
    assert reads=={"S":9,"C":3}
    assert readiness==9 and drained==4
    assert digest(EXPECTED)!=digest(list(reversed(EXPECTED)))
    print(json.dumps({"oracleSelfTestPassed":True,"expectedTraceLength":len(EXPECTED),
                      "expectedTraceSha256":digest(EXPECTED),"expectedReadCounts":reads,
                      "expectedConsumedUnits":totals,"hostEventfdExecuted":False},sort_keys=True))

class Blocked(Exception):
    pass

def need(ok,code):
    if not ok:
        raise Blocked(code)

def run(report):
    owned={}
    registered=set()
    poller=None
    trace=[]
    def emit(*fields):
        event=list(fields)
        need(len(trace)<len(EXPECTED) and event==EXPECTED[len(trace)],"ordered_trace_mismatch")
        trace.append(event)
        report["observedTraceLength"]=len(trace)
    try:
        report["stage"]="api_admission"
        need(all(hasattr(os,k) for k in ("eventfd","eventfd_read","eventfd_write",
                 "EFD_NONBLOCK","EFD_CLOEXEC","EFD_SEMAPHORE"))
             and hasattr(select,"poll"),"required_eventfd_api_unavailable")
        report["stage"]="owned_objects"
        poller=select.poll()
        for label in ("S","C"):
            flags=os.EFD_NONBLOCK|os.EFD_CLOEXEC
            if label=="S":
                flags|=os.EFD_SEMAPHORE
            fd=os.eventfd(3,flags)
            owned[label]=fd
            need(not os.get_inheritable(fd) and
                 fcntl.fcntl(fd,fcntl.F_GETFD)&fcntl.FD_CLOEXEC and
                 fcntl.fcntl(fd,fcntl.F_GETFL)&os.O_NONBLOCK,"descriptor_flags_mismatch")
            poller.register(fd,select.POLLIN)
            registered.add(label)
        need(len(set(owned.values()))==2,"descriptor_identity_overlap")
        report["ownedEventfds"]=2
        report["descriptorFlagsVerified"]=True
        report["initialUnits"]={"S":3,"C":3}
        report["stage"]="differential_consumption"
        for item in EXPECTED:
            kind=item[0]
            if kind=="ready":
                events=poller.poll(0)
                by_fd={fd:label for label,fd in owned.items()}
                need(len(events)==len(set(fd for fd,_ in events)) and
                     all(fd in by_fd and mask==select.POLLIN for fd,mask in events),
                     "unexpected_ready_identity_or_mask")
                labels=[label for label in ("S","C") if owned[label] in {fd for fd,_ in events}]
                need(labels==item[1],"ready_set_mismatch")
                report["readySetObservations"]+=1
                if not labels:
                    report["emptyReadySets"]+=1
                emit("ready",labels)
            elif kind=="write":
                label,value=item[1:]
                os.eventfd_write(owned[label],value)
                report["writeCounts"][label]+=1
                report["writtenUnits"][label]+=value
                emit("write",label,value)
            elif kind=="read":
                label,value=item[1:]
                got=os.eventfd_read(owned[label])
                need(got==value,"read_value_mismatch")
                report["readValues"][label].append(got)
                report["consumedUnits"][label]+=got
                emit("read",label,got)
            else:
                label=item[1]
                try:
                    os.eventfd_read(owned[label])
                except BlockingIOError as exc:
                    need(exc.errno==errno.EAGAIN,"drain_errno_mismatch")
                else:
                    raise Blocked("drained_counter_unexpectedly_readable")
                report["drainedEagainObservations"]+=1
                emit("drain",label)
        need(trace==EXPECTED and report["readValues"]=={"S":[1]*9,"C":[3,2,4]}
             and report["consumedUnits"]=={"S":9,"C":9}
             and report["writtenUnits"]=={"S":6,"C":6},"final_oracle_mismatch")
        report["observedTraceSha256"]=digest(trace)
        report["semaphoreUnitReadsVerified"]=True
        report["ordinaryAggregateReadsVerified"]=True
        report["independentReadinessVerified"]=True
        report["reusedAfterDrainVerified"]=True
        report["stage"]="retirement"
        for label in ("S","C"):
            poller.unregister(owned[label])
            registered.remove(label)
        need(poller.poll(0)==[],"readiness_after_unregister")
        report["finalUnregisteredPollEmpty"]=True
        while owned:
            _,fd=owned.popitem()
            os.close(fd)
        report["allOwnedObjectsRetired"]=True
        report["hostEventfdSemaphoreVerified"]=True
    finally:
        if poller is not None:
            for label in registered:
                try:
                    poller.unregister(owned[label])
                except (OSError,KeyError,ValueError):
                    report["cleanupError"]=True
        for fd in owned.values():
            try:
                os.close(fd)
            except OSError:
                report["cleanupError"]=True
        if report["cleanupError"]:
            report["hostEventfdSemaphoreVerified"]=False

def main(output):
    if (os.environ.get("GITHUB_ACTIONS")!="true"
        or os.environ.get("GITHUB_REPOSITORY")!="alwansan/BO"
        or os.environ.get("GITHUB_REF")!="refs/heads/qa/black-android-emulator"
        or os.environ.get("RUNNER_ENVIRONMENT")!="github-hosted"
        or platform.machine()!="x86_64" or os.geteuid()==0):
        raise SystemExit("exact non-root hosted x86_64 lab branch required")
    report={"schema":1,"evidenceKind":"host_linux_eventfd_semaphore_counter_differential",
            "run":os.environ["GITHUB_RUN_ID"],"sourceRevision":os.environ["GITHUB_SHA"],
            "hostMachine":"x86_64","nonRoot":True,"ownedEventfds":0,"descriptorFlagsVerified":False,
            "initialUnits":None,"writeCounts":{"S":0,"C":0},"writtenUnits":{"S":0,"C":0},
            "readValues":{"S":[],"C":[]},"consumedUnits":{"S":0,"C":0},
            "readySetObservations":0,"emptyReadySets":0,"drainedEagainObservations":0,
            "observedTraceLength":0,"observedTraceSha256":None,"semaphoreUnitReadsVerified":False,
            "ordinaryAggregateReadsVerified":False,"independentReadinessVerified":False,
            "reusedAfterDrainVerified":False,"finalUnregisteredPollEmpty":False,
            "allOwnedObjectsRetired":False,"hostEventfdSemaphoreVerified":False,"cleanupError":False,
            "emulatorExecuted":False,"sdkProvisionAttempted":False,"packageInstallAttempted":False,
            "permissionsChanged":False,"androidLooperExecuted":False,"externalNetworkUsed":False,
            "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
            "sharedGameplayVerified":False,"privateAssetsUsed":False,"rawDescriptorsRetained":False,
            "timingPerformanceVerified":False,"concurrentWaitersTested":False,
            "historicalRootCauseVerified":False,"stage":"not_started","outcome":"not_started"}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_eventfd_semaphore_oracle_pass" if report["hostEventfdSemaphoreVerified"] else "cleanup_not_verified"
    except Blocked as exc:
        report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError):
        report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_eventfd_semaphore_oracle_pass":
        report["hostEventfdSemaphoreVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostEventfdSemaphoreVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
