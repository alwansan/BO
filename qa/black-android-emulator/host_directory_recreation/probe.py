#!/usr/bin/env python3
"""Owned directory removal and same-name recreation, with old handles live."""
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

PLAN=[[31,17],[37,53],[43,89]]
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def reference():
    rows=[];files=[]
    for i,(n,seed) in enumerate(PLAN):
        rows.append([[j,j,int(j==i),int(j==i)] for j in range(i+1)])
        rows.append([[j,j,0,0] for j in range(i+1)])
        files.append([i,n,sha(data(seed,n))])
    n=len(PLAN)
    return dict(expectedPlan=PLAN,expectedDirectoryRows=rows,expectedFileRows=files,
        expectedDirectoryViews=2*sum(len(row) for row in rows),expectedDirectoryNameChecks=n,
        expectedFileIdentityChecks=n,expectedMkdirCalls=n,expectedRmdirCalls=n,expectedUnlinkCalls=n,
        expectedFullReadbacks=2*n,expectedComparedBytes=2*sum(x[0] for x in PLAN),
        expectedClosedDescriptors=1+4*n,expectedDistinctDirectoryGenerations=n)
def self_test():
    r=reference();rows=r["expectedDirectoryRows"]
    need([len(row) for row in rows]==[1,1,2,2,3,3],"snapshot_sizes")
    need(rows==[[[0,0,1,1]],[[0,0,0,0]],[[0,0,0,0],[1,1,1,1]],[[0,0,0,0],[1,1,0,0]],[[0,0,0,0],[1,1,0,0],[2,2,1,1]],[[0,0,0,0],[1,1,0,0],[2,2,0,0]]],"exact_generation_rows")
    need(all(a==b and live_a==live_b for row in rows for a,b,live_a,live_b in row),"alias_pairs")
    need(all(len(x)==4 and all(v in (0,1) for v in x[2:]) for row in rows for x in row),"reference_shape")
    need([sum(x[2] for x in row) for row in rows]==[1,0,1,0,1,0],"live_generations")
    need(r["expectedDistinctDirectoryGenerations"]==3,"distinct_generations")
    need([x[1] for x in r["expectedFileRows"]]==[31,37,43],"file_sizes")
    need(len({x[2] for x in r["expectedFileRows"]})==3,"distinct_file_hashes")
    need(r["expectedDirectoryViews"]==24 and r["expectedDirectoryNameChecks"]==3,"directory_views")
    need(r["expectedMkdirCalls"]==r["expectedRmdirCalls"]==r["expectedUnlinkCalls"]==r["expectedFileIdentityChecks"]==3,"operation_counts")
    need(r["expectedFullReadbacks"]==6 and r["expectedComparedBytes"]==222,"payload_counts")
    need(r["expectedClosedDescriptors"]==13,"descriptor_count")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostDirectoryRecreationExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_directory_recreation",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostDirectoryRecreationVerified=False,androidDirectoryRecreationExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,rawDescriptorsRetained=False,
        rawInodesRetained=False,rawPathsRetained=False,rawPayloadRetained=False,cleanupError=False,allOwnedObjectsRetired=False,
        temporaryDirectoryRetired=False,closedDescriptors=0,stage="admission",outcome="host_directory_recreation_blocked")
    temp=None;root=None;owned=set();pairs=[];identities=[];metadata=[];flags=[];rows=[];files=[];plans=[]
    dir_views=name_checks=file_ids=mkdirs=rmdirs=unlinks=readbacks=compared=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need({os.open,os.stat,os.mkdir,os.rmdir,os.unlink}<=os.supports_dir_fd,"dir_fd_apis")
        need(all(hasattr(os,k) for k in ("O_DIRECTORY","O_NOFOLLOW","O_CLOEXEC","pread","pwrite")),"required_apis")
        ref=reference();r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-directory-recreation-");root=Path(temp.name)
        def own(fd):
            need(fd>=0 and fd not in owned,"distinct_owned_fd");owned.add(fd);return fd
        def retire(fd):
            need(fd in owned,"retire_owned_fd");os.close(fd);owned.remove(fd);r["closedDescriptors"]+=1
        def identity(st): return st.st_dev,st.st_ino
        def meta(st): return st.st_mode,st.st_uid,st.st_gid
        def fd_flags(fd):
            result=(fcntl.fcntl(fd,fcntl.F_GETFL),fcntl.fcntl(fd,fcntl.F_GETFD))
            need(result[1]&fcntl.FD_CLOEXEC,"owned_cloexec");return result
        dir_flags=os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW|os.O_CLOEXEC
        base=own(os.open(root,dir_flags));base_stat=os.fstat(base);base_flags=fd_flags(base)
        def snapshot(live):
            nonlocal dir_views
            need(identity(os.fstat(base))==identity(base_stat) and fd_flags(base)==base_flags,"unchanged_base")
            row=[]
            for j,pair in enumerate(pairs):
                indices=[];states=[]
                for k,fd in enumerate(pair):
                    st=os.fstat(fd)
                    need(stat.S_ISDIR(st.st_mode) and identity(st)==identities[j] and meta(st)==metadata[j],"retained_directory_identity")
                    need(fd_flags(fd)==flags[j][k],"retained_directory_flags")
                    need(st.st_nlink>0 if j==live else st.st_nlink==0,"directory_link_lifetime")
                    indices.append(identities.index(identity(st)));states.append(int(st.st_nlink>0));dir_views+=1
                row.append(indices+states)
            need(row==ref["expectedDirectoryRows"][len(rows)],"exact_directory_snapshot");rows.append(row)
        for i,(n,seed) in enumerate(PLAN):
            r["stage"]="generation_"+str(i)
            os.mkdir("slot",0o700,dir_fd=base);mkdirs+=1
            first=own(os.open("slot",dir_flags,dir_fd=base));alias=own(os.dup(first))
            st=os.fstat(first);sid=identity(st)
            need(stat.S_ISDIR(st.st_mode) and sid!=identity(base_stat) and sid not in identities,"new_directory_generation")
            need(identity(os.fstat(alias))==sid,"alias_identity")
            name_st=os.stat("slot",dir_fd=base,follow_symlinks=False)
            need(identity(name_st)==sid and stat.S_ISDIR(name_st.st_mode),"current_name_identity");name_checks+=1
            identities.append(sid);metadata.append(meta(st));pairs.append([first,alias]);flags.append([fd_flags(first),fd_flags(alias)])
            snapshot(i)
            payload=data(seed,n)
            writer=own(os.open("marker",os.O_CREAT|os.O_EXCL|os.O_RDWR|os.O_NOFOLLOW|os.O_CLOEXEC,0o600,dir_fd=first))
            need(os.pwrite(writer,payload,0)==n,"exact_positioned_write")
            reader=own(os.open("marker",os.O_RDONLY|os.O_NOFOLLOW|os.O_CLOEXEC,dir_fd=alias))
            ws,rs,ns=os.fstat(writer),os.fstat(reader),os.stat("marker",dir_fd=alias,follow_symlinks=False)
            need(stat.S_ISREG(ws.st_mode) and identity(ws)==identity(rs)==identity(ns) and ws.st_size==rs.st_size==ns.st_size==n,"exact_file_identity")
            file_ids+=1
            hashes=[]
            for fd in (writer,reader):
                fd_flags(fd);need(os.lseek(fd,0,os.SEEK_CUR)==0,"initial_file_offset")
                got=os.pread(fd,n,0)
                need(got==payload and os.lseek(fd,0,os.SEEK_CUR)==0,"exact_file_content_offset")
                readbacks+=1;compared+=len(got);hashes.append(sha(got))
            need(hashes[0]==hashes[1],"exact_alias_readback")
            files.append([i,n,hashes[0]])
            retire(reader);retire(writer)
            os.unlink("marker",dir_fd=alias);unlinks+=1
            need(os.listdir(first)==[],"empty_owned_directory")
            os.rmdir("slot",dir_fd=base);rmdirs+=1
            snapshot(-1);plans.append([n,seed])
        need(rows==ref["expectedDirectoryRows"] and files==ref["expectedFileRows"] and plans==PLAN,"exact_observation")
        need([dir_views,name_checks,file_ids,mkdirs,rmdirs,unlinks,readbacks,compared,len(identities)]==[24,3,3,3,3,3,6,222,3],"exact_accounting")
        r.update(distinctDirectoryGenerationsVerified=True,oldDirectoryHandlesRetainedVerified=True,
            removedDirectoryZeroLinkVerified=True,currentNameIdentityVerified=True,aliasIdentityVerified=True,
            exactFileReadbacksVerified=True,unchangedDirectoryFlagsMetadataVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_directory_recreation_os_error",errno=ex.errno)
    finally:
        for fd in sorted(owned,reverse=True):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=not root.exists()
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and r["closedDescriptors"]==13 and r["temporaryDirectoryRetired"]
    r.update(observedPlan=plans,observedDirectoryRows=rows,observedFileRows=files,directoryViews=dir_views,
        directoryNameChecks=name_checks,fileIdentityChecks=file_ids,mkdirCalls=mkdirs,rmdirCalls=rmdirs,unlinkCalls=unlinks,
        fullReadbacks=readbacks,comparedBytes=compared,distinctDirectoryGenerations=len(identities))
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_directory_recreation_oracle_pass",hostDirectoryRecreationVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostDirectoryRecreationVerified"] else 1)
    else: sys.exit(2)
