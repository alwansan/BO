#!/usr/bin/env python3
"""Independent host Linux MAP_SHARED visibility across an owned exec child."""
import hashlib
import json
import mmap
import os
from pathlib import Path
import platform
import socket
import stat
import subprocess
import sys

SIZE=256
TIMEOUT=5.0
READY=b"READY"
START=b"START"
UPDATED=b"UPDATED"
FINAL=b"FINAL"
DONE=b"DONE:"

def digest(data):
    return hashlib.sha256(data).hexdigest()

def images():
    initial=bytes((17*i+43)%256 for i in range(SIZE))
    child_patch=bytes((31*i+7)%256 for i in range(37))
    parent_patch=bytes((23*i+91)%256 for i in range(29))
    intermediate=initial[:80]+child_patch+initial[117:]
    final=intermediate[:16]+parent_patch+intermediate[45:]
    return initial,child_patch,parent_patch,intermediate,final

def self_test():
    initial,c,p,middle,final=images()
    assert len(initial)==len(middle)==len(final)==256
    assert len(c)==37 and len(p)==29 and 45<=80
    assert middle[80:117]==c and middle[:80]==initial[:80] and middle[117:]==initial[117:]
    assert final[16:45]==p and final[80:117]==c
    assert final[:16]==middle[:16] and final[45:]==middle[45:]
    assert initial[:4]==bytes((43,60,77,94)) and c[:3]==bytes((7,38,69)) and p[:3]==bytes((91,114,137))
    assert len({digest(initial),digest(middle),digest(final)})==3
    assert SIZE*3==768 and SIZE*2==512 and SIZE*5==1280
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":8,
        "expectedParentComparedBytes":768,"expectedChildComparedBytes":512,
        "expectedTotalComparedBytes":1280,"expectedIntermediateSha256":digest(middle),
        "expectedFinalSha256":digest(final),"hostCrossProcessMappingExecuted":False},sort_keys=True))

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

def send(channel,data):
    need(channel.send(data)==len(data),"control_send_incomplete")

def receive(channel,expected):
    data,ancillary,flags,_=channel.recvmsg(128,0)
    need(data==expected and not ancillary and not flags&(socket.MSG_TRUNC|socket.MSG_CTRUNC),
         "unexpected_control_message")

def map_shared(fd):
    return mmap.mmap(fd,SIZE,flags=mmap.MAP_SHARED,prot=mmap.PROT_READ|mmap.PROT_WRITE)

def worker(fd,channel_fd,parent_pid,parent_uid):
    shared=None
    channel=None
    try:
        need(admitted() and os.getppid()==parent_pid and os.getpid()!=parent_pid
             and os.getuid()==parent_uid,"worker_identity_mismatch")
        channel=socket.socket(fileno=channel_fd)
        channel.settimeout(TIMEOUT)
        need(channel.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_SEQPACKET,"worker_socket_type")
        st=os.fstat(fd)
        need(stat.S_ISREG(st.st_mode) and st.st_size==SIZE,"worker_file_shape")
        shared=map_shared(fd)
        os.close(fd)
        fd=None
        initial,c,p,middle,final=images()
        need(shared[:]==initial,"child_initial_mapping_mismatch")
        send(channel,READY)
        receive(channel,START)
        shared[80:117]=c
        send(channel,UPDATED)
        receive(channel,FINAL)
        observed=shared[:]
        need(observed==final,"child_final_mapping_mismatch")
        shared.close()
        shared=None
        send(channel,DONE+digest(observed).encode("ascii"))
        return 0
    except (Blocked,OSError,ValueError,AttributeError,OverflowError):
        return 1
    finally:
        if shared is not None:shared.close()
        if fd is not None:os.close(fd)
        if channel is not None:channel.close()

