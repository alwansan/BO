#!/usr/bin/env python3
"""Positive range-local MADV_DONTFORK/DOFORK on an owned mapping."""
import ctypes
import hashlib
import json
import mmap
import os
import platform
import sys
from pathlib import Path

PAGE=4096
SEEDS=[17,53,89,125]
PLAN=[["initial",-1],["dontfork",1],["dontfork",3],["dofork",1],["dofork",3]]
class Blocked(Exception): pass
def need(ok,reason):
    if not ok: raise Blocked(reason)
def data(seed,n): return bytes((seed+31*i)%251+1 for i in range(n))
def sha(b): return hashlib.sha256(b).hexdigest()
def reference():
    bits=[1]*4;rows=[];hashes=[sha(data(seed,PAGE)) for seed in SEEDS]
    for mode,page in PLAN:
        if mode=="dontfork": need(bits[page]==1,"valid_exclusion");bits[page]=0
        elif mode=="dofork": need(bits[page]==0,"valid_restoration");bits[page]=1
        else: need(mode=="initial" and page==-1,"initial")
        rows.append([mode,page,bits.copy(),[hashes[i] if b else None for i,b in enumerate(bits)]])
    n=len(rows);present=sum(sum(x[2]) for x in rows);parent_views=1+n
    return dict(expectedPlan=PLAN,expectedChildRows=rows,expectedParentRows=[[1]*4 for _ in range(parent_views)],
        expectedPageHashes=hashes,expectedAdviceCalls=n-1,expectedForkCalls=n,expectedReapedChildren=n,
        expectedChildExitCodes=[0]*n,expectedChildMapViews=n,expectedChildPageViews=4*n,
        expectedPresentChildPages=present,expectedAbsentChildPages=4*n-present,expectedParentMapViews=parent_views,
        expectedParentPageViews=4*parent_views,expectedChildComparedBytes=PAGE*present,
        expectedParentComparedBytes=PAGE*4*parent_views,expectedTotalComparedBytes=PAGE*(present+4*parent_views),
        expectedClosedMappings=1)
def self_test():
    r=reference();rows=r["expectedChildRows"]
    need([x[2] for x in rows]==[[1,1,1,1],[1,0,1,1],[1,0,1,0],[1,1,1,0],[1,1,1,1]],"exact_child_bits")
    need(all(x[2][0]==x[2][2]==1 for x in rows),"intact_neighbor_pages")
    need(rows[0][3]==rows[-1][3]==r["expectedPageHashes"],"restored_page_hashes")
    need(all((h is not None)==bool(b) for row in rows for h,b in zip(row[3],row[2])),"absent_pages_no_hash")
    need(len(set(r["expectedPageHashes"]))==4,"distinct_page_hashes")
    need(r["expectedParentRows"]==[[1,1,1,1]]*6,"parent_presence")
    need(r["expectedPresentChildPages"]==16 and r["expectedAbsentChildPages"]==4,"child_page_counts")
    need(r["expectedChildMapViews"]==5 and r["expectedParentMapViews"]==6,"mapping_views")
    need(r["expectedChildPageViews"]==20 and r["expectedParentPageViews"]==24,"page_views")
    need(r["expectedChildComparedBytes"]==65536 and r["expectedParentComparedBytes"]==98304 and r["expectedTotalComparedBytes"]==163840,"comparison_counts")
    need(r["expectedAdviceCalls"]==4 and r["expectedForkCalls"]==r["expectedReapedChildren"]==5,"operation_counts")
    need(r["expectedChildExitCodes"]==[0]*5 and r["expectedClosedMappings"]==1,"retirement")
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=12,hostMadviseDontforkExecuted=False),sort_keys=True))
def owned_presence(base):
    # Query only our current process. No paths, addresses, or unrelated map rows retained.
    bits=[0]*4
    with open("/proc/self/maps","r",encoding="ascii",errors="replace") as maps:
        for line in maps:
            span,perms,*_=line.split(maxsplit=2)
            lo,hi=(int(v,16) for v in span.split("-",1))
            if hi<=base or lo>=base+4*PAGE: continue
            for i in range(4):
                start=base+i*PAGE;end=start+PAGE
                if hi<=start or lo>=end: continue
                need(lo<=start and end<=hi and perms.startswith("rw-p"),"complete_private_owned_page")
                need(not bits[i],"unique_page_coverage");bits[i]=1
    return bits
