import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48420462371.json"));
const expected={
  "run": 48420462371,
  "job": 148720000018,
  "sourceRevision": "597918f3823526a08a9a085953b1d85bc5cbdb66",
  "workflowConclusion": "success",
  "regressionRun": 48420462557,
  "regressionJob": 148720000135,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48418679377,
    "archiveOnly": true,
    "negativeControlsRejected": 271,
    "comparedBytes": 148,
    "postUnlinkReceives": 4,
    "hostMessageQueueVerified": true,
    "androidMessageQueueExecuted": false
  },
  "selfTest": {
    "expectedChildQueries": 20,
    "expectedChildRows": [
      [
        [
          "U",
          0,
          0
        ],
        [
          "W",
          16,
          32
        ],
        [
          "W",
          16,
          32
        ],
        [
          "R",
          64,
          32
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "W",
          8,
          8
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ]
    ],
    "expectedChildrenReaped": 4,
    "expectedClosedFileDescriptors": 3,
    "expectedComparedBytes": 1024,
    "expectedConflicts": 4,
    "expectedFileDigest": "7747fdc9e729343e632f0508297636fc56dfab4b96cb5f09d3163987bd3a9c87",
    "expectedFullReadbacks": 8,
    "expectedIndependentCloseCalls": 1,
    "expectedOwnedPidChecks": 4,
    "expectedParentPipeCloses": 8,
    "expectedParentQueries": 20,
    "expectedParentRows": [
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ]
    ],
    "expectedPhases": 4,
    "expectedPlan": [
      [
        "set",
        0,
        "W",
        16,
        32
      ],
      [
        "set",
        1,
        "R",
        64,
        32
      ],
      [
        "close",
        2
      ],
      [
        "set",
        1,
        "W",
        8,
        8
      ],
      [
        "unlock",
        0,
        "U",
        8,
        8
      ]
    ],
    "expectedQueries": [
      [
        "W",
        8,
        8
      ],
      [
        "W",
        16,
        16
      ],
      [
        "R",
        16,
        16
      ],
      [
        "W",
        64,
        16
      ],
      [
        "R",
        64,
        16
      ]
    ],
    "expectedSetCalls": 3,
    "expectedUnlockCalls": 1,
    "fixtureAssertions": 12,
    "hostPosixRecordLocksExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidPosixRecordLocksExecuted": false,
    "blockingLockTested": false,
    "childQueries": 20,
    "childrenReaped": 4,
    "cleanupError": false,
    "closedFileDescriptors": 3,
    "comparedBytes": 1024,
    "concurrentMutationTested": false,
    "conflicts": 4,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_posix_record_locks",
    "exactPayloadsVerified": true,
    "explicitUnlockVerified": true,
    "externalNetworkUsed": false,
    "fileDigest": "7747fdc9e729343e632f0508297636fc56dfab4b96cb5f09d3163987bd3a9c87",
    "fullReadbacks": 8,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPosixRecordLocksVerified": true,
    "independentCloseCalls": 1,
    "independentCloseReleasesAllLocksVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedChildRows": [
      [
        [
          "U",
          0,
          0
        ],
        [
          "W",
          16,
          32
        ],
        [
          "W",
          16,
          32
        ],
        [
          "R",
          64,
          32
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "W",
          8,
          8
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ]
    ],
    "observedParentRows": [
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ],
      [
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ],
        [
          "U",
          0,
          0
        ]
      ]
    ],
    "observedPlan": [
      [
        "set",
        0,
        "W",
        16,
        32
      ],
      [
        "set",
        1,
        "R",
        64,
        32
      ],
      [
        "close",
        2
      ],
      [
        "set",
        1,
        "W",
        8,
        8
      ],
      [
        "unlock",
        0,
        "U",
        8,
        8
      ]
    ],
    "observedQueries": [
      [
        "W",
        8,
        8
      ],
      [
        "W",
        16,
        16
      ],
      [
        "R",
        16,
        16
      ],
      [
        "W",
        64,
        16
      ],
      [
        "R",
        64,
        16
      ]
    ],
    "outcome": "host_posix_record_locks_oracle_pass",
    "ownedPidChecks": 4,
    "packageInstallAttempted": false,
    "parentPipeCloses": 8,
    "parentQueries": 20,
    "permissionsChanged": false,
    "phases": 4,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "processOwnedConflictVerified": true,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "rawPidsRetained": false,
    "reacquisitionVerified": true,
    "run": "48420462371",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "selfQueryIgnoresOwnLocksVerified": true,
    "setCalls": 3,
    "sharedGameplayVerified": false,
    "sharedReadCompatibilityVerified": true,
    "sourceRevision": "597918f3823526a08a9a085953b1d85bc5cbdb66",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedOffsetsVerified": true,
    "unlockCalls": 1
  },
  "artifact": {
    "id": 16343340542,
    "name": "black-host-posix-record-locks-aggregate",
    "sizeBytes": 1126,
    "digest": "sha256:1050b7384d4608fa6b74ca9c25038b604b212eb2cf07f3b17fc0f2e77dd8d96f",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "a14c44b9128ff8592362c1a591d6e9f044defa8e",
    "workflow": "6ce2d26954275f345813318321c4595c897853f7"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed POSIX process lock archive");
 const a=r.aggregate,s=r.selfTest;
 const plan=[["set",0,"W",16,32],["set",1,"R",64,32],["close",2],["set",1,"W",8,8],["unlock",0,"U",8,8]];
 const queries=[["W",8,8],["W",16,16],["R",16,16],["W",64,16],["R",64,16]];
 let active=[];const child=[],parent=[];
 for(const [i,op] of plan.entries()){
  if(op[0]==="set")active.push(op.slice(2));
  else if(op[0]==="close")active=[];
  else active=active.filter(x=>!(x[0]==="W"&&x[1]===op[3]&&x[2]===op[4]));
  if(i===0)continue;
  child.push(queries.map(([kind,start,len])=>{const hits=active.filter(([k,s,n])=>start<s+n&&s<start+len&&(kind==="W"||k==="W"));req(hits.length<=1,"unique conflict");return hits[0]??["U",0,0];}));
  parent.push(queries.map(()=>["U",0,0]));
 }
 for(const [k,v] of Object.entries({Plan:plan,Queries:queries,ChildRows:child,ParentRows:parent}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const conflicts=child.flat().filter(x=>x[0]!=="U").length;
 const counts={SetCalls:plan.filter(x=>x[0]==="set").length,UnlockCalls:1,IndependentCloseCalls:1,Phases:child.length,ChildQueries:child.length*queries.length,ParentQueries:parent.length*queries.length,Conflicts:conflicts,OwnedPidChecks:conflicts,ChildrenReaped:child.length,FullReadbacks:2*child.length,ComparedBytes:128*2*child.length,ClosedFileDescriptors:3,ParentPipeCloses:2*child.length};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 const hash=createHash("sha256").update(Buffer.from(Array.from({length:128},(_,i)=>(17+31*i)%251+1))).digest("hex");
 req(a.fileDigest===hash&&s.expectedFileDigest===hash,"payload digest");
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_posix_record_locks_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostPosixRecordLocksExecuted,"scope");
 for(const k of ["hostPosixRecordLocksVerified","processOwnedConflictVerified","selfQueryIgnoresOwnLocksVerified","sharedReadCompatibilityVerified","independentCloseReleasesAllLocksVerified","reacquisitionVerified","explicitUnlockVerified","exactPayloadsVerified","unchangedOffsetsVerified","allOwnedObjectsRetired","temporaryDirectoryRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidPosixRecordLocksExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawPathsRetained","rawDescriptorsRetained","rawInodesRetained","rawPidsRetained","rawPayloadRetained","blockingLockTested","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_posix_record_locks/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-posix-record-locks.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===408,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,childQueries:record.aggregate.childQueries,comparedBytes:record.aggregate.comparedBytes,hostPosixRecordLocksVerified:true,androidPosixRecordLocksExecuted:false}));
