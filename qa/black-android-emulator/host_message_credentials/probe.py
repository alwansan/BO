#!/usr/bin/env python3
"""Automatic SCM_CREDENTIALS attribution on an owned local datagram pair."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import select
import socket
import struct
import subprocess
import sys

TIMEOUT=5.0
UCRED=struct.Struct("=iII")
ROLES=["parent","child","child","parent"]
LENGTHS=[19,31,47,23]
POLLS=[0,1,0,1,1,0,1,0]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def reference():
    return [bytes((step*i+seed)%256 for i in range(n))
            for n,step,seed in zip(LENGTHS,(13,19,29,37),(11,31,67,101))]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def identify(anc,flags,expected):
    need(not flags&(socket.MSG_TRUNC|socket.MSG_CTRUNC),"truncated_message_or_control")
    need(len(anc)==1,"control_count")
    level,typ,raw=anc[0]
    need(level==socket.SOL_SOCKET and typ==socket.SCM_CREDENTIALS and len(raw)==UCRED.size,"control_shape")
    need(UCRED.unpack(raw)==expected,"credential_identity_mismatch")

def matches(roles,lengths,polls,checks,data):
    return roles==ROLES and lengths==LENGTHS and polls==POLLS and checks==4 and data==b"".join(reference())

def rejected(anc,flags,expected):
    try:
        identify(anc,flags,expected)
    except Blocked:
        return True
    return False

def self_test():
    rows=reference()
    parent=(17,101,102)
    child=(19,101,102)
    def control(values):
        return [(socket.SOL_SOCKET,socket.SCM_CREDENTIALS,UCRED.pack(*values))]
    identify(control(parent),0,parent)
    identify(control(child),0,child)
    assert rejected(control(parent),0,child)
    assert rejected(control((19,103,102)),0,child)
    assert rejected(control((19,101,104)),0,child)
    assert rejected(control(child),socket.MSG_CTRUNC,child)
    assert rejected(control(child),socket.MSG_TRUNC,child)
    assert rejected([],0,child)
    assert rejected(control(child)*2,0,child)
    assert rejected([(socket.SOL_SOCKET,socket.SCM_CREDENTIALS,b"\0"*11)],0,child)
    assert list(map(len,rows))==LENGTHS and sum(LENGTHS)==120
    assert matches(ROLES,LENGTHS,POLLS,4,b"".join(rows))
    assert not matches(["parent"]*4,LENGTHS,POLLS,4,b"".join(rows))
    assert not matches(ROLES,LENGTHS,POLLS,4,b"".join(rows)[:-1])
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "expectedRoles":ROLES,"expectedReadCounts":LENGTHS,"expectedPollMasks":POLLS,
        "expectedEmptyChecks":4,"expectedCredentialRecords":4,"expectedComparedBytes":120,
        "expectedPayloadSha256":digest(b"".join(rows)),"hostMessageCredentialsExecuted":False},sort_keys=True))

def admitted():
    return (os.environ.get("GITHUB_ACTIONS")=="true"
        and os.environ.get("GITHUB_REPOSITORY")=="alwansan/BO"
        and os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator"
        and os.environ.get("RUNNER_ENVIRONMENT")=="github-hosted"
        and platform.machine()=="x86_64" and os.geteuid()!=0)

def worker(fd,parent,uid,gid):
    try:
        need(admitted() and os.getppid()==parent and os.getpid()!=parent
             and os.getuid()==uid==os.geteuid() and os.getgid()==gid==os.getegid(),"worker_identity")
        with socket.socket(fileno=fd) as channel:
            channel.settimeout(TIMEOUT)
            need(channel.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_DGRAM,"worker_socket_type")
            rows=reference()
            need(channel.send(rows[1])==31,"worker_first_send")
            need(channel.send(rows[2])==47,"worker_second_send")
        return 0
    except (Blocked,OSError,ValueError):
        return 1

def run(report):
    report["stage"]="host_admission"
    need(admitted(),"host_admission_rejected")
    need(all(hasattr(socket,k) for k in ("SO_PASSCRED","SCM_CREDENTIALS","CMSG_SPACE","MSG_CTRUNC","MSG_TRUNC"))
         and UCRED.size==12,"required_api_missing")
    need(os.getuid()==os.geteuid() and os.getgid()==os.getegid(),"identity_mismatch")
    rows=reference()
    report["expectedPayloadSha256"]=digest(b"".join(rows))
    receiver=sender=child=poller=None
    registered=False
    observed=bytearray()
    parent_identity=(os.getpid(),os.getuid(),os.getgid())

    def poll(expected):
        events=poller.poll(0)
        need(not events or (len(events)==1 and events[0][0]==receiver.fileno()),"unexpected_descriptor")
        mask=events[0][1] if events else 0
        report["observedPollMasks"].append(mask)
        need(mask==expected,"readiness_mismatch")

    def empty():
        poll(0)
        try:
            receiver.recvmsg(64,socket.CMSG_SPACE(UCRED.size))
        except BlockingIOError as exc:
            need(exc.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"unexpected_empty_errno")
            report["emptyChecks"]+=1
            return
        raise Blocked("unexpected_datagram")

    def receive(index,identity):
        poll(select.POLLIN)
        data,anc,flags,_=receiver.recvmsg(64,socket.CMSG_SPACE(UCRED.size))
        identify(anc,flags,identity)
        need(data==rows[index],"payload_mismatch")
        report["observedRoles"].append(ROLES[index])
        report["observedReadCounts"].append(len(data))
        report["credentialRecords"]+=1
        report["comparedBytes"]+=len(data)
        observed.extend(data)

    try:
        report["stage"]="owned_socketpair"
        sender,receiver=socket.socketpair(socket.AF_UNIX,socket.SOCK_DGRAM)
        sender.settimeout(TIMEOUT)
        receiver.setblocking(False)
        receiver.setsockopt(socket.SOL_SOCKET,socket.SO_PASSCRED,1)
        need(receiver.getsockopt(socket.SOL_SOCKET,socket.SO_PASSCRED)==1
             and all(s.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_DGRAM
                     and not os.get_inheritable(s.fileno()) for s in (sender,receiver)),"socket_flags_or_passcred")
        report["passcredEnabledVerified"]=True
        report["anonymousDatagramPairVerified"]=True
        poller=select.poll()
        poller.register(receiver.fileno(),select.POLLIN)
        registered=True
        empty()

        report["stage"]="parent_first"
        need(sender.send(rows[0])==19,"parent_first_send")
        receive(0,parent_identity)
        empty()

        report["stage"]="owned_exec_child"
        child=subprocess.Popen([sys.executable,str(Path(__file__).resolve()),"--worker",str(sender.fileno()),
             *(str(v) for v in parent_identity)],pass_fds=(sender.fileno(),),close_fds=True,
             stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
        need(child.pid!=parent_identity[0],"child_not_distinct")
        report["distinctExecChildVerified"]=True
        # Only two small records are queued; wait before read makes their ordering deterministic.
        status=child.wait(timeout=TIMEOUT)
        report["childExitStatus"]=status
        need(status==0,"child_exit_failed")
        report["ownedChildReapedVerified"]=True
        child_identity=(child.pid,parent_identity[1],parent_identity[2])
        receive(1,child_identity)
        receive(2,child_identity)
        report["childMessageAttributionVerified"]=True
        empty()

        report["stage"]="parent_after_child"
        need(sender.send(rows[3])==23,"parent_last_send")
        receive(3,parent_identity)
        report["parentMessageAttributionVerified"]=True
        empty()
        report["sharedSendingEndpointAttributionVerified"]=True
        report["observedPayloadSha256"]=digest(observed)
        need(matches(report["observedRoles"],report["observedReadCounts"],report["observedPollMasks"],
                     report["emptyChecks"],bytes(observed))
             and report["credentialRecords"]==4 and report["comparedBytes"]==120
             and report["observedPayloadSha256"]==report["expectedPayloadSha256"],"oracle_mismatch")
    finally:
        if registered:
            try:
                poller.unregister(receiver.fileno())
                registered=False
                report["pollRegistrationRetired"]=True
            except (OSError,KeyError,ValueError):report["cleanupError"]=True
        for channel in (receiver,sender):
            if channel is not None:
                try:channel.close()
                except OSError:report["cleanupError"]=True
        if child is not None and child.returncode is None:
            report["failureCleanupUsed"]=True
            try:
                child.wait(timeout=TIMEOUT)
            except subprocess.TimeoutExpired:
                try:
                    child.kill()
                    child.wait(timeout=TIMEOUT)
                except (OSError,subprocess.TimeoutExpired):report["cleanupError"]=True
            except OSError:report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not registered and not report["cleanupError"] and (child is None or child.returncode is not None)
    need(report["allOwnedObjectsRetired"] and report["pollRegistrationRetired"] and not report["failureCleanupUsed"],"cleanup_not_verified")
    report["hostMessageCredentialsVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_datagram_message_credentials",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"stage":"not_started","outcome":"not_started",
        "observedRoles":[],"observedReadCounts":[],"observedPollMasks":[],"emptyChecks":0,
        "credentialRecords":0,"comparedBytes":0,"expectedPayloadSha256":None,"observedPayloadSha256":None,"childExitStatus":None,
        "passcredEnabledVerified":False,"anonymousDatagramPairVerified":False,"distinctExecChildVerified":False,
        "ownedChildReapedVerified":False,"childMessageAttributionVerified":False,"parentMessageAttributionVerified":False,
        "sharedSendingEndpointAttributionVerified":False,"pollRegistrationRetired":False,"allOwnedObjectsRetired":False,
        "failureCleanupUsed":False,"cleanupError":False,"hostMessageCredentialsVerified":False,
        "androidMessageCredentialsExecuted":False,"explicitCredentialsSupplied":False,"credentialSpoofingTested":False,
        "identityChanged":False,"unownedProcessAccessed":False,"concurrentSendersTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawProcessIdsRetained":False,"rawUserIdsRetained":False,"rawGroupIdsRetained":False,
        "rawPayloadRetained":False,"privateAssetsUsed":False,"externalNetworkUsed":False,"emulatorExecuted":False,
        "sdkProvisionAttempted":False,"packageInstallAttempted":False,"permissionsChanged":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_message_credentials_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except subprocess.TimeoutExpired:report["outcome"]="bounded_child_timeout"
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError,struct.error):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_message_credentials_oracle_pass":report["hostMessageCredentialsVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostMessageCredentialsVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==6 and sys.argv[1]=="--worker":
        raise SystemExit(worker(*(int(x) for x in sys.argv[2:])))
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
