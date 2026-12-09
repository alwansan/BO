#!/usr/bin/env python3
"""Positive truncate and re-extension with existing owned MAP_SHARED views."""
import fcntl
import hashlib
import json
import mmap
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

PAGE=4096
EXTENT=3*PAGE
TRUNCATES=[4213,EXTENT,8192,EXTENT]
PATCHES=[["map",8175,47,113],["pwrite",10003,31,151]]
ACTIONS=[["snap",0],["truncate",0],["snap",1],["truncate",1],["snap",2],
         ["patch",0],["snap",3],["truncate",2],["snap",4],["truncate",3],
         ["snap",5],["patch",1],["snap",6]]
SIZES=[12288,4213,12288,12288,8192,12288,12288]
ZEROS=[0,0,8075,8028,3962,8058,8027]
class Blocked(Exception): pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def initial(): return b"".join(data(seed,PAGE) for seed in (17,53,89))

def reference():
    image=bytearray(initial());rows=[];compared=0
    for kind,i in ACTIONS:
        if kind=="snap":
            need(i==len(rows),"snapshot_order")
            rows.append([len(image),image.count(0),[19,71],sha(image)])
            compared+=4*len(image)
        elif kind=="truncate":
            n=TRUNCATES[i]
            image=image[:n]+bytearray(max(0,n-len(image)))
        else:
            _,off,n,seed=PATCHES[i]
            need(off>=0 and off+n<=len(image),"bounded_patch")
            image[off:off+n]=data(seed,n)
    return dict(expectedActions=ACTIONS,expectedTruncates=TRUNCATES,expectedPatches=PATCHES,
        expectedSnapshots=rows,expectedTruncateCalls=4,expectedMappedPatchCalls=1,
        expectedPositionedPatchCalls=1,expectedPatchBytes=78,expectedFullReadbacks=28,
        expectedMappedReadbacks=14,expectedFileReadbacks=14,expectedComparedBytes=compared,
        expectedClosedMappings=2,expectedClosedDescriptors=2)

