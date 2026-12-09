#!/usr/bin/env python3
"""Positive posix_spawn file actions with owned anonymous memory files."""
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
from pathlib import Path

SIZES=[97,83,101]
SEEDS=[17,53,89]
OFFSETS=[11,17,5]
PLAN=[[0,23,90],[1,31,165]]
ROWS=[[11,17,5],[34,17,28],[34,48,59]]
CHILD="""import os, stat, sys
seed, n, start, out_start, size, out_size, mask = map(int, sys.argv[1:])
def need(ok):
    if not ok: sys.exit(19)
a,b=os.fstat(0),os.fstat(1)
need(stat.S_ISREG(a.st_mode) and stat.S_ISREG(b.st_mode))
need((a.st_dev,a.st_ino)!=(b.st_dev,b.st_ino))
need(a.st_size==size and b.st_size==out_size)
need(os.get_inheritable(0) and os.get_inheritable(1))
need(os.lseek(0,0,os.SEEK_CUR)==start and os.lseek(1,0,os.SEEK_CUR)==out_start)
expected=bytes((seed+31*i)%251+1 for i in range(start,start+n))
got=os.read(0,n)
need(got==expected)
need(os.write(1,bytes(v^mask for v in got))==n)
need(os.lseek(0,0,os.SEEK_CUR)==start+n and os.lseek(1,0,os.SEEK_CUR)==out_start+n)
need(os.fstat(0).st_size==size and os.fstat(1).st_size==out_size)
"""
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def reference():
    images=[bytearray(data(seed,n)) for seed,n in zip(SEEDS,SIZES)]
    offsets=OFFSETS.copy();rows=[];children=[]
    def snap():
        rows.append([offsets.copy(),[sha(img) for img in images]])
    snap()
    for src,n,mask in PLAN:
        start=offsets[src];out_start=offsets[2]
        need(start+n<=SIZES[src] and out_start+n<=SIZES[2],"bounded_ranges")
        incoming=bytes(images[src][start:start+n]);outgoing=bytes(v^mask for v in incoming)
        images[2][out_start:out_start+n]=outgoing
        offsets[src]+=n;offsets[2]+=n
        children.append([src,n,mask,start,out_start,sha(incoming),sha(outgoing)])
        snap()
    return dict(expectedPlan=PLAN,expectedSnapshots=rows,expectedChildren=children,
        expectedSpawnCalls=2,expectedReapedChildren=2,expectedDup2Actions=4,expectedCloseActions=6,
        expectedFullReadbacks=9,expectedComparedBytes=sum(SIZES)*len(rows),expectedChildInputBytes=54,
        expectedChildOutputBytes=54,expectedClosedDescriptors=3)
