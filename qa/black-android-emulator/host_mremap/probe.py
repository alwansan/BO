#!/usr/bin/env python3
"""Owned Linux anonymous mapping: grow, shrink, regrow and exact contents."""
import ctypes
import hashlib
import json
import mmap
import os
from pathlib import Path
import platform
import sys

PAGE=4096
SIZES=[2*PAGE,4*PAGE,4*PAGE,PAGE,3*PAGE,3*PAGE]
ZERO_COUNTS=[0,2*PAGE,2*PAGE-66,0,2*PAGE,2*PAGE-53]
PATCH1=(2*PAGE-31,97)
PATCH2=(2*PAGE+11,53)
MREMAP_MAYMOVE=1
MAP_FAILED=ctypes.c_void_p(-1).value

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def reference():
    a=bytes((29*i+17)%251+1 for i in range(SIZES[0]))
    p=bytes((47*i+71)%251+1 for i in range(PATCH1[1]))
    q=bytes((61*i+43)%251+1 for i in range(PATCH2[1]))
    grown=a+bytes(2*PAGE)
    changed=grown[:PATCH1[0]]+p+grown[PATCH1[0]+PATCH1[1]:]
    shrunk=changed[:PAGE]
    regrown=shrunk+bytes(2*PAGE)
    final=regrown[:PATCH2[0]]+q+regrown[PATCH2[0]+PATCH2[1]:]
    return [a,grown,changed,shrunk,regrown,final],p,q

def digest(data):
    return hashlib.sha256(data).hexdigest()

def matches(images,sizes,zeros,transitions):
    return images==reference()[0] and sizes==SIZES and zeros==ZERO_COUNTS and transitions==[[8192,16384],[16384,4096],[4096,12288]]

