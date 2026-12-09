import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48289997934.json"));
const expected={
  "run": 48289997934,
  "job": 148254641865,
  "sourceRevision": "9d8040666480a3d686293266e4961cfca7176773",
  "workflowConclusion": "success",
  "regressionRun": 48289998022,
  "regressionJob": 148254642422,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48288323917,
    "archiveOnly": true,
    "negativeControlsRejected": 176,
    "comparedBytes": 63,
    "discardedWriterReferencesCount": 2,
    "hostRightsTruncationVerified": true,
    "androidRightsTruncationExecuted": false
  },
  "selfTest": {
    "expectedBlockedWriteSizes": [
      29,
      61
    ],
    "expectedEmptyReads": 2,
    "expectedEofReads": 1,
    "fixtureAssertions": 14,
    "hostPipeBackpressureExecuted": false,
    "oracleSelfTestPassed": true,
    "referenceCapacities": [
      8192,
      65536,
      1048576
    ],
    "referenceComparedBytes": [
      12288,
      69632,
      1052672
    ],
    "referenceImageSha256": [
      "5125ac4696c02920a94ccd24bf9b45529cab8ccc1b662594d7a0496e86db9c75",
      "7d8e4f5236f8d28a83497a469f181645b821b82f84b461625995d3c05c9c4f89",
      "f3e52993d61aba11d7fae6eaaab03f5170be35256d532b8753181a2211416228"
    ],
    "referenceRows": [
      [
        [
          0,
          0,
          1
        ],
        [
          8192,
          1,
          0
        ],
        [
          8175,
          1,
          0
        ],
        [
          4096,
          1,
          1
        ],
        [
          8192,
          1,
          0
        ],
        [
          0,
          0,
          1
        ],
        [
          0,
          2,
          -1
        ]
      ],
      [
        [
          0,
          0,
          1
        ],
        [
          65536,
          1,
          0
        ],
        [
          65519,
          1,
          0
        ],
        [
          61440,
          1,
          1
        ],
        [
          65536,
          1,
          0
        ],
        [
          0,
          0,
          1
        ],
        [
          0,
          2,
          -1
        ]
      ],
      [
        [
          0,
          0,
          1
        ],
        [
          1048576,
          1,
          0
        ],
        [
          1048559,
          1,
          0
        ],
        [
          1044480,
          1,
          1
        ],
        [
          1048576,
          1,
          0
        ],
        [
          0,
          0,
          1
        ],
        [
          0,
          2,
          -1
        ]
      ]
    ]
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidPipeBackpressureExecuted": false,
    "blockingWaitTested": false,
    "capacityChanged": false,
    "capacityPreservedVerified": true,
    "cleanupError": false,
    "closedDescriptors": 2,
    "comparedBytes": 69632,
    "concurrentWritersTested": false,
    "emptyAndEofDistinguishedVerified": true,
    "emptyReads": 2,
    "emulatorExecuted": false,
    "eofReads": 1,
    "evidenceKind": "host_linux_owned_pipe_backpressure",
    "expectedImageSha256": "7d8e4f5236f8d28a83497a469f181645b821b82f84b461625995d3c05c9c4f89",
    "externalNetworkUsed": false,
    "finalCapacity": 65536,
    "freedSlotWritableVerified": true,
    "fullBackpressureVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPipeBackpressureVerified": true,
    "initialCapacity": 65536,
    "nativeArm64Verified": false,
    "noPartialSmallWriteVerified": true,
    "nonRoot": true,
    "observedBlockedWriteSizes": [
      29,
      61
    ],
    "observedImageSha256": "7d8e4f5236f8d28a83497a469f181645b821b82f84b461625995d3c05c9c4f89",
    "observedReadLengths": [
      17,
      4079,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096
    ],
    "observedRows": [
      [
        0,
        0,
        1
      ],
      [
        65536,
        1,
        0
      ],
      [
        65519,
        1,
        0
      ],
      [
        61440,
        1,
        1
      ],
      [
        65536,
        1,
        0
      ],
      [
        0,
        0,
        1
      ],
      [
        0,
        2,
        -1
      ]
    ],
    "observedWriteLengths": [
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096,
      4096
    ],
    "outcome": "host_pipe_backpressure_oracle_pass",
    "packageInstallAttempted": false,
    "pageSize": 4096,
    "partialLargeWriteTested": false,
    "partialPageStillBlockedVerified": true,
    "permissionsChanged": false,
    "physicalPageAllocationMeasured": false,
    "physicalPhonePairVerified": false,
    "pipeBuf": 4096,
    "pipePages": 16,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "refillOrderVerified": true,
    "retiredPollRegistrations": 2,
    "run": "48289997934",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "9d8040666480a3d686293266e4961cfca7176773",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "writtenBytes": 69632
  },
  "artifact": {
    "id": 16277430093,
    "name": "black-host-pipe-backpressure-aggregate",
    "sizeBytes": 1003,
    "digest": "sha256:913eb64b87dbb3868f7da71ce3bdc2455c2c4918738bded778b9c64a1c40bb1b",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "580f5667cbfe6fee839656ac5ec42e43cc6ed59d",
    "workflow": "349b3897c63b021593a5ba10bcd4cb66492ed9c3"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sum=a=>a.reduce((x,y)=>x+y,0);
function verify(r){
 req(eq(r,expected),"exact pipe backpressure observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_pipe_backpressure_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostPipeBackpressureExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","capacityPreservedVerified","emptyAndEofDistinguishedVerified","freedSlotWritableVerified","fullBackpressureVerified","hostPipeBackpressureVerified","noPartialSmallWriteVerified","partialPageStillBlockedVerified","refillOrderVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidPipeBackpressureExecuted","blockingWaitTested","capacityChanged","cleanupError","concurrentWritersTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","partialLargeWriteTested","permissionsChanged","physicalPageAllocationMeasured","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const c=a.initialCapacity,p=a.pageSize,n=a.pipePages;
 req(c===65536&&p===4096&&n===16&&c===p*n&&a.finalCapacity===c&&a.pipeBuf===p,"capacity");
 const rows=[[0,0,1],[c,1,0],[c-17,1,0],[c-p,1,1],[c,1,0],[0,0,1],[0,2,-1]];
 req(eq(a.observedRows,rows)&&eq(a.observedReadLengths,[17,p-17,...Array(n).fill(p)])&&eq(a.observedWriteLengths,Array(n+1).fill(p))&&eq(a.observedBlockedWriteSizes,[29,61]),"trace");
 req(a.comparedBytes===sum(a.observedReadLengths)&&a.writtenBytes===sum(a.observedWriteLengths)&&a.comparedBytes===a.writtenBytes&&a.comparedBytes===69632&&a.emptyReads===2&&a.eofReads===1&&a.closedDescriptors===2&&a.retiredPollRegistrations===2,"counts");
 const i=s.referenceCapacities.indexOf(c);
 req(i>=0&&eq(a.observedRows,s.referenceRows[i])&&a.comparedBytes===s.referenceComparedBytes[i]&&a.observedImageSha256===s.referenceImageSha256[i]&&a.expectedImageSha256===s.referenceImageSha256[i]&&eq(a.observedBlockedWriteSizes,s.expectedBlockedWriteSizes)&&a.emptyReads===s.expectedEmptyReads&&a.eofReads===s.expectedEofReads,"reference");
 req(r.priorArchiveVerification.negativeControlsRejected===176&&r.priorArchiveVerification.androidRightsTruncationExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_pipe_backpressure/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pipe-backpressure.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===210,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:69632,capacity:65536,hostPipeBackpressureVerified:true,androidPipeBackpressureExecuted:false}));
