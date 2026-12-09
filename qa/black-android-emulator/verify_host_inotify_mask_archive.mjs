import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48416961016.json"));
const expected={
  "run": 48416961016,
  "job": 148707585706,
  "sourceRevision": "8201aa64db1cfbffc9dfc05dea8b35c199becc94",
  "workflowConclusion": "success",
  "regressionRun": 48416960812,
  "regressionJob": 148707585325,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48411481165,
    "archiveOnly": true,
    "negativeControlsRejected": 242,
    "pairComparisons": 84,
    "comparedBytes": 300,
    "hostSymlinkTimestampsVerified": true,
    "androidSymlinkTimestampsExecuted": false
  },
  "selfTest": {
    "expectedAdditiveUpdates": 2,
    "expectedClosedDescriptors": 13,
    "expectedComparedBytes": 450,
    "expectedEffectiveMasks": [
      32,
      33,
      49,
      1,
      16
    ],
    "expectedEventCount": 18,
    "expectedFileRows": [
      [
        0,
        37,
        "4c0debb192c57c22152e288cf175fc7f453b8b212f8bb74d2c213d93d8fc45b9"
      ],
      [
        1,
        53,
        "e375133fa88145338e48643cf92717e2227c99889cd8580461bd672556ae1333"
      ]
    ],
    "expectedOpenReadCloseSequences": 10,
    "expectedPhases": 5,
    "expectedPlan": [
      32,
      536870913,
      536870928,
      1,
      16
    ],
    "expectedQueueDrains": 11,
    "expectedRemovalCalls": 2,
    "expectedRemovalRows": [
      [
        0,
        32768
      ],
      [
        1,
        32768
      ]
    ],
    "expectedReplacementUpdates": 2,
    "expectedRows": [
      [
        [
          0,
          32
        ],
        [
          1,
          32
        ],
        [
          1,
          16
        ]
      ],
      [
        [
          0,
          32
        ],
        [
          0,
          1
        ],
        [
          1,
          32
        ],
        [
          1,
          16
        ]
      ],
      [
        [
          0,
          32
        ],
        [
          0,
          1
        ],
        [
          0,
          16
        ],
        [
          1,
          32
        ],
        [
          1,
          16
        ]
      ],
      [
        [
          0,
          1
        ],
        [
          1,
          32
        ],
        [
          1,
          16
        ]
      ],
      [
        [
          0,
          16
        ],
        [
          1,
          32
        ],
        [
          1,
          16
        ]
      ]
    ],
    "expectedWatchCalls": 6,
    "expectedWatchIdentityChecks": 4,
    "fixtureAssertions": 12,
    "hostInotifyMaskExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "additiveMaskVerified": true,
    "additiveUpdates": 2,
    "allOwnedObjectsRetired": true,
    "androidInotifyMaskExecuted": false,
    "cleanupError": false,
    "closedDescriptors": 13,
    "comparedBytes": 450,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "eventCount": 18,
    "evidenceKind": "host_linux_owned_inotify_mask",
    "exactFilePayloadsVerified": true,
    "exactOrderedEventsVerified": true,
    "explicitWatchRemovalVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostInotifyMaskVerified": true,
    "hostMachine": "x86_64",
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedEffectiveMasks": [
      32,
      33,
      49,
      1,
      16
    ],
    "observedFileRows": [
      [
        0,
        37,
        "4c0debb192c57c22152e288cf175fc7f453b8b212f8bb74d2c213d93d8fc45b9"
      ],
      [
        1,
        53,
        "e375133fa88145338e48643cf92717e2227c99889cd8580461bd672556ae1333"
      ]
    ],
    "observedPlan": [
      32,
      536870913,
      536870928,
      1,
      16
    ],
    "observedRemovalRows": [
      [
        0,
        32768
      ],
      [
        1,
        32768
      ]
    ],
    "observedRows": [
      [
        [
          0,
          32
        ],
        [
          1,
          32
        ],
        [
          1,
          16
        ]
      ],
      [
        [
          0,
          32
        ],
        [
          0,
          1
        ],
        [
          1,
          32
        ],
        [
          1,
          16
        ]
      ],
      [
        [
          0,
          32
        ],
        [
          0,
          1
        ],
        [
          0,
          16
        ],
        [
          1,
          32
        ],
        [
          1,
          16
        ]
      ],
      [
        [
          0,
          1
        ],
        [
          1,
          32
        ],
        [
          1,
          16
        ]
      ],
      [
        [
          0,
          16
        ],
        [
          1,
          32
        ],
        [
          1,
          16
        ]
      ]
    ],
    "openReadCloseSequences": 10,
    "outcome": "host_inotify_mask_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "phases": 5,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "queueDrains": 11,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "rawWatchDescriptorsRetained": false,
    "removalCalls": 2,
    "replacementMaskVerified": true,
    "replacementUpdates": 2,
    "run": "48416961016",
    "sameWatchIdentityVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "8201aa64db1cfbffc9dfc05dea8b35c199becc94",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedPeerMaskVerified": true,
    "watchCalls": 6,
    "watchIdentityChecks": 4
  },
  "artifact": {
    "id": 16340322572,
    "name": "black-host-inotify-mask-aggregate",
    "sizeBytes": 1061,
    "digest": "sha256:9a72d775b3269509b7453ccb01b59430dbe65fa8fcf66f192640d37dee71c384",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "713621dc42bbeadb0377f14fa27bd7288cd7ad9f",
    "workflow": "4800aaa3ff3565f3dbb384ecafa4b32c9cc93c6b"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact observed inotify mask archive");
 const a=r.aggregate,s=r.selfTest,add=0x20000000;
 const plan=[32,add|1,add|16,1,16],order=[32,1,16],masks=[],rows=[];
 let mask=0;
 for(const change of plan){
  mask=change&add?mask|(change&~add):change;masks.push(mask);
  rows.push([...order.filter(v=>mask&v).map(v=>[0,v]),[1,32],[1,16]]);
 }
 const files=[[37,13],[53,71]].map(([n,seed],i)=>[i,n,sha(Buffer.from(Array.from({length:n},(_,j)=>(seed+31*j)%251+1)))]);
 for(const [k,v] of Object.entries({Plan:plan,EffectiveMasks:masks,Rows:rows,FileRows:files,RemovalRows:[[0,32768],[1,32768]]}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 const counts={WatchCalls:plan.length+1,AdditiveUpdates:plan.filter(x=>x&add).length,ReplacementUpdates:plan.slice(1).filter(x=>!(x&add)).length,WatchIdentityChecks:plan.length-1,Phases:rows.length,OpenReadCloseSequences:2*rows.length,EventCount:rows.reduce((v,x)=>v+x.length,0),QueueDrains:2*rows.length+1,ComparedBytes:rows.length*files.reduce((v,x)=>v+x[1],0),RemovalCalls:2,ClosedDescriptors:2+2*rows.length+1};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_inotify_mask_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostInotifyMaskExecuted,"scope");
 for(const k of ["hostInotifyMaskVerified","additiveMaskVerified","replacementMaskVerified","unchangedPeerMaskVerified","sameWatchIdentityVerified","exactOrderedEventsVerified","exactFilePayloadsVerified","explicitWatchRemovalVerified","allOwnedObjectsRetired","temporaryDirectoryRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidInotifyMaskExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawPathsRetained","rawWatchDescriptorsRetained","rawDescriptorsRetained","rawInodesRetained","rawPayloadRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_inotify_mask/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-inotify-mask.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===198,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,eventCount:record.aggregate.eventCount,comparedBytes:record.aggregate.comparedBytes,hostInotifyMaskVerified:true,androidInotifyMaskExecuted:false}));
