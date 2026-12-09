#!/usr/bin/env python3
"""Owned local stream readiness via zero-timeout libc pselect fd sets."""
import ctypes as C
import fcntl
import hashlib
import json
import os
import platform
import socket
import sys
from pathlib import Path

PEERS=[1,0,3,2]
ALL=[0,1,2,3]
SEND_SPECS=[[0,17,37],[2,59,23],[1,113,19],[3,149,41]]
READ_SPECS=[[1,11],[3,23],[1,26],[0,19],[2,41]]
# Each snapshot explicitly requests [read, write, exception] logical slots.
REQUESTS=[[ALL,[],ALL],[ALL,ALL,ALL],[ALL,ALL,ALL],
          [[0,1,2],[0,3],ALL],[ALL,ALL,ALL],
          [[0,2,3],[0,2],ALL],[ALL,[],ALL]]
READY=[[[],[],[]],[[],ALL,[]],[[1,3],ALL,[]],
       [[1],[0,3],[]],[[],ALL,[]],[[0,2],[0,2],[]],[[],[],[]]]
COUNTS=[0,4,6,3,4,4,0]
ACTIONS=[["snap",0],["snap",1],["send",0],["send",1],["snap",2],
         ["read",0],["read",1],["snap",3],["read",2],["snap",4],
         ["send",2],["send",3],["snap",5],["read",3],["read",4],["snap",6]]
BUFFER=64
SENTINEL=0xa5
PAYLOAD=120
COMPARED=320
FD_SETSIZE=1024

class Blocked(Exception):
    pass

class Timespec(C.Structure):
    _fields_=[("tv_sec",C.c_long),("tv_nsec",C.c_long)]

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def sha(b): return hashlib.sha256(b).hexdigest()

def filled(b): return b+bytes([SENTINEL])*(BUFFER-len(b))

def model():
    queues=[b"",b"",b"",b""]
    hashes=[];ready=[];counts=[]
    for kind,i in ACTIONS:
        if kind=="send":
            sender,seed,n=SEND_SPECS[i];queues[PEERS[sender]]+=data(seed,n)
        elif kind=="read":
            receiver,n=READ_SPECS[i];got=queues[receiver][:n]
            assert len(got)==n
            queues[receiver]=queues[receiver][n:]
            hashes.append(sha(filled(got)))
        else:
            rr,ww,ee=REQUESTS[i]
            row=[[j for j in rr if queues[j]],list(ww),[]]
            assert ee==ALL
            ready.append(row);counts.append(sum(map(len,row)))
    assert queues==[b"",b"",b"",b""]
    return ready,counts,hashes

def reference():
    ready,counts,hashes=model()
    return dict(expectedActions=ACTIONS,expectedSendSpecs=SEND_SPECS,
        expectedReadSpecs=READ_SPECS,expectedRequestedSets=REQUESTS,
        expectedReadySets=ready,expectedReturnCounts=counts,
        expectedReadBufferSha256=hashes,expectedPselectCalls=7,
        expectedZeroReadyCalls=2,expectedSendCalls=4,expectedReadCalls=5,
        expectedPayloadBytes=PAYLOAD,expectedComparedBytes=COMPARED,
        expectedClosedSockets=4)

