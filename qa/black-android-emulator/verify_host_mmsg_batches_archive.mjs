import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48283219559.json"));
const expected={
  "run": 48283219559,
  "job": 148230990329,
  "sourceRevision": "079b0f6b8dae7b2f94d1033b879647931bcf76b5",
  "workflowConclusion": "success",
  "regressionRun": 48283219213,
  "regressionJob": 148230989238,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48281431101,
    "archiveOnly": true,
    "negativeControlsRejected": 54,
    "fixtureOperationCountMismatch": true,
    "sourceQueryCount": 13,
    "sourceSetCount": 11,
    "hostOfdRangeLocksExecuted": false,
    "androidOfdRangeLocksExecuted": false,
    "artifactCount": 0
  },
  "selfTest": {
    "expectedComparedBytes": 291,
    "expectedCopiedBytes": 136,
    "expectedCopiedLengths": [
      [
        0,
        37,
        29
      ],
      [
        19
      ],
      [
        51
      ]
    ],
    "expectedEmptyChecks": 2,
    "expectedGuardBytes": 155,
    "expectedGuardCounts": [
      [
        16,
        35,
        8,
        24
      ],
      [
        8
      ],
      [
        8,
        25,
        31
      ]
    ],
    "expectedImageSha256": [
      [
        "57f52e8a0c54a7f08350c602fa6852ff59e4e246fbe38aa369bdd7b7e89e013f",
        "cf672e50c81da315927570f5daac52b9e0cc1d5291d63176c17e62b6afbbb133",
        "92fa2a9e141ebc49f3d511e890b71ef865290e0af78720900ddd9d6040cafc6b",
        "13acf1f67640cb66febc57ec05fdb5102c27b60453fdcfaf357ddff1f224d058"
      ],
      [
        "c005d5d242ca70647abc5873ac6edd918f4dedf6042d0479e1c59a1a67b76ea4"
      ],
      [
        "e9df14a3953c4dd14b92e2b5beb48f39e063aba8d4c91f490765f5cc06725b70",
        "1f79011a4efa3405b3fff0780f17e348593bb1cc3386859c7442e6a17b622cec",
        "c4c119c5722e2fc985cefd5e55e7d5a2bd0c8d6c9e0d34649a6244e181fc4d04"
      ]
    ],
    "expectedReadiness": [
      0,
      1,
      0,
      0,
      1,
      1,
      0,
      0
    ],
    "expectedReceiveCounts": [
      3,
      1,
      1
    ],
    "expectedReportedLengths": [
      [
        0,
        37,
        83
      ],
      [
        19
      ],
      [
        51
      ]
    ],
    "expectedSendCounts": [
      3,
      2
    ],
    "expectedSendLengths": [
      [
        0,
        37,
        83
      ],
      [
        19,
        51
      ]
    ],
    "expectedSentBytes": 190,
    "expectedTruncated": [
      [
        0,
        0,
        1
      ],
      [
        0
      ],
      [
        0
      ]
    ],
    "fixtureAssertions": 14,
    "hostMmsgBatchesExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidMmsgBatchesExecuted": false,
    "batchOrderVerified": true,
    "batchTimeoutTested": false,
    "cleanupError": false,
    "closedSockets": 2,
    "comparedBytes": 291,
    "concurrentReadersTested": false,
    "controlMessagesTested": false,
    "copiedBytes": 136,
    "emptyBatchEagainVerified": true,
    "emptyChecks": 2,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_unix_datagram_mmsg_batches",
    "expectedImageSha256": [
      [
        "57f52e8a0c54a7f08350c602fa6852ff59e4e246fbe38aa369bdd7b7e89e013f",
        "cf672e50c81da315927570f5daac52b9e0cc1d5291d63176c17e62b6afbbb133",
        "92fa2a9e141ebc49f3d511e890b71ef865290e0af78720900ddd9d6040cafc6b",
        "13acf1f67640cb66febc57ec05fdb5102c27b60453fdcfaf357ddff1f224d058"
      ],
      [
        "c005d5d242ca70647abc5873ac6edd918f4dedf6042d0479e1c59a1a67b76ea4"
      ],
      [
        "e9df14a3953c4dd14b92e2b5beb48f39e063aba8d4c91f490765f5cc06725b70",
        "1f79011a4efa3405b3fff0780f17e348593bb1cc3386859c7442e6a17b622cec",
        "c4c119c5722e2fc985cefd5e55e7d5a2bd0c8d6c9e0d34649a6244e181fc4d04"
      ]
    ],
    "externalNetworkUsed": false,
    "guardBytes": 155,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostMmsgBatchesVerified": true,
    "nativeArm64Verified": false,
    "networkDatagramsTested": false,
    "nonRoot": true,
    "observedCopiedLengths": [
      [
        0,
        37,
        29
      ],
      [
        19
      ],
      [
        51
      ]
    ],
    "observedGuardCounts": [
      [
        16,
        35,
        8,
        24
      ],
      [
        8
      ],
      [
        8,
        25,
        31
      ]
    ],
    "observedImageSha256": [
      [
        "57f52e8a0c54a7f08350c602fa6852ff59e4e246fbe38aa369bdd7b7e89e013f",
        "cf672e50c81da315927570f5daac52b9e0cc1d5291d63176c17e62b6afbbb133",
        "92fa2a9e141ebc49f3d511e890b71ef865290e0af78720900ddd9d6040cafc6b",
        "13acf1f67640cb66febc57ec05fdb5102c27b60453fdcfaf357ddff1f224d058"
      ],
      [
        "c005d5d242ca70647abc5873ac6edd918f4dedf6042d0479e1c59a1a67b76ea4"
      ],
      [
        "e9df14a3953c4dd14b92e2b5beb48f39e063aba8d4c91f490765f5cc06725b70",
        "1f79011a4efa3405b3fff0780f17e348593bb1cc3386859c7442e6a17b622cec",
        "c4c119c5722e2fc985cefd5e55e7d5a2bd0c8d6c9e0d34649a6244e181fc4d04"
      ]
    ],
    "observedReadiness": [
      0,
      1,
      0,
      0,
      1,
      1,
      0,
      0
    ],
    "observedReceiveCounts": [
      3,
      1,
      1
    ],
    "observedReportedLengths": [
      [
        0,
        37,
        83
      ],
      [
        19
      ],
      [
        51
      ]
    ],
    "observedSendCounts": [
      3,
      2
    ],
    "observedSendLengths": [
      [
        0,
        37,
        83
      ],
      [
        19,
        51
      ]
    ],
    "observedTruncated": [
      [
        0,
        0,
        1
      ],
      [
        0
      ],
      [
        0
      ]
    ],
    "outcome": "host_mmsg_batches_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "retiredPollRegistrations": 1,
    "run": "48283219559",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sentBytes": 190,
    "sharedGameplayVerified": false,
    "shortBatchVerified": true,
    "singleSlotLeavesPendingVerified": true,
    "sourceRevision": "079b0f6b8dae7b2f94d1033b879647931bcf76b5",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "truncatedFullLengthVerified": true,
    "unusedSlotGuardVerified": true,
    "zeroLengthMessageVerified": true
  },
  "artifact": {
    "id": 16273380757,
    "name": "black-host-mmsg-batches-aggregate",
    "sizeBytes": 1317,
    "digest": "sha256:8d6d44121969a2ee451328f8e2c14397043ab2ae34d5556e163ca65b3919db77",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "a1274add6d5918ec5207d7a71988fda86d90a6cc",
    "workflow": "a06b63fe01e782328f2e4465e5121972da3c6bd5"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sum=a=>a.flat().reduce((x,y)=>x+y,0);
function verify(r){
 req(eq(r,expected),"exact mmsg batch observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_mmsg_batches_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostMmsgBatchesExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","batchOrderVerified","emptyBatchEagainVerified","hostMmsgBatchesVerified","shortBatchVerified","singleSlotLeavesPendingVerified","truncatedFullLengthVerified","unusedSlotGuardVerified","zeroLengthMessageVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidMmsgBatchesExecuted","batchTimeoutTested","cleanupError","concurrentReadersTested","controlMessagesTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","networkDatagramsTested","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(eq(a.observedSendCounts,[3,2])&&eq(a.observedReceiveCounts,[3,1,1])&&eq(a.observedSendLengths,[[0,37,83],[19,51]])&&eq(a.observedReportedLengths,[[0,37,83],[19],[51]])&&eq(a.observedCopiedLengths,[[0,37,29],[19],[51]])&&eq(a.observedTruncated,[[0,0,1],[0],[0]])&&eq(a.observedGuardCounts,[[16,35,8,24],[8],[8,25,31]])&&eq(a.observedReadiness,[0,1,0,0,1,1,0,0]),"trace");
 req(a.sentBytes===190&&a.sentBytes===sum(a.observedSendLengths)&&a.sentBytes===sum(a.observedReportedLengths)&&a.copiedBytes===136&&a.copiedBytes===sum(a.observedCopiedLengths)&&a.guardBytes===155&&a.guardBytes===sum(a.observedGuardCounts)&&a.comparedBytes===291&&a.comparedBytes===a.copiedBytes+a.guardBytes&&a.emptyChecks===2&&a.closedSockets===2&&a.retiredPollRegistrations===1,"counts");
 for(const k of ["SendCounts","ReceiveCounts","SendLengths","ReportedLengths","CopiedLengths","Truncated","GuardCounts","Readiness","ImageSha256"])req(eq(a["observed"+k],s["expected"+k]),"oracle "+k);
 req(eq(a.expectedImageSha256,s.expectedImageSha256)&&a.comparedBytes===s.expectedComparedBytes&&a.sentBytes===s.expectedSentBytes&&a.copiedBytes===s.expectedCopiedBytes&&a.guardBytes===s.expectedGuardBytes&&a.emptyChecks===s.expectedEmptyChecks,"reference");
 req(r.priorArchiveVerification.negativeControlsRejected===54&&r.priorArchiveVerification.hostOfdRangeLocksExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_mmsg_batches/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-mmsg-batches.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===182,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:291,sentBytes:190,copiedBytes:136,hostMmsgBatchesVerified:true,androidMmsgBatchesExecuted:false}));
