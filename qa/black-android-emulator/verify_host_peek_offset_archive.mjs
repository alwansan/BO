import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48159896627.json"));
const expected={
  "run": 48159896627,
  "job": 147809289151,
  "sourceRevision": "f6db37ed38c9457e0a17aae2217fe5581a6a6f67",
  "workflowConclusion": "success",
  "regressionRun": 48159896584,
  "regressionJob": 147809289754,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48154234948,
    "archiveOnly": true,
    "negativeControlsRejected": 158,
    "duplicatedBytes": 139,
    "comparedBytes": 289,
    "hostPipeTeeVerified": true,
    "androidPipeTeeExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 215,
    "expectedEmptyChecks": 3,
    "expectedPeekComparedBytes": 92,
    "expectedPeekCounts": [
      11,
      13,
      17,
      12,
      23,
      8,
      8
    ],
    "expectedPeekSha256": "531bc28616c50908219b2238f58972f4120fdea012c5170d38824d8ebd747d42",
    "expectedReadComparedBytes": 123,
    "expectedReadCounts": [
      19,
      35,
      52,
      17
    ],
    "expectedReadSha256": "c769d50c6a885bbc5999e3bb48f6c76c4aa7d0ac468ebe674c30ac44a3387ed3",
    "expectedStates": [
      [
        -1,
        0
      ],
      [
        7,
        1
      ],
      [
        18,
        1
      ],
      [
        31,
        1
      ],
      [
        12,
        1
      ],
      [
        29,
        1
      ],
      [
        0,
        1
      ],
      [
        12,
        1
      ],
      [
        29,
        1
      ],
      [
        29,
        1
      ],
      [
        52,
        1
      ],
      [
        0,
        0
      ],
      [
        0,
        0
      ],
      [
        -1,
        1
      ],
      [
        -1,
        1
      ],
      [
        -1,
        1
      ],
      [
        -1,
        0
      ],
      [
        -1,
        0
      ]
    ],
    "expectedWriteCounts": [
      83,
      23,
      17
    ],
    "fixtureAssertions": 12,
    "hostPeekOffsetExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "allSentBytesConsumedExactlyOnceVerified": true,
    "androidPeekOffsetExecuted": false,
    "cleanupError": false,
    "closedSockets": 2,
    "comparedBytes": 215,
    "concurrentReadersTested": false,
    "cursorAdvancesOnPeekVerified": true,
    "cursorClampsAtZeroVerified": true,
    "cursorRetreatsOnConsumeVerified": true,
    "datagramPeekOffsetTested": false,
    "defaultRepeatedPeekVerified": true,
    "emptyChecks": 3,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_unix_stream_peek_offset",
    "expectedPeekSha256": "531bc28616c50908219b2238f58972f4120fdea012c5170d38824d8ebd747d42",
    "expectedReadSha256": "c769d50c6a885bbc5999e3bb48f6c76c4aa7d0ac468ebe674c30ac44a3387ed3",
    "externalNetworkUsed": false,
    "freshDataAtCursorVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPeekOffsetVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedPeekCounts": [
      11,
      13,
      17,
      12,
      23,
      8,
      8
    ],
    "observedPeekSha256": "531bc28616c50908219b2238f58972f4120fdea012c5170d38824d8ebd747d42",
    "observedReadCounts": [
      19,
      35,
      52,
      17
    ],
    "observedReadSha256": "c769d50c6a885bbc5999e3bb48f6c76c4aa7d0ac468ebe674c30ac44a3387ed3",
    "observedStates": [
      [
        -1,
        0
      ],
      [
        7,
        1
      ],
      [
        18,
        1
      ],
      [
        31,
        1
      ],
      [
        12,
        1
      ],
      [
        29,
        1
      ],
      [
        0,
        1
      ],
      [
        12,
        1
      ],
      [
        29,
        1
      ],
      [
        29,
        1
      ],
      [
        52,
        1
      ],
      [
        0,
        0
      ],
      [
        0,
        0
      ],
      [
        -1,
        1
      ],
      [
        -1,
        1
      ],
      [
        -1,
        1
      ],
      [
        -1,
        0
      ],
      [
        -1,
        0
      ]
    ],
    "observedWriteCounts": [
      83,
      23,
      17
    ],
    "outcome": "host_peek_offset_oracle_pass",
    "packageInstallAttempted": false,
    "peekAtEndEagainWhileReadableVerified": true,
    "peekComparedBytes": 92,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "readComparedBytes": 123,
    "retiredRegistrations": 1,
    "run": "48159896627",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "f6db37ed38c9457e0a17aae2217fe5581a6a6f67",
    "stage": "complete",
    "tcpPeekOffsetTested": false,
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16213553247,
    "name": "black-host-peek-offset-aggregate",
    "sizeBytes": 1025,
    "digest": "sha256:0d5330ca6ede4fc54c2ac0c86ec915bdb407c31a02c600c7492b9593c6b8c9de",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "c20d41d04a1641abf7832e1168f874f9a00a0906",
    "workflow": "0bad0757818526f1709002b1410b08140ece2b29"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sum=a=>a.reduce((x,y)=>x+y,0);
function verify(r){
 req(eq(r,expected),"exact UNIX stream peek offset observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_peek_offset_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostPeekOffsetExecuted===false&&s.fixtureAssertions===12,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","allSentBytesConsumedExactlyOnceVerified","cursorAdvancesOnPeekVerified","cursorClampsAtZeroVerified","cursorRetreatsOnConsumeVerified","defaultRepeatedPeekVerified","freshDataAtCursorVerified","hostPeekOffsetVerified","peekAtEndEagainWhileReadableVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidPeekOffsetExecuted","cleanupError","concurrentReadersTested","datagramPeekOffsetTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","tcpPeekOffsetTested","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(eq(a.observedStates,[[-1,0],[7,1],[18,1],[31,1],[12,1],[29,1],[0,1],[12,1],[29,1],[29,1],[52,1],[0,0],[0,0],[-1,1],[-1,1],[-1,1],[-1,0],[-1,0]])&&eq(a.observedWriteCounts,[83,23,17])&&eq(a.observedPeekCounts,[11,13,17,12,23,8,8])&&eq(a.observedReadCounts,[19,35,52,17]),"trace");
 req(a.closedSockets===2&&a.retiredRegistrations===1&&a.emptyChecks===3&&a.peekComparedBytes===92&&a.readComparedBytes===123&&a.comparedBytes===215,"counts");
 req(sum(a.observedWriteCounts)===sum(a.observedReadCounts)&&sum(a.observedReadCounts)===a.readComparedBytes&&sum(a.observedPeekCounts)===a.peekComparedBytes&&a.peekComparedBytes+a.readComparedBytes===a.comparedBytes,"accounting");
 for(const k of ["States","WriteCounts","PeekCounts","ReadCounts","PeekSha256","ReadSha256"])req(eq(a["observed"+k],s["expected"+k]),"oracle "+k);
 req(a.expectedPeekSha256===a.observedPeekSha256&&a.expectedReadSha256===a.observedReadSha256&&a.comparedBytes===s.expectedComparedBytes&&a.peekComparedBytes===s.expectedPeekComparedBytes&&a.readComparedBytes===s.expectedReadComparedBytes&&a.emptyChecks===s.expectedEmptyChecks,"reference");
 req(r.priorArchiveVerification.negativeControlsRejected===158&&r.priorArchiveVerification.androidPipeTeeExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_peek_offset/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-peek-offset.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===177,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,peekComparedBytes:92,readComparedBytes:123,comparedBytes:215,hostPeekOffsetVerified:true,androidPeekOffsetExecuted:false}));
