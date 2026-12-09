import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48353754016.json"));
const expected={
  "run": 48353754016,
  "job": 148481143340,
  "sourceRevision": "2389bc48f924d012a86634608f93c12f788440e9",
  "workflowConclusion": "success",
  "regressionRun": 48353753696,
  "regressionJob": 148481141862,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48351589186,
    "archiveOnly": true,
    "negativeControlsRejected": 375,
    "comparedBytes": 576,
    "shrinkCalls": 2,
    "hostPipeCapacityShrinkVerified": true,
    "androidPipeCapacityShrinkExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "snap",
        0
      ],
      [
        "allocate",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "allocate",
        1
      ],
      [
        "snap",
        2
      ],
      [
        "allocate",
        2
      ],
      [
        "snap",
        3
      ],
      [
        "patch",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "patch",
        1
      ],
      [
        "snap",
        5
      ]
    ],
    "expectedAllocationCalls": 3,
    "expectedAllocationSpecs": [
      [
        17,
        97
      ],
      [
        4093,
        93
      ],
      [
        5003,
        71
      ]
    ],
    "expectedClosedDescriptors": 3,
    "expectedComparedBytes": 55252,
    "expectedFullReadbacks": 12,
    "expectedImageSha256": [
      [
        "f2f49c85d4c5875fce2a83674ab8562b029debbe33ad993ccfcdf3adb9004778",
        "f2f49c85d4c5875fce2a83674ab8562b029debbe33ad993ccfcdf3adb9004778"
      ],
      [
        "f2f49c85d4c5875fce2a83674ab8562b029debbe33ad993ccfcdf3adb9004778",
        "f2f49c85d4c5875fce2a83674ab8562b029debbe33ad993ccfcdf3adb9004778"
      ],
      [
        "845edaf0e52b039653d15e166955a54d13f45d6c251cecf97cf8b0c9e87974ec",
        "845edaf0e52b039653d15e166955a54d13f45d6c251cecf97cf8b0c9e87974ec"
      ],
      [
        "3592ee9870e6af83849138f818017a42b7ed29d9a7bf0b6be3740c02d3de71a6",
        "3592ee9870e6af83849138f818017a42b7ed29d9a7bf0b6be3740c02d3de71a6"
      ],
      [
        "990fefd30938f96b203902e0f12cf6f834acbf507c85bb49e3a4ced8ab28f3d8",
        "990fefd30938f96b203902e0f12cf6f834acbf507c85bb49e3a4ced8ab28f3d8"
      ],
      [
        "688cd99ab8549d91bbd5af6180fa0b83c4d4cf12c9b3b3b5ccd6bef2bcdd2b90",
        "688cd99ab8549d91bbd5af6180fa0b83c4d4cf12c9b3b3b5ccd6bef2bcdd2b90"
      ]
    ],
    "expectedOffsets": [
      [
        37,
        6000
      ],
      [
        37,
        6000
      ],
      [
        37,
        6000
      ],
      [
        37,
        6000
      ],
      [
        37,
        6000
      ],
      [
        37,
        6000
      ]
    ],
    "expectedPatchBytes": 60,
    "expectedPatchCalls": 2,
    "expectedPatchSpecs": [
      [
        113,
        4997,
        31
      ],
      [
        149,
        4089,
        29
      ]
    ],
    "expectedSizes": [
      4109,
      4109,
      4186,
      5074,
      5074,
      5074
    ],
    "expectedZeroCounts": [
      0,
      0,
      77,
      965,
      934,
      925
    ],
    "fixtureAssertions": 14,
    "hostPosixFallocateExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "allocationCalls": 3,
    "androidPosixFallocateExecuted": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 3,
    "comparedBytes": 55252,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_posix_fallocate",
    "exactLogicalExtensionVerified": true,
    "externalNetworkUsed": false,
    "fullReadbacks": 12,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPosixFallocateVerified": true,
    "interiorAllocationPreservedDataVerified": true,
    "mappedFileTested": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "snap",
        0
      ],
      [
        "allocate",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "allocate",
        1
      ],
      [
        "snap",
        2
      ],
      [
        "allocate",
        2
      ],
      [
        "snap",
        3
      ],
      [
        "patch",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "patch",
        1
      ],
      [
        "snap",
        5
      ]
    ],
    "observedAllocationSpecs": [
      [
        17,
        97
      ],
      [
        4093,
        93
      ],
      [
        5003,
        71
      ]
    ],
    "observedImageSha256": [
      [
        "f2f49c85d4c5875fce2a83674ab8562b029debbe33ad993ccfcdf3adb9004778",
        "f2f49c85d4c5875fce2a83674ab8562b029debbe33ad993ccfcdf3adb9004778"
      ],
      [
        "f2f49c85d4c5875fce2a83674ab8562b029debbe33ad993ccfcdf3adb9004778",
        "f2f49c85d4c5875fce2a83674ab8562b029debbe33ad993ccfcdf3adb9004778"
      ],
      [
        "845edaf0e52b039653d15e166955a54d13f45d6c251cecf97cf8b0c9e87974ec",
        "845edaf0e52b039653d15e166955a54d13f45d6c251cecf97cf8b0c9e87974ec"
      ],
      [
        "3592ee9870e6af83849138f818017a42b7ed29d9a7bf0b6be3740c02d3de71a6",
        "3592ee9870e6af83849138f818017a42b7ed29d9a7bf0b6be3740c02d3de71a6"
      ],
      [
        "990fefd30938f96b203902e0f12cf6f834acbf507c85bb49e3a4ced8ab28f3d8",
        "990fefd30938f96b203902e0f12cf6f834acbf507c85bb49e3a4ced8ab28f3d8"
      ],
      [
        "688cd99ab8549d91bbd5af6180fa0b83c4d4cf12c9b3b3b5ccd6bef2bcdd2b90",
        "688cd99ab8549d91bbd5af6180fa0b83c4d4cf12c9b3b3b5ccd6bef2bcdd2b90"
      ]
    ],
    "observedOffsets": [
      [
        37,
        6000
      ],
      [
        37,
        6000
      ],
      [
        37,
        6000
      ],
      [
        37,
        6000
      ],
      [
        37,
        6000
      ],
      [
        37,
        6000
      ]
    ],
    "observedPatchSpecs": [
      [
        113,
        4997,
        31
      ],
      [
        149,
        4089,
        29
      ]
    ],
    "observedSizes": [
      4109,
      4109,
      4186,
      5074,
      5074,
      5074
    ],
    "observedZeroCounts": [
      0,
      0,
      77,
      965,
      934,
      925
    ],
    "outcome": "host_posix_fallocate_oracle_pass",
    "packageInstallAttempted": false,
    "patchBytes": 60,
    "patchCalls": 2,
    "permissionsChanged": false,
    "physicalAllocationMeasured": false,
    "physicalPhonePairVerified": false,
    "postAllocationPatchVerified": true,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48353754016",
    "sameFileVisibilityVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "2389bc48f924d012a86634608f93c12f788440e9",
    "spaceReservationGuaranteeTested": false,
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedMetadataOffsetsFlagsVerified": true,
    "zeroFilledGapVerified": true
  },
  "artifact": {
    "id": 16309941401,
    "name": "black-host-posix-fallocate-aggregate",
    "sizeBytes": 1299,
    "digest": "sha256:7986bfa6c4ef702571ce9421fb362dfdc1fe213378daba02bfe3527afcd09c55",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "c8995354a6508dcc95a9f133fbb6621722ef9989",
    "workflow": "178d5baf7ce8ded7fbace17b7c53304210a5b325"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact posix_fallocate observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_posix_fallocate_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostPosixFallocateExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","exactLogicalExtensionVerified","hostPosixFallocateVerified","interiorAllocationPreservedDataVerified","nonRoot","postAllocationPatchVerified","sameFileVisibilityVerified","temporaryDirectoryRetired","unchangedMetadataOffsetsFlagsVerified","zeroFilledGapVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidPosixFallocateExecuted","cleanupError","concurrentMutationTested","crashPersistenceTested","crossFilesystemTested","deniedOperationsTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","mappedFileTested","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalAllocationMeasured","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","spaceReservationGuaranteeTested","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const allocations=[[17,97],[4093,93],[5003,71]],patches=[[113,4997,31],[149,4089,29]],actions=[["snap",0],["allocate",0],["snap",1],["allocate",1],["snap",2],["allocate",2],["snap",3],["patch",0],["snap",4],["patch",1],["snap",5]];
 let b=data(17,4109),written=0,compared=0;const sizes=[],zeros=[],offsets=[],hashes=[];
 for(const [kind,i] of actions){
   if(kind==="allocate"){const [off,n]=allocations[i];req(off>=0&&n>0,"valid allocation");if(off+n>b.length)b=Buffer.concat([b,Buffer.alloc(off+n-b.length)]);}
   else if(kind==="patch"){const [seed,off,n]=patches[i];req(off>=0&&off+n<=b.length,"valid patch");data(seed,n).copy(b,off);written+=n;}
   else{req(i===sizes.length,"snapshot order");sizes.push(b.length);zeros.push(b.reduce((v,x)=>v+Number(x===0),0));offsets.push([37,6000]);hashes.push([sha(b),sha(b)]);compared+=2*b.length;}
 }
 for(const [key,value] of Object.entries({Actions:actions,AllocationSpecs:allocations,PatchSpecs:patches,Sizes:sizes,ZeroCounts:zeros,Offsets:offsets,ImageSha256:hashes})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 for(const [key,value] of Object.entries({AllocationCalls:allocations.length,PatchCalls:patches.length,PatchBytes:written,FullReadbacks:hashes.length*2,ComparedBytes:compared,ClosedDescriptors:3})){const lower=key[0].toLowerCase()+key.slice(1);req(a[lower]===value&&s["expected"+key]===value,"count "+key);}
 req(compared===55252&&written===60&&eq(sizes,[4109,4109,4186,5074,5074,5074])&&eq(zeros,[0,0,77,965,934,925])&&a.temporaryDirectoryRetired,"exact totals");
 req(r.priorArchiveVerification.negativeControlsRejected===375&&r.priorArchiveVerification.androidPipeCapacityShrinkExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_posix_fallocate/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-posix-fallocate.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===220,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,allocationCalls:record.aggregate.allocationCalls,hostPosixFallocateVerified:true,androidPosixFallocateExecuted:false}));
