import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48291624689.json"));
const expected={
  "run": 48291624689,
  "job": 148260291573,
  "sourceRevision": "1eaeb7e11f8a3cebf9ae2b24af79d5ca7c8dbcf3",
  "workflowConclusion": "success",
  "regressionRun": 48291624602,
  "regressionJob": 148260290927,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48289997934,
    "archiveOnly": true,
    "negativeControlsRejected": 210,
    "comparedBytes": 69632,
    "capacity": 65536,
    "hostPipeBackpressureVerified": true,
    "androidPipeBackpressureExecuted": false
  },
  "selfTest": {
    "expectedBlockedWrites": [
      "6",
      "1"
    ],
    "expectedEmptyReads": 2,
    "expectedOperations": [
      [
        "write",
        "18446744073709551609"
      ],
      [
        "blocked_write",
        "6"
      ],
      [
        "write",
        "5"
      ],
      [
        "blocked_write",
        "1"
      ],
      [
        "read",
        "18446744073709551614"
      ],
      [
        "empty_read",
        null
      ],
      [
        "write",
        "18446744073709551613"
      ],
      [
        "write",
        "1"
      ],
      [
        "read",
        "18446744073709551614"
      ],
      [
        "write",
        "19"
      ],
      [
        "write",
        "23"
      ],
      [
        "read",
        "42"
      ],
      [
        "empty_read",
        null
      ]
    ],
    "expectedReadiness": [
      [
        0,
        1
      ],
      [
        1,
        1
      ],
      [
        1,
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
      ],
      [
        0,
        1
      ],
      [
        1,
        1
      ],
      [
        1,
        0
      ],
      [
        0,
        1
      ],
      [
        1,
        1
      ],
      [
        1,
        1
      ],
      [
        0,
        1
      ],
      [
        0,
        1
      ]
    ],
    "expectedReads": [
      "18446744073709551614",
      "18446744073709551614",
      "42"
    ],
    "expectedReferenceCounters": [
      "0",
      "18446744073709551609",
      "18446744073709551609",
      "18446744073709551614",
      "18446744073709551614",
      "0",
      "0",
      "18446744073709551613",
      "18446744073709551614",
      "0",
      "19",
      "42",
      "0",
      "0"
    ],
    "expectedTotalRead": "36893488147419103270",
    "expectedTotalWritten": "36893488147419103270",
    "expectedTraceSha256": "798bda01de412dff21addd7bf50037789c0c71247b71e0c17e993373749778f9",
    "expectedWrites": [
      "18446744073709551609",
      "5",
      "18446744073709551613",
      "1",
      "19",
      "23"
    ],
    "fixtureAssertions": 14,
    "hostEventfdSaturationExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidEventfdSaturationExecuted": false,
    "blockingWaitTested": false,
    "cleanupError": false,
    "closedDescriptors": 1,
    "concurrentWritersTested": false,
    "emptyReadEagainVerified": true,
    "emptyReads": 2,
    "emulatorExecuted": false,
    "epollRearmTested": false,
    "evidenceKind": "host_linux_owned_eventfd_saturation",
    "exactLimitVerified": true,
    "expectedTraceSha256": "798bda01de412dff21addd7bf50037789c0c71247b71e0c17e993373749778f9",
    "externalNetworkUsed": false,
    "fullLimitReadResetsVerified": true,
    "fullLimitWriteRejectionVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostEventfdSaturationVerified": true,
    "hostMachine": "x86_64",
    "kernelOverflowTested": false,
    "maximumCounter": "18446744073709551614",
    "nativeArm64Verified": false,
    "nearLimitRejectionVerified": true,
    "nonRoot": true,
    "normalAccumulationAfterRecoveryVerified": true,
    "observedBlockedWrites": [
      "6",
      "1"
    ],
    "observedOperations": [
      [
        "write",
        "18446744073709551609"
      ],
      [
        "blocked_write",
        "6"
      ],
      [
        "write",
        "5"
      ],
      [
        "blocked_write",
        "1"
      ],
      [
        "read",
        "18446744073709551614"
      ],
      [
        "empty_read",
        null
      ],
      [
        "write",
        "18446744073709551613"
      ],
      [
        "write",
        "1"
      ],
      [
        "read",
        "18446744073709551614"
      ],
      [
        "write",
        "19"
      ],
      [
        "write",
        "23"
      ],
      [
        "read",
        "42"
      ],
      [
        "empty_read",
        null
      ]
    ],
    "observedReadiness": [
      [
        0,
        1
      ],
      [
        1,
        1
      ],
      [
        1,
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
      ],
      [
        0,
        1
      ],
      [
        1,
        1
      ],
      [
        1,
        0
      ],
      [
        0,
        1
      ],
      [
        1,
        1
      ],
      [
        1,
        1
      ],
      [
        0,
        1
      ],
      [
        0,
        1
      ]
    ],
    "observedReads": [
      "18446744073709551614",
      "18446744073709551614",
      "42"
    ],
    "observedTraceSha256": "798bda01de412dff21addd7bf50037789c0c71247b71e0c17e993373749778f9",
    "observedWrites": [
      "18446744073709551609",
      "5",
      "18446744073709551613",
      "1",
      "19",
      "23"
    ],
    "outcome": "host_eventfd_saturation_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "retiredPollRegistrations": 1,
    "run": "48291624689",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "semaphoreModeTested": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "1eaeb7e11f8a3cebf9ae2b24af79d5ca7c8dbcf3",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "totalRead": "36893488147419103270",
    "totalWritten": "36893488147419103270",
    "writableRecoveryVerified": true
  },
  "artifact": {
    "id": 16278885650,
    "name": "black-host-eventfd-saturation-aggregate",
    "sizeBytes": 1053,
    "digest": "sha256:fac39cf2f9e8d4479de09dc7edcdf8858c76b68b0955e2f2ffd4c3820d2d0f65",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "589624664bac97dd87fe2018c82e32fe52ebc51d",
    "workflow": "1461aae8ad46c68b29ebf67ca9edd0009ed6e03a"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact eventfd saturation observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_eventfd_saturation_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostEventfdSaturationExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","emptyReadEagainVerified","exactLimitVerified","fullLimitReadResetsVerified","fullLimitWriteRejectionVerified","hostEventfdSaturationVerified","nearLimitRejectionVerified","normalAccumulationAfterRecoveryVerified","writableRecoveryVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidEventfdSaturationExecuted","blockingWaitTested","cleanupError","concurrentWritersTested","emulatorExecuted","epollRearmTested","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","kernelOverflowTested","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","sdkProvisionAttempted","semaphoreModeTested","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const max=(1n<<64n)-2n;
 const ops=[["write",String(max-5n)],["blocked_write","6"],["write","5"],["blocked_write","1"],["read",String(max)],["empty_read",null],["write",String(max-1n)],["write","1"],["read",String(max)],["write","19"],["write","23"],["read","42"],["empty_read",null]];
 let count=0n,empty=0,totalWritten=0n,totalRead=0n;
 const counters=["0"],rows=[[0,1]],writes=[],blocked=[],reads=[];
 for(const [k,t] of ops){
   const n=t===null?null:BigInt(t);
   if(k==="write"){req(n>0n&&count+n<=max,"valid write");count+=n;totalWritten+=n;writes.push(t);}
   else if(k==="blocked_write"){req(n>0n&&n<=max&&count+n>max,"excess write");blocked.push(t);}
   else if(k==="read"){req(count===n&&count>0n,"read");totalRead+=count;reads.push(t);count=0n;}
   else {req(count===0n,"empty");empty++;}
   counters.push(String(count));rows.push([Number(count>0n),Number(count<max)]);
 }
 req(eq(a.observedOperations,ops)&&eq(a.observedReadiness,rows)&&eq(a.observedWrites,writes)&&eq(a.observedBlockedWrites,blocked)&&eq(a.observedReads,reads)&&eq(s.expectedReferenceCounters,counters),"independent exact counter model");
 req(count===0n&&totalWritten===totalRead&&totalWritten===2n*max+42n&&a.maximumCounter===String(max)&&a.totalWritten===String(totalWritten)&&a.totalRead===String(totalRead)&&a.emptyReads===empty&&empty===2&&a.closedDescriptors===1&&a.retiredPollRegistrations===1,"exact counts");
 const hash=createHash("sha256").update(JSON.stringify([rows,writes,blocked,reads,empty])).digest("hex");
 req(a.observedTraceSha256===hash&&a.expectedTraceSha256===hash&&s.expectedTraceSha256===hash,"trace digest");
 for(const k of ["Operations","Readiness","Writes","BlockedWrites","Reads"])req(eq(a["observed"+k],s["expected"+k]),"oracle "+k);
 req(a.totalWritten===s.expectedTotalWritten&&a.totalRead===s.expectedTotalRead&&a.emptyReads===s.expectedEmptyReads,"reference");
 req(r.priorArchiveVerification.negativeControlsRejected===210&&r.priorArchiveVerification.androidPipeBackpressureExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_eventfd_saturation/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-eventfd-saturation.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===218,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,maximumCounter:record.aggregate.maximumCounter,totalRead:record.aggregate.totalRead,hostEventfdSaturationVerified:true,androidEventfdSaturationExecuted:false}));
