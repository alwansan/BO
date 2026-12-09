#!/usr/bin/env python3
"""Owned Linux relative symlink target resolution after relocation."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

LENGTHS=[73,89,61]
SEEDS=[17,59,113]
LINKS=[0,1,1,1,-1]
TARGETS=[0,1,-1,2,-1]
ROWS=[[0,0,1],[1,0,1],[0,1],[2,0,1,2],[0,1,2]]
MISSING=[1,1,3,1,2]
COMPARED=1155

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload(index):
    return bytes((SEEDS[index]+31*i)%251+1 for i in range(LENGTHS[index]))

def digest(data):
    return hashlib.sha256(data).hexdigest()

def model():
    files={(0,"data"):0,(1,"data"):1}
    link=0
    links=[];targets=[];rows=[];missing=[]
    for step in range(5):
        if step==1:
            link=1
        elif step==2:
            files[(1,"saved")]=files.pop((1,"data"))
        elif step==3:
            files[(1,"data")]=2
        elif step==4:
            link=-1
        target=files.get((link,"data"),-1)
        links.append(link);targets.append(target)
        row=[target] if target>=0 else []
        row.extend(files[x] for x in [(0,"data"),(1,"saved" if step>=2 else "data")])
        if step>=3:
            row.append(files[(1,"data")])
        rows.append(row)
        missing.append((1 if link>=0 else 2)+(2 if step==2 else 0))
    return links,targets,rows,missing

def expected_hashes(rows):
    return [[digest(payload(i)) for i in row] for row in rows]

def matches(links,targets,rows,missing,hashes,compared):
    return (links==LINKS and targets==TARGETS and rows==ROWS and missing==MISSING and
            hashes==expected_hashes(ROWS) and compared==COMPARED)

def self_test():
    links,targets,rows,missing=model();hashes=expected_hashes(rows)
    assert links==LINKS
    assert targets==TARGETS
    assert rows==ROWS
    assert missing==MISSING
    assert len(links)==len(targets)==len(rows)==len(missing)==5
    assert sum(map(len,rows))==15
    assert sum(missing)==8
    assert sum(LENGTHS)==223
    assert sum(LENGTHS[i] for row in rows for i in row)==COMPARED
    assert len(set(digest(payload(i)) for i in range(3)))==3
    assert targets[0]==0 and targets[1]==1 and targets[2]==-1 and targets[3]==2
    assert matches(links,targets,rows,missing,hashes,COMPARED)
    assert not matches(links,targets,rows,missing,hashes,COMPARED-1)
    assert not matches(links,[0,0,-1,2,-1],rows,missing,hashes,COMPARED)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostRelativeSymlinkExecuted":False,"expectedLinkLocations":links,
        "expectedResolvedTargets":targets,"expectedRows":rows,
        "expectedMissingChecks":missing,"expectedImageSha256":hashes,
        "expectedComparedBytes":COMPARED,"expectedReadbacks":15,
        "expectedFixtureBytes":223,"expectedClosedDescriptors":21},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_relative_symlink",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostRelativeSymlinkVerified":False,"androidRelativeSymlinkExecuted":False,
        "emulatorExecuted":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "externalTargetTested":False,"concurrentMutationTested":False,"symlinkLoopTested":False,
        "crossFilesystemTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPathsRetained":False,"rawInodesRetained":False,
        "rawPayloadRetained":False,"cleanupError":False,"allOwnedObjectsRetired":False,
        "temporaryDirectoryRetired":False,"closedDescriptors":0,
        "stage":"admission","outcome":"host_relative_symlink_blocked"}
    owned=[];temp=None;file_ids={};link_id=None
    links=[];targets=[];rows=[];missing=[];hashes=[];compared=0;readlinks=0
    def identity(st):
        return (st.st_dev,st.st_ino)
    def close(fd):
        owned.remove(fd)
        try:
            os.close(fd);scope["closedDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True;raise
    def acquire(name,flags,parent=None):
        fd=os.open(name,flags|os.O_CLOEXEC,dir_fd=parent);owned.append(fd)
        need(not os.get_inheritable(fd),"cloexec")
        return fd
    def write_fixture(parent,index):
        fd=acquire("data",os.O_WRONLY|os.O_CREAT|os.O_EXCL|os.O_NOFOLLOW,parent)
        data=payload(index)
        need(os.write(fd,data)==len(data),"fixture_write")
        st=os.fstat(fd)
        need(stat.S_ISREG(st.st_mode) and st.st_size==len(data),"fixture_stat")
        file_ids[index]=identity(st)
        need(len(set(file_ids.values()))==len(file_ids),"distinct_fixture")
        close(fd)
    def absent(parent,name,follow):
        try:
            os.stat(name,dir_fd=parent,follow_symlinks=follow)
        except OSError as ex:
            need(ex.errno==errno.ENOENT,"missing_errno")
        else:
            raise Blocked("unexpected_present")
    def snapshot(step,link,target,lookups,missing_names):
        nonlocal compared,readlinks
        if link>=0:
            st=os.stat("link",dir_fd=dirs[link],follow_symlinks=False)
            need(stat.S_ISLNK(st.st_mode) and identity(st)==link_id,"link_identity")
            need(os.readlink("link",dir_fd=dirs[link])=="data","relative_link_text")
            readlinks+=1
            if target>=0:
                resolved=os.stat("link",dir_fd=dirs[link])
                need(stat.S_ISREG(resolved.st_mode) and identity(resolved)==file_ids[target],"resolved_identity")
        for parent,name,follow in missing_names:
            absent(dirs[parent],name,follow)
        row=[];digests=[]
        for parent,name,index in lookups:
            # The only followed path is the known synthetic relative link.
            flags=os.O_RDONLY|(0 if name=="link" else os.O_NOFOLLOW)
            fd=acquire(name,flags,dirs[parent])
            st=os.fstat(fd);data=os.read(fd,LENGTHS[index]+1)
            need(stat.S_ISREG(st.st_mode) and identity(st)==file_ids[index] and
                 st.st_size==len(data) and data==payload(index),"exact_target_readback")
            row.append(index);digests.append(digest(data));compared+=len(data)
            close(fd)
        need(link==LINKS[step] and target==TARGETS[step] and row==ROWS[step] and
             len(missing_names)==MISSING[step],"snapshot_reference")
        links.append(link);targets.append(target);rows.append(row);missing.append(len(missing_names));hashes.append(digests)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(all(f in os.supports_dir_fd for f in [os.open,os.mkdir,os.symlink,os.readlink,os.rename,os.stat,os.unlink]),"dirfd_api_unavailable")
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-relative-symlink-",dir=runner)
        root=acquire(temp.name,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW)
        os.mkdir("a",dir_fd=root);os.mkdir("b",dir_fd=root)
        dirs=[acquire(name,os.O_RDONLY|os.O_DIRECTORY|os.O_NOFOLLOW,root) for name in ("a","b")]
        need(identity(os.fstat(dirs[0]))!=identity(os.fstat(dirs[1])),"distinct_directories")
        write_fixture(dirs[0],0);write_fixture(dirs[1],1)
        os.symlink("data","link",dir_fd=dirs[0])
        link_id=identity(os.stat("link",dir_fd=dirs[0],follow_symlinks=False))
        scope["stage"]="initial"
        snapshot(0,0,0,[(0,"link",0),(0,"data",0),(1,"data",1)],[(1,"link",False)])
        scope["stage"]="relocated"
        os.rename("link","link",src_dir_fd=dirs[0],dst_dir_fd=dirs[1])
        snapshot(1,1,1,[(1,"link",1),(0,"data",0),(1,"data",1)],[(0,"link",False)])
        scope["stage"]="dangling"
        os.rename("data","saved",src_dir_fd=dirs[1],dst_dir_fd=dirs[1])
        snapshot(2,1,-1,[(0,"data",0),(1,"saved",1)],[(0,"link",False),(1,"link",True),(1,"data",False)])
        scope["stage"]="recreated_target"
        write_fixture(dirs[1],2)
        snapshot(3,1,2,[(1,"link",2),(0,"data",0),(1,"saved",1),(1,"data",2)],[(0,"link",False)])
        scope["stage"]="link_removed"
        os.unlink("link",dir_fd=dirs[1])
        snapshot(4,-1,-1,[(0,"data",0),(1,"saved",1),(1,"data",2)],[(0,"link",False),(1,"link",False)])
        need(matches(links,targets,rows,missing,hashes,compared) and readlinks==4,"exact_reference")
        scope.update({"observedLinkLocations":links,"observedResolvedTargets":targets,
            "observedRows":rows,"observedMissingChecks":missing,"observedImageSha256":hashes,
            "comparedBytes":compared,"readbacks":sum(map(len,rows)),"fixtureBytes":sum(LENGTHS),
            "missingChecks":sum(missing),"readlinkChecks":readlinks,"renameCalls":2,"unlinkCalls":1,
            "linkIdentityPreservedVerified":True,"relativeResolutionVerified":True,
            "danglingLinkVerified":True,"recreatedTargetVerified":True,
            "unlinkTargetSurvivalVerified":True,"cloexecVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_symlink_api_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(owned[:]):
            try:
                close(fd)
            except OSError:
                scope["cleanupError"]=True
        if temp is not None:
            try:
                temp.cleanup();scope["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError:
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=(scope["closedDescriptors"]==21 and
            scope["temporaryDirectoryRetired"] and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_relative_symlink_oracle_pass",hostRelativeSymlinkVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostRelativeSymlinkVerified"] else 1)
    else:
        sys.exit(2)
