import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48163576761.json"));
const expected={
  "run": 48163576761,
  "job": 147822284760,
  "sourceRevision": "c5a3ebcb7db5dd6594e3b3585a8fcd7e66c4a2b9",
  "workflowConclusion": "success",
  "regressionRun": 48163576576,
  "regressionJob": 147822284150,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48161686064,
    "archiveOnly": true,
    "negativeControlsRejected": 142,
    "comparedBytes": 99208,
    "patchBytes": 73,
    "hostPunchHoleVerified": true,
    "androidPunchHoleExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 11,
    "expectedComparedBytes": 1808,
    "expectedExchangeCalls": 2,
    "expectedImageSha256": [
      [
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272"
      ],
      [
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e"
      ],
      [
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560"
      ],
      [
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272"
      ]
    ],
    "expectedLinkRows": [
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ]
    ],
    "expectedOffsetRows": [
      [
        17,
        29,
        0,
        0
      ],
      [
        17,
        29,
        0,
        0
      ],
      [
        17,
        29,
        0,
        0
      ],
      [
        17,
        29,
        0,
        0
      ]
    ],
    "expectedOrders": [
      [
        0,
        1
      ],
      [
        1,
        0
      ],
      [
        1,
        0
      ],
      [
        0,
        1
      ]
    ],
    "expectedPatchBytes": 31,
    "expectedSizeRows": [
      [
        137,
        89,
        137,
        89
      ],
      [
        137,
        89,
        89,
        137
      ],
      [
        137,
        89,
        89,
        137
      ],
      [
        137,
        89,
        137,
        89
      ]
    ],
    "fixtureAssertions": 12,
    "hostRenameExchangeExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidRenameExchangeExecuted": false,
    "bothNamesRemainPresentVerified": true,
    "cleanupError": false,
    "closedDescriptors": 11,
    "comparedBytes": 1808,
    "concurrentObserverAtomicityVerified": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "distinctOwnedObjectsVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_rename_exchange",
    "exchangeCalls": 2,
    "expectedImageSha256": [
      [
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272"
      ],
      [
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e"
      ],
      [
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560"
      ],
      [
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272"
      ]
    ],
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostRenameExchangeVerified": true,
    "independentOffsetsPreservedVerified": true,
    "nameExchangeVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      [
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272"
      ],
      [
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "cc5486856d7c64569b5d0b20c413e1e9e089a87876ea3e2b0a13a5e2bb1ebe6e"
      ],
      [
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560"
      ],
      [
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272",
        "3b7a207076d174aa66589e17a88c7c1b17b234a9a176fed0ed209b77a8b7d560",
        "5c5b0c67bae26845cea364744ac9847bb7394c41bedb29d133889e3c262a8272"
      ]
    ],
    "observedLinkRows": [
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ]
    ],
    "observedOffsetRows": [
      [
        17,
        29,
        0,
        0
      ],
      [
        17,
        29,
        0,
        0
      ],
      [
        17,
        29,
        0,
        0
      ],
      [
        17,
        29,
        0,
        0
      ]
    ],
    "observedOrders": [
      [
        0,
        1
      ],
      [
        1,
        0
      ],
      [
        1,
        0
      ],
      [
        0,
        1
      ]
    ],
    "observedSizeRows": [
      [
        137,
        89,
        137,
        89
      ],
      [
        137,
        89,
        89,
        137
      ],
      [
        137,
        89,
        89,
        137
      ],
      [
        137,
        89,
        137,
        89
      ]
    ],
    "openObjectRewriteFollowsNewNameVerified": true,
    "outcome": "host_rename_exchange_oracle_pass",
    "packageInstallAttempted": false,
    "patchBytes": 31,
    "permissionsChanged": false,
    "persistentIdentityVerified": true,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48163576761",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "secondExchangeRestoresNamesVerified": true,
    "sharedGameplayVerified": false,
    "sourceRevision": "c5a3ebcb7db5dd6594e3b3585a8fcd7e66c4a2b9",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16219631415,
    "name": "black-host-rename-exchange-aggregate",
    "sizeBytes": 1089,
    "digest": "sha256:0522d59469d268204960e723842af2325d325fd50b59b2e6f22777f3c83401a4",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "628e49d33d50553f05cb84b83997ee9a73c1860f",
    "workflow": "fcb7551a7606a185335e13462f59a0343f0a1277"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact rename exchange observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_rename_exchange_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostRenameExchangeExecuted===false&&s.fixtureAssertions===12,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","bothNamesRemainPresentVerified","distinctOwnedObjectsVerified","hostRenameExchangeVerified","independentOffsetsPreservedVerified","nameExchangeVerified","openObjectRewriteFollowsNewNameVerified","persistentIdentityVerified","secondExchangeRestoresNamesVerified","temporaryDirectoryRetired"])req(a[k]===true,"measured "+k);
 for(const k of ["androidRenameExchangeExecuted","cleanupError","concurrentObserverAtomicityVerified","crashPersistenceTested","crossFilesystemTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(eq(a.observedOrders,[[0,1],[1,0],[1,0],[0,1]])&&eq(a.observedSizeRows,[[137,89,137,89],[137,89,89,137],[137,89,89,137],[137,89,137,89]])&&eq(a.observedOffsetRows,Array.from({length:4},()=>[17,29,0,0]))&&eq(a.observedLinkRows,Array.from({length:4},()=>[1,1,1,1])),"trace");
 req(a.comparedBytes===1808&&a.comparedBytes===a.observedSizeRows.flat().reduce((x,y)=>x+y,0)&&a.patchBytes===31&&a.exchangeCalls===2&&a.closedDescriptors===11,"counts");
 for(const k of ["Orders","SizeRows","OffsetRows","LinkRows","ImageSha256"])req(eq(a["observed"+k],s["expected"+k]),"oracle "+k);
 req(eq(a.expectedImageSha256,s.expectedImageSha256)&&a.comparedBytes===s.expectedComparedBytes&&a.patchBytes===s.expectedPatchBytes&&a.exchangeCalls===s.expectedExchangeCalls&&a.closedDescriptors===s.expectedClosedDescriptors,"reference");
 req(r.priorArchiveVerification.negativeControlsRejected===142&&r.priorArchiveVerification.androidPunchHoleExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_rename_exchange/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-rename-exchange.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===232,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:1808,exchangeCalls:2,hostRenameExchangeVerified:true,androidRenameExchangeExecuted:false}));
