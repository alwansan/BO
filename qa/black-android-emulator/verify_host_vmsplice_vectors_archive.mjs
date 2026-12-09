import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48314589541.json"));
const expected={
  "run": 48314589541,
  "job": 148340477751,
  "sourceRevision": "302f2ad860bf58cd406e10ce3e1343dd3e5ab3c6",
  "workflowConclusion": "success",
  "regressionRun": 48314589343,
  "regressionJob": 148340476547,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48312720137,
    "archiveOnly": true,
    "negativeControlsRejected": 187,
    "comparedBytes": 174,
    "discardedReferenceBytes": 28,
    "hostPipePacketModeVerified": true,
    "androidPipePacketModeExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 2,
    "expectedClosedMappings": 2,
    "expectedComparedBytes": 210,
    "expectedEmptyChecks": 3,
    "expectedEofChecks": 1,
    "expectedModelQueueLengths": [
      0,
      120,
      101,
      48,
      0,
      90,
      53,
      0,
      0
    ],
    "expectedPollMasks": [
      0,
      1,
      1,
      1,
      0,
      1,
      1,
      0,
      16
    ],
    "expectedReadLengths": [
      [
        19,
        53,
        48
      ],
      [
        37,
        53
      ]
    ],
    "expectedReadRequests": [
      [
        19,
        53,
        64
      ],
      [
        37,
        64
      ]
    ],
    "expectedReadSha256": [
      [
        "9b81fcfec9d693068cd8a366bc124b186bf5e9e24176675a86dcb3a73f07a07b",
        "38a7108e71642d92f89032f6c72abc2e34e320e6a587ab0b9f74c9486a667f96",
        "77b104e92cefc492202342f108cbb4ca599ba05de01495e689b3316c4447ca42"
      ],
      [
        "4631caba9f8c334543eca75fc500a52c948a199db15bdc6362cc665c37926b03",
        "620143e323b43f116cce42c6a8504b33201aaee6ca6299db0930cb8e4599d1da"
      ]
    ],
    "expectedSourceComparedBytes": 24576,
    "expectedSourceSha256": [
      "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
      "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc"
    ],
    "expectedTransferCounts": [
      120,
      90
    ],
    "expectedVectors": [
      [
        [
          0,
          113,
          47
        ],
        [
          1,
          211,
          73
        ]
      ],
      [
        [
          1,
          19,
          31
        ],
        [
          0,
          601,
          59
        ]
      ]
    ],
    "fixtureAssertions": 14,
    "hostVmspliceVectorsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidVmspliceVectorsExecuted": false,
    "capacityChanged": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 2,
    "closedMappings": 2,
    "comparedBytes": 210,
    "concurrentWritersTested": false,
    "emptyChecks": 3,
    "emulatorExecuted": false,
    "eofChecks": 1,
    "evidenceKind": "host_linux_owned_vmsplice_vectors",
    "externalNetworkUsed": false,
    "giftFlagUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostVmspliceVectorsVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedPollMasks": [
      0,
      1,
      1,
      1,
      0,
      1,
      1,
      0,
      16
    ],
    "observedReadLengths": [
      [
        19,
        53,
        48
      ],
      [
        37,
        53
      ]
    ],
    "observedReadRequests": [
      [
        19,
        53,
        64
      ],
      [
        37,
        64
      ]
    ],
    "observedReadSha256": [
      [
        "9b81fcfec9d693068cd8a366bc124b186bf5e9e24176675a86dcb3a73f07a07b",
        "38a7108e71642d92f89032f6c72abc2e34e320e6a587ab0b9f74c9486a667f96",
        "77b104e92cefc492202342f108cbb4ca599ba05de01495e689b3316c4447ca42"
      ],
      [
        "4631caba9f8c334543eca75fc500a52c948a199db15bdc6362cc665c37926b03",
        "620143e323b43f116cce42c6a8504b33201aaee6ca6299db0930cb8e4599d1da"
      ]
    ],
    "observedSourceSha256": [
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc"
      ],
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc"
      ],
      [
        "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
        "cbe7eca7d5975f62887e4bb6b54bb019dbfa50da0775bf1496a2cae7208e14dc"
      ]
    ],
    "observedTransferCounts": [
      120,
      90
    ],
    "observedVectors": [
      [
        [
          0,
          113,
          47
        ],
        [
          1,
          211,
          73
        ]
      ],
      [
        [
          1,
          19,
          31
        ],
        [
          0,
          601,
          59
        ]
      ]
    ],
    "orderedVectorReadbackVerified": true,
    "outcome": "host_vmsplice_vectors_oracle_pass",
    "packageInstallAttempted": false,
    "pageSize": 4096,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "physicalZeroCopyVerified": false,
    "pipeCapacity": 65536,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "retiredPollRegistrations": 1,
    "run": "48314589541",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "secondTransferAfterDrainVerified": true,
    "sharedGameplayVerified": false,
    "sourceComparedBytes": 24576,
    "sourceImagePreservedVerified": true,
    "sourceMutationWhileQueuedTested": false,
    "sourceRevision": "302f2ad860bf58cd406e10ce3e1343dd3e5ab3c6",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unchangedCapacityVerified": true,
    "vmspliceCalls": 2
  },
  "artifact": {
    "id": 16288993739,
    "name": "black-host-vmsplice-vectors-aggregate",
    "sizeBytes": 1290,
    "digest": "sha256:25ecb74aa2aadb21bf5450d0026e5e05cd8885f9ef38cd12c280a322d9d267ad",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "b1d3d54c831c573d1d5da2aaa098240aba88cbec",
    "workflow": "5ad132ff623dab2fe4d9ade17d325dc84f784ec4"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact vmsplice vectors observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_vmsplice_vectors_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostVmspliceVectorsExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","hostVmspliceVectorsVerified","orderedVectorReadbackVerified","secondTransferAfterDrainVerified","sourceImagePreservedVerified","unchangedCapacityVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidVmspliceVectorsExecuted","capacityChanged","cleanupError","concurrentWritersTested","emulatorExecuted","externalNetworkUsed","giftFlagUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","physicalZeroCopyVerified","privateAssetsUsed","rawAddressesRetained","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","sourceMutationWhileQueuedTested","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const vectors=[[[0,113,47],[1,211,73]],[[1,19,31],[0,601,59]]],requests=[[19,53,64],[37,64]];
 const pages=[17,59].map(seed=>Buffer.from(Array.from({length:4096},(_,i)=>(seed+31*i)%251+1)));
 const lengths=[],digests=[],counts=[],queues=[0],masks=[0];
 for(let phase=0;phase<vectors.length;phase++){
  let queue=Buffer.concat(vectors[phase].map(([i,off,n])=>pages[i].subarray(off,off+n)));
  counts.push(queue.length);queues.push(queue.length);masks.push(1);
  const row=[],hashRow=[];
  for(const n of requests[phase]){
   const data=queue.subarray(0,n);queue=queue.subarray(n);
   row.push(data.length);hashRow.push(sha(data));queues.push(queue.length);masks.push(Number(queue.length>0));
  }
  req(queue.length===0,"complete drain");lengths.push(row);digests.push(hashRow);
 }
 masks.push(16);queues.push(0);
 const sourceHashes=pages.map(sha),compared=lengths.flat().reduce((x,y)=>x+y,0),sourceCompared=3*pages.reduce((x,y)=>x+y.length,0);
 req(eq(a.observedVectors,vectors)&&eq(s.expectedVectors,vectors)&&eq(a.observedReadRequests,requests)&&eq(s.expectedReadRequests,requests)&&eq(a.observedReadLengths,lengths)&&eq(s.expectedReadLengths,lengths)&&eq(a.observedReadSha256,digests)&&eq(s.expectedReadSha256,digests)&&eq(a.observedTransferCounts,counts)&&eq(s.expectedTransferCounts,counts)&&eq(a.observedPollMasks,masks)&&eq(s.expectedPollMasks,masks)&&eq(s.expectedModelQueueLengths,queues),"independent vector model");
 req(compared===210&&a.comparedBytes===compared&&s.expectedComparedBytes===compared&&sourceCompared===24576&&a.sourceComparedBytes===sourceCompared&&s.expectedSourceComparedBytes===sourceCompared&&eq(a.observedSourceSha256,[sourceHashes,sourceHashes,sourceHashes])&&eq(s.expectedSourceSha256,sourceHashes),"byte accounting");
 req(a.pageSize===4096&&a.pipeCapacity>=8192&&a.pipeCapacity<=1048576&&a.vmspliceCalls===2,"admission");
 req(a.emptyChecks===3&&s.expectedEmptyChecks===3&&a.eofChecks===1&&s.expectedEofChecks===1&&a.closedDescriptors===2&&s.expectedClosedDescriptors===2&&a.closedMappings===2&&s.expectedClosedMappings===2&&a.retiredPollRegistrations===1,"retirement");
 req(r.priorArchiveVerification.negativeControlsRejected===187&&r.priorArchiveVerification.androidPipePacketModeExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_vmsplice_vectors/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-vmsplice-vectors.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===171,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,sourceComparedBytes:record.aggregate.sourceComparedBytes,hostVmspliceVectorsVerified:true,androidVmspliceVectorsExecuted:false}));
