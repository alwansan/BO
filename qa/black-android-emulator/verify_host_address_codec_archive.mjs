import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48501849398.json"));
const expected={
  "run": 48501849398,
  "job": 148997805226,
  "sourceRevision": "ddc815b4489b35f9ed725bd6b75dc9744e5bfe5e",
  "workflowConclusion": "success",
  "regressionRun": 48501849337,
  "regressionJob": 148997805780,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48500334019,
    "archiveOnly": true,
    "negativeControlsRejected": 46,
    "failureStage": "compile",
    "hostSearchTreeVerified": false,
    "nativeProbeExecuted": false,
    "artifactCount": 0,
    "retryAttempted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostAddressCodecExecuted": false,
    "expectedFixtureRows": [
      [
        0,
        1,
        2
      ],
      [
        1,
        2,
        0
      ],
      [
        2,
        0,
        1
      ]
    ],
    "expectedV4Rows": [
      [
        [
          192,
          0,
          2,
          17
        ],
        [
          198,
          51,
          100,
          42
        ],
        [
          203,
          0,
          113,
          255
        ]
      ],
      [
        [
          198,
          51,
          100,
          42
        ],
        [
          203,
          0,
          113,
          255
        ],
        [
          192,
          0,
          2,
          17
        ]
      ],
      [
        [
          203,
          0,
          113,
          255
        ],
        [
          192,
          0,
          2,
          17
        ],
        [
          198,
          51,
          100,
          42
        ]
      ]
    ],
    "expectedV6Rows": [
      [
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          1
        ],
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          2,
          0,
          0,
          0,
          0,
          0,
          0,
          171,
          205
        ],
        [
          32,
          1,
          13,
          184,
          18,
          52,
          86,
          120,
          154,
          188,
          222,
          240,
          0,
          0,
          0,
          66
        ]
      ],
      [
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          2,
          0,
          0,
          0,
          0,
          0,
          0,
          171,
          205
        ],
        [
          32,
          1,
          13,
          184,
          18,
          52,
          86,
          120,
          154,
          188,
          222,
          240,
          0,
          0,
          0,
          66
        ],
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          1
        ]
      ],
      [
        [
          32,
          1,
          13,
          184,
          18,
          52,
          86,
          120,
          154,
          188,
          222,
          240,
          0,
          0,
          0,
          66
        ],
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          1
        ],
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          2,
          0,
          0,
          0,
          0,
          0,
          0,
          171,
          205
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedParseCalls": 18,
    "expectedFormatCalls": 18,
    "expectedReparseCalls": 18,
    "expectedPackedChecks": 18,
    "expectedPreservationChecks": 18,
    "expectedTextChecks": 18,
    "expectedRoundtripChecks": 18,
    "expectedGuardChecks": 18,
    "expectedWaits": 18,
    "expectedSerialReturns": 6,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_address_codec",
    "run": "48501849398",
    "sourceRevision": "ddc815b4489b35f9ed725bd6b75dc9744e5bfe5e",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedFixtureRows": [
      [
        0,
        1,
        2
      ],
      [
        1,
        2,
        0
      ],
      [
        2,
        0,
        1
      ]
    ],
    "observedV4Rows": [
      [
        [
          192,
          0,
          2,
          17
        ],
        [
          198,
          51,
          100,
          42
        ],
        [
          203,
          0,
          113,
          255
        ]
      ],
      [
        [
          198,
          51,
          100,
          42
        ],
        [
          203,
          0,
          113,
          255
        ],
        [
          192,
          0,
          2,
          17
        ]
      ],
      [
        [
          203,
          0,
          113,
          255
        ],
        [
          192,
          0,
          2,
          17
        ],
        [
          198,
          51,
          100,
          42
        ]
      ]
    ],
    "observedV6Rows": [
      [
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          1
        ],
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          2,
          0,
          0,
          0,
          0,
          0,
          0,
          171,
          205
        ],
        [
          32,
          1,
          13,
          184,
          18,
          52,
          86,
          120,
          154,
          188,
          222,
          240,
          0,
          0,
          0,
          66
        ]
      ],
      [
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          2,
          0,
          0,
          0,
          0,
          0,
          0,
          171,
          205
        ],
        [
          32,
          1,
          13,
          184,
          18,
          52,
          86,
          120,
          154,
          188,
          222,
          240,
          0,
          0,
          0,
          66
        ],
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          1
        ]
      ],
      [
        [
          32,
          1,
          13,
          184,
          18,
          52,
          86,
          120,
          154,
          188,
          222,
          240,
          0,
          0,
          0,
          66
        ],
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          0,
          1
        ],
        [
          32,
          1,
          13,
          184,
          0,
          0,
          0,
          2,
          0,
          0,
          0,
          0,
          0,
          0,
          171,
          205
        ]
      ]
    ],
    "creates": 2,
    "joins": 2,
    "parseCalls": 18,
    "formatCalls": 18,
    "reparseCalls": 18,
    "packedChecks": 18,
    "preservationChecks": 18,
    "textChecks": 18,
    "roundtripChecks": 18,
    "guardChecks": 18,
    "waits": 18,
    "serialReturns": 6,
    "identities": 2,
    "barrierDestroys": 1,
    "hostAddressCodecVerified": true,
    "ownedBufferIsolationVerified": true,
    "networkByteOrderVerified": true,
    "validTextRoundtripsVerified": true,
    "fixedDocumentationFixturesOnly": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidAddressCodecExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "socketCreated": false,
    "dnsUsed": false,
    "networkTransportTested": false,
    "invalidInputTested": false,
    "shortBufferTested": false,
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
    "outcome": "host_address_codec_oracle_pass"
  },
  "artifact": {
    "id": 16380658523,
    "name": "black-host-address-codec-aggregate",
    "sizeBytes": 936,
    "digest": "sha256:d31ef383882abec67989665812cf488432025081347211bc0ca7c49a3345da65",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "82710a73887fd00004a4959e6ed05675707d0a4d",
    "workflow": "04cfb2718abd0b96b83b1d4eead4bf88407d0e7c"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed address conversion archive");
 const a=r.aggregate,s=r.selfTest,roles=3,phases=3,cases=roles*phases;
 const v4=["192.0.2.17","198.51.100.42","203.0.113.255"].map(x=>x.split(".").map(Number));
 const v6=["2001:db8:0:0:0:0:0:1","2001:db8:0:2:0:0:0:abcd","2001:db8:1234:5678:9abc:def0:0:42"].map(x=>x.split(":").flatMap(h=>{const v=parseInt(h,16);return [v>>8,v&255]}));
 const rows=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>(i+g)%3));
 const r4=rows.map(row=>row.map(i=>v4[i])),r6=rows.map(row=>row.map(i=>v6[i]));
 req(eq(a.observedFixtureRows,rows)&&eq(s.expectedFixtureRows,rows)&&eq(a.observedV4Rows,r4)&&eq(s.expectedV4Rows,r4)&&eq(a.observedV6Rows,r6)&&eq(s.expectedV6Rows,r6),"independent fixed documentation address byte model");
 req(r4.flat(2).length+r6.flat(2).length===180,"packed fixture bytes");
 const c={Creates:roles-1,Joins:roles-1,ParseCalls:cases*2,FormatCalls:cases*2,ReparseCalls:cases*2,PackedChecks:cases*2,PreservationChecks:cases*2,TextChecks:cases*2,RoundtripChecks:cases*2,GuardChecks:cases*2,Waits:cases*2,SerialReturns:phases*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_address_codec_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostAddressCodecExecuted===false,"host and reference scope");
 for(const k of ["hostAddressCodecVerified","ownedBufferIsolationVerified","networkByteOrderVerified","validTextRoundtripsVerified","fixedDocumentationFixturesOnly","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidAddressCodecExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","socketCreated","dnsUsed","networkTransportTested","invalidInputTested","shortBufferTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawMemoryAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted","cleanupError"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_address_codec/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-address-codec.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===468,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,parseCalls:record.aggregate.parseCalls,roundtripChecks:record.aggregate.roundtripChecks,hostAddressCodecVerified:true,androidAddressCodecExecuted:false}));
