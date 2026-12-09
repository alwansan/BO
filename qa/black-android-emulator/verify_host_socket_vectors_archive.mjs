import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48395987520.json"));
const expected={
  "run": 48395987520,
  "job": 148632396418,
  "sourceRevision": "30f6e0a5c99d879fb8b30d5fd8b05b66e86e1e02",
  "workflowConclusion": "success",
  "regressionRun": 48395987354,
  "regressionJob": 148632396143,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48394069368,
    "archiveOnly": true,
    "negativeControlsRejected": 159,
    "comparedBytes": 843,
    "spawnCalls": 2,
    "hostSpawnFileActionsVerified": true,
    "androidSpawnFileActionsExecuted": false
  },
  "selfTest": {
    "expectedClosedSockets": 2,
    "expectedDestinationComparisons": 238,
    "expectedDestinationGuardBytes": 126,
    "expectedPayloadBytes": 88,
    "expectedPlan": [
      [
        0,
        [
          7,
          0,
          13,
          9
        ],
        [
          5,
          0,
          11,
          20
        ],
        17
      ],
      [
        1,
        [
          0,
          17,
          3
        ],
        [
          0,
          8,
          12
        ],
        53
      ],
      [
        0,
        [
          23,
          1,
          0,
          15
        ],
        [
          10,
          10,
          0,
          25
        ],
        89
      ],
      [
        1,
        [
          0,
          0,
          0
        ],
        [
          4,
          0,
          7
        ],
        131
      ]
    ],
    "expectedPollViews": 18,
    "expectedReadiness": [
      [],
      [
        1
      ],
      [],
      [
        0
      ],
      [],
      [
        1
      ],
      [],
      [
        0
      ],
      []
    ],
    "expectedReceiveCalls": 4,
    "expectedReceiveVectors": 14,
    "expectedRows": [
      [
        0,
        [
          7,
          0,
          13,
          9
        ],
        [
          5,
          0,
          11,
          20
        ],
        [
          5,
          0,
          11,
          13
        ],
        29,
        "d0b54a8ac83c740f4b155a73d9549a548eaddcb1b7df58ad924d7c3786446ced"
      ],
      [
        1,
        [
          0,
          17,
          3
        ],
        [
          0,
          8,
          12
        ],
        [
          0,
          8,
          12
        ],
        20,
        "318550b98ebc33c12d1cfb61bba788ba72b2e55386c11d23645b9604aced5f92"
      ],
      [
        0,
        [
          23,
          1,
          0,
          15
        ],
        [
          10,
          10,
          0,
          25
        ],
        [
          10,
          10,
          0,
          19
        ],
        39,
        "7b5b9a504896ff1776653c074209ae56336ded71ee588fd2433a19dab9e41666"
      ],
      [
        1,
        [
          0,
          0,
          0
        ],
        [
          4,
          0,
          7
        ],
        [
          0,
          0,
          0
        ],
        0,
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
      ]
    ],
    "expectedSendCalls": 4,
    "expectedSendVectors": 14,
    "expectedSourceComparisons": 214,
    "expectedSourceGuardBytes": 126,
    "expectedUntouchedDestinationBytes": 24,
    "fixtureAssertions": 12,
    "hostSocketVectorsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidSocketVectorsExecuted": false,
    "cleanupError": false,
    "closedSockets": 2,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "destinationComparisons": 238,
    "destinationGuardBytes": 126,
    "destinationGuardsVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_socket_vectors",
    "exactBidirectionalDatagramsVerified": true,
    "exactGatherScatterVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSocketVectorsVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedPlan": [
      [
        0,
        [
          7,
          0,
          13,
          9
        ],
        [
          5,
          0,
          11,
          20
        ],
        17
      ],
      [
        1,
        [
          0,
          17,
          3
        ],
        [
          0,
          8,
          12
        ],
        53
      ],
      [
        0,
        [
          23,
          1,
          0,
          15
        ],
        [
          10,
          10,
          0,
          25
        ],
        89
      ],
      [
        1,
        [
          0,
          0,
          0
        ],
        [
          4,
          0,
          7
        ],
        131
      ]
    ],
    "observedReadiness": [
      [],
      [
        1
      ],
      [],
      [
        0
      ],
      [],
      [
        1
      ],
      [],
      [
        0
      ],
      []
    ],
    "observedRows": [
      [
        0,
        [
          7,
          0,
          13,
          9
        ],
        [
          5,
          0,
          11,
          20
        ],
        [
          5,
          0,
          11,
          13
        ],
        29,
        "d0b54a8ac83c740f4b155a73d9549a548eaddcb1b7df58ad924d7c3786446ced"
      ],
      [
        1,
        [
          0,
          17,
          3
        ],
        [
          0,
          8,
          12
        ],
        [
          0,
          8,
          12
        ],
        20,
        "318550b98ebc33c12d1cfb61bba788ba72b2e55386c11d23645b9604aced5f92"
      ],
      [
        0,
        [
          23,
          1,
          0,
          15
        ],
        [
          10,
          10,
          0,
          25
        ],
        [
          10,
          10,
          0,
          19
        ],
        39,
        "7b5b9a504896ff1776653c074209ae56336ded71ee588fd2433a19dab9e41666"
      ],
      [
        1,
        [
          0,
          0,
          0
        ],
        [
          4,
          0,
          7
        ],
        [
          0,
          0,
          0
        ],
        0,
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
      ]
    ],
    "outcome": "host_socket_vectors_oracle_pass",
    "packageInstallAttempted": false,
    "payloadBytes": 88,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "pollViews": 18,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPayloadRetained": false,
    "receiveCalls": 4,
    "receiveVectors": 14,
    "run": "48395987520",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sendCalls": 4,
    "sendVectors": 14,
    "sharedGameplayVerified": false,
    "sourceComparisons": 214,
    "sourceGuardBytes": 126,
    "sourceRevision": "30f6e0a5c99d879fb8b30d5fd8b05b66e86e1e02",
    "sourceUnchangedVerified": true,
    "stage": "complete",
    "timingPerformanceVerified": false,
    "truncationTested": false,
    "unchangedDescriptorFlagsVerified": true,
    "untouchedDestinationBytes": 24,
    "unwrittenDestinationVerified": true,
    "zeroLengthDatagramVerified": true,
    "zeroLengthVectorsVerified": true
  },
  "artifact": {
    "id": 16329024600,
    "name": "black-host-socket-vectors-aggregate",
    "sizeBytes": 1166,
    "digest": "sha256:37b2304176809efaebc45e6f9e03acbd08f1d9e843d6293cc3f00663098adff1",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "f51e048ba6d5afa1056683f4323db259cf6f261b",
    "workflow": "876c2a8b725dd895cb262f300159104024bce961"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact socket vectors observation");
 const a=r.aggregate,s=r.selfTest;
 const plan=[[0,[7,0,13,9],[5,0,11,20],17],[1,[0,17,3],[0,8,12],53],[0,[23,1,0,15],[10,10,0,25],89],[1,[0,0,0],[4,0,7],131]];
 const sum=arr=>arr.reduce((n,x)=>n+x,0);
 let payload=0,sourceVectors=0,destVectors=0,untouched=0;
 const rows=[],ready=[[]];
 for(const [dir,lens,caps,seed] of plan){
  const n=sum(lens),cap=sum(caps);req(n<=cap,"bounded capacity");
  let left=n;const counts=caps.map(c=>{const k=Math.min(c,left);left-=k;return k;});
  req(left===0,"full scatter");const bytes=data(seed,n);
  let offset=0;const parts=lens.map(l=>{const part=bytes.subarray(offset,offset+l);offset+=l;return part;});
  req(Buffer.concat(parts).equals(bytes),"gather oracle");
  rows.push([dir,lens,caps,counts,n,sha(bytes)]);ready.push([1-dir],[]);
  payload+=n;sourceVectors+=lens.length;destVectors+=caps.length;untouched+=cap-n;
 }
 for(const [k,v] of Object.entries({Plan:plan,Rows:rows,Readiness:ready}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 for(const [k,v] of Object.entries({SendCalls:plan.length,ReceiveCalls:plan.length,SendVectors:sourceVectors,ReceiveVectors:destVectors,PayloadBytes:payload,SourceComparisons:payload+9*sourceVectors,DestinationComparisons:payload+untouched+9*destVectors,SourceGuardBytes:9*sourceVectors,DestinationGuardBytes:9*destVectors,UntouchedDestinationBytes:untouched,PollViews:2*ready.length,ClosedSockets:2}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(payload===88&&untouched===24&&a.sourceComparisons+a.destinationComparisons===452&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_socket_vectors_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostSocketVectorsExecuted,"scope");
 for(const k of ["hostSocketVectorsVerified","exactGatherScatterVerified","zeroLengthVectorsVerified","zeroLengthDatagramVerified","sourceUnchangedVerified","destinationGuardsVerified","unwrittenDestinationVerified","exactBidirectionalDatagramsVerified","unchangedDescriptorFlagsVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidSocketVectorsExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","truncationTested","rawDescriptorsRetained","rawInodesRetained","rawPayloadRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_socket_vectors/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-socket-vectors.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===275,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,payloadBytes:record.aggregate.payloadBytes,totalComparisons:record.aggregate.sourceComparisons+record.aggregate.destinationComparisons,hostSocketVectorsVerified:true,androidSocketVectorsExecuted:false}));
