import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48528764783.json"));
const expected={
  "run": 48528764783,
  "job": 149090368543,
  "sourceRevision": "e84f0ac5d3fc5da0fb590a9686bbebb20c4b40f7",
  "workflowConclusion": "success",
  "regressionRun": 48528764561,
  "regressionJob": 149090368386,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48527154970,
    "archiveOnly": true,
    "negativeControlsRejected": 62,
    "stage": "compile",
    "exitCode": 1,
    "artifactCount": 0,
    "hostLinkedListExecuted": false,
    "hostLinkedListVerified": false,
    "androidLinkedListExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostDelimitedReadExecuted": false,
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
    "expectedLengthRows": [
      [
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ],
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ]
      ],
      [
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ],
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ]
      ],
      [
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ],
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ]
      ]
    ],
    "expectedPositionRows": [
      [
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ],
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ]
      ],
      [
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ],
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ]
      ],
      [
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ],
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ]
      ]
    ],
    "expectedByteRows": [
      [
        [
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ],
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ]
        ],
        [
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ],
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ]
        ]
      ],
      [
        [
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ],
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ]
        ],
        [
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ],
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ]
        ]
      ],
      [
        [
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ],
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ]
        ],
        [
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ],
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ]
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedOpens": 12,
    "expectedCloses": 12,
    "expectedAllocates": 12,
    "expectedFrees": 12,
    "expectedCalls": 48,
    "expectedRecords": 36,
    "expectedEofs": 12,
    "expectedByteChecks": 168,
    "expectedLengthChecks": 48,
    "expectedTerminatorChecks": 36,
    "expectedCapacityChecks": 36,
    "expectedGrowthChecks": 12,
    "expectedPositionChecks": 48,
    "expectedInputChecks": 48,
    "expectedPeerChecks": 48,
    "expectedWaits": 12,
    "expectedSerialReturns": 4,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_delimited_read",
    "run": "48528764783",
    "sourceRevision": "e84f0ac5d3fc5da0fb590a9686bbebb20c4b40f7",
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
    "observedLengthRows": [
      [
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ],
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ]
      ],
      [
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ],
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ]
      ],
      [
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ],
        [
          [
            9,
            1,
            4,
            -1
          ],
          [
            9,
            1,
            4,
            -1
          ]
        ]
      ]
    ],
    "observedPositionRows": [
      [
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ],
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ]
      ],
      [
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ],
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ]
      ],
      [
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ],
        [
          [
            9,
            10,
            14,
            14
          ],
          [
            9,
            10,
            14,
            14
          ]
        ]
      ]
    ],
    "observedByteRows": [
      [
        [
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ],
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ]
        ],
        [
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ],
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ]
        ]
      ],
      [
        [
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ],
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ]
        ],
        [
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ],
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ]
        ]
      ],
      [
        [
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ],
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ]
        ],
        [
          [
            [
              113,
              114,
              0,
              115,
              116,
              117,
              118,
              119,
              124
            ],
            [
              124
            ],
            [
              0,
              122,
              49,
              50
            ]
          ],
          [
            [
              65,
              0,
              66,
              67,
              68,
              69,
              70,
              71,
              10
            ],
            [
              10
            ],
            [
              84,
              0,
              88,
              89
            ]
          ]
        ]
      ]
    ],
    "creates": 2,
    "joins": 2,
    "opens": 12,
    "closes": 12,
    "allocates": 12,
    "frees": 12,
    "calls": 48,
    "records": 36,
    "eofs": 12,
    "byteChecks": 168,
    "lengthChecks": 48,
    "terminatorChecks": 36,
    "capacityChecks": 36,
    "growthChecks": 12,
    "positionChecks": 48,
    "inputChecks": 48,
    "peerChecks": 48,
    "waits": 12,
    "serialReturns": 4,
    "identities": 2,
    "barrierDestroys": 1,
    "hostDelimitedReadVerified": true,
    "delimiterIncludedVerified": true,
    "embeddedZeroVerified": true,
    "delimiterOnlyRecordVerified": true,
    "finalUnterminatedRecordVerified": true,
    "ordinaryEofVerified": true,
    "capacityGrowthVerified": true,
    "ownedInputsPreserved": true,
    "ownedPeerPositionVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidDelimitedReadExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "allocationFailureTested": false,
    "invalidPointerTested": false,
    "fileBackedStreamTested": false,
    "sharedStreamMutationTested": false,
    "postEofBufferContentsAsserted": false,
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
    "outcome": "host_delimited_read_oracle_pass"
  },
  "artifact": {
    "id": 16395483405,
    "name": "black-host-delimited-read-aggregate",
    "sizeBytes": 1061,
    "digest": "sha256:9980a2e31521c134ef305cb241182e4b0f2db283c35d668d2d67d0ac97f8b792",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "f121c4438db716cd7c003700cffb6de390909dcf",
    "workflow": "acce829760ca10dd05386772b2c77e3ddf97a25b"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};

