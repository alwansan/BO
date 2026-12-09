#!/usr/bin/env python3
"""Positive page-local mlock/munlock with process-owned VmLck accounting."""
import ctypes
import hashlib
import json
import mmap
import os
import platform
import resource
import sys
from pathlib import Path

PAGE=4096
EXTENT=3*PAGE
OPERATIONS=[["lock",0,2],["lock",1,2],["unlock",1,1],["unlock",0,1],["unlock",2,1]]
COUNTS=[0,8192,12288,8192,4096,0]
SETS=[[],[0,1],[0,1,2],[0,2],[2],[]]
class Blocked(Exception): pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def fixture(): return b"".join(data(seed,PAGE) for seed in (17,53,89))

def reference():
    content=fixture();locked=set();rows=[]
    for i in range(len(OPERATIONS)+1):
        if i:
            kind,first,count=OPERATIONS[i-1]
            pages=set(range(first,first+count))
            need(pages and pages<=set(range(3)),"owned_pages")
            if kind=="lock": locked|=pages
            else:
                need(pages<=locked,"positive_unlock")
                locked-=pages
        rows.append([len(locked)*PAGE,sorted(locked),sha(content)])
    return dict(expectedOperations=OPERATIONS,expectedSnapshots=rows,expectedLockCalls=2,
        expectedUnlockCalls=3,expectedStatusReads=7,expectedFullReadbacks=6,
        expectedComparedBytes=6*EXTENT,expectedClosedMappings=1,
        expectedPeakDeltaBytes=EXTENT,expectedFinalDeltaBytes=0)

def self_test():
    r=reference();rows=r["expectedSnapshots"]
    need(len(fixture())==EXTENT and fixture().count(0)==0,"fixture")
    need(len({sha(fixture()[i*PAGE:(i+1)*PAGE]) for i in range(3)})==3,"distinct_pages")
    need([x[0] for x in rows]==COUNTS,"counter_sequence")
    need([x[1] for x in rows]==SETS,"set_sequence")
    need(rows[2][0]-rows[1][0]==PAGE,"overlap_not_double_counted")
    need(rows[3][0]-rows[2][0]==-PAGE,"middle_unlock")
    need(rows[4][0]==PAGE and rows[5][0]==0,"remaining_and_restored")
    need(len({x[2] for x in rows})==1,"unchanged_content")
    need(r["expectedLockCalls"]==2 and r["expectedUnlockCalls"]==3,"call_totals")
    need(r["expectedFullReadbacks"]==6 and r["expectedComparedBytes"]==73728,"readback_totals")
    need(r["expectedStatusReads"]==7 and r["expectedClosedMappings"]==1,"retirement")
    need(r["expectedPeakDeltaBytes"]==12288 and r["expectedFinalDeltaBytes"]==0,"peak_final")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostPageLockExecuted=False),sort_keys=True))

