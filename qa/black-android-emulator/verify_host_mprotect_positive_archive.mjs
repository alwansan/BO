import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48349426056.json"));
const expected={
  "run": 48349426056,
  "job": 148465520639,
  "sourceRevision": "7866c8c1815b0aa0d6781e5b7a4709201ae1cf40",
  "workflowConclusion": "success",
  "regressionRun": 48349425583,
  "regressionJob": 148465520314,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48345138335,
    "archiveOnly": true,
    "negativeControlsRejected": 262,
    "comparedBytes": 640,
    "ioctlCalls": 4,
    "hostFionbioSharingVerified": true,
    "androidFionbioSharingExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "snap",
        0
      ],
      [
        "protect",
        1,
        1,
        1
      ],
      [
        "snap",
        1
      ],
      [
        "patch",
        113,
        19,
        31
      ],
      [
        "patch",
        149,
        8219,
        23
      ],
      [
        "snap",
        2
      ],
      [
        "protect",
        1,
        1,
        3
      ],
      [
        "protect",
        0,
        1,
        1
      ],
      [
        "patch",
        197,
        4139,
        17
      ],
      [
        "snap",
        3
      ],
      [
        "protect",
        0,
        3,
        1
      ],
      [
        "snap",
        4
      ],
      [
        "protect",
        0,
        3,
        3
      ],
      [
        "patch",
        71,
        4087,
        19
      ],
      [
        "snap",
        5
      ]
    ],
    "expectedClosedMappings": 1,
    "expectedComparedBytes": 73728,
    "expectedFullReadbacks": 6,
    "expectedImageSha256": [
      "aa031bc1cde18edbaf20c5923e297b57e913da37a9cfd6f2121ad6b2e630fe74",
      "aa031bc1cde18edbaf20c5923e297b57e913da37a9cfd6f2121ad6b2e630fe74",
      "7330becd4bd55299042d76ce0539584672aaf2d51434830d90e67e8ecfc62d70",
      "0b2679a5637af6f63dd3eaae3983ddf7d5736fa3c8050cc1f5191d2a282391be",
      "0b2679a5637af6f63dd3eaae3983ddf7d5736fa3c8050cc1f5191d2a282391be",
      "96a14208c2b173d5913beaf73b37c2b04acbc1aea1ff635d7c6d067e357b1f19"
    ],
    "expectedPageSha256": [
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc",
        "bda3074a1dde5fac4bfe3f8e5fc52ec9790aff95446f3be4a87b6e22dee4e13c"
      ],
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc",
        "bda3074a1dde5fac4bfe3f8e5fc52ec9790aff95446f3be4a87b6e22dee4e13c"
      ],
      [
        "ba140451ed74ac05e85495e7f7a2ece8d53f47ad1c257270a50f14b4b36a47ef",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc",
        "67d10b6a2a0256f7a62aa1f038101145d0bcf62628d3a8852bf272f783ee5b72"
      ],
      [
        "ba140451ed74ac05e85495e7f7a2ece8d53f47ad1c257270a50f14b4b36a47ef",
        "0699eb485c3dda99e2376fe960876982de518af2507da60b9861ed0d0cff6920",
        "67d10b6a2a0256f7a62aa1f038101145d0bcf62628d3a8852bf272f783ee5b72"
      ],
      [
        "ba140451ed74ac05e85495e7f7a2ece8d53f47ad1c257270a50f14b4b36a47ef",
        "0699eb485c3dda99e2376fe960876982de518af2507da60b9861ed0d0cff6920",
        "67d10b6a2a0256f7a62aa1f038101145d0bcf62628d3a8852bf272f783ee5b72"
      ],
      [
        "7183151982b111fb39703fa116d675535f5ff5f51914e93367b0a69339f56f52",
        "10ca8705b4122b740728eda09de63b8cd41c5074b0461548dc28cf2846739e72",
        "67d10b6a2a0256f7a62aa1f038101145d0bcf62628d3a8852bf272f783ee5b72"
      ]
    ],
    "expectedPatchBytes": 90,
    "expectedPatchCalls": 4,
    "expectedPatchSpecs": [
      [
        113,
        19,
        31
      ],
      [
        149,
        8219,
        23
      ],
      [
        197,
        4139,
        17
      ],
      [
        71,
        4087,
        19
      ]
    ],
    "expectedProtectCalls": 5,
    "expectedProtectSpecs": [
      [
        1,
        1,
        1
      ],
      [
        1,
        1,
        3
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        3,
        1
      ],
      [
        0,
        3,
        3
      ]
    ],
    "expectedRequestedModes": [
      [
        3,
        3,
        3
      ],
      [
        3,
        1,
        3
      ],
      [
        3,
        1,
        3
      ],
      [
        1,
        3,
        3
      ],
      [
        1,
        1,
        1
      ],
      [
        3,
        3,
        3
      ]
    ],
    "fixtureAssertions": 14,
    "hostMprotectPositiveExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidMprotectPositiveExecuted": false,
    "cleanupError": false,
    "closedMappings": 1,
    "comparedBytes": 73728,
    "concurrentMutationTested": false,
    "crossPagePatchAfterRestoreVerified": true,
    "deniedAccessAttempted": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_mprotect_positive",
    "exactUntouchedBytesVerified": true,
    "executableMappingRequested": false,
    "externalNetworkUsed": false,
    "fileBackedMappingTested": false,
    "fullReadbacks": 6,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostMprotectPositiveVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "snap",
        0
      ],
      [
        "protect",
        1,
        1,
        1
      ],
      [
        "snap",
        1
      ],
      [
        "patch",
        113,
        19,
        31
      ],
      [
        "patch",
        149,
        8219,
        23
      ],
      [
        "snap",
        2
      ],
      [
        "protect",
        1,
        1,
        3
      ],
      [
        "protect",
        0,
        1,
        1
      ],
      [
        "patch",
        197,
        4139,
        17
      ],
      [
        "snap",
        3
      ],
      [
        "protect",
        0,
        3,
        1
      ],
      [
        "snap",
        4
      ],
      [
        "protect",
        0,
        3,
        3
      ],
      [
        "patch",
        71,
        4087,
        19
      ],
      [
        "snap",
        5
      ]
    ],
    "observedImageSha256": [
      "aa031bc1cde18edbaf20c5923e297b57e913da37a9cfd6f2121ad6b2e630fe74",
      "aa031bc1cde18edbaf20c5923e297b57e913da37a9cfd6f2121ad6b2e630fe74",
      "7330becd4bd55299042d76ce0539584672aaf2d51434830d90e67e8ecfc62d70",
      "0b2679a5637af6f63dd3eaae3983ddf7d5736fa3c8050cc1f5191d2a282391be",
      "0b2679a5637af6f63dd3eaae3983ddf7d5736fa3c8050cc1f5191d2a282391be",
      "96a14208c2b173d5913beaf73b37c2b04acbc1aea1ff635d7c6d067e357b1f19"
    ],
    "observedPageSha256": [
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc",
        "bda3074a1dde5fac4bfe3f8e5fc52ec9790aff95446f3be4a87b6e22dee4e13c"
      ],
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc",
        "bda3074a1dde5fac4bfe3f8e5fc52ec9790aff95446f3be4a87b6e22dee4e13c"
      ],
      [
        "ba140451ed74ac05e85495e7f7a2ece8d53f47ad1c257270a50f14b4b36a47ef",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc",
        "67d10b6a2a0256f7a62aa1f038101145d0bcf62628d3a8852bf272f783ee5b72"
      ],
      [
        "ba140451ed74ac05e85495e7f7a2ece8d53f47ad1c257270a50f14b4b36a47ef",
        "0699eb485c3dda99e2376fe960876982de518af2507da60b9861ed0d0cff6920",
        "67d10b6a2a0256f7a62aa1f038101145d0bcf62628d3a8852bf272f783ee5b72"
      ],
      [
        "ba140451ed74ac05e85495e7f7a2ece8d53f47ad1c257270a50f14b4b36a47ef",
        "0699eb485c3dda99e2376fe960876982de518af2507da60b9861ed0d0cff6920",
        "67d10b6a2a0256f7a62aa1f038101145d0bcf62628d3a8852bf272f783ee5b72"
      ],
      [
        "7183151982b111fb39703fa116d675535f5ff5f51914e93367b0a69339f56f52",
        "10ca8705b4122b740728eda09de63b8cd41c5074b0461548dc28cf2846739e72",
        "67d10b6a2a0256f7a62aa1f038101145d0bcf62628d3a8852bf272f783ee5b72"
      ]
    ],
    "observedPatchSpecs": [
      [
        113,
        19,
        31
      ],
      [
        149,
        8219,
        23
      ],
      [
        197,
        4139,
        17
      ],
      [
        71,
        4087,
        19
      ]
    ],
    "observedProtectSpecs": [
      [
        1,
        1,
        1
      ],
      [
        1,
        1,
        3
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        3,
        1
      ],
      [
        0,
        3,
        3
      ]
    ],
    "observedRequestedModes": [
      [
        3,
        3,
        3
      ],
      [
        3,
        1,
        3
      ],
      [
        3,
        1,
        3
      ],
      [
        1,
        3,
        3
      ],
      [
        1,
        1,
        1
      ],
      [
        3,
        3,
        3
      ]
    ],
    "outcome": "host_mprotect_positive_oracle_pass",
    "ownedPages": 3,
    "packageInstallAttempted": false,
    "pageSize": 4096,
    "patchBytes": 90,
    "patchCalls": 4,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "protectCalls": 5,
    "protectionEnforcementTested": false,
    "rawAddressesRetained": false,
    "rawPayloadRetained": false,
    "readableDataContinuityVerified": true,
    "restoredWritablePagesVerified": true,
    "run": "48349426056",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "7866c8c1815b0aa0d6781e5b7a4709201ae1cf40",
    "stage": "complete",
    "successfulProtectionCallsVerified": true,
    "timingPerformanceVerified": false,
    "writableNeighborPatchesVerified": true
  },
  "artifact": {
    "id": 16308631176,
    "name": "black-host-mprotect-positive-aggregate",
    "sizeBytes": 1560,
    "digest": "sha256:17aee00dea49ec42cd19315136d6476f58a025148c1d2d0ba0f8cbe5c2c8767a",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "0a7b1ab19f4dfa358025f16a5ff3f7bc7f4854b5",
    "workflow": "3e335370d75ff2a9898b022102b7b955955491e4"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact mprotect positive observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_mprotect_positive_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostMprotectPositiveExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","crossPagePatchAfterRestoreVerified","exactUntouchedBytesVerified","hostMprotectPositiveVerified","nonRoot","readableDataContinuityVerified","restoredWritablePagesVerified","successfulProtectionCallsVerified","writableNeighborPatchesVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidMprotectPositiveExecuted","cleanupError","concurrentMutationTested","deniedAccessAttempted","emulatorExecuted","executableMappingRequested","externalNetworkUsed","fileBackedMappingTested","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","protectionEnforcementTested","rawAddressesRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const page=4096,actions=[["snap",0],["protect",1,1,1],["snap",1],["patch",113,19,31],["patch",149,8219,23],["snap",2],["protect",1,1,3],["protect",0,1,1],["patch",197,4139,17],["snap",3],["protect",0,3,1],["snap",4],["protect",0,3,3],["patch",71,4087,19],["snap",5]];
 const image=Buffer.concat([17,59,101].map(seed=>data(seed,page))),mode=[3,3,3],modes=[],protects=[],patches=[],hashes=[],pageHashes=[];let compared=0,written=0;
 for(const [op,...args] of actions){
   if(op==="protect"){const [j,n,v]=args;req(j>=0&&j+n<=3&&[1,3].includes(v),"valid requested protection");mode.fill(v,j,j+n);protects.push(args);}
   else if(op==="patch"){const [seed,off,n]=args;req(off>=0&&off+n<=image.length,"owned range");for(let j=Math.floor(off/page);j<=Math.floor((off+n-1)/page);j++)req(mode[j]===3,"permitted patch");data(seed,n).copy(image,off);patches.push(args);written+=n;}
   else{req(args[0]===hashes.length&&mode.every(x=>[1,3].includes(x)),"permitted snapshot");modes.push([...mode]);hashes.push(sha(image));pageHashes.push([0,1,2].map(j=>sha(image.subarray(j*page,(j+1)*page))));compared+=image.length;}
 }
 for(const [key,value] of Object.entries({Actions:actions,RequestedModes:modes,ProtectSpecs:protects,PatchSpecs:patches,ImageSha256:hashes,PageSha256:pageHashes})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 for(const [key,value] of Object.entries({ProtectCalls:protects.length,PatchCalls:patches.length,PatchBytes:written,FullReadbacks:hashes.length,ComparedBytes:compared,ClosedMappings:1})){const lower=key[0].toLowerCase()+key.slice(1);req(a[lower]===value&&s["expected"+key]===value,"count "+key);}
 req(a.pageSize===page&&a.ownedPages===3&&written===90&&compared===73728&&protects.length===5&&hashes.length===6,"exact totals");
 req(r.priorArchiveVerification.negativeControlsRejected===262&&r.priorArchiveVerification.androidFionbioSharingExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_mprotect_positive/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-mprotect-positive.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===310,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,protectCalls:record.aggregate.protectCalls,hostMprotectPositiveVerified:true,androidMprotectPositiveExecuted:false}));
