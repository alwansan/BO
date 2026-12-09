#!/usr/bin/env python3
"""Positive F_SETFL O_APPEND transitions on one owned file and two OFDs."""
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

TOGGLES=[[1,1],[0,0],[2,1],[2,0]]
WRITES=[[0,17,13],[2,29,9],[1,43,11],[2,59,17],[0,71,7],[2,83,5]]
SEEKS=[[1,19],[2,5]]
ACTIONS=[["snap",0],["toggle",0],["snap",1],["write",0],["snap",2],
         ["write",1],["snap",3],["seek",0],["snap",4],["toggle",1],
         ["snap",5],["write",2],["snap",6],["toggle",2],["snap",7],
         ["write",3],["snap",8],["write",4],["snap",9],["toggle",3],
         ["snap",10],["seek",1],["snap",11],["write",5],["snap",12]]
SIZES=[73,73,86,86,86,86,86,86,103,103,103,103,103]
OFFSETS=[[7,7,41],[7,7,41],[86,86,41],[86,86,50],[19,19,50],
         [19,19,50],[30,30,50],[30,30,50],[30,30,103],[37,37,103],
         [37,37,103],[37,37,5],[37,37,10]]
APPENDS=[[0,0,0],[1,1,0],[1,1,0],[1,1,0],[1,1,0],
         [0,0,0],[0,0,0],[0,0,1],[0,0,1],[0,0,1],[0,0,0],[0,0,0],[0,0,0]]
class Blocked(Exception): pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()

def reference():
    image=bytearray(data(101,73));off=[7,7,41];ap=[0,0,0]
    rows=[];writes=[];compared=appended=overwritten=0
    for kind,i in ACTIONS:
        if kind=="snap":
            need(i==len(rows),"snapshot_order")
            rows.append([len(image),list(off),list(ap),sha(image)])
            compared+=3*len(image)
        elif kind=="toggle":
            slot,value=TOGGLES[i];need(ap[slot]!=value,"changed_status")
            ap[slot]=value
            if slot<2: ap[1-slot]=value
        elif kind=="seek":
            slot,pos=SEEKS[i];off[slot]=pos
            if slot<2: off[1-slot]=pos
        else:
            slot,seed,n=WRITES[i];begin=len(image) if ap[slot] else off[slot]
            need(begin<=len(image),"bounded_write")
            extension=max(0,begin+n-len(image))
            appended+=extension;overwritten+=n-extension
            image[begin:begin+n]=data(seed,n);off[slot]=begin+n
            if slot<2: off[1-slot]=off[slot]
            writes.append([slot,begin,n,ap[slot]])
    return dict(expectedActions=ACTIONS,expectedToggles=TOGGLES,expectedWrites=writes,expectedSeeks=SEEKS,
        expectedSnapshots=rows,expectedSetflCalls=4,expectedWriteCalls=6,expectedSeekCalls=2,
        expectedFullReadbacks=39,expectedComparedBytes=compared,expectedWrittenBytes=appended+overwritten,
        expectedAppendedBytes=appended,expectedOverwrittenBytes=overwritten,expectedClosedDescriptors=3)

