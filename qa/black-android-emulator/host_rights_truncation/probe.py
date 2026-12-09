#!/usr/bin/env python3
"""Owned SCM_RIGHTS control truncation: queued writer references and EOF."""
import array
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import socket
import sys

TAGS=[b"zero-v1",b"partial-1"]
PAYLOAD=bytes((41*i+23)%251+1 for i in range(47))
ROWS=[[0,0,0,0],[0,0,0,1],[2,0,0,0],[2,0,0,1],[2,0,2,0],[2,1,2,0],[2,0,2,0],[2,2,2,0],[2,2,2,0]]
# Columns: pipe A reader, pipe B reader, pipe C reader, receiving socket.
# 0 = idle, 1 = POLLIN, 2 = POLLHUP; no combined events expected.
SENT=[1,2]
RECEIVED=[0,1]
EOF_READS=[0,2,1]
COMPARISONS=63

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def digest(data):
    return hashlib.sha256(data).hexdigest()

def model():
    # Model writer references, queued control messages and pending pipe bytes.
    refs=[1,1,1]
    pending=[0,0,0]
    queued=0
    rows=[]
    def snapshot():
        rows.append([(1 if pending[i] else (2 if refs[i]==0 else 0)) for i in range(3)]+[int(queued!=0)])
    snapshot()
    refs[0]+=1;queued=1
    refs[0]-=1
    snapshot()
    refs[0]-=1;queued=0
    snapshot()
    refs[1]+=1;refs[2]+=1;queued=1
    refs[1]-=1;refs[2]-=1
    snapshot()
    refs[2]-=1;queued=0
    snapshot()
    pending[1]=len(PAYLOAD)
    snapshot()
    pending[1]=0
    snapshot()
    refs[1]-=1
    snapshot()
    snapshot()
    return rows,refs,pending

def matches(rows,sent,received,eof_reads,payloads,empty_checks,closed_fds,closed_sockets,registrations):
    return (rows==ROWS and sent==SENT and received==RECEIVED and eof_reads==EOF_READS
            and payloads==TAGS+[PAYLOAD] and empty_checks==2 and closed_fds==7
            and closed_sockets==2 and registrations==4)

