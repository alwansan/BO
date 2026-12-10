import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48540599090.json"));
const expected={
  "run": 48540599090,
  "job": 149131409694,
  "sourceRevision": "d75861dd471f271203f0c8cc0b06706153cb5516",
  "workflowConclusion": "success",
  "regressionRun": 48540598869,
  "regressionJob": 149131409022,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48539060204,
    "archiveOnly": true,
    "negativeControlsRejected": 1746,
    "copies": 36,
    "bounded": 36,
    "offsetChecks": 72,
    "fieldChecks": 720,
    "hostStringCopyEndVerified": true,
    "androidStringCopyEndExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostDelimitedCopyExecuted": false,
    "expectedFixtureRows": [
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
          1,
          2,
          3,
          4,
          5,
          0
        ]
      ],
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
          2,
          3,
          4,
          5,
          0,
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
          3,
          4,
          5,
          0,
          1,
          2
        ]
      ]
    ],
    "expectedOffsetRows": [
      [
        [
          2,
          1,
          4,
          -1,
          -1,
          -1
        ],
        [
          1,
          4,
          -1,
          -1,
          -1,
          2
        ]
      ],
      [
        [
          1,
          4,
          -1,
          -1,
          -1,
          2
        ],
        [
          4,
          -1,
          -1,
          -1,
          2,
          1
        ]
      ],
      [
        [
          4,
          -1,
          -1,
          -1,
          2,
          1
        ],
        [
          -1,
          -1,
          -1,
          2,
          1,
          4
        ]
      ]
    ],
    "expectedByteRows": [
      [
        [
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ]
        ],
        [
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ],
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ]
        ]
      ],
      [
        [
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ],
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ]
        ],
        [
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ],
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ]
        ]
      ],
      [
        [
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ],
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ]
        ],
        [
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ],
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ]
        ]
      ]
    ],
    "expectedCalls": 36,
    "expectedFound": 18,
    "expectedAbsent": 18,
    "expectedOffsetChecks": 36,
    "expectedFieldChecks": 288,
    "expectedInputChecks": 36,
    "expectedPeerChecks": 36,
    "expectedWaits": 12,
    "expectedSerialReturns": 4,
    "expectedIdentities": 2,
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_delimited_copy",
    "run": "48540599090",
    "sourceRevision": "d75861dd471f271203f0c8cc0b06706153cb5516",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedFixtureRows": [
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
          1,
          2,
          3,
          4,
          5,
          0
        ]
      ],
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
          2,
          3,
          4,
          5,
          0,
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
          3,
          4,
          5,
          0,
          1,
          2
        ]
      ]
    ],
    "observedOffsetRows": [
      [
        [
          2,
          1,
          4,
          -1,
          -1,
          -1
        ],
        [
          1,
          4,
          -1,
          -1,
          -1,
          2
        ]
      ],
      [
        [
          1,
          4,
          -1,
          -1,
          -1,
          2
        ],
        [
          4,
          -1,
          -1,
          -1,
          2,
          1
        ]
      ],
      [
        [
          4,
          -1,
          -1,
          -1,
          2,
          1
        ],
        [
          -1,
          -1,
          -1,
          2,
          1,
          4
        ]
      ]
    ],
    "observedByteRows": [
      [
        [
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ]
        ],
        [
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ],
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ]
        ]
      ],
      [
        [
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ],
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ]
        ],
        [
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ],
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ]
        ]
      ],
      [
        [
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ],
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ]
        ],
        [
          [
            119,
            65,
            0,
            66,
            67,
            85,
            85,
            119
          ],
          [
            119,
            85,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            67,
            68,
            255,
            119
          ],
          [
            119,
            65,
            124,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            0,
            85,
            85,
            85,
            85,
            85,
            119
          ],
          [
            119,
            65,
            0,
            66,
            255,
            85,
            85,
            119
          ]
        ]
      ]
    ],
    "calls": 36,
    "found": 18,
    "absent": 18,
    "offsetChecks": 36,
    "fieldChecks": 288,
    "inputChecks": 36,
    "peerChecks": 36,
    "waits": 12,
    "serialReturns": 4,
    "identities": 2,
    "creates": 2,
    "joins": 2,
    "barrierDestroys": 1,
    "hostDelimitedCopyVerified": true,
    "firstMatchStopVerified": true,
    "unsignedNeedleConversionVerified": true,
    "embeddedZeroVerified": true,
    "boundEdgeVerified": true,
    "zeroBoundVerified": true,
    "absentMatchVerified": true,
    "guardedTailVerified": true,
    "ownedInputsPreserved": true,
    "ownedPeerPreserved": true,
    "allWorkersRetired": true,
    "cleanupError": false,
    "androidDelimitedCopyExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "invalidPointersTested": false,
    "overlappingCopyTested": false,
    "insufficientDestinationTested": false,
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
    "outcome": "host_delimited_copy_oracle_pass"
  },
  "artifact": {
    "id": 16401574547,
    "name": "black-host-delimited-copy-aggregate",
    "sizeBytes": 991,
    "digest": "sha256:66c032eb249d8e7110d059e18ce2698fb68be3e0620770ccd0b4297ae9141a04",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "950aabc419abeb3216ee3c1cb639aaab4bed2ab0",
    "workflow": "6aa12ad8ca91aa1588708cc72b09123b9985655f"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function model(r){
 const a=r.aggregate,s=r.selfTest,fixtures=[[[65,124,66,124,0,255],380,6],[[0,65,0,255,124,66],0,6],[[65,0,66,255,67,68],255,4],[[65,0,66,67,124,68],124,4],[[124,0,65,66,67,255],124,0],[[65,0,66,67,68,255],124,6]];
 const rows=Array.from({length:3},(_,i)=>Array.from({length:2},(_,g)=>Array.from({length:6},(_,k)=>{
  const f=(i+g+k)%6,[src,needle,bound]=fixtures[f],v=src.slice(0,bound),hit=v.indexOf(needle&255),copied=hit<0?bound:hit+1;
  return {Fixture:f,Offset:hit<0?-1:copied,Byte:[119,...src.slice(0,copied),...Array(6-copied).fill(85),119]};
 })));
 for(const k of ["Fixture","Offset","Byte"]){const v=rows.map(i=>i.map(g=>g.map(b=>b[k])));req(eq(a["observed"+k+"Rows"],v)&&eq(s["expected"+k+"Rows"],v),"independent "+k);}
 const cases=3*2*6;
 const counts={Creates:2,Joins:2,Calls:cases,Found:cases/2,Absent:cases/2,OffsetChecks:cases,FieldChecks:cases*8,InputChecks:cases,PeerChecks:cases,Waits:12,SerialReturns:4,Identities:2,BarrierDestroys:1};
 for(const [k,v] of Object.entries(counts))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&r.priorArchiveVerification.negativeControlsRejected===1746&&r.priorArchiveVerification.androidStringCopyEndExecuted===false,"regression provenance");
 req(a.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_delimited_copy_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostDelimitedCopyExecuted===false,"host scope");
 for(const k of ["hostDelimitedCopyVerified","firstMatchStopVerified","unsignedNeedleConversionVerified","embeddedZeroVerified","boundEdgeVerified","zeroBoundVerified","absentMatchVerified","guardedTailVerified","ownedInputsPreserved","ownedPeerPreserved","allWorkersRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidDelimitedCopyExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","invalidPointersTested","overlappingCopyTested","insufficientDestinationTested","sharedMutationTested","performanceMeasured","deniedOperationsTested","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
 req(r.artifact.metadataAndUploadLogAgree===true&&r.artifact.independentlyDownloadedAndHashed===false,"artifact scope");
}
function verify(r){req(eq(r,expected),"exact observed delimited copy archive");model(r);}
verify(record);
const bytes=read("./host_delimited_copy/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-delimited-copy.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;}
walk(record);req(negatives===813,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,calls:record.aggregate.calls,found:record.aggregate.found,absent:record.aggregate.absent,fieldChecks:record.aggregate.fieldChecks,hostDelimitedCopyVerified:true,androidDelimitedCopyExecuted:false}));
