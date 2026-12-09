#!/usr/bin/env python3
"""Owned AF_UNIX stream MSG_WAITALL: queued records, exact partial EOF."""
import fcntl
import hashlib
import json
import os
import platform
import socket
import struct
import sys
from pathlib import Path

# All data is queued before its receiving phase; no sleeps or timing oracle.
# Use a blocking socket with a kernel receive timeout solely to bound a failure.
SEND_SPECS=[(0,17,37),(0,59,83),(0,113,19),(1,149,41),(1,197,23)]
# Each tuple: receiver, requested count, expected returned count.
READ_SPECS=[(1,51,51),(1,72,72),(1,32,16),(1,9,0),(0,49,49),(0,32,15),(0,7,0)]
SHUTDOWN_AFTER=[0,1]
BUFFER=96
SENTINEL=0xa5
PAYLOAD=203
COMPARED=672

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def sha(b): return hashlib.sha256(b).hexdigest()

def stream_model():
    streams=[b"",b""]
    for sender,seed,n in SEND_SPECS:
        streams[1-sender]+=data(seed,n)
    results=[]
    for receiver,requested,expected in READ_SPECS:
        got=streams[receiver][:requested]
        assert len(got)==expected
        streams[receiver]=streams[receiver][len(got):]
        results.append(got)
    assert streams==[b"",b""]
    return results

def filled(payload):
    return payload+bytes([SENTINEL])*(BUFFER-len(payload))

def reference():
    m=stream_model()
    return dict(expectedSendSpecs=[list(x) for x in SEND_SPECS],
        expectedReceiveSpecs=[list(x) for x in READ_SPECS],
        expectedReadCounts=[len(x) for x in m],
        expectedBufferSha256=[sha(filled(x)) for x in m],
        expectedShutdownOrder=SHUTDOWN_AFTER,expectedSendCalls=5,expectedReceiveCalls=7,
        expectedFullRequestedReads=3,expectedShortEofReads=2,expectedEofReads=2,
        expectedPayloadBytes=PAYLOAD,expectedComparedBytes=COMPARED,expectedClosedSockets=2)

