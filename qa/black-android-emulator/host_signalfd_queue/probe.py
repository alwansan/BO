#!/usr/bin/env python3
"""Bounded same-process Linux signalfd coalescing and realtime FIFO oracle."""
import ctypes
import errno
import json
import os
from pathlib import Path
import platform
import select
import signal
import struct
import sys
import threading

# Linux UAPI signalfd_siginfo: exactly 128 bytes. Only read defined prefix fields.
RECORD=128
PREFIX=struct.Struct("=IiiII")
INTVAL=struct.Struct("=i")
TRACE=[["standard",0,0],["realtime",-1,17],["realtime",-1,41],["realtime",-1,93],["standard",0,0]]
BATCHES=[1,3,1]
POLLS=[0,1,0,1,0,1,0]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:raise Blocked(reason)

def decode(raw,standard,realtime,pid,uid):
    need(0<len(raw)<=RECORD*3 and len(raw)%RECORD==0,"record_bounds")
    rows=[]
    for off in range(0,len(raw),RECORD):
        signo,err,code,source_pid,source_uid=PREFIX.unpack_from(raw,off)
        val=INTVAL.unpack_from(raw,off+44)[0]
        need(err==0 and source_pid==pid and source_uid==uid,"signal_identity_or_errno")
        if signo==standard:
            need(code==0,"standard_code")
            rows.append(["standard",code,0])
        elif signo==realtime:
            need(code==-1,"realtime_code")
            rows.append(["realtime",code,val])
        else:
            raise Blocked("unexpected_signal")
    return rows

def matches(trace,batches,polls,empties,sends):
    return trace==TRACE and batches==BATCHES and polls==POLLS and empties==4 and sends==7

def fixture(signo,code,pid,uid,val=0):
    data=bytearray(RECORD)
    PREFIX.pack_into(data,0,signo,0,code,pid,uid)
    INTVAL.pack_into(data,44,val)
    return bytes(data)

def rejects(raw,standard=10,realtime=34,pid=7,uid=8):
    try:
        decode(raw,standard,realtime,pid,uid)
    except Blocked:
        return True
    return False

def self_test():
    a=fixture(10,0,7,8)
    b=b"".join(fixture(34,-1,7,8,x) for x in (17,41,93))
    trace=decode(a,10,34,7,8)+decode(b,10,34,7,8)+decode(a,10,34,7,8)
    assert trace==TRACE
    assert len(b)==384 and len(trace)==5
    assert rejects(a[:-1])
    assert rejects(a*4)
    assert rejects(fixture(10,0,9,8))
    assert rejects(fixture(10,0,7,9))
    assert rejects(fixture(12,0,7,8))
    assert rejects(fixture(34,0,7,8))
    assert matches(trace,BATCHES,POLLS,4,7)
    assert not matches(trace[:2]+[trace[3],trace[2]]+trace[4:],BATCHES,POLLS,4,7)
    assert not matches(trace,BATCHES,POLLS,3,7)
    assert not matches(trace,BATCHES,POLLS,4,6)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":12,
        "expectedTrace":TRACE,"expectedBatchCounts":BATCHES,"expectedPollMasks":POLLS,
        "expectedEmptyChecks":4,"expectedSentSignals":7,"expectedSignalRecords":5,
        "expectedStandardRecords":2,"expectedRealtimeRecords":3,"hostSignalfdQueueExecuted":False},sort_keys=True))

def admitted():
    return (os.environ.get("GITHUB_ACTIONS")=="true"
        and os.environ.get("GITHUB_REPOSITORY")=="alwansan/BO"
        and os.environ.get("GITHUB_REF")=="refs/heads/qa/black-android-emulator"
        and os.environ.get("RUNNER_ENVIRONMENT")=="github-hosted"
        and platform.machine()=="x86_64" and os.geteuid()!=0)

