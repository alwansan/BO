#!/usr/bin/env python3
"""Owned AF_UNIX datagram sendmmsg/recvmmsg: bounded batches and guard bytes."""
import ctypes as C
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import socket
import sys

LENGTHS=[0,37,83,19,51]
SEND_BATCHES=[[0,1,2],[3,4]]
RECV_CAPS=[[8,64,29,16],[19],[51,17,23]]
RECV_IDS=[[0,1,2],[3],[4]]
RECV_LENGTHS=[[0,37,83],[19],[51]]
COPIED_LENGTHS=[[0,37,29],[19],[51]]
TRUNCATED=[[0,0,1],[0],[0]]
READINESS=[0,1,0,0,1,1,0,0]
GUARD=0xa5
GUARD_TAIL=8
SENTINEL=0x12345678

class Iovec(C.Structure):
    _fields_=[("base",C.c_void_p),("length",C.c_size_t)]

class Msghdr(C.Structure):
    _fields_=[("name",C.c_void_p),("namelen",C.c_uint),("iov",C.POINTER(Iovec)),
              ("iovlen",C.c_size_t),("control",C.c_void_p),("controllen",C.c_size_t),("flags",C.c_int)]

class Mmsghdr(C.Structure):
    _fields_=[("hdr",Msghdr),("length",C.c_uint)]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payloads():
    return [bytes((37*i+53*j+11)%127+1 for i in range(n)) for j,n in enumerate(LENGTHS)]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def reference():
    messages=payloads()
    images=[]
    tails=[]
    for ids,caps in zip(RECV_IDS,RECV_CAPS):
        copied=[messages[i][:cap] for i,cap in zip(ids,caps)]
        copied.extend([b""]*(len(caps)-len(copied)))
        images.append([data+bytes([GUARD])*(cap+GUARD_TAIL-len(data)) for data,cap in zip(copied,caps)])
        tails.append([cap+GUARD_TAIL-len(data) for cap,data in zip(caps,copied)])
    return images,tails

def matches(counts,reported,copied,trunc,images,guards,readiness):
    return counts==[3,1,1] and reported==RECV_LENGTHS and copied==COPIED_LENGTHS and trunc==TRUNCATED and images==reference()[0] and guards==reference()[1] and readiness==READINESS

