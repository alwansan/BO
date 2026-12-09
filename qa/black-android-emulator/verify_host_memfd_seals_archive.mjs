import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48326488307.json"));
const expected={
  "run": 48326488307,
  "job": 148382899134,
  "sourceRevision": "fa476eca3963220c3f0c485b71f280c633b6c649",
  "workflowConclusion": "success",
  "regressionRun": 48326488235,
  "regressionJob": 148382898839,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48320353612,
    "archiveOnly": true,
    "negativeControlsRejected": 206,
    "comparedBytes": 172202,
    "hostFallocateRangeShiftVerified": true,
    "androidFallocateRangeShiftExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "seal",
        0,
        2
      ],
      [
        "seal",
        1,
        4
      ],
      [
        "patch",
        1,
        19,
        23
      ],
      [
        "seal",
        1,
        8
      ],
      [
        "seal",
        0,
        1
      ]
    ],
    "expectedClosedDescriptors": 3,
    "expectedComparedBytes": 1662,
    "expectedFullReadbacks": 18,
    "expectedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ]
    ],
    "expectedMasks": [
      [
        0,
        0,
        0
      ],
      [
        2,
        2,
        0
      ],
      [
        6,
        6,
        0
      ],
      [
        6,
        6,
        0
      ],
      [
        14,
        14,
        0
      ],
      [
        15,
        15,
        0
      ]
    ],
    "expectedOffsets": [
      [
        11,
        11,
        29
      ],
      [
        11,
        11,
        29
      ],
      [
        11,
        11,
        29
      ],
      [
        11,
        11,
        29
      ],
      [
        11,
        11,
        29
      ],
      [
        11,
        11,
        29
      ]
    ],
    "expectedPatchBytes": 23,
    "expectedSealCalls": 4,
    "expectedSizes": [
      [
        97,
        97,
        83
      ],
      [
        97,
        97,
        83
      ],
      [
        97,
        97,
        83
      ],
      [
        97,
        97,
        83
      ],
      [
        97,
        97,
        83
      ],
      [
        97,
        97,
        83
      ]
    ],
    "fixtureAssertions": 14,
    "hostMemfdSealsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidMemfdSealsExecuted": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 3,
    "comparedBytes": 1662,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "cumulativeSealsVerified": true,
    "deniedOperationsTested": false,
    "duplicateVisibilityVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_memfd_seals",
    "externalNetworkUsed": false,
    "finalSealMaskVerified": true,
    "fullReadbacks": 18,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostMemfdSealsVerified": true,
    "mappedFileTested": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "seal",
        0,
        2
      ],
      [
        "seal",
        1,
        4
      ],
      [
        "patch",
        1,
        19,
        23
      ],
      [
        "seal",
        1,
        8
      ],
      [
        "seal",
        0,
        1
      ]
    ],
    "observedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "1a556c74e90e28d7fed989e6327b0b89e92689c9f423ec023832ce6bf1e36044",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ]
    ],
    "observedMasks": [
      [
        0,
        0,
        0
      ],
      [
        2,
        2,
        0
      ],
      [
        6,
        6,
        0
      ],
      [
        6,
        6,
        0
      ],
      [
        14,
        14,
        0
      ],
      [
        15,
        15,
        0
      ]
    ],
    "observedOffsets": [
      [
        11,
        11,
        29
      ],
      [
        11,
        11,
        29
      ],
      [
        11,
        11,
        29
      ],
      [
        11,
        11,
        29
      ],
      [
        11,
        11,
        29
      ],
      [
        11,
        11,
        29
      ]
    ],
    "observedSizes": [
      [
        97,
        97,
        83
      ],
      [
        97,
        97,
        83
      ],
      [
        97,
        97,
        83
      ],
      [
        97,
        97,
        83
      ],
      [
        97,
        97,
        83
      ],
      [
        97,
        97,
        83
      ]
    ],
    "outcome": "host_memfd_seals_oracle_pass",
    "packageInstallAttempted": false,
    "patchBytes": 23,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPayloadRetained": false,
    "run": "48326488307",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sealCalls": 4,
    "separateObjectIsolationVerified": true,
    "sharedGameplayVerified": false,
    "sourceRevision": "fa476eca3963220c3f0c485b71f280c633b6c649",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unchangedOffsetsSizeModeOwnerFlagsVerified": true,
    "writeBeforeWriteSealVerified": true
  },
  "artifact": {
    "id": 16297302763,
    "name": "black-host-memfd-seals-aggregate",
    "sizeBytes": 1081,
    "digest": "sha256:c80fd71e070c99bdcf5bef88ad56c662d6a3730f6e1258bfddde47482a7d0367",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "930117e25cba97302b63f28540196b778b344b86",
    "workflow": "814aa00009e4dd2920fbeaf7f5d3b951160fc05f"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const payload=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact memfd seal observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_memfd_seals_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostMemfdSealsExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","cumulativeSealsVerified","duplicateVisibilityVerified","finalSealMaskVerified","hostMemfdSealsVerified","nonRoot","separateObjectIsolationVerified","unchangedOffsetsSizeModeOwnerFlagsVerified","writeBeforeWriteSealVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidMemfdSealsExecuted","cleanupError","concurrentMutationTested","crashPersistenceTested","deniedOperationsTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","mappedFileTested","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const ops=[["seal",0,2],["seal",1,4],["patch",1,19,23],["seal",1,8],["seal",0,1]],owners=[0,0,1],files=[payload(17,97),payload(59,83)],m=[0,0],masks=[],sizes=[],offsets=[],hashes=[];
 let patchBytes=0,calls=0,compared=0;
 function snap(){masks.push(owners.map(x=>m[x]));sizes.push(owners.map(x=>files[x].length));offsets.push([11,11,29]);hashes.push(owners.map(x=>sha(files[x])));compared+=owners.reduce((v,x)=>v+files[x].length,0);}
 snap();
 for(const [kind,slot,arg,len] of ops){const owner=owners[slot];req(!(m[owner]&1),"seal set still mutable");if(kind==="seal"){m[owner]|=arg;calls++;}else{req(!(m[owner]&8)&&arg+len<=files[owner].length,"valid patch");payload(113,len).copy(files[owner],arg);patchBytes+=len;}snap();}
 for(const [key,value] of Object.entries({Actions:ops,Masks:masks,Offsets:offsets,Sizes:sizes,ImageSha256:hashes})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 req(compared===1662&&a.comparedBytes===compared&&s.expectedComparedBytes===compared&&patchBytes===23&&a.patchBytes===patchBytes&&s.expectedPatchBytes===patchBytes,"byte accounting");
 req(calls===4&&a.sealCalls===calls&&s.expectedSealCalls===calls&&a.fullReadbacks===18&&s.expectedFullReadbacks===18&&a.closedDescriptors===3&&s.expectedClosedDescriptors===3,"operation and retirement counts");
 req(r.priorArchiveVerification.negativeControlsRejected===206&&r.priorArchiveVerification.androidFallocateRangeShiftExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_memfd_seals/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-memfd-seals.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===248,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,sealCalls:record.aggregate.sealCalls,hostMemfdSealsVerified:true,androidMemfdSealsExecuted:false}));
