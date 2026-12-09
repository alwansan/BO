#!/usr/bin/env python3
"""Positive sequential process-shared unnamed POSIX semaphore operations."""
import ctypes as C
import hashlib
import json
import mmap
import os
import platform
import sys
from pathlib import Path

INITIAL=[2,1]
PLAN=[["p",[[0,"w"],[1,"s"]]],["c",[[0,"w"],[1,"w"],[1,"s"]]],["p",[[0,"s"],[0,"s"],[1,"w"]]],["c",[[0,"w"],[1,"w"],[0,"s"]]],["p",[[1,"s"]]],["c",[[0,"w"],[1,"w"]]]]
GUARD_OFFSET=256
GUARD=bytes((31*i+17)%251+1 for i in range(128))
class Blocked(Exception):pass
def need(ok,reason):
    if not ok:raise Blocked(reason)
def reference():
    state=INITIAL.copy();rows=[];parent=[state.copy()];children=[];ops=waits=posts=0
    for actor,actions in PLAN:
        phase=[state.copy()]
        for slot,op in actions:
            need(slot in (0,1) and op in ("w","s"),"valid_action")
            if op=="w":
                need(state[slot]>0,"positive_wait");state[slot]-=1;waits+=1
            else:state[slot]+=1;posts+=1
            ops+=1;phase.append(state.copy())
        rows.append(phase);parent.append(state.copy())
        if actor=="c":children.append(phase)
    return dict(expectedPlan=PLAN,expectedInitial=INITIAL,expectedPhaseRows=rows,expectedParentRows=parent,
        expectedChildRows=children,expectedFinal=state,expectedPhases=6,expectedChildrenReaped=3,
        expectedInitCalls=2,expectedDestroyCalls=2,expectedOperations=ops,expectedWaitCalls=waits,expectedPostCalls=posts,
        expectedParentValueReads=32,expectedChildValueReads=22,expectedGuardReadbacks=10,expectedGuardComparedBytes=1280,
        expectedGuardDigest=hashlib.sha256(GUARD).hexdigest(),expectedParentPipeCloses=6)
