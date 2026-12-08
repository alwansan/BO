#!/usr/bin/env python3
"""Independent local Linux SCM_RIGHTS open-file-description test, not Android."""
import array
import errno
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import socket
import stat
import sys

TAG=b"FD1"
LENGTHS=(73,109)
STARTS=(7,13)
def payloads():
    return (bytes((17*i+3)%256 for i in range(LENGTHS[0])),
            bytes((29*i+91)%256 for i in range(LENGTHS[1])))

def digest(b):
    return hashlib.sha256(b).hexdigest()

def self_test():
    a,b=payloads()
    assert (len(a),len(b))==LENGTHS
    assert a[:4]==bytes([3,20,37,54]) and b[:4]==bytes([91,120,149,178])
    assert a[7:18]+a[18:35]+a[35:]==a[7:]
    assert b[13:32]+b[32:]==b[13:]
    assert 11+17+19+len(a)+len(b)+len(a[35:])+len(b[32:])==344
    assert digest(a)!=digest(b)
    for p in (a,b):
        assert digest(bytes([p[0]^1])+p[1:])!=digest(p)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":8,
                      "expectedPayloadHashes":[digest(a),digest(b)],
                      "expectedComparedBytes":344,"hostIpcExecuted":False},sort_keys=True))

class Blocked(Exception):
    def __init__(self,code):self.code=code

def need(ok,code):
    if not ok:raise Blocked(code)

def run(report):
    originals=[]
    received=[]
    sockets=[]
    expected=payloads()
    try:
        report["stage"]="capability_admission"
        need(hasattr(os,"memfd_create") and hasattr(os,"MFD_CLOEXEC")
             and hasattr(socket,"SCM_RIGHTS") and hasattr(socket,"MSG_CMSG_CLOEXEC")
             and hasattr(socket,"SOCK_SEQPACKET") and hasattr(socket,"SOCK_CLOEXEC"),
             "required_local_ipc_api_unavailable")
        report["stage"]="owned_objects"
        for i,p in enumerate(expected):
            fd=os.memfd_create("blacklab-synthetic-"+str(i),os.MFD_CLOEXEC)
            originals.append(fd)
            need(os.write(fd,p)==len(p),"initial_write_incomplete")
            need(os.lseek(fd,STARTS[i],os.SEEK_SET)==STARTS[i],"initial_offset_mismatch")
        sender,receiver=socket.socketpair(socket.AF_UNIX,socket.SOCK_SEQPACKET|socket.SOCK_CLOEXEC)
        sockets.extend((sender,receiver))
        for sock in sockets:
            sock.settimeout(2.0)
            need(sock.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_SEQPACKET
                 and not os.get_inheritable(sock.fileno()),"local_socket_identity_or_flags")
        report["ownedAnonymousFiles"]=2
        report["anonymousSocketPairVerified"]=True
        report["stage"]="transfer"
        rights=array.array("i",originals)
        need(sender.sendmsg([TAG],[(socket.SOL_SOCKET,socket.SCM_RIGHTS,rights)])==len(TAG),
             "descriptor_send_incomplete")
        report["controlMessagesSent"]=1
        # Retain every received descriptor for cleanup, even if the shape is rejected.
        data,ancillary,flags,address=receiver.recvmsg(16,socket.CMSG_SPACE(2*rights.itemsize),
                                                    socket.MSG_CMSG_CLOEXEC)
        controls=[]
        for level,kind,raw in ancillary:
            if level==socket.SOL_SOCKET and kind==socket.SCM_RIGHTS:
                fds=array.array("i")
                fds.frombytes(raw[:len(raw)-(len(raw)%rights.itemsize)])
                received.extend(fds)
                controls.append((len(raw),len(fds)))
        need(data==TAG and not flags&(socket.MSG_TRUNC|socket.MSG_CTRUNC),"descriptor_message_truncated_or_wrong")
        need(len(ancillary)==1 and controls==[(2*rights.itemsize,2)] and len(received)==2,
             "descriptor_control_shape")
        need(len(set(originals+received))==4,"descriptor_identity_overlap")
        report["controlMessagesReceived"]=1
        report["receivedDescriptorCount"]=2
        report["tagBytesMatched"]=len(TAG)
        report["stage"]="identity_and_offsets"
        identities=[]
        for i,(source,target) in enumerate(zip(originals,received)):
            a,b=os.fstat(source),os.fstat(target)
            need(stat.S_ISREG(a.st_mode) and stat.S_ISREG(b.st_mode)
                 and (a.st_dev,a.st_ino,a.st_size)==(b.st_dev,b.st_ino,LENGTHS[i]),
                 "file_identity_or_size_mismatch")
            identities.append((a.st_dev,a.st_ino))
            need(fcntl.fcntl(target,fcntl.F_GETFD)&fcntl.FD_CLOEXEC
                 and not os.get_inheritable(target),"received_cloexec_missing")
            need(os.lseek(target,0,os.SEEK_CUR)==STARTS[i],"transferred_offset_mismatch")
        need(identities[0]!=identities[1],"files_not_distinct")
        report["orderedFileIdentitiesVerified"]=True
        report["receivedCloexecVerified"]=True
        report["initialOffsetsVerified"]=True
        compared=0
        def exact(actual,wanted,code):
            nonlocal compared
            need(actual==wanted,code)
            compared+=len(wanted)
            report["comparedBytes"]=compared
        exact(os.read(originals[0],11),expected[0][7:18],"sender_read_mismatch")
        need(os.lseek(received[0],0,os.SEEK_CUR)==18,"sender_offset_not_shared")
        exact(os.read(received[0],17),expected[0][18:35],"receiver_read_a_mismatch")
        need(os.lseek(originals[0],0,os.SEEK_CUR)==35,"receiver_offset_not_shared")
        need(os.lseek(originals[1],0,os.SEEK_CUR)==13
             and os.lseek(received[1],0,os.SEEK_CUR)==13,"independent_b_offset_changed")
        exact(os.read(received[1],19),expected[1][13:32],"receiver_read_b_mismatch")
        need(os.lseek(originals[1],0,os.SEEK_CUR)==32
             and os.lseek(received[0],0,os.SEEK_CUR)==35,"independent_shared_offset_mismatch")
        report["sharedOpenFileOffsetsVerified"]=True
        report["distinctFileOffsetsIsolated"]=True
        report["stage"]="sender_close"
        while originals:
            os.close(originals.pop())
        sender.close()
        report["originalDescriptorsAndSenderClosed"]=True
        report["stage"]="receiver_lifetime"
        hashes=[]
        for i,target in enumerate(received):
            before=os.lseek(target,0,os.SEEK_CUR)
            need(before==(35,32)[i],"offset_after_sender_close")
            entire=os.pread(target,LENGTHS[i],0)
            exact(entire,expected[i],"post_close_pread_mismatch")
            hashes.append(digest(entire))
            need(os.lseek(target,0,os.SEEK_CUR)==before,"pread_changed_offset")
            exact(os.read(target,LENGTHS[i]-before),expected[i][before:],"post_close_tail_mismatch")
            need(os.read(target,1)==b"","end_of_file_not_observed")
            report["eofObservations"]+=1
        need(compared==344 and hashes==[digest(p) for p in expected],"final_oracle_mismatch")
        report["observedPayloadHashes"]=hashes
        report["receiverLifetimeVerified"]=True
        report["stage"]="retirement"
        while received:os.close(received.pop())
        receiver.close()
        report["allOwnedObjectsRetired"]=True
        report["hostDescriptorTransferVerified"]=True
    finally:
        # No descriptor values, addresses, raw payload or driver details are retained.
        for fd in originals+received:
            try:os.close(fd)
            except OSError:report["cleanupError"]=True
        for sock in sockets:
            try:sock.close()
            except OSError:report["cleanupError"]=True
        if report["cleanupError"]:
            report["hostDescriptorTransferVerified"]=False

