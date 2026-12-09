#!/usr/bin/env python3
"""Independent FIONREAD on an owned regular file, with separate and duplicate OFDs."""
import array
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
import termios
from pathlib import Path

ACTIONS=[["snap",0],["read",0],["snap",1],["pread",0],["snap",2],
         ["truncate",0],["snap",3],["patch",0],["snap",4],["seek",0],
         ["snap",5],["truncate",1],["snap",6],["read",1],["snap",7],
         ["read",2],["snap",8]]
READS=[[0,13,13],[2,12,12],[2,1,0]]
PREAD=[2,5,7]
TRUNCATES=[131,83]
PATCH=[2,101,19,73]
SEEK=[1,40]
SIZES=[97,97,97,131,131,131,83,83,83]
OFFSETS=[[11,11,71],[24,24,71],[24,24,71],[24,24,71],[24,24,71],
         [40,40,71],[40,40,71],[40,40,83],[40,40,83]]
PENDING=[[86,86,26],[73,73,26],[73,73,26],[107,107,60],[107,107,60],
         [91,91,60],[43,43,12],[43,43,0],[43,43,0]]

class Blocked(Exception): pass

def need(ok,why):
    if not ok: raise Blocked(why)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()

def reference():
    image=data(17,97); offsets=[11,11,71]
    snaps=[]; results=[]; compared=0
    for kind,i in ACTIONS:
        if kind=="snap":
            snaps.append([len(image),list(offsets),[len(image)-x for x in offsets],sha(image)])
            compared+=2*len(image)
        elif kind=="read":
            slot,n,want=READS[i]; begin=offsets[slot]; got=image[begin:begin+n]
            need(len(got)==want,"reference_read")
            offsets[slot]+=len(got)
            if slot in (0,1): offsets[1-slot]=offsets[slot]
            results.append([kind,i,len(got),sha(got)]);compared+=len(got)
        elif kind=="pread":
            slot,begin,n=PREAD; got=image[begin:begin+n]
            need(len(got)==n,"reference_pread")
            results.append([kind,i,len(got),sha(got)]);compared+=len(got)
        elif kind=="truncate":
            size=TRUNCATES[i]; image=image[:size]+bytes(max(0,size-len(image)))
        elif kind=="patch":
            slot,begin,n,seed=PATCH; image=image[:begin]+data(seed,n)+image[begin+n:]
        elif kind=="seek":
            slot,off=SEEK;offsets[0]=offsets[1]=off
    return dict(expectedActions=ACTIONS,expectedSnapshots=snaps,expectedReadResults=results,
        expectedIoctlCalls=3*len(snaps),expectedFullReadbacks=2*len(snaps),
        expectedComparedBytes=compared,expectedReadCalls=3,expectedPreadCalls=1,
        expectedTruncateCalls=2,expectedPatchCalls=1,expectedSeekCalls=1,
        expectedClosedDescriptors=3)

