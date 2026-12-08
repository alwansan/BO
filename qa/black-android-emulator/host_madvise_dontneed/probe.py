#!/usr/bin/env python3
"""Owned Linux private anonymous mapping: selective MADV_DONTNEED and rewrite."""
import hashlib
import json
import mmap
import os
from pathlib import Path
import platform
import sys

PAGE=4096
LENGTH=5*PAGE
ADVICE_RANGES=[[PAGE,2*PAGE],[2*PAGE,PAGE]]
PATCH_RANGES=[[3*PAGE-19,61],[PAGE+73,53]]
ZERO_COUNTS=[0,8192,8173,8192,8139]
ZERO_PAGE_COUNTS=[[0,0,0,0,0],[0,4096,4096,0,0],[0,4096,4077,0,0],[0,4096,4096,0,0],[0,4043,4096,0,0]]
STAGES=5

class Blocked(Exception):
    pass

def need(ok,reason):
    if not ok:
        raise Blocked(reason)

def reference():
    initial=bytes((29*i+17)%251+1 for i in range(LENGTH))
    p=bytes((47*i+71)%251+1 for i in range(PATCH_RANGES[0][1]))
    q=bytes((61*i+43)%251+1 for i in range(PATCH_RANGES[1][1]))
    first=initial[:PAGE]+bytes(2*PAGE)+initial[3*PAGE:]
    offset,count=PATCH_RANGES[0]
    written=first[:offset]+p+first[offset+count:]
    second=written[:2*PAGE]+bytes(PAGE)+written[3*PAGE:]
    offset,count=PATCH_RANGES[1]
    final=second[:offset]+q+second[offset+count:]
    return [initial,first,written,second,final],p,q

def digest(data):
    return hashlib.sha256(data).hexdigest()

def page_zeros(data):
    return [data[i:i+PAGE].count(0) for i in range(0,LENGTH,PAGE)]

def matches(images,sizes,zeros,page_counts,advice,patches):
    return images==reference()[0] and sizes==[LENGTH]*STAGES and zeros==ZERO_COUNTS and page_counts==ZERO_PAGE_COUNTS and advice==ADVICE_RANGES and patches==PATCH_RANGES

def self_test():
    images,p,q=reference()
    sizes=[len(x) for x in images]
    zeros=[x.count(0) for x in images]
    pages=[page_zeros(x) for x in images]
    assert sizes==[LENGTH]*STAGES and sum(sizes)==102400
    assert zeros==ZERO_COUNTS and pages==ZERO_PAGE_COUNTS
    assert all(sum(x)==y for x,y in zip(pages,zeros))
    assert images[1][PAGE:3*PAGE]==bytes(2*PAGE) and images[1][:PAGE]==images[0][:PAGE] and images[1][3*PAGE:]==images[0][3*PAGE:]
    assert images[2][3*PAGE-19:3*PAGE+42]==p and len(p)==61
    assert images[2][:3*PAGE-19]==images[1][:3*PAGE-19] and images[2][3*PAGE+42:]==images[1][3*PAGE+42:]
    assert images[3][2*PAGE:3*PAGE]==bytes(PAGE) and images[3][:2*PAGE]==images[2][:2*PAGE] and images[3][3*PAGE:]==images[2][3*PAGE:]
    assert images[3][3*PAGE:3*PAGE+42]==p[19:]
    assert images[4][PAGE+73:PAGE+126]==q and len(q)==53
    assert images[4][:PAGE+73]==images[3][:PAGE+73] and images[4][PAGE+126:]==images[3][PAGE+126:]
    assert matches(images,sizes,zeros,pages,ADVICE_RANGES,PATCH_RANGES)
    assert not matches(images[:3]+[images[2]]+images[4:],sizes,zeros,pages,ADVICE_RANGES,PATCH_RANGES)
    assert not matches(images,sizes,zeros,pages[:2]+[[0,4077,4096,0,0]]+pages[3:],ADVICE_RANGES,PATCH_RANGES)
    assert not matches(images,sizes,zeros,pages,[[0,2*PAGE],ADVICE_RANGES[1]],PATCH_RANGES)
    print(json.dumps({"oracleSelfTestPassed":True,"fixtureAssertions":14,"hostMadviseDontneedExecuted":False,
        "expectedSizes":sizes,"expectedZeroCounts":zeros,"expectedPageZeroCounts":pages,
        "expectedAdviceRanges":ADVICE_RANGES,"expectedPatchRanges":PATCH_RANGES,
        "expectedImageSha256":[digest(x) for x in images],"expectedComparedBytes":102400},sort_keys=True))