def run(report):
    report["stage"]="host_admission"
    need(admitted(),"host_admission_rejected")
    need(threading.active_count()==1,"not_single_python_thread")
    need(hasattr(signal,"pthread_sigmask") and hasattr(signal,"sigpending")
         and hasattr(signal,"SIGRTMIN") and hasattr(signal,"SIGRTMAX"),"required_api_missing")
    standard=int(signal.SIGUSR1)
    realtime=int(signal.SIGRTMIN)+2
    need(standard!=realtime and realtime<=int(signal.SIGRTMAX),"signal_selection")
    selected={standard,realtime}
    # x86_64 glibc sigset_t ABI; require the expected word geometry.
    class Sigset(ctypes.Structure):
        _fields_=[("words",ctypes.c_ulong*16)]
    class Sigval(ctypes.Union):
        _fields_=[("sival_int",ctypes.c_int),("sival_ptr",ctypes.c_void_p)]
    need(ctypes.sizeof(Sigset)==128 and ctypes.sizeof(Sigval)==8,"abi_mismatch")
    libc=ctypes.CDLL(None,use_errno=True)
    emptyset=libc.sigemptyset
    emptyset.argtypes=[ctypes.POINTER(Sigset)]
    emptyset.restype=ctypes.c_int
    addset=libc.sigaddset
    addset.argtypes=[ctypes.POINTER(Sigset),ctypes.c_int]
    addset.restype=ctypes.c_int
    signalfd=libc.signalfd
    signalfd.argtypes=[ctypes.c_int,ctypes.POINTER(Sigset),ctypes.c_int]
    signalfd.restype=ctypes.c_int
    queue=libc.sigqueue
    queue.argtypes=[ctypes.c_int,ctypes.c_int,Sigval]
    queue.restype=ctypes.c_int

    def checked(ret):
        if ret<0:raise OSError(ctypes.get_errno(),"signal API call failed")
        return ret

    fd=None
    registered=False
    prior_mask=None
    poller=None
    pid=os.getpid()
    uid=os.getuid()

    def poll(expected):
        events=poller.poll(0)
        need(not events or (len(events)==1 and events[0][0]==fd),"unexpected_poll_descriptor")
        mask=events[0][1] if events else 0
        report["observedPollMasks"].append(mask)
        need(mask==expected,"poll_mismatch")

    def empty():
        poll(0)
        try:
            os.read(fd,RECORD*3)
        except BlockingIOError as exc:
            need(exc.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"unexpected_empty_errno")
            report["emptyChecks"]+=1
            return
        raise Blocked("signal_queue_not_empty")

    def batch(index):
        poll(select.POLLIN)
        rows=decode(os.read(fd,RECORD*3),standard,realtime,pid,uid)
        report["observedBatchCounts"].append(len(rows))
        start=len(report["observedTrace"])
        report["observedTrace"].extend(rows)
        need(len(rows)==BATCHES[index] and rows==TRACE[start:start+len(rows)],"record_mismatch")
        empty()

    def send_standard():
        os.kill(pid,standard)
        report["sentSignals"]+=1

    try:
        report["stage"]="mask_and_descriptor"
        need(not selected.intersection(signal.sigpending()),"preexisting_pending_signal")
        prior_mask=signal.pthread_sigmask(signal.SIG_BLOCK,selected)
        current=signal.pthread_sigmask(signal.SIG_BLOCK,[])
        need(selected.issubset(current) and current==set(prior_mask)|selected,"mask_mismatch")
        report["selectedSignalsBlockedVerified"]=True
        mask=Sigset()
        checked(emptyset(ctypes.byref(mask)))
        for signo in (standard,realtime):
            checked(addset(ctypes.byref(mask),signo))
        fd=checked(signalfd(-1,ctypes.byref(mask),os.O_NONBLOCK|os.O_CLOEXEC))
        need(not os.get_blocking(fd) and not os.get_inheritable(fd),"descriptor_flags")
        report["signalfdFlagsVerified"]=True
        poller=select.poll()
        poller.register(fd,select.POLLIN)
        registered=True
        empty()

        report["stage"]="standard_coalescing"
        for _ in range(3):
            send_standard()
        need(selected.intersection(signal.sigpending())=={standard},"standard_pending_mismatch")
        batch(0)
        need(not selected.intersection(signal.sigpending()),"standard_pending_after_read")
        report["standardCoalescingVerified"]=True

        report["stage"]="realtime_fifo"
        for value in (17,41,93):
            arg=Sigval()
            arg.sival_int=value
            checked(queue(pid,realtime,arg))
            report["sentSignals"]+=1
        need(selected.intersection(signal.sigpending())=={realtime},"realtime_pending_mismatch")
        batch(1)
        need(not selected.intersection(signal.sigpending()),"realtime_pending_after_read")
        report["realtimeFifoVerified"]=True
        report["sameProcessIdentityVerified"]=True

        report["stage"]="standard_reactivation"
        send_standard()
        batch(2)
        need(not selected.intersection(signal.sigpending()),"pending_after_final_read")
        report["standardReactivatedVerified"]=True
        report["signalRecords"]=len(report["observedTrace"])
        report["standardRecords"]=sum(x[0]=="standard" for x in report["observedTrace"])
        report["realtimeRecords"]=sum(x[0]=="realtime" for x in report["observedTrace"])
        need(matches(report["observedTrace"],report["observedBatchCounts"],report["observedPollMasks"],
             report["emptyChecks"],report["sentSignals"])
             and report["signalRecords"]==5 and report["standardRecords"]==2
             and report["realtimeRecords"]==3,"oracle_mismatch")
    finally:
        if registered:
            try:
                poller.unregister(fd)
                registered=False
                report["pollRegistrationRetired"]=True
            except (OSError,KeyError,ValueError):report["cleanupError"]=True
        if fd is not None:
            try:os.close(fd)
            except OSError:report["cleanupError"]=True
        if prior_mask is not None:
            # Never unblock a remaining test signal on a failed observation.
            # The isolated probe exits with those signals still blocked if needed.
            if selected.intersection(signal.sigpending()):
                report["pendingSignalsAtCleanup"]=True
                report["cleanupError"]=True
            else:
                try:
                    signal.pthread_sigmask(signal.SIG_SETMASK,prior_mask)
                    report["originalMaskRestoredVerified"]=signal.pthread_sigmask(signal.SIG_BLOCK,[])==prior_mask
                    if not report["originalMaskRestoredVerified"]:report["cleanupError"]=True
                except (OSError,ValueError):report["cleanupError"]=True
        report["allOwnedObjectsRetired"]=not registered and not report["cleanupError"] and report["originalMaskRestoredVerified"]
    need(report["allOwnedObjectsRetired"] and report["pollRegistrationRetired"],"cleanup_not_verified")
    report["hostSignalfdQueueVerified"]=True

