#!/usr/bin/env python3
"""Positive statvfs/fstatvfs agreement on owned objects including an unlinked open file."""
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

NAMES=["initial","renamed"]
PATCH=[2,113,19,53]
TRUNCATES=[[1,151],[0,131]]
ACTIONS=[["snap",0],["truncate",0],["snap",1],["patch",0],["snap",2],
         ["rename",0],["snap",3],["unlink",0],["snap",4],["truncate",1],["snap",5]]
SIZES=[97,151,151,151,151,131]
ZEROS=[0,54,35,35,35,16]
class Blocked(Exception): pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()

def reference():
    image=bytearray(data(17,97));name=0;rows=[];compared=0;pathViews=0
    for kind,i in ACTIONS:
        if kind=="snap":
            need(i==len(rows),"snapshot_order")
            views=2 if name>=0 else 1
            rows.append([name,int(name>=0),len(image),image.count(0),[11,11,29],4,views,sha(image)])
            compared+=3*len(image);pathViews+=views
        elif kind=="truncate":
            slot,n=TRUNCATES[i]
            need(0<n<=151,"bounded_size")
            image=image[:n]+bytearray(max(0,n-len(image)))
        elif kind=="patch":
            _,off,n,seed=PATCH
            need(0<=off and off+n<=len(image),"bounded_patch")
            image[off:off+n]=data(seed,n)
        elif kind=="rename":
            need(name==0,"owned_rename");name=1
        else:
            need(kind=="unlink" and name==1,"owned_unlink");name=-1
    return dict(expectedActions=ACTIONS,expectedPatch=PATCH,expectedTruncates=TRUNCATES,
        expectedSnapshots=rows,expectedDescriptorViews=24,expectedPathViews=pathViews,
        expectedFilesystemViews=24+pathViews,expectedUnlinkedDescriptorViews=6,
        expectedFullReadbacks=18,expectedComparedBytes=compared,
        expectedTruncateCalls=2,expectedPatchCalls=1,expectedPatchBytes=19,
        expectedRenameCalls=1,expectedUnlinkCalls=1,expectedClosedDescriptors=4)

