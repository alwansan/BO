import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48303638809.json"));
const expected={
  "run": 48303638809,
  "job": 148302207522,
  "sourceRevision": "e3a54cc0d3d970bd6eced420d9149203bcd490ad",
  "workflowConclusion": "success",
  "regressionRun": 48303638564,
  "regressionJob": 148302207187,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48301954931,
    "archiveOnly": true,
    "negativeControlsRejected": 152,
    "comparedBytes": 78,
    "eventCount": 9,
    "hostEpollDuplicateLifetimeVerified": true,
    "androidEpollDuplicateLifetimeExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 101,
    "expectedEmptyCalls": 3,
    "expectedEmptyReads": 2,
    "expectedModelQueueLengths": [
      0,
      0,
      47,
      28,
      28,
      0,
      0,
      0,
      31,
      20,
      0,
      0,
      0,
      23,
      0,
      0
    ],
    "expectedNonblockingFlags": [
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ]
    ],
    "expectedOperations": [
      [
        "initial"
      ],
      [
        "empty_call",
        2
      ],
      [
        "send",
        47
      ],
      [
        "recv_call",
        2,
        19
      ],
      [
        "enable",
        2
      ],
      [
        "read",
        1,
        28
      ],
      [
        "empty_read",
        1
      ],
      [
        "empty_read",
        2
      ],
      [
        "send",
        31
      ],
      [
        "read",
        1,
        11
      ],
      [
        "read",
        2,
        20
      ],
      [
        "disable",
        1
      ],
      [
        "empty_call",
        1
      ],
      [
        "send",
        23
      ],
      [
        "recv_call",
        2,
        23
      ],
      [
        "empty_call",
        2
      ]
    ],
    "expectedReadLengths": [
      19,
      28,
      11,
      20,
      23
    ],
    "expectedReadSha256": [
      "ca5768c5809a31b585fb43d205611ee37565ce70c1a6b164238a1d5fa04a386f",
      "9c3e49743d2f5e97b5645c2415b187bd1872e9b95ed15d6d193c2cc1cc556d0d",
      "b815e8b646d623fe4ae80d6cef3e9a94c3f0144e7507e6989aa46a202a508209",
      "007d38eb5f4f1cc4f2723f8a63f9022035dc5063bebb1f08736b5a8f9b1d666e",
      "ac2616d478320e54be7d6263ea5206a148671e4e0ce367f0a693e672ccf479d6"
    ],
    "expectedReadiness": [
      0,
      0,
      1,
      1,
      1,
      0,
      0,
      0,
      1,
      1,
      0,
      0,
      0,
      1,
      0,
      0
    ],
    "expectedSendLengths": [
      47,
      31,
      23
    ],
    "fixtureAssertions": 14,
    "hostNonblockingScopeExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidNonblockingScopeExecuted": false,
    "blockingWaitTested": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedSockets": 3,
    "comparedBytes": 101,
    "concurrentFlagChangesTested": false,
    "crossProcessTested": false,
    "emptyCalls": 3,
    "emptyReads": 2,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_nonblocking_scope",
    "exactStreamReadbackVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostNonblockingScopeVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedNonblockingFlags": [
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        1,
        1
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ],
      [
        0,
        0,
        0
      ]
    ],
    "observedOperations": [
      [
        "initial"
      ],
      [
        "empty_call",
        2
      ],
      [
        "send",
        47
      ],
      [
        "recv_call",
        2,
        19
      ],
      [
        "enable",
        2
      ],
      [
        "read",
        1,
        28
      ],
      [
        "empty_read",
        1
      ],
      [
        "empty_read",
        2
      ],
      [
        "send",
        31
      ],
      [
        "read",
        1,
        11
      ],
      [
        "read",
        2,
        20
      ],
      [
        "disable",
        1
      ],
      [
        "empty_call",
        1
      ],
      [
        "send",
        23
      ],
      [
        "recv_call",
        2,
        23
      ],
      [
        "empty_call",
        2
      ]
    ],
    "observedReadLengths": [
      19,
      28,
      11,
      20,
      23
    ],
    "observedReadSha256": [
      "ca5768c5809a31b585fb43d205611ee37565ce70c1a6b164238a1d5fa04a386f",
      "9c3e49743d2f5e97b5645c2415b187bd1872e9b95ed15d6d193c2cc1cc556d0d",
      "b815e8b646d623fe4ae80d6cef3e9a94c3f0144e7507e6989aa46a202a508209",
      "007d38eb5f4f1cc4f2723f8a63f9022035dc5063bebb1f08736b5a8f9b1d666e",
      "ac2616d478320e54be7d6263ea5206a148671e4e0ce367f0a693e672ccf479d6"
    ],
    "observedReadiness": [
      0,
      0,
      1,
      1,
      1,
      0,
      0,
      0,
      1,
      1,
      0,
      0,
      0,
      1,
      0,
      0
    ],
    "observedSendLengths": [
      47,
      31,
      23
    ],
    "outcome": "host_nonblocking_scope_oracle_pass",
    "packageInstallAttempted": false,
    "peerFlagIsolationVerified": true,
    "perCallFlagIsolationVerified": true,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "plainNonblockingEagainVerified": true,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "retiredPollRegistrations": 2,
    "run": "48303638809",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sharedNonblockingDisableVerified": true,
    "sharedNonblockingEnableVerified": true,
    "socketTimeoutTested": false,
    "sourceRevision": "e3a54cc0d3d970bd6eced420d9149203bcd490ad",
    "stage": "complete",
    "statusFlagChanges": 2,
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16283268605,
    "name": "black-host-nonblocking-scope-aggregate",
    "sizeBytes": 1196,
    "digest": "sha256:5b98e7f8a543bc828fc99edeb32cec48e21b0c86f1bfe443936cd7d46602cb58",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "796dc571c3c65033ac89738bbe9a329165e03cf7",
    "workflow": "b476172f18ddfe8184828677f370236273310b6a"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact nonblocking scope observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_nonblocking_scope_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostNonblockingScopeExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","exactStreamReadbackVerified","hostNonblockingScopeVerified","peerFlagIsolationVerified","perCallFlagIsolationVerified","plainNonblockingEagainVerified","sharedNonblockingDisableVerified","sharedNonblockingEnableVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidNonblockingScopeExecuted","blockingWaitTested","cleanupError","concurrentFlagChangesTested","crossProcessTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","socketTimeoutTested","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const ops=[["initial"],["empty_call",2],["send",47],["recv_call",2,19],["enable",2],["read",1,28],["empty_read",1],["empty_read",2],["send",31],["read",1,11],["read",2,20],["disable",1],["empty_call",1],["send",23],["recv_call",2,23],["empty_call",2]];
 let q=Buffer.alloc(0),shared=0,emptyCalls=0,emptyReads=0,changes=0;
 const flags=[],queue=[],ready=[],sends=[],reads=[],hashes=[];
 for(const [op,n,m] of ops){
  if(op==="send"){q=Buffer.concat([q,Buffer.from(Array.from({length:n},(_,i)=>(17+71*sends.length+31*i)%251+1))]);sends.push(n);}
  else if(op==="read"||op==="recv_call"){req(q.length>=m&&(op!=="read"||shared===1),"admitted read");hashes.push(sha(q.subarray(0,m)));q=q.subarray(m);reads.push(m);}
  else if(op==="enable"||op==="disable"){shared=Number(op==="enable");changes++;}
  else if(op==="empty_call"||op==="empty_read"){req(q.length===0,"empty queue");if(op==="empty_call")emptyCalls++;else {req(shared===1,"nonblocking plain read");emptyReads++;}}
  flags.push([0,shared,shared]);queue.push(q.length);ready.push(Number(q.length>0));
 }
 req(eq(a.observedOperations,ops)&&eq(s.expectedOperations,ops)&&eq(a.observedNonblockingFlags,flags)&&eq(s.expectedNonblockingFlags,flags)&&eq(s.expectedModelQueueLengths,queue)&&eq(a.observedReadiness,ready)&&eq(s.expectedReadiness,ready),"independent flag and queue model");
 req(eq(a.observedSendLengths,sends)&&eq(s.expectedSendLengths,sends)&&eq(a.observedReadLengths,reads)&&eq(s.expectedReadLengths,reads)&&eq(a.observedReadSha256,hashes)&&eq(s.expectedReadSha256,hashes),"independent payload model");
 const compared=reads.reduce((x,y)=>x+y,0);
 req(compared===101&&compared===sends.reduce((x,y)=>x+y,0)&&a.comparedBytes===compared&&s.expectedComparedBytes===compared&&q.length===0&&ready.reduce((x,y)=>x+y,0)===6,"exact byte accounting");
 req(emptyCalls===3&&emptyReads===2&&a.emptyCalls===emptyCalls&&a.emptyReads===emptyReads&&s.expectedEmptyCalls===emptyCalls&&s.expectedEmptyReads===emptyReads&&a.statusFlagChanges===changes&&changes===2&&a.closedSockets===3&&a.retiredPollRegistrations===2,"operation and retirement counts");
 req(r.priorArchiveVerification.negativeControlsRejected===152&&r.priorArchiveVerification.androidEpollDuplicateLifetimeExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_nonblocking_scope/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-nonblocking-scope.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===313,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,emptyCalls:record.aggregate.emptyCalls,emptyReads:record.aggregate.emptyReads,hostNonblockingScopeVerified:true,androidNonblockingScopeExecuted:false}));
