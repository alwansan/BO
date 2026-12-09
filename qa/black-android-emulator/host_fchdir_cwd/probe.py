#!/usr/bin/env python3
"""Positive fchdir cwd identity and relative lookup, in one dedicated process."""
import fcntl
import hashlib
import json
import os
import platform
import stat
import sys
import tempfile
from pathlib import Path

# Logical directories: root=0, first=1, second=2. No raw paths or identities retained.
SPECS=[[0,17,29],[1,53,47],[2,89,61]]
ACTIONS=[["cwd",0],["snap",0],["cwd",1],["snap",1],["rename",0],
         ["snap",2],["retire",0],["cwd",2],["snap",3],["cwd",3],
         ["snap",4],["cwd",0],["snap",5]]
CWD_SLOTS=[0,1,2,3,0]
VIEWS=[0,1,1,2,1,0]
NAMES=[0,1,3,2,3,0]
# Handle slots root, first, second, dup(first); root's parent not inspected.
PARENTS=[-1,0,0,0,0,-1]
class Blocked(Exception): pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def ident(st): return (st.st_dev,st.st_ino)

def reference():
    current=None; renamed=False; retired=False; rows=[]; calls=[]
    for kind,i in ACTIONS:
        if kind=="cwd":
            need(not(i==1 and retired),"retired_reference")
            current=[0,1,2,1][i];calls.append(i)
        elif kind=="rename":
            need(current==1 and not renamed,"rename_reference");renamed=True
        elif kind=="retire":
            need(current==1 and renamed and not retired,"retire_reference");retired=True
        else:
            need(i==len(rows),"snapshot_order")
            _,seed,n=SPECS[current]
            name=3 if current==1 and renamed else current
            rows.append([current,name,-1 if current==0 else 0,n,sha(data(seed,n))])
    return dict(expectedActions=ACTIONS,expectedCwdSlots=calls,expectedSnapshots=rows,
        expectedFchdirCalls=len(calls),expectedRenameCalls=1,expectedEarlyCloses=1,
        expectedRelativeReads=len(rows),expectedComparedBytes=sum(x[3] for x in rows),
        expectedClosedDirectoryDescriptors=5,expectedClosedReadDescriptors=6,
        expectedClosedSetupDescriptors=3)

