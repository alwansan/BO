#!/usr/bin/env python3
"""Owned AF_UNIX stream: Linux SO_PEEK_OFF cursor vs ordinary consumption."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import socket
import sys

# Linux generic socket option number, scoped to Linux x86_64.
SO_PEEK_OFF = getattr(socket, "SO_PEEK_OFF", 42)
STATES = [[-1,0],[7,1],[18,1],[31,1],[12,1],[29,1],[0,1],[12,1],[29,1],[29,1],[52,1],[0,0],[0,0],[-1,1],[-1,1],[-1,1],[-1,0],[-1,0]]
WRITES = [83,23,17]
PEEKS = [11,13,17,12,23,8,8]
READS = [19,35,52,17]

class Blocked(Exception):
    pass

def need(ok, reason):
    if not ok:
        raise Blocked(reason)

def reference():
    x=bytes((29*i+13)%256 for i in range(83))
    y=bytes((47*i+71)%256 for i in range(23))
    z=bytes((61*i+9)%256 for i in range(17))
    return [x,y,z],[x[7:18],x[18:31],x[31:48],x[54:66],y,z[:8],z[:8]],[x[:19],x[19:54],x[54:]+y,z]

def digest(parts):
    return hashlib.sha256(b"".join(parts)).hexdigest()

def matches(states,writes,peeks,reads,empty):
    w,p,r=reference()
    return states==STATES and writes==list(map(len,w)) and peeks==p and reads==r and empty==3

def self_test():
    w,p,r=reference()
    assert list(map(len,w))==WRITES and sum(WRITES)==123
    assert list(map(len,p))==PEEKS and sum(PEEKS)==92
    assert list(map(len,r))==READS and b"".join(r)==b"".join(w)
    assert sum(READS)==123 and sum(PEEKS)+sum(READS)==215
    assert STATES[4]==[12,1] and STATES[6]==[0,1]
    assert STATES[8:11]==[[29,1],[29,1],[52,1]]
    assert p[-1]==p[-2]==w[-1][:8] and STATES[13:16]==[[-1,1]]*3
    assert matches(STATES,WRITES,p,r,3)
    assert not matches(STATES[:4]+[[31,1]]+STATES[5:],WRITES,p,r,3)
    assert not matches(STATES,WRITES,[p[0],w[0][7:20],*p[2:]],r,3)
    assert not matches(STATES,WRITES,p,[r[0],r[1],r[2][1:],r[3]],3)
    assert not matches(STATES,WRITES,p,r,2)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":12,"hostPeekOffsetExecuted":False,
        "expectedStates":STATES,"expectedWriteCounts":WRITES,"expectedPeekCounts":PEEKS,"expectedReadCounts":READS,
        "expectedEmptyChecks":3,"expectedPeekComparedBytes":92,"expectedReadComparedBytes":123,
        "expectedComparedBytes":215,"expectedPeekSha256":digest(p),"expectedReadSha256":digest(r)},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_unix_stream_peek_offset",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostPeekOffsetVerified":False,
        "androidPeekOffsetExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "concurrentReadersTested":False,"datagramPeekOffsetTested":False,"tcpPeekOffsetTested":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,"rawPayloadRetained":False,
        "allOwnedObjectsRetired":False,"cleanupError":False,"closedSockets":0,"retiredRegistrations":0,
        "stage":"admission","outcome":"host_peek_offset_blocked"}
    a=b=poll=None
    registered=False
    states=[]; writes=[]; peeks=[]; reads=[]; empty=0
    w,ep,er=reference()
    def sample():
        events=poll.poll(0)
        need(events==[] or events==[(b.fileno(),select.POLLIN)],"unexpected_poll_mask")
        states.append([b.getsockopt(socket.SOL_SOCKET,SO_PEEK_OFF),int(bool(events))])
        need(states[-1]==STATES[len(states)-1],"unexpected_cursor_or_readiness")
    def send(data):
        count=a.send(data)
        writes.append(count)
        need(count==len(data),"short_send")
    def recv(n,peek=False):
        data=b.recv(n,socket.MSG_PEEK if peek else 0)
        target=peeks if peek else reads
        expected=ep if peek else er
        need(data==expected[len(target)] and len(data)==n,"unexpected_stream_bytes")
        target.append(data)
        sample()
    def expect_empty(peek):
        nonlocal empty
        try:
            b.recv(1,socket.MSG_PEEK if peek else 0)
        except BlockingIOError as ex:
            need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"unexpected_empty_errno")
            empty+=1
        else:
            raise Blocked("expected_eagain")
        sample()
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        scope["stage"]="socket_setup"
        a,b=socket.socketpair(socket.AF_UNIX,socket.SOCK_STREAM)
        for s in (a,b):
            s.setblocking(False)
            need(s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_STREAM and not s.getblocking() and not s.get_inheritable(),"socket_scope")
        poll=select.poll()
        poll.register(b,select.POLLIN); registered=True
        scope["stage"]="cursor_trace"
        sample()
        send(w[0]); b.setsockopt(socket.SOL_SOCKET,SO_PEEK_OFF,7); sample()
        recv(11,True); recv(13,True); recv(19); recv(17,True); recv(35); recv(12,True)
        b.setsockopt(socket.SOL_SOCKET,SO_PEEK_OFF,29); sample(); expect_empty(True)
        send(w[1]); recv(23,True); recv(52); expect_empty(True)
        send(w[2]); b.setsockopt(socket.SOL_SOCKET,SO_PEEK_OFF,-1); sample()
        recv(8,True); recv(8,True); recv(17); expect_empty(False)
        need(matches(states,writes,peeks,reads,empty),"reference_trace_mismatch")
        scope.update({"observedStates":states,"observedWriteCounts":writes,
            "observedPeekCounts":list(map(len,peeks)),"observedReadCounts":list(map(len,reads)),
            "emptyChecks":empty,"peekComparedBytes":sum(map(len,peeks)),"readComparedBytes":sum(map(len,reads)),
            "comparedBytes":sum(map(len,peeks))+sum(map(len,reads)),
            "observedPeekSha256":digest(peeks),"expectedPeekSha256":digest(ep),
            "observedReadSha256":digest(reads),"expectedReadSha256":digest(er),
            "cursorAdvancesOnPeekVerified":True,"cursorRetreatsOnConsumeVerified":True,
            "cursorClampsAtZeroVerified":True,"peekAtEndEagainWhileReadableVerified":True,
            "freshDataAtCursorVerified":True,"defaultRepeatedPeekVerified":True,
            "allSentBytesConsumedExactlyOnceVerified":b"".join(reads)==b"".join(w)})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_socket_os_error"
        scope["errno"]=ex.errno
    finally:
        if registered:
            try:
                poll.unregister(b); scope["retiredRegistrations"]=1
            except (OSError,KeyError):
                scope["cleanupError"]=True
        for s in (a,b):
            if s is not None:
                try:
                    s.close()
                    scope["closedSockets"]+=1
                except OSError:
                    scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=not scope["cleanupError"] and scope["closedSockets"]==2 and scope["retiredRegistrations"]==1
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_peek_offset_oracle_pass","hostPeekOffsetVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        out=Path(sys.argv[1])
        out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n"
        out.write_text(encoded,encoding="utf-8")
        print(encoded,end="")
        sys.exit(0 if result["hostPeekOffsetVerified"] else 1)
    else:
        sys.exit(2)
