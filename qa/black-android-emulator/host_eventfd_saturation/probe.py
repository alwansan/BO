#!/usr/bin/env python3
"""Owned Linux eventfd counter saturation and nonblocking recovery."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import sys

MAX=(1<<64)-2
OPS=[["write","18446744073709551609"],["blocked_write","6"],["write","5"],["blocked_write","1"],["read","18446744073709551614"],["empty_read",None],["write","18446744073709551613"],["write","1"],["read","18446744073709551614"],["write","19"],["write","23"],["read","42"],["empty_read",None]]
COUNTERS=["0","18446744073709551609","18446744073709551609","18446744073709551614","18446744073709551614","0","0","18446744073709551613","18446744073709551614","0","19","42","0","0"]
ROWS=[[0,1],[1,1],[1,1],[1,0],[1,0],[0,1],[0,1],[1,1],[1,0],[0,1],[1,1],[1,1],[0,1],[0,1]]
WRITES=["18446744073709551609","5","18446744073709551613","1","19","23"]
BLOCKED=["6","1"]
READS=["18446744073709551614","18446744073709551614","42"]
TOTAL="36893488147419103270"

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def model():
    counter=0
    rows=[[0,1]]
    counters=["0"]
    writes=[];reads=[];blocked=[];empty=0
    for kind,text in OPS:
        value=int(text) if text is not None else None
        if kind=="write":
            assert 0<value<=MAX and counter+value<=MAX
            counter+=value;writes.append(text)
        elif kind=="blocked_write":
            assert 0<value<=MAX and counter+value>MAX
            blocked.append(text)
        elif kind=="read":
            assert counter==value and counter>0
            reads.append(str(counter));counter=0
        elif kind=="empty_read":
            assert counter==0
            empty+=1
        else:
            raise AssertionError("unknown operation")
        counters.append(str(counter))
        rows.append([int(counter>0),int(counter<MAX)])
    return rows,counters,writes,blocked,reads,empty

def matches(rows,writes,blocked,reads,empty):
    return rows==ROWS and writes==WRITES and blocked==BLOCKED and reads==READS and empty==2

def trace_hash(rows,writes,blocked,reads,empty):
    return hashlib.sha256(json.dumps([rows,writes,blocked,reads,empty],separators=(",",":")).encode()).hexdigest()

def self_test():
    rows,counters,writes,blocked,reads,empty=model()
    assert MAX==18446744073709551614
    assert rows==ROWS and counters==COUNTERS
    assert writes==WRITES and blocked==BLOCKED and reads==READS and empty==2
    assert len(OPS)==13 and len(rows)==14
    assert len(writes)==6 and len(blocked)==2 and len(reads)==3
    assert sum(map(int,writes))==sum(map(int,reads))==int(TOTAL)==2*MAX+42
    assert rows[1]==rows[2]==[1,1] and counters[1]==counters[2]
    assert rows[3]==rows[4]==[1,0] and counters[3]==counters[4]==str(MAX)
    assert rows[5]==rows[6]==[0,1] and rows[8]==[1,0]
    assert reads==[str(MAX),str(MAX),"42"]
    assert matches(rows,writes,blocked,reads,empty)
    assert not matches(rows[:3]+[[1,1]]+rows[4:],writes,blocked,reads,empty)
    assert not matches(rows,writes,blocked,[str(MAX-1),str(MAX),"42"],empty)
    assert not matches(rows,writes,blocked,reads,1)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,"hostEventfdSaturationExecuted":False,
        "expectedOperations":OPS,"expectedReferenceCounters":COUNTERS,"expectedReadiness":rows,
        "expectedWrites":writes,"expectedBlockedWrites":blocked,"expectedReads":reads,
        "expectedEmptyReads":empty,"expectedTotalWritten":TOTAL,"expectedTotalRead":TOTAL,
        "expectedTraceSha256":trace_hash(rows,writes,blocked,reads,empty)},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_eventfd_saturation",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostEventfdSaturationVerified":False,
        "androidEventfdSaturationExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "semaphoreModeTested":False,"kernelOverflowTested":False,"concurrentWritersTested":False,
        "blockingWaitTested":False,"epollRearmTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"cleanupError":False,"allOwnedObjectsRetired":False,
        "closedDescriptors":0,"retiredPollRegistrations":0,"stage":"admission",
        "outcome":"host_eventfd_saturation_blocked"}
    fd=None;poller=None;registered=False
    rows=[];writes=[];blocked=[];reads=[];empty=0;operations=[]
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(all(hasattr(os,k) for k in ["eventfd","eventfd_read","eventfd_write","EFD_NONBLOCK","EFD_CLOEXEC"]),"eventfd_api_unavailable")
        scope["stage"]="owned_eventfd"
        fd=os.eventfd(0,os.EFD_NONBLOCK|os.EFD_CLOEXEC)
        need(not os.get_blocking(fd) and not os.get_inheritable(fd),"descriptor_flags")
        poller=select.poll();poller.register(fd,select.POLLIN|select.POLLOUT);registered=True
        def observe():
            events=poller.poll(0)
            need(len(events)==1 and events[0][0]==fd,"unexpected_poll_descriptor")
            mask=events[0][1]
            need(mask!=0 and not mask&~(select.POLLIN|select.POLLOUT),"unexpected_poll_mask")
            row=[int(bool(mask&select.POLLIN)),int(bool(mask&select.POLLOUT))]
            need(row==ROWS[len(rows)],"readiness_mismatch")
            rows.append(row)
        observe()
        for index,(kind,text) in enumerate(OPS):
            scope["stage"]="operation_"+str(index+1)+"_"+kind
            if kind=="write":
                os.eventfd_write(fd,int(text));writes.append(text)
            elif kind=="blocked_write":
                try:os.eventfd_write(fd,int(text))
                except BlockingIOError as ex:
                    need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"blocked_write_errno")
                    blocked.append(text)
                else:raise Blocked("counter_limit_write_accepted")
            elif kind=="read":
                value=os.eventfd_read(fd)
                need(str(value)==text,"counter_read_mismatch")
                reads.append(str(value))
            elif kind=="empty_read":
                try:os.eventfd_read(fd)
                except BlockingIOError as ex:
                    need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"empty_read_errno")
                    empty+=1
                else:raise Blocked("empty_counter_readable")
            else:raise Blocked("unknown_operation")
            operations.append([kind,text]);observe()
        total_written=str(sum(map(int,writes)));total_read=str(sum(map(int,reads)))
        need(operations==OPS and matches(rows,writes,blocked,reads,empty) and total_written==total_read==TOTAL,"reference_trace_mismatch")
        scope.update({"observedOperations":operations,"observedReadiness":rows,"observedWrites":writes,
            "observedBlockedWrites":blocked,"observedReads":reads,"emptyReads":empty,
            "totalWritten":total_written,"totalRead":total_read,"maximumCounter":str(MAX),
            "observedTraceSha256":trace_hash(rows,writes,blocked,reads,empty),
            "expectedTraceSha256":trace_hash(ROWS,WRITES,BLOCKED,READS,2),
            "nearLimitRejectionVerified":True,"exactLimitVerified":True,"fullLimitWriteRejectionVerified":True,
            "fullLimitReadResetsVerified":True,"writableRecoveryVerified":True,
            "normalAccumulationAfterRecoveryVerified":True,"emptyReadEagainVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_eventfd_api_error";scope["errno"]=ex.errno
    finally:
        if registered:
            try:poller.unregister(fd);scope["retiredPollRegistrations"]=1
            except (KeyError,OSError,ValueError):scope["cleanupError"]=True
        if fd is not None:
            try:os.close(fd);scope["closedDescriptors"]=1
            except OSError:scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=scope["closedDescriptors"]==1 and scope["retiredPollRegistrations"]==1 and not scope["cleanupError"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_eventfd_saturation_oracle_pass","hostEventfdSaturationVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostEventfdSaturationVerified"] else 1)
    else:
        sys.exit(2)
