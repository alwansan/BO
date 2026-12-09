#!/usr/bin/env python3
"""Owned O_TMPFILE objects: unnamed identity and independent data lifetime."""
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

VIEWS=[[0,1,2],[0,1,2],[0,1,2],[1,2],[2]]
WRITES=[[0,17,0,97],[1,59,0,83],[0,113,97,23],[1,149,19,13]]
SIZES=[[0,0,41],[97,83,41],[120,83,41],[83,41],[41]]
POSITIONS=[11,29,7]
LINKS=[0,0,1]
COMPARED=671

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def sha(b): return hashlib.sha256(b).hexdigest()

def model():
    c=data(197,41);a=data(17,97);b=data(59,83)
    a2=a+data(113,23);b2=b[:19]+data(149,13)+b[32:]
    return [[b"",b"",c],[a,b,c],[a2,b2,c],[b2,c],[c]]

def reference():
    images=model()
    return dict(expectedViews=VIEWS,expectedWrites=WRITES,expectedSizes=SIZES,
        expectedLinkCounts=[[LINKS[j] for j in row] for row in VIEWS],
        expectedPositions=[[POSITIONS[j] for j in row] for row in VIEWS],
        expectedImageSha256=[[sha(b) for b in row] for row in images],
        expectedVisibleEntryCounts=[1]*5,expectedUnnamedCreates=2,expectedWriteCalls=4,
        expectedWrittenBytes=216,expectedFullReadbacks=12,expectedComparedBytes=COMPARED,
        expectedClosedDescriptors=4)

