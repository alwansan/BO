#!/usr/bin/env python3
"""Owned AF_UNIX half-close readiness through positive zero-timeout ppoll."""
import ctypes as C
import fcntl
import hashlib
import json
import os
import platform
import select
import socket
import sys
from pathlib import Path

IN=1
OUT=4
RDHUP=8192
# Logical endpoints 0 and 1. -1 is the documented ignored pollfd slot.
INTERESTS=[[0,IN|RDHUP],[1,IN|RDHUP],[1,IN],[1,OUT],[1,0],[-1,IN|OUT]]
SENDS=[[0,17,37],[1,59,23]]
READS=[[1,11,11],[1,26,26],[1,7,0],[0,23,23]]
ACTIONS=[["snap",0],["send",0],["snap",1],["shutdown",0],["snap",2],
         ["read",0],["snap",3],["read",1],["snap",4],["read",2],
         ["send",1],["snap",5],["read",3],["snap",6]]
READY=[[0,0,0,4,0,0],[0,1,1,4,0,0],[0,8193,1,4,0,0],
       [0,8193,1,4,0,0],[0,8193,1,4,0,0],[1,8193,1,4,0,0],[0,8193,1,4,0,0]]
COUNTS=[1,3,3,3,3,4,3]
BUFFER=64
PAYLOAD=60
COMPARED=256

class Blocked(Exception):
    pass

class Pollfd(C.Structure):
    _fields_=[("fd",C.c_int),("events",C.c_short),("revents",C.c_short)]

class Timespec(C.Structure):
    _fields_=[("tv_sec",C.c_long),("tv_nsec",C.c_long)]

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def sha(b): return hashlib.sha256(b).hexdigest()

def filled(b): return b+bytes([0xa5])*(BUFFER-len(b))

def model():
    queues=[b"",b""];closed=[False,False]
    ready=[];counts=[];hashes=[]
    for kind,i in ACTIONS:
        if kind=="send":
            sender,seed,n=SENDS[i]
            assert not closed[sender]
            queues[1-sender]+=data(seed,n)
        elif kind=="shutdown":
            assert not closed[i];closed[i]=True
        elif kind=="read":
            receiver,request,n=READS[i]
            b=queues[receiver][:request]
            assert len(b)==n and (len(b)==request or closed[1-receiver])
            queues[receiver]=queues[receiver][n:];hashes.append(sha(filled(b)))
        else:
            assert i==len(ready)
            row=[]
            for slot,events in INTERESTS:
                if slot<0: row.append(0);continue
                mask=(IN if queues[slot] or closed[1-slot] else 0)
                if not closed[slot]: mask|=OUT
                if closed[1-slot]: mask|=RDHUP
                row.append(mask&events)
            ready.append(row);counts.append(sum(x!=0 for x in row))
    assert queues==[b"",b""] and closed==[True,False]
    return ready,counts,hashes

def reference():
    ready,counts,hashes=model()
    return dict(expectedActions=ACTIONS,expectedInterests=INTERESTS,expectedSendSpecs=SENDS,
        expectedReadSpecs=READS,expectedReadyMasks=ready,expectedReturnCounts=counts,
        expectedReadBufferSha256=hashes,expectedPpollCalls=7,expectedPollfdViews=42,
        expectedSendCalls=2,expectedReadCalls=4,expectedShutdownCalls=1,expectedEofReads=1,
        expectedPayloadBytes=PAYLOAD,expectedComparedBytes=COMPARED,expectedClosedSockets=2)