def run(report):
    fd=None
    shared=None
    channels=[]
    proc=None
    initial,c,p,middle,final=images()
    try:
        report["stage"]="api_admission"
        need(all(hasattr(os,k) for k in ("memfd_create","MFD_CLOEXEC")) and
             all(hasattr(socket,k) for k in ("SOCK_SEQPACKET","SOCK_CLOEXEC")) and
             all(hasattr(mmap,k) for k in ("MAP_SHARED","PROT_READ","PROT_WRITE")),
             "required_shared_mapping_api_unavailable")
        report["stage"]="owned_file_and_mapping"
        fd=os.memfd_create("blacklab-mapping-synthetic",os.MFD_CLOEXEC)
        need(not os.get_inheritable(fd) and stat.S_ISREG(os.fstat(fd).st_mode),"owned_file_identity")
        need(os.write(fd,initial)==SIZE and os.fstat(fd).st_size==SIZE,"initial_write_or_size")
        shared=map_shared(fd)
        need(shared[:]==initial,"parent_initial_mapping_mismatch")
        report["parentComparedBytes"]+=SIZE
        report["ownedAnonymousFiles"]=1
        report["stage"]="exec_child_mapping"
        parent,child=socket.socketpair(socket.AF_UNIX,socket.SOCK_SEQPACKET|socket.SOCK_CLOEXEC)
        channels.extend((parent,child))
        for channel in channels:
            channel.settimeout(TIMEOUT)
            need(not os.get_inheritable(channel.fileno()) and
                 channel.getsockopt(socket.SOL_SOCKET,socket.SO_TYPE)==socket.SOCK_SEQPACKET,"owned_socket_identity")
        proc=subprocess.Popen([sys.executable,str(Path(__file__).resolve()),"--worker",
              str(fd),str(child.fileno()),str(os.getpid()),str(os.getuid())],
              stdin=subprocess.DEVNULL,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,
              close_fds=True,pass_fds=(fd,child.fileno()))
        need(proc.pid!=os.getpid(),"distinct_process_not_observed")
        child.close()
        report["distinctExecChildStarted"]=True
        receive(parent,READY)
        need(proc.poll() is None,"child_not_alive_at_ready")
        report["childInitialComparisonConfirmed"]=True
        report["childOriginalDescriptorClosedConfirmed"]=True
        os.close(fd)
        fd=None
        report["parentOriginalDescriptorClosed"]=True
        report["stage"]="child_to_parent_visibility"
        send(parent,START)
        receive(parent,UPDATED)
        observed=shared[:]
        need(observed==middle,"child_update_not_visible_or_neighbors_changed")
        report["parentComparedBytes"]+=SIZE
        report["childToParentVisibilityVerified"]=True
        report["observedIntermediateSha256"]=digest(observed)
        report["stage"]="parent_to_child_visibility"
        shared[16:45]=p
        send(parent,FINAL)
        receive(parent,DONE+digest(final).encode("ascii"))
        report["childFinalDigestConfirmed"]=True
        report["stage"]="child_exit"
        result=proc.wait(timeout=TIMEOUT)
        report["childExitCode"]=result
        report["ownedChildReaped"]=True
        need(result==0,"child_exit_nonzero")
        report["childComparedBytesConfirmed"]=SIZE*2
        report["parentToChildVisibilityConfirmed"]=True
        report["childMappingClosedConfirmed"]=True
        report["stage"]="post_exit_mapping"
        observed=shared[:]
        need(observed==final,"post_exit_mapping_mismatch")
        report["parentComparedBytes"]+=SIZE
        report["observedFinalSha256"]=digest(observed)
        report["expectedFinalSha256"]=digest(final)
        report["postExitMappingVerified"]=True
        report["totalComparedBytes"]=report["parentComparedBytes"]+report["childComparedBytesConfirmed"]
        need(report["parentComparedBytes"]==768 and report["totalComparedBytes"]==1280,
             "comparison_count_mismatch")
        report["stage"]="retirement"
        shared.close()
        shared=None
        parent.close()
        report["allOwnedObjectsRetired"]=True
        report["hostCrossProcessMappingVerified"]=True
    finally:
        if shared is not None:
            try:shared.close()
            except (OSError,ValueError):report["cleanupError"]=True
        if fd is not None:
            try:os.close(fd)
            except OSError:report["cleanupError"]=True
        for channel in channels:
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
            report["hostCrossProcessMappingVerified"]=False

def main(output):
    if not admitted():raise SystemExit("exact non-root hosted x86_64 lab branch required")
    report={"schema":1,"evidenceKind":"host_linux_exec_child_shared_mapping_visibility",
        "run":os.environ["GITHUB_RUN_ID"],"sourceRevision":os.environ["GITHUB_SHA"],
        "hostMachine":"x86_64","nonRoot":True,"ownedAnonymousFiles":0,
        "distinctExecChildStarted":False,"childInitialComparisonConfirmed":False,
        "childOriginalDescriptorClosedConfirmed":False,"parentOriginalDescriptorClosed":False,
        "childToParentVisibilityVerified":False,"parentToChildVisibilityConfirmed":False,
        "childFinalDigestConfirmed":False,"childMappingClosedConfirmed":False,
        "parentComparedBytes":0,"childComparedBytesConfirmed":0,"totalComparedBytes":0,
        "observedIntermediateSha256":None,"observedFinalSha256":None,"expectedFinalSha256":None,
        "childExitCode":None,"ownedChildReaped":False,"postExitMappingVerified":False,
        "allOwnedObjectsRetired":False,"hostCrossProcessMappingVerified":False,
        "forcedChildCleanupUsed":False,"cleanupError":False,
        "emulatorExecuted":False,"sdkProvisionAttempted":False,"packageInstallAttempted":False,
        "permissionsChanged":False,"androidMappingExecuted":False,"externalNetworkUsed":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"privateAssetsUsed":False,"rawDescriptorsRetained":False,
        "rawPayloadRetained":False,"rawProcessIdentifiersRetained":False,
        "concurrentWritesTested":False,"internalMmapDescriptorAbsenceProven":False,
        "persistenceAfterAllMappingsClosedVerified":False,"timingPerformanceVerified":False,
        "historicalRootCauseVerified":False,"stage":"not_started","outcome":"not_started"}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_cross_process_mapping_oracle_pass" if report["hostCrossProcessMappingVerified"] else "cleanup_not_verified"
    except Blocked as exc:
        report["outcome"]=str(exc)
    except subprocess.TimeoutExpired:
        report["outcome"]="bounded_child_exit_timeout"
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError):
        report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_cross_process_mapping_oracle_pass":report["hostCrossProcessMappingVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostCrossProcessMappingVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==6 and sys.argv[1]=="--worker":
        raise SystemExit(worker(*(int(v) for v in sys.argv[2:])))
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
