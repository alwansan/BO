#!/usr/bin/env python3
"""Positive sequential pthread_once calls across owned threads."""
import ctypes as C
import hashlib
import json
import os
import platform
import sys
import threading
from pathlib import Path

SIZE=96
PLAN=[["m",[[0,"once"],[0,"write",7,19,41],[0,"once"]]],["t",[[1,"once"],[0,"once"],[1,"write",13,23,67],[1,"once"]]],["m",[[1,"once"],[0,"write",71,17,89],[0,"once"]]],["t",[[0,"once"],[1,"once"],[1,"write",63,29,113],[1,"once"]]],["t",[[1,"once"],[0,"once"]]]]
SEEDS=[17,97]
GUARD=bytes((53+31*i)%251+1 for i in range(64))
class Blocked(Exception):pass
def need(ok,reason):
    if not ok:raise Blocked(reason)
def data(seed,n):return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b):return hashlib.sha256(b).hexdigest()
def reference():
    images=[bytearray(SIZE),bytearray(SIZE)];counts=[0,0];rows=[];callbacks=[];writes=[]
    calls=0;step=0;threads=0
    for phase,(actor,ops) in enumerate(PLAN):
        threads+=int(actor=="t")
        for op in ops:
            slot,kind=op[:2]
            if kind=="once":
                calls+=1
                if counts[slot]==0:
                    counts[slot]+=1;images[slot][:]=data(SEEDS[slot],SIZE);callbacks.append([slot,phase,step,actor])
            else:
                off,n,seed=op[2:];need(counts[slot]==1 and 0<=off<off+n<=SIZE,"valid_write")
                images[slot][off:off+n]=data(seed,n);writes.append([step,slot,off,n,seed])
            rows.append([step,phase,actor,counts.copy(),[sha(x) for x in images]])
            step+=1
    return dict(expectedPlan=PLAN,expectedRows=rows,expectedCallbacks=callbacks,expectedWrites=writes,
        expectedPhases=len(PLAN),expectedOnceCalls=calls,expectedCallbackCalls=sum(counts),expectedThreadsJoined=threads,
        expectedSteps=step,expectedImageViews=2*step,expectedComparedBytes=2*SIZE*step,expectedGuardReadbacks=step,
        expectedGuardComparedBytes=len(GUARD)*step,expectedWrittenBytes=sum(x[3] for x in writes),
        expectedThreadIdentityChecks=len(PLAN),expectedCallbackIdentityChecks=sum(counts),expectedFinalCounts=counts,
        expectedGuardDigest=sha(GUARD))
