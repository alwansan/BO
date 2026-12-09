import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48328337384.json"));
const expected={
  "run": 48328337384,
  "job": 148389513142,
  "sourceRevision": "c9342f33588926e03490a92c25bbae158038df32",
  "workflowConclusion": "failure",
  "regressionRun": 48328336751,
  "regressionJob": 148389511927,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48326488307,
    "archiveOnly": true,
    "negativeControlsRejected": 248,
    "comparedBytes": 1662,
    "sealCalls": 4,
    "hostMemfdSealsVerified": true,
    "androidMemfdSealsExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 3,
    "expectedComparedBytes": 586,
    "expectedFullReadbacks": 6,
    "expectedIdentityGroups": [
      [
        0,
        0,
        1,
        1,
        0,
        2
      ],
      [
        0,
        0,
        1,
        1,
        0,
        2
      ],
      [
        0,
        0,
        1,
        1,
        0,
        2
      ]
    ],
    "expectedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "7f0c6b008f2704aa3aa589dd679c255b23ada307e4b45651c87f9758f1c40749",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "7f0c6b008f2704aa3aa589dd679c255b23ada307e4b45651c87f9758f1c40749",
        "5e668632586c8a12234f63c32d38ac2b809df91f4bb0ea66b6bde7865022c1d4"
      ]
    ],
    "expectedMetadataComparisons": 18,
    "expectedOffsets": [
      [
        11,
        29
      ],
      [
        11,
        29
      ],
      [
        11,
        29
      ]
    ],
    "expectedPatchBytes": [
      23,
      13
    ],
    "expectedSizes": [
      [
        97,
        97,
        83,
        83,
        97,
        1
      ],
      [
        120,
        120,
        83,
        83,
        120,
        1
      ],
      [
        120,
        120,
        83,
        83,
        120,
        1
      ]
    ],
    "expectedTypes": [
      [
        "regular",
        "regular",
        "regular",
        "regular",
        "regular",
        "symlink"
      ],
      [
        "regular",
        "regular",
        "regular",
        "regular",
        "regular",
        "symlink"
      ],
      [
        "regular",
        "regular",
        "regular",
        "regular",
        "regular",
        "symlink"
      ]
    ],
    "expectedViews": [
      "a-relative",
      "a-descriptor",
      "b-relative",
      "b-descriptor",
      "alias-follow",
      "alias-nofollow"
    ],
    "fixtureAssertions": 14,
    "hostStatxMetadataExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidStatxMetadataExecuted": false,
    "cleanupError": false,
    "closedDescriptors": 3,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_statx_metadata",
    "extendedStatxFieldsTested": false,
    "externalNetworkUsed": false,
    "failureCategory": "timestamp_parity",
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostStatxMetadataVerified": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "outcome": "host_statx_metadata_blocked",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawOwnerIdsRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "rawTimestampsRetained": false,
    "run": "48328337384",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "c9342f33588926e03490a92c25bbae158038df32",
    "stage": "initial_snapshot",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16298086016,
    "name": "black-host-statx-metadata-aggregate",
    "sizeBytes": 677,
    "digest": "sha256:afc12039e4b291ffc066a63ebad7a6145c2be1cece9eedb802f034c121881ccd",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "3959f99cf6cd895340c9c09617f7329a6b64a695",
    "workflow": "a48dc934197004e04fa5eacd50af4fd41a44ade3"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const payload=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact statx blocked observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="failure"&&r.regressionConclusion==="success"&&a.stage==="initial_snapshot"&&a.failureCategory==="timestamp_parity"&&a.outcome==="host_statx_metadata_blocked"&&a.hostMachine==="x86_64"&&a.nonRoot,"localized failure");
 req(s.oracleSelfTestPassed===true&&s.hostStatxMetadataExecuted===false&&s.fixtureAssertions===14,"reference only");
 for(const k of ["allOwnedObjectsRetired","nonRoot","temporaryDirectoryRetired"])req(a[k]===true,"observed "+k);
 for(const k of ["androidStatxMetadataExecuted","cleanupError","concurrentMutationTested","crashPersistenceTested","crossFilesystemTested","emulatorExecuted","extendedStatxFieldsTested","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","hostStatxMetadataVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawOwnerIdsRetained","rawPathsRetained","rawPayloadRetained","rawTimestampsRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 for(const k of ["observedViews","observedSizes","observedIdentityGroups","observedTypes","observedBasicMasks","observedOffsets","observedImageSha256","metadataComparisons","fullReadbacks","comparedBytes","patchBytes","basicFieldParityVerified","timestampDeviceParityVerified"])req(!(k in a),"unretained runtime field "+k);
 const a0=payload(17,97),b0=payload(59,83),a1=Buffer.concat([a0,payload(113,23)]),b1=Buffer.from(b0);payload(149,13).copy(b1,19);
 const images=[[a0,b0],[a1,b0],[a1,b1]],sizes=images.map(([x,y])=>[x.length,x.length,y.length,y.length,x.length,1]);
 req(eq(s.expectedSizes,sizes)&&eq(s.expectedImageSha256,images.map(row=>row.map(sha)))&&eq(s.expectedViews,["a-relative","a-descriptor","b-relative","b-descriptor","alias-follow","alias-nofollow"]),"independent fixture only");
 req(eq(s.expectedIdentityGroups,Array.from({length:3},()=>[0,0,1,1,0,2]))&&eq(s.expectedTypes,Array.from({length:3},()=>["regular","regular","regular","regular","regular","symlink"]))&&eq(s.expectedOffsets,Array.from({length:3},()=>[11,29])),"reference groups");
 req(images.flat().reduce((v,x)=>v+x.length,0)===586&&s.expectedComparedBytes===586&&s.expectedMetadataComparisons===18&&s.expectedFullReadbacks===6&&eq(s.expectedPatchBytes,[23,13]),"reference counts not observations");
 req(a.closedDescriptors===3&&a.temporaryDirectoryRetired&&a.allOwnedObjectsRetired&&!a.cleanupError&&s.expectedClosedDescriptors===3,"retirement");
 req(r.priorArchiveVerification.negativeControlsRejected===248&&r.priorArchiveVerification.androidMemfdSealsExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_statx_metadata/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-statx-metadata.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===140,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,failureCategory:record.aggregate.failureCategory,stage:record.aggregate.stage,hostStatxMetadataVerified:false,androidStatxMetadataExecuted:false}));
