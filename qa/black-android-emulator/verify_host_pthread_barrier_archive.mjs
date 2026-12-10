import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48464555710.json"));
const expected={
  "run": 48464555710,
  "job": 148873146812,
  "sourceRevision": "e6eccc0bd3dcb2d8b94b6274a0a6b19df96464cd",
  "workflowConclusion": "success",
  "regressionRun": 48464555667,
  "regressionJob": 148873147113,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48463287570,
    "archiveOnly": true,
    "negativeControlsRejected": 749,
    "acquireCalls": 10,
    "comparedBytes": 864,
    "hostRecursiveMutexVerified": true,
    "androidRecursiveMutexExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostPthreadBarrierExecuted": false,
    "expectedHashes": [
      [
        3432144771,
        1947441957,
        3149046516
      ],
      [
        2722101687,
        2636799976,
        3334001541
      ],
      [
        2266032765,
        2943037111,
        1374981924
      ],
      [
        1626946284,
        2026451357,
        60549004
      ]
    ],
    "expectedParticipants": 3,
    "expectedCycles": 4,
    "expectedWorkerCreates": 2,
    "expectedWorkerJoins": 2,
    "expectedIdentityChecks": 3,
    "expectedPublishCalls": 12,
    "expectedConsumeCalls": 12,
    "expectedSerialReturns": 8,
    "expectedReadbacks": 36,
    "expectedComparedBytes": 2304,
    "expectedWrittenBytes": 768,
    "expectedBarrierInits": 2,
    "expectedBarrierDestroys": 2
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_pthread_barrier",
    "run": "48464555710",
    "sourceRevision": "e6eccc0bd3dcb2d8b94b6274a0a6b19df96464cd",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedHashes": [
      [
        [
          3432144771,
          1947441957,
          3149046516
        ],
        [
          3432144771,
          1947441957,
          3149046516
        ],
        [
          3432144771,
          1947441957,
          3149046516
        ]
      ],
      [
        [
          2722101687,
          2636799976,
          3334001541
        ],
        [
          2722101687,
          2636799976,
          3334001541
        ],
        [
          2722101687,
          2636799976,
          3334001541
        ]
      ],
      [
        [
          2266032765,
          2943037111,
          1374981924
        ],
        [
          2266032765,
          2943037111,
          1374981924
        ],
        [
          2266032765,
          2943037111,
          1374981924
        ]
      ],
      [
        [
          1626946284,
          2026451357,
          60549004
        ],
        [
          1626946284,
          2026451357,
          60549004
        ],
        [
          1626946284,
          2026451357,
          60549004
        ]
      ]
    ],
    "serialCounts": [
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
        1
      ],
      [
        1,
        1
      ]
    ],
    "participants": 3,
    "cycles": 4,
    "workerCreates": 2,
    "workerJoins": 2,
    "identityChecks": 3,
    "publishCalls": 12,
    "consumeCalls": 12,
    "serialReturns": 8,
    "readbacks": 36,
    "comparedBytes": 2304,
    "writtenBytes": 768,
    "barrierInits": 2,
    "barrierDestroys": 2,
    "hostPthreadBarrierVerified": true,
    "reusableBarriersVerified": true,
    "exactSerialCountsVerified": true,
    "crossThreadImagesVerified": true,
    "distinctParticipantsVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidPthreadBarrierExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "cancellationTested": false,
    "rawAddressesRetained": false,
    "rawThreadIdsRetained": false,
    "rawPayloadRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_pthread_barrier_oracle_pass"
  },
  "artifact": {
    "id": 16362508304,
    "name": "black-host-pthread-barrier-aggregate",
    "sizeBytes": 899,
    "digest": "sha256:b7bc23cc17ebc8cd5736f346235c5f506d23b91944e9c62260b1cf2c74ef3711",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "213b91f17ca44013f20f92ce67dfc0942896cd58",
    "workflow": "3e5b6420c5c88f8fc80abbeb3cb95b5f772dae7a"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed pthread barrier archive");
 const a=r.aggregate,s=r.selfTest;
 const cycles=4,participants=3,size=64;
 const hash=(g,t)=>{let h=2166136261;for(let i=0;i<size;i++)h=Math.imul(h^((17+53*g+71*t+31*i)%251+1),16777619)>>>0;return h;};
 const hashes=Array.from({length:cycles},(_,g)=>Array.from({length:participants},(_,t)=>hash(g,t)));
 req(eq(s.expectedHashes,hashes)&&eq(a.observedHashes,hashes.map(row=>Array.from({length:participants},()=>row))),"independent hashes");
 req(new Set(hashes.flat()).size===12&&eq(a.serialCounts,Array.from({length:cycles},()=>[1,1])),"generations and serial counts");
 const counts={Participants:participants,Cycles:cycles,WorkerCreates:participants-1,WorkerJoins:participants-1,IdentityChecks:participants,PublishCalls:cycles*participants,ConsumeCalls:cycles*participants,SerialReturns:cycles*2,Readbacks:cycles*participants*participants,ComparedBytes:cycles*participants*participants*size,WrittenBytes:cycles*participants*size,BarrierInits:2,BarrierDestroys:2};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_pthread_barrier_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostPthreadBarrierExecuted,"scope");
 for(const k of ["hostPthreadBarrierVerified","reusableBarriersVerified","exactSerialCountsVerified","crossThreadImagesVerified","distinctParticipantsVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidPthreadBarrierExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawAddressesRetained","rawThreadIdsRetained","rawPayloadRetained","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified","cancellationTested","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_pthread_barrier/probe.c");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pthread-barrier.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===140,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,serialReturns:record.aggregate.serialReturns,comparedBytes:record.aggregate.comparedBytes,hostPthreadBarrierVerified:true,androidPthreadBarrierExecuted:false}));
