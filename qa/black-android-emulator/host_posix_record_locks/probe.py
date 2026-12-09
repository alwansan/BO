#!/usr/bin/env python3
"""Positive POSIX process-associated record lock observation and close release."""
import ctypes as C
import fcntl
import hashlib
import json
import os
import platform
import sys
import tempfile
from pathlib import Path

# Relative to file start. W and R are exclusive and shared lock queries.
QUERIES=[["W",8,8],["W",16,16],["R",16,16],["W",64,16],["R",64,16]]
PLAN=[["set",0,"W",16,32],["set",1,"R",64,32],["close",2],["set",1,"W",8,8],["unlock",0,"U",8,8]]
SIZE=128
class Flock(C.Structure):
    _fields_=[("kind",C.c_short),("whence",C.c_short),("start",C.c_long),("length",C.c_long),("pid",C.c_int)]
class Blocked(Exception):pass
def need(ok,reason):
    if not ok:raise Blocked(reason)
def data():return bytes((17+31*i)%251+1 for i in range(SIZE))
def digest(b):return hashlib.sha256(b).hexdigest()
def reference():
    active=[];child_rows=[];parent_rows=[]
    def snapshot():
        row=[]
        for kind,start,length in QUERIES:
            hit=[x for x in active if start<x[1]+x[2] and x[1]<start+length and (kind=="W" or x[0]=="W")]
            need(len(hit)<=1,"unique_conflict")
            row.append(hit[0] if hit else ["U",0,0])
        child_rows.append(row);parent_rows.append([["U",0,0] for _ in QUERIES])
    for i,op in enumerate(PLAN):
        if op[0]=="set":active.append(op[2:])
        elif op[0]=="close":active=[]
        else:active.remove(["W",op[3],op[4]])
        if i>0:snapshot()
    return dict(expectedPlan=PLAN,expectedQueries=QUERIES,expectedChildRows=child_rows,expectedParentRows=parent_rows,
        expectedSetCalls=3,expectedUnlockCalls=1,expectedIndependentCloseCalls=1,expectedPhases=4,
        expectedChildQueries=20,expectedParentQueries=20,expectedConflicts=4,expectedOwnedPidChecks=4,
        expectedChildrenReaped=4,expectedFullReadbacks=8,expectedComparedBytes=1024,expectedClosedFileDescriptors=3,
        expectedParentPipeCloses=8,expectedFileDigest=digest(data()))