def self_test():
    r=reference()
    need(r["expectedPhaseRows"]==[[[2,1],[1,1],[1,2]],[[1,2],[0,2],[0,1],[0,2]],[[0,2],[1,2],[2,2],[2,1]],[[2,1],[1,1],[1,0],[2,0]],[[2,0],[2,1]],[[2,1],[1,1],[1,0]]],"exact_phase_rows")
    need(r["expectedParentRows"]==[[2,1],[1,2],[0,2],[2,1],[2,0],[2,1],[1,0]],"boundary_rows")
    need(r["expectedChildRows"]==[r["expectedPhaseRows"][i] for i in (1,3,5)],"child_rows")
    need(r["expectedFinal"]==[1,0],"final_values")
    need(r["expectedOperations"]==14 and r["expectedWaitCalls"]==8 and r["expectedPostCalls"]==6,"operation_counts")
    need(r["expectedParentValueReads"]==2*(1+6+3+4+2) and r["expectedChildValueReads"]==2*(4+4+3),"value_counts")
    need(r["expectedChildrenReaped"]==3 and r["expectedPhases"]==6,"child_counts")
    need(r["expectedGuardReadbacks"]==10 and r["expectedGuardComparedBytes"]==1280,"guard_counts")
    need(len(GUARD)==128 and len(r["expectedGuardDigest"])==64,"guard_digest")
    need(r["expectedInitCalls"]==r["expectedDestroyCalls"]==2,"lifecycle_counts")
    need(r["expectedParentPipeCloses"]==6,"pipe_counts")
    need(all(min(row)>=0 for phase in r["expectedPhaseRows"] for row in phase),"nonnegative_counts")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostProcessSemaphoresExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_process_semaphores",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostProcessSemaphoresVerified=False,androidProcessSemaphoresExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,blockingWaitTested=False,timingPerformanceVerified=False,
        rawAddressesRetained=False,rawDescriptorsRetained=False,rawPidsRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,stage="admission",outcome="host_process_semaphores_blocked")
    mm=None;addresses=[];initialized=[];destroy=None;pipe=set();live=None
    phase_rows=[];parent_rows=[];child_rows=[];observed_plan=[]
    waits=posts=parent_reads=child_reads=guard_reads=guard_bytes=reaped=init_calls=destroy_calls=pipe_closes=0
    mapping_retired=False
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"] and platform.libc_ver()[0]=="glibc","host_scope")
        need(C.sizeof(C.c_void_p)==8 and C.sizeof(C.c_long)==8 and mmap.PAGESIZE>=4096,"abi_scope")
        libc=C.CDLL(None,use_errno=True)
        def bind(name,args):
            f=getattr(libc,name);f.argtypes=args;f.restype=C.c_int;return f
        init=bind("sem_init",[C.c_void_p,C.c_int,C.c_uint])
        wait=bind("sem_trywait",[C.c_void_p]);post=bind("sem_post",[C.c_void_p])
        get=bind("sem_getvalue",[C.c_void_p,C.POINTER(C.c_int)])
        destroy=bind("sem_destroy",[C.c_void_p])
        def positive(v):
            if v!=0:raise OSError(C.get_errno(),"owned semaphore call")
        ref=reference();r["stage"]="owned_setup"
        mm=mmap.mmap(-1,mmap.PAGESIZE,flags=mmap.MAP_SHARED|mmap.MAP_ANONYMOUS,prot=mmap.PROT_READ|mmap.PROT_WRITE)
        base=C.addressof(C.c_char.from_buffer(mm))
        need(base%8==0,"aligned_storage")
        addresses=[base,base+128]
        mm[GUARD_OFFSET:GUARD_OFFSET+len(GUARD)]=GUARD
        for i,v in enumerate(INITIAL):
            positive(init(addresses[i],1,v));initialized.append(i);init_calls+=1
        def values():
            out=[]
            for addr in addresses:
                v=C.c_int(-1);positive(get(addr,C.byref(v)));need(v.value>=0,"nonnegative_value");out.append(v.value)
            return out
        def guard():
            need(mm[GUARD_OFFSET:GUARD_OFFSET+len(GUARD)]==GUARD,"unchanged_guard")
        def parent_values():
            nonlocal parent_reads
            v=values();parent_reads+=2;return v
        def parent_guard():
            nonlocal guard_reads,guard_bytes
            guard();guard_reads+=1;guard_bytes+=len(GUARD)
        def operate(slot,op):
            positive(wait(addresses[slot]) if op=="w" else post(addresses[slot]))
        def close_pipe(f):
            nonlocal pipe_closes
            os.close(f);pipe.remove(f);pipe_closes+=1
        def child_phase(actions,wanted):
            nonlocal live,reaped
            rd,wr=os.pipe2(os.O_CLOEXEC);pipe.update((rd,wr));pid=os.fork()
            if pid==0:
                try:
                    os.close(rd);rows=[values()];need(rows[0]==wanted[0],"child_initial")
                    for j,(slot,op) in enumerate(actions):
                        operate(slot,op);rows.append(values());need(rows[-1]==wanted[j+1],"child_exact_value")
                    guard()
                    out=json.dumps(rows,separators=(",",":")).encode()
                    need(len(out)<512 and os.write(wr,out)==len(out),"child_report")
                    os.close(wr);os._exit(0)
                except BaseException:os._exit(23)
            live=pid;close_pipe(wr)
            got,status=os.waitpid(pid,0);live=None
            need(got==pid and os.WIFEXITED(status) and os.WEXITSTATUS(status)==0,"exact_owned_reap");reaped+=1
            out=os.read(rd,512);need(bool(out) and len(out)<512 and os.read(rd,1)==b"","exact_child_report")
            close_pipe(rd);return json.loads(out)
        parent_rows.append(parent_values());need(parent_rows[0]==INITIAL,"initial_values");parent_guard()
        for i,(actor,actions) in enumerate(PLAN):
            r["stage"]="phase_"+str(i);wanted=ref["expectedPhaseRows"][i]
            if actor=="p":
                rows=[parent_values()];need(rows[0]==wanted[0],"parent_initial")
                for j,(slot,op) in enumerate(actions):
                    operate(slot,op);rows.append(parent_values());need(rows[-1]==wanted[j+1],"parent_exact_value")
            else:
                rows=child_phase(actions,wanted);need(rows==wanted,"exact_child_rows")
                child_rows.append(rows);child_reads+=2*len(rows);guard_reads+=1;guard_bytes+=len(GUARD)
            need(rows==wanted,"exact_phase");phase_rows.append(rows)
            for slot,op in actions:waits+=int(op=="w");posts+=int(op=="s")
            observed_plan.append([actor,actions]);parent_rows.append(parent_values())
            need(parent_rows[-1]==wanted[-1],"parent_observes_final");parent_guard()
        need(phase_rows==ref["expectedPhaseRows"] and parent_rows==ref["expectedParentRows"] and child_rows==ref["expectedChildRows"],"exact_observations")
        need([waits,posts,parent_reads,child_reads,guard_reads,guard_bytes,reaped,init_calls,pipe_closes]==[8,6,32,22,10,1280,3,2,6],"exact_accounting")
        r.update(exactCounterTransitionsVerified=True,crossProcessVisibilityVerified=True,semaphoreIsolationVerified=True,
            positiveTrywaitAndPostVerified=True,guardPreservedVerified=True,allChildrenReapedVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:r["failureCategory"]=str(ex)
    except (OSError,AttributeError,ValueError) as ex:r.update(failureCategory="owned_semaphore_api_error",errno=getattr(ex,"errno",None))
    finally:
        if live is not None:
            try:os.waitpid(live,0)
            except OSError:r["cleanupError"]=True
        for f in list(pipe):
            try:os.close(f);pipe_closes+=1
            except OSError:r["cleanupError"]=True
        for i in reversed(initialized):
            if destroy(addresses[i])==0:destroy_calls+=1
            else:r["cleanupError"]=True
        if mm is not None:
            try:mm.close();mapping_retired=mm.closed
            except (OSError,BufferError):r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and destroy_calls==2 and mapping_retired and reaped==3 and pipe_closes==6
    r.update(observedPlan=observed_plan,observedInitial=parent_rows[0] if parent_rows else [],observedPhaseRows=phase_rows,
        observedParentRows=parent_rows,observedChildRows=child_rows,observedFinal=parent_rows[-1] if parent_rows else [],
        phases=len(phase_rows),childrenReaped=reaped,initCalls=init_calls,destroyCalls=destroy_calls,operations=waits+posts,
        waitCalls=waits,postCalls=posts,parentValueReads=parent_reads,childValueReads=child_reads,guardReadbacks=guard_reads,
        guardComparedBytes=guard_bytes,guardDigest=hashlib.sha256(GUARD).hexdigest(),parentPipeCloses=pipe_closes,mappingRetired=mapping_retired)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_process_semaphores_oracle_pass",hostProcessSemaphoresVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostProcessSemaphoresVerified"] else 1)
    else:sys.exit(2)
