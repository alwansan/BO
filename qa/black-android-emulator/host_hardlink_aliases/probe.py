#!/usr/bin/env python3
"""Owned hard links: alias identity, link count and exact shared content."""
import errno
import hashlib
import json
import os
from pathlib import Path
import platform
import stat
import sys
import tempfile

SIZE=149
NAMES=["original.bin","alias-a.bin","alias-b.bin"]
OFFSETS=[13,39]
PATCH_AT=57
PATCH_SIZE=31
PRESENCE=[[1,0,0],[1,1,0],[1,1,1],[1,1,1],[0,1,1],[0,0,1],[0,0,0]]
LINK_COUNTS=[1,2,3,3,2,1,0]
READ_COUNTS=[3,4,5,5,4,3,2]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def reference():
    initial=bytes((31*i+17)%251+1 for i in range(SIZE))
    patch=bytes((73*i+19)%251+1 for i in range(PATCH_SIZE))
    modified=initial[:PATCH_AT]+patch+initial[PATCH_AT+PATCH_SIZE:]
    images=[initial]*3+[modified]*4
    return [[image]*count for image,count in zip(images,READ_COUNTS)],patch

def digest(data):
    return hashlib.sha256(data).hexdigest()

def matches(presence,links,offsets,images):
    return presence==PRESENCE and links==[[n]*count for n,count in zip(LINK_COUNTS,READ_COUNTS)] and offsets==[OFFSETS+[0]*(count-2) for count in READ_COUNTS] and images==reference()[0]

