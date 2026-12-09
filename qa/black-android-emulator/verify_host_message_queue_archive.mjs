import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48418679377.json"));
const expected={
  "run": 48418679377,
  "job": 148713653735,
  "sourceRevision": "ac23e6a4ad3fd100a0d0776d1603b90af84f1f39",
  "workflowConclusion": "success",
  "regressionRun": 48418678754,
  "regressionJob": 148713652036,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48416961016,
    "archiveOnly": true,
    "negativeControlsRejected": 198,
    "eventCount": 18,
    "comparedBytes": 450,
    "hostInotifyMaskVerified": true,
    "androidInotifyMaskExecuted": false
  },
  "selfTest": {
    "expectedAttributeViews": 28,
    "expectedClosedDescriptors": 2,
    "expectedComparedBytes": 148,
    "expectedDepths": [
      0,
      1,
      2,
      3,
      4,
      3,
      2,
      2,
      3,
      4,
      3,
      2,
      1,
      0
    ],
    "expectedGuardBytes": 236,
    "expectedPlan": [
      [
        "s",
        0
      ],
      [
        "s",
        1
      ],
      [
        "s",
        2
      ],
      [
        "s",
        3
      ],
      [
        "r",
        1
      ],
      [
        "r",
        2
      ],
      [
        "u",
        0
      ],
      [
        "s",
        4
      ],
      [
        "s",
        5
      ],
      [
        "r",
        5
      ],
      [
        "r",
        4
      ],
      [
        "r",
        0
      ],
      [
        "r",
        3
      ]
    ],
    "expectedPostUnlinkReceives": 4,
    "expectedPostUnlinkSends": 2,
    "expectedReceiveCalls": 6,
    "expectedReceiveOrder": [
      1,
      2,
      5,
      4,
      0,
      3
    ],
    "expectedReceiveRows": [
      [
        1,
        3,
        17,
        "f026b432f71b8548bff870c332cdf3a764b1e3cf14827abd47dfcdaacc99961a"
      ],
      [
        2,
        3,
        23,
        "0bf50364c7c7edeea163aa9e5b40d3fc37aea7f11bbf32a9ae46b10ec93bdcb3"
      ],
      [
        5,
        3,
        37,
        "70e247b6e3c5501635af0d832d5e6ba07edf98b5701708c1f626d27a7dbe2170"
      ],
      [
        4,
        2,
        31,
        "991ba06e0aa7cc63ddfb5997d7f134f1f1ff6e1efe434f48ebe6f98d189100b1"
      ],
      [
        0,
        1,
        11,
        "e741bbbdd02883e72e5d89aaef6a29e3ceaf05d1b71b145de1d5b6d423d6d2da"
      ],
      [
        3,
        0,
        29,
        "222c20e4d448e696de4eef572c7c30a0954bca3d268ac25523de60c01c3b5438"
      ]
    ],
    "expectedSendCalls": 6,
    "expectedSentRows": [
      [
        0,
        1,
        11,
        "e741bbbdd02883e72e5d89aaef6a29e3ceaf05d1b71b145de1d5b6d423d6d2da"
      ],
      [
        1,
        3,
        17,
        "f026b432f71b8548bff870c332cdf3a764b1e3cf14827abd47dfcdaacc99961a"
      ],
      [
        2,
        3,
        23,
        "0bf50364c7c7edeea163aa9e5b40d3fc37aea7f11bbf32a9ae46b10ec93bdcb3"
      ],
      [
        3,
        0,
        29,
        "222c20e4d448e696de4eef572c7c30a0954bca3d268ac25523de60c01c3b5438"
      ],
      [
        4,
        2,
        31,
        "991ba06e0aa7cc63ddfb5997d7f134f1f1ff6e1efe434f48ebe6f98d189100b1"
      ],
      [
        5,
        3,
        37,
        "70e247b6e3c5501635af0d832d5e6ba07edf98b5701708c1f626d27a7dbe2170"
      ]
    ],
    "expectedSnapshots": 14,
    "expectedUnlinkCalls": 1,
    "fixtureAssertions": 12,
    "hostMessageQueueExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidMessageQueueExecuted": false,
    "attributeViews": 28,
    "blockingBehaviorTested": false,
    "cleanupError": false,
    "closedDescriptors": 2,
    "comparedBytes": 148,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "equalPriorityFifoVerified": true,
    "evidenceKind": "host_linux_owned_message_queue",
    "exactPayloadsVerified": true,
    "exactPriorityOrderVerified": true,
    "exactQueueDepthsVerified": true,
    "externalNetworkUsed": false,
    "guardBytes": 236,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostMessageQueueVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedDepths": [
      0,
      1,
      2,
      3,
      4,
      3,
      2,
      2,
      3,
      4,
      3,
      2,
      1,
      0
    ],
    "observedPlan": [
      [
        "s",
        0
      ],
      [
        "s",
        1
      ],
      [
        "s",
        2
      ],
      [
        "s",
        3
      ],
      [
        "r",
        1
      ],
      [
        "r",
        2
      ],
      [
        "u",
        0
      ],
      [
        "s",
        4
      ],
      [
        "s",
        5
      ],
      [
        "r",
        5
      ],
      [
        "r",
        4
      ],
      [
        "r",
        0
      ],
      [
        "r",
        3
      ]
    ],
    "observedReceiveOrder": [
      1,
      2,
      5,
      4,
      0,
      3
    ],
    "observedReceiveRows": [
      [
        1,
        3,
        17,
        "f026b432f71b8548bff870c332cdf3a764b1e3cf14827abd47dfcdaacc99961a"
      ],
      [
        2,
        3,
        23,
        "0bf50364c7c7edeea163aa9e5b40d3fc37aea7f11bbf32a9ae46b10ec93bdcb3"
      ],
      [
        5,
        3,
        37,
        "70e247b6e3c5501635af0d832d5e6ba07edf98b5701708c1f626d27a7dbe2170"
      ],
      [
        4,
        2,
        31,
        "991ba06e0aa7cc63ddfb5997d7f134f1f1ff6e1efe434f48ebe6f98d189100b1"
      ],
      [
        0,
        1,
        11,
        "e741bbbdd02883e72e5d89aaef6a29e3ceaf05d1b71b145de1d5b6d423d6d2da"
      ],
      [
        3,
        0,
        29,
        "222c20e4d448e696de4eef572c7c30a0954bca3d268ac25523de60c01c3b5438"
      ]
    ],
    "observedSentRows": [
      [
        0,
        1,
        11,
        "e741bbbdd02883e72e5d89aaef6a29e3ceaf05d1b71b145de1d5b6d423d6d2da"
      ],
      [
        1,
        3,
        17,
        "f026b432f71b8548bff870c332cdf3a764b1e3cf14827abd47dfcdaacc99961a"
      ],
      [
        2,
        3,
        23,
        "0bf50364c7c7edeea163aa9e5b40d3fc37aea7f11bbf32a9ae46b10ec93bdcb3"
      ],
      [
        3,
        0,
        29,
        "222c20e4d448e696de4eef572c7c30a0954bca3d268ac25523de60c01c3b5438"
      ],
      [
        4,
        2,
        31,
        "991ba06e0aa7cc63ddfb5997d7f134f1f1ff6e1efe434f48ebe6f98d189100b1"
      ],
      [
        5,
        3,
        37,
        "70e247b6e3c5501635af0d832d5e6ba07edf98b5701708c1f626d27a7dbe2170"
      ]
    ],
    "outcome": "host_message_queue_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "postUnlinkLifetimeVerified": true,
    "postUnlinkReceives": 4,
    "postUnlinkSends": 2,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawNamesRetained": false,
    "rawPayloadRetained": false,
    "receiveCalls": 6,
    "run": "48418679377",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sendCalls": 6,
    "sharedGameplayVerified": false,
    "snapshots": 14,
    "sourceRevision": "ac23e6a4ad3fd100a0d0776d1603b90af84f1f39",
    "stage": "complete",
    "systemQueueLimitsChanged": false,
    "timingPerformanceVerified": false,
    "unchangedQueueAttributesVerified": true,
    "unlinkCalls": 1,
    "untouchedReceiveTailsVerified": true
  },
  "artifact": {
    "id": 16340309000,
    "name": "black-host-message-queue-aggregate",
    "sizeBytes": 1260,
    "digest": "sha256:42a57c70af634ae93a2f2d2b33e071a962f7dad92e92470c4a12aa593a575605",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "c375340d7dde074ef6fd78ddfa1b0e1f8db32461",
    "workflow": "0b1ec76c5552af61293ff548f3a694f6a3ba817e"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact observed message queue archive");
 const a=r.aggregate,s=r.selfTest;
 const messages=[[11,1,17],[17,3,41],[23,3,67],[29,0,89],[31,2,113],[37,3,149]];
 const plan=[["s",0],["s",1],["s",2],["s",3],["r",1],["r",2],["u",0],["s",4],["s",5],["r",5],["r",4],["r",0],["r",3]];
 const row=i=>{const [n,p,seed]=messages[i];return [i,p,n,sha(Buffer.from(Array.from({length:n},(_,j)=>(seed+31*j)%251+1)))];};
 const queue=[],depths=[0],sent=[],received=[];let linked=true,ps=0,pr=0,unlinks=0;
 for(const [op,i] of plan){
  if(op==="s"){req(queue.length<5,"capacity");queue.push(i);sent.push(row(i));if(!linked)ps++;}
  else if(op==="r"){let best=0;for(let j=1;j<queue.length;j++)if(messages[queue[j]][1]>messages[queue[best]][1])best=j;const id=queue.splice(best,1)[0];req(id===i,"priority FIFO");received.push(row(id));if(!linked)pr++;}
  else {req(linked&&queue.length===2,"owned unlink");linked=false;unlinks++;}
  depths.push(queue.length);
 }
 for(const [k,v] of Object.entries({Plan:plan,Depths:depths,SentRows:sent,ReceiveRows:received,ReceiveOrder:received.map(x=>x[0])}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const bytes=received.reduce((t,x)=>t+x[2],0);
 const counts={SendCalls:sent.length,ReceiveCalls:received.length,Snapshots:depths.length,AttributeViews:2*depths.length,ComparedBytes:bytes,GuardBytes:64*received.length-bytes,UnlinkCalls:unlinks,PostUnlinkSends:ps,PostUnlinkReceives:pr,ClosedDescriptors:2};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(!linked&&queue.length===0&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_message_queue_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostMessageQueueExecuted,"scope");
 for(const k of ["hostMessageQueueVerified","exactPriorityOrderVerified","equalPriorityFifoVerified","exactQueueDepthsVerified","exactPayloadsVerified","untouchedReceiveTailsVerified","postUnlinkLifetimeVerified","unchangedQueueAttributesVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidMessageQueueExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawNamesRetained","rawDescriptorsRetained","rawPayloadRetained","systemQueueLimitsChanged","blockingBehaviorTested","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_message_queue/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-message-queue.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===271,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,postUnlinkReceives:record.aggregate.postUnlinkReceives,hostMessageQueueVerified:true,androidMessageQueueExecuted:false}));
