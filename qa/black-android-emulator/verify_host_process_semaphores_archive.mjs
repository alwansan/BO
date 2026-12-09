import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48422348456.json"));
const expected={
  "run": 48422348456,
  "job": 148726714955,
  "sourceRevision": "b0350d3289d53d2656c3a7348ab5a5770661f150",
  "workflowConclusion": "success",
  "regressionRun": 48422348447,
  "regressionJob": 148726715470,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48420462371,
    "archiveOnly": true,
    "negativeControlsRejected": 408,
    "childQueries": 20,
    "comparedBytes": 1024,
    "hostPosixRecordLocksVerified": true,
    "androidPosixRecordLocksExecuted": false
  },
  "selfTest": {
    "expectedChildRows": [
      [
        [
          1,
          2
        ],
        [
          0,
          2
        ],
        [
          0,
          1
        ],
        [
          0,
          2
        ]
      ],
      [
        [
          2,
          1
        ],
        [
          1,
          1
        ],
        [
          1,
          0
        ],
        [
          2,
          0
        ]
      ],
      [
        [
          2,
          1
        ],
        [
          1,
          1
        ],
        [
          1,
          0
        ]
      ]
    ],
    "expectedChildValueReads": 22,
    "expectedChildrenReaped": 3,
    "expectedDestroyCalls": 2,
    "expectedFinal": [
      1,
      0
    ],
    "expectedGuardComparedBytes": 1280,
    "expectedGuardDigest": "7747fdc9e729343e632f0508297636fc56dfab4b96cb5f09d3163987bd3a9c87",
    "expectedGuardReadbacks": 10,
    "expectedInitCalls": 2,
    "expectedInitial": [
      2,
      1
    ],
    "expectedOperations": 14,
    "expectedParentPipeCloses": 6,
    "expectedParentRows": [
      [
        2,
        1
      ],
      [
        1,
        2
      ],
      [
        0,
        2
      ],
      [
        2,
        1
      ],
      [
        2,
        0
      ],
      [
        2,
        1
      ],
      [
        1,
        0
      ]
    ],
    "expectedParentValueReads": 32,
    "expectedPhaseRows": [
      [
        [
          2,
          1
        ],
        [
          1,
          1
        ],
        [
          1,
          2
        ]
      ],
      [
        [
          1,
          2
        ],
        [
          0,
          2
        ],
        [
          0,
          1
        ],
        [
          0,
          2
        ]
      ],
      [
        [
          0,
          2
        ],
        [
          1,
          2
        ],
        [
          2,
          2
        ],
        [
          2,
          1
        ]
      ],
      [
        [
          2,
          1
        ],
        [
          1,
          1
        ],
        [
          1,
          0
        ],
        [
          2,
          0
        ]
      ],
      [
        [
          2,
          0
        ],
        [
          2,
          1
        ]
      ],
      [
        [
          2,
          1
        ],
        [
          1,
          1
        ],
        [
          1,
          0
        ]
      ]
    ],
    "expectedPhases": 6,
    "expectedPlan": [
      [
        "p",
        [
          [
            0,
            "w"
          ],
          [
            1,
            "s"
          ]
        ]
      ],
      [
        "c",
        [
          [
            0,
            "w"
          ],
          [
            1,
            "w"
          ],
          [
            1,
            "s"
          ]
        ]
      ],
      [
        "p",
        [
          [
            0,
            "s"
          ],
          [
            0,
            "s"
          ],
          [
            1,
            "w"
          ]
        ]
      ],
      [
        "c",
        [
          [
            0,
            "w"
          ],
          [
            1,
            "w"
          ],
          [
            0,
            "s"
          ]
        ]
      ],
      [
        "p",
        [
          [
            1,
            "s"
          ]
        ]
      ],
      [
        "c",
        [
          [
            0,
            "w"
          ],
          [
            1,
            "w"
          ]
        ]
      ]
    ],
    "expectedPostCalls": 6,
    "expectedWaitCalls": 8,
    "fixtureAssertions": 12,
    "hostProcessSemaphoresExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allChildrenReapedVerified": true,
    "allOwnedObjectsRetired": true,
    "androidProcessSemaphoresExecuted": false,
    "blockingWaitTested": false,
    "childValueReads": 22,
    "childrenReaped": 3,
    "cleanupError": false,
    "concurrentMutationTested": false,
    "crossProcessVisibilityVerified": true,
    "deniedOperationsTested": false,
    "destroyCalls": 2,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_process_semaphores",
    "exactCounterTransitionsVerified": true,
    "externalNetworkUsed": false,
    "guardComparedBytes": 1280,
    "guardDigest": "7747fdc9e729343e632f0508297636fc56dfab4b96cb5f09d3163987bd3a9c87",
    "guardPreservedVerified": true,
    "guardReadbacks": 10,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostProcessSemaphoresVerified": true,
    "initCalls": 2,
    "mappingRetired": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedChildRows": [
      [
        [
          1,
          2
        ],
        [
          0,
          2
        ],
        [
          0,
          1
        ],
        [
          0,
          2
        ]
      ],
      [
        [
          2,
          1
        ],
        [
          1,
          1
        ],
        [
          1,
          0
        ],
        [
          2,
          0
        ]
      ],
      [
        [
          2,
          1
        ],
        [
          1,
          1
        ],
        [
          1,
          0
        ]
      ]
    ],
    "observedFinal": [
      1,
      0
    ],
    "observedInitial": [
      2,
      1
    ],
    "observedParentRows": [
      [
        2,
        1
      ],
      [
        1,
        2
      ],
      [
        0,
        2
      ],
      [
        2,
        1
      ],
      [
        2,
        0
      ],
      [
        2,
        1
      ],
      [
        1,
        0
      ]
    ],
    "observedPhaseRows": [
      [
        [
          2,
          1
        ],
        [
          1,
          1
        ],
        [
          1,
          2
        ]
      ],
      [
        [
          1,
          2
        ],
        [
          0,
          2
        ],
        [
          0,
          1
        ],
        [
          0,
          2
        ]
      ],
      [
        [
          0,
          2
        ],
        [
          1,
          2
        ],
        [
          2,
          2
        ],
        [
          2,
          1
        ]
      ],
      [
        [
          2,
          1
        ],
        [
          1,
          1
        ],
        [
          1,
          0
        ],
        [
          2,
          0
        ]
      ],
      [
        [
          2,
          0
        ],
        [
          2,
          1
        ]
      ],
      [
        [
          2,
          1
        ],
        [
          1,
          1
        ],
        [
          1,
          0
        ]
      ]
    ],
    "observedPlan": [
      [
        "p",
        [
          [
            0,
            "w"
          ],
          [
            1,
            "s"
          ]
        ]
      ],
      [
        "c",
        [
          [
            0,
            "w"
          ],
          [
            1,
            "w"
          ],
          [
            1,
            "s"
          ]
        ]
      ],
      [
        "p",
        [
          [
            0,
            "s"
          ],
          [
            0,
            "s"
          ],
          [
            1,
            "w"
          ]
        ]
      ],
      [
        "c",
        [
          [
            0,
            "w"
          ],
          [
            1,
            "w"
          ],
          [
            0,
            "s"
          ]
        ]
      ],
      [
        "p",
        [
          [
            1,
            "s"
          ]
        ]
      ],
      [
        "c",
        [
          [
            0,
            "w"
          ],
          [
            1,
            "w"
          ]
        ]
      ]
    ],
    "operations": 14,
    "outcome": "host_process_semaphores_oracle_pass",
    "packageInstallAttempted": false,
    "parentPipeCloses": 6,
    "parentValueReads": 32,
    "permissionsChanged": false,
    "phases": 6,
    "physicalPhonePairVerified": false,
    "positiveTrywaitAndPostVerified": true,
    "postCalls": 6,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "rawPidsRetained": false,
    "run": "48422348456",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "semaphoreIsolationVerified": true,
    "sharedGameplayVerified": false,
    "sourceRevision": "b0350d3289d53d2656c3a7348ab5a5770661f150",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "waitCalls": 8
  },
  "artifact": {
    "id": 16343456187,
    "name": "black-host-process-semaphores-aggregate",
    "sizeBytes": 1094,
    "digest": "sha256:9146a325e0ea3f8813359cb1cf85604c28eb2af23d5809c82bcdfda7a649a346",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "8b313ce1287da9b6d4075c8c3fd7b8ff60b54c36",
    "workflow": "db0d26cb7a3e626c72a09a30c3130bb8ba461eaf"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed process semaphore archive");
 const a=r.aggregate,s=r.selfTest;
 const plan=[["p",[[0,"w"],[1,"s"]]],["c",[[0,"w"],[1,"w"],[1,"s"]]],["p",[[0,"s"],[0,"s"],[1,"w"]]],["c",[[0,"w"],[1,"w"],[0,"s"]]],["p",[[1,"s"]]],["c",[[0,"w"],[1,"w"]]]];
 const initial=[2,1],state=[...initial],phases=[],parent=[[...state]],child=[];
 let waits=0,posts=0,pv=2,cv=0;
 for(const [actor,ops] of plan){
  const rows=[[...state]];
  for(const [slot,op] of ops){
   if(op==="w"){req(state[slot]>0,"positive wait");state[slot]--;waits++;}
   else{state[slot]++;posts++;}
   rows.push([...state]);
  }
  phases.push(rows);parent.push([...state]);pv+=2;
  if(actor==="c"){child.push(rows);cv+=2*rows.length;}else pv+=2*rows.length;
 }
 for(const [k,v] of Object.entries({Plan:plan,Initial:initial,PhaseRows:phases,ParentRows:parent,ChildRows:child,Final:state}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const reads=parent.length+child.length;
 const counts={Phases:phases.length,ChildrenReaped:child.length,InitCalls:2,DestroyCalls:2,Operations:waits+posts,WaitCalls:waits,PostCalls:posts,ParentValueReads:pv,ChildValueReads:cv,GuardReadbacks:reads,GuardComparedBytes:128*reads,ParentPipeCloses:2*child.length};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 const hash=createHash("sha256").update(Buffer.from(Array.from({length:128},(_,i)=>(17+31*i)%251+1))).digest("hex");
 req(a.guardDigest===hash&&s.expectedGuardDigest===hash,"guard digest");
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_process_semaphores_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostProcessSemaphoresExecuted,"scope");
 for(const k of ["hostProcessSemaphoresVerified","exactCounterTransitionsVerified","crossProcessVisibilityVerified","semaphoreIsolationVerified","positiveTrywaitAndPostVerified","guardPreservedVerified","allChildrenReapedVerified","allOwnedObjectsRetired","mappingRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidProcessSemaphoresExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawAddressesRetained","rawDescriptorsRetained","rawPidsRetained","rawPayloadRetained","blockingWaitTested","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_process_semaphores/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-process-semaphores.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===317,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,operations:record.aggregate.operations,guardComparedBytes:record.aggregate.guardComparedBytes,hostProcessSemaphoresVerified:true,androidProcessSemaphoresExecuted:false}));
