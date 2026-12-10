import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48509886278.json"));
const expected={
  "run": 48509886278,
  "job": 149025158068,
  "sourceRevision": "624592edbefbfc4efd76d532118bc14ead22b605",
  "workflowConclusion": "success",
  "regressionRun": 48509886118,
  "regressionJob": 149025157783,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48504993639,
    "archiveOnly": true,
    "negativeControlsRejected": 372,
    "calls": 72,
    "matches": 42,
    "nonmatches": 30,
    "hostPatternMatchVerified": true,
    "androidPatternMatchExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostIconvExecuted": false,
    "expectedFixtureRows": [
      [
        0,
        1
      ],
      [
        1,
        2
      ],
      [
        2,
        0
      ]
    ],
    "expectedOutputRows": [
      [
        [
          [
            65,
            0,
            162,
            0,
            172,
            32,
            61,
            216,
            66,
            222
          ],
          [
            65,
            194,
            162,
            226,
            130,
            172,
            240,
            159,
            153,
            130
          ]
        ],
        [
          [
            122,
            0,
            233,
            0,
            45,
            78,
            61,
            216,
            128,
            222
          ],
          [
            122,
            195,
            169,
            228,
            184,
            173,
            240,
            159,
            154,
            128
          ]
        ]
      ],
      [
        [
          [
            122,
            0,
            233,
            0,
            45,
            78,
            61,
            216,
            128,
            222
          ],
          [
            122,
            195,
            169,
            228,
            184,
            173,
            240,
            159,
            154,
            128
          ]
        ],
        [
          [
            81,
            0,
            169,
            3,
            21,
            9,
            52,
            216,
            30,
            221
          ],
          [
            81,
            206,
            169,
            224,
            164,
            149,
            240,
            157,
            132,
            158
          ]
        ]
      ],
      [
        [
          [
            81,
            0,
            169,
            3,
            21,
            9,
            52,
            216,
            30,
            221
          ],
          [
            81,
            206,
            169,
            224,
            164,
            149,
            240,
            157,
            132,
            158
          ]
        ],
        [
          [
            65,
            0,
            162,
            0,
            172,
            32,
            61,
            216,
            66,
            222
          ],
          [
            65,
            194,
            162,
            226,
            130,
            172,
            240,
            159,
            153,
            130
          ]
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedOpens": 12,
    "expectedConversions": 24,
    "expectedBytesIn": 120,
    "expectedBytesOut": 120,
    "expectedByteChecks": 120,
    "expectedCursorChecks": 24,
    "expectedInputChecks": 24,
    "expectedGuardChecks": 24,
    "expectedSuffixChecks": 12,
    "expectedPrefixChecks": 12,
    "expectedResets": 12,
    "expectedResetChecks": 12,
    "expectedCloses": 12,
    "expectedWaits": 24,
    "expectedSerialReturns": 8,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_iconv",
    "run": "48509886278",
    "sourceRevision": "624592edbefbfc4efd76d532118bc14ead22b605",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedFixtureRows": [
      [
        0,
        1
      ],
      [
        1,
        2
      ],
      [
        2,
        0
      ]
    ],
    "observedOutputRows": [
      [
        [
          [
            65,
            0,
            162,
            0,
            172,
            32,
            61,
            216,
            66,
            222
          ],
          [
            65,
            194,
            162,
            226,
            130,
            172,
            240,
            159,
            153,
            130
          ]
        ],
        [
          [
            122,
            0,
            233,
            0,
            45,
            78,
            61,
            216,
            128,
            222
          ],
          [
            122,
            195,
            169,
            228,
            184,
            173,
            240,
            159,
            154,
            128
          ]
        ]
      ],
      [
        [
          [
            122,
            0,
            233,
            0,
            45,
            78,
            61,
            216,
            128,
            222
          ],
          [
            122,
            195,
            169,
            228,
            184,
            173,
            240,
            159,
            154,
            128
          ]
        ],
        [
          [
            81,
            0,
            169,
            3,
            21,
            9,
            52,
            216,
            30,
            221
          ],
          [
            81,
            206,
            169,
            224,
            164,
            149,
            240,
            157,
            132,
            158
          ]
        ]
      ],
      [
        [
          [
            81,
            0,
            169,
            3,
            21,
            9,
            52,
            216,
            30,
            221
          ],
          [
            81,
            206,
            169,
            224,
            164,
            149,
            240,
            157,
            132,
            158
          ]
        ],
        [
          [
            65,
            0,
            162,
            0,
            172,
            32,
            61,
            216,
            66,
            222
          ],
          [
            65,
            194,
            162,
            226,
            130,
            172,
            240,
            159,
            153,
            130
          ]
        ]
      ]
    ],
    "creates": 2,
    "joins": 2,
    "opens": 12,
    "conversions": 24,
    "bytesIn": 120,
    "bytesOut": 120,
    "byteChecks": 120,
    "cursorChecks": 24,
    "inputChecks": 24,
    "guardChecks": 24,
    "suffixChecks": 12,
    "prefixChecks": 12,
    "resets": 12,
    "resetChecks": 12,
    "closes": 12,
    "waits": 24,
    "serialReturns": 8,
    "identities": 2,
    "barrierDestroys": 1,
    "hostIconvVerified": true,
    "ownedDescriptorsVerified": true,
    "bidirectionalEncodingVerified": true,
    "chunkBoundaryVerified": true,
    "exactCapacityAndCursorsVerified": true,
    "ownedInputsPreserved": true,
    "priorChunkPreserved": true,
    "statelessResetVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidIconvExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "invalidEncodingTested": false,
    "incompleteSequenceTested": false,
    "insufficientCapacityTested": false,
    "statefulEncodingTested": false,
    "sharedDescriptorMutationTested": false,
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
    "outcome": "host_iconv_oracle_pass"
  },
  "artifact": {
    "id": 16384224237,
    "name": "black-host-iconv-aggregate",
    "sizeBytes": 1028,
    "digest": "sha256:5b9bf771ca9e043322f0318303234e2540b9fa000c2831f2e7c3e595f6a20e41",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "8e5b11731c3bf5b37b421ac50a8b6e4c30c529e3",
    "workflow": "82fdd5430b871170da8a1c5ea19616e640ebbda3"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed iconv archive");
 const a=r.aggregate,s=r.selfTest,roles=3,phases=2,dirs=2,chunks=2;
 // Independently construct bytes from Unicode scalar fixtures, not from C byte tables.
 const cps=[[0x41,0xa2,0x20ac,0x1f642],[0x7a,0xe9,0x4e2d,0x1f680],[0x51,0x3a9,0x915,0x1d11e]];
 const fixtures=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>(i+g)%cps.length));
 const outputs=fixtures.map(r=>r.map(f=>{
   const str=String.fromCodePoint(...cps[f]);
   return [Array.from(Buffer.from(str,"utf16le")),Array.from(Buffer.from(str,"utf8"))];
 }));
 req(eq(a.observedFixtureRows,fixtures)&&eq(s.expectedFixtureRows,fixtures)&&eq(a.observedOutputRows,outputs)&&eq(s.expectedOutputRows,outputs),"independent Unicode scalar and byte model");
 const descriptors=roles*phases*dirs,calls=descriptors*chunks,bytes=outputs.flat(3).length;
 const c={Creates:roles-1,Joins:roles-1,Opens:descriptors,Conversions:calls,BytesIn:bytes,BytesOut:bytes,ByteChecks:bytes,CursorChecks:calls,InputChecks:calls,GuardChecks:calls,SuffixChecks:descriptors,PrefixChecks:descriptors,Resets:descriptors,ResetChecks:descriptors,Closes:descriptors,Waits:roles*phases*dirs*2,SerialReturns:phases*dirs*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.run===String(r.run)&&a.sourceRevision===r.sourceRevision&&a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_iconv_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostIconvExecuted===false,"host and reference scope");
 for(const k of ["hostIconvVerified","ownedDescriptorsVerified","bidirectionalEncodingVerified","chunkBoundaryVerified","exactCapacityAndCursorsVerified","ownedInputsPreserved","priorChunkPreserved","statelessResetVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["cleanupError","androidIconvExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","invalidEncodingTested","incompleteSequenceTested","insufficientCapacityTested","statefulEncodingTested","sharedDescriptorMutationTested","globalLocaleMutationUsed","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_iconv/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-iconv.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===356,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,conversions:record.aggregate.conversions,byteChecks:record.aggregate.byteChecks,hostIconvVerified:true,androidIconvExecuted:false}));
