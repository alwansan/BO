import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48497352400.json"));
const expected={
  "run": 48497352400,
  "job": 148982815697,
  "sourceRevision": "37f649a778156975db357e14a7a1f66e2df0a6fa",
  "workflowConclusion": "success",
  "regressionRun": 48497352294,
  "regressionJob": 148982815135,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48495911364,
    "archiveOnly": true,
    "negativeControlsRejected": 237,
    "positions": 54,
    "readBytes": 60,
    "hostMemoryStreamVerified": true,
    "androidMemoryStreamExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostContextSortExecuted": false,
    "expectedModes": [
      [
        0,
        2,
        1
      ],
      [
        3,
        1,
        2
      ],
      [
        0,
        2,
        1
      ]
    ],
    "expectedSortedRows": [
      [
        [
          2,
          0,
          3,
          1,
          4
        ],
        [
          1,
          3,
          0,
          2,
          4
        ],
        [
          4,
          1,
          3,
          0,
          2
        ]
      ],
      [
        [
          4,
          2,
          0,
          3,
          1
        ],
        [
          4,
          1,
          3,
          0,
          2
        ],
        [
          1,
          3,
          0,
          2,
          4
        ]
      ],
      [
        [
          2,
          0,
          3,
          1,
          4
        ],
        [
          1,
          3,
          0,
          2,
          4
        ],
        [
          4,
          1,
          3,
          0,
          2
        ]
      ]
    ],
    "expectedSearchRows": [
      [
        [
          0,
          2,
          4,
          1,
          3
        ],
        [
          1,
          3,
          0,
          2,
          4
        ],
        [
          2,
          4,
          1,
          3,
          0
        ]
      ],
      [
        [
          1,
          3,
          0,
          2,
          4
        ],
        [
          2,
          4,
          1,
          3,
          0
        ],
        [
          3,
          0,
          2,
          4,
          1
        ]
      ],
      [
        [
          2,
          4,
          1,
          3,
          0
        ],
        [
          3,
          0,
          2,
          4,
          1
        ],
        [
          4,
          1,
          3,
          0,
          2
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedSorts": 9,
    "expectedSearches": 45,
    "expectedSortChecks": 45,
    "expectedSearchChecks": 45,
    "expectedPreservationChecks": 45,
    "minimumSortComparatorCallsPerCase": 1,
    "minimumSearchComparatorCallsPerCase": 5,
    "expectedWaits": 27,
    "expectedSerialReturns": 9,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_context_sort",
    "run": "48497352400",
    "sourceRevision": "37f649a778156975db357e14a7a1f66e2df0a6fa",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedModes": [
      [
        0,
        2,
        1
      ],
      [
        3,
        1,
        2
      ],
      [
        0,
        2,
        1
      ]
    ],
    "observedSortedRows": [
      [
        [
          2,
          0,
          3,
          1,
          4
        ],
        [
          1,
          3,
          0,
          2,
          4
        ],
        [
          4,
          1,
          3,
          0,
          2
        ]
      ],
      [
        [
          4,
          2,
          0,
          3,
          1
        ],
        [
          4,
          1,
          3,
          0,
          2
        ],
        [
          1,
          3,
          0,
          2,
          4
        ]
      ],
      [
        [
          2,
          0,
          3,
          1,
          4
        ],
        [
          1,
          3,
          0,
          2,
          4
        ],
        [
          4,
          1,
          3,
          0,
          2
        ]
      ]
    ],
    "observedSearchRows": [
      [
        [
          0,
          2,
          4,
          1,
          3
        ],
        [
          1,
          3,
          0,
          2,
          4
        ],
        [
          2,
          4,
          1,
          3,
          0
        ]
      ],
      [
        [
          1,
          3,
          0,
          2,
          4
        ],
        [
          2,
          4,
          1,
          3,
          0
        ],
        [
          3,
          0,
          2,
          4,
          1
        ]
      ],
      [
        [
          2,
          4,
          1,
          3,
          0
        ],
        [
          3,
          0,
          2,
          4,
          1
        ],
        [
          4,
          1,
          3,
          0,
          2
        ]
      ]
    ],
    "sortComparatorCalls": [
      [
        7,
        7,
        7
      ],
      [
        8,
        7,
        8
      ],
      [
        7,
        8,
        7
      ]
    ],
    "searchComparatorCalls": [
      [
        11,
        11,
        11
      ],
      [
        11,
        11,
        11
      ],
      [
        11,
        11,
        11
      ]
    ],
    "creates": 2,
    "joins": 2,
    "sorts": 9,
    "searches": 45,
    "sortChecks": 45,
    "searchChecks": 45,
    "preservationChecks": 45,
    "waits": 27,
    "serialReturns": 9,
    "identities": 2,
    "barrierDestroys": 1,
    "hostContextSortVerified": true,
    "ownedComparatorContextsVerified": true,
    "exactSortOrdersVerified": true,
    "presentKeySearchVerified": true,
    "recordPayloadPreserved": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidContextSortExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "duplicateKeysTested": false,
    "absentKeysTested": false,
    "sortStabilityVerified": false,
    "simultaneousComparatorExecutionVerified": false,
    "invalidArgumentsTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawAddressesRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_context_sort_oracle_pass"
  },
  "artifact": {
    "id": 16378340097,
    "name": "black-host-context-sort-aggregate",
    "sizeBytes": 895,
    "digest": "sha256:7b67aa4aeaf8fbcc14b22bfcb3e40d63c2443bb00129ba0e583602335c034012",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "b0d331846d79b64f24cf2250b1a48d7ea6e582f7",
    "workflow": "095c71ea1e4332915dff8be3f7009f116160c34b"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed comparator archive");
 const a=r.aggregate,s=r.selfTest,roles=3,phases=3,items=5,cases=roles*phases;
 const modes=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>2*((i+g)%2)+(i+Math.floor(g/2))%2));
 const rank=(id,field)=>field===0?(2*id+1)%items:(3*id+2)%items;
 const sorted=modes.map(row=>row.map(mode=>Array.from({length:items},(_,j)=>j).sort((x,y)=>(rank(x,Math.floor(mode/2))-rank(y,Math.floor(mode/2)))*(mode%2?-1:1))));
 const searches=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>Array.from({length:items},(_,j)=>(2*j+i+g)%items)));
 req(new Set(modes.flat()).size===4&&eq(a.observedModes,modes)&&eq(s.expectedModes,modes)&&eq(a.observedSortedRows,sorted)&&eq(s.expectedSortedRows,sorted)&&eq(a.observedSearchRows,searches)&&eq(s.expectedSearchRows,searches),"independent sort and search model");
 req(s.minimumSortComparatorCallsPerCase===1&&s.minimumSearchComparatorCallsPerCase===items,"reference comparator lower bounds");
 for(const [rows,minimum] of [[a.sortComparatorCalls,1],[a.searchComparatorCalls,items]])req(rows.length===roles&&rows.every(row=>row.length===phases&&row.every(v=>Number.isInteger(v)&&v>=minimum)),"observed comparator calls");
 const c={Creates:roles-1,Joins:roles-1,Sorts:cases,Searches:cases*items,SortChecks:cases*items,SearchChecks:cases*items,PreservationChecks:cases*items,Waits:cases*3,SerialReturns:phases*3,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_context_sort_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostContextSortExecuted===false,"host and reference scope");
 for(const k of ["hostContextSortVerified","ownedComparatorContextsVerified","exactSortOrdersVerified","presentKeySearchVerified","recordPayloadPreserved","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidContextSortExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","duplicateKeysTested","absentKeysTested","sortStabilityVerified","simultaneousComparatorExecutionVerified","invalidArgumentsTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted","cleanupError"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_context_sort/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-context-sort.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===301,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,sorts:record.aggregate.sorts,searches:record.aggregate.searches,hostContextSortVerified:true,androidContextSortExecuted:false}));
