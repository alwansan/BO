import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48504993639.json"));
const expected={
  "run": 48504993639,
  "job": 149008516360,
  "sourceRevision": "c9be6aae069d4dbe127489a3e45fe0dd97754502",
  "workflowConclusion": "success",
  "regressionRun": 48504993632,
  "regressionJob": 149008519901,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48503571323,
    "archiveOnly": true,
    "negativeControlsRejected": 570,
    "executions": 24,
    "spanChecks": 120,
    "hostRegexVerified": true,
    "androidRegexExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostPatternMatchExecuted": false,
    "expectedOrderRows": [
      [
        [
          [
            0,
            1,
            2,
            3,
            4,
            5
          ],
          [
            0,
            5,
            4,
            3,
            2,
            1
          ]
        ],
        [
          [
            2,
            3,
            4,
            5,
            0,
            1
          ],
          [
            2,
            1,
            0,
            5,
            4,
            3
          ]
        ]
      ],
      [
        [
          [
            1,
            2,
            3,
            4,
            5,
            0
          ],
          [
            1,
            0,
            5,
            4,
            3,
            2
          ]
        ],
        [
          [
            3,
            4,
            5,
            0,
            1,
            2
          ],
          [
            3,
            2,
            1,
            0,
            5,
            4
          ]
        ]
      ],
      [
        [
          [
            2,
            3,
            4,
            5,
            0,
            1
          ],
          [
            2,
            1,
            0,
            5,
            4,
            3
          ]
        ],
        [
          [
            4,
            5,
            0,
            1,
            2,
            3
          ],
          [
            4,
            3,
            2,
            1,
            0,
            5
          ]
        ]
      ]
    ],
    "expectedResultRows": [
      [
        [
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            1,
            0,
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
            0,
            0,
            0
          ],
          [
            1,
            1,
            1,
            0,
            1,
            1
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            1,
            1,
            0,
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
            0,
            0,
            0
          ],
          [
            1,
            1,
            1,
            1,
            0,
            1
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            1,
            1,
            1,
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
            0,
            0,
            0
          ],
          [
            1,
            1,
            1,
            1,
            1,
            0
          ]
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedCalls": 72,
    "expectedMatches": 42,
    "expectedNonmatches": 30,
    "expectedInputChecks": 72,
    "expectedPreservationChecks": 72,
    "expectedWaits": 24,
    "expectedSerialReturns": 8,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_pattern_match",
    "run": "48504993639",
    "sourceRevision": "c9be6aae069d4dbe127489a3e45fe0dd97754502",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedOrderRows": [
      [
        [
          [
            0,
            1,
            2,
            3,
            4,
            5
          ],
          [
            0,
            5,
            4,
            3,
            2,
            1
          ]
        ],
        [
          [
            2,
            3,
            4,
            5,
            0,
            1
          ],
          [
            2,
            1,
            0,
            5,
            4,
            3
          ]
        ]
      ],
      [
        [
          [
            1,
            2,
            3,
            4,
            5,
            0
          ],
          [
            1,
            0,
            5,
            4,
            3,
            2
          ]
        ],
        [
          [
            3,
            4,
            5,
            0,
            1,
            2
          ],
          [
            3,
            2,
            1,
            0,
            5,
            4
          ]
        ]
      ],
      [
        [
          [
            2,
            3,
            4,
            5,
            0,
            1
          ],
          [
            2,
            1,
            0,
            5,
            4,
            3
          ]
        ],
        [
          [
            4,
            5,
            0,
            1,
            2,
            3
          ],
          [
            4,
            3,
            2,
            1,
            0,
            5
          ]
        ]
      ]
    ],
    "observedResultRows": [
      [
        [
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            1,
            0,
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
            0,
            0,
            0
          ],
          [
            1,
            1,
            1,
            0,
            1,
            1
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            1,
            1,
            0,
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
            0,
            0,
            0
          ],
          [
            1,
            1,
            1,
            1,
            0,
            1
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            0,
            0,
            0,
            0
          ],
          [
            1,
            1,
            1,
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
            0,
            0,
            0
          ],
          [
            1,
            1,
            1,
            1,
            1,
            0
          ]
        ]
      ]
    ],
    "creates": 2,
    "joins": 2,
    "calls": 72,
    "matches": 42,
    "nonmatches": 30,
    "inputChecks": 72,
    "preservationChecks": 72,
    "waits": 24,
    "serialReturns": 8,
    "identities": 2,
    "barrierDestroys": 1,
    "hostPatternMatchVerified": true,
    "pathnameFlagVerified": true,
    "periodFlagVerified": true,
    "noescapeFlagVerified": true,
    "explicitLeadingPeriodVerified": true,
    "normalNonmatchesVerified": true,
    "ownedInputsPreserved": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidPatternMatchExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "filesystemLookupUsed": false,
    "globExpansionUsed": false,
    "invalidPatternTested": false,
    "globalLocaleMutationUsed": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawMemoryAddressesRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_pattern_match_oracle_pass"
  },
  "artifact": {
    "id": 16381514476,
    "name": "black-host-pattern-match-aggregate",
    "sizeBytes": 901,
    "digest": "sha256:62307cfa84cce65339ea40bb84b89178327f62c59c8bfef563cd122d75c1f71e",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "dd3f1b724bfe95750b7a851ffffc5eac6b25fa44",
    "workflow": "7029b660d3fff37be71a5d0e48608656fc2eb3f2"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed pattern matching archive");
 const a=r.aggregate,s=r.selfTest,roles=3,phases=2,passes=2,cases=6;
 const orders=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>Array.from({length:passes},(_,p)=>Array.from({length:cases},(_,j)=>(i+2*g+p+(p===0?j:cases-1-j))%cases))));
 // Pass 0 allows all six fixtures. Pass 1 excludes five and allows explicit leading period.
 const rows=orders.map(r=>r.map(g=>g.map((order,p)=>order.map(k=>p===1&&k!==5?1:0))));
 req(eq(a.observedOrderRows,orders)&&eq(s.expectedOrderRows,orders)&&eq(a.observedResultRows,rows)&&eq(s.expectedResultRows,rows),"independent flag and rotation model");
 const values=rows.flat(3),matches=values.filter(x=>x===0).length;
 const c={Creates:roles-1,Joins:roles-1,Calls:values.length,Matches:matches,Nonmatches:values.length-matches,InputChecks:values.length,PreservationChecks:values.length,Waits:roles*phases*passes*2,SerialReturns:phases*passes*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_pattern_match_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostPatternMatchExecuted===false,"host and reference scope");
 for(const k of ["hostPatternMatchVerified","pathnameFlagVerified","periodFlagVerified","noescapeFlagVerified","explicitLeadingPeriodVerified","normalNonmatchesVerified","ownedInputsPreserved","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidPatternMatchExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","filesystemLookupUsed","globExpansionUsed","invalidPatternTested","globalLocaleMutationUsed","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_pattern_match/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pattern-match.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===372,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,calls:record.aggregate.calls,matches:record.aggregate.matches,nonmatches:record.aggregate.nonmatches,hostPatternMatchVerified:true,androidPatternMatchExecuted:false}));
