#!/usr/bin/env python3
"""Owned Linux per-call and shared open-description nonblocking scope."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import socket
import sys

OPS=[["initial"],["empty_call",2],["send",47],["recv_call",2,19],
     ["enable",2],["read",1,28],["empty_read",1],["empty_read",2],
     ["send",31],["read",1,11],["read",2,20],["disable",1],
     ["empty_call",1],["send",23],["recv_call",2,23],["empty_call",2]]
QUEUED=[0,0,47,28,28,0,0,0,31,20,0,0,0,23,0,0]
FLAGS=[[0,0,0]]*4+[[0,1,1]]*7+[[0,0,0]]*5
READY=[0,0,1,1,1,0,0,0,1,1,0,0,0,1,0,0]
SENDS=[47,31,23]
READS=[19,28,11,20,23]
COMPARED=101

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload(index,n):
    return bytes((17+71*index+31*i)%251+1 for i in range(n))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def model():
    shared=0;q=bytearray()
    flags=[];lengths=[];reads=[];sent=[];empties=[]
    for op in OPS:
        k=op[0]
        if k=="send":
            q.extend(payload(len(sent),op[1]));sent.append(op[1])
        elif k in ("recv_call","read"):
            if k=="read":
                assert shared==1
            n=op[2];assert len(q)>=n
            reads.append(bytes(q[:n]));del q[:n]
        elif k=="enable":
            shared=1
        elif k=="disable":
            shared=0
        elif k in ("empty_call","empty_read"):
            assert not q and (k=="empty_call" or shared==1)
            empties.append(op)
        flags.append([0,shared,shared]);lengths.append(len(q))
    return flags,lengths,reads,sent,empties

def matches(flags,ready,hashes,empty_calls,empty_reads):
    return (flags==FLAGS and ready==READY and hashes==[digest(x) for x in model()[2]]
            and empty_calls==3 and empty_reads==2)

def self_test():
    flags,lengths,reads,sends,empties=model();hashes=[digest(x) for x in reads]
    assert flags==FLAGS
    assert lengths==QUEUED
    assert [int(x>0) for x in lengths]==READY
    assert len(OPS)==len(FLAGS)==len(READY)==16
    assert sends==SENDS and sum(sends)==101
    assert [len(x) for x in reads]==READS
    assert sum(map(len,reads))==COMPARED
    assert sum(READY)==6
    assert flags[1]==[0,0,0] and flags[4]==[0,1,1] and flags[11]==[0,0,0]
    assert sum(x[0]=="empty_call" for x in empties)==3
    assert sum(x[0]=="empty_read" for x in empties)==2
    assert matches(flags,READY,hashes,3,2)
    assert not matches(flags[:4]+[[0,0,1]]+flags[5:],READY,hashes,3,2)
    assert not matches(flags,READY,hashes,2,2)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostNonblockingScopeExecuted":False,"expectedOperations":OPS,
        "expectedNonblockingFlags":flags,"expectedModelQueueLengths":lengths,
        "expectedReadiness":READY,"expectedSendLengths":sends,
        "expectedReadLengths":READS,"expectedReadSha256":hashes,
        "expectedComparedBytes":101,"expectedEmptyCalls":3,"expectedEmptyReads":2},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_nonblocking_scope",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostNonblockingScopeVerified":False,"androidNonblockingScopeExecuted":False,"emulatorExecuted":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False,"externalNetworkUsed":False,
        "privateAssetsUsed":False,"permissionsChanged":False,"packageInstallAttempted":False,
        "sdkProvisionAttempted":False,"crossProcessTested":False,"concurrentFlagChangesTested":False,
        "blockingWaitTested":False,"socketTimeoutTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"cleanupError":False,
        "allOwnedObjectsRetired":False,"closedSockets":0,"retiredPollRegistrations":0,
        "stage":"admission","outcome":"host_nonblocking_scope_blocked"}
    owned=[];poller=None;registered=[];flags=[];ready=[];hashes=[];sends=[];reads=[]
    empty_calls=0;empty_reads=0;q=bytearray()
    def actual_flags():
        return [int(not os.get_blocking(x.fileno())) for x in owned]
    def observe(step):
        row=actual_flags()
        need(row==FLAGS[step],"status_flag_scope")
        need(all(not os.get_inheritable(x.fileno()) for x in owned),"cloexec")
        masks=poller.poll(0)
        wanted={owned[n].fileno():select.POLLIN for n in (1,2)} if READY[step] else {}
        need(len(masks)==len(wanted) and dict(masks)==wanted,"readiness_mismatch")
        flags.append(row);ready.append(int(bool(masks)))
    def consume(k,slot,n):
        target=owned[slot]
        if k in ("read","empty_read"):
            need(not os.get_blocking(target.fileno()),"plain_read_requires_nonblocking")
            return os.read(target.fileno(),n)
        return target.recv(n,socket.MSG_DONTWAIT)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(hasattr(socket,"MSG_DONTWAIT") and hasattr(os,"set_blocking"),"required_api_unavailable")
        scope["stage"]="owned_setup"
        a,b=socket.socketpair(socket.AF_UNIX,socket.SOCK_STREAM);owned.extend([a,b])
        alias=b.dup();owned.append(alias)
        need(len({x.fileno() for x in owned})==3 and actual_flags()==[0,0,0],"initial_descriptors")
        poller=select.poll()
        for obj in owned[1:]:
            fd=obj.fileno();poller.register(fd,select.POLLIN);registered.append(fd)
        for step,op in enumerate(OPS):
            k=op[0];scope["stage"]="step_"+str(step)+"_"+k
            if k=="send":
                data=payload(len(sends),op[1])
                need(a.send(data,socket.MSG_DONTWAIT)==len(data),"short_send")
                sends.append(len(data));q.extend(data)
            elif k in ("recv_call","read"):
                _,slot,n=op;data=consume(k,slot,n)
                need(len(q)>=n and data==bytes(q[:n]),"exact_stream_read")
                del q[:n];reads.append(len(data));hashes.append(digest(data))
            elif k in ("empty_call","empty_read"):
                try:
                    consume(k,op[1],1)
                except BlockingIOError as ex:
                    need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK) and not q,"empty_errno")
                    if k=="empty_call":
                        empty_calls+=1
                    else:
                        empty_reads+=1
                else:
                    raise Blocked("unexpected_read")
            elif k in ("enable","disable"):
                os.set_blocking(owned[op[1]].fileno(),k=="disable")
            need(len(q)==QUEUED[step],"reference_queue_length")
            observe(step)
        need(matches(flags,ready,hashes,empty_calls,empty_reads) and sends==SENDS and reads==READS and not q,"reference_trace_mismatch")
        scope.update({"observedOperations":OPS,"observedNonblockingFlags":flags,
            "observedReadiness":ready,"observedSendLengths":sends,"observedReadLengths":reads,
            "observedReadSha256":hashes,"comparedBytes":sum(reads),"emptyCalls":empty_calls,
            "emptyReads":empty_reads,"statusFlagChanges":2,"perCallFlagIsolationVerified":True,
            "sharedNonblockingEnableVerified":True,"sharedNonblockingDisableVerified":True,
            "peerFlagIsolationVerified":True,"plainNonblockingEagainVerified":True,
            "cloexecVerified":True,"exactStreamReadbackVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_socket_api_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(registered):
            try:
                poller.unregister(fd);scope["retiredPollRegistrations"]+=1
            except (KeyError,OSError,ValueError):
                scope["cleanupError"]=True
        for obj in reversed(owned):
            try:
                obj.close();scope["closedSockets"]+=1
            except OSError:
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=(scope["closedSockets"]==3 and
            scope["retiredPollRegistrations"]==2 and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_nonblocking_scope_oracle_pass",hostNonblockingScopeVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostNonblockingScopeVerified"] else 1)
    else:
        sys.exit(2)
