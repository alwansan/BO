#!/usr/bin/env python3
"""Positive dirfd-relative timestamp updates with no final symlink following."""
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

# Objects 0/1 regular targets, 2/3 links to target 0, 4 link to target 1.
NAMES=["file-a","file-b","link-a","link-b","link-c"]
TARGETS=[0,0,1]
FILES=[[67,17],[83,53]]
# Object, synthetic timestamp pair index, directory descriptor slot.
PLAN=[[2,5,0],[3,6,1],[0,7,1],[4,8,0],[1,9,1],[2,10,1]]
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def pair(i):
    # Fixed synthetic seconds and subsecond parts. Never derived from wall clock.
    return ((1700000000+i*10)*10**9+123456789+i,
            (1700000001+i*10)*10**9+987654321-i)
def reference():
    state=list(range(5));rows=[state.copy()]
    for obj,value,slot in PLAN:
        need(0<=obj<5 and 0<=slot<=1 and 5<=value<=10,"valid_plan")
        state[obj]=value;rows.append(state.copy())
    n=len(rows)
    return dict(expectedPlan=PLAN,expectedRows=rows,expectedTargetMap=TARGETS,
        expectedFileRows=[[i,n,sha(data(seed,n))] for i,(n,seed) in enumerate(FILES)],
        expectedTimestampPairIds=list(range(11)),expectedInitializationCalls=5,
        expectedUpdateCalls=6,expectedLinkOnlyUpdates=4,expectedTargetOnlyUpdates=2,
        expectedSnapshots=n,expectedPathViews=10*n,expectedDescriptorViews=2*n,
        expectedPairComparisons=12*n,expectedAliasChecks=5*n,expectedTargetIsolationChecks=4*len(PLAN),
        expectedFollowResolutionChecks=3,expectedFullReadbacks=4,expectedComparedBytes=2*sum(x[0] for x in FILES),
        expectedClosedDescriptors=4)
