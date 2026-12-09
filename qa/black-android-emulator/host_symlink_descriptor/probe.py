#!/usr/bin/env python3
"""Owned symlink O_PATH descriptor lifetime and bounded readlinkat."""
import ctypes as C
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

TEXT=[b"alpha",b"beta-long"]
CAPS=[3,32]
BUFFER=40
SENTINEL=0xa5
VIEWS=[["old-fd","original-name"],["old-fd","moved-name"],
       ["old-fd","moved-name","new-fd","original-name"],
       ["old-fd","new-fd","original-name"],["old-fd","new-fd"]]
GROUPS=[[0,0],[0,0],[0,0,1,1],[0,1,1],[0,1]]
LINKS=[[1,1],[1,1],[1,1,1,1],[0,1,1],[0,0]]
LENGTHS=[[5,5],[5,5],[5,5,9,9],[5,9,9],[5,9]]

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def digest(b): return hashlib.sha256(b).hexdigest()

def expected_buffer(text,cap):
    prefix=text[:cap]
    return prefix+bytes([SENTINEL])*(BUFFER-len(prefix))

def reference():
    return dict(expectedViews=VIEWS,expectedIdentityGroups=GROUPS,expectedLinkCounts=LINKS,
        expectedSizes=LENGTHS,expectedReadCounts=[[[min(len(TEXT[g]),c) for c in CAPS] for g in row] for row in GROUPS],
        expectedBufferSha256=[[[digest(expected_buffer(TEXT[g],c)) for c in CAPS] for g in row] for row in GROUPS],
        expectedReadlinkCalls=26,expectedMetadataViews=13,expectedPayloadBytes=124,expectedComparedBytes=1040,
        expectedClosedDescriptors=3)

