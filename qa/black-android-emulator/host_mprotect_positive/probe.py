#!/usr/bin/env python3
"""Positive anonymous mapping mprotect transitions; never access contrary to requested protection."""
import ctypes as C
import hashlib
import json
import mmap
import os
import platform
import sys
from pathlib import Path

PAGE=4096
PAGES=3
SIZE=PAGE*PAGES
R=1
RW=3
# Operations use owned page indices or byte offsets; no raw addresses.
ACTIONS=[["snap",0],["protect",1,1,R],["snap",1],
         ["patch",113,19,31],["patch",149,2*PAGE+27,23],["snap",2],
         ["protect",1,1,RW],["protect",0,1,R],["patch",197,PAGE+43,17],["snap",3],
         ["protect",0,3,R],["snap",4],["protect",0,3,RW],
         ["patch",71,PAGE-9,19],["snap",5]]
MODES=[[RW,RW,RW],[RW,R,RW],[RW,R,RW],[R,RW,RW],[R,R,R],[RW,RW,RW]]
COMPARED=73728
PATCHED=90

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok: raise Blocked(reason)

def data(seed,n):
    return bytes((seed+31*i)%251+1 for i in range(n))

def sha(b): return hashlib.sha256(b).hexdigest()

def initial():
    return b"".join(data(seed,PAGE) for seed in [17,59,101])

