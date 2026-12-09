import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48394069368.json"));
const expected={
  "run": 48394069368,
  "job": 148625507583,
  "sourceRevision": "46b83b41fe59b18b2aceede38e499808d3fc46ab",
  "workflowConclusion": "success",
  "regressionRun": 48394068836,
  "regressionJob": 148625505838,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48392193861,
    "archiveOnly": true,
    "negativeControlsRejected": 256,
    "comparedBytes": 194,
    "acceptCalls": 3,
    "hostUnixListenerVerified": true,
    "androidUnixListenerExecuted": false
  },
  "selfTest": {
    "expectedChildInputBytes": 54,
    "expectedChildOutputBytes": 54,
    "expectedChildren": [
      [
        0,
        23,
        90,
        11,
        5,
        "33afe97ac810eea38a10260d72558f3343434b90112e3bb108dab4aa16f0dadd",
        "cb4206fcdeecda84d4a803348ac359a832410d62b5c5dea19745b99e6f724132"
      ],
      [
        1,
        31,
        165,
        17,
        28,
        "0ff7c8a58accfe3ef368fef5fc6db036e1507cfade820833037f41124614d869",
        "e6b4d6de71967aad095357bb8db8dba80767d3aed580666f8be37dde78977028"
      ]
    ],
    "expectedCloseActions": 6,
    "expectedClosedDescriptors": 3,
    "expectedComparedBytes": 843,
    "expectedDup2Actions": 4,
    "expectedFullReadbacks": 9,
    "expectedPlan": [
      [
        0,
        23,
        90
      ],
      [
        1,
        31,
        165
      ]
    ],
    "expectedReapedChildren": 2,
    "expectedSnapshots": [
      [
        [
          11,
          17,
          5
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425",
          "5d3c73468252d432b330561b595e39ecaab24c41062d2a1e3720f94fdfacd9d8"
        ]
      ],
      [
        [
          34,
          17,
          28
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425",
          "58a87e937256898e70d260618095d21a98297ad22afb27480d079c37c7604990"
        ]
      ],
      [
        [
          34,
          48,
          59
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425",
          "0cdde6a07706c8fdf4c60ff39728d0a389e86bd6ae5231b5af1649541b9c845e"
        ]
      ]
    ],
    "expectedSpawnCalls": 2,
    "fixtureAssertions": 12,
    "hostSpawnFileActionsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidSpawnFileActionsExecuted": false,
    "childExitCodes": [
      0,
      0
    ],
    "childFileActionsVerified": true,
    "childInputBytes": 54,
    "childOutputBytes": 54,
    "cleanupError": false,
    "closeActions": 6,
    "closedDescriptors": 3,
    "comparedBytes": 843,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "dup2Actions": 4,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_spawn_file_actions",
    "exactChildInputConfirmedByExit": true,
    "exactOutputReadbackVerified": true,
    "externalNetworkUsed": false,
    "fullReadbacks": 9,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSpawnFileActionsVerified": true,
    "independentInputOffsetsVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "normalChildExitsVerified": true,
    "observedChildren": [
      [
        0,
        23,
        90,
        11,
        5,
        "33afe97ac810eea38a10260d72558f3343434b90112e3bb108dab4aa16f0dadd",
        "cb4206fcdeecda84d4a803348ac359a832410d62b5c5dea19745b99e6f724132"
      ],
      [
        1,
        31,
        165,
        17,
        28,
        "0ff7c8a58accfe3ef368fef5fc6db036e1507cfade820833037f41124614d869",
        "e6b4d6de71967aad095357bb8db8dba80767d3aed580666f8be37dde78977028"
      ]
    ],
    "observedPlan": [
      [
        0,
        23,
        90
      ],
      [
        1,
        31,
        165
      ]
    ],
    "observedSnapshots": [
      [
        [
          11,
          17,
          5
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425",
          "5d3c73468252d432b330561b595e39ecaab24c41062d2a1e3720f94fdfacd9d8"
        ]
      ],
      [
        [
          34,
          17,
          28
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425",
          "58a87e937256898e70d260618095d21a98297ad22afb27480d079c37c7604990"
        ]
      ],
      [
        [
          34,
          48,
          59
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425",
          "0cdde6a07706c8fdf4c60ff39728d0a389e86bd6ae5231b5af1649541b9c845e"
        ]
      ]
    ],
    "outcome": "host_spawn_file_actions_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "rawPidsRetained": false,
    "reapedChildren": 2,
    "run": "48394069368",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sharedOutputOffsetVerified": true,
    "sourceRevision": "46b83b41fe59b18b2aceede38e499808d3fc46ab",
    "spawnCalls": 2,
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unchangedParentFlagsIdentityVerified": true
  },
  "artifact": {
    "id": 16327214721,
    "name": "black-host-spawn-file-actions-aggregate",
    "sizeBytes": 1310,
    "digest": "sha256:967caf2d322c49f050e87ea515afd2ecf5989fbbfef2acadfc8daef3e9086bdb",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "704aeea5033b5991ed04f5f1d67c5b4397e5da72",
    "workflow": "52bac599dac858798fefbd857a38a59cfd50760e"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact spawn file actions observation");
 const a=r.aggregate,s=r.selfTest;
 const sizes=[97,83,101],seeds=[17,53,89],offsets=[11,17,5],plan=[[0,23,90],[1,31,165]],images=sizes.map((n,i)=>data(seeds[i],n));
 const rows=[],children=[];function snap(){rows.push([[...offsets],images.map(sha)]);}
 snap();
 for(const [src,n,mask] of plan){
  const start=offsets[src],out=offsets[2];
  req(start+n<=sizes[src]&&out+n<=sizes[2],"bounded ranges");
  const input=images[src].subarray(start,start+n),output=Buffer.from(input.map(x=>x^mask));
  children.push([src,n,mask,start,out,sha(input),sha(output)]);
  output.copy(images[2],out);offsets[src]+=n;offsets[2]+=n;snap();
 }
 for(const [k,v] of Object.entries({Plan:plan,Snapshots:rows,Children:children}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const n=plan.reduce((t,x)=>t+x[1],0);
 for(const [k,v] of Object.entries({SpawnCalls:plan.length,ReapedChildren:plan.length,Dup2Actions:2*plan.length,CloseActions:3*plan.length,FullReadbacks:rows.length*sizes.length,ComparedBytes:rows.length*sizes.reduce((t,x)=>t+x,0),ChildInputBytes:n,ChildOutputBytes:n,ClosedDescriptors:sizes.length}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(n===54&&a.comparedBytes===843&&eq(a.childExitCodes,[0,0])&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_spawn_file_actions_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostSpawnFileActionsExecuted,"scope");
 for(const k of ["hostSpawnFileActionsVerified","childFileActionsVerified","exactChildInputConfirmedByExit","exactOutputReadbackVerified","independentInputOffsetsVerified","sharedOutputOffsetVerified","unchangedParentFlagsIdentityVerified","normalChildExitsVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidSpawnFileActionsExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","rawPidsRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_spawn_file_actions/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-spawn-file-actions.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===159,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,spawnCalls:record.aggregate.spawnCalls,hostSpawnFileActionsVerified:true,androidSpawnFileActionsExecuted:false}));
