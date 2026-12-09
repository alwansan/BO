#!/usr/bin/env python3
"""Positive owned POSIX named shared-memory unlink/recreate lifetime."""
import ctypes as C
import fcntl
import hashlib
import json
import mmap
import os
import platform
import stat
import sys
import uuid
from pathlib import Path

SIZE=256
# generation, alias, offset, length, seed
WRITES=[[0,0,11,37,17],[1,1,73,53,41],[0,0,111,19,67],[1,0,5,23,89],[0,1,141,29,113]]
VIEW_COUNTS=[4,4,2,6,6,4]
class Blocked(Exception):pass
def need(ok,reason):
    if not ok:raise Blocked(reason)
def data(seed,n):return bytes((seed+31*i)%251+1 for i in range(n))
def sha(buf):return hashlib.sha256(buf).hexdigest()
def reference():
    old=bytearray(SIZE);new=bytearray(SIZE);images=[old,new]
    rows=[[sha(old)]]
    def apply(i):
        g,alias,offset,n,seed=WRITES[i]
        need(g in (0,1) and alias in (0,1) and 0<=offset<offset+n<=SIZE,"valid_write")
        images[g][offset:offset+n]=data(seed,n)
    apply(0);rows.append([sha(old)]);rows.append([sha(old)])
    rows.append([sha(old),sha(new)])
    apply(1);apply(2);rows.append([sha(old),sha(new)])
    apply(3);apply(4);rows.append([sha(old),sha(new)])
    return dict(expectedWrites=WRITES,expectedImageRows=rows,expectedViewCounts=VIEW_COUNTS,
        expectedCreateCalls=2,expectedReopenCalls=2,expectedUnlinkCalls=2,expectedTruncateCalls=2,
        expectedMappingCalls=4,expectedCloseCalls=4,expectedUnmapCalls=4,expectedSnapshots=6,
        expectedMappingViews=18,expectedDescriptorViews=8,expectedComparedBytes=SIZE*sum(VIEW_COUNTS),
        expectedWrittenBytes=sum(x[3] for x in WRITES),expectedIdentityChecks=2,expectedDistinctGenerationChecks=1)