def self_test():
    m=stream_model();r=reference()
    assert len(SEND_SPECS)==5 and len(READ_SPECS)==7
    assert sum(n for _,_,n in SEND_SPECS)==PAYLOAD
    assert sum(map(len,m))==PAYLOAD
    assert [len(x) for x in m]==[51,72,16,0,49,15,0]
    assert m[0]==data(17,37)+data(59,83)[:14]
    assert m[1]==data(59,83)[14:]+data(113,19)[:3]
    assert m[2]==data(113,19)[3:] and m[3]==b""
    assert m[4]==data(149,41)+data(197,23)[:8]
    assert m[5]==data(197,23)[8:] and m[6]==b""
    assert sum(n==req for _,req,n in READ_SPECS)==3
    assert sum(0<n<req for _,req,n in READ_SPECS)==2
    assert sum(n==0 for _,_,n in READ_SPECS)==2
    assert all(len(filled(x))==BUFFER and filled(x)[len(x):]==bytes([SENTINEL])*(BUFFER-len(x)) for x in m)
    assert len(m)*BUFFER==COMPARED and r["expectedClosedSockets"]==2
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=14,hostStreamWaitallExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_stream_waitall",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostStreamWaitallVerified=False,androidStreamWaitallExecuted=False,emulatorExecuted=False,
        guestBootObserved=False,nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,
        historicalRootCauseVerified=False,externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,
        packageInstallAttempted=False,sdkProvisionAttempted=False,concurrentSenderTested=False,
        signalInterruptionTested=False,timeoutSemanticsTested=False,timingPerformanceVerified=False,
        rawDescriptorsRetained=False,rawPayloadRetained=False,rawAddressesRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,closedSockets=0,
        stage="admission",outcome="host_stream_waitall_blocked")
    sockets=[];sends=[];receives=[];counts=[];hashes=[];shutdowns=[]
    full=short=eof=payload=compared=0;model=stream_model()
    def send_one(i):
        sender,seed,n=SEND_SPECS[i]
        got=sockets[sender].send(data(seed,n))
        need(got==n,"exact_send");sends.append([sender,seed,got])
    def recv_one(i):
        nonlocal full,short,eof,payload,compared
        receiver,request,n=READ_SPECS[i]
        b=bytearray([SENTINEL])*BUFFER
        got=sockets[receiver].recv_into(memoryview(b)[:request],request,socket.MSG_WAITALL)
        need(got==n and bytes(b)==filled(model[i]),"exact_waitall_buffer")
        counts.append(got);hashes.append(sha(b));receives.append([receiver,request,got])
        full+=got==request;short+=0<got<request;eof+=got==0
        payload+=got;compared+=len(b)
    def finish_write(i):
        sockets[i].shutdown(socket.SHUT_WR);shutdowns.append(i)
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(hasattr(socket,"MSG_WAITALL") and struct.calcsize("@ll")==16,"unsupported_abi")
        r["stage"]="owned_setup"
        sockets.extend(socket.socketpair(socket.AF_UNIX,socket.SOCK_STREAM|socket.SOCK_CLOEXEC))
        for s in sockets:
            need(s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_STREAM,"stream_type")
            need(not os.get_inheritable(s.fileno()) and s.getblocking() and not (fcntl.fcntl(s.fileno(),fcntl.F_GETFL)&os.O_NONBLOCK),"blocking_cloexec")
            s.setsockopt(socket.SOL_SOCKET,socket.SO_RCVTIMEO,struct.pack("@ll",2,0))
            s.setsockopt(socket.SOL_SOCKET,socket.SO_SNDTIMEO,struct.pack("@ll",2,0))
            need(s.getblocking() and not (fcntl.fcntl(s.fileno(),fcntl.F_GETFL)&os.O_NONBLOCK),"blocking_preserved")
        initial_flags=[fcntl.fcntl(s.fileno(),fcntl.F_GETFL) for s in sockets]
        r["stage"]="forward_queue"
        for i in range(3): send_one(i)
        r["stage"]="forward_full_reads";recv_one(0);recv_one(1)
        r["stage"]="forward_eof";finish_write(0);recv_one(2);recv_one(3)
        r["stage"]="reverse_queue_after_forward_eof";send_one(3);send_one(4)
        r["stage"]="reverse_full_read";recv_one(4)
        r["stage"]="reverse_eof";finish_write(1);recv_one(5);recv_one(6)
        need([fcntl.fcntl(s.fileno(),fcntl.F_GETFL) for s in sockets]==initial_flags and
             all(not os.get_inheritable(s.fileno()) for s in sockets),"unchanged_flags")
        ref=reference()
        need(sends==ref["expectedSendSpecs"] and receives==ref["expectedReceiveSpecs"] and
            counts==ref["expectedReadCounts"] and hashes==ref["expectedBufferSha256"] and shutdowns==SHUTDOWN_AFTER and
            (full,short,eof,payload,compared)==(3,2,2,PAYLOAD,COMPARED),"exact_accounting")
        r.update(observedSendSpecs=sends,observedReceiveSpecs=receives,observedReadCounts=counts,
            observedBufferSha256=hashes,observedShutdownOrder=shutdowns,sendCalls=len(sends),receiveCalls=len(receives),
            fullRequestedReads=full,shortEofReads=short,eofReads=eof,payloadBytes=payload,comparedBytes=compared,
            exactCrossSendReadsVerified=True,shortAtEofVerified=True,emptyEofVerified=True,
            reverseAfterForwardEofVerified=True,untouchedBufferTailsVerified=True,blockingFlagsUnchangedVerified=True,
            cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_stream_waitall_api_error",errno=ex.errno)
    finally:
        for s in reversed(sockets):
            try: s.close();r["closedSockets"]+=1
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedSockets"]==2 and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_stream_waitall_oracle_pass",hostStreamWaitallVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostStreamWaitallVerified"] else 1)
    else: sys.exit(2)