def self_test():
    r=reference()
    assert PEERS==[1,0,3,2]
    assert all(PEERS[PEERS[i]]==i for i in ALL)
    assert len(ACTIONS)==16
    assert [i for k,i in ACTIONS if k=="snap"]==list(range(7))
    assert len(REQUESTS)==7 and all(len(x)==3 for x in REQUESTS)
    assert r["expectedReadySets"]==READY
    assert r["expectedReturnCounts"]==COUNTS
    assert sum(n==0 for n in COUNTS)==2
    assert COUNTS[2]==6 and set(READY[2][0]).issubset(READY[2][1])
    assert COUNTS[5]==4 and READY[5][0]==READY[5][1]==[0,2]
    assert sum(x[2] for x in SEND_SPECS)==PAYLOAD
    assert sum(x[1] for x in READ_SPECS)==PAYLOAD
    assert len(r["expectedReadBufferSha256"])==5 and BUFFER*5==COMPARED
    assert all(0<n<=BUFFER for _,n in READ_SPECS) and r["expectedClosedSockets"]==4
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=14,hostPselectSetsExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_pselect_sets",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostPselectSetsVerified=False,androidPselectSetsExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,signalMaskChanged=False,signalInterruptionTested=False,blockingWaitTested=False,
        timeoutDurationMeasured=False,concurrentMutationTested=False,timingPerformanceVerified=False,
        rawDescriptorsRetained=False,rawPayloadRetained=False,rawAddressesRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,closedSockets=0,stage="admission",outcome="host_pselect_sets_blocked")
    sockets=[];actions=[];sends=[];reads=[];requested=[];observed=[];counts=[];hashes=[]
    sent=received=compared=0;ref=reference();queues=[b"",b"",b"",b""]
    def encode(indices):
        arr=FdSet()
        for j in indices:
            fd=fds[j];arr[fd//64]|=1<<(fd%64)
        return arr
    def decode(arr):
        bits=[i for i in range(FD_SETSIZE) if arr[i//64] & (1<<(i%64))]
        need(all(fd in fds for fd in bits),"owned_ready_bits")
        return sorted(fds.index(fd) for fd in bits)
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(C.sizeof(C.c_ulong)==8 and C.sizeof(C.c_long)==8 and C.sizeof(Timespec)==16,"unsupported_abi")
        FdSet=C.c_ulong*(FD_SETSIZE//64)
        need(C.sizeof(FdSet)==128,"fd_set_abi")
        libc=C.CDLL(None,use_errno=True);need(hasattr(libc,"pselect"),"pselect_unavailable")
        pselect=libc.pselect;pselect.argtypes=[C.c_int,C.POINTER(FdSet),C.POINTER(FdSet),C.POINTER(FdSet),C.POINTER(Timespec),C.c_void_p];pselect.restype=C.c_int
        r["stage"]="owned_setup"
        for _ in range(2):
            sockets.extend(socket.socketpair(socket.AF_UNIX,socket.SOCK_STREAM|socket.SOCK_NONBLOCK|socket.SOCK_CLOEXEC))
        fds=[s.fileno() for s in sockets]
        need(len(set(fds))==4 and all(0<=fd<FD_SETSIZE for fd in fds),"fd_set_admission")
        for s in sockets:
            need(s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_STREAM and
                 not os.get_inheritable(s.fileno()) and not s.getblocking(),"owned_stream_flags")
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        need(all(x&os.O_NONBLOCK for x in flags),"nonblocking_status")
        for kind,i in ACTIONS:
            r["stage"]=kind+"_"+str(i)
            if kind=="send":
                sender,seed,n=SEND_SPECS[i];b=data(seed,n)
                got=sockets[sender].send(b);need(got==n,"exact_send")
                queues[PEERS[sender]]+=b;sends.append([sender,seed,got]);sent+=got
            elif kind=="read":
                receiver,n=READ_SPECS[i];want=queues[receiver][:n]
                need(len(want)==n,"valid_queued_read")
                b=bytearray([SENTINEL])*BUFFER
                got=sockets[receiver].recv_into(memoryview(b)[:n],n)
                need(got==n and bytes(b)==filled(want),"exact_read_buffer")
                queues[receiver]=queues[receiver][n:]
                reads.append([receiver,got]);hashes.append(sha(b));received+=got;compared+=len(b)
            else:
                want=REQUESTS[i]
                sets=[encode(x) for x in want];timeout=Timespec(0,0)
                result=pselect(max(fds)+1,C.byref(sets[0]),C.byref(sets[1]),C.byref(sets[2]),C.byref(timeout),None)
                if result<0: raise OSError(C.get_errno(),"pselect")
                actual=[decode(x) for x in sets]
                need(actual==READY[i] and result==COUNTS[i] and result==sum(map(len,actual)),"exact_readiness_sets")
                requested.append([list(x) for x in want]);observed.append(actual);counts.append(result)
            actions.append([kind,i])
        need(queues==[b"",b"",b"",b""] and sent==received==PAYLOAD and compared==COMPARED,"exact_accounting")
        need(hashes==ref["expectedReadBufferSha256"] and actions==ACTIONS and sends==SEND_SPECS and reads==READ_SPECS,"exact_actions")
        need([fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]==flags and all(not os.get_inheritable(fd) for fd in fds),"unchanged_flags")
        r.update(observedActions=actions,observedSendSpecs=sends,observedReadSpecs=reads,
            observedRequestedSets=requested,observedReadySets=observed,observedReturnCounts=counts,
            observedReadBufferSha256=hashes,pselectCalls=len(counts),zeroReadyCalls=counts.count(0),
            sendCalls=len(sends),readCalls=len(reads),payloadBytes=received,comparedBytes=compared,
            exactSetFilteringVerified=True,overlappingReadWriteBitCountVerified=True,
            independentPairReadinessVerified=True,partialDrainReadinessVerified=True,
            zeroReadyVerified=True,untouchedReadBufferTailsVerified=True,unchangedFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_pselect_api_error",errno=ex.errno)
    finally:
        for s in reversed(sockets):
            try: s.close();r["closedSockets"]+=1
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedSockets"]==4 and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_pselect_sets_oracle_pass",hostPselectSetsVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostPselectSetsVerified"] else 1)
    else: sys.exit(2)
