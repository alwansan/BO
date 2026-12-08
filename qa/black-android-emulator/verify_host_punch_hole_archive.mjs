import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48161686064.json"));
const expected={
  "run": 48161686064,
  "job": 147815589525,
  "sourceRevision": "e9e480f12b8933c712781b97d436829a9a8f6705",
  "workflowConclusion": "success",
  "regressionRun": 48161685917,
  "regressionJob": 147815589444,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48159896627,
    "archiveOnly": true,
    "negativeControlsRejected": 177,
    "peekComparedBytes": 92,
    "readComparedBytes": 123,
    "comparedBytes": 215,
    "hostPeekOffsetVerified": true,
    "androidPeekOffsetExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 99208,
    "expectedImageSha256": [
      "dce5ae4a4b608e12aa2f38ace9f7f319637d6a268f4e62151feedd48c12e9492",
      "9b3ada149957edbaa8b08de7e50dc3016e0940ee59c59d00bd48c5cae1a9b7f3",
      "a2a2a1889399d92b910854a5b87f76d91c6d7a944e148ccc6b597959f61b19ac",
      "89faabf6b6af1adad4753ab80f599be700a13216ad05c1d096d9443bbe44359a"
    ],
    "expectedOffsets": [
      [
        47,
        113
      ],
      [
        47,
        113
      ],
      [
        47,
        113
      ],
      [
        47,
        113
      ]
    ],
    "expectedPatchBytes": 73,
    "expectedPunchRanges": [
      [
        1021,
        8237
      ],
      [
        4128,
        23
      ]
    ],
    "expectedSizePairs": [
      [
        12401,
        12401
      ],
      [
        12401,
        12401
      ],
      [
        12401,
        12401
      ],
      [
        12401,
        12401
      ]
    ],
    "expectedZeroCounts": [
      [
        0,
        0
      ],
      [
        8237,
        8237
      ],
      [
        8164,
        8164
      ],
      [
        8187,
        8187
      ]
    ],
    "fixtureAssertions": 12,
    "hostPunchHoleExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidPunchHoleExecuted": false,
    "cleanupError": false,
    "closedDescriptors": 2,
    "comparedBytes": 99208,
    "concurrentWritersTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_file_punch_hole_keep_size",
    "exactRangeZeroVerified": true,
    "expectedImageSha256": [
      "dce5ae4a4b608e12aa2f38ace9f7f319637d6a268f4e62151feedd48c12e9492",
      "9b3ada149957edbaa8b08de7e50dc3016e0940ee59c59d00bd48c5cae1a9b7f3",
      "a2a2a1889399d92b910854a5b87f76d91c6d7a944e148ccc6b597959f61b19ac",
      "89faabf6b6af1adad4753ab80f599be700a13216ad05c1d096d9443bbe44359a"
    ],
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPunchHoleVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      [
        "dce5ae4a4b608e12aa2f38ace9f7f319637d6a268f4e62151feedd48c12e9492",
        "dce5ae4a4b608e12aa2f38ace9f7f319637d6a268f4e62151feedd48c12e9492"
      ],
      [
        "9b3ada149957edbaa8b08de7e50dc3016e0940ee59c59d00bd48c5cae1a9b7f3",
        "9b3ada149957edbaa8b08de7e50dc3016e0940ee59c59d00bd48c5cae1a9b7f3"
      ],
      [
        "a2a2a1889399d92b910854a5b87f76d91c6d7a944e148ccc6b597959f61b19ac",
        "a2a2a1889399d92b910854a5b87f76d91c6d7a944e148ccc6b597959f61b19ac"
      ],
      [
        "89faabf6b6af1adad4753ab80f599be700a13216ad05c1d096d9443bbe44359a",
        "89faabf6b6af1adad4753ab80f599be700a13216ad05c1d096d9443bbe44359a"
      ]
    ],
    "observedOffsets": [
      [
        47,
        113
      ],
      [
        47,
        113
      ],
      [
        47,
        113
      ],
      [
        47,
        113
      ]
    ],
    "observedPunchRanges": [
      [
        1021,
        8237
      ],
      [
        4128,
        23
      ]
    ],
    "observedSizePairs": [
      [
        12401,
        12401
      ],
      [
        12401,
        12401
      ],
      [
        12401,
        12401
      ],
      [
        12401,
        12401
      ]
    ],
    "observedZeroCounts": [
      [
        0,
        0
      ],
      [
        8237,
        8237
      ],
      [
        8164,
        8164
      ],
      [
        8187,
        8187
      ]
    ],
    "offsetsPreservedVerified": true,
    "outcome": "host_punch_hole_oracle_pass",
    "outsideRangePreservedVerified": true,
    "overlappingSecondPunchVerified": true,
    "packageInstallAttempted": false,
    "patchBytes": 73,
    "permissionsChanged": false,
    "physicalAllocationVerified": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "rewriteInsidePunchedRangeVerified": true,
    "run": "48161686064",
    "sameOwnedFileIndependentOpensVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sizePreservedVerified": true,
    "sourceRevision": "e9e480f12b8933c712781b97d436829a9a8f6705",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16215986410,
    "name": "black-host-punch-hole-aggregate",
    "sizeBytes": 1120,
    "digest": "sha256:b8c32ad96d2ba299b2d7005e5b3af37f902f6df61ce1e38b4aa82d5ab99b52fa",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "c6efa5fc8361aa0df2cc86abea870c6cbab5af8a",
    "workflow": "9b82397668c096502deaf45c9ce3d11a4995d6c3"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact file punch hole observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_punch_hole_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostPunchHoleExecuted===false&&s.fixtureAssertions===12,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","exactRangeZeroVerified","hostPunchHoleVerified","offsetsPreservedVerified","outsideRangePreservedVerified","overlappingSecondPunchVerified","rewriteInsidePunchedRangeVerified","sameOwnedFileIndependentOpensVerified","sizePreservedVerified","temporaryDirectoryRetired"])req(a[k]===true,"measured "+k);
 for(const k of ["androidPunchHoleExecuted","cleanupError","concurrentWritersTested","crashPersistenceTested","crossFilesystemTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalAllocationVerified","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(eq(a.observedPunchRanges,[[1021,8237],[4128,23]])&&eq(a.observedOffsets,Array.from({length:4},()=>[47,113]))&&eq(a.observedSizePairs,Array.from({length:4},()=>[12401,12401]))&&eq(a.observedZeroCounts,[0,8237,8164,8187].map(n=>[n,n])),"trace");
 req(a.comparedBytes===99208&&a.comparedBytes===a.observedSizePairs.flat().reduce((x,y)=>x+y,0)&&a.patchBytes===73&&a.closedDescriptors===2,"counts");
 for(const k of ["PunchRanges","Offsets","SizePairs","ZeroCounts"])req(eq(a["observed"+k],s["expected"+k]),"oracle "+k);
 req(eq(a.observedImageSha256,s.expectedImageSha256.map(x=>[x,x]))&&eq(a.expectedImageSha256,s.expectedImageSha256)&&a.comparedBytes===s.expectedComparedBytes&&a.patchBytes===s.expectedPatchBytes,"reference");
 req(r.priorArchiveVerification.negativeControlsRejected===177&&r.priorArchiveVerification.androidPeekOffsetExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_punch_hole/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-punch-hole.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===142,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:99208,patchBytes:73,hostPunchHoleVerified:true,androidPunchHoleExecuted:false}));
