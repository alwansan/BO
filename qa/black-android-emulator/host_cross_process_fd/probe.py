#!/usr/bin/env python3
"""Separate exec-child-to-parent SCM_RIGHTS lifetime oracle on host Linux only."""
import array
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import socket
import stat
import subprocess
import sys

LENGTH=96
INITIAL=9
PARENT_READ=15
CHILD_READ=17
FINAL_OFFSET=INITIAL+PARENT_READ+CHILD_READ
TAG=b"FD2"
ADVANCE=b"ADV"
DONE=b"DONE"
TIMEOUT=5.0

def payload():
    return bytes((i*37+11)%256 for i in range(LENGTH))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def self_test():
    p=payload()
    assert len(p)==96 and p[:4]==bytes((11,48,85,122))
    assert INITIAL+PARENT_READ==24 and FINAL_OFFSET==41
    assert p[9:24]+p[24:41]+p[41:]==p[9:]
    assert PARENT_READ+LENGTH+len(p[41:])==166
    assert PARENT_READ+CHILD_READ+LENGTH+len(p[41:])==183
    assert digest(p)!=digest(p[:-1]+bytes([p[-1]^1]))
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":6,
                      "expectedParentComparedBytes":166,"expectedChildComparedBytes":17,
                      "expectedTotalComparedBytes":183,"expectedPayloadSha256":digest(p),
                      "hostCrossProcessExecuted":False},sort_keys=True))

class Blocked(Exception):
    def __init__(self,code):
        self.code=code

def need(ok,code):
    if not ok:raise Blocked(code)

def admitted():
    return (os.environ.get("GITHUB_ACTIONS")=="true"
            and os.environ.get("GITHUB_REPOSITORY")=="alwansan/BO"
            and os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator"
            and platform.machine()=="x86_64" and os.geteuid()!=0)

def receive_packet(sock,wanted):
    data,ancillary,flags,_=sock.recvmsg(32,0)
    need(data==wanted and not ancillary and not flags&(socket.MSG_TRUNC|socket.MSG_CTRUNC),
         "unexpected_control_packet")

def worker(socket_fd,parent_pid,parent_uid):
    # Only the owned socket is inherited. The memfd is created after exec.
    fd=None
    channel=None
    try:
        need(admitted() and os.getppid()==parent_pid and os.getpid()!=parent_pid
             and os.getuid()==parent_uid,"worker_identity_mismatch")
        channel=socket.socket(fileno=socket_fd)
        channel.settimeout(TIMEOUT)
        need(channel.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_SEQPACKET,
             "worker_socket_type")
        fd=os.memfd_create("blacklab-child-synthetic",os.MFD_CLOEXEC)
        p=payload()
        need(os.write(fd,p)==LENGTH,"worker_initial_write")
        need(os.lseek(fd,INITIAL,os.SEEK_SET)==INITIAL,"worker_initial_offset")
        rights=array.array("i",[fd])
        need(channel.sendmsg([TAG],[(socket.SOL_SOCKET,socket.SCM_RIGHTS,rights)])==len(TAG),
             "worker_descriptor_send")
        receive_packet(channel,ADVANCE)
        need(os.lseek(fd,0,os.SEEK_CUR)==INITIAL+PARENT_READ,"parent_offset_not_observed_in_child")
        need(os.read(fd,CHILD_READ)==p[24:41] and os.lseek(fd,0,os.SEEK_CUR)==FINAL_OFFSET,
             "child_read_or_offset_mismatch")
        os.close(fd)
        fd=None
        need(channel.send(DONE)==len(DONE),"worker_completion_send")
        return 0
    except (Blocked,OSError,ValueError,AttributeError,OverflowError):
        return 1
    finally:
        if fd is not None:os.close(fd)
        if channel is not None:channel.close()

