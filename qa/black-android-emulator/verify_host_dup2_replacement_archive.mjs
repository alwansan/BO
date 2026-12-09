import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48298861541.json"));
const expected={
  "run": 48298861541,
  "job": 148285447429,
  "sourceRevision": "075129cf9aceaf340deed7581a33899d3bebe1a2",
  "workflowConclusion": "success",
  "regressionRun": 48298861071,
  "regressionJob": 148285445264,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48293476571,
    "archiveOnly": true,
    "negativeControlsRejected": 265,
    "eventCount": 8,
    "comparedBytes": 304,
    "hostInotifyOneshotVerified": true,
    "androidInotifyOneshotExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 1320,
    "expectedIdentities": [
      [
        0,
        1,
        1
      ],
      [
        0,
        0,
        1
      ],
      [
        0,
        0,
        1
      ],
      [
        0,
        0,
        1
      ],
      [
        0,
        1
      ]
    ],
    "expectedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "78f42c5af0fe7e2a9307e25c5b1dfb80092d6de180967374ea7758fb2e43a8bd",
        "78f42c5af0fe7e2a9307e25c5b1dfb80092d6de180967374ea7758fb2e43a8bd",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "78f42c5af0fe7e2a9307e25c5b1dfb80092d6de180967374ea7758fb2e43a8bd",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ]
    ],
    "expectedOffsets": [
      [
        11,
        19,
        19
      ],
      [
        11,
        11,
        19
      ],
      [
        28,
        28,
        32
      ],
      [
        37,
        37,
        32
      ],
      [
        44,
        32
      ]
    ],
    "expectedPatch": [
      49,
      23
    ],
    "expectedReadLengths": [
      17,
      13,
      9,
      7
    ],
    "expectedReadSha256": [
      "51973c0a6a6a440421f78c5fcf2ba7dd62bda9143f118f1fb55810594c8029e2",
      "1308a783be483ad7c1942f70b3e531591ed563b0a314de34e1374dae7bdd9a6a",
      "b0306f8e5a42adddecf2cf02bb4c25678738e445690b65ba691f307619ba2ce5",
      "f71bcf2e6bc2f251e5ed24d89aab8541527edb3120e477a458f2cf56197d06dd"
    ],
    "fixtureAssertions": 14,
    "hostDup2ReplacementExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidDup2ReplacementExecuted": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 3,
    "comparedBytes": 1320,
    "concurrentReplacementTested": false,
    "crossProcessTested": false,
    "displacedDescriptionSurvivedVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_dup2_replacement",
    "externalNetworkUsed": false,
    "fullImageReadbacks": 14,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostDup2ReplacementVerified": true,
    "hostMachine": "x86_64",
    "implicitReplacements": 1,
    "independentOffsetVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedIdentities": [
      [
        0,
        1,
        1
      ],
      [
        0,
        0,
        1
      ],
      [
        0,
        0,
        1
      ],
      [
        0,
        0,
        1
      ],
      [
        0,
        1
      ]
    ],
    "observedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "78f42c5af0fe7e2a9307e25c5b1dfb80092d6de180967374ea7758fb2e43a8bd",
        "78f42c5af0fe7e2a9307e25c5b1dfb80092d6de180967374ea7758fb2e43a8bd",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "78f42c5af0fe7e2a9307e25c5b1dfb80092d6de180967374ea7758fb2e43a8bd",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ]
    ],
    "observedOffsets": [
      [
        11,
        19,
        19
      ],
      [
        11,
        11,
        19
      ],
      [
        28,
        28,
        32
      ],
      [
        37,
        37,
        32
      ],
      [
        44,
        32
      ]
    ],
    "observedPatch": [
      49,
      23
    ],
    "observedReadLengths": [
      17,
      13,
      9,
      7
    ],
    "observedReadSha256": [
      "51973c0a6a6a440421f78c5fcf2ba7dd62bda9143f118f1fb55810594c8029e2",
      "1308a783be483ad7c1942f70b3e531591ed563b0a314de34e1374dae7bdd9a6a",
      "b0306f8e5a42adddecf2cf02bb4c25678738e445690b65ba691f307619ba2ce5",
      "f71bcf2e6bc2f251e5ed24d89aab8541527edb3120e477a458f2cf56197d06dd"
    ],
    "outcome": "host_dup2_replacement_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "positionedPatchVerified": true,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "run": "48298861541",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sharedOffsetVerified": true,
    "sourceCloseSurvivalVerified": true,
    "sourceRevision": "075129cf9aceaf340deed7581a33899d3bebe1a2",
    "stage": "complete",
    "targetIdentityReplacedVerified": true,
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16281661853,
    "name": "black-host-dup2-replacement-aggregate",
    "sizeBytes": 1175,
    "digest": "sha256:9739950d233f59369914a1e135d77e8fbc36384761eae1f8c0f9acf287478f97",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "1012c3121ba11fbdd769119b78320e386fa6d41e",
    "workflow": "3fa51bc76bf65870a168edcb67c56cfe678f0d6f"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const payload=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact dup2 replacement observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_dup2_replacement_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostDup2ReplacementExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","displacedDescriptionSurvivedVerified","hostDup2ReplacementVerified","independentOffsetVerified","positionedPatchVerified","sharedOffsetVerified","sourceCloseSurvivalVerified","targetIdentityReplacedVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidDup2ReplacementExecuted","cleanupError","concurrentReplacementTested","crossProcessTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const objects=[payload(17,97),payload(59,83)],owners=[0,1,1],pos=[11,19],ids=[],offsets=[],images=[],reads=[],lengths=[];
 let compared=0,full=0;
 const snapshot=()=>{ids.push([...owners]);offsets.push(owners.map(x=>pos[x]));images.push(owners.map(x=>{compared+=objects[x].length;full++;return sha(objects[x]);}));};
 const consume=(slot,n)=>{const o=owners[slot];reads.push(sha(objects[o].subarray(pos[o],pos[o]+n)));pos[o]+=n;lengths.push(n);compared+=n;};
 snapshot();owners[1]=owners[0];snapshot();consume(1,17);consume(2,13);snapshot();
 payload(113,23).copy(objects[0],49);consume(0,9);snapshot();owners.shift();consume(0,7);snapshot();
 req(eq(a.observedIdentities,ids)&&eq(s.expectedIdentities,ids)&&eq(a.observedOffsets,offsets)&&eq(s.expectedOffsets,offsets),"independent description model");
 req(eq(a.observedImageSha256,images)&&eq(s.expectedImageSha256,images)&&eq(a.observedReadSha256,reads)&&eq(s.expectedReadSha256,reads)&&eq(a.observedReadLengths,lengths)&&eq(s.expectedReadLengths,lengths),"independent payload model");
 req(eq(a.observedPatch,[49,23])&&eq(s.expectedPatch,[49,23])&&compared===1320&&a.comparedBytes===compared&&s.expectedComparedBytes===compared&&full===14&&a.fullImageReadbacks===full&&a.closedDescriptors===3&&a.implicitReplacements===1,"exact accounting");
 req(r.priorArchiveVerification.negativeControlsRejected===265&&r.priorArchiveVerification.androidInotifyOneshotExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_dup2_replacement/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-dup2-replacement.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===169,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,fullImageReadbacks:record.aggregate.fullImageReadbacks,hostDup2ReplacementVerified:true,androidDup2ReplacementExecuted:false}));