def self_test():
    r=reference();rows=r["expectedRows"]
    need(rows==[[0,1,2,3,4],[0,1,5,3,4],[0,1,5,6,4],[7,1,5,6,4],[7,1,5,6,8],[7,9,5,6,8],[7,9,10,6,8]],"exact_state_matrix")
    need(all(sum(a!=b for a,b in zip(rows[i],rows[i+1]))==1 for i in range(6)),"one_object_change")
    need(r["expectedTargetMap"]==[0,0,1],"shared_target_map")
    need(len({pair(i) for i in range(11)})==11 and all(0<=v%10**9<10**9 for i in range(11) for v in pair(i)),"distinct_valid_timestamp_pairs")
    need(len({x[2] for x in r["expectedFileRows"]})==2,"distinct_file_hashes")
    need(r["expectedLinkOnlyUpdates"]==4 and r["expectedTargetOnlyUpdates"]==2,"operation_partition")
    need(r["expectedInitializationCalls"]==5 and r["expectedUpdateCalls"]==6,"update_counts")
    need(r["expectedPathViews"]==70 and r["expectedDescriptorViews"]==14 and r["expectedPairComparisons"]==84,"view_counts")
    need(r["expectedAliasChecks"]==35 and r["expectedTargetIsolationChecks"]==24,"isolation_counts")
    need(r["expectedFollowResolutionChecks"]==3 and r["expectedSnapshots"]==7,"snapshot_counts")
    need(r["expectedFullReadbacks"]==4 and r["expectedComparedBytes"]==300,"payload_counts")
    need(r["expectedClosedDescriptors"]==4,"retirement")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostSymlinkTimestampsExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_symlink_timestamps",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostSymlinkTimestampsVerified=False,androidSymlinkTimestampsExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,wallClockChanged=False,
        followedLinkTimestampUpdateTested=False,rawAddressesRetained=False,rawInodesRetained=False,rawPathsRetained=False,
        rawDescriptorsRetained=False,rawPayloadRetained=False,rawTimestampsRetained=False,cleanupError=False,
        temporaryDirectoryRetired=False,allOwnedObjectsRetired=False,stage="admission",outcome="host_symlink_timestamps_blocked")
    temp=None;root=None;owned=[];dirs=[];files=[];rows=[];plans=[];file_rows=[];targets=[]
    initialized=updates=link_updates=target_updates=path_views=fd_views=alias_checks=isolation=follow_checks=readbacks=compared=closed=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need({os.open,os.stat,os.symlink,os.utime}<=os.supports_dir_fd and {os.stat,os.utime}<=os.supports_follow_symlinks,"relative_nofollow_api")
        ref=reference();r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-symlink-timestamps-");root=Path(temp.name)
        def own(fd):
            need(fd>=0 and fd not in owned,"owned_descriptor");owned.append(fd);return fd
        dirs=[own(os.open(root,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW|os.O_CLOEXEC))]
        dirs.append(own(os.dup(dirs[0])))
        def identity(s): return s.st_dev,s.st_ino
        def meta(s): return identity(s),s.st_mode,s.st_uid,s.st_gid,s.st_nlink,s.st_size
        def fd_flags(fd):
            fl=(fcntl.fcntl(fd,fcntl.F_GETFL),fcntl.fcntl(fd,fcntl.F_GETFD))
            need(fl[1]&fcntl.FD_CLOEXEC,"owned_cloexec");return fl
        need(identity(os.fstat(dirs[0]))==identity(os.fstat(dirs[1])),"directory_alias_identity")
        for i,(n,seed) in enumerate(FILES):
            fd=own(os.open(NAMES[i],os.O_CREAT|os.O_EXCL|os.O_RDWR|os.O_NOFOLLOW|os.O_CLOEXEC,0o600,dir_fd=dirs[0]))
            files.append(fd);need(os.pwrite(fd,data(seed,n),0)==n,"exact_initial_write")
        for i,target in enumerate(TARGETS):
            os.symlink(NAMES[target],NAMES[i+2],dir_fd=dirs[0])
        baseline=[meta(os.stat(name,dir_fd=dirs[0],follow_symlinks=False)) for name in NAMES]
        need(len({m[0] for m in baseline})==5,"distinct_objects")
        need(all(stat.S_ISREG(baseline[i][1]) for i in range(2)) and all(stat.S_ISLNK(baseline[i][1]) for i in range(2,5)),"object_types")
        # Resolve links before setting synthetic timestamps, since traversal may update link atime.
        for i,target in enumerate(TARGETS):
            got=os.stat(NAMES[i+2],dir_fd=dirs[1],follow_symlinks=True)
            need(identity(got)==baseline[target][0],"exact_initial_follow_resolution")
            targets.append(target);follow_checks+=1
        all_flags=[fd_flags(fd) for fd in owned]
        def verify_payloads():
            nonlocal readbacks,compared
            observed=[]
            for i,(n,seed) in enumerate(FILES):
                fd=files[i];need(os.lseek(fd,0,os.SEEK_CUR)==0,"unchanged_offset_before")
                got=os.pread(fd,n,0)
                need(got==data(seed,n) and os.lseek(fd,0,os.SEEK_CUR)==0,"exact_file_bytes_offset")
                observed.append([i,len(got),sha(got)]);readbacks+=1;compared+=len(got)
            need(observed==ref["expectedFileRows"],"exact_file_rows")
            return observed
        file_rows=verify_payloads()
        def set_pair(obj,value,slot):
            os.utime(NAMES[obj],ns=pair(value),dir_fd=dirs[slot],follow_symlinks=False)
        for i in range(5): set_pair(i,i,i%2);initialized+=1
        def snapshot(wanted,prior=None,changed=None):
            nonlocal path_views,fd_views,alias_checks,isolation
            observed=[]
            for i,name in enumerate(NAMES):
                p=[]
                for directory in dirs:
                    st=os.stat(name,dir_fd=directory,follow_symlinks=False);path_views+=1
                    need(meta(st)==baseline[i],"unchanged_object_metadata")
                    actual=(st.st_atime_ns,st.st_mtime_ns)
                    need(actual==pair(wanted[i]),"exact_nofollow_pair");p.append(actual)
                need(p[0]==p[1],"exact_alias_timestamp");alias_checks+=1
                observed.append(wanted[i])
                if i<2:
                    st=os.fstat(files[i]);fd_views+=1
                    need(meta(st)==baseline[i] and (st.st_atime_ns,st.st_mtime_ns)==p[0],"exact_target_descriptor_view")
                if prior is not None and i!=changed:
                    need(p[0]==pair(prior[i]),"other_object_timestamp_preserved");isolation+=1
            need([fd_flags(fd) for fd in owned]==all_flags,"unchanged_descriptor_flags")
            need(observed==wanted,"exact_snapshot");rows.append(observed)
        snapshot(ref["expectedRows"][0])
        for i,(obj,value,slot) in enumerate(PLAN):
            r["stage"]="update_"+str(i)
            set_pair(obj,value,slot);updates+=1;link_updates+=int(obj>=2);target_updates+=int(obj<2)
            plans.append([obj,value,slot]);snapshot(ref["expectedRows"][i+1],rows[-1],obj)
        # No link traversal or file content read during timestamp snapshots. Final file read may update atime.
        need(verify_payloads()==file_rows,"final_payload_preserved")
        need(rows==ref["expectedRows"] and plans==PLAN and targets==TARGETS,"exact_observation")
        need([initialized,updates,link_updates,target_updates,path_views,fd_views,alias_checks,isolation,follow_checks,readbacks,compared]==[5,6,4,2,70,14,35,24,3,4,300],"exact_accounting")
        r.update(exactNanosecondPairsVerified=True,linkTimestampIndependenceVerified=True,sharedTargetLinkIsolationVerified=True,
            targetTimestampIsolationVerified=True,dirfdAliasAgreementVerified=True,unchangedIdentityMetadataFlagsVerified=True,
            initialFollowResolutionVerified=True,exactFilePayloadsVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except (OSError,ValueError,NotImplementedError) as ex: r.update(failureCategory="owned_timestamp_api_error",errno=getattr(ex,"errno",None))
    finally:
        for fd in reversed(owned):
            try: os.close(fd);closed+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=not root.exists()
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and closed==4 and r["temporaryDirectoryRetired"]
    r.update(observedPlan=plans,observedRows=rows,observedTargetMap=targets,observedFileRows=file_rows,
        timestampPairIds=list(range(11)) if len(rows)==7 else sorted({x for row in rows for x in row}),
        initializationCalls=initialized,updateCalls=updates,linkOnlyUpdates=link_updates,targetOnlyUpdates=target_updates,
        snapshots=len(rows),pathViews=path_views,descriptorViews=fd_views,pairComparisons=path_views+fd_views,
        aliasChecks=alias_checks,targetIsolationChecks=isolation,followResolutionChecks=follow_checks,
        fullReadbacks=readbacks,comparedBytes=compared,closedDescriptors=closed)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_symlink_timestamps_oracle_pass",hostSymlinkTimestampsVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostSymlinkTimestampsVerified"] else 1)
    else: sys.exit(2)
