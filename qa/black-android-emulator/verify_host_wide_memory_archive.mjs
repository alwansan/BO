import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48537275838.json"));
const expected={
  "run": 48537275838,
  "job": 149119819273,
  "sourceRevision": "1cc5c530252b61798dfdca9ae1f46feb274e471f",
  "workflowConclusion": "success",
  "regressionRun": 48537275776,
  "regressionJob": 149119820850,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48535707921,
    "archiveOnly": true,
    "negativeControlsRejected": 587,
    "calls": 108,
    "fieldChecks": 216,
    "divisionIdentityChecks": 108,
    "hostSignedDivisionVerified": true,
    "androidSignedDivisionExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostWideMemoryExecuted": false,
    "expectedFixtureRows": [
      [
        [
          0,
          1
        ],
        [
          1,
          0
        ]
      ],
      [
        [
          1,
          0
        ],
        [
          0,
          1
        ]
      ],
      [
        [
          0,
          1
        ],
        [
          1,
          0
        ]
      ]
    ],
    "expectedCopyRows": [
      [
        [
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ],
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ]
        ],
        [
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ],
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ]
        ]
      ],
      [
        [
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ],
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ]
        ],
        [
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ],
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ]
        ]
      ],
      [
        [
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ],
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ]
        ],
        [
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ],
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ]
        ]
      ]
    ],
    "expectedOffsetRows": [
      [
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ],
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ]
      ],
      [
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ],
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ]
      ],
      [
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ],
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ]
      ]
    ],
    "expectedSignRows": [
      [
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ],
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ],
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ],
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ]
      ]
    ],
    "expectedCopies": 12,
    "expectedSearches": 48,
    "expectedCompares": 48,
    "expectedFieldChecks": 72,
    "expectedReturnChecks": 12,
    "expectedOffsetChecks": 48,
    "expectedSignChecks": 48,
    "expectedGuardChecks": 12,
    "expectedInputChecks": 12,
    "expectedPeerChecks": 12,
    "expectedWaits": 12,
    "expectedSerialReturns": 4,
    "expectedIdentities": 2,
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_wide_memory",
    "run": "48537275838",
    "sourceRevision": "1cc5c530252b61798dfdca9ae1f46feb274e471f",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedFixtureRows": [
      [
        [
          0,
          1
        ],
        [
          1,
          0
        ]
      ],
      [
        [
          1,
          0
        ],
        [
          0,
          1
        ]
      ],
      [
        [
          0,
          1
        ],
        [
          1,
          0
        ]
      ]
    ],
    "observedCopyRows": [
      [
        [
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ],
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ]
        ],
        [
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ],
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ]
        ]
      ],
      [
        [
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ],
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ]
        ],
        [
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ],
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ]
        ]
      ],
      [
        [
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ],
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ]
        ],
        [
          [
            578,
            0,
            66,
            8364,
            578,
            2048
          ],
          [
            321,
            0,
            65,
            128578,
            321,
            1024
          ]
        ]
      ]
    ],
    "observedOffsetRows": [
      [
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ],
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ]
      ],
      [
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ],
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ]
      ],
      [
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ],
        [
          [
            0,
            4,
            1,
            -1
          ],
          [
            0,
            4,
            1,
            -1
          ]
        ]
      ]
    ],
    "observedSignRows": [
      [
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ],
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ],
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ]
      ],
      [
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ],
        [
          [
            0,
            0,
            -1,
            1
          ],
          [
            0,
            0,
            -1,
            1
          ]
        ]
      ]
    ],
    "copies": 12,
    "searches": 48,
    "compares": 48,
    "fieldChecks": 72,
    "returnChecks": 12,
    "offsetChecks": 48,
    "signChecks": 48,
    "guardChecks": 12,
    "inputChecks": 12,
    "peerChecks": 12,
    "waits": 12,
    "serialReturns": 4,
    "identities": 2,
    "creates": 2,
    "joins": 2,
    "barrierDestroys": 1,
    "hostWideMemoryVerified": true,
    "embeddedZeroVerified": true,
    "wideValuesVerified": true,
    "sameLowByteDistinctVerified": true,
    "boundedSearchVerified": true,
    "numericWideOrderVerified": true,
    "guardedInputsPreserved": true,
    "ownedPeerPreserved": true,
    "allWorkersRetired": true,
    "cleanupError": false,
    "androidWideMemoryExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "invalidPointersTested": false,
    "overlappingCopyTested": false,
    "localeMutationTested": false,
    "sharedMutationTested": false,
    "performanceMeasured": false,
    "deniedOperationsTested": false,
    "rawThreadIdsRetained": false,
    "rawMemoryAddressesRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_wide_memory_oracle_pass"
  },
  "artifact": {
    "id": 16402180550,
    "name": "black-host-wide-memory-aggregate",
    "sizeBytes": 954,
    "digest": "sha256:70df161e51cd88c043985c9f5afa945134a61419af5305675d13f205a043ef76",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "001a5e58822ea07f43da06200d57f66157673c02",
    "workflow": "bbaeeed48350d813ddc34c0dabdfc9955145d08e"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function model(r){
 const a=r.aggregate,s=r.selfTest,inputs=[[321,0,65,128578,321,1024],[578,0,66,8364,578,2048]];
 function compare(x,y,n){for(let k=0;k<n;k++)if(x[k]!==y[k])return Math.sign(x[k]-y[k]);return 0;}
 const rows=Array.from({length:3},(_,i)=>Array.from({length:2},(_,g)=>Array.from({length:2},(_,b)=>{
  const f=(i+g+b)%2,v=inputs[f],copy=v.slice(),alt=v.slice();alt[2]=v[0];
  const queries=[[0,v[0]],[1,v[0]],[0,0],[0,v[0]+512]];
  const offsets=queries.map(([start,needle])=>{const k=v.slice(start).indexOf(needle);return k<0?-1:k+start;});
  return {Fixture:f,Copy:copy,Offset:offsets,Sign:[compare(copy,v,6),compare(copy,alt,2),compare(copy,alt,6),compare(alt,copy,6)]};
 })));
 for(const k of ["Fixture","Copy","Offset","Sign"]){const v=rows.map(i=>i.map(g=>g.map(b=>b[k])));req(eq(a["observed"+k+"Rows"],v)&&eq(s["expected"+k+"Rows"],v),"independent "+k);}
 const contexts=3*2*2;
 const counts={Creates:2,Joins:2,Copies:contexts,Searches:contexts*4,Compares:contexts*4,FieldChecks:contexts*6,ReturnChecks:contexts,OffsetChecks:contexts*4,SignChecks:contexts*4,GuardChecks:contexts,InputChecks:contexts,PeerChecks:contexts,Waits:12,SerialReturns:4,Identities:2,BarrierDestroys:1};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&r.priorArchiveVerification.negativeControlsRejected===587&&r.priorArchiveVerification.androidSignedDivisionExecuted===false,"regression provenance");
 req(a.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_wide_memory_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostWideMemoryExecuted===false,"host scope");
 for(const k of ["hostWideMemoryVerified","embeddedZeroVerified","wideValuesVerified","sameLowByteDistinctVerified","boundedSearchVerified","numericWideOrderVerified","guardedInputsPreserved","ownedPeerPreserved","allWorkersRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidWideMemoryExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","invalidPointersTested","overlappingCopyTested","localeMutationTested","sharedMutationTested","performanceMeasured","deniedOperationsTested","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
 req(r.artifact.metadataAndUploadLogAgree===true&&r.artifact.independentlyDownloadedAndHashed===false,"artifact scope");
}
function verify(r){req(eq(r,expected),"exact observed wide memory archive");model(r);}
verify(record);
const bytes=read("./host_wide_memory/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-wide-memory.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;}
walk(record);req(negatives===456,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,copies:record.aggregate.copies,searches:record.aggregate.searches,compares:record.aggregate.compares,fieldChecks:record.aggregate.fieldChecks,hostWideMemoryVerified:true,androidWideMemoryExecuted:false}));
