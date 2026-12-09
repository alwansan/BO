import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48301954931.json"));
const expected={
  "run": 48301954931,
  "job": 148296305080,
  "sourceRevision": "852f5a1b37a793420799e07235990ba1e9655824",
  "workflowConclusion": "success",
  "regressionRun": 48301954698,
  "regressionJob": 148296305027,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48300147550,
    "archiveOnly": true,
    "negativeControlsRejected": 155,
    "comparedBytes": 1106,
    "fullReadbacks": 14,
    "hostDirfdRenameVerified": true,
    "androidDirfdRenameExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 78,
    "expectedEmptyChecks": 3,
    "expectedEventCount": 9,
    "expectedEvents": [
      [],
      [
        0,
        1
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
        0
      ],
      [],
      [
        0
      ],
      [],
      [
        0
      ],
      []
    ],
    "expectedModelQueueLengths": [
      0,
      41,
      28,
      28,
      28,
      0,
      37,
      0,
      23,
      0
    ],
    "expectedOperations": [
      [
        "initial"
      ],
      [
        "write",
        41
      ],
      [
        "read",
        13
      ],
      [
        "close_original"
      ],
      [
        "unregister_duplicate"
      ],
      [
        "read",
        28
      ],
      [
        "write",
        37
      ],
      [
        "read",
        37
      ],
      [
        "write",
        23
      ],
      [
        "close_last_reader"
      ]
    ],
    "expectedReadSha256": [
      "f5d5d42f1d81fb1fc440821dc7c9f616085f21dd3254b0a1ae49d3559efe9b00",
      "258171b87dd3d67a969010f14d44d66ca0dce96cc4ecd21412a358f790747138",
      "7fcc26fe5f37a51e3a280517b57a8137d6c6ae3afeb115ab4067b460689f042e"
    ],
    "expectedReads": [
      13,
      28,
      37
    ],
    "expectedUnconsumedBytesAtLastClose": 23,
    "expectedWrites": [
      41,
      37,
      23
    ],
    "fixtureAssertions": 14,
    "hostEpollDuplicateLifetimeExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidEpollDuplicateLifetimeExecuted": false,
    "automaticEpollRemovals": 1,
    "blockingWaitTested": false,
    "cleanupError": false,
    "closedEpollDescriptors": 1,
    "closedPipeDescriptors": 3,
    "comparedBytes": 78,
    "concurrentCloseTested": false,
    "descriptorNumberReuseTested": false,
    "duplicateRegistrationsVerified": true,
    "edgeTriggeredTested": false,
    "emptyChecks": 3,
    "emulatorExecuted": false,
    "eventCount": 9,
    "evidenceKind": "host_linux_owned_epoll_duplicate_lifetime",
    "explicitDuplicateRemovalVerified": true,
    "explicitEpollRemovals": 1,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostEpollDuplicateLifetimeVerified": true,
    "hostMachine": "x86_64",
    "lastReaderAutoRemovalVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedEvents": [
      [],
      [
        0,
        1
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
        0
      ],
      [],
      [
        0
      ],
      [],
      [
        0
      ],
      []
    ],
    "observedOperations": [
      [
        "initial"
      ],
      [
        "write",
        41
      ],
      [
        "read",
        13
      ],
      [
        "close_original"
      ],
      [
        "unregister_duplicate"
      ],
      [
        "read",
        28
      ],
      [
        "write",
        37
      ],
      [
        "read",
        37
      ],
      [
        "write",
        23
      ],
      [
        "close_last_reader"
      ]
    ],
    "observedReadSha256": [
      "f5d5d42f1d81fb1fc440821dc7c9f616085f21dd3254b0a1ae49d3559efe9b00",
      "258171b87dd3d67a969010f14d44d66ca0dce96cc4ecd21412a358f790747138",
      "7fcc26fe5f37a51e3a280517b57a8137d6c6ae3afeb115ab4067b460689f042e"
    ],
    "observedReads": [
      13,
      28,
      37
    ],
    "observedWrites": [
      41,
      37,
      23
    ],
    "oneShotTested": false,
    "originalCloseRetentionVerified": true,
    "outcome": "host_epoll_duplicate_lifetime_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "retiredPollRegistrations": 1,
    "run": "48301954931",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "852f5a1b37a793420799e07235990ba1e9655824",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unconsumedReferenceBytesAtLastClose": 23,
    "writerErrorAfterLastReaderVerified": true
  },
  "artifact": {
    "id": 16285265757,
    "name": "black-host-epoll-duplicate-lifetime-aggregate",
    "sizeBytes": 1110,
    "digest": "sha256:3df30ebcd3f765e6423d3d6552f160df97d4898dcc27823e08a2bfc2bab3b849",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "d2e1e1380e6a76e0a779df593c6466d4dbbf8cd9",
    "workflow": "4f8003c73b2040e96453b147e00825b146678cab"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact epoll duplicate lifetime observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_epoll_duplicate_lifetime_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostEpollDuplicateLifetimeExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","duplicateRegistrationsVerified","explicitDuplicateRemovalVerified","hostEpollDuplicateLifetimeVerified","lastReaderAutoRemovalVerified","originalCloseRetentionVerified","writerErrorAfterLastReaderVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidEpollDuplicateLifetimeExecuted","blockingWaitTested","cleanupError","concurrentCloseTested","descriptorNumberReuseTested","edgeTriggeredTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","oneShotTested","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const ops=[["initial"],["write",41],["read",13],["close_original"],["unregister_duplicate"],["read",28],["write",37],["read",37],["write",23],["close_last_reader"]];
 let q=Buffer.alloc(0),regs=[0,1],readers=[0,1],discard=0;
 const events=[],lengths=[],writes=[],reads=[],hashes=[];
 for(const [op,n] of ops){
   if(op==="write"){q=Buffer.concat([q,Buffer.from(Array.from({length:n},(_,i)=>(17+71*writes.length+31*i)%251+1))]);writes.push(n);}
   else if(op==="read"){req(readers.includes(1)&&q.length>=n,"valid read");hashes.push(sha(q.subarray(0,n)));q=q.subarray(n);reads.push(n);}
   else if(op==="close_original"){readers=[1];}
   else if(op==="unregister_duplicate"){regs=[0];}
   else if(op==="close_last_reader"){readers=[];regs=[];discard=q.length;q=Buffer.alloc(0);}
   events.push(q.length?[...regs]:[]);lengths.push(q.length);
 }
 req(eq(a.observedOperations,ops)&&eq(s.expectedOperations,ops)&&eq(a.observedEvents,events)&&eq(s.expectedEvents,events)&&eq(s.expectedModelQueueLengths,lengths),"independent lifetime model");
 req(eq(a.observedWrites,writes)&&eq(s.expectedWrites,writes)&&eq(a.observedReads,reads)&&eq(s.expectedReads,reads)&&eq(a.observedReadSha256,hashes)&&eq(s.expectedReadSha256,hashes),"independent queue payload model");
 const compared=reads.reduce((x,y)=>x+y,0),written=writes.reduce((x,y)=>x+y,0);
 req(compared===78&&a.comparedBytes===compared&&s.expectedComparedBytes===compared&&written===101&&discard===23&&a.unconsumedReferenceBytesAtLastClose===discard&&s.expectedUnconsumedBytesAtLastClose===discard&&written===compared+discard,"exact byte accounting");
 req(events.flat().length===9&&a.eventCount===9&&s.expectedEventCount===9&&a.emptyChecks===3&&s.expectedEmptyChecks===3&&a.closedPipeDescriptors===3&&a.closedEpollDescriptors===1&&a.explicitEpollRemovals===1&&a.automaticEpollRemovals===1&&a.retiredPollRegistrations===1,"event and retirement counts");
 req(r.priorArchiveVerification.negativeControlsRejected===155&&r.priorArchiveVerification.androidDirfdRenameExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_epoll_duplicate_lifetime/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-epoll-duplicate-lifetime.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===152,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,eventCount:record.aggregate.eventCount,hostEpollDuplicateLifetimeVerified:true,androidEpollDuplicateLifetimeExecuted:false}));
