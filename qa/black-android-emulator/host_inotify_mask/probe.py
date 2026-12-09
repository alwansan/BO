#!/usr/bin/env python3
"""Positive, sequential inotify mask addition and replacement on owned files."""
import ctypes
import errno
import fcntl
import hashlib
import json
import os
import platform
import stat
import struct
import sys
import tempfile
from pathlib import Path

ACCESS=0x1
CLOSE_NOWRITE=0x10
OPEN=0x20
IGNORED=0x8000
MASK_ADD=0x20000000
PLAN=[OPEN,ACCESS|MASK_ADD,CLOSE_NOWRITE|MASK_ADD,ACCESS,CLOSE_NOWRITE]
FILES=[(37,13),(53,71)]
ORDER=[OPEN,ACCESS,CLOSE_NOWRITE]
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(buf): return hashlib.sha256(buf).hexdigest()
def reference():
    active=0
    masks=[]
    rows=[]
    for change in PLAN:
        active=active|(change&~MASK_ADD) if change&MASK_ADD else change
        masks.append(active)
        rows.append([[0,v] for v in ORDER if active&v]+[[1,v] for v in ORDER if (OPEN|CLOSE_NOWRITE)&v])
    return dict(expectedPlan=PLAN,expectedEffectiveMasks=masks,expectedRows=rows,
        expectedFileRows=[[i,n,sha(data(seed,n))] for i,(n,seed) in enumerate(FILES)],
        expectedWatchCalls=6,expectedAdditiveUpdates=2,expectedReplacementUpdates=2,
        expectedWatchIdentityChecks=4,expectedPhases=5,expectedOpenReadCloseSequences=10,
        expectedEventCount=18,expectedQueueDrains=11,expectedComparedBytes=450,
        expectedRemovalCalls=2,expectedRemovalRows=[[0,IGNORED],[1,IGNORED]],
        expectedClosedDescriptors=13)
