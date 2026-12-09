import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48330496745.json"));
const expected={
  "run": 48330496745,
  "job": 148397349370,
  "sourceRevision": "35d528c80ebcaa12b07b1e5c64813c4f0c087845",
  "workflowConclusion": "success",
  "regressionRun": 48330496540,
  "regressionJob": 148397348995,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48328337384,
    "archiveOnly": true,
    "negativeControlsRejected": 140,
    "failureCategory": "timestamp_parity",
    "stage": "initial_snapshot",
    "hostStatxMetadataVerified": false,
    "androidStatxMetadataExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 9,
    "expectedComparedBytes": 1170,
    "expectedFullReadbacks": 12,
    "expectedIdentityGroups": [
      0,
      1,
      1,
      0,
      0,
      1
    ],
    "expectedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "013a30199a631219921193e442296ffbc50d68eed85282d6e942b6819c09cff7",
        "013a30199a631219921193e442296ffbc50d68eed85282d6e942b6819c09cff7",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "013a30199a631219921193e442296ffbc50d68eed85282d6e942b6819c09cff7"
      ]
    ],
    "expectedLabels": [
      "direct-a",
      "direct-b",
      "alias-b",
      "parent-a",
      "in-root-a",
      "same-mount-b"
    ],
    "expectedOffsets": [
      [
        7,
        11,
        13,
        17,
        19,
        23
      ],
      [
        7,
        11,
        13,
        17,
        19,
        23
      ]
    ],
    "expectedOpenCalls": 6,
    "expectedPatchBytes": 13,
    "expectedResolveMasks": [
      12,
      12,
      10,
      12,
      20,
      9
    ],
    "expectedSequentialBytes": 90,
    "expectedSequentialReads": 6,
    "expectedSizes": [
      [
        97,
        83,
        83,
        97,
        97,
        83
      ],
      [
        97,
        83,
        83,
        97,
        97,
        83
      ]
    ],
    "fixtureAssertions": 14,
    "hostOpenat2PositiveExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "aliasIdentityVerified": true,
    "allOwnedObjectsRetired": true,
    "androidOpenat2PositiveExecuted": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 9,
    "comparedBytes": 1170,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "escapePreventionVerified": false,
    "evidenceKind": "host_linux_owned_openat2_positive",
    "externalNetworkUsed": false,
    "fullReadbacks": 12,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostOpenat2PositiveVerified": true,
    "independentOffsetsVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedIdentityGroups": [
      0,
      1,
      1,
      0,
      0,
      1
    ],
    "observedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "013a30199a631219921193e442296ffbc50d68eed85282d6e942b6819c09cff7",
        "013a30199a631219921193e442296ffbc50d68eed85282d6e942b6819c09cff7",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "013a30199a631219921193e442296ffbc50d68eed85282d6e942b6819c09cff7"
      ]
    ],
    "observedLabels": [
      "direct-a",
      "direct-b",
      "alias-b",
      "parent-a",
      "in-root-a",
      "same-mount-b"
    ],
    "observedOffsets": [
      [
        7,
        11,
        13,
        17,
        19,
        23
      ],
      [
        7,
        11,
        13,
        17,
        19,
        23
      ]
    ],
    "observedResolveMasks": [
      12,
      12,
      10,
      12,
      20,
      9
    ],
    "observedSizes": [
      [
        97,
        83,
        83,
        97,
        97,
        83
      ],
      [
        97,
        83,
        83,
        97,
        97,
        83
      ]
    ],
    "openCalls": 6,
    "outcome": "host_openat2_positive_oracle_pass",
    "packageInstallAttempted": false,
    "patchBytes": 13,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "positiveResolutionVerified": true,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48330496745",
    "sameObjectPatchVisibilityVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sequentialBytes": 90,
    "sequentialReads": 6,
    "sharedGameplayVerified": false,
    "sourceRevision": "35d528c80ebcaa12b07b1e5c64813c4f0c087845",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedStatusFlagsVerified": true
  },
  "artifact": {
    "id": 16299490416,
    "name": "black-host-openat2-positive-aggregate",
    "sizeBytes": 1125,
    "digest": "sha256:864d5335d447f5f4583849717774c3916f2d2176f7a7750c16646fc8cce85977",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "899375c3005c51754241690525e4e04e657a9c9e",
    "workflow": "0aa5fdfc2b3662a977c54611694bfc50c31e2e73"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const payload=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact openat2 positive observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_openat2_positive_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostOpenat2PositiveExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["aliasIdentityVerified","allOwnedObjectsRetired","cloexecVerified","hostOpenat2PositiveVerified","independentOffsetsVerified","nonRoot","positiveResolutionVerified","sameObjectPatchVisibilityVerified","temporaryDirectoryRetired","unchangedStatusFlagsVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidOpenat2PositiveExecuted","cleanupError","concurrentMutationTested","crashPersistenceTested","crossFilesystemTested","deniedOperationsTested","emulatorExecuted","escapePreventionVerified","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const labels=["direct-a","direct-b","alias-b","parent-a","in-root-a","same-mount-b"],groups=[0,1,1,0,0,1],masks=[8|4,8|4,8|2,8|4,16|4,8|1],pos=[7,11,13,17,19,23];
 const a0=payload(17,97),b0=payload(59,83),b1=Buffer.from(b0);payload(113,13).copy(b1,19);
 const images=[[a0,b0],[a0,b1]],sizes=images.map(row=>groups.map(x=>row[x].length)),hashes=images.map(row=>groups.map(x=>sha(row[x]))),offsets=[pos,pos];
 for(const [key,value] of Object.entries({Labels:labels,ResolveMasks:masks,IdentityGroups:groups,Sizes:sizes,ImageSha256:hashes,Offsets:offsets})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 const prefix=pos.reduce((v,x)=>v+x,0),full=sizes.flat().reduce((v,x)=>v+x,0);
 req(prefix===90&&full===1080&&prefix+full===1170&&a.comparedBytes===1170&&s.expectedComparedBytes===1170&&a.sequentialBytes===prefix&&s.expectedSequentialBytes===prefix&&a.patchBytes===13&&s.expectedPatchBytes===13,"byte accounting");
 req(a.openCalls===6&&s.expectedOpenCalls===6&&a.sequentialReads===6&&s.expectedSequentialReads===6&&a.fullReadbacks===12&&s.expectedFullReadbacks===12&&a.closedDescriptors===9&&s.expectedClosedDescriptors===9,"operation and retirement counts");
 req(r.priorArchiveVerification.negativeControlsRejected===140&&r.priorArchiveVerification.hostStatxMetadataVerified===false&&r.priorArchiveVerification.androidStatxMetadataExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_openat2_positive/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-openat2-positive.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===187,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,openCalls:record.aggregate.openCalls,hostOpenat2PositiveVerified:true,androidOpenat2PositiveExecuted:false}));