def self_test():
    r=reference();rows=r["expectedRows"]
    need(r["expectedOnceCalls"]==12 and r["expectedCallbackCalls"]==2,"once_counts")
    need(r["expectedCallbacks"]==[[0,0,0,"m"],[1,1,3,"t"]],"callback_actor")
    need(r["expectedPhases"]==5 and r["expectedThreadsJoined"]==3,"thread_counts")
    need(r["expectedSteps"]==16 and len(rows)==16,"step_count")
    need(r["expectedFinalCounts"]==[1,1] and all(max(x[3])<=1 for x in rows),"once_per_control")
    need(rows[0][4][1]==sha(bytes(SIZE)) and rows[1][4][1]==rows[0][4][1],"independent_control")
    need(rows[1][4]==rows[2][4] and rows[5][4]==rows[6][4],"preserve_after_once")
    need(rows[13][4]==rows[14][4]==rows[15][4],"final_no_reinitialization")
    need(r["expectedImageViews"]==32 and r["expectedComparedBytes"]==3072,"payload_counts")
    need(r["expectedGuardReadbacks"]==16 and r["expectedGuardComparedBytes"]==1024,"guard_counts")
    need(r["expectedWrittenBytes"]==88 and len(r["expectedWrites"])==4,"write_counts")
    need(r["expectedThreadIdentityChecks"]==5 and r["expectedCallbackIdentityChecks"]==2,"identity_counts")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostPthreadOnceExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_pthread_once",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostPthreadOnceVerified=False,androidPthreadOnceExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentOnceTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,callbackCancellationTested=False,
        rawAddressesRetained=False,rawThreadIdsRetained=False,rawPayloadRetained=False,cleanupError=False,
        allOwnedObjectsRetired=False,stage="admission",outcome="host_pthread_once_blocked")
    controls=[];callbacks=[];events=[];rows=[];written=[];observed=[];counts=[0,0]
    calls=joined=identity_checks=callback_identity_checks=0
    current=None;thread=None;error=None;phase_count=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"] and platform.libc_ver()[0]=="glibc","host_scope")
        need(C.sizeof(C.c_int)==4 and C.sizeof(C.c_long)==8 and C.sizeof(C.c_void_p)==8,"abi_scope")
        # glibc x86_64 pthread_once_t is int, PTHREAD_ONCE_INIT is 0.
        controls=[C.c_int(0),C.c_int(0)]
        need(all(C.addressof(x)%C.alignment(C.c_int)==0 for x in controls),"control_alignment")
        libc=C.CDLL(None);Callback=C.CFUNCTYPE(None)
        once=libc.pthread_once;once.argtypes=[C.POINTER(C.c_int),Callback];once.restype=C.c_int
        ref=reference();r["stage"]="owned_setup"
        images=[bytearray(SIZE),bytearray(SIZE)];expected=[bytearray(SIZE),bytearray(SIZE)]
        expected_counts=[0,0];guard=bytearray(GUARD);main_tid=threading.get_native_id()
        def make_callback(slot):
            @Callback
            def init():
                nonlocal error,callback_identity_checks
                try:
                    need(current is not None and current[0]==slot and threading.get_native_id()==current[4],"callback_thread")
                    need(counts[slot]==0,"single_callback")
                    counts[slot]+=1;images[slot][:]=data(SEEDS[slot],SIZE)
                    events.append([slot,current[1],current[2],current[3]]);callback_identity_checks+=1
                except BaseException:error="callback_failure"
            return init
        callbacks=[make_callback(0),make_callback(1)]
        def batch(phase,actor,ops):
            nonlocal current,calls,identity_checks,error
            try:
                tid=threading.get_native_id()
                need((tid==main_tid)==(actor=="m"),"thread_role")
                for op in ops:
                    step=len(rows);slot,kind=op[:2]
                    if kind=="once":
                        current=(slot,phase,step,actor,tid)
                        rv=once(C.byref(controls[slot]),callbacks[slot]);current=None
                        need(rv==0 and error is None,"positive_once")
                        calls+=1
                        if expected_counts[slot]==0:
                            expected_counts[slot]=1;expected[slot][:]=data(SEEDS[slot],SIZE)
                    else:
                        off,n,seed=op[2:];need(counts[slot]==1 and 0<=off<off+n<=SIZE,"initialized_write")
                        payload=data(seed,n);images[slot][off:off+n]=payload;expected[slot][off:off+n]=payload
                        written.append([step,slot,off,n,seed])
                    need(counts==expected_counts and images==expected and guard==GUARD,"exact_images_counts_guard")
                    row=[step,phase,actor,counts.copy(),[sha(x) for x in images]]
                    need(row==ref["expectedRows"][step],"exact_reference_row");rows.append(row)
                need(threading.get_native_id()==tid,"stable_thread")
                identity_checks+=1
            except BaseException:
                current=None;error="owned_batch_failure"
        for phase,(actor,ops) in enumerate(PLAN):
            r["stage"]="phase_"+str(phase)
            if actor=="m":batch(phase,actor,ops)
            else:
                thread=threading.Thread(target=batch,args=(phase,actor,ops));thread.start();thread.join()
                need(not thread.is_alive(),"owned_join");joined+=1;thread=None
            need(error is None,"batch_success")
            observed.append([actor,ops]);phase_count+=1
        need(rows==ref["expectedRows"] and events==ref["expectedCallbacks"] and written==ref["expectedWrites"] and observed==PLAN,"exact_observation")
        need([calls,joined,identity_checks,callback_identity_checks,phase_count]==[12,3,5,2,5],"exact_accounting")
        r.update(independentControlsVerified=True,exactOnceCountsVerified=True,callbackThreadIdentityVerified=True,
            crossThreadVisibilityVerified=True,modifiedImagesPreservedVerified=True,guardPreservedVerified=True,allWorkersJoinedVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:r["failureCategory"]=str(ex)
    except (OSError,AttributeError,ValueError,RuntimeError) as ex:r.update(failureCategory="owned_pthread_once_api_error",errno=getattr(ex,"errno",None))
    finally:
        if thread is not None and thread.is_alive():
            thread.join();r["cleanupError"]=True
        # pthread_once_t has no destroy operation; drop owned references after joins.
        callbacks.clear();controls.clear()
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and joined==3 and thread is None and current is None
    r.update(observedPlan=observed,observedRows=rows,observedCallbacks=events,observedWrites=written,
        phases=phase_count,onceCalls=calls,callbackCalls=len(events),threadsJoined=joined,steps=len(rows),
        imageViews=2*len(rows),comparedBytes=2*SIZE*len(rows),guardReadbacks=len(rows),guardComparedBytes=len(GUARD)*len(rows),
        writtenBytes=sum(x[3] for x in written),threadIdentityChecks=identity_checks,callbackIdentityChecks=callback_identity_checks,
        finalCounts=counts,guardDigest=sha(GUARD))
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_pthread_once_oracle_pass",hostPthreadOnceVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostPthreadOnceVerified"] else 1)
    else:sys.exit(2)