def self_test():
    m=model();r=reference()
    assert len(m)==len(VIEWS)==5
    assert [[len(b) for b in row] for row in m]==SIZES
    assert [len(row) for row in m]==[3,3,3,2,1]
    assert m[0][:2]==[b"",b""]
    assert m[1][:2]==[data(17,97),data(59,83)]
    assert m[2][0][:97]==m[1][0] and m[2][0][97:]==data(113,23)
    assert m[2][1][:19]==m[1][1][:19] and m[2][1][32:]==m[1][1][32:]
    assert m[2][1][19:32]==data(149,13)
    assert m[3]==m[2][1:] and m[4]==m[3][1:]
    assert all(row[-1]==data(197,41) for row in m)
    assert r["expectedLinkCounts"]==[[0,0,1],[0,0,1],[0,0,1],[0,1],[1]]
    assert sum(x[3] for x in WRITES)==216
    assert sum(len(b) for row in m for b in row)==COMPARED and sum(map(len,m))==12
    assert r["expectedPositions"]==[[11,29,7],[11,29,7],[11,29,7],[29,7],[7]]
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=14,hostTmpfileUnnamedExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_tmpfile_unnamed",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostTmpfileUnnamedVerified=False,androidTmpfileUnnamedExecuted=False,emulatorExecuted=False,
        guestBootObserved=False,nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,
        historicalRootCauseVerified=False,externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,
        packageInstallAttempted=False,sdkProvisionAttempted=False,linkPublicationAttempted=False,
        physicalReclamationMeasured=False,concurrentMutationTested=False,crossFilesystemTested=False,
        crashPersistenceTested=False,timingPerformanceVerified=False,rawDescriptorsRetained=False,
        rawInodesRetained=False,rawPathsRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,temporaryDirectoryRetired=False,closedDescriptors=0,
        stage="admission",outcome="host_tmpfile_unnamed_blocked")
    owned=[];temp=None;fds={};identities={};metadata={};flags={}
    views=[];writes=[];sizes=[];links=[];positions=[];hashes=[];entries=[]
    created=written=full=compared=0;images=model()
    def add(fd):
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec");return fd
    def close(fd):
        owned.remove(fd)
        try: os.close(fd);r["closedDescriptors"]+=1
        except OSError: r["cleanupError"]=True;raise
    def ident(st): return (st.st_dev,st.st_ino)
    def remember(j,fd):
        fds[j]=fd;st=os.fstat(fd)
        need(stat.S_ISREG(st.st_mode) and st.st_nlink==LINKS[j],"regular_link_count")
        need(ident(st) not in identities.values(),"distinct_object")
        identities[j]=ident(st);metadata[j]=(st.st_mode,st.st_uid,st.st_gid)
        flags[j]=fcntl.fcntl(fd,fcntl.F_GETFL)
        need(os.lseek(fd,POSITIONS[j],os.SEEK_SET)==POSITIONS[j],"initial_position")
    def snap(i):
        nonlocal full,compared
        need(sorted(os.listdir(root))==["control"],"unchanged_visible_directory")
        need(ident(os.stat("control",dir_fd=root,follow_symlinks=False))==identities[2],"named_control_identity")
        row=VIEWS[i];need(sorted(fds)==row,"live_views")
        ss=[];ll=[];pp=[];hh=[]
        for j,want in zip(row,images[i]):
            fd=fds[j];st=os.fstat(fd)
            need(stat.S_ISREG(st.st_mode) and ident(st)==identities[j] and st.st_nlink==LINKS[j],"identity_link_count")
            need((st.st_mode,st.st_uid,st.st_gid)==metadata[j] and fcntl.fcntl(fd,fcntl.F_GETFL)==flags[j] and not os.get_inheritable(fd),"unchanged_metadata_flags")
            got=os.pread(fd,len(want)+1,0)
            need(got==want and st.st_size==len(got),"exact_image")
            ss.append(st.st_size);ll.append(st.st_nlink);pp.append(os.lseek(fd,0,os.SEEK_CUR));hh.append(sha(got))
            full+=1;compared+=len(got)
        need(ss==SIZES[i] and ll==[LINKS[j] for j in row] and pp==[POSITIONS[j] for j in row],"normalized_snapshot")
        views.append(list(row));sizes.append(ss);links.append(ll);positions.append(pp);hashes.append(hh);entries.append(1)
    def write_one(i):
        nonlocal written
        j,seed,off,n=WRITES[i];got=os.pwrite(fds[j],data(seed,n),off);need(got==n,"exact_write")
        written+=got;writes.append([j,seed,off,got])
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(hasattr(os,"O_TMPFILE"),"tmpfile_unavailable")
        runner=os.environ.get("RUNNER_TEMP");need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-tmpfile-",dir=runner)
        root=add(os.open(temp.name,os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC))
        c=add(os.open("control",os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_NOFOLLOW|os.O_CLOEXEC,0o600,dir_fd=root))
        need(os.write(c,data(197,41))==41,"control_write");remember(2,c)
        r["stage"]="unnamed_create"
        for j in [0,1]:
            fd=add(os.open(".",os.O_TMPFILE|os.O_EXCL|os.O_RDWR|os.O_CLOEXEC,0o600,dir_fd=root))
            remember(j,fd);created+=1
        r["stage"]="empty_snapshot";snap(0)
        r["stage"]="initial_writes";write_one(0);write_one(1);snap(1)
        r["stage"]="extension_and_patch";write_one(2);write_one(3);snap(2)
        r["stage"]="retire_first";close(fds.pop(0));snap(3)
        r["stage"]="retire_second";close(fds.pop(1));snap(4)
        ref=reference()
        need(views==VIEWS and writes==WRITES and sizes==SIZES and hashes==ref["expectedImageSha256"] and
             created==2 and written==216 and full==12 and compared==COMPARED,"exact_accounting")
        r.update(observedViews=views,observedWrites=writes,observedSizes=sizes,observedLinkCounts=links,
            observedPositions=positions,observedImageSha256=hashes,observedVisibleEntryCounts=entries,
            unnamedCreates=created,writeCalls=len(writes),writtenBytes=written,fullReadbacks=full,comparedBytes=compared,
            zeroLinkCountsVerified=True,visibleDirectoryUnchangedVerified=True,distinctUnnamedObjectsVerified=True,
            independentCloseContinuityVerified=True,extensionAndPatchVerified=True,unchangedControlVerified=True,
            unchangedPositionsMetadataFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_tmpfile_api_error",errno=ex.errno)
    finally:
        for fd in reversed(owned[:]):
            try: close(fd)
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedDescriptors"]==4 and r["temporaryDirectoryRetired"] and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_tmpfile_unnamed_oracle_pass",hostTmpfileUnnamedVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostTmpfileUnnamedVerified"] else 1)
    else: sys.exit(2)