def self_test():
    ref=reference();flat=[g for row in GROUPS for g in row]
    assert len(VIEWS)==5 and len(GROUPS)==5
    assert [len(row) for row in VIEWS]==[2,2,4,3,2]
    assert [len(row) for row in GROUPS]==[2,2,4,3,2]
    assert flat.count(0)==8 and flat.count(1)==5
    assert all(0<c<BUFFER for c in CAPS)
    assert CAPS[0]<min(map(len,TEXT)) and CAPS[1]>max(map(len,TEXT))
    assert LENGTHS==[[len(TEXT[g]) for g in row] for row in GROUPS]
    assert LINKS==[[1,1],[1,1],[1,1,1,1],[0,1,1],[0,0]]
    assert all(len(expected_buffer(t,c))==BUFFER for t in TEXT for c in CAPS)
    assert all(expected_buffer(t,c)[:min(len(t),c)]==t[:c] for t in TEXT for c in CAPS)
    assert all(expected_buffer(t,c)[min(len(t),c):]==bytes([SENTINEL])*(BUFFER-min(len(t),c)) for t in TEXT for c in CAPS)
    assert sum(min(len(TEXT[g]),c) for g in flat for c in CAPS)==124
    assert len(flat)*len(CAPS)==26 and 26*BUFFER==1040
    assert ref["expectedMetadataViews"]==len(flat)==13
    print(json.dumps(dict(ref,oracleSelfTestPassed=True,fixtureAssertions=14,hostSymlinkDescriptorExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_symlink_descriptor",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostSymlinkDescriptorVerified=False,androidSymlinkDescriptorExecuted=False,emulatorExecuted=False,
        guestBootObserved=False,nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,
        historicalRootCauseVerified=False,externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,
        packageInstallAttempted=False,sdkProvisionAttempted=False,deniedOperationsTested=False,externalTargetAccessed=False,
        concurrentMutationTested=False,crossFilesystemTested=False,crashPersistenceTested=False,timingPerformanceVerified=False,
        rawDescriptorsRetained=False,rawInodesRetained=False,rawPathsRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,temporaryDirectoryRetired=False,closedDescriptors=0,
        stage="admission",outcome="host_symlink_descriptor_blocked")
    owned=[];temp=None;ids=[];flags={};views=[];groups=[];links=[];sizes=[];counts=[];hashes=[]
    calls=0;metadata=0;payload=0;compared=0
    def add(fd):
        owned.append(fd);need(not os.get_inheritable(fd),"cloexec");return fd
    def ident(s): return (s.st_dev,s.st_ino)
    def open_link(name):
        fd=add(os.open(name,os.O_PATH|os.O_NOFOLLOW|os.O_CLOEXEC,dir_fd=root))
        st=os.fstat(fd);need(stat.S_ISLNK(st.st_mode),"symlink_descriptor")
        flag=fcntl.fcntl(fd,fcntl.F_GETFL)
        need(flag&os.O_PATH==os.O_PATH,"opath_status")
        flags[fd]=flag;ids.append(ident(st));return fd
    def snap(i,spec):
        nonlocal calls,metadata,payload,compared
        v=[];g=[];l=[];z=[];cc=[];hh=[]
        for label,fd,path,group in spec:
            st=os.fstat(fd) if not path else os.stat(path,dir_fd=fd,follow_symlinks=False)
            need(stat.S_ISLNK(st.st_mode) and ident(st)==ids[group],"link_identity")
            if not path:
                need(fcntl.fcntl(fd,fcntl.F_GETFL)==flags[fd] and not os.get_inheritable(fd),"unchanged_descriptor_flags")
            v.append(label);g.append(ids.index(ident(st)));l.append(st.st_nlink);z.append(st.st_size);metadata+=1
            observed=[];digests=[]
            for cap in CAPS:
                b=(C.c_ubyte*BUFFER)(*([SENTINEL]*BUFFER))
                n=readlinkat(fd,path,C.byref(b),cap)
                if n<0: raise OSError(C.get_errno(),"readlinkat")
                expected=expected_buffer(TEXT[group],cap);actual=bytes(b)
                need(n==min(cap,len(TEXT[group])) and actual==expected,"exact_bounded_link_buffer")
                observed.append(n);digests.append(digest(actual));calls+=1;payload+=n;compared+=len(actual)
            cc.append(observed);hh.append(digests)
        need(v==VIEWS[i] and g==GROUPS[i] and l==LINKS[i] and z==LENGTHS[i],"normalized_link_snapshot")
        views.append(v);groups.append(g);links.append(l);sizes.append(z);counts.append(cc);hashes.append(hh)
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(C.sizeof(C.c_void_p)==8 and hasattr(os,"O_PATH"),"unsupported_abi")
        libc=C.CDLL(None,use_errno=True);need(hasattr(libc,"readlinkat"),"readlinkat_unavailable")
        readlinkat=libc.readlinkat;readlinkat.argtypes=[C.c_int,C.c_char_p,C.c_void_p,C.c_size_t];readlinkat.restype=C.c_ssize_t
        runner=os.environ.get("RUNNER_TEMP");need(bool(runner) and os.path.isdir(runner),"runner_temp_unavailable")
        r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-symlink-descriptor-",dir=runner)
        root=add(os.open(temp.name,os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC))
        os.mkdir(TEXT[0],dir_fd=root);os.mkdir(TEXT[1],dir_fd=root)
        os.symlink(TEXT[0],b"link",dir_fd=root);old=open_link(b"link")
        oldfd=("old-fd",old,b"",0);orig0=("original-name",root,b"link",0);moved=("moved-name",root,b"moved",0)
        r["stage"]="initial";snap(0,[oldfd,orig0])
        r["stage"]="rename";os.rename(b"link",b"moved",src_dir_fd=root,dst_dir_fd=root);snap(1,[oldfd,moved])
        r["stage"]="replacement";os.symlink(TEXT[1],b"link",dir_fd=root);new=open_link(b"link")
        need(ids[0]!=ids[1],"distinct_link_identity")
        newfd=("new-fd",new,b"",1);orig1=("original-name",root,b"link",1)
        snap(2,[oldfd,moved,newfd,orig1])
        r["stage"]="unlink_old";os.unlink(b"moved",dir_fd=root);snap(3,[oldfd,newfd,orig1])
        r["stage"]="unlink_new";os.unlink(b"link",dir_fd=root);snap(4,[oldfd,newfd])
        ref=reference()
        need(counts==ref["expectedReadCounts"] and hashes==ref["expectedBufferSha256"] and
             calls==26 and metadata==13 and payload==124 and compared==1040,"exact_accounting")
        r.update(observedViews=views,observedIdentityGroups=groups,observedLinkCounts=links,observedSizes=sizes,
            observedReadCounts=counts,observedBufferSha256=hashes,readlinkCalls=calls,metadataViews=metadata,
            payloadBytes=payload,comparedBytes=compared,emptyPathDescriptorVerified=True,renameContinuityVerified=True,
            replacementIdentityIsolationVerified=True,unlinkedDescriptorReadbackVerified=True,
            exactTruncationAndUntouchedBufferVerified=True,unchangedDescriptorFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_symlink_descriptor_api_error",errno=ex.errno)
    finally:
        for fd in reversed(owned):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=not os.path.exists(temp.name)
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedDescriptors"]==3 and r["temporaryDirectoryRetired"] and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_symlink_descriptor_oracle_pass",hostSymlinkDescriptorVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostSymlinkDescriptorVerified"] else 1)
    else: sys.exit(2)