def run(report):
    sockets=[]
    received=[]
    proc=None
    try:
        report["stage"]="api_admission"
        need(hasattr(os,"memfd_create") and hasattr(os,"MFD_CLOEXEC")
             and hasattr(socket,"SCM_RIGHTS") and hasattr(socket,"MSG_CMSG_CLOEXEC")
             and hasattr(socket,"SOCK_SEQPACKET") and hasattr(socket,"SOCK_CLOEXEC"),
             "required_local_ipc_api_unavailable")
        report["stage"]="child_start"
        parent,child=socket.socketpair(socket.AF_UNIX,socket.SOCK_SEQPACKET|socket.SOCK_CLOEXEC)
        sockets.extend((parent,child))
        for channel in sockets:
            channel.settimeout(TIMEOUT)
            need(not os.get_inheritable(channel.fileno()) and
                 channel.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_SEQPACKET,
                 "owned_socket_identity_or_flags")
        proc=subprocess.Popen([sys.executable,str(Path(__file__).resolve()),"--worker",
                               str(child.fileno()),str(os.getpid()),str(os.getuid())],
                              stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,
                              close_fds=True,pass_fds=(child.fileno(),))
        need(proc.pid!=os.getpid(),"distinct_process_not_observed")
        child.close()
        report["execChildStarted"]=True
        report["distinctProcessObserved"]=True
        report["stage"]="descriptor_receive"
        width=array.array("i").itemsize
        data,ancillary,flags,_=parent.recvmsg(16,socket.CMSG_SPACE(width),socket.MSG_CMSG_CLOEXEC)
        shape=[]
        for level,kind,raw in ancillary:
            if level==socket.SOL_SOCKET and kind==socket.SCM_RIGHTS:
                values=array.array("i")
                values.frombytes(raw[:len(raw)-(len(raw)%width)])
                received.extend(values)
                shape.append((len(raw),len(values)))
        need(data==TAG and not flags&(socket.MSG_TRUNC|socket.MSG_CTRUNC),"descriptor_tag_or_truncation")
        need(len(ancillary)==1 and shape==[(width,1)] and len(received)==1,
             "descriptor_control_shape")
        target=received[0]
        need(proc.poll() is None,"child_not_alive_during_receive")
        st=os.fstat(target)
        need(stat.S_ISREG(st.st_mode) and st.st_size==LENGTH,"received_file_type_or_size")
        need(fcntl.fcntl(target,fcntl.F_GETFD)&fcntl.FD_CLOEXEC
             and not os.get_inheritable(target),"received_cloexec_missing")
        need(os.lseek(target,0,os.SEEK_CUR)==INITIAL,"received_initial_offset")
        report["receivedDescriptorCount"]=1
        report["tagBytesMatched"]=len(TAG)
        report["receivedCloexecVerified"]=True
        report["receivedInitialOffsetVerified"]=True
        report["stage"]="cross_process_offset_exchange"
        p=payload()
        need(os.read(target,PARENT_READ)==p[9:24],"parent_read_mismatch")
        report["parentComparedBytes"]=PARENT_READ
        need(os.lseek(target,0,os.SEEK_CUR)==24,"parent_read_offset_mismatch")
        need(parent.send(ADVANCE)==len(ADVANCE),"advance_send_incomplete")
        receive_packet(parent,DONE)
        need(os.lseek(target,0,os.SEEK_CUR)==FINAL_OFFSET,"child_offset_not_observed_in_parent")
        report["crossProcessSharedOffsetsVerified"]=True
        report["workerReadConfirmationObserved"]=True
        report["stage"]="child_exit"
        result=proc.wait(timeout=TIMEOUT)
        report["childExitCode"]=result
        report["ownedChildReaped"]=True
        need(result==0,"child_exit_nonzero")
        report["childComparedBytesConfirmed"]=CHILD_READ
        report["workerClosedOriginalBeforeExit"]=True
        need(os.lseek(target,0,os.SEEK_CUR)==FINAL_OFFSET,"offset_after_child_exit")
        report["stage"]="post_exit_lifetime"
        full=os.pread(target,LENGTH,0)
        need(full==p,"post_exit_full_payload_mismatch")
        report["parentComparedBytes"]+=LENGTH
        report["observedPayloadSha256"]=digest(full)
        need(os.lseek(target,0,os.SEEK_CUR)==FINAL_OFFSET,"pread_changed_shared_offset")
        report["preadPreservedOffset"]=True
        tail=os.read(target,LENGTH-FINAL_OFFSET)
        need(tail==p[41:],"post_exit_tail_mismatch")
        report["parentComparedBytes"]+=len(tail)
        need(os.read(target,1)==b"","post_exit_eof_missing")
        report["eofAfterChildExit"]=True
        report["totalComparedBytes"]=report["parentComparedBytes"]+report["childComparedBytesConfirmed"]
        need(report["totalComparedBytes"]==183 and report["parentComparedBytes"]==166,
             "comparison_count_mismatch")
        report["receiverLifetimeAfterChildExitVerified"]=True
        report["stage"]="retirement"
        os.close(received.pop())
        parent.close()
        report["allOwnedObjectsRetired"]=True
        report["hostCrossProcessDescriptorLifetimeVerified"]=True
    finally:
        for fd in received:
            try:os.close(fd)
            except OSError:report["cleanupError"]=True
        for channel in sockets:
            try:channel.close()
            except OSError:report["cleanupError"]=True
        if proc is not None and proc.poll() is None:
            report["forcedChildCleanupUsed"]=True
            try:
                proc.terminate()
                try:proc.wait(timeout=TIMEOUT)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait(timeout=TIMEOUT)
            except (OSError,subprocess.TimeoutExpired):report["cleanupError"]=True
        if report["cleanupError"] or report["forcedChildCleanupUsed"]:
            report["hostCrossProcessDescriptorLifetimeVerified"]=False