def self_test():
    r=reference()
    rows=r["expectedImageRows"]
    need(len(rows)==6 and [len(x) for x in rows]==[1,1,1,2,2,2],"snapshot_shapes")
    need(rows[0][0]==sha(bytes(SIZE)) and rows[3][1]==rows[0][0],"zero_images")
    need(rows[0][0]!=rows[1][0] and rows[1][0]==rows[2][0]==rows[3][0],"old_lifetime")
    need(rows[4][0]!=rows[3][0] and rows[4][1]!=rows[3][1],"two_generation_writes")
    need(rows[5][0]!=rows[4][0] and rows[5][1]!=rows[4][1] and rows[5][0]!=rows[5][1],"post_close_writes")
    need(r["expectedViewCounts"]==[4,4,2,6,6,4],"view_counts")
    need(r["expectedMappingViews"]==2*(1+1+1+2+2+2) and r["expectedDescriptorViews"]==2*(1+1+1+1),"view_partitions")
    need(r["expectedComparedBytes"]==6656 and r["expectedWrittenBytes"]==161,"byte_counts")
    need(r["expectedCreateCalls"]==r["expectedReopenCalls"]==r["expectedUnlinkCalls"]==r["expectedTruncateCalls"]==2,"generation_counts")
    need(r["expectedMappingCalls"]==r["expectedCloseCalls"]==r["expectedUnmapCalls"]==4,"retirement_counts")
    need(r["expectedIdentityChecks"]==2 and r["expectedDistinctGenerationChecks"]==1,"identity_counts")
    need(all(len(x)==64 for row in rows for x in row),"digests")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostNamedShmExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_named_shm",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostNamedShmVerified=False,androidNamedShmExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,crossProcessTested=False,
        rawNamesRetained=False,rawAddressesRetained=False,rawInodesRetained=False,rawDescriptorsRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,stage="admission",outcome="host_named_shm_blocked")
    name=None;linked=False;unlink=None;fds={};maps={};identities=[];expected={};observed_writes=[];rows=[];counts=[]
    creates=reopens=unlinks=truncates=mappings=closes=unmaps=mapviews=fdviews=compared=written=ids=distinct=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        libc=C.CDLL(None,use_errno=True)
        open_shm=libc.shm_open;open_shm.argtypes=[C.c_char_p,C.c_int,C.c_uint];open_shm.restype=C.c_int
        unlink=libc.shm_unlink;unlink.argtypes=[C.c_char_p];unlink.restype=C.c_int
        def positive(v):
            if v<0:raise OSError(C.get_errno(),"owned shm call")
            return v
        ref=reference();name=("/black-shm-"+uuid.uuid4().hex).encode()
        def meta(fd):
            st=os.fstat(fd);need(stat.S_ISREG(st.st_mode) and st.st_size==SIZE,"owned_size_type")
            need(fcntl.fcntl(fd,fcntl.F_GETFD)&fcntl.FD_CLOEXEC,"cloexec")
            need(os.lseek(fd,0,os.SEEK_CUR)==0,"unchanged_offset")
            return (st.st_dev,st.st_ino)
        def create(g):
            nonlocal linked,creates,reopens,truncates,mappings,ids,distinct
            need(not linked,"new_owned_generation")
            fd=positive(open_shm(name,os.O_CREAT|os.O_EXCL|os.O_RDWR|os.O_CLOEXEC,0o600))
            linked=True;fds[(g,0)]=fd;creates+=1
            os.ftruncate(fd,SIZE);truncates+=1
            alias=positive(open_shm(name,os.O_RDWR|os.O_CLOEXEC,0))
            fds[(g,1)]=alias;reopens+=1
            identity=meta(fd);need(alias!=fd and meta(alias)==identity,"same_generation_identity");ids+=1
            if identities:
                need(identity!=identities[0],"distinct_live_generation");distinct+=1
            identities.append(identity)
            for slot in (0,1):
                maps[(g,slot)]=mmap.mmap(fds[(g,slot)],SIZE,flags=mmap.MAP_SHARED,prot=mmap.PROT_READ|mmap.PROT_WRITE);mappings+=1
            expected[g]=bytearray(SIZE)
        def retire_name_and_fds(g):
            nonlocal linked,unlinks,closes
            need(linked,"owned_name");positive(unlink(name));linked=False;unlinks+=1
            for slot in (0,1):
                key=(g,slot);os.close(fds[key]);del fds[key];closes+=1
        def write(i):
            nonlocal written
            g,slot,off,n,seed=WRITES[i];payload=data(seed,n)
            maps[(g,slot)][off:off+n]=payload
            expected[g][off:off+n]=payload
            observed_writes.append(WRITES[i]);written+=n
        def snapshot():
            nonlocal mapviews,fdviews,compared
            row=[];before=mapviews+fdviews
            for g,image in sorted(expected.items()):
                for slot in (0,1):
                    actual=maps[(g,slot)][:]
                    need(actual==image,"exact_mapping_image");mapviews+=1;compared+=SIZE
                    key=(g,slot)
                    if key in fds:
                        fd=fds[key];need(meta(fd)==identities[g],"stable_identity")
                        actual_fd=os.pread(fd,SIZE,0);need(actual_fd==image and os.lseek(fd,0,os.SEEK_CUR)==0,"exact_descriptor_image")
                        fdviews+=1;compared+=SIZE
                row.append(sha(actual))
            need(row==ref["expectedImageRows"][len(rows)],"exact_image_digests")
            count=mapviews+fdviews-before;need(count==VIEW_COUNTS[len(rows)],"exact_view_count")
            rows.append(row);counts.append(count)
        r["stage"]="old_generation";create(0);snapshot();write(0);snapshot()
        r["stage"]="old_unlinked";retire_name_and_fds(0);snapshot()
        r["stage"]="new_generation";create(1);snapshot()
        write(1);write(2);snapshot()
        r["stage"]="both_unlinked";retire_name_and_fds(1);write(3);write(4);snapshot()
        need(rows==ref["expectedImageRows"] and counts==VIEW_COUNTS and observed_writes==WRITES,"exact_observations")
        need([creates,reopens,unlinks,truncates,mappings,closes,mapviews,fdviews,compared,written,ids,distinct]==[2,2,2,2,4,4,18,8,6656,161,2,1],"exact_accounting")
        r.update(zeroInitializationVerified=True,sameGenerationAliasVisibilityVerified=True,distinctGenerationIdentityVerified=True,
            oldMappingSurvivesUnlinkAndCloseVerified=True,newGenerationIsolationVerified=True,bothMappingsSurviveCloseVerified=True,exactImagesVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:r["failureCategory"]=str(ex)
    except (OSError,AttributeError,ValueError) as ex:r.update(failureCategory="owned_named_shm_api_error",errno=getattr(ex,"errno",None))
    finally:
        if linked and unlink is not None:
            if unlink(name)==0:linked=False
            else:r["cleanupError"]=True
        for key,m in list(maps.items()):
            try:m.close();unmaps+=1;del maps[key]
            except (OSError,BufferError):r["cleanupError"]=True
        for key,fd in list(fds.items()):
            try:os.close(fd);closes+=1;del fds[key]
            except OSError:r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not linked and not maps and not fds and closes==4 and unmaps==4 and not r["cleanupError"]
    r.update(observedWrites=observed_writes,observedImageRows=rows,observedViewCounts=counts,createCalls=creates,reopenCalls=reopens,
        unlinkCalls=unlinks,truncateCalls=truncates,mappingCalls=mappings,closeCalls=closes,unmapCalls=unmaps,snapshots=len(rows),
        mappingViews=mapviews,descriptorViews=fdviews,comparedBytes=compared,writtenBytes=written,identityChecks=ids,distinctGenerationChecks=distinct)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_named_shm_oracle_pass",hostNamedShmVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test":self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostNamedShmVerified"] else 1)
    else:sys.exit(2)
