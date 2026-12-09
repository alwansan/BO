#!/usr/bin/env python3
"""Positive process-shared pthread rwlock: overlapping readers, sequential writers."""
import ctypes as C
import hashlib
import json
import mmap
import os
import platform
import sys
from pathlib import Path

PLAN=[["p","R","acquire"],["p","R","read"],["c","R","acquire"],["c","R","read"],["c","R","release"],["p","R","read"],["p","R","release"],["c","W","acquire"],["c","W","write",11,37,41],["c","W","read"],["c","W","release"],["p","R","acquire"],["p","R","read"],["p","R","release"],["p","W","acquire"],["p","W","write",73,31,67],["p","W","read"],["p","W","release"],["c","R","acquire"],["c","R","read"],["c","R","release"]]
SIZE=128
PAYLOAD_OFFSET=256
GUARD_OFFSET=512
GUARD=bytes((89+31*i)%251+1 for i in range(64))
class Blocked(Exception):pass
def need(ok,reason):
    if not ok:raise Blocked(reason)
def data(seed,n):return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b):return hashlib.sha256(b).hexdigest()
def reference():
    image=bytearray(data(17,SIZE));held={};rows=[];reads=[];writes=[]
    acq=rel=ra=wa=maxread=0
    for i,step in enumerate(PLAN):
        actor,mode,op=step[:3]
        if op=="acquire":
            need(actor not in held and "W" not in held.values() and (mode=="R" or not held),"positive_lock_plan")
            held[actor]=mode;acq+=1;ra+=int(mode=="R");wa+=int(mode=="W")
            maxread=max(maxread,list(held.values()).count("R"))
        else:
            need(held.get(actor)==mode,"held_lock")
            if op=="release":del held[actor];rel+=1
            elif op=="read":reads.append([i,actor,mode,sha(image)])
            else:
                off,n,seed=step[3:];need(mode=="W" and 0<=off<off+n<=SIZE,"valid_write")
                image[off:off+n]=data(seed,n);writes.append([i,actor,off,n,seed])
        rows.append([held.get("p","-"),held.get("c","-")])
    need(not held,"all_released")
    return dict(expectedPlan=PLAN,expectedHeldRows=rows,expectedReadRows=reads,expectedWrites=writes,
        expectedAcquireCalls=acq,expectedReleaseCalls=rel,expectedReadAcquires=ra,expectedWriteAcquires=wa,
        expectedMaxReaders=maxread,expectedReadbacks=len(reads),expectedComparedBytes=SIZE*len(reads),
        expectedGuardComparedBytes=len(GUARD)*len(reads),expectedWrittenBytes=sum(x[3] for x in writes),
        expectedChildrenReaped=3,expectedParentPipeCloses=6,expectedAttributeInitCalls=1,expectedAttributeDestroyCalls=1,
        expectedLockInitCalls=1,expectedLockDestroyCalls=1,expectedGuardDigest=sha(GUARD))
