#!/usr/bin/env python3
"""Positive posix_fadvise on an owned regular file; no cache-effect claim."""
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

SIZE=173
# Slot 0 and duplicate 1 share an open description; slot 2 is independent.
ADVICE=[[0,"NORMAL",0,0],[1,"SEQUENTIAL",13,71],[2,"RANDOM",29,97],
        [0,"WILLNEED",0,173],[2,"DONTNEED",17,83],[1,"NOREUSE",89,0]]
PATCH=[2,71,37,53]
ACTIONS=[["snap",0],["advice",0],["snap",1],["advice",1],["snap",2],
         ["advice",2],["snap",3],["patch",0],["snap",4],["advice",3],
         ["snap",5],["advice",4],["snap",6],["advice",5],["snap",7]]
class Blocked(Exception): pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()

def reference():
    image=bytearray(data(17,SIZE));rows=[];calls=[]
    for kind,i in ACTIONS:
        if kind=="snap":
            need(i==len(rows),"snapshot_order")
            rows.append([len(image),[13,13,89],sha(image)])
        elif kind=="advice":
            slot,name,off,n=ADVICE[i]
            need(0<=off<len(image) and 0<=n<=len(image)-off,"bounded_range")
            calls.append([slot,name,off,n])
        else:
            need(kind=="patch" and i==0,"patch_order")
            _,off,n,seed=PATCH
            image[off:off+n]=data(seed,n)
    return dict(expectedActions=ACTIONS,expectedAdvice=calls,expectedPatch=PATCH,
        expectedSnapshots=rows,expectedAdviceCalls=6,expectedZeroLengthCalls=2,
        expectedPositiveLengthCalls=4,expectedPatchCalls=1,expectedPatchBytes=37,
        expectedFullReadbacks=24,expectedComparedBytes=3*SIZE*len(rows),
        expectedClosedDescriptors=3)

