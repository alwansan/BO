import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48374323124.json"));
const expected={
  "run": 48374323124,
  "job": 148554813464,
  "sourceRevision": "80d70a8e196bb7c275d6761936d1121f15aad21f",
  "workflowConclusion": "success",
  "regressionRun": 48374322776,
  "regressionJob": 148554815698,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48372161349,
    "archiveOnly": true,
    "negativeControlsRejected": 152,
    "comparedBytes": 73728,
    "lockCalls": 2,
    "hostPageLockVerified": true,
    "androidPageLockExecuted": false
  },
  "selfTest": {
    "expectedAdviceCalls": 1,
    "expectedClosedMappings": 1,
    "expectedComparedBytes": 40960,
    "expectedFullPageReadbacks": 10,
    "expectedGuardBytesCompared": 80,
    "expectedMincoreCalls": 10,
    "expectedResidencyEntries": 40,
    "expectedSnapshots": [
      [
        [
          0,
          0,
          0,
          0
        ],
        [
          0,
          0,
          0,
          0
        ],
        []
      ],
      [
        [
          0,
          0,
          1,
          0
        ],
        [
          0,
          0,
          1,
          0
        ],
        [
          [
            2,
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ]
        ]
      ],
      [
        [
          1,
          0,
          1,
          0
        ],
        [
          1,
          0,
          1,
          0
        ],
        [
          [
            0,
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44"
          ],
          [
            2,
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ]
        ]
      ],
      [
        [
          1,
          0,
          1,
          1
        ],
        [
          1,
          0,
          1,
          1
        ],
        [
          [
            0,
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44"
          ],
          [
            2,
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            3,
            "866237f5862000886bfb87d1b2adc02ed864c683ede2cbc200bde7270ebe7495"
          ]
        ]
      ],
      [
        [
          1,
          1,
          1,
          1
        ],
        [
          1,
          1,
          1,
          1
        ],
        [
          [
            0,
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44"
          ],
          [
            1,
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49"
          ],
          [
            2,
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            3,
            "866237f5862000886bfb87d1b2adc02ed864c683ede2cbc200bde7270ebe7495"
          ]
        ]
      ]
    ],
    "expectedTouchCalls": 4,
    "expectedTouches": [
      [
        2,
        89
      ],
      [
        0,
        17
      ],
      [
        3,
        131
      ],
      [
        1,
        53
      ]
    ],
    "expectedWrittenBytes": 16384,
    "fixtureAssertions": 12,
    "hostMincoreFirstTouchExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "adviceCalls": 1,
    "allOwnedObjectsRetired": true,
    "androidMincoreFirstTouchExecuted": false,
    "basePageAdviceSucceeded": true,
    "cleanupError": false,
    "closedMappings": 1,
    "comparedBytes": 40960,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_mincore_first_touch",
    "externalNetworkUsed": false,
    "firstTouchTransitionsVerified": true,
    "fullPageReadbacks": 10,
    "guardBytesCompared": 80,
    "guardBytesPreservedVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostMincoreFirstTouchVerified": true,
    "lockedMemoryTested": false,
    "mincoreCalls": 10,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedSnapshots": [
      [
        [
          0,
          0,
          0,
          0
        ],
        [
          0,
          0,
          0,
          0
        ],
        []
      ],
      [
        [
          0,
          0,
          1,
          0
        ],
        [
          0,
          0,
          1,
          0
        ],
        [
          [
            2,
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ]
        ]
      ],
      [
        [
          1,
          0,
          1,
          0
        ],
        [
          1,
          0,
          1,
          0
        ],
        [
          [
            0,
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44"
          ],
          [
            2,
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ]
        ]
      ],
      [
        [
          1,
          0,
          1,
          1
        ],
        [
          1,
          0,
          1,
          1
        ],
        [
          [
            0,
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44"
          ],
          [
            2,
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            3,
            "866237f5862000886bfb87d1b2adc02ed864c683ede2cbc200bde7270ebe7495"
          ]
        ]
      ],
      [
        [
          1,
          1,
          1,
          1
        ],
        [
          1,
          1,
          1,
          1
        ],
        [
          [
            0,
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44"
          ],
          [
            1,
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49"
          ],
          [
            2,
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            3,
            "866237f5862000886bfb87d1b2adc02ed864c683ede2cbc200bde7270ebe7495"
          ]
        ]
      ]
    ],
    "observedTouches": [
      [
        2,
        89
      ],
      [
        0,
        17
      ],
      [
        3,
        131
      ],
      [
        1,
        53
      ]
    ],
    "outcome": "host_mincore_first_touch_oracle_pass",
    "packageInstallAttempted": false,
    "pageBytes": 4096,
    "pairedResidencyVectorsVerified": true,
    "permanentResidencyClaimed": false,
    "permissionsChanged": false,
    "physicalAddressesMeasured": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawPayloadRetained": false,
    "rawVectorRetained": false,
    "residencyEntries": 40,
    "resourceLimitsChanged": false,
    "run": "48374323124",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "80d70a8e196bb7c275d6761936d1121f15aad21f",
    "stage": "complete",
    "swapBehaviorTested": false,
    "systemHugepageSettingsChanged": false,
    "timingPerformanceVerified": false,
    "touchCalls": 4,
    "touchedPageContentsVerified": true,
    "untouchedPageReadTested": false,
    "untouchedPagesNotFaultedByObservationVerified": true,
    "writtenBytes": 16384
  },
  "artifact": {
    "id": 16318850672,
    "name": "black-host-mincore-first-touch-aggregate",
    "sizeBytes": 1200,
    "digest": "sha256:371ab9fa9381ca07516f06fa913f0c26ec5acd3aff33a069c246dc81f3948b4f",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "2da98ae86e8856d6b738c105c6706c0f74dc25a2",
    "workflow": "ea7d3eba5c192039f06e1ef56759a492e8412291"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact mincore first-touch observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_mincore_first_touch_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&a.pageBytes===4096&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostMincoreFirstTouchExecuted,"scope");
 const page=4096,touches=[[2,89],[0,17],[3,131],[1,53]],touched=new Map(),rows=[];
 let reads=0;
 for(let i=0;i<=touches.length;i++){
  if(i){const [slot,seed]=touches[i-1];req(!touched.has(slot)&&slot>=0&&slot<4,"first touch");touched.set(slot,sha(data(seed,page)));}
  const bits=[0,1,2,3].map(slot=>Number(touched.has(slot)));
  rows.push([bits,[...bits],[...touched.entries()].sort((a,b)=>a[0]-b[0])]);reads+=touched.size;
 }
 for(const [k,v] of Object.entries({Touches:touches,Snapshots:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 for(const [k,v] of Object.entries({TouchCalls:4,AdviceCalls:1,MincoreCalls:10,ResidencyEntries:40,GuardBytesCompared:80,FullPageReadbacks:reads,ComparedBytes:reads*page,WrittenBytes:4*page,ClosedMappings:1}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(reads===10&&eq(rows.map(x=>x[0]),[[0,0,0,0],[0,0,1,0],[1,0,1,0],[1,0,1,1],[1,1,1,1]]),"exact residency sequence");
 for(const k of ["androidMincoreFirstTouchExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","physicalAddressesMeasured","permanentResidencyClaimed","swapBehaviorTested","lockedMemoryTested","untouchedPageReadTested","systemHugepageSettingsChanged","resourceLimitsChanged","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
 req(a.allOwnedObjectsRetired&&a.guardBytesPreservedVerified&&a.untouchedPagesNotFaultedByObservationVerified&&a.pairedResidencyVectorsVerified,"cleanup and observation");
}
verify(record);
const b=read("./host_mincore_first_touch/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-mincore-first-touch.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===222,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,mincoreCalls:record.aggregate.mincoreCalls,hostMincoreFirstTouchVerified:true,androidMincoreFirstTouchExecuted:false}));