def self_test():
    modeled,refs,pending=model()
    assert modeled==ROWS
    assert refs==pending==[0,0,0]
    assert len(ROWS)==9 and all(len(row)==4 for row in ROWS)
    assert [len(x) for x in TAGS]==[7,9] and len(PAYLOAD)==47
    assert sum(len(x) for x in TAGS+[PAYLOAD])==COMPARISONS==63
    assert sum(SENT)==3 and sum(RECEIVED)==1 and sum(SENT)-sum(RECEIVED)==2
    assert ROWS[1][0]==0 and ROWS[2][0]==2
    assert ROWS[3][1:3]==[0,0] and ROWS[4][1:3]==[0,2]
    assert ROWS[5][1]==1 and ROWS[6][1]==0 and ROWS[7][1]==2
    assert sorted(EOF_READS)==[0,1,2]
    assert matches(ROWS,SENT,RECEIVED,EOF_READS,TAGS+[PAYLOAD],2,7,2,4)
    assert not matches(ROWS[:4]+[[2,2,0,0]]+ROWS[5:],SENT,RECEIVED,EOF_READS,TAGS+[PAYLOAD],2,7,2,4)
    assert not matches(ROWS,SENT,[0,2],EOF_READS,TAGS+[PAYLOAD],2,7,2,4)
    assert not matches(ROWS,SENT,RECEIVED,EOF_READS,TAGS+[PAYLOAD],2,6,2,4)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,"hostRightsTruncationExecuted":False,
        "expectedReadiness":ROWS,"expectedSentRights":SENT,"expectedReceivedRights":RECEIVED,
        "expectedEofReadOrder":EOF_READS,"expectedTruncatedControl":[1,1],
        "expectedPayloadSha256":[digest(x) for x in TAGS+[PAYLOAD]],"expectedComparedBytes":COMPARISONS,
        "expectedEmptyChecks":2,"expectedClosedDescriptors":7,"expectedClosedSockets":2,"expectedRetiredPollRegistrations":4},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_scm_rights_truncation",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostRightsTruncationVerified":False,
        "androidRightsTruncationExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "crossProcessTested":False,"concurrentAccessTested":False,"fullControlTransferTested":False,
        "globalDescriptorLeakScanPerformed":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawInodesRetained":False,"rawPayloadRetained":False,
        "cleanupError":False,"allOwnedObjectsRetired":False,"closedDescriptors":0,"closedSockets":0,
        "retiredPollRegistrations":0,"stage":"admission","outcome":"host_rights_truncation_blocked"}
    sockets=[];owned=[];registered=[];readers=[];writers=[]
    poller=None;rows=[];sent=[];received=[];truncated=[];eof_reads=[];payloads=[];empty_checks=0
    def close_owned(fd):
        try:
            os.close(fd);scope["closedDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True
        finally:
            owned.remove(fd)
    def same_pipe(a,b):
        x=os.fstat(a);y=os.fstat(b)
        return (x.st_dev,x.st_ino)==(y.st_dev,y.st_ino)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(all(hasattr(socket,k) for k in ["SCM_RIGHTS","MSG_CTRUNC","MSG_CMSG_CLOEXEC","MSG_DONTWAIT","CMSG_LEN","CMSG_SPACE","SOCK_SEQPACKET"]),"ancillary_api_unavailable")
        width=array.array("i").itemsize
        need(width==4 and socket.CMSG_LEN(width)==20 and socket.CMSG_SPACE(width)==24,"unsupported_control_abi")
        scope["stage"]="owned_setup"
        a,b=socket.socketpair(socket.AF_UNIX,socket.SOCK_SEQPACKET)
        sockets.extend([a,b])
        need(all(not s.get_inheritable() and s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_SEQPACKET for s in sockets),"socket_admission")
        for _ in range(3):
            r,w=os.pipe2(os.O_CLOEXEC|os.O_NONBLOCK)
            owned.extend([r,w]);readers.append(r);writers.append(w)
        need(all(not os.get_inheritable(fd) and not os.get_blocking(fd) for fd in owned),"pipe_flags")
        need(all(same_pipe(r,w) for r,w in zip(readers,writers)) and all(not same_pipe(readers[i],readers[j]) for i in range(3) for j in range(i+1,3)),"pipe_identity")
        poller=select.poll()
        for fd in readers+[b.fileno()]:
            poller.register(fd,select.POLLIN);registered.append(fd)
        def observe():
            events=dict(poller.poll(0))
            need(all(fd in registered and mask in (select.POLLIN,select.POLLHUP) for fd,mask in events.items()),"unexpected_poll_mask")
            row=[0 if fd not in events else (1 if events[fd]==select.POLLIN else 2) for fd in registered]
            need(row==ROWS[len(rows)],"readiness_mismatch")
            rows.append(row)
        def send_rights(tag,indices):
            rights=array.array("i",[writers[i] for i in indices])
            n=a.sendmsg([tag],[(socket.SOL_SOCKET,socket.SCM_RIGHTS,rights.tobytes())],socket.MSG_DONTWAIT)
            need(n==len(tag),"short_tag_send")
            sent.append(len(indices))
            for i in indices:close_owned(writers[i])
        def collect(ancillary):
            # Adopt any delivered rights before asserting so failure paths close them.
            fds=[]
            well_formed=True
            for level,kind,data in ancillary:
                if level!=socket.SOL_SOCKET or kind!=socket.SCM_RIGHTS:
                    well_formed=False;continue
                if len(data)%width:well_formed=False
                values=array.array("i")
                values.frombytes(data[:len(data)//width*width])
                for fd in values:
                    if fd in owned:well_formed=False;continue
                    owned.append(fd);fds.append(fd)
            return fds,well_formed
        def receive(index,capacity):
            data,ancillary,flags,_=b.recvmsg(64,capacity,socket.MSG_DONTWAIT|socket.MSG_CMSG_CLOEXEC)
            delivered,well_formed=collect(ancillary)
            need(well_formed,"control_structure")
            need(bool(flags&socket.MSG_CTRUNC) and not flags&~(socket.MSG_CTRUNC|socket.MSG_CMSG_CLOEXEC),"control_flags")
            need(data==TAGS[index] and len(delivered)==RECEIVED[index],"tag_or_rights_count")
            need(len(ancillary)==RECEIVED[index],"control_count")
            need(all(not os.get_inheritable(fd) for fd in delivered),"received_cloexec")
            received.append(len(delivered));truncated.append(1);payloads.append(data)
            return delivered
        def check_empty():
            nonlocal empty_checks
            try:
                data,ancillary,flags,_=b.recvmsg(64,socket.CMSG_SPACE(width*2),socket.MSG_DONTWAIT|socket.MSG_CMSG_CLOEXEC)
            except BlockingIOError as ex:
                need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"empty_errno")
                empty_checks+=1
            else:
                collect(ancillary)
                raise Blocked("empty_queue_not_eagain")
        def eof(index):
            need(os.read(readers[index],64)==b"","pipe_eof_mismatch")
            eof_reads.append(index)
        observe()
        scope["stage"]="zero_control_queue";send_rights(TAGS[0],[0]);observe()
        scope["stage"]="zero_control_receive";need(receive(0,0)==[],"unexpected_right");observe();eof(0);check_empty()
        scope["stage"]="partial_control_queue";send_rights(TAGS[1],[1,2]);observe()
        scope["stage"]="partial_control_receive"
        retained=receive(1,socket.CMSG_LEN(width))[0]
        need(same_pipe(retained,readers[1]) and not same_pipe(retained,readers[2]) and not os.get_blocking(retained),"received_pipe_identity")
        observe();eof(2);check_empty()
        scope["stage"]="retained_writer_usable"
        need(os.write(retained,PAYLOAD)==len(PAYLOAD),"short_pipe_write")
        observe()
        data=os.read(readers[1],len(PAYLOAD))
        need(data==PAYLOAD,"retained_writer_payload")
        payloads.append(data);observe()
        scope["stage"]="retained_writer_close";close_owned(retained);observe();eof(1);observe()
        need(rows==ROWS and sent==SENT and received==RECEIVED and eof_reads==EOF_READS and payloads==TAGS+[PAYLOAD] and empty_checks==2,"reference_trace_mismatch")
        scope.update({"observedReadiness":rows,"observedSentRights":sent,"observedReceivedRights":received,
            "observedTruncatedControl":truncated,"observedEofReadOrder":eof_reads,
            "observedPayloadSha256":[digest(x) for x in payloads],"expectedPayloadSha256":[digest(x) for x in TAGS+[PAYLOAD]],
            "comparedBytes":sum(map(len,payloads)),"emptyChecks":empty_checks,
            "sentRightsCount":sum(sent),"receivedRightsCount":sum(received),"discardedWriterReferencesCount":sum(sent)-sum(received),
            "queuedWriterReferenceVerified":True,"zeroControlDiscardEofVerified":True,"partialControlDiscardEofVerified":True,
            "retainedWriterIdentityVerified":True,"retainedWriterPayloadVerified":True,"receivedCloexecVerified":True,"retainedWriterCloseEofVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_rights_truncation_api_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(registered):
            try:poller.unregister(fd);scope["retiredPollRegistrations"]+=1
            except (KeyError,OSError,ValueError):scope["cleanupError"]=True
        for fd in reversed(owned[:]):close_owned(fd)
        for s in reversed(sockets):
            try:s.close();scope["closedSockets"]+=1
            except OSError:scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=scope["closedDescriptors"]==7 and scope["closedSockets"]==2 and scope["retiredPollRegistrations"]==4 and not scope["cleanupError"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_rights_truncation_oracle_pass","hostRightsTruncationVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostRightsTruncationVerified"] else 1)
    else:
        sys.exit(2)