def self_test():
    r=reference();reads=r["expectedReadRows"]
    need(r["expectedAcquireCalls"]==r["expectedReleaseCalls"]==6,"balanced_locks")
    need(r["expectedReadAcquires"]==4 and r["expectedWriteAcquires"]==2,"lock_modes")
    need(r["expectedMaxReaders"]==2 and r["expectedHeldRows"][2:4]==[["R","R"],["R","R"]],"overlap")
    need(r["expectedHeldRows"][-1]==["-","-"],"final_release")
    need([x[0] for x in reads]==[1,3,5,9,12,16,19],"read_steps")
    need(reads[0][3]==reads[1][3]==reads[2][3] and reads[3][3]==reads[4][3] and reads[5][3]==reads[6][3],"visibility")
    need(len({x[3] for x in reads})==3,"distinct_images")
    need(r["expectedReadbacks"]==7 and r["expectedComparedBytes"]==896 and r["expectedGuardComparedBytes"]==448,"byte_counts")
    need(r["expectedWrittenBytes"]==68 and len(r["expectedWrites"])==2,"write_counts")
    need(r["expectedChildrenReaped"]==3 and r["expectedParentPipeCloses"]==6,"process_counts")
    need(r["expectedAttributeInitCalls"]==r["expectedAttributeDestroyCalls"]==r["expectedLockInitCalls"]==r["expectedLockDestroyCalls"]==1,"lifecycle")
    need(len(GUARD)==64 and len(r["expectedGuardDigest"])==64,"guard")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostProcessRwlockExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_process_rwlock",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostProcessRwlockVerified=False,androidProcessRwlockExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        deniedOperationsTested=False,blockingLockTested=False,concurrentWritesTested=False,timingPerformanceVerified=False,
        rawAddressesRetained=False,rawPidsRetained=False,rawDescriptorsRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,stage="admission",outcome="host_process_rwlock_blocked")
    mm=None;attr=None;attr_live=False;lock_live=False;held=None;live=None;pipe=set()
    attr_destroy=None;lock_destroy=None;unlock=None;addr=None
    observed=[];read_rows=[];held_rows=[];written=[];model={};reaped=pipe_closes=attr_init_calls=attr_destroy_calls=lock_init_calls=lock_destroy_calls=0
    mapping_retired=False;pshared_verified=False
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"] and platform.libc_ver()[0]=="glibc","host_scope")
        need(C.sizeof(C.c_void_p)==8 and C.sizeof(C.c_long)==8 and mmap.PAGESIZE>=4096,"abi_scope")
        libc=C.CDLL(None)
        def bind(name,args):
            f=getattr(libc,name);f.argtypes=args;f.restype=C.c_int;return f
        attr_init=bind("pthread_rwlockattr_init",[C.c_void_p]);attr_destroy=bind("pthread_rwlockattr_destroy",[C.c_void_p])
        attr_set=bind("pthread_rwlockattr_setpshared",[C.c_void_p,C.c_int])
        attr_get=bind("pthread_rwlockattr_getpshared",[C.c_void_p,C.POINTER(C.c_int)])
        lock_init=bind("pthread_rwlock_init",[C.c_void_p,C.c_void_p]);lock_destroy=bind("pthread_rwlock_destroy",[C.c_void_p])
        rdlock=bind("pthread_rwlock_tryrdlock",[C.c_void_p]);wrlock=bind("pthread_rwlock_trywrlock",[C.c_void_p])
        unlock=bind("pthread_rwlock_unlock",[C.c_void_p])
        def positive(v):
            if v!=0:raise OSError(v,"owned rwlock call")
        ref=reference();r["stage"]="owned_setup"
        # Oversized aligned opaque storage for the admitted glibc x86_64 ABI.
        attr=(C.c_long*16)();attr_addr=C.addressof(attr)
        mm=mmap.mmap(-1,mmap.PAGESIZE,flags=mmap.MAP_SHARED|mmap.MAP_ANONYMOUS,prot=mmap.PROT_READ|mmap.PROT_WRITE)
        addr=C.addressof(C.c_char.from_buffer(mm));need(addr%8==0 and attr_addr%8==0,"alignment")
        positive(attr_init(attr_addr));attr_live=True;attr_init_calls+=1
        positive(attr_set(attr_addr,1));v=C.c_int(-1);positive(attr_get(attr_addr,C.byref(v)));need(v.value==1,"process_shared_attribute")
        pshared_verified=True
        positive(lock_init(addr,attr_addr));lock_live=True;lock_init_calls+=1
        positive(attr_destroy(attr_addr));attr_live=False;attr_destroy_calls+=1
        mm[PAYLOAD_OFFSET:PAYLOAD_OFFSET+SIZE]=data(17,SIZE)
        mm[GUARD_OFFSET:GUARD_OFFSET+len(GUARD)]=GUARD
        wanted={x[0]:x for x in ref["expectedReadRows"]}
        images={};image=bytearray(data(17,SIZE))
        for i,step in enumerate(PLAN):
            if step[2]=="write":
                off,n,seed=step[3:];image[off:off+n]=data(seed,n)
            if step[2]=="read":images[i]=bytes(image)
        def local_step(i,actor):
            nonlocal held
            step=PLAN[i];a,mode,op=step[:3];need(a==actor,"actor")
            row=None
            if op=="acquire":
                need(held is None,"not_held");positive(rdlock(addr) if mode=="R" else wrlock(addr));held=mode
            else:
                need(held==mode,"local_lock")
                if op=="release":positive(unlock(addr));held=None
                elif op=="write":
                    off,n,seed=step[3:];mm[PAYLOAD_OFFSET+off:PAYLOAD_OFFSET+off+n]=data(seed,n)
                else:
                    actual=mm[PAYLOAD_OFFSET:PAYLOAD_OFFSET+SIZE]
                    need(actual==images[i] and mm[GUARD_OFFSET:GUARD_OFFSET+len(GUARD)]==GUARD,"exact_image_guard")
                    row=[i,actor,mode,sha(actual)];need(row==wanted[i],"exact_digest")
            return [i,held or "-",row]
        def close_pipe(fd):
            nonlocal pipe_closes
            os.close(fd);pipe.remove(fd);pipe_closes+=1
        def child_batch(indices):
            nonlocal held,live,reaped
            rd,wr=os.pipe2(os.O_CLOEXEC);pipe.update((rd,wr));pid=os.fork()
            if pid==0:
                try:
                    os.close(rd);held=None
                    results=[local_step(i,"c") for i in indices];need(held is None,"child_released")
                    payload=json.dumps(results,separators=(",",":")).encode()
                    need(len(payload)<512 and os.write(wr,payload)==len(payload),"child_report")
                    os.close(wr);os._exit(0)
                except BaseException:
                    if held is not None:unlock(addr)
                    os._exit(23)
            live=pid;close_pipe(wr);got,status=os.waitpid(pid,0);live=None
            need(got==pid and os.WIFEXITED(status) and os.WEXITSTATUS(status)==0,"exact_owned_reap");reaped+=1
            payload=os.read(rd,512);need(bool(payload) and len(payload)<512 and os.read(rd,1)==b"","exact_child_report")
            close_pipe(rd);return json.loads(payload)
        def accept(result,i):
            need(isinstance(result,list) and len(result)==3 and result[0]==i,"step_report")
            step=PLAN[i];actor,mode,op=step[:3]
            if op=="acquire":model[actor]=mode
            elif op=="release":model.pop(actor)
            need(result[1]==model.get(actor,"-"),"local_state")
            row=[model.get("p","-"),model.get("c","-")];need(row==ref["expectedHeldRows"][i],"held_state")
            if op=="read":
                need(result[2]==wanted[i],"observed_read");read_rows.append(result[2])
            else:
                need(result[2] is None,"no_unexpected_read")
                if op=="write":written.append([i,actor,*step[3:]])
            observed.append(step);held_rows.append(row)
        i=0
        while i<len(PLAN):
            r["stage"]="step_"+str(i)
            if PLAN[i][0]=="p":accept(local_step(i,"p"),i);i+=1
            else:
                end=i
                while end<len(PLAN) and PLAN[end][0]=="c":end+=1
                batch=list(range(i,end));results=child_batch(batch);need(len(results)==len(batch),"child_step_count")
                for index,result in zip(batch,results):accept(result,index)
                i=end
        need(observed==PLAN and held_rows==ref["expectedHeldRows"] and read_rows==ref["expectedReadRows"] and written==ref["expectedWrites"],"exact_observations")
        need(held is None and not model and reaped==3 and pipe_closes==6,"exact_retirement")
        r.update(processSharedAttributeVerified=True,overlappingReadersVerified=True,sequentialWritersVerified=True,
            crossProcessVisibilityVerified=True,exactImagesVerified=True,guardPreservedVerified=True,balancedLocksVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:r["failureCategory"]=str(ex)
    except (OSError,AttributeError,ValueError) as ex:r.update(failureCategory="owned_rwlock_api_error",errno=getattr(ex,"errno",None))
    finally:
        if live is not None:
            try:os.waitpid(live,0)
            except OSError:r["cleanupError"]=True
        for fd in list(pipe):
            try:os.close(fd);pipe_closes+=1
            except OSError:r["cleanupError"]=True
        if held is not None and unlock is not None:
            if unlock(addr)!=0:r["cleanupError"]=True
            else:held=None
        if lock_live:
            if lock_destroy(addr)==0:lock_destroy_calls+=1;lock_live=False
            else:r["cleanupError"]=True
        if attr_live:
            if attr_destroy(C.addressof(attr))==0:attr_destroy_calls+=1;attr_live=False
            else:r["cleanupError"]=True
        if mm is not None:
            try:mm.close();mapping_retired=mm.closed
            except (OSError,BufferError):r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and not lock_live and not attr_live and held is None and mapping_retired and reaped==3 and pipe_closes==6 and lock_destroy_calls==1 and attr_destroy_calls==1
    r.update(observedPlan=observed,observedHeldRows=held_rows,observedReadRows=read_rows,observedWrites=written,
        acquireCalls=sum(x[2]=="acquire" for x in observed),releaseCalls=sum(x[2]=="release" for x in observed),
        readAcquires=sum(x[1:3]==["R","acquire"] for x in observed),writeAcquires=sum(x[1:3]==["W","acquire"] for x in observed),
        maxReaders=max((x.count("R") for x in held_rows),default=0),readbacks=len(read_rows),comparedBytes=SIZE*len(read_rows),
        guardComparedBytes=len(GUARD)*len(read_rows),writtenBytes=sum(x[3] for x in written),childrenReaped=reaped,parentPipeCloses=pipe_closes,
        attributeInitCalls=attr_init_calls,attributeDestroyCalls=attr_destroy_calls,lockInitCalls=lock_init_calls,lockDestroyCalls=lock_destroy_calls,
        guardDigest=sha(GUARD),mappingRetired=mapping_retired)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_process_rwlock_oracle_pass",hostProcessRwlockVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostProcessRwlockVerified"] else 1)
    else:sys.exit(2)
