#!/usr/bin/env python3
"""Positive owned file/data/directory synchronization and readback."""
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

NAMES=["draft","final"]
PATCHES=[[1,97,31,53],[0,136,9,89]]
SYNCS=[["data",0],["data",1],["file",0],["directory",0],["file",1],["directory",0]]
ACTIONS=[["snap",0],["sync",0],["snap",1],["patch",0],["snap",2],
         ["sync",1],["snap",3],["truncate",0],["snap",4],["sync",2],
         ["snap",5],["rename",0],["sync",3],["snap",6],["patch",1],
         ["sync",4],["snap",7],["sync",5],["snap",8]]
SIZES=[97,97,128,128,151,151,151,151,151]
ZEROS=[0,0,0,0,23,23,23,14,14]
class Blocked(Exception): pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()

def reference():
    image=bytearray(data(17,97));name=0;rows=[];syncs=[];compared=0
    for kind,i in ACTIONS:
        if kind=="snap":
            need(i==len(rows),"snapshot_order")
            rows.append([name,len(image),image.count(0),[11,29],sha(image)])
            compared+=3*len(image)
        elif kind=="sync": syncs.append(SYNCS[i])
        elif kind=="patch":
            _,off,n,seed=PATCHES[i]
            need(0<=off<=len(image),"valid_patch")
            image[off:off+n]=data(seed,n)
        elif kind=="truncate":
            need(i==0 and len(image)==128,"extension")
            image.extend(bytes(151-len(image)))
        else:
            need(kind=="rename" and i==0 and name==0,"publication");name=1
    return dict(expectedActions=ACTIONS,expectedSyncs=syncs,expectedPatches=PATCHES,
        expectedSnapshots=rows,expectedDataSyncCalls=2,expectedFileSyncCalls=2,
        expectedDirectorySyncCalls=2,expectedPatchCalls=2,expectedPatchBytes=40,
        expectedTruncateCalls=1,expectedRenameCalls=1,expectedFullReadbacks=27,
        expectedFreshOpens=9,expectedComparedBytes=compared,expectedClosedDescriptors=12)

