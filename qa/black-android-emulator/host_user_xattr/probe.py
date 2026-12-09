#!/usr/bin/env python3
"""Owned Linux user extended attribute lifecycle and file identity."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

KEYS=["user.black_fixture_alpha","user.black_fixture_beta"]
LENGTHS=[37,0,19,53,11]
SEEDS=[17,0,59,113,149]
OWNERS=[0,0,1]
OFFSETS=[11,19,23]
OPS=[[],[["create",0,0,0]],[["create",1,1,1],["create",2,0,2]],[["replace",1,0,3]],[["remove",0,1,-1],["replace",2,0,4]],[["remove",1,0,-1]],[["remove",2,0,-1]]]
STATES=[[[-1,-1],[-1,-1],[-1,-1]],[[0,-1],[0,-1],[-1,-1]],[[0,1],[0,1],[2,-1]],[[3,1],[3,1],[2,-1]],[[3,-1],[3,-1],[4,-1]],[[-1,-1],[-1,-1],[4,-1]],[[-1,-1],[-1,-1],[-1,-1]]]
ATTR_BYTES=420
FILE_BYTES=1939

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def payload(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def value(i):
    return payload(SEEDS[i],LENGTHS[i])

def digest(data):
    return hashlib.sha256(data).hexdigest()

def model():
    store=[[-1,-1],[-1,-1]]
    rows=[]
    for phase in OPS:
        for action,slot,key,index in phase:
            obj=store[OWNERS[slot]]
            assert (obj[key]==-1)==(action=="create")
            obj[key]=index
        rows.append([list(store[o]) for o in OWNERS])
    return rows

def expected_hashes(rows):
    return [[[digest(value(i)) if i>=0 else None for i in pair] for pair in row] for row in rows]

def matches(rows,hashes,compared,success,missing):
    return (rows==STATES and hashes==expected_hashes(STATES) and
            compared==ATTR_BYTES and success==16 and missing==26)

def self_test():
    rows=model()
    flat=[i for row in rows for pair in row for i in pair]
    hashes=expected_hashes(rows)
    assert rows==STATES
    assert len(rows)==7 and len(flat)==42
    assert all(row[0]==row[1] for row in rows)
    assert rows[2][0]!=rows[2][2]
    assert rows[2][0][1]==1 and value(1)==b""
    assert sum(i>=0 for i in flat)==16
    assert sum(i<0 for i in flat)==26
    assert sum(LENGTHS[i] for i in flat if i>=0)==ATTR_BYTES
    assert 7*(97+97+83)==FILE_BYTES
    assert sum(len(p) for p in OPS)==8
    assert rows[0]==rows[-1]==[[-1,-1]]*3
    assert matches(rows,hashes,ATTR_BYTES,16,26)
    assert not matches(rows,hashes,ATTR_BYTES-1,16,26)
    assert not matches(rows,hashes,ATTR_BYTES,15,27)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,
        "hostUserXattrExecuted":False,"expectedStates":rows,"expectedAttributeSha256":hashes,
        "expectedAttributeComparedBytes":ATTR_BYTES,"expectedFileComparedBytes":FILE_BYTES,
        "expectedSuccessfulGets":16,"expectedMissingGets":26,"expectedListChecks":21,
        "expectedOffsets":OFFSETS,"expectedOperations":OPS,"expectedClosedDescriptors":3},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_user_xattr",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,
        "hostUserXattrVerified":False,"androidUserXattrExecuted":False,
        "emulatorExecuted":False,"guestBootObserved":False,"nativeArm64Verified":False,
        "physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "securityAttributesTouched":False,"concurrentMutationTested":False,
        "crossFilesystemTested":False,"crashPersistenceTested":False,"timingPerformanceVerified":False,
        "rawDescriptorsRetained":False,"rawPathsRetained":False,"rawInodesRetained":False,
        "rawPayloadRetained":False,"cleanupError":False,"allOwnedObjectsRetired":False,
        "temporaryDirectoryRetired":False,"closedDescriptors":0,
        "stage":"admission","outcome":"host_user_xattr_blocked"}
    owned=[];temp=None;rows=[];hashes=[];file_hashes=[];compared=0;file_compared=0
    success=0;missing=0;lists=0;counts={"create":0,"replace":0,"remove":0}
    def ident(st):
        return (st.st_dev,st.st_ino)
    def close(fd):
        owned.remove(fd)
        try:
            os.close(fd);scope["closedDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True;raise
    def acquire(path,flags):
        fd=os.open(path,flags|os.O_CLOEXEC|os.O_NOFOLLOW)
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec")
        return fd
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(all(hasattr(os,n) for n in ["setxattr","getxattr","listxattr","removexattr","XATTR_CREATE","XATTR_REPLACE"]),"xattr_api_unavailable")
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-user-xattr-",dir=runner)
        paths=[os.path.join(temp.name,n) for n in ("a","b")]
        data=[payload(29,97),payload(71,83)]
        a=acquire(paths[0],os.O_RDWR|os.O_CREAT|os.O_EXCL)
        need(os.write(a,data[0])==len(data[0]),"fixture_a")
        alias=acquire(paths[0],os.O_RDWR)
        b=acquire(paths[1],os.O_RDWR|os.O_CREAT|os.O_EXCL)
        need(os.write(b,data[1])==len(data[1]),"fixture_b")
        fds=[a,alias,b]
        stats=[os.fstat(fd) for fd in fds]
        need(all(stat.S_ISREG(s.st_mode) for s in stats) and
             ident(stats[0])==ident(stats[1])!=ident(stats[2]),"fixture_identity")
        for fd,off in zip(fds,OFFSETS):
            need(os.lseek(fd,off,os.SEEK_SET)==off,"initial_offset")
        for step,phase in enumerate(OPS):
            scope["stage"]="phase_"+str(step)
            for action,slot,key,index in phase:
                if action=="remove":
                    os.removexattr(fds[slot],KEYS[key])
                else:
                    os.setxattr(fds[slot],KEYS[key],value(index),
                                flags=os.XATTR_CREATE if action=="create" else os.XATTR_REPLACE)
                counts[action]+=1
            row=[];hrow=[];frow=[]
            for slot,fd in enumerate(fds):
                wanted=STATES[step][slot]
                # Only inspect names from the two owned user keys; never read
                # any security, ACL, system or other unrelated attribute.
                actual_names=sorted(n for n in os.listxattr(fd) if n in KEYS)
                need(actual_names==sorted(KEYS[k] for k,i in enumerate(wanted) if i>=0),"attribute_list")
                lists+=1
                observed=[];digests=[]
                for key,index in enumerate(wanted):
                    try:
                        got=os.getxattr(fd,KEYS[key])
                    except OSError as ex:
                        need(index<0 and ex.errno==errno.ENODATA,"missing_attribute")
                        observed.append(-1);digests.append(None);missing+=1
                    else:
                        need(index>=0 and got==value(index),"attribute_value")
                        observed.append(index);digests.append(digest(got))
                        success+=1;compared+=len(got)
                row.append(observed);hrow.append(digests)
                current=os.fstat(fd);expected=data[OWNERS[slot]]
                need(ident(current)==ident(stats[slot]) and current.st_mode==stats[slot].st_mode
                     and current.st_uid==stats[slot].st_uid and current.st_gid==stats[slot].st_gid
                     and current.st_size==len(expected),"unchanged_file_metadata")
                readback=os.pread(fd,len(expected)+1,0)
                need(readback==expected and os.lseek(fd,0,os.SEEK_CUR)==OFFSETS[slot],"unchanged_file_image_offset")
                file_compared+=len(readback);frow.append(digest(readback))
            rows.append(row);hashes.append(hrow);file_hashes.append(frow)
        need(matches(rows,hashes,compared,success,missing) and file_compared==FILE_BYTES and
             lists==21 and counts=={"create":3,"replace":2,"remove":3},"exact_accounting")
        scope.update({"observedStates":rows,"observedAttributeSha256":hashes,"observedFileSha256":file_hashes,
            "attributeComparedBytes":compared,"fileComparedBytes":file_compared,
            "successfulGets":success,"missingGets":missing,"listChecks":lists,
            "observedOperations":OPS,"operationCounts":counts,"offsets":OFFSETS,
            "sameFileAttributeVisibilityVerified":True,"independentFileIsolationVerified":True,
            "zeroLengthAttributeVerified":True,"replaceRemoveVerified":True,
            "fileImageAndOffsetsUnchangedVerified":True,"fileModeOwnerUnchangedVerified":True,
            "cloexecVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_xattr_api_error";scope["errno"]=ex.errno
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
        scope["allOwnedObjectsRetired"]=(scope["closedDescriptors"]==3 and
            scope["temporaryDirectoryRetired"] and not scope["cleanupError"])
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"]:
        scope.update(stage="complete",outcome="host_user_xattr_oracle_pass",hostUserXattrVerified=True)
    return scope

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        result=execute()
        path=Path(sys.argv[1]);path.parent.mkdir(parents=True,exist_ok=True)
        data=json.dumps(result,sort_keys=True,indent=2)+"\n"
        path.write_text(data);print(data,end="")
        sys.exit(0 if result["hostUserXattrVerified"] else 1)
    else:
        sys.exit(2)