def self_test():
    r=reference();rows=r["expectedSnapshots"]
    need(len(initial())==EXTENT and initial().count(0)==0,"initial")
    need(len(ACTIONS)==13 and len(rows)==7,"action_count")
    need([x[0] for x in rows]==SIZES,"sizes")
    need([x[1] for x in rows]==ZEROS,"zero_counts")
    need(all(x[2]==[19,71] for x in rows),"offsets")
    need(rows[0][3]!=rows[2][3],"discard_not_restored")
    need(rows[2][3]!=rows[3][3] and rows[5][3]!=rows[6][3],"patches_change_images")
    need(PATCHES[0][1]<2*PAGE<PATCHES[0][1]+PATCHES[0][2],"cross_page_patch")
    need(PATCHES[0][1]+17==TRUNCATES[2],"retained_patch_prefix")
    need(r["expectedFullReadbacks"]==28 and r["expectedComparedBytes"]==295380,"readback_totals")
    need(r["expectedPatchBytes"]==78 and r["expectedTruncateCalls"]==4,"operation_totals")
    need(r["expectedClosedMappings"]==2 and r["expectedClosedDescriptors"]==2,"cleanup_counts")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostMappedTruncateExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_mapped_truncate",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostMappedTruncateVerified=False,androidMappedTruncateExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,beyondEofAccessTested=False,sigbusTested=False,concurrentMutationTested=False,
        crossProcessTested=False,physicalAllocationMeasured=False,crashPersistenceTested=False,deniedOperationsTested=False,
        timingPerformanceVerified=False,rawPathsRetained=False,rawDescriptorsRetained=False,rawInodesRetained=False,
        rawAddressesRetained=False,rawPayloadRetained=False,cleanupError=False,allOwnedObjectsRetired=False,
        temporaryDirectoryRetired=False,closedMappings=0,closedDescriptors=0,
        pageBytes=mmap.PAGESIZE,stage="admission",outcome="host_mapped_truncate_blocked")
    fds=[];maps=[];temp=None;rows=[];actions=[];truncates=[];patches=[]
    mappedReads=fileReads=compared=patchBytes=mappedPatch=positionedPatch=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"] and mmap.PAGESIZE==PAGE,"host_scope")
        need(hasattr(os,"pread") and hasattr(os,"pwrite"),"positioned_apis")
        ref=reference();image=bytearray(initial())
        r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-owned-mapped-truncate-")
        path=os.path.join(temp.name,"fixture")
        fds.append(os.open(path,os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_CLOEXEC,0o600))
        need(os.write(fds[0],image)==EXTENT,"initial_write")
        fds.append(os.open(path,os.O_RDWR|os.O_CLOEXEC))
        need(len(set(fds))==2 and all(not os.get_inheritable(fd) for fd in fds),"owned_descriptors")
        st=os.fstat(fds[0]);identity=(st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)
        need(stat.S_ISREG(st.st_mode) and st.st_size==EXTENT,"regular_file")
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        need(os.lseek(fds[0],19,os.SEEK_SET)==19 and os.lseek(fds[1],71,os.SEEK_SET)==71,"initial_offsets")
        maps.append(mmap.mmap(fds[0],EXTENT,flags=mmap.MAP_SHARED,prot=mmap.PROT_READ|mmap.PROT_WRITE))
        maps.append(mmap.mmap(fds[1],EXTENT,flags=mmap.MAP_SHARED,prot=mmap.PROT_READ))
        def check(n):
            need(0<n<=EXTENT,"valid_extent")
            for fd in fds:
                st=os.fstat(fd)
                need((st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)==identity and st.st_size==n,"owned_size_identity")
            need([os.lseek(fd,0,os.SEEK_CUR) for fd in fds]==[19,71],"unchanged_offsets")
            need([fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]==flags and all(not os.get_inheritable(fd) for fd in fds),"unchanged_flags")
            need(all(len(mm)==EXTENT for mm in maps),"unchanged_mapping_extent")
        for kind,i in ACTIONS:
            r["stage"]=kind+"_"+str(i)
            check(len(image))
            if kind=="snap":
                n=len(image);digests=[];zeros=[]
                # Never touch mapped bytes beyond the currently admitted logical EOF.
                for mm in maps:
                    got=mm[:n];need(got==image,"mapped_exact_image")
                    mappedReads+=1;compared+=len(got);digests.append(sha(got));zeros.append(got.count(0))
                for fd in fds:
                    got=os.pread(fd,n+1,0);need(got==image,"file_exact_image_and_eof")
                    fileReads+=1;compared+=len(got);digests.append(sha(got));zeros.append(got.count(0))
                need(len(set(digests))==1 and len(set(zeros))==1,"all_views_agree")
                check(n)
                row=[n,zeros[0],[19,71],digests[0]]
                need(row==ref["expectedSnapshots"][i],"exact_snapshot");rows.append(row)
            elif kind=="truncate":
                n=TRUNCATES[i];need(0<n<=EXTENT,"positive_bounded_truncate")
                os.ftruncate(fds[1],n)
                image=image[:n]+bytearray(max(0,n-len(image)))
                check(n);truncates.append(n)
            else:
                mode,off,n,seed=PATCHES[i]
                need(0<=off and off+n<=len(image),"valid_patch_range")
                payload=data(seed,n)
                if mode=="map":
                    maps[0][off:off+n]=payload;mappedPatch+=1
                else:
                    need(os.pwrite(fds[1],payload,off)==n,"positioned_patch");positionedPatch+=1
                image[off:off+n]=payload;patchBytes+=n
                check(len(image));patches.append([mode,off,n,seed])
            actions.append([kind,i])
        need(actions==ACTIONS and rows==ref["expectedSnapshots"] and truncates==TRUNCATES and patches==PATCHES,"complete_observation")
        need([mappedReads,fileReads,compared,patchBytes,mappedPatch,positionedPatch]==[14,14,295380,78,1,1],"exact_accounting")
        r.update(existingMappingsRetainedVerified=True,zeroReextensionVerified=True,
            discardedTailNotRestoredVerified=True,partialPagePrefixPreservedVerified=True,
            mappedPatchVisibleToDescriptorsVerified=True,positionedPatchVisibleToMappingsVerified=True,
            exactSizeAndOffsetsVerified=True,unchangedIdentityFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_mapped_truncate_api_error",errno=ex.errno)
    finally:
        for mm in reversed(maps):
            try: mm.close();r["closedMappings"]+=1
            except OSError: r["cleanupError"]=True
        for fd in reversed(fds):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=True
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(not r["cleanupError"] and r["closedMappings"]==2 and
            r["closedDescriptors"]==2 and r["temporaryDirectoryRetired"])
    r.update(observedActions=actions,observedTruncates=truncates,observedPatches=patches,
        observedSnapshots=rows,truncateCalls=len(truncates),mappedPatchCalls=mappedPatch,
        positionedPatchCalls=positionedPatch,patchBytes=patchBytes,fullReadbacks=mappedReads+fileReads,
        mappedReadbacks=mappedReads,fileReadbacks=fileReads,comparedBytes=compared)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_mapped_truncate_oracle_pass",hostMappedTruncateVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostMappedTruncateVerified"] else 1)
    else: sys.exit(2)