def self_test():
    r=reference(); s=r["expectedSnapshots"]; results=r["expectedReadResults"]
    need(len(ACTIONS)==17,"actions")
    need([x[0] for x in s]==SIZES,"sizes")
    need([x[1] for x in s]==OFFSETS,"offsets")
    need([x[2] for x in s]==PENDING,"pending")
    need([x[2] for x in results]==[13,7,12,0],"read_sizes")
    need(s[0][3]==s[1][3]==s[2][3],"read_preserves_image")
    need(s[3][3]!=s[4][3] and s[4][3]==s[5][3],"patch_and_seek")
    need(s[6][3]==s[7][3]==s[8][3],"eof_image")
    need(r["expectedIoctlCalls"]==27 and r["expectedFullReadbacks"]==18,"views")
    need(r["expectedComparedBytes"]==1898,"bytes")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=10,hostFileFionreadExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_regular_file_fionread",
        run=os.environ.get("GITHUB_RUN_ID","local"),sourceRevision=os.environ.get("GITHUB_SHA","local"),
        hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,hostFileFionreadVerified=False,
        androidFileFionreadExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,
        historicalRootCauseVerified=False,externalNetworkUsed=False,privateAssetsUsed=False,
        permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,beyondEofOffsetTested=False,deniedOperationsTested=False,
        timingPerformanceVerified=False,rawPathsRetained=False,rawDescriptorsRetained=False,
        rawInodesRetained=False,rawPayloadRetained=False,cleanupError=False,
        allOwnedObjectsRetired=False,temporaryDirectoryRetired=False,closedDescriptors=0,
        stage="admission",outcome="host_file_fionread_blocked")
    fds=[]; temp=None; snaps=[]; observed=[]; results=[]; calls=full=compared=0
    reads=preads=truncs=patches=seeks=0
    image=data(17,97); ref=reference()
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(getattr(termios,"FIONREAD",None)==0x541b and array.array("i").itemsize==4,"ioctl_abi")
        r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-owned-fionread-")
        path=os.path.join(temp.name,"fixture")
        fds.append(os.open(path,os.O_CREAT|os.O_EXCL|os.O_RDWR|os.O_CLOEXEC,0o600))
        need(os.write(fds[0],image)==len(image),"initial_write")
        fds.append(os.dup(fds[0]))
        fds.append(os.open(path,os.O_RDWR|os.O_CLOEXEC))
        need(len(set(fds))==3 and all(not os.get_inheritable(fd) for fd in fds),"owned_descriptors")
        ident=os.fstat(fds[0])
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        need(stat.S_ISREG(ident.st_mode),"regular_file")
        need(os.lseek(fds[0],11,os.SEEK_SET)==11 and os.lseek(fds[2],71,os.SEEK_SET)==71,"initial_offsets")
        def offsets(): return [os.lseek(fd,0,os.SEEK_CUR) for fd in fds]
        for kind,i in ACTIONS:
            r["stage"]=kind+"_"+str(i)
            if kind=="snap":
                want=ref["expectedSnapshots"][i]; off=offsets()
                need(len(image)==want[0] and off==want[1],"snapshot_size_offset")
                counts=[]
                for fd in fds:
                    st=os.fstat(fd)
                    need((st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)==
                         (ident.st_dev,ident.st_ino,ident.st_mode,ident.st_uid,ident.st_gid)
                         and st.st_size==len(image),"same_file_metadata")
                    buf=array.array("i",[-12345]);rc=fcntl.ioctl(fd,termios.FIONREAD,buf,True);calls+=1
                    need(rc==0 and offsets()==off,"ioctl_nonmutating")
                    counts.append(buf[0])
                need(counts==want[2],"exact_pending")
                hashes=[]
                for slot in (0,2):
                    got=os.pread(fds[slot],len(image),0);full+=1;compared+=len(got)
                    need(got==image and offsets()==off,"full_image_and_offsets")
                    hashes.append(sha(got))
                need(hashes==[want[3],want[3]],"image_digest")
                snaps.append([len(image),off,counts,hashes[0]])
            elif kind=="read":
                slot,n,want=READS[i]; before=offsets();got=os.read(fds[slot],n);reads+=1;compared+=len(got)
                need(len(got)==want and got==image[before[slot]:before[slot]+n],"exact_sequential_read")
                results.append([kind,i,len(got),sha(got)])
            elif kind=="pread":
                slot,begin,n=PREAD;before=offsets();got=os.pread(fds[slot],n,begin);preads+=1;compared+=len(got)
                need(len(got)==n and got==image[begin:begin+n] and offsets()==before,"positioned_read")
                results.append([kind,i,len(got),sha(got)])
            elif kind=="truncate":
                size=TRUNCATES[i];before=offsets();os.ftruncate(fds[2],size);truncs+=1
                need(offsets()==before,"truncate_offsets")
                image=image[:size]+bytes(max(0,size-len(image)))
            elif kind=="patch":
                slot,begin,n,seed=PATCH;before=offsets();payload=data(seed,n)
                need(os.pwrite(fds[slot],payload,begin)==n and offsets()==before,"positioned_patch")
                patches+=1;image=image[:begin]+payload+image[begin+n:]
            elif kind=="seek":
                slot,off=SEEK;need(os.lseek(fds[slot],off,os.SEEK_SET)==off,"duplicate_seek");seeks+=1
            observed.append([kind,i])
        need(observed==ACTIONS and snaps==ref["expectedSnapshots"] and results==ref["expectedReadResults"],"complete_observations")
        need([calls,full,compared,reads,preads,truncs,patches,seeks]==[27,18,1898,3,1,2,1,1],"exact_accounting")
        need([fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]==flags and all(not os.get_inheritable(fd) for fd in fds),"unchanged_flags")
        r.update(exactPendingVerified=True,duplicateOffsetSharingVerified=True,independentOffsetsVerified=True,
            nonmutatingIoctlVerified=True,extensionAndShrinkVerified=True,positionedIoPreservedOffsets=True,
            exactEofVerified=True,unchangedMetadataAndFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_file_fionread_api_error",errno=ex.errno)
    finally:
        for fd in reversed(fds):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=True
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedDescriptors"]==3 and r["temporaryDirectoryRetired"] and not r["cleanupError"])
    r.update(observedActions=observed,observedSnapshots=snaps,observedReadResults=results,
        ioctlCalls=calls,fullReadbacks=full,comparedBytes=compared,readCalls=reads,preadCalls=preads,
        truncateCalls=truncs,patchCalls=patches,seekCalls=seeks)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_file_fionread_oracle_pass",hostFileFionreadVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostFileFionreadVerified"] else 1)
    else: sys.exit(2)