def self_test():
    messages=payloads()
    images,guards=reference()
    assert list(map(len,messages))==LENGTHS and sum(LENGTHS)==190
    assert [len(x) for x in SEND_BATCHES]==[3,2] and [len(x) for x in RECV_IDS]==[3,1,1]
    assert [i for group in RECV_IDS for i in group]==list(range(5))
    assert RECV_LENGTHS==[[LENGTHS[i] for i in ids] for ids in RECV_IDS]
    assert COPIED_LENGTHS==[[min(LENGTHS[i],cap) for i,cap in zip(ids,caps)] for ids,caps in zip(RECV_IDS,RECV_CAPS)]
    assert TRUNCATED==[[int(LENGTHS[i]>cap) for i,cap in zip(ids,caps)] for ids,caps in zip(RECV_IDS,RECV_CAPS)]
    assert sum(map(sum,COPIED_LENGTHS))==136 and sum(map(sum,guards))==155
    assert [len(x) for x in images]==[4,1,3] and images[0][0]==bytes([GUARD])*16
    assert images[0][2][:29]==messages[2][:29] and images[0][2][29:]==bytes([GUARD])*8
    assert images[0][3]==bytes([GUARD])*24 and images[2][1]==bytes([GUARD])*25 and images[2][2]==bytes([GUARD])*31
    assert matches([3,1,1],RECV_LENGTHS,COPIED_LENGTHS,TRUNCATED,images,guards,READINESS)
    assert not matches([4,1,1],RECV_LENGTHS,COPIED_LENGTHS,TRUNCATED,images,guards,READINESS)
    assert not matches([3,1,1],RECV_LENGTHS,COPIED_LENGTHS,[[0,0,0],[0],[0]],images,guards,READINESS)
    assert not matches([3,1,1],RECV_LENGTHS,COPIED_LENGTHS,TRUNCATED,images[:2]+[[images[2][0],bytes(25),images[2][2]]],guards,READINESS)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,"hostMmsgBatchesExecuted":False,
        "expectedSendCounts":[3,2],"expectedSendLengths":[[0,37,83],[19,51]],
        "expectedReceiveCounts":[3,1,1],"expectedReportedLengths":RECV_LENGTHS,
        "expectedCopiedLengths":COPIED_LENGTHS,"expectedTruncated":TRUNCATED,
        "expectedGuardCounts":guards,"expectedImageSha256":[[digest(x) for x in row] for row in images],
        "expectedReadiness":READINESS,"expectedSentBytes":190,"expectedCopiedBytes":136,
        "expectedGuardBytes":155,"expectedComparedBytes":291,"expectedEmptyChecks":2},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_unix_datagram_mmsg_batches",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostMmsgBatchesVerified":False,
        "androidMmsgBatchesExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "concurrentReadersTested":False,"networkDatagramsTested":False,"controlMessagesTested":False,
        "batchTimeoutTested":False,"timingPerformanceVerified":False,"rawDescriptorsRetained":False,
        "rawPayloadRetained":False,"cleanupError":False,"allOwnedObjectsRetired":False,
        "closedSockets":0,"retiredPollRegistrations":0,"stage":"admission","outcome":"host_mmsg_batches_blocked"}
    sockets=[];poller=None;registered=False
    send_counts=[];send_lengths=[];receive_counts=[];reported=[];copied=[];trunc=[];images=[];guards=[];ready=[]
    empties=0
    expected_images,expected_guards=reference()
    messages=payloads()
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need([C.sizeof(Iovec),C.sizeof(Msghdr),C.sizeof(Mmsghdr)]==[16,56,64] and
            [Msghdr.iov.offset,Msghdr.iovlen.offset,Msghdr.control.offset,Msghdr.controllen.offset,Msghdr.flags.offset,Mmsghdr.length.offset]==[16,24,32,40,48,56],"unsupported_mmsg_abi")
        libc=C.CDLL(None,use_errno=True)
        send=getattr(libc,"sendmmsg",None);recv=getattr(libc,"recvmmsg",None)
        need(send is not None and recv is not None,"mmsg_unavailable")
        send.argtypes=[C.c_int,C.POINTER(Mmsghdr),C.c_uint,C.c_int];send.restype=C.c_int
        recv.argtypes=[C.c_int,C.POINTER(Mmsghdr),C.c_uint,C.c_int,C.c_void_p];recv.restype=C.c_int
        scope["stage"]="owned_socket_pair"
        a,b=socket.socketpair(socket.AF_UNIX,socket.SOCK_DGRAM)
        sockets.extend([a,b])
        need(all(not s.get_inheritable() and s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_DGRAM for s in sockets),"socket_admission")
        poller=select.poll();poller.register(b,select.POLLIN);registered=True
        def observe():
            events=poller.poll(0)
            v=READINESS[len(ready)]
            need(events==([(b.fileno(),select.POLLIN)] if v else []),"readiness_mismatch")
            ready.append(int(bool(events)))
        def allocate(blobs,capacities):
            n=len(blobs);headers=(Mmsghdr*n)();vectors=(Iovec*n)()
            buffers=[C.create_string_buffer(data,max(1,len(data))) for data in blobs]
            for i,cap in enumerate(capacities):
                vectors[i]=Iovec(C.addressof(buffers[i]),cap)
                headers[i].hdr.iov=C.pointer(vectors[i]);headers[i].hdr.iovlen=1
                headers[i].length=SENTINEL
            return headers,vectors,buffers
        def send_batch(index):
            batch=[messages[i] for i in SEND_BATCHES[index]]
            caps=list(map(len,batch))
            hdrs,vectors,buffers=allocate(batch,caps)
            n=send(a.fileno(),hdrs,len(batch),socket.MSG_DONTWAIT)
            if n<0:raise OSError(C.get_errno(),"owned_sendmmsg_failed")
            need(n==len(batch),"send_batch_count")
            lengths=[hdrs[i].length for i in range(n)]
            need(lengths==caps,"send_message_lengths")
            send_counts.append(n);send_lengths.append(lengths)
        def receive_batch(index):
            caps=RECV_CAPS[index]
            blobs=[bytes([GUARD])*(c+GUARD_TAIL) for c in caps]
            hdrs,vectors,buffers=allocate(blobs,caps)
            n=recv(b.fileno(),hdrs,len(caps),socket.MSG_DONTWAIT|socket.MSG_TRUNC,None)
            if n<0:raise OSError(C.get_errno(),"owned_recvmmsg_failed")
            need(n==len(RECV_IDS[index]),"receive_batch_count")
            lengths=[hdrs[i].length for i in range(n)]
            flags=[hdrs[i].hdr.flags for i in range(n)]
            need(all(f in (0,socket.MSG_TRUNC) for f in flags),"unexpected_receive_flags")
            truncated=[int(bool(f&socket.MSG_TRUNC)) for f in flags]
            copied_lengths=[min(length,caps[i]) for i,length in enumerate(lengths)]
            need(all(hdrs[i].length==SENTINEL and hdrs[i].hdr.flags==0 for i in range(n,len(caps))),"unused_headers_changed")
            data=[bytes(buf.raw) for buf in buffers]
            guard_counts=[len(x)-(copied_lengths[i] if i<n else 0) for i,x in enumerate(data)]
            need(lengths==RECV_LENGTHS[index] and truncated==TRUNCATED[index] and copied_lengths==COPIED_LENGTHS[index],"message_length_or_truncation")
            need(data==expected_images[index] and guard_counts==expected_guards[index],"payload_or_guard_mismatch")
            receive_counts.append(n);reported.append(lengths);copied.append(copied_lengths);trunc.append(truncated);images.append(data);guards.append(guard_counts)
        def check_empty():
            nonlocal empties
            hdrs,vectors,buffers=allocate([bytes([GUARD])*16],[8])
            n=recv(b.fileno(),hdrs,1,socket.MSG_DONTWAIT|socket.MSG_TRUNC,None)
            err=C.get_errno()
            need(n==-1 and err in (errno.EAGAIN,errno.EWOULDBLOCK),"empty_queue_not_eagain")
            need(hdrs[0].length==SENTINEL and hdrs[0].hdr.flags==0 and buffers[0].raw==bytes([GUARD])*16,"empty_check_guard")
            empties+=1
        observe()
        scope["stage"]="first_send_batch";send_batch(0);observe()
        scope["stage"]="first_partial_receive_batch";receive_batch(0);observe()
        scope["stage"]="first_empty_check";check_empty();observe()
        scope["stage"]="second_send_batch";send_batch(1);observe()
        scope["stage"]="single_receive_batch";receive_batch(1);observe()
        scope["stage"]="final_partial_receive_batch";receive_batch(2);observe()
        scope["stage"]="final_empty_check";check_empty();observe()
        need(send_counts==[3,2] and empties==2 and matches(receive_counts,reported,copied,trunc,images,guards,ready),"reference_trace_mismatch")
        scope.update({"observedSendCounts":send_counts,"observedSendLengths":send_lengths,
            "observedReceiveCounts":receive_counts,"observedReportedLengths":reported,"observedCopiedLengths":copied,
            "observedTruncated":trunc,"observedGuardCounts":guards,"observedReadiness":ready,
            "observedImageSha256":[[digest(x) for x in row] for row in images],
            "expectedImageSha256":[[digest(x) for x in row] for row in expected_images],
            "sentBytes":sum(map(sum,send_lengths)),"copiedBytes":sum(map(sum,copied)),
            "guardBytes":sum(map(sum,guards)),"comparedBytes":sum(len(x) for row in images for x in row),
            "emptyChecks":empties,"batchOrderVerified":True,"zeroLengthMessageVerified":True,
            "shortBatchVerified":True,"truncatedFullLengthVerified":True,"unusedSlotGuardVerified":True,
            "singleSlotLeavesPendingVerified":True,"emptyBatchEagainVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_mmsg_api_error";scope["errno"]=ex.errno
    finally:
        if registered:
            try:poller.unregister(sockets[1]);scope["retiredPollRegistrations"]=1
            except (OSError,KeyError,ValueError):scope["cleanupError"]=True
        for s in reversed(sockets):
            try:s.close();scope["closedSockets"]+=1
            except OSError:scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=scope["closedSockets"]==2 and scope["retiredPollRegistrations"]==1 and not scope["cleanupError"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_mmsg_batches_oracle_pass","hostMmsgBatchesVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostMmsgBatchesVerified"] else 1)
    else:
        sys.exit(2)