def model():
    b=bytearray(initial());mode=[RW]*PAGES
    images=[];modes=[];protects=[];patches=[]
    for op,*args in ACTIONS:
        if op=="protect":
            page,n,val=args
            assert 0<=page<page+n<=PAGES and val in [R,RW]
            mode[page:page+n]=[val]*n;protects.append(args)
        elif op=="patch":
            seed,off,n=args
            assert 0<=off<off+n<=SIZE
            assert all(mode[j]==RW for j in range(off//PAGE,(off+n-1)//PAGE+1))
            b[off:off+n]=data(seed,n);patches.append(args)
        else:
            assert all(x in [R,RW] for x in mode)
            assert args==[len(images)]
            images.append(bytes(b));modes.append(list(mode))
    return images,modes,protects,patches

def reference():
    images,modes,protects,patches=model()
    return dict(expectedActions=ACTIONS,expectedRequestedModes=modes,
        expectedProtectSpecs=protects,expectedPatchSpecs=patches,
        expectedPageSha256=[[sha(b[j*PAGE:(j+1)*PAGE]) for j in range(PAGES)] for b in images],
        expectedImageSha256=[sha(b) for b in images],
        expectedProtectCalls=5,expectedPatchCalls=4,expectedPatchBytes=PATCHED,
        expectedFullReadbacks=6,expectedComparedBytes=COMPARED,expectedClosedMappings=1)

def self_test():
    m,modes,protects,patches=model();r=reference()
    assert PAGE==4096 and SIZE==12288
    assert len(m)==6 and all(len(b)==SIZE for b in m)
    assert modes==MODES
    assert len(protects)==5 and len(patches)==4
    assert m[0]==m[1]
    assert m[1][PAGE:2*PAGE]==m[2][PAGE:2*PAGE]
    assert m[2][19:50]==data(113,31)
    assert m[2][2*PAGE+27:2*PAGE+50]==data(149,23)
    assert m[2][:PAGE]==m[3][:PAGE] and m[2][2*PAGE:]==m[3][2*PAGE:]
    assert m[3][PAGE+43:PAGE+60]==data(197,17)
    assert m[3]==m[4]
    assert m[5][PAGE-9:PAGE+10]==data(71,19) and m[5][:PAGE-9]==m[4][:PAGE-9] and m[5][PAGE+10:]==m[4][PAGE+10:]
    assert sum(n for _,_,n in patches)==PATCHED and sum(map(len,m))==COMPARED
    assert len(r["expectedPageSha256"])==6 and all(len(row)==3 for row in r["expectedPageSha256"])
    print(json.dumps(dict(r,oracleSelfTestPassed=True,fixtureAssertions=14,hostMprotectPositiveExecuted=False),sort_keys=True))

def execute():
    r=dict(schema=1,evidenceKind="host_linux_owned_mprotect_positive",run=os.environ.get("GITHUB_RUN_ID","local"),
        sourceRevision=os.environ.get("GITHUB_SHA","local"),hostMachine=platform.machine(),nonRoot=os.geteuid()!=0,
        hostMprotectPositiveVerified=False,androidMprotectPositiveExecuted=False,emulatorExecuted=False,guestBootObserved=False,
        nativeArm64Verified=False,physicalPhonePairVerified=False,sharedGameplayVerified=False,historicalRootCauseVerified=False,
        externalNetworkUsed=False,privateAssetsUsed=False,permissionsChanged=False,packageInstallAttempted=False,
        sdkProvisionAttempted=False,protectionEnforcementTested=False,deniedAccessAttempted=False,
        executableMappingRequested=False,concurrentMutationTested=False,fileBackedMappingTested=False,
        timingPerformanceVerified=False,rawAddressesRetained=False,rawPayloadRetained=False,
        cleanupError=False,allOwnedObjectsRetired=False,closedMappings=0,stage="admission",outcome="host_mprotect_positive_blocked")
    region=None;mode=[RW]*PAGES;images,_,_,_=model()
    actions=[];modes=[];protects=[];patches=[];page_hashes=[];hashes=[]
    compared=0;written=0
    try:
        need(platform.system()=="Linux" and r["hostMachine"]=="x86_64" and r["nonRoot"],"unsupported_host_scope")
        need(mmap.PAGESIZE==PAGE and C.sizeof(C.c_void_p)==8 and C.sizeof(C.c_size_t)==8,"page_abi_admission")
        need(mmap.PROT_READ==R and mmap.PROT_WRITE==2,"protection_abi")
        libc=C.CDLL(None,use_errno=True);need(hasattr(libc,"mprotect"),"mprotect_unavailable")
        protect=libc.mprotect;protect.argtypes=[C.c_void_p,C.c_size_t,C.c_int];protect.restype=C.c_int
        r["stage"]="owned_setup"
        region=mmap.mmap(-1,SIZE,flags=mmap.MAP_PRIVATE|mmap.MAP_ANONYMOUS,prot=mmap.PROT_READ|mmap.PROT_WRITE)
        address=C.addressof(C.c_ubyte.from_buffer(region))
        need(address%PAGE==0 and len(region)==SIZE,"owned_aligned_mapping")
        region[:]=initial()
        for i,(op,*args) in enumerate(ACTIONS):
            r["stage"]=op+"_"+str(i)
            if op=="protect":
                page,n,val=args
                need(0<=page<page+n<=PAGES and val in [R,RW],"valid_owned_range")
                if protect(C.c_void_p(address+page*PAGE),n*PAGE,val)!=0: raise OSError(C.get_errno(),"mprotect")
                mode[page:page+n]=[val]*n
                protects.append(args)
            elif op=="patch":
                seed,off,n=args
                need(0<=off<off+n<=SIZE and all(mode[j]==RW for j in range(off//PAGE,(off+n-1)//PAGE+1)),"valid_writable_pages")
                region[off:off+n]=data(seed,n);written+=n;patches.append(args)
            else:
                idx=args[0]
                need(all(x in [R,RW] for x in mode) and mode==MODES[idx],"valid_readable_pages")
                got=region[:]
                need(got==images[idx],"exact_mapping_image")
                hashes.append(sha(got));page_hashes.append([sha(got[j*PAGE:(j+1)*PAGE]) for j in range(PAGES)])
                modes.append(list(mode));compared+=len(got)
            actions.append([op,*args])
        ref=reference()
        need(actions==ACTIONS and modes==MODES and protects==ref["expectedProtectSpecs"] and patches==ref["expectedPatchSpecs"] and
             hashes==ref["expectedImageSha256"] and page_hashes==ref["expectedPageSha256"] and
             compared==COMPARED and written==PATCHED and len(protects)==5 and len(patches)==4,"exact_accounting")
        r.update(observedActions=actions,observedRequestedModes=modes,observedProtectSpecs=protects,
            observedPatchSpecs=patches,observedPageSha256=page_hashes,observedImageSha256=hashes,
            pageSize=PAGE,ownedPages=PAGES,protectCalls=len(protects),patchCalls=len(patches),
            patchBytes=written,fullReadbacks=len(hashes),comparedBytes=compared,
            successfulProtectionCallsVerified=True,readableDataContinuityVerified=True,
            writableNeighborPatchesVerified=True,restoredWritablePagesVerified=True,
            crossPagePatchAfterRestoreVerified=True,exactUntouchedBytesVerified=True)
        r["stage"]="cleanup"
    except Blocked as ex:
        r["failureCategory"]=str(ex)
    except OSError as ex:
        r.update(failureCategory="owned_mprotect_api_error",errno=ex.errno)
    finally:
        if region is not None:
            try: region.close();r["closedMappings"]=int(region.closed)
            except (OSError,BufferError): r["cleanupError"]=True
        r["allOwnedObjectsRetired"]=(r["closedMappings"]==1 and not r["cleanupError"])
    if r["stage"]=="cleanup" and r["allOwnedObjectsRetired"]:
        r.update(stage="complete",outcome="host_mprotect_positive_oracle_pass",hostMprotectPositiveVerified=True)
    return r

if __name__=="__main__":
    if len(sys.argv)==2 and sys.argv[1]=="--self-test": self_test()
    elif len(sys.argv)==2:
        r=execute();p=Path(sys.argv[1]);p.parent.mkdir(parents=True,exist_ok=True)
        s=json.dumps(r,sort_keys=True,indent=2)+"\n";p.write_text(s);print(s,end="")
        sys.exit(0 if r["hostMprotectPositiveVerified"] else 1)
    else: sys.exit(2)
