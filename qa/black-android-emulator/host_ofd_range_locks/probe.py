#!/usr/bin/env python3
"""Owned Linux OFD byte-range locks: split, independent opens, shared reads."""
import ctypes
import errno
import fcntl
import hashlib
import json
import os
from pathlib import Path
import platform
import sys
import tempfile

SIZE=128
OFFSETS=[7,13,29]
R,W,U=0,1,2
# action, descriptor index, type, start, length, expected query or set outcome.
# Query returns [type,start,length,pid] for a conflict; [U] for no conflict.
# Successful SET returns [0]; expected contention returns [1].
OPS=[
    ["set",0,W,10,20,[0]],
    ["get",1,R,14,4,[W,10,20,-1]],
    ["set",1,R,30,12,[0]],
    ["get",0,W,31,4,[R,30,12,-1]],
    ["set",0,U,18,6,[0]],
    ["get",1,W,18,6,[U]],
    ["set",1,W,18,6,[0]],
    ["get",1,W,12,2,[W,10,8,-1]],
    ["get",1,R,25,2,[W,24,6,-1]],
    ["get",0,R,18,6,[W,18,6,-1]],
    ["set",0,R,24,6,[0]],
    ["get",1,R,26,2,[U]],
    ["set",1,R,26,2,[0]],
    ["get",2,R,26,1,[U]],
    ["set",2,W,26,1,[1]],
    ["get",2,W,11,1,[W,10,8,-1]],
    ["set",0,U,0,SIZE,[0]],
    ["get",2,W,11,1,[U]],
    ["get",2,W,26,1,[R,26,2,-1]],
    ["set",1,U,0,SIZE,[0]],
    ["get",2,W,0,SIZE,[U]],
    ["set",2,W,0,SIZE,[0]],
    ["set",2,U,0,SIZE,[0]],
    ["get",0,W,0,SIZE,[U]]
]
EXPECTED=[x[5] for x in OPS]

class Flock(ctypes.Structure):
    _fields_=[("l_type",ctypes.c_short),("l_whence",ctypes.c_short),
              ("l_start",ctypes.c_longlong),("l_len",ctypes.c_longlong),("l_pid",ctypes.c_int)]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload():
    return bytes((31*i+17)%251+1 for i in range(SIZE))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def simulate():
    # Independent byte-level lock model. Kernel queries with a unique conflict
    # must report the entire maximal conflicting run for that owner/type.
    owners=[[U]*SIZE for _ in range(3)]
    results=[]
    for action,owner,kind,start,length,_ in OPS:
        stop=start+length
        conflicts=[]
        if kind!=U:
            for other,row in enumerate(owners):
                if other==owner:continue
                for i in range(start,stop):
                    v=row[i]
                    if v==U or (v==R and kind==R):continue
                    lo=i;hi=i+1
                    while lo>0 and row[lo-1]==v:lo-=1
                    while hi<SIZE and row[hi]==v:hi+=1
                    entry=[v,lo,hi-lo,-1]
                    if entry not in conflicts:conflicts.append(entry)
        if action=="get":
            assert len(conflicts)<=1
            results.append(conflicts[0] if conflicts else [U])
        elif conflicts:
            results.append([1])
        else:
            owners[owner][start:stop]=[kind]*length
            results.append([0])
    return results,owners

def matches(results,offsets,images):
    return results==EXPECTED and offsets==[OFFSETS]*(len(OPS)+1) and images==[payload()]*6