const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function model(r){
 const a=r.aggregate,s=r.selfTest;
 const inputs=[[65,0,66,67,68,69,70,71,10,10,84,0,88,89],[113,114,0,115,116,117,118,119,124,124,0,122,49,50]],delims=[10,124];
 const rows=Array.from({length:3},(_,i)=>Array.from({length:2},(_,g)=>Array.from({length:2},(_,b)=>{
  const f=(i+g+b)%2, bytes=[], lengths=[], positions=[];let part=[];
  for(let j=0;j<inputs[f].length;j++){const v=inputs[f][j];part.push(v);if(v===delims[f]||j===inputs[f].length-1){bytes.push(part);lengths.push(part.length);positions.push(j+1);part=[];}}
  lengths.push(-1);positions.push(inputs[f].length);return {Fixture:f,Length:lengths,Position:positions,Byte:bytes};
 })));
 for(const k of ["Fixture","Length","Position","Byte"]){const v=rows.map(i=>i.map(g=>g.map(b=>b[k])));req(eq(a["observed"+k+"Rows"],v)&&eq(s["expected"+k+"Rows"],v),"independent "+k);}
 const streams=3*2*2,records=streams*3,calls=streams*4;
 const counts={Creates:2,Joins:2,Opens:streams,Closes:streams,Allocates:streams,Frees:streams,Calls:calls,Records:records,Eofs:streams,ByteChecks:streams*14,LengthChecks:calls,TerminatorChecks:records,CapacityChecks:records,GrowthChecks:streams,PositionChecks:calls,InputChecks:calls,PeerChecks:calls,Waits:3*2*2,SerialReturns:2*2,Identities:2,BarrierDestroys:1};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&r.priorArchiveVerification.negativeControlsRejected===62&&r.priorArchiveVerification.hostLinkedListExecuted===false,"regression provenance");
 req(a.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_delimited_read_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostDelimitedReadExecuted===false,"host scope");
 for(const k of ["hostDelimitedReadVerified","delimiterIncludedVerified","embeddedZeroVerified","delimiterOnlyRecordVerified","finalUnterminatedRecordVerified","ordinaryEofVerified","capacityGrowthVerified","ownedInputsPreserved","ownedPeerPositionVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidDelimitedReadExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","allocationFailureTested","invalidPointerTested","fileBackedStreamTested","sharedStreamMutationTested","postEofBufferContentsAsserted","performanceMeasured","deniedOperationsTested","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
 req(r.artifact.metadataAndUploadLogAgree===true&&r.artifact.independentlyDownloadedAndHashed===false,"artifact scope");
}

function verify(r){req(eq(r,expected),"exact observed delimited reading archive");model(r);}
verify(record);
const bytes=read("./host_delimited_read/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-delimited-read.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;}
walk(record);req(negatives===661,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,calls:record.aggregate.calls,records:record.aggregate.records,byteChecks:record.aggregate.byteChecks,hostDelimitedReadVerified:true,androidDelimitedReadExecuted:false}));
