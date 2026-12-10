import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48498776875.json"));
const expected={
  "run": 48498776875,
  "job": 148987578309,
  "sourceRevision": "c6504017655dcc8345fb5d116de1b211e765b014",
  "workflowConclusion": "success",
  "regressionRun": 48498776702,
  "regressionJob": 148987577438,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48497352400,
    "archiveOnly": true,
    "negativeControlsRejected": 301,
    "sorts": 9,
    "searches": 45,
    "hostContextSortVerified": true,
    "androidContextSortExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostHashTableExecuted": false,
    "expectedValueRows": [
      [
        [
          [
            101,
            102,
            103,
            104
          ],
          [
            111,
            112,
            113,
            114
          ]
        ],
        [
          [
            121,
            122,
            123,
            124
          ],
          [
            131,
            132,
            133,
            134
          ]
        ]
      ],
      [
        [
          [
            201,
            202,
            203,
            204
          ],
          [
            211,
            212,
            213,
            214
          ]
        ],
        [
          [
            221,
            222,
            223,
            224
          ],
          [
            231,
            232,
            233,
            234
          ]
        ]
      ],
      [
        [
          [
            301,
            302,
            303,
            304
          ],
          [
            311,
            312,
            313,
            314
          ]
        ],
        [
          [
            321,
            322,
            323,
            324
          ],
          [
            331,
            332,
            333,
            334
          ]
        ]
      ]
    ],
    "expectedDuplicateRows": [
      [
        [
          101,
          112
        ],
        [
          122,
          133
        ]
      ],
      [
        [
          202,
          213
        ],
        [
          223,
          234
        ]
      ],
      [
        [
          303,
          314
        ],
        [
          324,
          331
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedTables": 12,
    "expectedEnters": 48,
    "expectedEnterChecks": 48,
    "expectedFinds": 48,
    "expectedFindChecks": 48,
    "expectedDuplicates": 12,
    "expectedDuplicateChecks": 12,
    "expectedDestroys": 12,
    "expectedWaits": 18,
    "expectedSerialReturns": 6,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_hash_table",
    "run": "48498776875",
    "sourceRevision": "c6504017655dcc8345fb5d116de1b211e765b014",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedValueRows": [
      [
        [
          [
            101,
            102,
            103,
            104
          ],
          [
            111,
            112,
            113,
            114
          ]
        ],
        [
          [
            121,
            122,
            123,
            124
          ],
          [
            131,
            132,
            133,
            134
          ]
        ]
      ],
      [
        [
          [
            201,
            202,
            203,
            204
          ],
          [
            211,
            212,
            213,
            214
          ]
        ],
        [
          [
            221,
            222,
            223,
            224
          ],
          [
            231,
            232,
            233,
            234
          ]
        ]
      ],
      [
        [
          [
            301,
            302,
            303,
            304
          ],
          [
            311,
            312,
            313,
            314
          ]
        ],
        [
          [
            321,
            322,
            323,
            324
          ],
          [
            331,
            332,
            333,
            334
          ]
        ]
      ]
    ],
    "observedDuplicateRows": [
      [
        [
          101,
          112
        ],
        [
          122,
          133
        ]
      ],
      [
        [
          202,
          213
        ],
        [
          223,
          234
        ]
      ],
      [
        [
          303,
          314
        ],
        [
          324,
          331
        ]
      ]
    ],
    "creates": 2,
    "joins": 2,
    "tables": 12,
    "enters": 48,
    "enterChecks": 48,
    "finds": 48,
    "findChecks": 48,
    "duplicates": 12,
    "duplicateChecks": 12,
    "destroys": 12,
    "waits": 18,
    "serialReturns": 6,
    "identities": 2,
    "barrierDestroys": 1,
    "hostHashTableVerified": true,
    "ownedTableIsolationVerified": true,
    "presentKeyLookupVerified": true,
    "equalStringDifferentStorageVerified": true,
    "duplicateEnterPreservesDataVerified": true,
    "allOwnedTablesDestroyed": true,
    "cleanupError": false,
    "androidHashTableExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "absentKeysTested": false,
    "tableExhaustionTested": false,
    "collisionBehaviorVerified": false,
    "allocationReclamationMeasured": false,
    "sharedTableMutationTested": false,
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
    "outcome": "host_hash_table_oracle_pass"
  },
  "artifact": {
    "id": 16379710496,
    "name": "black-host-hash-table-aggregate",
    "sizeBytes": 976,
    "digest": "sha256:106518c0a712d2636cb3cd3fa0a4507c90ffc57be0fc164e07120e7317ae7e1e",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "288b08f456699135a62675ea2c41f4ae970a1640",
    "workflow": "a60ef9fe16fd13b80d8a798286b8ac56ef42a370"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed reentrant hash archive");
 const a=r.aggregate,s=r.selfTest,roles=3,phases=2,tables=2,keys=4,cases=roles*phases*tables;
 const values=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>Array.from({length:tables},(_,t)=>Array.from({length:keys},(_,k)=>100*(i+1)+20*g+10*t+k+1))));
 const duplicates=values.map((row,i)=>row.map((phase,g)=>phase.map((table,t)=>table[(i+g+t)%keys])));
 req(eq(a.observedValueRows,values)&&eq(s.expectedValueRows,values)&&eq(a.observedDuplicateRows,duplicates)&&eq(s.expectedDuplicateRows,duplicates),"independent table and duplicate preservation model");
 const c={Creates:roles-1,Joins:roles-1,Tables:cases,Enters:cases*keys,EnterChecks:cases*keys,Finds:cases*keys,FindChecks:cases*keys,Duplicates:cases,DuplicateChecks:cases,Destroys:cases,Waits:roles*phases*3,SerialReturns:phases*3,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_hash_table_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostHashTableExecuted===false,"host and reference scope");
 for(const k of ["hostHashTableVerified","ownedTableIsolationVerified","presentKeyLookupVerified","equalStringDifferentStorageVerified","duplicateEnterPreservesDataVerified","allOwnedTablesDestroyed"])req(a[k]===true,"verified "+k);
 for(const k of ["androidHashTableExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","absentKeysTested","tableExhaustionTested","collisionBehaviorVerified","allocationReclamationMeasured","sharedTableMutationTested","invalidArgumentsTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted","cleanupError"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_hash_table/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-hash-table.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===210,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,tables:record.aggregate.tables,finds:record.aggregate.finds,hostHashTableVerified:true,androidHashTableExecuted:false}));