def self_test():
    r=reference();rows=r["expectedSnapshots"];children=r["expectedChildren"]
    need([x[0] for x in rows]==ROWS,"exact_offsets")
    need([x[0] for x in children]==[0,1],"source_switch")
    need([x[1] for x in children]==[23,31],"lengths")
    need([x[3] for x in children]==[11,17],"source_starts")
    need([x[4] for x in children]==[5,28],"output_starts")
    need(all(row[1][:2]==rows[0][1][:2] for row in rows),"unchanged_input_images")
    need(len({row[1][2] for row in rows})==3,"distinct_output_images")
    need(all(c[5]!=c[6] for c in children),"transformed_payload")
    need(r["expectedChildInputBytes"]==r["expectedChildOutputBytes"]==sum(x[1] for x in children)==54,"child_byte_counts")
    need(r["expectedFullReadbacks"]==9 and r["expectedComparedBytes"]==843,"parent_byte_counts")
    need(r["expectedDup2Actions"]==4 and r["expectedCloseActions"]==6,"file_action_counts")
    need(r["expectedSpawnCalls"]==r["expectedReapedChildren"]==2 and r["expectedClosedDescriptors"]==3,"retirement_counts")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostSpawnFileActionsExecuted=False),sort_keys=True))
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_spawn_file_actions",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostSpawnFileActionsVerified=False,androidSpawnFileActionsExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,rawDescriptorsRetained=False,
        rawInodesRetained=False,rawPidsRetained=False,rawPayloadRetained=False,rawPathsRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,closedDescriptors=0,stage="admission",outcome="host_spawn_file_actions_blocked")
    fds=[];child=None;rows=[];children=[];plans=[];exits=[]
    spawns=reaped=dups=closes=readbacks=compared=child_input=child_output=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(all(hasattr(os,k) for k in ("posix_spawn","POSIX_SPAWN_DUP2","POSIX_SPAWN_CLOSE","memfd_create","MFD_CLOEXEC")),"required_apis")
        need(bool(sys.executable) and os.path.isabs(sys.executable),"runner_interpreter")
        ref=reference();r["stage"]="owned_setup"
        images=[bytearray(data(seed,n)) for seed,n in zip(SEEDS,SIZES)]
        for i,img in enumerate(images):
            fd=os.memfd_create("black-spawn-fixture",os.MFD_CLOEXEC);fds.append(fd)
            need(fd>=3,"owned_nonstandard_descriptor")
            need(os.write(fd,img)==len(img),"exact_initial_write")
            need(os.lseek(fd,OFFSETS[i],os.SEEK_SET)==OFFSETS[i],"initial_offset")
        def identity(fd):
            s=os.fstat(fd);need(stat.S_ISREG(s.st_mode),"regular_memfd")
            return s.st_dev,s.st_ino,s.st_size,s.st_mode,s.st_uid,s.st_gid
        ids=[identity(fd) for fd in fds]
        need(len(set(fds))==3 and len({x[:2] for x in ids})==3,"distinct_owned_files")
        flags=[(fcntl.fcntl(fd,fcntl.F_GETFL),fcntl.fcntl(fd,fcntl.F_GETFD)) for fd in fds]
        need(all(df&fcntl.FD_CLOEXEC for _,df in flags),"parent_cloexec")
        def snapshot():
            nonlocal compared,readbacks
            need([identity(fd) for fd in fds]==ids,"unchanged_identity_metadata")
            need([(fcntl.fcntl(fd,fcntl.F_GETFL),fcntl.fcntl(fd,fcntl.F_GETFD)) for fd in fds]==flags,"unchanged_parent_flags")
            before=[os.lseek(fd,0,os.SEEK_CUR) for fd in fds];hashes=[]
            for fd,img in zip(fds,images):
                actual=os.pread(fd,len(img),0)
                need(actual==img,"exact_full_image")
                readbacks+=1;compared+=len(actual);hashes.append(sha(actual))
            need([os.lseek(fd,0,os.SEEK_CUR) for fd in fds]==before,"pread_preserved_offsets")
            row=[before,hashes];need(row==ref["expectedSnapshots"][len(rows)],"exact_snapshot");rows.append(row)
        snapshot()
        for i,(src,n,mask) in enumerate(PLAN):
            r["stage"]="spawn_"+str(i)
            offsets=rows[-1][0];start=offsets[src];out_start=offsets[2]
            incoming=bytes(images[src][start:start+n]);outgoing=bytes(v^mask for v in incoming)
            actions=[(os.POSIX_SPAWN_DUP2,fds[src],0),(os.POSIX_SPAWN_DUP2,fds[2],1)]
            actions.extend((os.POSIX_SPAWN_CLOSE,fd) for fd in fds)
            args=[sys.executable,"-I","-S","-c",CHILD]+[str(v) for v in [SEEDS[src],n,start,out_start,SIZES[src],SIZES[2],mask]]
            child=os.posix_spawn(sys.executable,args,{"LANG":"C"},file_actions=actions);spawns+=1;dups+=2;closes+=3
            need(child>0 and child!=os.getpid(),"owned_distinct_child")
            pid,status=os.waitpid(child,0)
            need(pid==child,"owned_reap_identity");child=None;reaped+=1
            need(os.WIFEXITED(status),"normal_child_exit")
            code=os.WEXITSTATUS(status);exits.append(code);need(code==0,"child_oracle_exit")
            images[2][out_start:out_start+n]=outgoing
            children.append([src,n,mask,start,out_start,sha(incoming),sha(outgoing)])
            child_input+=n;child_output+=n;plans.append([src,n,mask]);snapshot()
        need(rows==ref["expectedSnapshots"] and children==ref["expectedChildren"] and plans==PLAN,"exact_observation")
        need([spawns,reaped,dups,closes,readbacks,compared,child_input,child_output]==[2,2,4,6,9,843,54,54] and exits==[0,0],"exact_accounting")
        r.update(childFileActionsVerified=True,exactChildInputConfirmedByExit=True,exactOutputReadbackVerified=True,
            independentInputOffsetsVerified=True,sharedOutputOffsetVerified=True,unchangedParentFlagsIdentityVerified=True,
            normalChildExitsVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_spawn_os_error",errno=ex.errno)
    finally:
        if child is not None:
            try:
                os.waitpid(child,0)
            except OSError: r["cleanupError"]=True
            child=None
        for fd in reversed(fds):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and r["closedDescriptors"]==3 and reaped==spawns
    r.update(observedPlan=plans,observedSnapshots=rows,observedChildren=children,childExitCodes=exits,spawnCalls=spawns,
        reapedChildren=reaped,dup2Actions=dups,closeActions=closes,fullReadbacks=readbacks,comparedBytes=compared,
        childInputBytes=child_input,childOutputBytes=child_output)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_spawn_file_actions_oracle_pass",hostSpawnFileActionsVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostSpawnFileActionsVerified"] else 1)
    else: sys.exit(2)