def self_test():
    r=reference();rows=r["expectedSnapshots"]
    need(len(ACTIONS)==13,"actions")
    need(r["expectedCwdSlots"]==CWD_SLOTS,"cwd_slots")
    need([x[0] for x in rows]==VIEWS,"identity_order")
    need([x[1] for x in rows]==NAMES,"name_order")
    need([x[2] for x in rows]==PARENTS,"parent_order")
    need([x[3] for x in rows]==[29,47,47,61,47,29],"read_sizes")
    need(rows[1][4]==rows[2][4]==rows[4][4],"renamed_identity")
    need(rows[0][4]==rows[5][4] and len({x[4] for x in rows})==3,"distinct_payloads")
    need(r["expectedComparedBytes"]==260 and r["expectedRelativeReads"]==6,"exact_totals")
    need(r["expectedClosedDirectoryDescriptors"]==5 and r["expectedClosedReadDescriptors"]==6 and r["expectedClosedSetupDescriptors"]==3,"cleanup_counts")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=10,hostFchdirCwdExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_fchdir_cwd",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostFchdirCwdVerified=False,androidFchdirCwdExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,concurrentMutationTested=False,multithreadedCwdTested=False,deniedOperationsTested=False,
        chrootTested=False,unlinkedCwdTested=False,timingPerformanceVerified=False,rawPathsRetained=False,
        rawDescriptorsRetained=False,rawInodesRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,initialCwdRestored=False,temporaryDirectoryRetired=False,
        closedDirectoryDescriptors=0,closedReadDescriptors=0,closedSetupDescriptors=0,
        stage="admission",outcome="host_fchdir_cwd_blocked")
    initial=None;initial_id=None;dirs=[];temp=None;live_read=None;live_setup=None
    observed=[];rows=[];calls=[];renames=early=compared=0;ref=reference()
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(hasattr(os,"fchdir") and os.rename in os.supports_dir_fd and os.open in os.supports_dir_fd,"directory_api")
        r["stage"]="owned_setup"
        # Save only an initial cwd handle and identity; never open a file there.
        initial=os.open(".",os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC);initial_id=ident(os.fstat(initial))
        temp=tempfile.TemporaryDirectory(prefix="black-owned-cwd-")
        root=os.path.realpath(temp.name)
        os.mkdir(os.path.join(root,"first"));os.mkdir(os.path.join(root,"second"))
        for path in (root,os.path.join(root,"first"),os.path.join(root,"second")):
            dirs.append(os.open(path,os.O_RDONLY|os.O_DIRECTORY|os.O_CLOEXEC))
        dirs.append(os.dup(dirs[1]))
        ids=[ident(os.fstat(fd)) for fd in dirs]
        flags=[fcntl.fcntl(fd,fcntl.F_GETFL) for fd in dirs]
        need(len(set(ids[:3]))==3 and ids[1]==ids[3] and initial_id not in ids,"directory_identities")
        need(all(stat.S_ISDIR(os.fstat(fd).st_mode) and not os.get_inheritable(fd) for fd in dirs+[initial]),"directory_flags")
        for slot,seed,n in SPECS:
            live_setup=os.open("marker",os.O_WRONLY|os.O_CREAT|os.O_EXCL|os.O_CLOEXEC,0o600,dir_fd=dirs[slot])
            need(os.write(live_setup,data(seed,n))==n and not os.get_inheritable(live_setup),"marker_setup")
            os.close(live_setup);live_setup=None;r["closedSetupDescriptors"]+=1
        names=[root,os.path.join(root,"first"),os.path.join(root,"second"),os.path.join(root,"renamed")]
        for kind,i in ACTIONS:
            r["stage"]=kind+"_"+str(i)
            if kind=="cwd":
                need(dirs[i] is not None,"live_directory")
                os.fchdir(dirs[i]);calls.append(i)
                need(ident(os.stat("."))==ids[i],"cwd_identity")
            elif kind=="rename":
                need(ident(os.stat("."))==ids[1],"rename_current_directory")
                os.rename("first","renamed",src_dir_fd=dirs[0],dst_dir_fd=dirs[0]);renames+=1
                need(ident(os.stat("."))==ids[1] and os.getcwd()==names[3],"rename_cwd_identity")
            elif kind=="retire":
                need(dirs[1] is not None and ident(os.stat("."))==ids[1],"early_close_current")
                os.close(dirs[1]);dirs[1]=None;early+=1;r["closedDirectoryDescriptors"]+=1
                need(ident(os.stat("."))==ids[3],"cwd_survives_descriptor_close")
            else:
                slot,name,parent,n,digest=ref["expectedSnapshots"][i]
                need(ident(os.stat("."))==ids[slot] and os.getcwd()==names[name],"snapshot_cwd")
                if parent>=0: need(ident(os.stat(".."))==ids[parent],"owned_parent")
                live_read=os.open("marker",os.O_RDONLY|os.O_CLOEXEC)
                got=os.read(live_read,n+1)
                need(got==data(SPECS[slot][1],n) and sha(got)==digest and os.read(live_read,1)==b"" and
                     not os.get_inheritable(live_read),"relative_marker_exact_eof")
                os.close(live_read);live_read=None;r["closedReadDescriptors"]+=1
                compared+=len(got);rows.append([slot,name,parent,len(got),sha(got)])
                need(all(fcntl.fcntl(fd,fcntl.F_GETFL)==flags[j] and not os.get_inheritable(fd) for j,fd in enumerate(dirs) if fd is not None),"unchanged_flags")
            observed.append([kind,i])
        need(observed==ACTIONS and calls==CWD_SLOTS and rows==ref["expectedSnapshots"] and
             renames==early==1 and compared==260,"exact_accounting")
        r.update(exactCwdIdentityVerified=True,relativeLookupVerified=True,ownedParentVerified=True,
            renamedCwdContinuityVerified=True,retiredDescriptorCwdContinuityVerified=True,
            duplicateFchdirVerified=True,distinctDirectoriesVerified=True,exactMarkerEofVerified=True,
            unchangedDirectoryFlagsVerified=True,cloexecVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_fchdir_api_error",errno=ex.errno)
    finally:
        if initial is not None:
            try:
                os.fchdir(initial)
                r["initialCwdRestored"]=ident(os.stat("."))==initial_id
                if not r["initialCwdRestored"]: r["cleanupError"]=True
            except OSError: r["cleanupError"]=True
        if live_read is not None:
            try: os.close(live_read);r["closedReadDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if live_setup is not None:
            try: os.close(live_setup);r["closedSetupDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        for fd in [x for x in reversed(dirs) if x is not None]+([initial] if initial is not None else []):
            try: os.close(fd);r["closedDirectoryDescriptors"]+=1
            except OSError: r["cleanupError"]=True
        if temp is not None:
            try: temp.cleanup();r["temporaryDirectoryRetired"]=True
            except OSError: r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["initialCwdRestored"] and r["temporaryDirectoryRetired"] and
            not r["cleanupError"] and r["closedDirectoryDescriptors"]==5 and
            r["closedReadDescriptors"]==6 and r["closedSetupDescriptors"]==3)
    r.update(observedActions=observed,observedCwdSlots=calls,observedSnapshots=rows,
        fchdirCalls=len(calls),renameCalls=renames,earlyCloses=early,relativeReads=len(rows),comparedBytes=compared)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_fchdir_cwd_oracle_pass",hostFchdirCwdVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostFchdirCwdVerified"] else 1)
    else: sys.exit(2)