def self_test():
    r=reference();u=["U",0,0];w=["W",16,32];rd=["R",64,32];w2=["W",8,8]
    need(r["expectedChildRows"]==[[u,w,w,rd,u],[u,u,u,u,u],[w2,u,u,u,u],[u,u,u,u,u]],"child_matrix")
    need(r["expectedParentRows"]==[[u]*5 for _ in range(4)],"parent_matrix")
    need(sum(x[0]!="U" for row in r["expectedChildRows"] for x in row)==4,"conflict_count")
    need(r["expectedOwnedPidChecks"]==4,"pid_count")
    need(r["expectedSetCalls"]==3 and r["expectedUnlockCalls"]==1,"lock_calls")
    need(r["expectedIndependentCloseCalls"]==1,"independent_close")
    need(r["expectedChildQueries"]==r["expectedParentQueries"]==20,"query_counts")
    need(r["expectedChildrenReaped"]==r["expectedPhases"]==4,"child_counts")
    need(r["expectedComparedBytes"]==SIZE*r["expectedFullReadbacks"]==1024,"byte_counts")
    need(all(0<=q[1] and q[2]>0 and q[1]+q[2]<=SIZE for q in QUERIES),"valid_ranges")
    need(r["expectedClosedFileDescriptors"]==3 and r["expectedParentPipeCloses"]==8,"retirement")
    need(len(data())==SIZE and len(r["expectedFileDigest"])==64,"payload")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostPosixRecordLocksExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_posix_record_locks",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostPosixRecordLocksVerified=False,androidPosixRecordLocksExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,blockingLockTested=False,timingPerformanceVerified=False,
        rawPathsRetained=False,rawDescriptorsRetained=False,rawInodesRetained=False,rawPidsRetained=False,rawPayloadRetained=False,
        cleanupError=False,temporaryDirectoryRetired=False,allOwnedObjectsRetired=False,stage="admission",outcome="host_posix_record_locks_blocked")
    temp=None;root=None;owned={};pipe=set();live_child=None;parent_rows=[];child_rows=[];observed_plan=[]
    sets=unlocks=independent_closes=parent_queries=child_queries=conflicts=pid_checks=reaped=readbacks=compared=closed=pipe_closes=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(C.sizeof(Flock)==32 and Flock.start.offset==8 and Flock.length.offset==16 and Flock.pid.offset==24,"flock_abi")
        need(hasattr(os,"fork") and hasattr(os,"pipe2"),"owned_process_api")
        ref=reference();r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-posix-locks-");root=Path(temp.name);path=root/"owned-file"
        fd=os.open(path,os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_CLOEXEC|os.O_NOFOLLOW,0o600);owned[0]=fd
        need(os.write(fd,data())==SIZE,"initial_payload");os.lseek(fd,7,os.SEEK_SET)
        owned[1]=os.dup(fd)
        owned[2]=os.open(path,os.O_RDWR|os.O_CLOEXEC|os.O_NOFOLLOW);os.lseek(owned[2],29,os.SEEK_SET)
        def identity(f):
            s=os.fstat(f);return s.st_dev,s.st_ino,s.st_size
        need(len(set(owned.values()))==3 and len({identity(f) for f in owned.values()})==1,"owned_identity")
        need([os.lseek(owned[i],0,os.SEEK_CUR) for i in range(3)]==[7,7,29],"independent_open_offset")
        kinds={"W":fcntl.F_WRLCK,"R":fcntl.F_RDLCK,"U":fcntl.F_UNLCK}
        def query(f,kind,start,length,owner):
            inp=Flock(kinds[kind],os.SEEK_SET,start,length,0)
            got=Flock.from_buffer_copy(fcntl.fcntl(f,fcntl.F_GETLK,bytes(inp)))
            if got.kind==kinds["U"]:return ["U",0,0],0
            need(got.kind in (kinds["W"],kinds["R"]) and got.whence==os.SEEK_SET and got.pid==owner,"owned_conflict")
            return ["W" if got.kind==kinds["W"] else "R",got.start,got.length],1
        owner=os.getpid()
        def close_pipe(f):
            nonlocal pipe_closes
            os.close(f);pipe.remove(f);pipe_closes+=1
        def child_snapshot():
            nonlocal live_child,reaped
            rd,wr=os.pipe2(os.O_CLOEXEC);pipe.update((rd,wr))
            child=os.fork()
            if child==0:
                try:
                    os.close(rd)
                    results=[query(owned[0],*q,owner) for q in QUERIES]
                    payload=json.dumps([[x[0] for x in results],sum(x[1] for x in results)],separators=(",",":")).encode()
                    need(len(payload)<512 and os.write(wr,payload)==len(payload),"child_report")
                    os.close(wr);os._exit(0)
                except BaseException:os._exit(23)
            live_child=child
            close_pipe(wr)
            # Child performs only bounded nonblocking F_GETLK calls and a sub-PIPE_BUF write.
            got,status=os.waitpid(child,0);live_child=None
            need(got==child and os.WIFEXITED(status) and os.WEXITSTATUS(status)==0,"exact_owned_reap")
            reaped+=1
            payload=os.read(rd,512);need(bool(payload) and len(payload)<512 and os.read(rd,1)==b"","exact_child_report")
            close_pipe(rd);return json.loads(payload)
        for i,op in enumerate(PLAN):
            r["stage"]="operation_"+str(i)
            if op[0] in ("set","unlock"):
                _,slot,kind,start,length=op
                lk=Flock(kinds[kind],os.SEEK_SET,start,length,0)
                fcntl.fcntl(owned[slot],fcntl.F_SETLK,bytes(lk))
                sets+=int(op[0]=="set");unlocks+=int(op[0]=="unlock")
            else:
                need(op==["close",2] and 2 in owned,"owned_independent_close")
                os.close(owned[2]);del owned[2];closed+=1;independent_closes+=1
            observed_plan.append(op)
            if i==0:continue
            phase=len(parent_rows)
            parent=[]
            for q in QUERIES:
                v,k=query(owned[1],*q,owner);parent.append(v);parent_queries+=1;need(k==0,"self_locks_not_conflicting")
            need(parent==ref["expectedParentRows"][phase],"parent_view");parent_rows.append(parent)
            child_row,k=child_snapshot()
            need(child_row==ref["expectedChildRows"][phase] and k==sum(x[0]!="U" for x in child_row),"exact_child_view")
            child_rows.append(child_row);child_queries+=len(child_row);conflicts+=k;pid_checks+=k
            for slot in (0,1):
                f=owned[slot];need(os.lseek(f,0,os.SEEK_CUR)==7,"unchanged_offset")
                actual=os.pread(f,SIZE,0);need(actual==data() and os.lseek(f,0,os.SEEK_CUR)==7,"exact_payload_offset")
                readbacks+=1;compared+=len(actual)
        need(observed_plan==PLAN and parent_rows==ref["expectedParentRows"] and child_rows==ref["expectedChildRows"],"exact_observation")
        need([sets,unlocks,independent_closes,parent_queries,child_queries,conflicts,pid_checks,reaped,readbacks,compared,pipe_closes]==[3,1,1,20,20,4,4,4,8,1024,8],"exact_accounting")
        r.update(processOwnedConflictVerified=True,selfQueryIgnoresOwnLocksVerified=True,sharedReadCompatibilityVerified=True,
            independentCloseReleasesAllLocksVerified=True,reacquisitionVerified=True,explicitUnlockVerified=True,
            exactPayloadsVerified=True,unchangedOffsetsVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:r["failureCategory"]=str(ex)
    except (OSError,AttributeError,ValueError) as ex:r.update(failureCategory="owned_record_lock_api_error",errno=getattr(ex,"errno",None))
    finally:
        if live_child is not None:
            try:os.waitpid(live_child,0)
            except OSError:r["cleanupError"]=True
        for f in list(pipe):
            try:os.close(f);pipe_closes+=1
            except OSError:r["cleanupError"]=True
        for f in list(owned.values()):
            try:os.close(f);closed+=1
            except OSError:r["cleanupError"]=True
        if temp is not None:
            try:temp.cleanup();r["temporaryDirectoryRetired"]=not root.exists()
            except OSError:r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and closed==3 and pipe_closes==8 and reaped==4 and r["temporaryDirectoryRetired"]
    r.update(observedPlan=observed_plan,observedQueries=QUERIES,observedChildRows=child_rows,observedParentRows=parent_rows,
        setCalls=sets,unlockCalls=unlocks,independentCloseCalls=independent_closes,phases=len(child_rows),childQueries=child_queries,
        parentQueries=parent_queries,conflicts=conflicts,ownedPidChecks=pid_checks,childrenReaped=reaped,fullReadbacks=readbacks,
        comparedBytes=compared,closedFileDescriptors=closed,parentPipeCloses=pipe_closes,fileDigest=digest(data()))
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_posix_record_locks_oracle_pass",hostPosixRecordLocksVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostPosixRecordLocksVerified"] else 1)
    else:sys.exit(2)
