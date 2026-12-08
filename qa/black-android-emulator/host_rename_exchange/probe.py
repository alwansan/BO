#!/usr/bin/env python3
"""Owned same-directory Linux renameat2 exchange; name and open-object identity."""
import ctypes
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

RENAME_EXCHANGE=2
LENGTHS=[137,89]
OFFSETS=[17,29]
ORDERS=[[0,1],[1,0],[1,0],[0,1]]
PATCH_AT=41
PATCH_SIZE=31

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def reference():
    a=bytes((19*i+37)%251+1 for i in range(LENGTHS[0]))
    b=bytes((53*i+11)%251+1 for i in range(LENGTHS[1]))
    patch=bytes((71*i+5)%251+1 for i in range(PATCH_SIZE))
    changed=a[:PATCH_AT]+patch+a[PATCH_AT+PATCH_SIZE:]
    return [[a,b],[a,b],[changed,b],[changed,b]],patch

def digest(data):
    return hashlib.sha256(data).hexdigest()

def expected_rows():
    images,_=reference()
    return [pair+[pair[i] for i in order] for pair,order in zip(images,ORDERS)]

def matches(rows,orders,sizes,offsets,links):
    return rows==expected_rows() and orders==ORDERS and sizes==[LENGTHS+[LENGTHS[i] for i in order] for order in ORDERS] and offsets==[OFFSETS+[0,0]]*4 and links==[[1,1,1,1]]*4

