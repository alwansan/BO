import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48351589186.json"));
const expected={
  "run": 48351589186,
  "job": 148473330319,
  "sourceRevision": "7dfbfd3f84acdcc152ffacc21e960f55c6d79be7",
  "workflowConclusion": "success",
  "regressionRun": 48351589117,
  "regressionJob": 148473330688,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48349426056,
    "archiveOnly": true,
    "negativeControlsRejected": 310,
    "comparedBytes": 73728,
    "protectCalls": 5,
    "hostMprotectPositiveVerified": true,
    "androidMprotectPositiveExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "snap",
        0
      ],
      [
        "write",
        0
      ],
      [
        "write",
        1
      ],
      [
        "snap",
        1
      ],
      [
        "shrink",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "read",
        0
      ],
      [
        "read",
        1
      ],
      [
        "snap",
        3
      ],
      [
        "shrink",
        1
      ],
      [
        "snap",
        4
      ],
      [
        "read",
        2
      ],
      [
        "read",
        3
      ],
      [
        "snap",
        5
      ],
      [
        "write",
        2
      ],
      [
        "write",
        3
      ],
      [
        "snap",
        6
      ],
      [
        "read",
        4
      ],
      [
        "read",
        5
      ],
      [
        "snap",
        7
      ]
    ],
    "expectedCapacityQueries": 48,
    "expectedCapacityViews": [
      [
        8192,
        8192,
        8192,
        65536,
        65536,
        65536
      ],
      [
        8192,
        8192,
        8192,
        65536,
        65536,
        65536
      ],
      [
        4096,
        4096,
        4096,
        65536,
        65536,
        65536
      ],
      [
        4096,
        4096,
        4096,
        65536,
        65536,
        65536
      ],
      [
        4096,
        4096,
        4096,
        4096,
        4096,
        4096
      ],
      [
        4096,
        4096,
        4096,
        4096,
        4096,
        4096
      ],
      [
        4096,
        4096,
        4096,
        4096,
        4096,
        4096
      ],
      [
        4096,
        4096,
        4096,
        4096,
        4096,
        4096
      ]
    ],
    "expectedClosedDescriptors": 6,
    "expectedComparedBytes": 576,
    "expectedIdentityGroups": [
      0,
      0,
      0,
      1,
      1,
      1
    ],
    "expectedPayloadBytes": 184,
    "expectedPendingBytes": [
      [
        0,
        0
      ],
      [
        37,
        83
      ],
      [
        37,
        83
      ],
      [
        26,
        64
      ],
      [
        26,
        64
      ],
      [
        0,
        0
      ],
      [
        23,
        41
      ],
      [
        0,
        0
      ]
    ],
    "expectedPendingQueries": 48,
    "expectedReadBufferSha256": [
      "19c2df929b31edca7ffb217493cdd7c4c0bf188583475e2ca9e8785ce935ee46",
      "31b1dc8e28ab3aff60a08ca47a0ce098776ae354dcdb280c495702c16a145552",
      "0786b3f6f45ce3e1b5bc734fbd03b9d651dbb42d0a51c5775899274735c0055d",
      "98dcdb2f65f01741018e6b311d8b8393363e28cfe33ec17aa89d1a5c70f010c4",
      "801d5dbc90efceb9af51fd3c624f83ed8afb1dba68eac60e0e70a348e39a98b3",
      "e3d2854c0242263caed8d841dbd2276a4300682e8dc9a3d3d8ce456882fa6737"
    ],
    "expectedReadCalls": 6,
    "expectedReadSpecs": [
      [
        2,
        11
      ],
      [
        3,
        19
      ],
      [
        0,
        26
      ],
      [
        5,
        64
      ],
      [
        2,
        23
      ],
      [
        5,
        41
      ]
    ],
    "expectedShrinkCalls": 2,
    "expectedShrinkSpecs": [
      [
        2,
        4096
      ],
      [
        4,
        4096
      ]
    ],
    "expectedSnapshots": 8,
    "expectedWriteCalls": 4,
    "expectedWriteSpecs": [
      [
        1,
        17,
        37
      ],
      [
        4,
        59,
        83
      ],
      [
        1,
        113,
        23
      ],
      [
        4,
        149,
        41
      ]
    ],
    "fixtureAssertions": 14,
    "hostPipeCapacityShrinkExecuted": false,
    "oracleSelfTestPassed": true,
    "referenceInitialCapacityBytes": [
      8192,
      65536
    ]
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidPipeCapacityShrinkExecuted": false,
    "capacityGrowthAttempted": false,
    "capacityQueries": 48,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 6,
    "comparedBytes": 576,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "duplicateCapacityVisibilityVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_pipe_capacity_shrink",
    "exactCapacityShrinkVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPipeCapacityShrinkVerified": true,
    "independentPipeCapacityVerified": true,
    "initialCapacityBytes": [
      65536,
      65536
    ],
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "snap",
        0
      ],
      [
        "write",
        0
      ],
      [
        "write",
        1
      ],
      [
        "snap",
        1
      ],
      [
        "shrink",
        0
      ],
      [
        "snap",
        2
      ],
      [
        "read",
        0
      ],
      [
        "read",
        1
      ],
      [
        "snap",
        3
      ],
      [
        "shrink",
        1
      ],
      [
        "snap",
        4
      ],
      [
        "read",
        2
      ],
      [
        "read",
        3
      ],
      [
        "snap",
        5
      ],
      [
        "write",
        2
      ],
      [
        "write",
        3
      ],
      [
        "snap",
        6
      ],
      [
        "read",
        4
      ],
      [
        "read",
        5
      ],
      [
        "snap",
        7
      ]
    ],
    "observedCapacityViews": [
      [
        65536,
        65536,
        65536,
        65536,
        65536,
        65536
      ],
      [
        65536,
        65536,
        65536,
        65536,
        65536,
        65536
      ],
      [
        4096,
        4096,
        4096,
        65536,
        65536,
        65536
      ],
      [
        4096,
        4096,
        4096,
        65536,
        65536,
        65536
      ],
      [
        4096,
        4096,
        4096,
        4096,
        4096,
        4096
      ],
      [
        4096,
        4096,
        4096,
        4096,
        4096,
        4096
      ],
      [
        4096,
        4096,
        4096,
        4096,
        4096,
        4096
      ],
      [
        4096,
        4096,
        4096,
        4096,
        4096,
        4096
      ]
    ],
    "observedIdentityGroups": [
      0,
      0,
      0,
      1,
      1,
      1
    ],
    "observedPendingBytes": [
      [
        0,
        0
      ],
      [
        37,
        83
      ],
      [
        37,
        83
      ],
      [
        26,
        64
      ],
      [
        26,
        64
      ],
      [
        0,
        0
      ],
      [
        23,
        41
      ],
      [
        0,
        0
      ]
    ],
    "observedReadBufferSha256": [
      "19c2df929b31edca7ffb217493cdd7c4c0bf188583475e2ca9e8785ce935ee46",
      "31b1dc8e28ab3aff60a08ca47a0ce098776ae354dcdb280c495702c16a145552",
      "0786b3f6f45ce3e1b5bc734fbd03b9d651dbb42d0a51c5775899274735c0055d",
      "98dcdb2f65f01741018e6b311d8b8393363e28cfe33ec17aa89d1a5c70f010c4",
      "801d5dbc90efceb9af51fd3c624f83ed8afb1dba68eac60e0e70a348e39a98b3",
      "e3d2854c0242263caed8d841dbd2276a4300682e8dc9a3d3d8ce456882fa6737"
    ],
    "observedReadSpecs": [
      [
        2,
        11
      ],
      [
        3,
        19
      ],
      [
        0,
        26
      ],
      [
        5,
        64
      ],
      [
        2,
        23
      ],
      [
        5,
        41
      ]
    ],
    "observedShrinkSpecs": [
      [
        2,
        4096
      ],
      [
        4,
        4096
      ]
    ],
    "observedWriteSpecs": [
      [
        1,
        17,
        37
      ],
      [
        4,
        59,
        83
      ],
      [
        1,
        113,
        23
      ],
      [
        4,
        149,
        41
      ]
    ],
    "outcome": "host_pipe_capacity_shrink_oracle_pass",
    "packageInstallAttempted": false,
    "payloadBytes": 184,
    "pendingQueries": 48,
    "permissionsChanged": false,
    "physicalAllocationMeasured": false,
    "physicalPhonePairVerified": false,
    "postShrinkTransfersVerified": true,
    "privateAssetsUsed": false,
    "queuedDataContinuityVerified": true,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPayloadRetained": false,
    "readCalls": 6,
    "run": "48351589186",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "shrinkCalls": 2,
    "snapshots": 8,
    "sourceRevision": "7dfbfd3f84acdcc152ffacc21e960f55c6d79be7",
    "stage": "complete",
    "systemLimitChanged": false,
    "timingPerformanceVerified": false,
    "unchangedFlagsVerified": true,
    "untouchedReadBufferTailsVerified": true,
    "writeCalls": 4
  },
  "artifact": {
    "id": 16308733298,
    "name": "black-host-pipe-capacity-shrink-aggregate",
    "sizeBytes": 1407,
    "digest": "sha256:ea7b40db98bac35f2dd55bc113de7c42b07edd8a082d23d6a52f07f623b06ae7",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "f6b11702b582eb56caad37e93528000a5fcf2e40",
    "workflow": "59b76e919410ae6ae0717b453a13fec58fb7641b"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact pipe capacity shrink observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_pipe_capacity_shrink_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostPipeCapacityShrinkExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","duplicateCapacityVisibilityVerified","exactCapacityShrinkVerified","hostPipeCapacityShrinkVerified","independentPipeCapacityVerified","nonRoot","postShrinkTransfersVerified","queuedDataContinuityVerified","unchangedFlagsVerified","untouchedReadBufferTailsVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidPipeCapacityShrinkExecuted","capacityGrowthAttempted","cleanupError","concurrentMutationTested","deniedOperationsTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalAllocationMeasured","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","systemLimitChanged","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const page=4096,groups=[0,0,0,1,1,1],writes=[[1,17,37],[4,59,83],[1,113,23],[4,149,41]],reads=[[2,11],[3,19],[0,26],[5,64],[2,23],[5,41]],shrinks=[[2,page],[4,page]];
 const actions=[["snap",0],["write",0],["write",1],["snap",1],["shrink",0],["snap",2],["read",0],["read",1],["snap",3],["shrink",1],["snap",4],["read",2],["read",3],["snap",5],["write",2],["write",3],["snap",6],["read",4],["read",5],["snap",7]];
 function model(initial){
   req(initial.length===2&&initial.every(x=>Number.isInteger(x)&&x>=2*page&&x<=256*page&&x%page===0),"admitted capacity");
   const capacity=[...initial],queues=[Buffer.alloc(0),Buffer.alloc(0)],views=[],pending=[],hashes=[];let sent=0,received=0;
   for(const [kind,i] of actions){
     if(kind==="write"){const [slot,seed,n]=writes[i],g=groups[slot];req(queues[g].length+n<=capacity[g],"valid write");queues[g]=Buffer.concat([queues[g],data(seed,n)]);sent+=n;}
     else if(kind==="read"){const [slot,n]=reads[i],g=groups[slot],q=queues[g];req(q.length>=n,"queued read");const b=Buffer.alloc(96,0xa5);q.copy(b,0,0,n);queues[g]=q.subarray(n);hashes.push(sha(b));received+=n;}
     else if(kind==="shrink"){const [slot,target]=shrinks[i],g=groups[slot];req(queues[g].length>0&&queues[g].length<=target&&target<capacity[g],"valid shrink");capacity[g]=target;}
     else{req(i===views.length,"snapshot order");views.push(groups.map(g=>capacity[g]));pending.push(queues.map(q=>q.length));}
   }
   req(queues.every(q=>q.length===0)&&sent===received&&received===184,"drained");
   return {Actions:actions,IdentityGroups:groups,WriteSpecs:writes,ReadSpecs:reads,ShrinkSpecs:shrinks,CapacityViews:views,PendingBytes:pending,ReadBufferSha256:hashes};
 }
 req(eq(s.referenceInitialCapacityBytes,[8192,65536])&&eq(a.initialCapacityBytes,[65536,65536]),"reference and observed initial capacity distinct");
 const actual=model(a.initialCapacityBytes),fixture=model(s.referenceInitialCapacityBytes);
 for(const key of Object.keys(actual)){req(eq(a["observed"+key],actual[key])&&eq(s["expected"+key],fixture[key]),"independent "+key);}
 for(const [key,value] of Object.entries({ShrinkCalls:shrinks.length,Snapshots:actual.CapacityViews.length,CapacityQueries:actual.CapacityViews.flat().length,PendingQueries:actual.CapacityViews.flat().length,WriteCalls:writes.length,ReadCalls:reads.length,PayloadBytes:184,ComparedBytes:actual.ReadBufferSha256.length*96,ClosedDescriptors:6})){const lower=key[0].toLowerCase()+key.slice(1);req(a[lower]===value&&s["expected"+key]===value,"count "+key);}
 req(eq(actual.PendingBytes,[[0,0],[37,83],[37,83],[26,64],[26,64],[0,0],[23,41],[0,0]])&&actual.ReadBufferSha256.length*96===576,"exact totals");
 req(r.priorArchiveVerification.negativeControlsRejected===310&&r.priorArchiveVerification.androidMprotectPositiveExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_pipe_capacity_shrink/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pipe-capacity-shrink.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===375,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,shrinkCalls:record.aggregate.shrinkCalls,hostPipeCapacityShrinkVerified:true,androidPipeCapacityShrinkExecuted:false}));