def self_test():
    images,p,q=reference()
    transitions=[[8192,16384],[16384,4096],[4096,12288]]
    assert list(map(len,images))==SIZES
    assert [x.count(0) for x in images]==ZERO_COUNTS
    assert images[1][:2*PAGE]==images[0] and images[1][2*PAGE:]==bytes(2*PAGE)
    assert images[2][PATCH1[0]:PATCH1[0]+PATCH1[1]]==p and len(p)==97
    assert images[2][:PATCH1[0]]==images[1][:PATCH1[0]] and images[2][PATCH1[0]+PATCH1[1]:]==images[1][PATCH1[0]+PATCH1[1]:]
    assert images[3]==images[2][:PAGE]==images[0][:PAGE]
    assert images[4][:PAGE]==images[3] and images[4][PAGE:]==bytes(2*PAGE) and images[2][PAGE:3*PAGE]!=images[4][PAGE:]
    assert images[5][PATCH2[0]:PATCH2[0]+PATCH2[1]]==q and len(q)==53
    assert images[5][:PATCH2[0]]==images[4][:PATCH2[0]] and images[5][PATCH2[0]+PATCH2[1]:]==images[4][PATCH2[0]+PATCH2[1]:]
    assert sum(SIZES)==69632 and matches(images,SIZES,ZERO_COUNTS,transitions)
    assert not matches(images[:4]+[images[2][:3*PAGE]]+images[5:],SIZES,ZERO_COUNTS,transitions)
    assert not matches(images,SIZES,ZERO_COUNTS[:-1]+[8192],transitions)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":12,"hostMremapExecuted":False,
        "expectedSizes":SIZES,"expectedZeroCounts":ZERO_COUNTS,"expectedTransitions":transitions,
        "expectedImageSha256":[digest(x) for x in images],"expectedComparedBytes":69632,
        "expectedPatchBytes":[97,53]},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_anonymous_mremap",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostMremapVerified":False,
        "androidMremapExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "fixedAddressRequested":False,"relocationRequired":False,"fileBackedMappingTested":False,
        "concurrentAccessTested":False,"physicalPageReclamationVerified":False,"timingPerformanceVerified":False,
        "rawAddressesRetained":False,"rawPayloadRetained":False,"cleanupError":False,
        "allOwnedObjectsRetired":False,"retiredMappings":0,"stage":"admission","outcome":"host_mremap_blocked"}
    addr=None;size=0;libc=None
    images=[];sizes=[];zeros=[];transitions=[]
    expected,p,q=reference()
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(os.sysconf("SC_PAGE_SIZE")==PAGE,"unsupported_page_size")
        scope["pageSize"]=PAGE
        libc=ctypes.CDLL(None,use_errno=True)
        alloc=libc.mmap
        alloc.argtypes=[ctypes.c_void_p,ctypes.c_size_t,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_longlong]
        alloc.restype=ctypes.c_void_p
        remap=getattr(libc,"mremap",None)
        need(remap is not None,"mremap_unavailable")
        remap.argtypes=[ctypes.c_void_p,ctypes.c_size_t,ctypes.c_size_t,ctypes.c_int]
        remap.restype=ctypes.c_void_p
        unmap=libc.munmap
        unmap.argtypes=[ctypes.c_void_p,ctypes.c_size_t]
        unmap.restype=ctypes.c_int
        def snapshot():
            stage=len(images)
            need(addr is not None and size==SIZES[stage],"mapping_size")
            data=ctypes.string_at(addr,size)
            need(data==expected[stage] and data.count(0)==ZERO_COUNTS[stage],"mapping_image_mismatch")
            images.append(data);sizes.append(size);zeros.append(data.count(0))
        def resize(new_size):
            nonlocal addr,size
            old_size=size
            new_addr=remap(addr,size,new_size,MREMAP_MAYMOVE)
            if new_addr==MAP_FAILED:
                raise OSError(ctypes.get_errno(),"owned_mremap_failed")
            addr=new_addr;size=new_size
            need(addr is not None and addr%PAGE==0,"mapping_alignment")
            transitions.append([old_size,new_size])
        scope["stage"]="owned_initial_mapping"
        candidate=alloc(None,2*PAGE,mmap.PROT_READ|mmap.PROT_WRITE,mmap.MAP_PRIVATE|mmap.MAP_ANONYMOUS,-1,0)
        if candidate==MAP_FAILED:
            raise OSError(ctypes.get_errno(),"owned_mmap_failed")
        addr=candidate;size=2*PAGE
        need(addr is not None and addr%PAGE==0,"mapping_alignment")
        ctypes.memmove(addr,expected[0],size);snapshot()
        scope["stage"]="grow";resize(4*PAGE);snapshot()
        scope["stage"]="boundary_patch";ctypes.memmove(addr+PATCH1[0],p,len(p));snapshot()
        scope["stage"]="shrink";resize(PAGE);snapshot()
        scope["stage"]="regrow";resize(3*PAGE);snapshot()
        scope["stage"]="fresh_patch";ctypes.memmove(addr+PATCH2[0],q,len(q));snapshot()
        need(matches(images,sizes,zeros,transitions),"reference_trace_mismatch")
        scope.update({"observedSizes":sizes,"observedZeroCounts":zeros,"observedTransitions":transitions,
            "observedImageSha256":[digest(x) for x in images],"expectedImageSha256":[digest(x) for x in expected],
            "comparedBytes":sum(map(len,images)),"patchBytes":[len(p),len(q)],"remapCalls":len(transitions),
            "growthPreservesPrefixVerified":True,"growthZeroExtensionVerified":True,
            "boundaryPatchVerified":True,"shrinkPreservesPrefixVerified":True,
            "regrowthZeroExtensionVerified":True,"discardedBytesNotRestoredVerified":True,
            "regrownRegionWritableVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except OSError as ex:
        scope["failureCategory"]="owned_mapping_os_error";scope["errno"]=ex.errno
    finally:
        if addr is not None and size>0:
            if libc.munmap(addr,size)==0:
                scope["retiredMappings"]=1
            else:
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=scope["retiredMappings"]==1 and not scope["cleanupError"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_mremap_oracle_pass","hostMremapVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostMremapVerified"] else 1)
    else:
        sys.exit(2)