def self_test():
    r=reference();rows=r["expectedSnapshots"]
    need(len(ACTIONS)==19 and len(rows)==9,"action_count")
    need([x[0] for x in rows]==[0,0,0,0,0,0,1,1,1],"name_sequence")
    need([x[1] for x in rows]==SIZES,"size_sequence")
    need([x[2] for x in rows]==ZEROS,"zero_sequence")
    need(all(x[3]==[11,29] for x in rows),"offsets")
    need(rows[0][4]==rows[1][4] and rows[2][4]==rows[3][4],"data_sync_nonmutation")
    need(rows[4][4]==rows[5][4]==rows[6][4] and rows[7][4]==rows[8][4],"file_and_directory_nonmutation")
    need(len({rows[i][4] for i in (0,2,4,7)})==4,"different_images")
    need(r["expectedSyncs"]==SYNCS and [r[k] for k in ("expectedDataSyncCalls","expectedFileSyncCalls","expectedDirectorySyncCalls")]==[2,2,2],"sync_sequence")
    need(r["expectedPatchBytes"]==40 and r["expectedTruncateCalls"]==r["expectedRenameCalls"]==1,"mutation_totals")
    need(r["expectedFullReadbacks"]==27 and r["expectedComparedBytes"]==3615,"readback_totals")
    need(r["expectedFreshOpens"]==9 and r["expectedClosedDescriptors"]==12,"retirement_counts")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostFileSyncExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_file_sync",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostFileSyncVerified=False,androidFileSyncExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,crashPersistenceTested=False,powerLossTested=False,physicalStorageFlushMeasured=False,
        filesystemWideSyncTested=False,concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,
        rawPathsRetained=False,rawDescriptorsRetained=False,rawInodesRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,temporaryDirectoryRetired=False,closedDescriptors=0,
        stage="admission",outcome="host_file_sync_blocked")
    root=None;fds=[];fresh=None;temp=None;name=0;actions=[];rows=[];syncs=[];patches=[]
    counts=[0,0,0];truncates=renames=readbacks=compared=freshOpens=patchBytes=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(hasattr(os,"fdatasync") and hasattr(os,"fsync") and hasattr(os,"pread") and hasattr(os,"pwrite") and
             os.open in os.supports_dir_fd and os.rename in os.supports_dir_fd and os.listdir in os.supports_fd,"required_apis")
        ref=reference();image=bytearray(data(17,97));r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-owned-file-sync-")
        root=os.open(temp.name,os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC)
        rootId=(os.fstat(root).st_dev,os.fstat(root).st_ino)
        need(not os.get_inheritable(root),"root_cloexec")
        fds.append(os.open(NAMES[0],os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_CLOEXEC,0o600,dir_fd=root))
        need(os.write(fds[0],image)==len(image),"initial_write")
        fds.append(os.open(NAMES[0],os.O_RDWR|os.O_CLOEXEC,dir_fd=root))
        need(os.lseek(fds[0],11,os.SEEK_SET)==11 and os.lseek(fds[1],29,os.SEEK_SET)==29,"initial_offsets")
        st=os.fstat(fds[0]);identity=(st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)
        need(stat.S_ISREG(st.st_mode),"regular_file")
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        def check():
            need((os.fstat(root).st_dev,os.fstat(root).st_ino)==rootId and not os.get_inheritable(root),"root_identity")
            need(os.listdir(root)==[NAMES[name]],"owned_name_set")
            for fd in fds:
                st=os.fstat(fd)
                need((st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)==identity and st.st_size==len(image) and st.st_nlink==1,"file_identity")
            need([os.lseek(fd,0,os.SEEK_CUR) for fd in fds]==[11,29],"offsets")
            need([fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]==flags and all(not os.get_inheritable(fd) for fd in fds),"flags")
        for kind,i in ACTIONS:
            r["stage"]=kind+"_"+str(i)
            check()
            if kind=="snap":
                fresh=os.open(NAMES[name],os.O_RDONLY|os.O_CLOEXEC,dir_fd=root);freshOpens+=1
                st=os.fstat(fresh)
                need((st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)==identity and st.st_size==len(image) and
                     st.st_nlink==1 and not os.get_inheritable(fresh),"fresh_identity")
                digests=[]
                for fd in fds+[fresh]:
                    got=os.pread(fd,len(image)+1,0)
                    need(got==image,"full_readback_and_eof")
                    digests.append(sha(got));readbacks+=1;compared+=len(got)
                need(len(set(digests))==1 and os.lseek(fresh,0,os.SEEK_CUR)==0,"readback_nonmutation")
                os.close(fresh);fresh=None;r["closedDescriptors"]+=1
                row=[name,len(image),image.count(0),[11,29],digests[0]]
                need(row==ref["expectedSnapshots"][i],"exact_snapshot");rows.append(row)
            elif kind=="sync":
                mode,slot=SYNCS[i]
                if mode=="data": os.fdatasync(fds[slot]);counts[0]+=1
                elif mode=="file": os.fsync(fds[slot]);counts[1]+=1
                else: need(mode=="directory","directory_sync_mode");os.fsync(root);counts[2]+=1
                syncs.append([mode,slot])
            elif kind=="patch":
                slot,off,n,seed=PATCHES[i]
                need(0<=off<=len(image),"valid_patch_range")
                payload=data(seed,n);need(os.pwrite(fds[slot],payload,off)==n,"exact_patch")
                image[off:off+n]=payload;patchBytes+=n;patches.append([slot,off,n,seed])
            elif kind=="truncate":
                need(i==0 and len(image)==128,"valid_extension")
                os.ftruncate(fds[1],151);image.extend(bytes(151-len(image)));truncates+=1
            else:
                need(kind=="rename" and i==0 and name==0,"owned_rename")
                os.rename(NAMES[0],NAMES[1],src_dir_fd=root,dst_dir_fd=root);name=1;renames+=1
            check();actions.append([kind,i])
        need(actions==ACTIONS and syncs==SYNCS and patches==PATCHES and rows==ref["expectedSnapshots"],"complete_observation")
        need(counts==[2,2,2] and [truncates,renames,readbacks,compared,freshOpens,patchBytes]==[1,1,27,3615,9,40],"exact_accounting")
        r.update(dataSyncSuccessVerified=True,fileSyncSuccessVerified=True,directorySyncSuccessVerified=True,
            sameObjectAfterRenameVerified=True,exactFreshReadbacksVerified=True,zeroExtensionVerified=True,
            unchangedOffsetsAndFlagsVerified=True,syncNonmutationVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_file_sync_os_error",errno=ex.errno)
    finally:
        for fd in ([fresh] if fresh is not None else [])+list(reversed(fds))+([root] if root is not None else []):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=True
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and r["temporaryDirectoryRetired"] and r["closedDescriptors"]==12
    r.update(observedActions=actions,observedSyncs=syncs,observedPatches=patches,observedSnapshots=rows,
        dataSyncCalls=counts[0],fileSyncCalls=counts[1],directorySyncCalls=counts[2],
        patchCalls=len(patches),patchBytes=patchBytes,truncateCalls=truncates,renameCalls=renames,
        fullReadbacks=readbacks,freshOpens=freshOpens,comparedBytes=compared)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_file_sync_oracle_pass",hostFileSyncVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostFileSyncVerified"] else 1)
    else: sys.exit(2)