def self_test():
    r=reference();rows=r["expectedSnapshots"]
    need(len(ACTIONS)==15 and len(rows)==8,"action_count")
    need([x[1] for x in ADVICE]==["NORMAL","SEQUENTIAL","RANDOM","WILLNEED","DONTNEED","NOREUSE"],"advice_names")
    need(len({x[1] for x in ADVICE})==6,"distinct_advice")
    need([x[0] for x in ADVICE]==[0,1,2,0,2,1],"descriptor_slots")
    need([x[3] for x in ADVICE]==[0,71,97,173,83,0],"range_lengths")
    need(all(x[2]+x[3]<=SIZE for x in ADVICE),"valid_ranges")
    need(all(x[0]==SIZE and x[1]==[13,13,89] for x in rows),"unchanged_size_offsets")
    need(len({x[2] for x in rows[:4]})==len({x[2] for x in rows[4:]})==1 and rows[3][2]!=rows[4][2],"patch_only_mutation")
    need(r["expectedAdviceCalls"]==6 and r["expectedZeroLengthCalls"]==2 and r["expectedPositiveLengthCalls"]==4,"advice_counts")
    need(r["expectedFullReadbacks"]==24 and r["expectedComparedBytes"]==4152,"readback_totals")
    need(r["expectedPatchCalls"]==1 and r["expectedPatchBytes"]==37,"patch_totals")
    need(r["expectedClosedDescriptors"]==3,"retirement")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostFileAdviceExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_file_advice",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostFileAdviceVerified=False,androidFileAdviceExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,cacheEvictionVerified=False,readAheadVerified=False,cacheResidencyMeasured=False,
        physicalStorageMeasured=False,systemWideCacheChangeAttempted=False,concurrentMutationTested=False,
        deniedOperationsTested=False,timingPerformanceVerified=False,rawPathsRetained=False,rawDescriptorsRetained=False,
        rawInodesRetained=False,rawPayloadRetained=False,cleanupError=False,allOwnedObjectsRetired=False,
        temporaryDirectoryRetired=False,closedDescriptors=0,stage="admission",outcome="host_file_advice_blocked")
    fds=[];temp=None;rows=[];actions=[];calls=[];patch=None
    zero=positive=patchCalls=patchBytes=readbacks=compared=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(hasattr(os,"posix_fadvise") and hasattr(os,"pread") and hasattr(os,"pwrite"),"required_apis")
        names=[x[1] for x in ADVICE]
        need(all(hasattr(os,"POSIX_FADV_"+name) for name in names),"advice_constants")
        constants={name:getattr(os,"POSIX_FADV_"+name) for name in names}
        need(len(set(constants.values()))==6,"distinct_constants")
        ref=reference();image=bytearray(data(17,SIZE));r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-owned-file-advice-")
        path=os.path.join(temp.name,"fixture")
        fds.append(os.open(path,os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_CLOEXEC,0o600))
        need(os.write(fds[0],image)==SIZE,"initial_write")
        fds.append(os.dup(fds[0]))
        fds.append(os.open(path,os.O_RDWR|os.O_CLOEXEC))
        need(len(set(fds))==3 and os.lseek(fds[0],13,os.SEEK_SET)==13 and os.lseek(fds[2],89,os.SEEK_SET)==89,"initial_offsets")
        st=os.fstat(fds[0]);identity=(st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)
        need(stat.S_ISREG(st.st_mode),"regular_file")
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        def check():
            for fd in fds:
                st=os.fstat(fd)
                need((st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)==identity and st.st_size==SIZE and st.st_nlink==1,"owned_identity")
            need([os.lseek(fd,0,os.SEEK_CUR) for fd in fds]==[13,13,89],"unchanged_offsets")
            need([fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]==flags and all(not os.get_inheritable(fd) for fd in fds),"unchanged_flags")
        for kind,i in ACTIONS:
            r["stage"]=kind+"_"+str(i);check()
            if kind=="snap":
                digests=[]
                for fd in fds:
                    got=os.pread(fd,SIZE+1,0)
                    need(got==image,"full_image_and_eof")
                    digests.append(sha(got));readbacks+=1;compared+=len(got)
                need(len(set(digests))==1,"all_views_agree")
                row=[SIZE,[13,13,89],digests[0]]
                need(row==ref["expectedSnapshots"][i],"exact_snapshot");rows.append(row)
            elif kind=="advice":
                slot,name,off,n=ADVICE[i]
                need(0<=slot<3 and 0<=off<SIZE and 0<=n<=SIZE-off,"positive_advice_range")
                os.posix_fadvise(fds[slot],off,n,constants[name])
                calls.append([slot,name,off,n])
                if n==0: zero+=1
                else: positive+=1
            else:
                need(kind=="patch" and i==0,"patch_order")
                slot,off,n,seed=PATCH
                need(0<=off and off+n<=SIZE,"bounded_patch")
                payload=data(seed,n);need(os.pwrite(fds[slot],payload,off)==n,"exact_patch")
                image[off:off+n]=payload;patch=list(PATCH);patchCalls+=1;patchBytes+=n
            check();actions.append([kind,i])
        need(actions==ACTIONS and calls==ADVICE and patch==PATCH and rows==ref["expectedSnapshots"],"complete_observation")
        need([zero,positive,patchCalls,patchBytes,readbacks,compared]==[2,4,1,37,24,4152],"exact_accounting")
        r.update(allSixAdviceCallsSucceeded=True,boundedAndThroughEofRangesVerified=True,
            exactContentReadbacksVerified=True,adviceNonmutationVerified=True,
            positionedPatchVisibleVerified=True,unchangedIdentityOffsetsFlagsVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_file_advice_os_error",errno=ex.errno)
    finally:
        for fd in reversed(fds):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=True
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and r["temporaryDirectoryRetired"] and r["closedDescriptors"]==3
    r.update(observedActions=actions,observedAdvice=calls,observedPatch=patch,
        observedSnapshots=rows,adviceCalls=len(calls),zeroLengthCalls=zero,positiveLengthCalls=positive,
        patchCalls=patchCalls,patchBytes=patchBytes,fullReadbacks=readbacks,comparedBytes=compared)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_file_advice_oracle_pass",hostFileAdviceVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostFileAdviceVerified"] else 1)
    else: sys.exit(2)