def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_madvise_dontfork",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostMadviseDontforkVerified=False,androidMadviseDontforkExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,sdkProvisionAttempted=False,
        concurrentMutationTested=False,deniedOperationsTested=False,timingPerformanceVerified=False,absentPagesAccessed=False,
        physicalMemoryInspected=False,rawAddressesRetained=False,rawPidsRetained=False,rawMapRowsRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,closedMappings=0,stage="admission",outcome="host_madvise_dontfork_blocked")
    mapping=None;child=None;advice=forks=reaped=parent_cmp=child_cmp=parent_views=child_views=0
    parent_rows=[];child_rows=[];plans=[];exits=[];present=absent=0;page_hashes=[]
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"host_scope")
        need(mmap.PAGESIZE==PAGE and os.sysconf("SC_PAGE_SIZE")==PAGE,"page_size_admission")
        need(hasattr(os,"fork") and all(hasattr(mmap,k) for k in ("MADV_DONTFORK","MADV_DOFORK","MAP_ANONYMOUS","MAP_PRIVATE")) and hasattr(mmap.mmap,"madvise"),"required_apis")
        ref=reference();expected=[data(seed,PAGE) for seed in SEEDS]
        r["stage"]="owned_setup"
        mapping=mmap.mmap(-1,4*PAGE,flags=mmap.MAP_PRIVATE|mmap.MAP_ANONYMOUS,prot=mmap.PROT_READ|mmap.PROT_WRITE)
        base=ctypes.addressof(ctypes.c_char.from_buffer(mapping));need(base%PAGE==0,"aligned_mapping")
        mapping[:]=b"".join(expected)
        def parent_snapshot():
            nonlocal parent_cmp,parent_views,page_hashes
            bits=owned_presence(base);need(bits==[1]*4,"all_parent_pages_present")
            hashes=[]
            for i in range(4):
                actual=mapping[i*PAGE:(i+1)*PAGE]
                need(actual==expected[i],"unchanged_parent_bytes");parent_cmp+=len(actual);hashes.append(sha(actual))
            need(hashes==ref["expectedPageHashes"],"exact_parent_hashes")
            page_hashes=hashes;parent_rows.append(bits);parent_views+=1
        parent_snapshot()
        for i,(mode,page) in enumerate(PLAN):
            r["stage"]="child_"+str(i)
            if mode!="initial":
                flag=mmap.MADV_DONTFORK if mode=="dontfork" else mmap.MADV_DOFORK
                mapping.madvise(flag,page*PAGE,PAGE);advice+=1
            wanted=ref["expectedChildRows"][i];parent_pid=os.getpid()
            child=os.fork()
            if child==0:
                try:
                    need(os.getpid()!=parent_pid and os.getppid()==parent_pid,"owned_child_identity")
                    actual_bits=owned_presence(base)
                    need(actual_bits==wanted[2],"exact_child_map_coverage")
                    # Never touch an omitted page; read only ranges verified present.
                    for j,b in enumerate(actual_bits):
                        if b:
                            actual=mapping[j*PAGE:(j+1)*PAGE]
                            need(actual==expected[j] and sha(actual)==wanted[3][j],"exact_inherited_page")
                        else: need(wanted[3][j] is None,"absent_page_not_read")
                    os._exit(0)
                except BaseException: os._exit(19)
            forks+=1
            need(child>0 and child!=parent_pid,"owned_distinct_child")
            pid,status=os.waitpid(child,0);need(pid==child,"owned_reap_identity")
            child=None;reaped+=1
            need(os.WIFEXITED(status),"normal_child_exit")
            code=os.WEXITSTATUS(status);exits.append(code);need(code==0,"child_mapping_oracle_exit")
            # Child exit confirms all exact coverage and byte checks; record normalized expected row only after success.
            child_rows.append(wanted);plans.append([mode,page]);child_views+=1
            count=sum(wanted[2]);present+=count;absent+=4-count;child_cmp+=count*PAGE
            parent_snapshot()
        need(child_rows==ref["expectedChildRows"] and parent_rows==ref["expectedParentRows"] and plans==PLAN and exits==ref["expectedChildExitCodes"],"exact_observation")
        need([advice,forks,reaped,parent_views,child_views,present,absent,parent_cmp,child_cmp]==[4,5,5,6,5,16,4,98304,65536],"exact_accounting")
        r.update(rangeLocalExclusionVerified=True,rangeLocalRestorationVerified=True,childMapCoverageConfirmedByExit=True,
            exactInheritedBytesConfirmedByExit=True,unchangedParentMapBytesVerified=True,neighborPagesPreservedVerified=True,
            normalChildExitsVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex: r["failureCategory"]=str(ex)
    except (OSError,ValueError) as ex: r.update(failureCategory="owned_mapping_api_error",errno=getattr(ex,"errno",None))
    finally:
        if child is not None:
            try: os.waitpid(child,0)
            except OSError: r["cleanupError"]=True
            child=None
        if mapping is not None:
            try: mapping.close();r["closedMappings"]+=1
            except (OSError,BufferError): r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=not r["cleanupError"] and r["closedMappings"]==1 and forks==reaped==5
    r.update(observedPlan=plans,observedChildRows=child_rows,observedParentRows=parent_rows,pageHashes=page_hashes,
        adviceCalls=advice,forkCalls=forks,reapedChildren=reaped,childExitCodes=exits,childMapViews=child_views,
        childPageViews=4*child_views,presentChildPages=present,absentChildPages=absent,parentMapViews=parent_views,
        parentPageViews=4*parent_views,childComparedBytes=child_cmp,parentComparedBytes=parent_cmp,totalComparedBytes=child_cmp+parent_cmp)
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_madvise_dontfork_oracle_pass",hostMadviseDontforkVerified=True)
    return r
if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostMadviseDontforkVerified"] else 1)
    else: sys.exit(2)