def main(output):
    if not admitted():raise SystemExit("exact non-root hosted x86_64 lab branch required")
    report={"schema":1,"evidenceKind":"host_linux_exec_child_scm_rights_lifetime",
            "run":os.environ["GITHUB_RUN_ID"],"sourceRevision":os.environ["GITHUB_SHA"],
            "hostMachine":"x86_64","nonRoot":True,"execChildStarted":False,
            "distinctProcessObserved":False,"receivedDescriptorCount":0,"tagBytesMatched":0,
            "receivedCloexecVerified":False,"receivedInitialOffsetVerified":False,
            "parentComparedBytes":0,"childComparedBytesConfirmed":0,"totalComparedBytes":0,
            "crossProcessSharedOffsetsVerified":False,"workerReadConfirmationObserved":False,
            "childExitCode":None,"ownedChildReaped":False,"workerClosedOriginalBeforeExit":False,
            "observedPayloadSha256":None,"preadPreservedOffset":False,"eofAfterChildExit":False,
            "receiverLifetimeAfterChildExitVerified":False,"allOwnedObjectsRetired":False,
            "hostCrossProcessDescriptorLifetimeVerified":False,"forcedChildCleanupUsed":False,
            "cleanupError":False,"packageInstallAttempted":False,"permissionsChanged":False,
            "sdkProvisionAttempted":False,"emulatorExecuted":False,"guestBootObserved":False,
            "androidIpcExecuted":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
            "sharedGameplayVerified":False,"privateAssetsUsed":False,"historicalRootCauseVerified":False,
            "externalNetworkUsed":False,"rawDescriptorsRetained":False,"rawPayloadRetained":False,
            "rawProcessIdentifiersRetained":False,"stage":"not_started","outcome":"not_started"}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_cross_process_lifetime_oracle_pass" if report["hostCrossProcessDescriptorLifetimeVerified"] else "cleanup_not_verified"
    except Blocked as exc:
        report["outcome"]=exc.code
    except subprocess.TimeoutExpired:
        report["outcome"]="bounded_child_exit_timeout"
    except OSError as exc:
        report["outcome"]="bounded_local_ipc_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError):
        report["outcome"]="bounded_api_exception"
    if report["outcome"]!="host_cross_process_lifetime_oracle_pass":
        report["hostCrossProcessDescriptorLifetimeVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostCrossProcessDescriptorLifetimeVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==5 and sys.argv[1]=="--worker":
        raise SystemExit(worker(*(int(v) for v in sys.argv[2:])))
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