def self_test():
    r=reference();rows=r["expectedSnapshots"];writes=r["expectedWrites"]
    need(len(ACTIONS)==25 and len(rows)==13,"action_count")
    need([x[0] for x in rows]==SIZES,"size_sequence")
    need([x[1] for x in rows]==OFFSETS,"offset_sequence")
    need([x[2] for x in rows]==APPENDS,"status_sequence")
    need([x[1] for x in writes]==[73,41,19,86,30,5],"write_positions")
    need([x[3] for x in writes]==[1,0,0,1,0,0],"append_modes")
    need(rows[0][3]==rows[1][3] and rows[4][3]==rows[5][3],"toggle_preserves_data")
    need(rows[6][3]==rows[7][3] and rows[9][3]==rows[10][3]==rows[11][3],"toggle_seek_preserve")
    need(r["expectedFullReadbacks"]==39 and r["expectedComparedBytes"]==3531,"readback_totals")
    need(r["expectedWrittenBytes"]==62 and r["expectedAppendedBytes"]==30 and r["expectedOverwrittenBytes"]==32,"write_totals")
    need(r["expectedSetflCalls"]==4 and r["expectedSeekCalls"]==2 and r["expectedClosedDescriptors"]==3,"call_totals")
    need(all(row[1][0]==row[1][1] and row[2][0]==row[2][1] for row in rows),"duplicate_model")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostAppendStatusToggleExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_append_status_toggle",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostAppendStatusToggleVerified=False,androidAppendStatusToggleExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,concurrentWritesTested=False,appendAtomicityUnderConcurrencyTested=False,
        positionedWriteTested=False,crashPersistenceTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,
        rawPathsRetained=False,rawDescriptorsRetained=False,rawInodesRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,temporaryDirectoryRetired=False,closedDescriptors=0,
        stage="admission",outcome="host_append_status_toggle_blocked")
    fds=[];temp=None;rows=[];actions=[];toggles=[];writes=[];seeks=[]
    compared=readbacks=written=appended=overwritten=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(hasattr(fcntl,"F_SETFL") and hasattr(os,"pread"),"required_apis")
        ref=reference();image=bytearray(data(101,73))
        r["stage"]="owned_setup"
        temp=tempfile.TemporaryDirectory(prefix="black-owned-append-toggle-")
        path=os.path.join(temp.name,"fixture")
        fds.append(os.open(path,os.O_RDWR|os.O_CREAT|os.O_EXCL|os.O_CLOEXEC,0o600))
        need(os.write(fds[0],image)==len(image),"initial_write")
        fds.append(os.dup(fds[0]));fds.append(os.open(path,os.O_RDWR|os.O_CLOEXEC))
        base=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
        need(len(set(fds))==3 and not any(v&os.O_APPEND for v in base),"initial_descriptors")
        need(all((v&os.O_ACCMODE)==os.O_RDWR for v in base),"access_mode")
        st=os.fstat(fds[0]);identity=(st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)
        need(stat.S_ISREG(st.st_mode),"regular_file")
        need(os.lseek(fds[0],7,os.SEEK_SET)==7 and os.lseek(fds[2],41,os.SEEK_SET)==41,"initial_offsets")
        def offsets(): return [os.lseek(fd,0,os.SEEK_CUR) for fd in fds]
        def flags():
            actual=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in fds]
            need(all((v&~os.O_APPEND)==base[j] for j,v in enumerate(actual)) and
                 all(not os.get_inheritable(fd) for fd in fds),"unchanged_other_flags")
            return [int(bool(v&os.O_APPEND)) for v in actual]
        for kind,i in ACTIONS:
            r["stage"]=kind+"_"+str(i)
            if kind=="snap":
                off=offsets();ap=flags();digests=[]
                for fd in fds:
                    st=os.fstat(fd)
                    need((st.st_dev,st.st_ino,st.st_mode,st.st_uid,st.st_gid)==identity and st.st_size==len(image),"file_identity_size")
                    got=os.pread(fd,len(image)+1,0)
                    need(got==image,"complete_image_and_eof")
                    readbacks+=1;compared+=len(got);digests.append(sha(got))
                need(offsets()==off and flags()==ap and len(set(digests))==1,"readback_nonmutation")
                row=[len(image),off,ap,digests[0]]
                need(row==ref["expectedSnapshots"][i],"exact_snapshot");rows.append(row)
            elif kind=="toggle":
                slot,value=TOGGLES[i];before=flags();off=offsets()
                need(before[slot]!=value,"actual_transition")
                target=base[slot]|(os.O_APPEND if value else 0)
                fcntl.fcntl(fds[slot],fcntl.F_SETFL,target)
                want=list(before);want[slot]=value
                if slot<2: want[1-slot]=value
                need(flags()==want and offsets()==off,"status_sharing_no_offset_change")
                toggles.append([slot,value])
            elif kind=="seek":
                slot,pos=SEEKS[i];before=flags()
                need(os.lseek(fds[slot],pos,os.SEEK_SET)==pos and flags()==before,"seek")
                seeks.append([slot,pos])
            else:
                slot,seed,n=WRITES[i];ap=flags();off=offsets()
                begin=len(image) if ap[slot] else off[slot]
                need([slot,begin,n,ap[slot]]==ref["expectedWrites"][i],"write_admission")
                payload=data(seed,n);need(os.write(fds[slot],payload)==n,"exact_write")
                extension=max(0,begin+n-len(image));appended+=extension;overwritten+=n-extension;written+=n
                image[begin:begin+n]=payload
                want=list(off);want[slot]=begin+n
                if slot<2: want[1-slot]=begin+n
                need(offsets()==want and flags()==ap,"write_offsets_and_status")
                writes.append([slot,begin,n,ap[slot]])
            actions.append([kind,i])
        need(actions==ACTIONS and rows==ref["expectedSnapshots"] and toggles==TOGGLES and seeks==SEEKS and
             writes==ref["expectedWrites"],"complete_observation")
        need([readbacks,compared,written,appended,overwritten]==[39,3531,62,30,32],"exact_accounting")
        r.update(duplicateStatusSharingVerified=True,independentStatusIsolationVerified=True,
            appendAfterEnableVerified=True,ordinaryOverwriteAfterDisableVerified=True,
            statusChangePreservesOffsetsVerified=True,exactWritePositionsVerified=True,
            unchangedOtherFlagsVerified=True,unchangedFileIdentityVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_append_status_toggle_api_error",errno=ex.errno)
    finally:
        for fd in reversed(fds):
            try: os.close(fd);r["closedDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=True
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(not r["cleanupError"] and r["closedDescriptors"]==3 and r["temporaryDirectoryRetired"])
    r.update(observedActions=actions,observedToggles=toggles,observedWrites=writes,observedSeeks=seeks,
        observedSnapshots=rows,setflCalls=len(toggles),writeCalls=len(writes),seekCalls=len(seeks),
        fullReadbacks=readbacks,comparedBytes=compared,writtenBytes=written,appendedBytes=appended,overwrittenBytes=overwritten)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_append_status_toggle_oracle_pass",hostAppendStatusToggleVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostAppendStatusToggleVerified"] else 1)
    else: sys.exit(2)