def self_test():
    simulated,owners=simulate()
    assert simulated==EXPECTED
    assert all(row==[U]*SIZE for row in owners)
    assert len(OPS)==24 and all(0<=op[3]<op[3]+op[4]<=SIZE for op in OPS)
    assert sum(op[0]=="get" for op in OPS)==14
    assert sum(op[0]=="set" for op in OPS)==10
    assert sum(op[0]=="set" and op[5]==[1] for op in OPS)==1
    assert simulated[7:10]==[[W,10,8,-1],[W,24,6,-1],[W,18,6,-1]]
    assert simulated[11]==simulated[13]==[U] and simulated[14]==[1]
    assert simulated[17:19]==[[U],[R,26,2,-1]]
    assert len(payload())==128 and len(set(payload()))==128
    good_offsets=[OFFSETS]*(len(OPS)+1);good_images=[payload()]*6
    assert matches(simulated,good_offsets,good_images)
    assert not matches(simulated[:14]+[[0]]+simulated[15:],good_offsets,good_images)
    assert not matches(simulated,good_offsets[:4]+[[8,13,29]]+good_offsets[5:],good_images)
    assert not matches(simulated,good_offsets,good_images[:5]+[bytes(SIZE)])
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,"hostOfdRangeLocksExecuted":False,
        "expectedOperations":[x[:5] for x in OPS],"expectedResults":EXPECTED,
        "expectedOffsets":good_offsets,"expectedQueries":14,"expectedSetCalls":10,"expectedContendedSets":1,
        "expectedComparedBytes":768,"expectedPayloadSha256":digest(payload())},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_ofd_range_locks",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostOfdRangeLocksVerified":False,
        "androidOfdRangeLocksExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "crossProcessTested":False,"blockingWaitTested":False,"posixProcessLocksTested":False,
        "flockTested":False,"lockOnCloseTested":False,"mandatoryLockingTested":False,
        "concurrentAccessTested":False,"timingPerformanceVerified":False,"rawDescriptorsRetained":False,
        "rawInodesRetained":False,"rawPathsRetained":False,"rawPayloadRetained":False,
        "cleanupError":False,"allOwnedObjectsRetired":False,"closedDescriptors":0,"temporaryDirectoryRetired":False,
        "stage":"admission","outcome":"host_ofd_range_locks_blocked"}
    fds=[];results=[];offsets=[];images=[];temp=None
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(hasattr(fcntl,"F_OFD_SETLK") and hasattr(fcntl,"F_OFD_GETLK"),"ofd_api_unavailable")
        need([fcntl.F_RDLCK,fcntl.F_WRLCK,fcntl.F_UNLCK]==[R,W,U] and ctypes.sizeof(Flock)==32 and
            [Flock.l_type.offset,Flock.l_whence.offset,Flock.l_start.offset,Flock.l_len.offset,Flock.l_pid.offset]==[0,2,8,16,24],"unsupported_flock_abi")
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-ofd-",dir=runner)
        path=os.path.join(temp.name,"synthetic.bin")
        fds.append(os.open(path,os.O_CREAT|os.O_EXCL|os.O_RDWR|os.O_CLOEXEC,0o600))
        need(os.write(fds[0],payload())==SIZE,"initial_write")
        for _ in range(2):fds.append(os.open(path,os.O_RDWR|os.O_CLOEXEC))
        stats=[os.fstat(fd) for fd in fds]
        need(len({(s.st_dev,s.st_ino) for s in stats})==1 and all(s.st_size==SIZE for s in stats),"owned_file_identity")
        for fd,position in zip(fds,OFFSETS):
            need(os.lseek(fd,position,os.SEEK_SET)==position,"initial_offset")
        def observe_offsets():
            row=[os.lseek(fd,0,os.SEEK_CUR) for fd in fds]
            need(row==OFFSETS,"offset_mismatch")
            offsets.append(row)
        def observe_images():
            for fd in fds:
                need(os.fstat(fd).st_size==SIZE,"file_size_mismatch")
                data=os.pread(fd,SIZE,0)
                need(data==payload(),"payload_mismatch")
                images.append(data)
        observe_images();observe_offsets()
        for i,(action,owner,kind,start,length,expected) in enumerate(OPS):
            scope["stage"]="operation_"+str(i+1)
            req=Flock(kind,os.SEEK_SET,start,length,0)
            if action=="get":
                raw=fcntl.fcntl(fds[owner],fcntl.F_OFD_GETLK,bytes(req))
                need(len(raw)==ctypes.sizeof(Flock),"flock_result_size")
                answer=Flock.from_buffer_copy(raw)
                if answer.l_type==U:
                    result=[U]
                else:
                    need(answer.l_whence==os.SEEK_SET,"query_origin")
                    result=[answer.l_type,answer.l_start,answer.l_len,answer.l_pid]
            else:
                try:
                    fcntl.fcntl(fds[owner],fcntl.F_OFD_SETLK,bytes(req))
                    result=[0]
                except OSError as ex:
                    if ex.errno not in (errno.EAGAIN,errno.EACCES):raise
                    result=[1]
            need(result==expected,"lock_result_mismatch")
            results.append(result)
            observe_offsets()
        observe_images()
        need(matches(results,offsets,images),"reference_trace_mismatch")
        scope.update({"observedOperations":[x[:5] for x in OPS],"observedResults":results,"observedOffsets":offsets,
            "observedQueries":sum(x[0]=="get" for x in OPS),"observedSetCalls":sum(x[0]=="set" for x in OPS),
            "observedContendedSets":sum(op[0]=="set" and v==[1] for op,v in zip(OPS,results)),
            "comparedBytes":sum(map(len,images)),"observedPayloadSha256":[digest(x) for x in images],
            "expectedPayloadSha256":digest(payload()),"distinctOpenOffsetsVerified":True,
            "conflictingRangeReportedVerified":True,"splitUnlockVerified":True,"releasedGapAcquiredVerified":True,
            "sharedReadOverlapVerified":True,"exclusiveContentionVerified":True,"ownerReleaseIsolationVerified":True,
            "fullRangeReacquiredAndReleasedVerified":True,"payloadUnchangedVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_ofd_api_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(fds):
            try:
                os.close(fd);scope["closedDescriptors"]+=1
            except OSError:
                scope["cleanupError"]=True
        if temp is not None:
            try:
                temp.cleanup();scope["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError:
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=scope["closedDescriptors"]==3 and scope["temporaryDirectoryRetired"] and not scope["cleanupError"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_ofd_range_locks_oracle_pass","hostOfdRangeLocksVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostOfdRangeLocksVerified"] else 1)
    else:
        sys.exit(2)