def self_test():
    images,patch=reference()
    links=[[n]*count for n,count in zip(LINK_COUNTS,READ_COUNTS)]
    offsets=[OFFSETS+[0]*(count-2) for count in READ_COUNTS]
    assert [sum(x) for x in PRESENCE]==LINK_COUNTS
    assert [sum(x)+2 for x in PRESENCE]==READ_COUNTS
    assert sum(LINK_COUNTS)==12 and sum(READ_COUNTS)==26
    assert 3*len(PRESENCE)-sum(LINK_COUNTS)==9
    assert sum(len(x) for row in images for x in row)==3874
    assert images[0][0]==images[2][0] and images[3][0]!=images[2][0]
    assert images[3][0][57:88]==patch and len(patch)==31
    assert images[3][0][:57]==images[0][0][:57] and images[3][0][88:]==images[0][0][88:]
    assert all(all(x==row[0] and len(x)==SIZE for x in row) for row in images)
    assert matches(PRESENCE,links,offsets,images)
    assert not matches(PRESENCE[:6]+[[0,1,0]],links,offsets,images)
    assert not matches(PRESENCE,links[:2]+[[2]*5]+links[3:],offsets,images)
    assert not matches(PRESENCE,links,offsets[:4]+[[14,39,0,0]]+offsets[5:],images)
    assert not matches(PRESENCE,links,offsets,images[:6]+[[images[0][0],images[6][0]]])
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,"hostHardlinkAliasesExecuted":False,
        "expectedPresence":PRESENCE,"expectedLinkRows":links,"expectedOffsetRows":offsets,
        "expectedReadCounts":READ_COUNTS,"expectedImageSha256":[[digest(x) for x in row] for row in images],
        "expectedComparedBytes":3874,"expectedMissingNameChecks":9,"expectedClosedDescriptors":15,
        "expectedLinkCalls":2,"expectedUnlinkCalls":3,"expectedPatchBytes":31},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_hardlink_aliases",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostHardlinkAliasesVerified":False,
        "androidHardlinkAliasesExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "crossFilesystemTested":False,"concurrentObserverTested":False,"crashPersistenceTested":False,
        "physicalReclamationVerified":False,"renameTested":False,"symlinkTested":False,
        "timingPerformanceVerified":False,"rawPathsRetained":False,"rawInodesRetained":False,
        "rawDescriptorsRetained":False,"rawPayloadRetained":False,"cleanupError":False,
        "allOwnedObjectsRetired":False,"temporaryDirectoryRetired":False,"closedDescriptors":0,
        "stage":"admission","outcome":"host_hardlink_aliases_blocked"}
    temp=None;owned=[];persistent=[]
    presence=[];links=[];offsets=[];images=[]
    missing=0;link_calls=0;unlink_calls=0
    expected,patch=reference()
    def close_owned(fd):
        try:
            os.close(fd)
            scope["closedDescriptors"]+=1
        except OSError:
            scope["cleanupError"]=True
        finally:
            owned.remove(fd)
    def identity(s):
        need(stat.S_ISREG(s.st_mode),"not_regular")
        return (s.st_dev,s.st_ino)
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        runner=os.environ.get("RUNNER_TEMP")
        need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        scope["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-hardlinks-",dir=runner)
        d=os.open(temp.name,os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC)
        owned.append(d)
        a=os.open(NAMES[0],os.O_CREAT|os.O_EXCL|os.O_RDWR|os.O_CLOEXEC,0o600,dir_fd=d)
        owned.append(a);persistent.append(a)
        need(os.write(a,expected[0][0])==SIZE,"initial_write")
        b=os.open(NAMES[0],os.O_RDWR|os.O_CLOEXEC|os.O_NOFOLLOW,dir_fd=d)
        owned.append(b);persistent.append(b)
        key=identity(os.fstat(a))
        need(identity(os.fstat(b))==key,"persistent_identity")
        for fd,position in zip(persistent,OFFSETS):
            need(os.lseek(fd,position,os.SEEK_SET)==position,"initial_offset")
        def snapshot():
            nonlocal missing
            index=len(images)
            fresh=[];seen=[]
            try:
                for name in NAMES:
                    try:
                        fd=os.open(name,os.O_RDONLY|os.O_NOFOLLOW|os.O_CLOEXEC,dir_fd=d)
                    except OSError as ex:
                        if ex.errno!=errno.ENOENT:raise
                        seen.append(0);missing+=1
                    else:
                        owned.append(fd);fresh.append(fd);seen.append(1)
                fds=persistent+fresh
                stats=[os.fstat(fd) for fd in fds]
                need(all(identity(s)==key and s.st_size==SIZE for s in stats),"alias_identity_or_size")
                row_links=[s.st_nlink for s in stats]
                row_offsets=[os.lseek(fd,0,os.SEEK_CUR) for fd in fds]
                data=[os.pread(fd,SIZE,0) for fd in fds]
                need(seen==PRESENCE[index] and row_links==[LINK_COUNTS[index]]*READ_COUNTS[index] and
                    row_offsets==OFFSETS+[0]*(READ_COUNTS[index]-2) and data==expected[index],"alias_trace_mismatch")
                presence.append(seen);links.append(row_links);offsets.append(row_offsets);images.append(data)
            finally:
                for fd in reversed(fresh):close_owned(fd)
        def link(src,dst):
            nonlocal link_calls
            os.link(NAMES[src],NAMES[dst],src_dir_fd=d,dst_dir_fd=d,follow_symlinks=False)
            link_calls+=1
        def unlink(index):
            nonlocal unlink_calls
            os.unlink(NAMES[index],dir_fd=d);unlink_calls+=1
        scope["stage"]="single_name";snapshot()
        scope["stage"]="first_alias";link(0,1);snapshot()
        scope["stage"]="alias_from_alias";link(1,2);snapshot()
        scope["stage"]="write_shared_object"
        need(os.pwrite(b,patch,PATCH_AT)==PATCH_SIZE,"short_patch");snapshot()
        scope["stage"]="remove_original";unlink(0);snapshot()
        scope["stage"]="remove_first_alias";unlink(1);snapshot()
        scope["stage"]="remove_last_alias";unlink(2);snapshot()
        need(matches(presence,links,offsets,images) and missing==9 and link_calls==2 and unlink_calls==3,"reference_trace_mismatch")
        scope.update({"observedPresence":presence,"observedLinkRows":links,"observedOffsetRows":offsets,
            "observedReadCounts":[len(row) for row in images],
            "observedImageSha256":[[digest(x) for x in row] for row in images],
            "expectedImageSha256":[[digest(x) for x in row] for row in expected],
            "comparedBytes":sum(len(x) for row in images for x in row),"missingNameChecks":missing,
            "linkCalls":link_calls,"unlinkCalls":unlink_calls,"patchBytes":PATCH_SIZE,
            "sameOwnedIdentityVerified":True,"aliasFromAliasVerified":True,"exactLinkCountsVerified":True,
            "sharedRewriteVerified":True,"independentOffsetsPreservedVerified":True,
            "remainingAliasesPreservedVerified":True,"lastUnlinkedOpenReadVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_hardlink_api_error";scope["errno"]=ex.errno
    finally:
        for fd in reversed(owned[:]):close_owned(fd)
        if temp is not None:
            try:
                temp.cleanup();scope["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError:scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=scope["closedDescriptors"]==15 and scope["temporaryDirectoryRetired"] and not scope["cleanupError"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_hardlink_aliases_oracle_pass","hostHardlinkAliasesVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostHardlinkAliasesVerified"] else 1)
    else:
        sys.exit(2)
