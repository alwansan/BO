#!/usr/bin/env python3
"""Owned Linux epoll duplicate registration lifetime."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import sys

OPS=[["initial"],["write",41],["read",13],["close_original"],
     ["unregister_duplicate"],["read",28],["write",37],["read",37],
     ["write",23],["close_last_reader"]]
EVENTS=[[],[0,1],[0,1],[0,1],[0],[],[0],[],[0],[]]
QUEUED=[0,41,28,28,28,0,37,0,23,0]
WRITES=[41,37,23]
READS=[13,28,37]
COMPARED=78

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload(index,length):
    return bytes((17+71*index+31*i)%251+1 for i in range(length))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def model():
    readers={0,1}
    registrations={0,1}
    queued=bytearray()
    events=[];counts=[];reads=[];write_index=0;discarded=0
    for op in OPS:
        kind=op[0]
        if kind=="write":
            queued.extend(payload(write_index,op[1]));write_index+=1
        elif kind=="read":
            assert 1 in readers and len(queued)>=op[1]
            reads.append(bytes(queued[:op[1]]));del queued[:op[1]]
        elif kind=="close_original":
            readers.remove(0)
        elif kind=="unregister_duplicate":
            registrations.remove(1)
        elif kind=="close_last_reader":
            readers.remove(1);registrations.clear()
            discarded=len(queued);queued.clear()
        events.append(sorted(registrations) if queued else [])
        counts.append(len(queued))
    return events,counts,reads,discarded

def matches(events,reads,empty_checks,writer_error):
    return events==EVENTS and reads==[digest(x) for x in model()[2]] and empty_checks==3 and writer_error

def self_test():
    events,counts,reads,discarded=model()
    assert events==EVENTS
    assert counts==QUEUED
    assert len(OPS)==len(EVENTS)==len(QUEUED)==10
    assert [op[1] for op in OPS if op[0]=="write"]==WRITES
    assert [op[1] for op in OPS if op[0]=="read"]==READS
    assert sum(WRITES)==101
    assert sum(READS)==COMPARED==78
    assert discarded==23 and sum(WRITES)==COMPARED+discarded
    assert events[3]==[0,1] and events[4]==[0]
    assert events[8]==[0] and events[9]==[]
    assert sum(map(len,events))==9
    hashes=[digest(x) for x in reads]
    assert matches(events,hashes,3,True)
    assert not matches(events[:3]+[[1]]+events[4:],hashes,3,True)
    assert not matches(events,hashes,3,False)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostEpollDuplicateLifetimeExecuted":False,"expectedOperations":OPS,
        "expectedEvents":events,"expectedModelQueueLengths":counts,
        "expectedWrites":WRITES,"expectedReads":READS,"expectedReadSha256":hashes,
        "expectedComparedBytes":78,"expectedUnconsumedBytesAtLastClose":23,
        "expectedEmptyChecks":3,"expectedEventCount":9},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_epoll_duplicate_lifetime",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostEpollDuplicateLifetimeVerified":False,"androidEpollDuplicateLifetimeExecuted":False,
        "emulatorExecuted":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "edgeTriggeredTested":False,"oneShotTested":False,"blockingWaitTested":False,
        "concurrentCloseTested":False,"descriptorNumberReuseTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"cleanupError":False,
        "allOwnedObjectsRetired":False,"closedPipeDescriptors":0,"closedEpollDescriptors":0,
        "explicitEpollRemovals":0,"automaticEpollRemovals":0,"retiredPollRegistrations":0,
        "stage":"admission","outcome":"host_epoll_duplicate_lifetime_blocked"}
    owned=[];ep=None;poller=None;poll_registered=False
    events=[];hashes=[];writes=[];reads=[];empty_checks=0;writer_error=False
    reference_queue=bytearray()
    def close(fd):
        owned.remove(fd)
        try:
            os.close(fd);scope["closedPipeDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True;raise
    def observe(step):
        observed=ep.poll(0,4)
        normal=[]
        for fd,mask in observed:
            need(fd in tags and mask==select.EPOLLIN,"unexpected_event")
            normal.append(tags[fd])
        normal.sort()
        need(normal==EVENTS[step],"event_set_mismatch")
        events.append(normal)
    def expect_empty():
        nonlocal empty_checks
        try:
            os.read(duplicate,1)
        except BlockingIOError as ex:
            need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"empty_errno")
            empty_checks+=1
        else:
            raise Blocked("unexpected_readable_data")
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(hasattr(select,"epoll") and hasattr(os,"pipe2"),"required_api_unavailable")
        scope["stage"]="owned_setup"
        original,writer=os.pipe2(os.O_NONBLOCK|os.O_CLOEXEC);owned.extend([original,writer])
        duplicate=os.dup(original);owned.append(duplicate)
        need(len(set(owned))==3 and all(not os.get_blocking(fd) and not os.get_inheritable(fd) for fd in owned),"descriptor_flags")
        ep=select.epoll()
        need(not os.get_inheritable(ep.fileno()),"epoll_cloexec")
        tags={original:0,duplicate:1}
        ep.register(original,select.EPOLLIN);ep.register(duplicate,select.EPOLLIN)
        poller=select.poll();poller.register(writer,select.POLLOUT);poll_registered=True
        need(poller.poll(0)==[(writer,select.POLLOUT)],"initial_writer_readiness")
        for step,op in enumerate(OPS):
            kind=op[0];scope["stage"]="step_"+str(step)+"_"+kind
            if kind=="write":
                data=payload(len(writes),op[1])
                need(os.write(writer,data)==len(data),"short_pipe_write")
                writes.append(len(data));reference_queue.extend(data)
            elif kind=="read":
                data=os.read(duplicate,op[1])
                wanted=bytes(reference_queue[:op[1]])
                need(len(wanted)==op[1] and data==wanted,"pipe_readback")
                del reference_queue[:op[1]]
                reads.append(len(data));hashes.append(digest(data))
            elif kind=="close_original":
                close(original)
            elif kind=="unregister_duplicate":
                ep.unregister(duplicate);scope["explicitEpollRemovals"]=1
            elif kind=="close_last_reader":
                need(len(reference_queue)==23,"reference_unconsumed_length")
                close(duplicate)
                observed=poller.poll(0)
                need(len(observed)==1 and observed[0][0]==writer and observed[0][1]&select.POLLERR!=0,"no_reader_writer_error")
                writer_error=True
            observe(step)
            if kind=="close_last_reader":
                scope["automaticEpollRemovals"]=1
            if step in (0,5,7):
                expect_empty()
        need(matches(events,hashes,empty_checks,writer_error) and writes==WRITES and reads==READS,"reference_trace_mismatch")
        scope.update({"observedOperations":OPS,"observedEvents":events,
            "observedWrites":writes,"observedReads":reads,"observedReadSha256":hashes,
            "eventCount":sum(map(len,events)),"comparedBytes":sum(reads),
            "unconsumedReferenceBytesAtLastClose":len(reference_queue),
            "emptyChecks":empty_checks,"duplicateRegistrationsVerified":True,
            "originalCloseRetentionVerified":True,"explicitDuplicateRemovalVerified":True,
            "lastReaderAutoRemovalVerified":True,"writerErrorAfterLastReaderVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_epoll_api_error";scope["errno"]=ex.errno
    finally:
        if poll_registered:
            try:
                poller.unregister(writer);scope["retiredPollRegistrations"]=1
            except (KeyError,OSError,ValueError):
                scope["cleanupError"]=True
        if ep is not None:
            try:
                ep.close();scope["closedEpollDescriptors"]=1
            except OSError:
                scope["cleanupError"]=True
        for fd in reversed(owned[:]):
            try:
                close(fd)
            except OSError:
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=(scope["closedPipeDescriptors"]==3 and
            scope["closedEpollDescriptors"]==1 and scope["explicitEpollRemovals"]==1 and
            scope["automaticEpollRemovals"]==1 and scope["retiredPollRegistrations"]==1 and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_epoll_duplicate_lifetime_oracle_pass",hostEpollDuplicateLifetimeVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostEpollDuplicateLifetimeVerified"] else 1)
    else:
        sys.exit(2)