def self_test():
    r=reference()
    assert len(ACTIONS)==14 and len(INTERESTS)==6
    assert r["expectedReadyMasks"]==READY
    assert r["expectedReturnCounts"]==COUNTS
    assert all(row[4:]==[0,0] for row in READY)
    assert READY[0]==[0,0,0,4,0,0]
    assert READY[1][1:3]==[1,1]
    assert all(row[1:3]==[8193,1] for row in READY[2:])
    assert READY[5][0]==IN and READY[6][0]==0
    assert sum(n for _,_,n in SENDS)==PAYLOAD
    assert sum(n for _,_,n in READS)==PAYLOAD
    assert r["expectedReadBufferSha256"][0]==sha(filled(data(17,37)[:11]))
    assert r["expectedReadBufferSha256"][1]==sha(filled(data(17,37)[11:]))
    assert r["expectedReadBufferSha256"][2]==sha(filled(b""))
    assert r["expectedPollfdViews"]==7*6 and r["expectedComparedBytes"]==4*BUFFER
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=14,hostPpollHalfcloseExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_ppoll_halfclose",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostPpollHalfcloseVerified=False,androidPpollHalfcloseExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,signalMaskChanged=False,signalInterruptionTested=False,blockingWaitTested=False,
        timeoutDurationMeasured=False,concurrentMutationTested=False,timingPerformanceVerified=False,
        rawDescriptorsRetained=False,rawPayloadRetained=False,rawAddressesRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,closedSockets=0,stage="admission",outcome="host_ppoll_halfclose_blocked")
    sockets=[];actions=[];sends=[];reads=[];shutdowns=[];observed=[];counts=[];hashes=[];interests=[]
    sent=received=compared=views=0;queues=[b"",b""];ref=reference()
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(C.sizeof(Pollfd)==8 and C.sizeof(Timespec)==16 and C.sizeof(C.c_ulong)==8,"ppoll_abi")
        need(select.POLLIN==IN and select.POLLOUT==OUT and getattr(select,"POLLRDHUP",None)==RDHUP,"event_mask_abi")
        libc=C.CDLL(None,use_errno=True);need(hasattr(libc,"ppoll"),"ppoll_unavailable")
        ppoll=libc.ppoll;ppoll.argtypes=[C.POINTER(Pollfd),C.c_ulong,C.POINTER(Timespec),C.c_void_p];ppoll.restype=C.c_int
        r["stage"]="owned_setup"
        sockets.extend(socket.socketpair(socket.AF_UNIX,socket.SOCK_STREAM|socket.SOCK_NONBLOCK|socket.SOCK_CLOEXEC))
        fds=[s.fileno() for s in sockets]
        need(len(set(fds))==2 and all(fd>=0 for fd in fds),"owned_descriptors")
        for s in sockets:
            need(s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_STREAM and
                 not os.get_inheritable(s.fileno()) and not s.getblocking(),"owned_stream_flags")
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        need(all(x&os.O_NONBLOCK for x in flags),"nonblocking_status")
        for kind,i in ACTIONS:
            r["stage"]=kind+"_"+str(i)
            if kind=="send":
                sender,seed,n=SENDS[i];b=data(seed,n);got=sockets[sender].send(b)
                need(got==n,"exact_send");queues[1-sender]+=b;sent+=got;sends.append([sender,seed,got])
            elif kind=="shutdown":
                sockets[i].shutdown(socket.SHUT_WR);shutdowns.append(i)
            elif kind=="read":
                receiver,request,n=READS[i];want=queues[receiver][:request]
                need(len(want)==n,"valid_read")
                buf=bytearray([0xa5])*BUFFER
                got=sockets[receiver].recv_into(memoryview(buf)[:request],request)
                need(got==n and bytes(buf)==filled(want),"exact_read_and_tail")
                queues[receiver]=queues[receiver][got:]
                received+=got;compared+=len(buf);reads.append([receiver,request,got]);hashes.append(sha(buf))
            else:
                arr=(Pollfd*len(INTERESTS))(*[Pollfd(fds[slot] if slot>=0 else -1,events,0x5a5a) for slot,events in INTERESTS])
                timeout=Timespec(0,0)
                result=ppoll(arr,len(INTERESTS),C.byref(timeout),None)
                if result<0: raise OSError(C.get_errno(),"ppoll")
                actual=[entry.revents for entry in arr]
                need(actual==READY[i] and result==COUNTS[i] and result==sum(x!=0 for x in actual),"exact_readiness_masks")
                need(all(entry.fd==(fds[slot] if slot>=0 else -1) and entry.events==events for entry,(slot,events) in zip(arr,INTERESTS)),"unchanged_inputs")
                observed.append(actual);counts.append(result);views+=len(arr);interests.append([list(x) for x in INTERESTS])
            actions.append([kind,i])
        need(actions==ACTIONS and sends==SENDS and reads==READS and shutdowns==[0] and
             hashes==ref["expectedReadBufferSha256"] and queues==[b"",b""] and sent==received==PAYLOAD and
             compared==COMPARED and views==42,"exact_accounting")
        need([fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]==flags and all(not os.get_inheritable(fd) for fd in fds),"unchanged_flags")
        r.update(observedActions=actions,observedInterests=INTERESTS,observedSendSpecs=sends,observedReadSpecs=reads,
            observedReadyMasks=observed,observedReturnCounts=counts,observedReadBufferSha256=hashes,
            ppollCalls=len(counts),pollfdViews=views,sendCalls=len(sends),readCalls=len(reads),
            shutdownCalls=len(shutdowns),eofReads=sum(row[2]==0 for row in reads),payloadBytes=received,comparedBytes=compared,
            exactHalfcloseMasksVerified=True,readInterestFilteringVerified=True,repeatedEntryCountVerified=True,
            ignoredSlotAndZeroInterestVerified=True,queuedDataAndEofVerified=True,reverseAfterForwardEofVerified=True,
            unchangedPollfdInputsVerified=True,untouchedReadBufferTailsVerified=True,unchangedFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_ppoll_halfclose_api_error",errno=ex.errno)
    finally:
        for s in reversed(sockets):
            try: s.close();r["closedSockets"]+=1
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedSockets"]==2 and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_ppoll_halfclose_oracle_pass",hostPpollHalfcloseVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostPpollHalfcloseVerified"] else 1)
    else: sys.exit(2)
