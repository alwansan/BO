#!/usr/bin/env python3
"""Owned Linux directory descriptors across rename and name reuse."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

LENGTHS=[97,61,43]
SEEDS=[17,59,113]
ROWS=[[0,0],[0,0],[0,0,1,1],[2,2,0,1],[0,1]]
DIRS=[[0],[0],[0,1],[0,1],[0,1]]
MISSING=[0,1,0,2,2]
COMPARED=1106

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
    names={"a":0}
    entries={0:{"data":0}}
    rows=[];dirs=[];missing=[]
    def snap(lookups,absent):
        row=[]
        for ref,name in lookups:
            row.append(entries[names[ref] if isinstance(ref,str) else ref][name])
        for ref,name in absent:
            assert name not in entries.get(names.get(ref) if isinstance(ref,str) else ref,{})
        rows.append(row);dirs.append(list(names.values()) if len(names)==1 else [names["moved"],names["a"]])
        missing.append(len(absent))
    snap([(0,"data"),("a","data")],[])
    names["moved"]=names.pop("a")
    snap([(0,"data"),("moved","data")],[("a","data")])
    names["a"]=1;entries[1]={"data":1}
    snap([(0,"data"),("moved","data"),(1,"data"),("a","data")],[])
    entries[0]["extra"]=2
    snap([(0,"extra"),("moved","extra"),(0,"data"),(1,"data")],[(1,"extra"),("a","extra")])
    del entries[names["moved"]]["extra"]
    snap([(0,"data"),(1,"data")],[(0,"extra"),("moved","extra")])
    return rows,dirs,missing

def expected_hashes(rows):
    return [[digest(payload(i)) for i in row] for row in rows]

def matches(rows,dirs,missing,hashes,compared):
    return (rows==ROWS and dirs==DIRS and missing==MISSING and
            hashes==expected_hashes(ROWS) and compared==COMPARED)

def self_test():
    rows,dirs,missing=model();hashes=expected_hashes(rows)
    assert rows==ROWS
    assert dirs==DIRS
    assert missing==MISSING
    assert len(rows)==len(dirs)==len(missing)==5
    assert sum(map(len,rows))==14
    assert sum(missing)==5
    assert sum(LENGTHS)==201
    assert [sum(LENGTHS[i] for i in row) for row in rows]==[194,194,316,244,158]
    assert sum(LENGTHS[i] for row in rows for i in row)==COMPARED
    assert hashes[2][0]==hashes[2][1]!=hashes[2][2]==hashes[2][3]
    assert hashes[3][0]==hashes[3][1] and hashes[4]==[hashes[2][0],hashes[2][2]]
    assert matches(rows,dirs,missing,hashes,COMPARED)
    assert not matches(rows,dirs,missing,hashes,COMPARED-1)
    assert not matches(rows,dirs,missing,hashes[:-1]+[[hashes[4][0],hashes[4][0]]],COMPARED)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostDirfdRenameExecuted":False,"expectedRows":rows,"expectedDirectoryIdentities":dirs,
        "expectedMissingChecks":missing,"expectedImageSha256":hashes,"expectedComparedBytes":COMPARED,
        "expectedFullReadbacks":14,"expectedFixtureBytes":201,"expectedClosedDescriptors":20},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_dirfd_rename",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostDirfdRenameVerified":False,"androidDirfdRenameExecuted":False,"emulatorExecuted":False,
        "guestBootObserved":False,"nativeArm64Verified":False,"physicalPhonePairVerified":False,
        "sharedGameplayVerified":False,"historicalRootCauseVerified":False,"externalNetworkUsed":False,
        "privateAssetsUsed":False,"permissionsChanged":False,"packageInstallAttempted":False,
        "sdkProvisionAttempted":False,"crossFilesystemTested":False,"concurrentRenameTested":False,
        "symlinkResolutionTested":False,"crashPersistenceTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPathsRetained":False,"rawPayloadRetained":False,
        "cleanupError":False,"allOwnedObjectsRetired":False,"temporaryDirectoryRetired":False,
        "closedDescriptors":0,"stage":"admission","outcome":"host_dirfd_rename_blocked"}
    owned=[];temp=None;rows=[];dirs=[];missing=[];hashes=[];compared=0
    file_ids={};directory_ids=[]
    def identity(s):
        return (s.st_dev,s.st_ino)
    def close(fd):
        owned.remove(fd)
        try:
            os.close(fd);scope["closedDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True
            raise
    def acquire(name,flags,parent=None):
        fd=os.open(name,flags|os.O_CLOEXEC|os.O_NOFOLLOW,dir_fd=parent);owned.append(fd)
        need(not os.get_inheritable(fd),"descriptor_cloexec")
        return fd
    def directory(name,parent=None):
        fd=acquire(name,os.O_RDONLY|os.O_DIRECTORY,parent)
        need(stat.S_ISDIR(os.fstat(fd).st_mode),"directory_type")
        return fd
    def write_fixture(parent,name,index):
        fd=acquire(name,os.O_WRONLY|os.O_CREAT|os.O_EXCL,parent)
        data=payload(index)
        need(os.write(fd,data)==len(data),"fixture_write")
        st=os.fstat(fd)
        need(stat.S_ISREG(st.st_mode) and st.st_size==len(data),"fixture_type_size")
        file_ids[index]=identity(st)
        need(len(set(file_ids.values()))==len(file_ids),"distinct_fixture_identity")
        close(fd)
    def snapshot(step,lookups,absent,dir_lookups):
        nonlocal compared
        observed=[];digests=[];drow=[]
        for fd,parent,name in dir_lookups:
            actual=identity(os.fstat(fd))
            target=os.stat(name,dir_fd=parent,follow_symlinks=False)
            need(stat.S_ISDIR(target.st_mode) and identity(target)==actual and actual in directory_ids,"directory_identity")
            drow.append(directory_ids.index(actual))
        for parent,name in absent:
            try:
                os.stat(name,dir_fd=parent,follow_symlinks=False)
            except OSError as ex:
                need(ex.errno==errno.ENOENT,"missing_errno")
            else:
                raise Blocked("unexpected_path_present")
        for parent,name,index in lookups:
            fd=acquire(name,os.O_RDONLY,parent)
            st=os.fstat(fd)
            need(stat.S_ISREG(st.st_mode) and identity(st)==file_ids[index],"file_identity")
            data=os.read(fd,LENGTHS[index]+1)
            need(data==payload(index) and st.st_size==len(data),"file_image")
            compared+=len(data);observed.append(index);digests.append(digest(data));close(fd)
        need(observed==ROWS[step] and drow==DIRS[step] and len(absent)==MISSING[step],"snapshot_reference")
        rows.append(observed);dirs.append(drow);missing.append(len(absent));hashes.append(digests)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(all(f in os.supports_dir_fd for f in [os.open,os.mkdir,os.rename,os.stat,os.unlink]),"dirfd_api_unavailable")
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-dirfd-rename-",dir=runner)
        root=directory(temp.name)
        os.mkdir("a",dir_fd=root);old=directory("a",root)
        directory_ids.append(identity(os.fstat(old)))
        write_fixture(old,"data",0)
        scope["stage"]="initial"
        snapshot(0,[(old,"data",0),(root,"a/data",0)],[],[(old,root,"a")])
        scope["stage"]="rename"
        os.rename("a","moved",src_dir_fd=root,dst_dir_fd=root)
        snapshot(1,[(old,"data",0),(root,"moved/data",0)],[(root,"a/data")],[(old,root,"moved")])
        scope["stage"]="name_reuse"
        os.mkdir("a",dir_fd=root);new=directory("a",root)
        directory_ids.append(identity(os.fstat(new)))
        need(directory_ids[0]!=directory_ids[1],"distinct_directory_identity")
        write_fixture(new,"data",1)
        both=[(old,root,"moved"),(new,root,"a")]
        snapshot(2,[(old,"data",0),(root,"moved/data",0),(new,"data",1),(root,"a/data",1)],[],both)
        scope["stage"]="relative_create"
        write_fixture(old,"extra",2)
        snapshot(3,[(old,"extra",2),(root,"moved/extra",2),(old,"data",0),(new,"data",1)],
                 [(new,"extra"),(root,"a/extra")],both)
        scope["stage"]="relative_unlink"
        os.unlink("moved/extra",dir_fd=root)
        snapshot(4,[(old,"data",0),(new,"data",1)],[(old,"extra"),(root,"moved/extra")],both)
        need(matches(rows,dirs,missing,hashes,compared),"reference_trace_mismatch")
        scope.update({"observedRows":rows,"observedDirectoryIdentities":dirs,"observedMissingChecks":missing,
            "observedImageSha256":hashes,"comparedBytes":compared,"fullReadbacks":sum(map(len,rows)),
            "fixtureBytes":sum(LENGTHS),"missingChecks":sum(missing),"renameCalls":1,"unlinkCalls":1,
            "renamedDirectoryIdentityVerified":True,"oldNameReuseIsolationVerified":True,
            "relativeCreateVerified":True,"relativeUnlinkVerified":True,"cloexecVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_dirfd_api_error";scope["errno"]=ex.errno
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
        scope["allOwnedObjectsRetired"]=(scope["closedDescriptors"]==20 and
            scope["temporaryDirectoryRetired"] and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_dirfd_rename_oracle_pass",hostDirfdRenameVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostDirfdRenameVerified"] else 1)
    else:
        sys.exit(2)
