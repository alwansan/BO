import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48288323917.json"));
const expected={
  "run": 48288323917,
  "job": 148248822824,
  "sourceRevision": "12e4e79c2966d61f9eeeab3dcdabbd3f0b45310e",
  "workflowConclusion": "success",
  "regressionRun": 48288323928,
  "regressionJob": 148248823200,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48286646404,
    "archiveOnly": true,
    "negativeControlsRejected": 305,
    "comparedBytes": 73728,
    "queryCount": 26,
    "enxioCount": 8,
    "hostSparseSeekVerified": true,
    "androidSparseSeekExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 7,
    "expectedClosedSockets": 2,
    "expectedComparedBytes": 63,
    "expectedEmptyChecks": 2,
    "expectedEofReadOrder": [
      0,
      2,
      1
    ],
    "expectedPayloadSha256": [
      "c7c0a58b8c79a657f7bbb684972fb6c71c349e2616485326b48cb42befd720bd",
      "4ea3b77db911f7a633f48d880692761dc737241151418a64ffd53f4e47189f49",
      "d7c89d6dd97f49ff8d1e1fa205e11e52ebf4b3a6515b3458a6671b9c3981244a"
    ],
    "expectedReadiness": [
      [
        0,
        0,
        0,
        0
      ],
      [
        0,
        0,
        0,
        1
      ],
      [
        2,
        0,
        0,
        0
      ],
      [
        2,
        0,
        0,
        1
      ],
      [
        2,
        0,
        2,
        0
      ],
      [
        2,
        1,
        2,
        0
      ],
      [
        2,
        0,
        2,
        0
      ],
      [
        2,
        2,
        2,
        0
      ],
      [
        2,
        2,
        2,
        0
      ]
    ],
    "expectedReceivedRights": [
      0,
      1
    ],
    "expectedRetiredPollRegistrations": 4,
    "expectedSentRights": [
      1,
      2
    ],
    "expectedTruncatedControl": [
      1,
      1
    ],
    "fixtureAssertions": 14,
    "hostRightsTruncationExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidRightsTruncationExecuted": false,
    "cleanupError": false,
    "closedDescriptors": 7,
    "closedSockets": 2,
    "comparedBytes": 63,
    "concurrentAccessTested": false,
    "crossProcessTested": false,
    "discardedWriterReferencesCount": 2,
    "emptyChecks": 2,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_scm_rights_truncation",
    "expectedPayloadSha256": [
      "c7c0a58b8c79a657f7bbb684972fb6c71c349e2616485326b48cb42befd720bd",
      "4ea3b77db911f7a633f48d880692761dc737241151418a64ffd53f4e47189f49",
      "d7c89d6dd97f49ff8d1e1fa205e11e52ebf4b3a6515b3458a6671b9c3981244a"
    ],
    "externalNetworkUsed": false,
    "fullControlTransferTested": false,
    "globalDescriptorLeakScanPerformed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostRightsTruncationVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedEofReadOrder": [
      0,
      2,
      1
    ],
    "observedPayloadSha256": [
      "c7c0a58b8c79a657f7bbb684972fb6c71c349e2616485326b48cb42befd720bd",
      "4ea3b77db911f7a633f48d880692761dc737241151418a64ffd53f4e47189f49",
      "d7c89d6dd97f49ff8d1e1fa205e11e52ebf4b3a6515b3458a6671b9c3981244a"
    ],
    "observedReadiness": [
      [
        0,
        0,
        0,
        0
      ],
      [
        0,
        0,
        0,
        1
      ],
      [
        2,
        0,
        0,
        0
      ],
      [
        2,
        0,
        0,
        1
      ],
      [
        2,
        0,
        2,
        0
      ],
      [
        2,
        1,
        2,
        0
      ],
      [
        2,
        0,
        2,
        0
      ],
      [
        2,
        2,
        2,
        0
      ],
      [
        2,
        2,
        2,
        0
      ]
    ],
    "observedReceivedRights": [
      0,
      1
    ],
    "observedSentRights": [
      1,
      2
    ],
    "observedTruncatedControl": [
      1,
      1
    ],
    "outcome": "host_rights_truncation_oracle_pass",
    "packageInstallAttempted": false,
    "partialControlDiscardEofVerified": true,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "queuedWriterReferenceVerified": true,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPayloadRetained": false,
    "receivedCloexecVerified": true,
    "receivedRightsCount": 1,
    "retainedWriterCloseEofVerified": true,
    "retainedWriterIdentityVerified": true,
    "retainedWriterPayloadVerified": true,
    "retiredPollRegistrations": 4,
    "run": "48288323917",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sentRightsCount": 3,
    "sharedGameplayVerified": false,
    "sourceRevision": "12e4e79c2966d61f9eeeab3dcdabbd3f0b45310e",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "zeroControlDiscardEofVerified": true
  },
  "artifact": {
    "id": 16274832235,
    "name": "black-host-rights-truncation-aggregate",
    "sizeBytes": 1069,
    "digest": "sha256:3be8e35e44fd7c82afcb719231876e949a11502bef8a92c07d7c9839d243a869",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "e476b13afca09fad066f07800418ba39b36685d2",
    "workflow": "e4cdec5661054acc74c6abee834173c2855e2e48"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sum=a=>a.reduce((x,y)=>x+y,0);
function verify(r){
 req(eq(r,expected),"exact rights truncation observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_rights_truncation_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostRightsTruncationExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","hostRightsTruncationVerified","partialControlDiscardEofVerified","queuedWriterReferenceVerified","receivedCloexecVerified","retainedWriterCloseEofVerified","retainedWriterIdentityVerified","retainedWriterPayloadVerified","zeroControlDiscardEofVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidRightsTruncationExecuted","cleanupError","concurrentAccessTested","crossProcessTested","emulatorExecuted","externalNetworkUsed","fullControlTransferTested","globalDescriptorLeakScanPerformed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const rows=[[0,0,0,0],[0,0,0,1],[2,0,0,0],[2,0,0,1],[2,0,2,0],[2,1,2,0],[2,0,2,0],[2,2,2,0],[2,2,2,0]];
 req(eq(a.observedReadiness,rows)&&eq(a.observedSentRights,[1,2])&&eq(a.observedReceivedRights,[0,1])&&eq(a.observedEofReadOrder,[0,2,1])&&eq(a.observedTruncatedControl,[1,1]),"trace");
 req(a.sentRightsCount===sum(a.observedSentRights)&&a.sentRightsCount===3&&a.receivedRightsCount===sum(a.observedReceivedRights)&&a.receivedRightsCount===1&&a.discardedWriterReferencesCount===a.sentRightsCount-a.receivedRightsCount&&a.discardedWriterReferencesCount===2,"rights counts");
 req(a.comparedBytes===7+9+47&&a.emptyChecks===2&&a.closedDescriptors===7&&a.closedSockets===2&&a.retiredPollRegistrations===4,"counts");
 for(const k of ["Readiness","SentRights","ReceivedRights","EofReadOrder","TruncatedControl","PayloadSha256"])req(eq(a["observed"+k],s["expected"+k]),"oracle "+k);
 req(eq(a.expectedPayloadSha256,s.expectedPayloadSha256)&&a.comparedBytes===s.expectedComparedBytes&&a.emptyChecks===s.expectedEmptyChecks&&a.closedDescriptors===s.expectedClosedDescriptors&&a.closedSockets===s.expectedClosedSockets&&a.retiredPollRegistrations===s.expectedRetiredPollRegistrations,"reference");
 req(r.priorArchiveVerification.negativeControlsRejected===305&&r.priorArchiveVerification.androidSparseSeekExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_rights_truncation/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-rights-truncation.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===176,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:63,discardedWriterReferencesCount:2,hostRightsTruncationVerified:true,androidRightsTruncationExecuted:false}));