def self_test():
    images,patch=reference()
    rows=expected_rows()
    sizes=[list(map(len,row)) for row in rows]
    offsets=[OFFSETS+[0,0]]*4
    links=[[1,1,1,1]]*4
    assert sizes==[[137,89,137,89],[137,89,89,137],[137,89,89,137],[137,89,137,89]]
    assert images[0]==images[1] and images[2]==images[3]
    assert images[2][0][41:72]==patch and len(patch)==31
    assert images[2][0][:41]==images[0][0][:41] and images[2][0][72:]==images[0][0][72:]
    assert images[2][1]==images[0][1]
    assert rows[1][2:]==list(reversed(rows[1][:2])) and rows[3][2:]==rows[3][:2]
    assert sum(map(sum,sizes))==1808
    assert matches(rows,ORDERS,sizes,offsets,links)
    assert not matches(rows,[ORDERS[0]]*4,sizes,offsets,links)
    assert not matches(rows[:1]+[rows[0]]+rows[2:],ORDERS,sizes,offsets,links)
    assert not matches(rows,ORDERS,sizes,offsets[:2]+[[18,29,0,0]]+offsets[3:],links)
    assert not matches(rows,ORDERS,sizes,offsets,links[:3]+[[1,1,0,1]])
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":12,"hostRenameExchangeExecuted":False,
        "expectedOrders":ORDERS,"expectedSizeRows":sizes,"expectedOffsetRows":offsets,"expectedLinkRows":links,
        "expectedImageSha256":[[digest(x) for x in row] for row in rows],
        "expectedComparedBytes":1808,"expectedExchangeCalls":2,"expectedPatchBytes":31,"expectedClosedDescriptors":11},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_rename_exchange",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostRenameExchangeVerified":False,
        "androidRenameExchangeExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "concurrentObserverAtomicityVerified":False,"crossFilesystemTested":False,"crashPersistenceTested":False,
        "timingPerformanceVerified":False,"rawPathsRetained":False,"rawInodesRetained":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"cleanupError":False,
        "allOwnedObjectsRetired":False,"temporaryDirectoryRetired":False,"closedDescriptors":0,
        "stage":"admission","outcome":"host_rename_exchange_blocked"}
    temp=None; owned=[]; persistent=[]; rows=[]; orders=[]; sizes=[]; offsets=[]; links=[]; calls=0
    images,patch=reference()
    expected=expected_rows()
    def identity(fd):
        s=os.fstat(fd)
        need(stat.S_ISREG(s.st_mode),"regular_file_identity")
        return (s.st_dev,s.st_ino)
    def close_owned(fd):
        try:
            os.close(fd)
            scope["closedDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True
        finally:
            owned.remove(fd)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-exchange-",dir=runner)
        d=os.open(temp.name,os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC)
        owned.append(d)
        names=[b"left.bin",b"right.bin"]
        for i,name in enumerate(names):
            fd=os.open(name,os.O_CREAT|os.O_EXCL|os.O_RDWR|os.O_CLOEXEC,0o600,dir_fd=d)
            owned.append(fd);persistent.append(fd)
            need(os.write(fd,images[0][i])==LENGTHS[i],"short_initial_write")
            need(os.lseek(fd,OFFSETS[i],os.SEEK_SET)==OFFSETS[i],"initial_offset")
        identities=[identity(fd) for fd in persistent]
        need(identities[0]!=identities[1],"distinct_objects")
        libc=ctypes.CDLL(None,use_errno=True)
        rename=getattr(libc,"renameat2",None)
        need(rename is not None,"renameat2_unavailable")
        rename.argtypes=[ctypes.c_int,ctypes.c_char_p,ctypes.c_int,ctypes.c_char_p,ctypes.c_uint]
        rename.restype=ctypes.c_int
        def exchange():
            nonlocal calls
            rc=rename(d,names[0],d,names[1],RENAME_EXCHANGE)
            if rc!=0:
                raise OSError(ctypes.get_errno(),"owned_exchange_failed")
            calls+=1
        def snapshot():
            fresh=[]
            try:
                for name in names:
                    fd=os.open(name,os.O_RDONLY|os.O_CLOEXEC|os.O_NOFOLLOW,dir_fd=d)
                    owned.append(fd);fresh.append(fd)
                stage=len(rows)
                fds=persistent+fresh
                ids=[identity(fd) for fd in fds]
                need(ids[:2]==identities and all(x in identities for x in ids[2:]),"unknown_object")
                order=[identities.index(x) for x in ids[2:]]
                ss=[os.fstat(fd) for fd in fds]
                data=[os.pread(fd,s.st_size,0) for fd,s in zip(fds,ss)]
                sz=[s.st_size for s in ss]
                off=[os.lseek(fd,0,os.SEEK_CUR) for fd in fds]
                lk=[s.st_nlink for s in ss]
                need(order==ORDERS[stage] and data==expected[stage] and sz==list(map(len,expected[stage])) and off==OFFSETS+[0,0] and lk==[1]*4,"identity_image_offset_link_mismatch")
                rows.append(data);orders.append(order);sizes.append(sz);offsets.append(off);links.append(lk)
            finally:
                for fd in reversed(fresh):
                    close_owned(fd)
        scope["stage"]="initial";snapshot()
        scope["stage"]="exchange";exchange();snapshot()
        scope["stage"]="rewrite_open_object"
        need(os.pwrite(persistent[0],patch,PATCH_AT)==PATCH_SIZE,"short_patch")
        snapshot()
        scope["stage"]="exchange_back";exchange();snapshot()
        need(calls==2 and matches(rows,orders,sizes,offsets,links),"reference_trace_mismatch")
        scope.update({"observedOrders":orders,"observedSizeRows":sizes,"observedOffsetRows":offsets,"observedLinkRows":links,
            "observedImageSha256":[[digest(x) for x in row] for row in rows],
            "expectedImageSha256":[[digest(x) for x in row] for row in expected],
            "comparedBytes":sum(len(x) for row in rows for x in row),"exchangeCalls":calls,"patchBytes":PATCH_SIZE,
            "distinctOwnedObjectsVerified":True,"nameExchangeVerified":True,"persistentIdentityVerified":True,
            "bothNamesRemainPresentVerified":True,"independentOffsetsPreservedVerified":True,
            "openObjectRewriteFollowsNewNameVerified":True,"secondExchangeRestoresNamesVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_file_os_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(owned[:]):
            close_owned(fd)
        if temp is not None:
            try:
                temp.cleanup();scope["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError:scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=not scope["cleanupError"] and scope["closedDescriptors"]==11 and scope["temporaryDirectoryRetired"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_rename_exchange_oracle_pass","hostRenameExchangeVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostRenameExchangeVerified"] else 1)
    else:
        sys.exit(2)
