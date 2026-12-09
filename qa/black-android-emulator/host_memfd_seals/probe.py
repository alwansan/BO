#!/usr/bin/env python3
"""Observe cumulative Linux memfd seals using only permitted operations."""
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
from pathlib import Path

A_SIZE,B_SIZE=97,83
OFFSETS=[11,11,29]
MASKS=[[0,0,0],[2,2,0],[6,6,0],[6,6,0],[14,14,0],[15,15,0]]
ACTIONS=[["seal",0,2],["seal",1,4],["patch",1,19,23],["seal",1,8],["seal",0,1]]
COMPARED=1662

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def digest(b):
    return hashlib.sha256(b).hexdigest()

def model():
    a=data(17,A_SIZE); b=data(59,B_SIZE)
    patch=data(113,23)
    updated=a[:19]+patch+a[42:]
    images=[a,a,a,updated,updated,updated]
    return [[x,x,b] for x in images]

def reference():
    images=model()
    hashes=[[digest(x) for x in row] for row in images]
    return dict(expectedActions=ACTIONS,expectedMasks=MASKS,
        expectedOffsets=[OFFSETS]*6,expectedSizes=[[97,97,83]]*6,
        expectedImageSha256=hashes,expectedComparedBytes=COMPARED,
        expectedFullReadbacks=18,expectedSealCalls=4,expectedPatchBytes=23,
        expectedClosedDescriptors=3)

def self_test():
    images=model(); ref=reference(); h=ref["expectedImageSha256"]
    assert len(images)==6
    assert all(len(r)==3 for r in images)
    assert all([len(x) for x in r]==[97,97,83] for r in images)
    assert all(r[0]==r[1] for r in images)
    assert all(r[2]==images[0][2] for r in images)
    assert images[2][0][:19]==images[3][0][:19]
    assert images[3][0][19:42]==data(113,23)
    assert images[2][0][42:]==images[3][0][42:]
    assert images[2][0]!=images[3][0]
    assert h[0]==h[1]==h[2] and h[3]==h[4]==h[5]
    assert MASKS==[[0,0,0],[2,2,0],[6,6,0],[6,6,0],[14,14,0],[15,15,0]]
    assert all((x[0]&y[0])==x[0] for x,y in zip(MASKS,MASKS[1:]))
    assert sum(len(x) for r in images for x in r)==1662
    assert len(ACTIONS)==5 and sum(x[0]=="seal" for x in ACTIONS)==4
    print(json.dumps(dict(ref,oracleSelfTestPassed=True,fixtureAssertions=14,hostMemfdSealsExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_memfd_seals",
        run=os.environ.get("GITHUB_RUN_ID","local"),sourceRevision=os.environ.get("GITHUB_SHA","local"),
        hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,hostMemfdSealsVerified=False,
        androidMemfdSealsExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,
        historicalRootCauseVerified=False,externalNetworkUsed=False,privateAssetsUsed=False,
        permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        deniedOperationsTested=False,mappedFileTested=False,concurrentMutationTested=False,
        crashPersistenceTested=False,timingPerformanceVerified=False,rawDescriptorsRetained=False,
        rawInodesRetained=False,rawPayloadRetained=False,cleanupError=False,
        allOwnedObjectsRetired=False,closedDescriptors=0,stage="admission",
        outcome="host_memfd_seals_blocked")
    owned=[]; masks=[]; offsets=[]; sizes=[]; hashes=[]; actions=[]
    compared=0; calls=0; patch_bytes=0; images=model()
    def ident(s): return (s.st_dev,s.st_ino)
    def add(fd):
        owned.append(fd)
        need(not os.get_inheritable(fd),"cloexec")
        return fd
    def snap(i):
        nonlocal compared
        m=[]; o=[]; z=[]; h=[]
        for j,fd in enumerate(fds):
            st=os.fstat(fd); initial=initial_stats[j]
            need(ident(st)==ident(initial) and stat.S_ISREG(st.st_mode) and
                 (st.st_mode,st.st_uid,st.st_gid)==(initial.st_mode,initial.st_uid,initial.st_gid),"identity_mode_owner")
            need(fcntl.fcntl(fd,fcntl.F_GETFL)==flags[j],"status_flags")
            m.append(fcntl.fcntl(fd,fcntl.F_GET_SEALS))
            got=os.pread(fd,st.st_size+1,0)
            need(got==images[i][j],"exact_image")
            compared+=len(got);z.append(st.st_size);h.append(digest(got))
            o.append(os.lseek(fd,0,os.SEEK_CUR))
        need(m==MASKS[i] and o==OFFSETS and z==[97,97,83],"seal_offset_size")
        masks.append(m);offsets.append(o);sizes.append(z);hashes.append(h)
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(hasattr(os,"memfd_create") and hasattr(os,"MFD_ALLOW_SEALING") and hasattr(os,"MFD_CLOEXEC"),"memfd_unavailable")
        names=["F_ADD_SEALS","F_GET_SEALS","F_SEAL_SEAL","F_SEAL_SHRINK","F_SEAL_GROW","F_SEAL_WRITE"]
        need(all(hasattr(fcntl,n) for n in names),"seal_api_unavailable")
        need([getattr(fcntl,n) for n in names[2:]]==[1,2,4,8],"seal_constant_abi")
        r["stage"]="owned_setup"
        create_flags=os.MFD_CLOEXEC|os.MFD_ALLOW_SEALING
        a=add(os.memfd_create("black-seal-a",create_flags))
        b=add(os.memfd_create("black-seal-b",create_flags))
        need(os.write(a,images[0][0])==97 and os.write(b,images[0][2])==83,"fixture_write")
        d=add(os.dup(a));fds=[a,d,b]
        initial_stats=[os.fstat(fd) for fd in fds]
        need(ident(initial_stats[0])==ident(initial_stats[1])!=ident(initial_stats[2]),"owned_identity")
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        need(os.lseek(a,11,os.SEEK_SET)==11 and os.lseek(b,29,os.SEEK_SET)==29,"initial_offsets")
        snap(0)
        for step,op in enumerate(ACTIONS):
            r["stage"]="operation_"+str(step)
            if op[0]=="seal":
                need(fcntl.fcntl(fds[op[1]],fcntl.F_ADD_SEALS,op[2])==0,"add_seal")
                calls+=1
            else:
                patch=data(113,op[3])
                got=os.pwrite(fds[op[1]],patch,op[2])
                need(got==op[3],"allowed_patch")
                patch_bytes+=got
            actions.append(op)
            snap(step+1)
        ref=reference()
        need(hashes==ref["expectedImageSha256"] and compared==COMPARED and calls==4 and patch_bytes==23,"exact_accounting")
        r.update(observedActions=actions,observedMasks=masks,observedOffsets=offsets,observedSizes=sizes,
            observedImageSha256=hashes,comparedBytes=compared,fullReadbacks=18,sealCalls=calls,
            patchBytes=patch_bytes,cumulativeSealsVerified=True,duplicateVisibilityVerified=True,
            separateObjectIsolationVerified=True,writeBeforeWriteSealVerified=True,
            finalSealMaskVerified=True,unchangedOffsetsSizeModeOwnerFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_memfd_api_error",errno=ex.errno)
    finally:
        for fd in reversed(owned):
            try:
                os.close(fd);r["closedDescriptors"]+=1
            except OSError:
                r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedDescriptors"]==3 and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_memfd_seals_oracle_pass",hostMemfdSealsVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":
        self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostMemfdSealsVerified"] else 1)
    else:
        sys.exit(2)
