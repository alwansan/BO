#!/usr/bin/env python3
"""Observe a pidfd for one owned exec child without PID-based polling."""
import errno
import json
import os
from pathlib import Path
import platform
import select
import signal
import socket
import subprocess
import sys

EXIT_STATUS=23
TIMEOUT=5
READY=b"READY"
EXIT=b"EXIT"

def trace_matches(polls,tuples,status,reaped,no_child):
    return (polls==[0,1] and tuples==[[23,1,17],[23,1,17]]
            and status==23 and reaped is True and no_child is True)

def self_test():
    # Pure trace fixtures only; no process, pidfd or waitid invocation.
    correct=[[23,1,17],[23,1,17]]
    assert trace_matches([0,1],correct,23,True,True)
    assert not trace_matches([1,1],correct,23,True,True)
    assert not trace_matches([0,1],[[23,1,17]],23,True,True)
    assert not trace_matches([0,1],[[23,1,17],[24,1,17]],23,True,True)
    assert not trace_matches([0,1],[[23,2,17],[23,2,17]],23,True,True)
    assert not trace_matches([0,1],correct,24,True,True)
    assert not trace_matches([0,1],correct,23,False,True)
    assert not trace_matches([0,1],correct,23,True,False)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":8,
        "expectedExitStatus":23,"expectedWaitidCode":1,"expectedWaitidSignal":17,
        "expectedPollMasks":[0,1],"expectedNonConsumingObservations":2,
        "expectedNoChildAfterReap":True,"hostPidfdWaitidExecuted":False},sort_keys=True))


class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def admitted():
    return (os.environ.get("GITHUB_ACTIONS")=="true"
        and os.environ.get("GITHUB_REPOSITORY")=="alwansan/BO"
        and os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator"
        and os.environ.get("RUNNER_ENVIRONMENT")=="github-hosted"
        and platform.machine()=="x86_64" and os.geteuid()!=0)

def worker(fd,parent_pid,uid):
    try:
        need(admitted() and os.getppid()==parent_pid and os.getpid()!=parent_pid
             and os.getuid()==uid,"worker_identity_mismatch")
        with socket.socket(fileno=fd) as channel:
            channel.settimeout(TIMEOUT)
            need(channel.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_SEQPACKET,"socket_type")
            need(channel.send(READY)==len(READY),"ready_send")
            data,anc,flags,_=channel.recvmsg(16,0)
            need(data==EXIT and not anc and not flags&(socket.MSG_TRUNC|socket.MSG_CTRUNC),"exit_request")
        return EXIT_STATUS
    except (Blocked,OSError,ValueError):
        return 1