def main(output):
    report={"schema":1,"evidenceKind":"host_linux_own_process_signalfd_queue",
        "run":os.environ.get("GITHUB_RUN_ID","unknown"),"sourceRevision":os.environ.get("GITHUB_SHA","unknown"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"stage":"not_started","outcome":"not_started",
        "observedTrace":[],"observedBatchCounts":[],"observedPollMasks":[],"emptyChecks":0,
        "sentSignals":0,"signalRecords":0,"standardRecords":0,"realtimeRecords":0,
        "selectedSignalsBlockedVerified":False,"signalfdFlagsVerified":False,
        "standardCoalescingVerified":False,"realtimeFifoVerified":False,"sameProcessIdentityVerified":False,
        "standardReactivatedVerified":False,"originalMaskRestoredVerified":False,"pendingSignalsAtCleanup":False,
        "pollRegistrationRetired":False,"allOwnedObjectsRetired":False,"cleanupError":False,
        "hostSignalfdQueueVerified":False,"androidSignalfdExecuted":False,"otherProcessSignaled":False,
        "multiThreadSignalRoutingTested":False,"queueLimitTested":False,"mixedSignalPriorityTested":False,
        "timingPerformanceVerified":False,"rawDescriptorsRetained":False,"rawProcessIdsRetained":False,
        "rawUserIdsRetained":False,"privateAssetsUsed":False,"externalNetworkUsed":False,
        "emulatorExecuted":False,"sdkProvisionAttempted":False,"packageInstallAttempted":False,"permissionsChanged":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False}
    try:
        run(report)
        report["stage"]="complete"
        report["outcome"]="host_signalfd_queue_oracle_pass"
    except Blocked as exc:report["outcome"]=str(exc)
    except OSError as exc:
        report["outcome"]="bounded_host_api_error"
        report["errno"]=exc.errno if isinstance(exc.errno,int) and 0<exc.errno<=4095 else None
    except (AttributeError,ValueError,OverflowError,TypeError,struct.error,ctypes.ArgumentError):report["outcome"]="bounded_host_api_exception"
    if report["outcome"]!="host_signalfd_queue_oracle_pass":report["hostSignalfdQueueVerified"]=False
    output.parent.mkdir(parents=True,exist_ok=True)
    data=json.dumps(report,indent=2,sort_keys=True)+"\n"
    output.write_text(data)
    print(data,end="")
    return 0 if report["hostSignalfdQueueVerified"] else 1

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        raise SystemExit(main(Path(sys.argv[1])))
    else:
        raise SystemExit("usage: probe.py --self-test OR output.json")