def execute():
    scope={"schema":1,"evidenceKind":"host_linux_owned_anonymous_madvise_dontneed",
        "run":os.environ.get("GITHUB_RUN_ID","local"),"sourceRevision":os.environ.get("GITHUB_SHA","local"),
        "hostMachine":platform.machine(),"nonRoot":os.geteuid()!=0,"hostMadviseDontneedVerified":False,
        "androidMadviseDontneedExecuted":False,"emulatorExecuted":False,"guestBootObserved":False,
        "nativeArm64Verified":False,"physicalPhonePairVerified":False,"sharedGameplayVerified":False,
        "historicalRootCauseVerified":False,"externalNetworkUsed":False,"privateAssetsUsed":False,
        "permissionsChanged":False,"packageInstallAttempted":False,"sdkProvisionAttempted":False,
        "physicalPageReclamationVerified":False,"fileBackedMappingTested":False,"sharedMappingTested":False,
        "concurrentAccessTested":False,"otherAdviceTested":False,"mappingResizeTested":False,
        "timingPerformanceVerified":False,"rawAddressesRetained":False,"rawPayloadRetained":False,
        "cleanupError":False,"allOwnedObjectsRetired":False,"retiredMappings":0,
        "stage":"admission","outcome":"host_madvise_dontneed_blocked"}
    region=None
    images=[];sizes=[];zeros=[];pages=[];advice=[];patches=[]
    expected,p,q=reference()
    try:
        need(platform.system()=="Linux" and scope["hostMachine"]=="x86_64" and scope["nonRoot"],"unsupported_host_scope")
        need(os.sysconf("SC_PAGE_SIZE")==PAGE and mmap.PAGESIZE==PAGE,"unsupported_page_size")
        need(hasattr(mmap.mmap,"madvise") and hasattr(mmap,"MADV_DONTNEED"),"madvise_unavailable")
        scope["pageSize"]=PAGE
        scope["stage"]="owned_mapping"
        region=mmap.mmap(-1,LENGTH,flags=mmap.MAP_PRIVATE|mmap.MAP_ANONYMOUS,prot=mmap.PROT_READ|mmap.PROT_WRITE)
        def snapshot():
            index=len(images)
            need(len(region)==LENGTH,"mapping_length_changed")
            data=region[:]
            z=page_zeros(data)
            need(data==expected[index] and len(data)==LENGTH and data.count(0)==ZERO_COUNTS[index] and z==ZERO_PAGE_COUNTS[index],"mapping_image_mismatch")
            images.append(data);sizes.append(len(region));zeros.append(data.count(0));pages.append(z)
        def discard(index):
            offset,count=ADVICE_RANGES[index]
            need(offset%PAGE==0 and count%PAGE==0 and count>0 and 0<=offset and offset+count<=len(region),"invalid_advice_range")
            region.madvise(mmap.MADV_DONTNEED,offset,count)
            advice.append([offset,count])
        def patch(index,data):
            offset,count=PATCH_RANGES[index]
            need(len(data)==count and 0<=offset and offset+count<=len(region),"invalid_patch_range")
            region[offset:offset+count]=data
            patches.append([offset,count])
        region[:]=expected[0];snapshot()
        scope["stage"]="first_selective_discard";discard(0);snapshot()
        scope["stage"]="boundary_rewrite";patch(0,p);snapshot()
        scope["stage"]="second_selective_discard";discard(1);snapshot()
        scope["stage"]="fresh_rewrite";patch(1,q);snapshot()
        need(matches(images,sizes,zeros,pages,advice,patches),"reference_trace_mismatch")
        scope.update({"observedSizes":sizes,"observedZeroCounts":zeros,"observedPageZeroCounts":pages,
            "observedAdviceRanges":advice,"observedPatchRanges":patches,
            "observedImageSha256":[digest(x) for x in images],"expectedImageSha256":[digest(x) for x in expected],
            "comparedBytes":sum(map(len,images)),"adviceCalls":len(advice),"patchBytes":[len(p),len(q)],
            "mappingLengthPreservedVerified":True,"firstSelectiveZeroVerified":True,
            "untouchedNeighborsPreservedVerified":True,"boundaryRewriteVerified":True,
            "secondSelectiveZeroVerified":True,"nonDiscardedPatchPreservedVerified":True,
            "freshRewriteVerified":True})
        scope["stage"]="cleanup"
    except Blocked as ex:
        scope["failureCategory"]=str(ex)
    except (OSError,ValueError) as ex:
        scope["failureCategory"]="owned_mapping_api_error"
        if isinstance(ex,OSError):scope["errno"]=ex.errno
    finally:
        if region is not None:
            try:
                region.close()
                scope["retiredMappings"]=int(region.closed)
            except (OSError,BufferError):
                scope["cleanupError"]=True
        scope["allOwnedObjectsRetired"]=scope["retiredMappings"]==1 and not scope["cleanupError"]
    if scope["stage"]=="cleanup" and scope["allOwnedObjectsRetired"] and "failureCategory" not in scope:
        scope.update({"stage":"complete","outcome":"host_madvise_dontneed_oracle_pass","hostMadviseDontneedVerified":True})
    return scope

if __name__=="__main__":
    if sys.argv[1:]==["--self-test"]:
        self_test()
    elif len(sys.argv)==2:
        result=execute();out=Path(sys.argv[1]);out.parent.mkdir(parents=True,exist_ok=True)
        encoded=json.dumps(result,indent=2,sort_keys=True)+"\n";out.write_text(encoded,encoding="utf-8");print(encoded,end="")
        sys.exit(0 if result["hostMadviseDontneedVerified"] else 1)
    else:
        sys.exit(2)