def run(report):
    report["stage"]="host_admission"
    need(admitted(),"host_admission_rejected")
    need(all(hasattr(os,k) for k in ("pidfd_open","P_PIDFD","waitid","WEXITED","WNOHANG","WNOWAIT","CLD_EXITED"))
         and hasattr(select,"poll"),"required_api_missing")
    need(os.CLD_EXITED==1 and int(signal.SIGCHLD)==17 and select.POLLIN==1,"linux_constant_mismatch")
    parent=child_socket=child=pidfd=poller=None
    registered=False
    def observe_poll(timeout,expected):
        events=poller.poll(timeout)
        need(not events or (len(events)==1 and events[0][0]==pidfd),"unexpected_poll_descriptor")
        mask=events[0][1] if events else 0
        report["observedPollMasks"].append(mask)
        need(mask==expected,"pidfd_readiness_mismatch")
    def observe_exit():
        info=os.waitid(os.P_PIDFD,pidfd,os.WEXITED|os.WNOWAIT|os.WNOHANG)
        need(info is not None,"missing_exit_observation")
        need(info.si_pid==child.pid and info.si_uid==os.getuid(),"owned_child_identity_mismatch")
        row=[info.si_status,info.si_code,info.si_signo]
        report["observedWaitidTuples"].append(row)
        need(row==[EXIT_STATUS,os.CLD_EXITED,int(signal.SIGCHLD)],"exit_status_mismatch")
    try:
        report["stage"]="owned_child_start"
        parent,child_socket=socket.socketpair(socket.AF_UNIX,socket.SOCK_SEQPACKET)
        parent.settimeout(TIMEOUT)
        child=subprocess.Popen([sys.executable,str(Path(__file__).resolve()),"--worker",
            str(child_socket.fileno()),str(os.getpid()),str(os.getuid())],
            pass_fds=(child_socket.fileno(),),close_fds=True,
            stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
        child_socket.close()
        child_socket=None
        report["distinctExecChildStarted"]=child.pid!=os.getpid()
        need(report["distinctExecChildStarted"],"child_not_distinct")
        data,anc,flags,_=parent.recvmsg(16,0)
        need(data==READY and not anc and not flags&(socket.MSG_TRUNC|socket.MSG_CTRUNC),"child_not_ready")
        report["childReadyHandshakeVerified"]=True
        report["stage"]="pidfd_live"
        pidfd=os.pidfd_open(child.pid,0)
        need(not os.get_inheritable(pidfd),"pidfd_not_cloexec")
        report["pidfdCloexecVerified"]=True
        poller=select.poll()
        poller.register(pidfd,select.POLLIN)
        registered=True
        observe_poll(0,0)
        need(os.waitid(os.P_PIDFD,pidfd,os.WEXITED|os.WNOWAIT|os.WNOHANG) is None,"unexpected_live_exit")
        report["liveNoExitVerified"]=True
        report["stage"]="pidfd_exit"
        need(parent.send(EXIT)==len(EXIT),"exit_request_send")
        observe_poll(TIMEOUT*1000,select.POLLIN)
        observe_exit()
        observe_exit()
        report["nonConsumingExitObservationsVerified"]=True
        report["stage"]="child_reap"
        report["childExitStatus"]=child.wait(timeout=TIMEOUT)
        need(report["childExitStatus"]==EXIT_STATUS,"reap_status_mismatch")
        report["ownedChildReaped"]=True
        try:
            os.waitid(os.P_PIDFD,pidfd,os.WEXITED|os.WNOWAIT|os.WNOHANG)
        except ChildProcessError as exc:
            need(exc.errno==errno.ECHILD,"unexpected_reaped_errno")
            report["noChildAfterReapVerified"]=True
        else:
            raise Blocked("reaped_child_still_waitable")
    finally:
        if registered:
            try:
                poller.unregister(pidfd)
                registered=False
                report["pollRegistrationRetired"]=True
            except (OSError,KeyError,ValueError):report["cleanupError"]=True
        if pidfd is not None:
            try:os.close(pidfd)
            except OSError:report["cleanupError"]=True
        for channel in (child_socket,parent):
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
    need(report["allOwnedObjectsRetired"] and not report["failureCleanupUsed"],"cleanup_not_verified")
    need(trace_matches(report["observedPollMasks"],report["observedWaitidTuples"],
         report["childExitStatus"],report["ownedChildReaped"],report["noChildAfterReapVerified"]),"oracle_mismatch")
    report["hostPidfdWaitidVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_owned_child_pidfd_waitid",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "stage":"not_started","outcome":"not_started","observedPollMasks":[],"observedWaitidTuples":[],
        "childExitStatus":None,"distinctExecChildStarted":False,"childReadyHandshakeVerified":False,
        "pidfdCloexecVerified":False,"liveNoExitVerified":False,"nonConsumingExitObservationsVerified":False,
        "ownedChildReaped":False,"noChildAfterReapVerified":False,"pollRegistrationRetired":False,
        "allOwnedObjectsRetired":False,"failureCleanupUsed":False,"cleanupError":False,
        "hostPidfdWaitidVerified":False,"androidProcessLifecycleExecuted":False,
        "pidReuseStressTested":False,"pidfdSignalDeliveryTested":False,"unownedProcessAccessed":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,"rawProcessIdentifiersRetained":False,
        "privateAssetsUsed":False,"externalNetworkUsed":False,"emulatorExecuted":False,
        "sdkProvisionAttempted":False,"packageInstallAttempted":False,"permissionsChanged":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_pidfd_waitid_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except subprocess.TimeoutExpired:report["outcome"]="bounded_child_timeout"
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_pidfd_waitid_oracle_pass":report["hostPidfdWaitidVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostPidfdWaitidVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==5 and sys.argv[1]=="--worker":
        raise SystemExit(worker(*(int(v) for v in sys.argv[2:])))
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
