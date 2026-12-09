#!/usr/bin/env python3
"""Positive mincore first-touch observations for owned anonymous pages."""
import ctypes
import hashlib
import json
import mmap
import os
import platform
import sys
from pathlib import Path

PAGE=4096
PAGES=4
EXTENT=PAGE*PAGES
TOUCHES=[[2,89],[0,17],[3,131],[1,53]]
BITS=[[0,0,0,0],[0,0,1,0],[1,0,1,0],[1,0,1,1],[1,1,1,1]]
NOHUGEPAGE=15
GUARD=4
class Blocked(Exception): pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()

def reference():
    touched={};rows=[];readbacks=0
    for i in range(len(TOUCHES)+1):
        if i:
            slot,seed=TOUCHES[i-1]
            need(0<=slot<PAGES and slot not in touched,"first_touch_only")
            touched[slot]=data(seed,PAGE)
        bits=[int(slot in touched) for slot in range(PAGES)]
        digests=[[slot,sha(touched[slot])] for slot in sorted(touched)]
        rows.append([bits,bits,digests])
        readbacks+=len(touched)
    return dict(expectedTouches=TOUCHES,expectedSnapshots=rows,expectedTouchCalls=4,
        expectedAdviceCalls=1,expectedMincoreCalls=10,expectedResidencyEntries=40,
        expectedGuardBytesCompared=80,expectedFullPageReadbacks=readbacks,
        expectedComparedBytes=readbacks*PAGE,expectedWrittenBytes=EXTENT,
        expectedClosedMappings=1)

def self_test():
    r=reference();rows=r["expectedSnapshots"]
    need(PAGE==4096 and EXTENT==16384,"fixture_extent")
    need([x[0] for x in rows]==BITS,"expected_bits")
    need([x[1] for x in rows]==BITS,"paired_bits")
    need([len(x[2]) for x in rows]==[0,1,2,3,4],"readback_counts")
    need([x[0] for x in TOUCHES]==[2,0,3,1],"nonsequential_touch_order")
    need(all(a==b for a,b,_ in rows),"paired_nonmutation_model")
    need(len({x[1] for x in rows[-1][2]})==4,"distinct_page_hashes")
    need(all(len(data(seed,PAGE))==PAGE and data(seed,PAGE).count(0)==0 for _,seed in TOUCHES),"fixture_bytes")
    need(r["expectedMincoreCalls"]==10 and r["expectedResidencyEntries"]==40,"vector_totals")
    need(r["expectedGuardBytesCompared"]==80 and r["expectedAdviceCalls"]==1,"guard_and_advice")
    need(r["expectedFullPageReadbacks"]==10 and r["expectedComparedBytes"]==40960,"comparison_totals")
    need(r["expectedTouchCalls"]==4 and r["expectedWrittenBytes"]==16384 and r["expectedClosedMappings"]==1,"write_cleanup_totals")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostMincoreFirstTouchExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_mincore_first_touch",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostMincoreFirstTouchVerified=False,androidMincoreFirstTouchExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,resourceLimitsChanged=False,systemHugepageSettingsChanged=False,swapBehaviorTested=False,
        permanentResidencyClaimed=False,physicalAddressesMeasured=False,lockedMemoryTested=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,
        untouchedPageReadTested=False,rawAddressesRetained=False,rawPayloadRetained=False,rawVectorRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,closedMappings=0,pageBytes=mmap.PAGESIZE,
        stage="admission",outcome="host_mincore_first_touch_blocked")
    mm=None;anchor=None;rows=[];touches=[];touched={};calls=entries=guards=readbacks=compared=written=adviceCalls=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"] and mmap.PAGESIZE==PAGE,"host_scope")
        lib=ctypes.CDLL(None,use_errno=True)
        need(hasattr(lib,"mincore") and hasattr(mmap.mmap,"madvise"),"required_apis")
        need(getattr(mmap,"MADV_NOHUGEPAGE",NOHUGEPAGE)==NOHUGEPAGE,"advice_abi")
        lib.mincore.argtypes=[ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p];lib.mincore.restype=ctypes.c_int
        r["stage"]="owned_setup"
        mm=mmap.mmap(-1,EXTENT,flags=mmap.MAP_PRIVATE|mmap.MAP_ANONYMOUS,prot=mmap.PROT_READ|mmap.PROT_WRITE)
        # Limit this owned VMA to base pages, not system-wide huge-page settings.
        mm.madvise(NOHUGEPAGE);adviceCalls+=1
        anchor=ctypes.c_char.from_buffer(mm);addr=ctypes.addressof(anchor)
        need(addr%PAGE==0 and len(mm)==EXTENT,"owned_aligned_mapping")
        ref=reference()
        def observe():
            nonlocal calls,entries,guards
            buf=(ctypes.c_ubyte*(PAGES+2*GUARD))(*([0xA5]*GUARD+[0xCC]*PAGES+[0x5A]*GUARD))
            if lib.mincore(addr,EXTENT,ctypes.byref(buf,GUARD))!=0:
                r["errno"]=ctypes.get_errno();raise Blocked("mincore_api_error")
            calls+=1
            need(list(buf[:GUARD])==[0xA5]*GUARD and list(buf[GUARD+PAGES:])==[0x5A]*GUARD,"vector_guard")
            guards+=2*GUARD
            # Only bit zero is defined by Linux mincore.
            bits=[int(buf[GUARD+i]&1) for i in range(PAGES)];entries+=PAGES
            return bits
        for i in range(len(TOUCHES)+1):
            r["stage"]="snapshot_"+str(i)
            if i:
                slot,seed=TOUCHES[i-1]
                need(0<=slot<PAGES and slot not in touched,"valid_first_touch")
                payload=data(seed,PAGE)
                mm[slot*PAGE:(slot+1)*PAGE]=payload
                touched[slot]=payload;touches.append([slot,seed]);written+=len(payload)
            before=observe()
            need(before==BITS[i],"initial_residency_vector")
            digests=[]
            # Never read the not-yet-touched pages.
            for slot,payload in sorted(touched.items()):
                got=mm[slot*PAGE:(slot+1)*PAGE]
                need(got==payload,"touched_page_content")
                readbacks+=1;compared+=len(got);digests.append([slot,sha(got)])
            after=observe()
            row=[before,after,digests]
            need(row==ref["expectedSnapshots"][i],"exact_paired_observation")
            rows.append(row)
        need(touches==TOUCHES and rows==ref["expectedSnapshots"],"complete_observation")
        need([adviceCalls,calls,entries,guards,readbacks,compared,written]==[1,10,40,80,10,40960,16384],"exact_accounting")
        r.update(firstTouchTransitionsVerified=True,pairedResidencyVectorsVerified=True,
            untouchedPagesNotFaultedByObservationVerified=True,guardBytesPreservedVerified=True,
            touchedPageContentsVerified=True,basePageAdviceSucceeded=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except OSError as ex: r.update(failureCategory="owned_mincore_os_error",errno=ex.errno)
    finally:
        anchor=None
        if mm is not None:
            try: mm.close();r["closedMappings"]+=1
            except (OSError,BufferError): r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and r["closedMappings"]==1
    r.update(observedTouches=touches,observedSnapshots=rows,touchCalls=len(touches),
        adviceCalls=adviceCalls,mincoreCalls=calls,residencyEntries=entries,guardBytesCompared=guards,
        fullPageReadbacks=readbacks,comparedBytes=compared,writtenBytes=written)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_mincore_first_touch_oracle_pass",hostMincoreFirstTouchVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostMincoreFirstTouchVerified"] else 1)
    else: sys.exit(2)
