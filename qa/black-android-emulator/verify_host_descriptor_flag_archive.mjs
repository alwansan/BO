import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48376218393.json"));
const expected={
  "run": 48376218393,
  "job": 148561539767,
  "sourceRevision": "9a4ddb6d8fec27d29ad0be7147fad93b594f515c",
  "workflowConclusion": "success",
  "regressionRun": 48376218252,
  "regressionJob": 148561538540,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48374323124,
    "archiveOnly": true,
    "negativeControlsRejected": 222,
    "comparedBytes": 40960,
    "mincoreCalls": 10,
    "hostMincoreFirstTouchVerified": true,
    "androidMincoreFirstTouchExecuted": false
  },
  "selfTest": {
    "expectedChildClosedDescriptors": 3,
    "expectedChildComparedBytes": 1385,
    "expectedChildExits": 1,
    "expectedChildPipeCloses": 2,
    "expectedChildReadbacks": 15,
    "expectedChildReports": 1,
    "expectedChildSetfdCalls": 4,
    "expectedChildSnapshots": [
      [
        [
          1,
          0,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          0,
          0,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          0,
          1,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          0,
          1,
          1
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          1,
          1
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ]
    ],
    "expectedChildToggles": [
      [
        0,
        0
      ],
      [
        1,
        1
      ],
      [
        2,
        1
      ],
      [
        0,
        1
      ]
    ],
    "expectedComparedBytes": 3047,
    "expectedEofReads": 1,
    "expectedForks": 1,
    "expectedParentClosedDescriptors": 3,
    "expectedParentComparedBytes": 1662,
    "expectedParentPipeCloses": 2,
    "expectedParentReadbacks": 18,
    "expectedParentSetfdCalls": 4,
    "expectedParentSnapshots": [
      [
        [
          1,
          1,
          1
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          0,
          1
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          0,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          0,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          1,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          1,
          1
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ]
    ],
    "expectedParentToggles": [
      [
        1,
        0
      ],
      [
        2,
        0
      ],
      [
        1,
        1
      ],
      [
        2,
        1
      ]
    ],
    "fixtureAssertions": 12,
    "hostDescriptorFlagExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidDescriptorFlagExecuted": false,
    "childClosedDescriptors": 3,
    "childComparedBytes": 1385,
    "childExitAndEofVerified": true,
    "childExits": 1,
    "childPipeCloses": 2,
    "childReadbacks": 15,
    "childReports": 1,
    "childSetfdCalls": 4,
    "cleanupError": false,
    "comparedBytes": 3047,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "descriptorLocalFlagsVerified": true,
    "emulatorExecuted": false,
    "eofReads": 1,
    "evidenceKind": "host_linux_owned_descriptor_flag",
    "execTested": false,
    "externalNetworkUsed": false,
    "forkFlagCopyVerified": true,
    "forks": 1,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostDescriptorFlagVerified": true,
    "hostMachine": "x86_64",
    "multithreadedForkTested": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedChildSnapshots": [
      [
        [
          1,
          0,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          0,
          0,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          0,
          1,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          0,
          1,
          1
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          1,
          1
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ]
    ],
    "observedChildToggles": [
      [
        0,
        0
      ],
      [
        1,
        1
      ],
      [
        2,
        1
      ],
      [
        0,
        1
      ]
    ],
    "observedParentSnapshots": [
      [
        [
          1,
          1,
          1
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          0,
          1
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          0,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          0,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          1,
          0
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ],
      [
        [
          1,
          1,
          1
        ],
        [
          11,
          11,
          29
        ],
        [
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
          "ea1872959646e2a3e1e7d5de4ef6268d57df7ca48481d94fc2d3aee16759e425"
        ]
      ]
    ],
    "observedParentToggles": [
      [
        1,
        0
      ],
      [
        2,
        0
      ],
      [
        1,
        1
      ],
      [
        2,
        1
      ]
    ],
    "outcome": "host_descriptor_flag_oracle_pass",
    "packageInstallAttempted": false,
    "parentAndChildRestoredVerified": true,
    "parentClosedDescriptors": 3,
    "parentComparedBytes": 1662,
    "parentFlagIsolationVerified": true,
    "parentPipeCloses": 2,
    "parentReadbacks": 18,
    "parentSetfdCalls": 4,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPayloadRetained": false,
    "rawPidsRetained": false,
    "run": "48376218393",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "9a4ddb6d8fec27d29ad0be7147fad93b594f515c",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "unchangedContentVerified": true,
    "unchangedOffsetsVerified": true,
    "unchangedStatusFlagsVerified": true,
    "unrelatedDescriptorAccessed": false
  },
  "artifact": {
    "id": 16323395404,
    "name": "black-host-descriptor-flag-aggregate",
    "sizeBytes": 1089,
    "digest": "sha256:d8fafa9c58137e18904ddefa147f98286dfd057a4f206c2c97a400a35e1dfe79",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "6e4412eaca0070c2fa147a62b6a3520200082d9f",
    "workflow": "17d25053cd62cd9a017595c1c959868a9d78f3eb"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact descriptor flag observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_descriptor_flag_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostDescriptorFlagExecuted,"scope");
 const parentOps=[[1,0],[2,0],[1,1],[2,1]],childOps=[[0,0],[1,1],[2,1],[0,1]];
 const digests=[sha(data(17,97)),sha(data(17,97)),sha(data(53,83))];
 const rows=(start,ops)=>{const flags=[...start],snap=()=>[[...flags],[11,11,29],digests],result=[snap()];for(const [slot,v] of ops){req(flags[slot]!==v,"positive transition");flags[slot]=v;result.push(snap());}return result;};
 const parent=rows([1,1,1],parentOps),child=rows(parent[2][0],childOps);parent.splice(3,0,parent[2]);
 for(const [k,v] of Object.entries({ParentToggles:parentOps,ChildToggles:childOps,ParentSnapshots:parent,ChildSnapshots:child}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 for(const [k,v] of Object.entries({ParentSetfdCalls:4,ChildSetfdCalls:4,Forks:1,ChildReports:1,ChildExits:1,EofReads:1,ParentReadbacks:3*parent.length,ChildReadbacks:3*child.length,ParentComparedBytes:277*parent.length,ChildComparedBytes:277*child.length,ComparedBytes:277*(parent.length+child.length),ParentClosedDescriptors:3,ChildClosedDescriptors:3,ParentPipeCloses:2,ChildPipeCloses:2}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(eq(parent.map(x=>x[0]),[[1,1,1],[1,0,1],[1,0,0],[1,0,0],[1,1,0],[1,1,1]])&&eq(child.map(x=>x[0]),[[1,0,0],[0,0,0],[0,1,0],[0,1,1],[1,1,1]])&&277*(parent.length+child.length)===3047,"exact flag sequences");
 for(const k of ["androidDescriptorFlagExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","execTested","unrelatedDescriptorAccessed","concurrentMutationTested","multithreadedForkTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
 req(a.allOwnedObjectsRetired&&a.parentFlagIsolationVerified&&a.descriptorLocalFlagsVerified&&a.forkFlagCopyVerified&&a.parentAndChildRestoredVerified,"cleanup and isolation");
}
verify(record);
const b=read("./host_descriptor_flag/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-descriptor-flag.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===326,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,setfdCalls:record.aggregate.parentSetfdCalls+record.aggregate.childSetfdCalls,hostDescriptorFlagVerified:true,androidDescriptorFlagExecuted:false}));
