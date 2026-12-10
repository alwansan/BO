import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48495911364.json"));
const expected={
  "run": 48495911364,
  "job": 148978023736,
  "sourceRevision": "8137e7ac4317db327893c5fe2d3c77295a4106ce",
  "workflowConclusion": "success",
  "regressionRun": 48495909962,
  "regressionJob": 148978018590,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48494459647,
    "archiveOnly": true,
    "negativeControlsRejected": 157,
    "decoded": 27,
    "encoded": 57,
    "hostThreadMultibyteVerified": true,
    "androidThreadMultibyteExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostMemoryStreamExecuted": false,
    "expectedPrefixRows": [
      [
        [
          17,
          18,
          0,
          19
        ],
        [
          25,
          26,
          0,
          27
        ]
      ],
      [
        [
          33,
          34,
          0,
          35
        ],
        [
          41,
          42,
          0,
          43
        ]
      ],
      [
        [
          49,
          50,
          0,
          51
        ],
        [
          57,
          58,
          0,
          59
        ]
      ]
    ],
    "expectedReadRows": [
      [
        [
          17,
          20,
          0,
          19,
          21,
          0,
          22
        ],
        [
          25,
          28,
          0,
          27,
          29,
          0,
          30
        ]
      ],
      [
        [
          33,
          36,
          0,
          35,
          37,
          0,
          38
        ],
        [
          41,
          44,
          0,
          43,
          45,
          0,
          46
        ]
      ],
      [
        [
          49,
          52,
          0,
          51,
          53,
          0,
          54
        ],
        [
          57,
          60,
          0,
          59,
          61,
          0,
          62
        ]
      ]
    ],
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedWriters": 6,
    "expectedReaders": 6,
    "expectedWrites": 18,
    "expectedWritten": 48,
    "expectedFlushes": 12,
    "expectedSeeks": 18,
    "expectedPositions": 54,
    "expectedReads": 18,
    "expectedReadBytes": 60,
    "expectedSnapshots": 36,
    "expectedTerminators": 24,
    "expectedGuards": 12,
    "expectedEofChecks": 6,
    "expectedEofClears": 6,
    "expectedCloses": 12,
    "expectedFrees": 6,
    "expectedWaits": 12,
    "expectedSerialReturns": 4,
    "expectedIdentities": 2,
    "expectedBarrierDestroys": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_memory_stream",
    "run": "48495911364",
    "sourceRevision": "8137e7ac4317db327893c5fe2d3c77295a4106ce",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedPrefixRows": [
      [
        [
          17,
          18,
          0,
          19
        ],
        [
          25,
          26,
          0,
          27
        ]
      ],
      [
        [
          33,
          34,
          0,
          35
        ],
        [
          41,
          42,
          0,
          43
        ]
      ],
      [
        [
          49,
          50,
          0,
          51
        ],
        [
          57,
          58,
          0,
          59
        ]
      ]
    ],
    "observedReadRows": [
      [
        [
          17,
          20,
          0,
          19,
          21,
          0,
          22
        ],
        [
          25,
          28,
          0,
          27,
          29,
          0,
          30
        ]
      ],
      [
        [
          33,
          36,
          0,
          35,
          37,
          0,
          38
        ],
        [
          41,
          44,
          0,
          43,
          45,
          0,
          46
        ]
      ],
      [
        [
          49,
          52,
          0,
          51,
          53,
          0,
          54
        ],
        [
          57,
          60,
          0,
          59,
          61,
          0,
          62
        ]
      ]
    ],
    "creates": 2,
    "joins": 2,
    "writers": 6,
    "readers": 6,
    "writes": 18,
    "written": 48,
    "flushes": 12,
    "seeks": 18,
    "positions": 54,
    "reads": 18,
    "readBytes": 60,
    "snapshots": 36,
    "terminators": 24,
    "guards": 12,
    "eofChecks": 6,
    "eofClears": 6,
    "closes": 12,
    "frees": 6,
    "waits": 12,
    "serialReturns": 4,
    "identities": 2,
    "barrierDestroys": 1,
    "hostMemoryStreamVerified": true,
    "ownedStreamIsolationVerified": true,
    "flushPublicationVerified": true,
    "seekOverwriteAppendVerified": true,
    "embeddedNulReadbackVerified": true,
    "normalEofAndSeekRecoveryVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidMemoryStreamExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "fileBackedStreamUsed": false,
    "allocationGrowthVerified": false,
    "sharedStreamMutationTested": false,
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
    "outcome": "host_memory_stream_oracle_pass"
  },
  "artifact": {
    "id": 16376628840,
    "name": "black-host-memory-stream-aggregate",
    "sizeBytes": 974,
    "digest": "sha256:ec4e7b65c5495281d2587eb0a0aca3f09e693b58aef2ca2992c2da1233a1566b",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "29d8ba7159700fbedbc1d98ca84db4268762997a",
    "workflow": "59aa55c17c9f53a5888d05a93ab08332873c6cf2"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed memory stream archive");
 const a=r.aggregate,s=r.selfTest,roles=3,phases=2,cases=roles*phases;
 const prefixes=Array.from({length:roles},(_,i)=>Array.from({length:phases},(_,g)=>{const b=16*(i+1)+8*g;return [b+1,b+2,0,b+3]}));
 const final=prefixes.map(row=>row.map(p=>[p[0],p[0]+3,0,p[3],p[0]+4,0,p[0]+5]));
 req(eq(a.observedPrefixRows,prefixes)&&eq(s.expectedPrefixRows,prefixes)&&eq(a.observedReadRows,final)&&eq(s.expectedReadRows,final),"independent prefix, overwrite, append model");
 const c={Creates:roles-1,Joins:roles-1,Writers:cases,Readers:cases,Writes:cases*3,Written:cases*(4+1+3),Flushes:cases*2,Seeks:cases*3,Positions:cases*9,Reads:cases*3,ReadBytes:cases*(7+3),Snapshots:cases*6,Terminators:cases*4,Guards:cases*2,EofChecks:cases,EofClears:cases,Closes:cases*2,Frees:cases,Waits:cases*2,SerialReturns:phases*2,Identities:roles-1,BarrierDestroys:1};
 for(const [k,v] of Object.entries(c))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.hostMachine==="x86_64"&&a.nonRoot===true&&a.stage==="complete"&&a.outcome==="host_memory_stream_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed===true&&s.hostMemoryStreamExecuted===false,"host and reference scope");
 for(const k of ["hostMemoryStreamVerified","ownedStreamIsolationVerified","flushPublicationVerified","seekOverwriteAppendVerified","embeddedNulReadbackVerified","normalEofAndSeekRecoveryVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidMemoryStreamExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","fileBackedStreamUsed","allocationGrowthVerified","sharedStreamMutationTested","invalidArgumentsTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted","cleanupError"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_memory_stream/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-memory-stream.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===237,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,positions:record.aggregate.positions,readBytes:record.aggregate.readBytes,hostMemoryStreamVerified:true,androidMemoryStreamExecuted:false}));