def self_test():
    r=reference()
    need(r["expectedEffectiveMasks"]==[32,33,49,1,16],"effective_masks")
    need(r["expectedRows"]==[[[0,32],[1,32],[1,16]],[[0,32],[0,1],[1,32],[1,16]],[[0,32],[0,1],[0,16],[1,32],[1,16]],[[0,1],[1,32],[1,16]],[[0,16],[1,32],[1,16]]],"ordered_events")
    need(sum(len(x) for x in r["expectedRows"])==18,"event_count")
    need(all([x for x in row if x[0]==1]==[[1,32],[1,16]] for row in r["expectedRows"]),"peer_isolation")
    need(sum(bool(v&MASK_ADD) for v in PLAN)==2,"additive_count")
    need(r["expectedReplacementUpdates"]==2 and r["expectedWatchCalls"]==6,"watch_count")
    need(r["expectedWatchIdentityChecks"]==4,"watch_identity_count")
    need(5*len(FILES)==r["expectedOpenReadCloseSequences"]==10,"sequence_count")
    need(5*sum(n for n,_ in FILES)==450,"payload_count")
    need(len({x[2] for x in r["expectedFileRows"]})==2,"distinct_payloads")
    need(r["expectedRemovalRows"]==[[0,32768],[1,32768]] and r["expectedRemovalCalls"]==2,"removal")
    need(r["expectedQueueDrains"]==11 and r["expectedClosedDescriptors"]==13,"retirement_counts")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostInotifyMaskExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_inotify_mask",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostInotifyMaskVerified=False,androidInotifyMaskExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,rawPathsRetained=False,
        rawWatchDescriptorsRetained=False,rawDescriptorsRetained=False,rawInodesRetained=False,rawPayloadRetained=False,
        cleanupError=False,temporaryDirectoryRetired=False,allOwnedObjectsRetired=False,stage="admission",outcome="host_inotify_mask_blocked")
    temp=None;root=None;fd=None;wds=[];rows=[];removal=[];masks=[];plan=[];file_rows=[]
    calls=adds=replacements=identity_checks=sequences=events=drains=compared=removed=closed=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        libc=ctypes.CDLL(None,use_errno=True)
        init=libc.inotify_init1;init.argtypes=[ctypes.c_int];init.restype=ctypes.c_int
        add=libc.inotify_add_watch;add.argtypes=[ctypes.c_int,ctypes.c_char_p,ctypes.c_uint32];add.restype=ctypes.c_int
        rm=libc.inotify_rm_watch;rm.argtypes=[ctypes.c_int,ctypes.c_int];rm.restype=ctypes.c_int
        def positive(value):
            if value<0: raise OSError(ctypes.get_errno(),"owned inotify call")
            return value
        ref=reference();r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-inotify-mask-");root=Path(temp.name)
        paths=[root/"owned-a",root/"owned-b"]
        baselines=[]
        def meta(s): return (s.st_dev,s.st_ino,s.st_mode,s.st_uid,s.st_gid,s.st_nlink,s.st_size)
        for i,(n,seed) in enumerate(FILES):
            f=os.open(paths[i],os.O_WRONLY|os.O_CREAT|os.O_EXCL|os.O_NOFOLLOW|os.O_CLOEXEC,0o600)
            try:
                need(os.write(f,data(seed,n))==n,"initial_write")
                st=os.fstat(f);need(stat.S_ISREG(st.st_mode) and st.st_size==n,"owned_file");baselines.append(meta(st))
            finally: os.close(f);closed+=1
        need(baselines[0][:2]!=baselines[1][:2],"distinct_files")
        fd=positive(init(os.O_NONBLOCK|os.O_CLOEXEC))
        need(fcntl.fcntl(fd,fcntl.F_GETFL)&os.O_NONBLOCK and fcntl.fcntl(fd,fcntl.F_GETFD)&fcntl.FD_CLOEXEC,"descriptor_flags")
        def watch(i,mask):
            nonlocal calls
            result=positive(add(fd,os.fsencode(paths[i]),mask));calls+=1;return result
        wds=[watch(0,PLAN[0]),watch(1,OPEN|CLOSE_NOWRITE)]
        need(wds[0]!=wds[1],"distinct_watches")
        def drain():
            nonlocal drains
            found=[]
            # All operations are synchronous and all records are local, no waits.
            for _ in range(8):
                try: buf=os.read(fd,4096)
                except BlockingIOError as ex:
                    need(ex.errno in (errno.EAGAIN,errno.EWOULDBLOCK),"empty_queue")
                    drains+=1;return found
                need(bool(buf),"nonempty_event_read")
                at=0
                while at<len(buf):
                    need(len(buf)-at>=16,"event_header")
                    wd,mask,cookie,length=struct.unpack_from("=iIII",buf,at);at+=16
                    need(length==0 and cookie==0 and wd in wds,"owned_file_event_shape")
                    found.append([wds.index(wd),mask]);at+=length
                    need(len(found)<=8,"event_budget")
                need(at==len(buf),"exact_record_boundary")
            raise Blocked("drain_budget")
        active=0
        for i,change in enumerate(PLAN):
            r["stage"]="phase_"+str(i)
            if i:
                need(watch(0,change)==wds[0],"same_watch_identity");identity_checks+=1
                adds+=int(bool(change&MASK_ADD));replacements+=int(not bool(change&MASK_ADD))
            active=active|(change&~MASK_ADD) if change&MASK_ADD else change
            masks.append(active);plan.append(change)
            # Drain after each file, preventing cross-phase or adjacent-event coalescing.
            observed=[]
            for j,(n,seed) in enumerate(FILES):
                f=os.open(paths[j],os.O_RDONLY|os.O_NOFOLLOW|os.O_CLOEXEC)
                try:
                    need(meta(os.fstat(f))==baselines[j],"unchanged_file_identity")
                    got=os.read(f,n)
                    need(got==data(seed,n),"exact_payload");compared+=len(got)
                    file_row=[j,len(got),sha(got)]
                    need(file_row==ref["expectedFileRows"][j],"file_digest")
                    if i==0:file_rows.append(file_row)
                finally: os.close(f);closed+=1
                sequences+=1
                part=drain()
                need(all(x[0]==j for x in part),"unrelated_event")
                observed.extend(part)
            need(observed==ref["expectedRows"][i],"exact_phase_events")
            rows.append(observed);events+=len(observed)
        r["stage"]="remove"
        for wd in wds:
            need(positive(rm(fd,wd))==0,"positive_remove");removed+=1
        removal=drain()
        need(removal==ref["expectedRemovalRows"],"exact_removal_events")
        need(plan==PLAN and masks==ref["expectedEffectiveMasks"] and rows==ref["expectedRows"] and file_rows==ref["expectedFileRows"],"exact_observations")
        need([calls,adds,replacements,identity_checks,sequences,events,drains,compared,removed]==[6,2,2,4,10,18,11,450,2],"exact_accounting")
        r.update(additiveMaskVerified=True,replacementMaskVerified=True,unchangedPeerMaskVerified=True,sameWatchIdentityVerified=True,
            exactOrderedEventsVerified=True,exactFilePayloadsVerified=True,explicitWatchRemovalVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:r["failureCategory"]=str(ex)
    except (OSError,AttributeError,ValueError,struct.error) as ex:r.update(failureCategory="owned_inotify_api_error",errno=getattr(ex,"errno",None))
    finally:
        if fd is not None:
            try:os.close(fd);closed+=1
            except OSError:r["cleanupError"]=True
        if temp is not None:
            try:temp.cleanup();r["temporaryDirectoryRetired"]=not root.exists()
            except OSError:r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and closed==13 and r["temporaryDirectoryRetired"]
    r.update(observedPlan=plan,observedEffectiveMasks=masks,observedRows=rows,observedRemovalRows=removal,observedFileRows=file_rows,
        watchCalls=calls,additiveUpdates=adds,replacementUpdates=replacements,watchIdentityChecks=identity_checks,
        phases=len(rows),openReadCloseSequences=sequences,eventCount=events,queueDrains=drains,comparedBytes=compared,removalCalls=removed,closedDescriptors=closed)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_inotify_mask_oracle_pass",hostInotifyMaskVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostInotifyMaskVerified"] else 1)
    else:sys.exit(2)