def main(output):
    if (os.environ.get("GITHUB_ACTIONS")!="true" or os.environ.get("GITHUB_REPOSITORY")!="alwansan/BO"
        or os.environ.get("GITHUB_REF")!="refs/heads/qa/black-android-emulator"
        or platform.machine()!="x86_64" or os.geteuid()==0):
        raise SystemExit("exact non-root hosted x86_64 lab branch required")
    report={"schema":1,"evidenceKind":"host_linux_anonymous_scm_rights_transfer",
            "run":os.environ["GITHUB_RUN_ID"],"sourceRevision":os.environ["GITHUB_SHA"],
            "hostMachine":"x86_64","nonRoot":True,"ownedAnonymousFiles":0,
            "anonymousSocketPairVerified":False,"controlMessagesSent":0,"controlMessagesReceived":0,
            "receivedDescriptorCount":0,"tagBytesMatched":0,"orderedFileIdentitiesVerified":False,
            "receivedCloexecVerified":False,"initialOffsetsVerified":False,"comparedBytes":0,
            "sharedOpenFileOffsetsVerified":False,"distinctFileOffsetsIsolated":False,
            "originalDescriptorsAndSenderClosed":False,"eofObservations":0,
            "observedPayloadHashes":[],"receiverLifetimeVerified":False,"allOwnedObjectsRetired":False,
            "hostDescriptorTransferVerified":False,"cleanupError":False,
            "packageInstallAttempted":False,"permissionsChanged":False,"sdkProvisionAttempted":False,
            "emulatorExecuted":False,"guestBootObserved":False,"androidIpcExecuted":False,
            "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
            "privateAssetsUsed":False,"historicalRootCauseVerified":False,
            "crossProcessTransferTested":False,"externalNetworkUsed":False,"rawDescriptorsRetained":False,
            "rawPayloadRetained":False,"stage":"not_started","outcome":"not_started"}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_scm_rights_oracle_pass" if report["hostDescriptorTransferVerified"] else "cleanup_not_verified"
    except Blocked as exc:
        report["outcome"]=exc.code
    except OSError as exc:
        report["outcome"]="bounded_local_ipc_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError):
        report["outcome"]="bounded_api_exception"
    if report["outcome"]!="host_scm_rights_oracle_pass":
        report["hostDescriptorTransferVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostDescriptorTransferVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