def own_locked_bytes():
    # Read only one aggregate field of this process, never retain other status fields.
    with open("/proc/self/status","r",encoding="ascii") as f:
        for line in f:
            if line.startswith("VmLck:"):
                parts=line.split()
                need(len(parts)==3 and parts[2]=="kB" and parts[1].isdigit(),"status_format")
                return int(parts[1])*1024
    raise Blocked("status_field_missing")

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_page_lock",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostPageLockVerified=False,androidPageLockExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,resourceLimitsChanged=False,physicalResidencyMeasured=False,swapBehaviorTested=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,rawAddressesRetained=False,
        rawPayloadRetained=False,otherProcessStatusRead=False,rawStatusRetained=False,cleanupError=False,
        allOwnedObjectsRetired=False,closedMappings=0,pageBytes=mmap.PAGESIZE,stage="admission",outcome="host_page_lock_blocked")
    mm=None;anchor=None;addr=None;baseline=None;lib=None;rows=[];ops=[];locked=set()
    statusReads=compared=lockCalls=unlockCalls=readbacks=0;counterRestored=False
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"] and mmap.PAGESIZE==PAGE,"host_scope")
        lib=ctypes.CDLL(None,use_errno=True)
        need(hasattr(lib,"mlock") and hasattr(lib,"munlock"),"required_apis")
        for func in (lib.mlock,lib.munlock):
            func.argtypes=[ctypes.c_void_p,ctypes.c_size_t];func.restype=ctypes.c_int
        baseline=own_locked_bytes();statusReads+=1
        soft,hard=resource.getrlimit(resource.RLIMIT_MEMLOCK)
        need(soft==resource.RLIM_INFINITY or soft>=baseline+EXTENT,"resource_limit_admission")
        r["resourceLimitAdmitted"]=True
        r["stage"]="owned_setup"
        mm=mmap.mmap(-1,EXTENT,flags=mmap.MAP_PRIVATE|mmap.MAP_ANONYMOUS,prot=mmap.PROT_READ|mmap.PROT_WRITE)
        content=fixture();mm[:]=content
        anchor=ctypes.c_char.from_buffer(mm);addr=ctypes.addressof(anchor)
        need(addr%PAGE==0,"aligned_mapping")
        ref=reference()
        for i in range(len(OPERATIONS)+1):
            r["stage"]="snapshot_"+str(i)
            if i:
                kind,first,count=OPERATIONS[i-1]
                pages=set(range(first,first+count));need(pages and pages<=set(range(3)),"owned_pages")
                if kind=="lock": func=lib.mlock
                else:
                    need(pages<=locked,"positive_unlock");func=lib.munlock
                r["stage"]="operation_"+str(i-1)
                if func(addr+first*PAGE,count*PAGE)!=0:
                    r["errno"]=ctypes.get_errno();raise Blocked("page_lock_api_error")
                if kind=="lock": locked|=pages;lockCalls+=1
                else: locked-=pages;unlockCalls+=1
                ops.append([kind,first,count])
            delta=own_locked_bytes()-baseline;statusReads+=1
            got=mm[:];need(got==content,"exact_content");compared+=len(got);readbacks+=1
            # The set is a model of successful requested ranges, not a per-page physical measurement.
            row=[delta,sorted(locked),sha(got)]
            need(row==ref["expectedSnapshots"][i],"exact_counter_and_image")
            rows.append(row)
        need([lockCalls,unlockCalls,statusReads,readbacks,compared]==[2,3,7,6,73728] and not locked,"exact_accounting")
        need(rows[-1][0]==0 and ops==OPERATIONS,"final_restore")
        r.update(overlapNotDoubleCountedVerified=True,partialUnlockAccountingVerified=True,
            exactProcessLockDeltasVerified=True,unchangedContentVerified=True,resourceLimitsUnchangedVerified=resource.getrlimit(resource.RLIMIT_MEMLOCK)==(soft,hard))
        need(r["resourceLimitsUnchangedVerified"],"limits_unchanged")
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_page_lock_os_error",errno=ex.errno)
    finally:
        if mm is not None:
            if locked and addr is not None:
                if lib.munlock(addr,EXTENT)!=0: r["cleanupError"]=True
            anchor=None
            try: mm.close();r["closedMappings"]+=1
            except (OSError,BufferError): r["cleanupError"]=True
        if baseline is not None:
            try: counterRestored=own_locked_bytes()==baseline
            except (OSError,Blocked): r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(not r["cleanupError"] and r["closedMappings"]==1 and counterRestored)
    r.update(observedOperations=ops,observedSnapshots=rows,lockCalls=lockCalls,unlockCalls=unlockCalls,
        statusReads=statusReads,fullReadbacks=readbacks,comparedBytes=compared,
        peakDeltaBytes=max((x[0] for x in rows),default=0),finalDeltaBytes=rows[-1][0] if rows else None,
        counterRestoredAfterClose=counterRestored)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_page_lock_oracle_pass",hostPageLockVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostPageLockVerified"] else 1)
    else: sys.exit(2)
