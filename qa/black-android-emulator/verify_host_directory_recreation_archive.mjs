import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48401843688.json"));
const expected={
  "run": 48401843688,
  "job": 148653390541,
  "sourceRevision": "b0f6ca24b66c46c482ba1f25e737f69606824bf1",
  "workflowConclusion": "success",
  "regressionRun": 48401843657,
  "regressionJob": 148653389268,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48399975851,
    "archiveOnly": true,
    "negativeControlsRejected": 153,
    "spawnCalls": 5,
    "childRelationshipViews": 10,
    "parentRelationshipViews": 11,
    "hostSpawnGroupsVerified": true,
    "androidSpawnGroupsExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 13,
    "expectedComparedBytes": 222,
    "expectedDirectoryNameChecks": 3,
    "expectedDirectoryRows": [
      [
        [
          0,
          0,
          1,
          1
        ]
      ],
      [
        [
          0,
          0,
          0,
          0
        ]
      ],
      [
        [
          0,
          0,
          0,
          0
        ],
        [
          1,
          1,
          1,
          1
        ]
      ],
      [
        [
          0,
          0,
          0,
          0
        ],
        [
          1,
          1,
          0,
          0
        ]
      ],
      [
        [
          0,
          0,
          0,
          0
        ],
        [
          1,
          1,
          0,
          0
        ],
        [
          2,
          2,
          1,
          1
        ]
      ],
      [
        [
          0,
          0,
          0,
          0
        ],
        [
          1,
          1,
          0,
          0
        ],
        [
          2,
          2,
          0,
          0
        ]
      ]
    ],
    "expectedDirectoryViews": 24,
    "expectedDistinctDirectoryGenerations": 3,
    "expectedFileIdentityChecks": 3,
    "expectedFileRows": [
      [
        0,
        31,
        "43f4a6fee70307d3358a5795d54839ba14a6e1a821a308b155666eff58a03d05"
      ],
      [
        1,
        37,
        "d0f3f0fff1f38c6b16a9af21a43c7021dffc6ea8d2a85450561a53da00a8d0cf"
      ],
      [
        2,
        43,
        "cc77425d98f61efc4f09282f1908cb08d90071d8b9c3b6fa5b93fcd2e5092540"
      ]
    ],
    "expectedFullReadbacks": 6,
    "expectedMkdirCalls": 3,
    "expectedPlan": [
      [
        31,
        17
      ],
      [
        37,
        53
      ],
      [
        43,
        89
      ]
    ],
    "expectedRmdirCalls": 3,
    "expectedUnlinkCalls": 3,
    "fixtureAssertions": 12,
    "hostDirectoryRecreationExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "aliasIdentityVerified": true,
    "allOwnedObjectsRetired": true,
    "androidDirectoryRecreationExecuted": false,
    "cleanupError": false,
    "closedDescriptors": 13,
    "comparedBytes": 222,
    "concurrentMutationTested": false,
    "currentNameIdentityVerified": true,
    "deniedOperationsTested": false,
    "directoryNameChecks": 3,
    "directoryViews": 24,
    "distinctDirectoryGenerations": 3,
    "distinctDirectoryGenerationsVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_directory_recreation",
    "exactFileReadbacksVerified": true,
    "externalNetworkUsed": false,
    "fileIdentityChecks": 3,
    "fullReadbacks": 6,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostDirectoryRecreationVerified": true,
    "hostMachine": "x86_64",
    "mkdirCalls": 3,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedDirectoryRows": [
      [
        [
          0,
          0,
          1,
          1
        ]
      ],
      [
        [
          0,
          0,
          0,
          0
        ]
      ],
      [
        [
          0,
          0,
          0,
          0
        ],
        [
          1,
          1,
          1,
          1
        ]
      ],
      [
        [
          0,
          0,
          0,
          0
        ],
        [
          1,
          1,
          0,
          0
        ]
      ],
      [
        [
          0,
          0,
          0,
          0
        ],
        [
          1,
          1,
          0,
          0
        ],
        [
          2,
          2,
          1,
          1
        ]
      ],
      [
        [
          0,
          0,
          0,
          0
        ],
        [
          1,
          1,
          0,
          0
        ],
        [
          2,
          2,
          0,
          0
        ]
      ]
    ],
    "observedFileRows": [
      [
        0,
        31,
        "43f4a6fee70307d3358a5795d54839ba14a6e1a821a308b155666eff58a03d05"
      ],
      [
        1,
        37,
        "d0f3f0fff1f38c6b16a9af21a43c7021dffc6ea8d2a85450561a53da00a8d0cf"
      ],
      [
        2,
        43,
        "cc77425d98f61efc4f09282f1908cb08d90071d8b9c3b6fa5b93fcd2e5092540"
      ]
    ],
    "observedPlan": [
      [
        31,
        17
      ],
      [
        37,
        53
      ],
      [
        43,
        89
      ]
    ],
    "oldDirectoryHandlesRetainedVerified": true,
    "outcome": "host_directory_recreation_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "removedDirectoryZeroLinkVerified": true,
    "rmdirCalls": 3,
    "run": "48401843688",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "b0f6ca24b66c46c482ba1f25e737f69606824bf1",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedDirectoryFlagsMetadataVerified": true,
    "unlinkCalls": 3
  },
  "artifact": {
    "id": 16333840408,
    "name": "black-host-directory-recreation-aggregate",
    "sizeBytes": 1059,
    "digest": "sha256:fb1429372379520a65a5675312b062361fe2d6e7be9734ebca85b81ba6f577af",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "49bcc05ea5336777b65f58742c33edeae6562245",
    "workflow": "debcfd1fbabfefba8b6e25d01250a476bfba1299"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact directory recreation observation");
 const a=r.aggregate,s=r.selfTest;
 const plan=[[31,17],[37,53],[43,89]],rows=[],files=[];
 for(let i=0;i<plan.length;i++){
  rows.push(Array.from({length:i+1},(_,j)=>[j,j,Number(j===i),Number(j===i)]));
  rows.push(Array.from({length:i+1},(_,j)=>[j,j,0,0]));
  const [n,seed]=plan[i];files.push([i,n,sha(data(seed,n))]);
 }
 for(const [k,v] of Object.entries({Plan:plan,DirectoryRows:rows,FileRows:files}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const n=plan.length;
 for(const [k,v] of Object.entries({DirectoryViews:2*rows.reduce((t,x)=>t+x.length,0),DirectoryNameChecks:n,FileIdentityChecks:n,MkdirCalls:n,RmdirCalls:n,UnlinkCalls:n,FullReadbacks:2*n,ComparedBytes:2*plan.reduce((t,x)=>t+x[0],0),ClosedDescriptors:1+4*n,DistinctDirectoryGenerations:n}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(n===3&&a.comparedBytes===222&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_directory_recreation_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostDirectoryRecreationExecuted,"scope");
 for(const k of ["hostDirectoryRecreationVerified","distinctDirectoryGenerationsVerified","oldDirectoryHandlesRetainedVerified","removedDirectoryZeroLinkVerified","currentNameIdentityVerified","aliasIdentityVerified","exactFileReadbacksVerified","unchangedDirectoryFlagsMetadataVerified","temporaryDirectoryRetired","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidDirectoryRecreationExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_directory_recreation/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-directory-recreation.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===210,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,directoryViews:record.aggregate.directoryViews,hostDirectoryRecreationVerified:true,androidDirectoryRecreationExecuted:false}));