def self_test():
    r=reference();rows=r["expectedSnapshots"]
    need(len(ACTIONS)==11 and len(rows)==6,"action_count")
    need([x[0] for x in rows]==[0,0,0,1,-1,-1],"name_sequence")
    need([x[1] for x in rows]==[1,1,1,1,0,0],"link_sequence")
    need([x[2] for x in rows]==SIZES and [x[3] for x in rows]==ZEROS,"size_zero_sequences")
    need(all(x[4]==[11,11,29] for x in rows),"offset_sequence")
    need([x[5] for x in rows]==[4]*6 and [x[6] for x in rows]==[2,2,2,2,1,1],"view_sequence")
    need(rows[2][-1]==rows[3][-1]==rows[4][-1] and rows[4][-1]!=rows[5][-1],"name_nonmutation_and_shrink")
    need(r["expectedDescriptorViews"]==24 and r["expectedPathViews"]==10 and r["expectedFilesystemViews"]==34,"view_totals")
    need(r["expectedUnlinkedDescriptorViews"]==6,"unlinked_views")
    need(r["expectedFullReadbacks"]==18 and r["expectedComparedBytes"]==2496,"byte_totals")
    need(r["expectedTruncateCalls"]==2 and r["expectedPatchBytes"]==19 and r["expectedPatchCalls"]==1,"mutation_totals")
    need(r["expectedRenameCalls"]==r["expectedUnlinkCalls"]==1 and r["expectedClosedDescriptors"]==4,"retirement")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostFilesystemViewsExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_filesystem_views",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostFilesystemViewsVerified=False,androidFilesystemViewsExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,crossFilesystemTested=False,freeSpaceStabilityRequired=False,rawCapacityRetained=False,
        physicalAllocationMeasured=False,mountSettingsChanged=False,quotaChanged=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,
        rawPathsRetained=False,rawDescriptorsRetained=False,rawInodesRetained=False,rawFilesystemIdRetained=False,
        rawPayloadRetained=False,cleanupError=False,allOwnedObjectsRetired=False,temporaryDirectoryRetired=False,
        closedDescriptors=0,stage="admission",outcome="host_filesystem_views_blocked")
    root=None;fds=[];temp=None;rows=[];actions=[];truncates=[];patch=None
    descriptorViews=pathViews=unlinkedViews=readbacks=compared=renames=unlinks=patchBytes=0
    geometry=None;name=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(hasattr(os,"fstatvfs") and hasattr(os,"statvfs") and hasattr(os,"pread") and hasattr(os,"pwrite") and
             os.open in os.supports_dir_fd and os.rename in os.supports_dir_fd and os.unlink in os.supports_dir_fd and
             os.listdir in os.supports_fd,"required_apis")
        ref=reference();image=bytearray(data(17,97));r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-owned-filesystem-views-")
        root=os.open(temp.name,os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC)
        fds.append(os.open(NAMES[0],os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_CLOEXEC,0o600,dir_fd=root))
        need(os.write(fds[0],image)==97,"initial_write")
        fds.append(os.dup(fds[0]))
        fds.append(os.open(NAMES[0],os.O_RDWR|os.O_CLOEXEC,dir_fd=root))
        need(len(set([root]+fds))==4 and os.lseek(fds[0],11,os.SEEK_SET)==11 and
             os.lseek(fds[2],29,os.SEEK_SET)==29,"initial_offsets")
        st=os.fstat(fds[0]);identity=(st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)
        rootStat=os.fstat(root);rootId=(rootStat.st_dev,rootStat.st_ino)
        need(stat.S_ISDIR(rootStat.st_mode) and stat.S_ISREG(st.st_mode) and rootStat.st_dev==st.st_dev,"owned_same_filesystem")
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in [root]+fds]
        def check():
            need((os.fstat(root).st_dev,os.fstat(root).st_ino)==rootId,"root_identity")
            need(os.listdir(root)==([NAMES[name]] if name>=0 else []),"owned_name_set")
            for fd in fds:
                st=os.fstat(fd)
                need((st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)==identity and
                     st.st_size==len(image) and st.st_nlink==int(name>=0),"file_identity_size_links")
            need([os.lseek(fd,0,os.SEEK_CUR) for fd in fds]==[11,11,29],"unchanged_offsets")
            need([fcntl.fcntl(fd,fcntl.F_GETFL) for fd in [root]+fds]==flags and
                 all(not os.get_inheritable(fd) for fd in [root]+fds),"unchanged_flags")
        def verify_view(v):
            nonlocal geometry
            need(hasattr(v,"f_fsid") and v.f_bsize>0 and v.f_frsize>0 and v.f_namemax>0,"valid_geometry")
            need(0<=v.f_bavail<=v.f_bfree<=v.f_blocks and 0<=v.f_favail<=v.f_ffree<=v.f_files,"capacity_bounds")
            # Compare geometry and identity only; capacity values may legitimately change.
            g=(v.f_bsize,v.f_frsize,v.f_namemax,v.f_flag,v.f_fsid)
            if geometry is None: geometry=g
            need(g==geometry,"same_filesystem_geometry")
        for kind,i in ACTIONS:
            r["stage"]=kind+"_"+str(i);check()
            if kind=="snap":
                for fd in [root]+fds:
                    verify_view(os.fstatvfs(fd));descriptorViews+=1
                if name<0: unlinkedViews+=3
                verify_view(os.statvfs(temp.name));pathViews+=1
                if name>=0:
                    verify_view(os.statvfs(os.path.join(temp.name,NAMES[name])));pathViews+=1
                digests=[];zeros=[]
                for fd in fds:
                    got=os.pread(fd,len(image)+1,0);need(got==image,"exact_image_and_eof")
                    digests.append(sha(got));zeros.append(got.count(0));compared+=len(got);readbacks+=1
                need(len(set(digests))==1 and len(set(zeros))==1,"all_readbacks_agree")
                row=[name,int(name>=0),len(image),zeros[0],[11,11,29],4,2 if name>=0 else 1,digests[0]]
                need(row==ref["expectedSnapshots"][i],"exact_snapshot");rows.append(row)
            elif kind=="truncate":
                slot,n=TRUNCATES[i];need(0<n<=151,"valid_extent")
                os.ftruncate(fds[slot],n);image=image[:n]+bytearray(max(0,n-len(image)))
                truncates.append([slot,n])
            elif kind=="patch":
                slot,off,n,seed=PATCH;need(0<=off and off+n<=len(image),"valid_patch")
                payload=data(seed,n);need(os.pwrite(fds[slot],payload,off)==n,"exact_patch")
                image[off:off+n]=payload;patch=list(PATCH);patchBytes+=n
            elif kind=="rename":
                need(name==0,"valid_rename")
                os.rename(NAMES[0],NAMES[1],src_dir_fd=root,dst_dir_fd=root);name=1;renames+=1
            else:
                need(kind=="unlink" and name==1,"valid_unlink")
                os.unlink(NAMES[1],dir_fd=root);name=-1;unlinks+=1
            check();actions.append([kind,i])
        need(actions==ACTIONS and rows==ref["expectedSnapshots"] and truncates==TRUNCATES and patch==PATCH,"complete_observation")
        need([descriptorViews,pathViews,unlinkedViews,readbacks,compared,renames,unlinks,patchBytes]==
             [24,10,6,18,2496,1,1,19],"exact_accounting")
        r.update(stableGeometryAgreementVerified=True,capacityBoundsVerified=True,descriptorPathAgreementVerified=True,
            openUnlinkedFilesystemViewsVerified=True,openUnlinkedShrinkVerified=True,
            unchangedOffsetsFlagsVerified=True,exactContentVerified=True,
            blockBytes=geometry[0],fragmentBytes=geometry[1],nameMax=geometry[2])
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_filesystem_views_os_error",errno=ex.errno)
    finally:
        for fd in list(reversed(fds))+([root] if root is not None else []):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=True
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and r["temporaryDirectoryRetired"] and r["closedDescriptors"]==4
    r.update(observedActions=actions,observedPatch=patch,observedTruncates=truncates,observedSnapshots=rows,
        descriptorViews=descriptorViews,pathViews=pathViews,filesystemViews=descriptorViews+pathViews,
        unlinkedDescriptorViews=unlinkedViews,fullReadbacks=readbacks,comparedBytes=compared,
        truncateCalls=len(truncates),patchCalls=int(patch is not None),patchBytes=patchBytes,
        renameCalls=renames,unlinkCalls=unlinks)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_filesystem_views_oracle_pass",hostFilesystemViewsVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostFilesystemViewsVerified"] else 1)
    else: sys.exit(2)
