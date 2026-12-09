import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48318259846.json"));
const expected={
  "run": 48318259846,
  "job": 148353472671,
  "sourceRevision": "bce26d1374db2b096d288f4b7665693985c738cb",
  "workflowConclusion": "success",
  "regressionRun": 48318259729,
  "regressionJob": 148353472875,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48316382416,
    "archiveOnly": true,
    "negativeControlsRejected": 263,
    "timestampPairs": 21,
    "fileComparedBytes": 554,
    "hostFutimensOmitVerified": true,
    "androidFutimensOmitExecuted": false
  },
  "selfTest": {
    "expectedAppendedBytes": 71,
    "expectedClosedDescriptors": 3,
    "expectedComparedBytes": 3348,
    "expectedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        "83551e60745daa20953181166590a5b3899b52179bc525a41cbf434d30c6fa02",
        "83551e60745daa20953181166590a5b3899b52179bc525a41cbf434d30c6fa02",
        "83551e60745daa20953181166590a5b3899b52179bc525a41cbf434d30c6fa02"
      ],
      [
        "e7201226b00a0826e109b87201349646319df14eec6b7527fc06b14986ca7fbd",
        "e7201226b00a0826e109b87201349646319df14eec6b7527fc06b14986ca7fbd",
        "e7201226b00a0826e109b87201349646319df14eec6b7527fc06b14986ca7fbd"
      ],
      [
        "5c7da55ada1b37875ac722bd733064adbe95e24d0114984de534a78415da8945",
        "5c7da55ada1b37875ac722bd733064adbe95e24d0114984de534a78415da8945",
        "5c7da55ada1b37875ac722bd733064adbe95e24d0114984de534a78415da8945"
      ],
      [
        "9b2390f6c6da3fb325938509e3e7dd94f92e4ca51ec6969536f7d0925b888281",
        "9b2390f6c6da3fb325938509e3e7dd94f92e4ca51ec6969536f7d0925b888281",
        "9b2390f6c6da3fb325938509e3e7dd94f92e4ca51ec6969536f7d0925b888281"
      ],
      [
        "c5f3187a2ac1f733ec674737f92009507cbbaeee75a45f35d4965721d3a84652",
        "c5f3187a2ac1f733ec674737f92009507cbbaeee75a45f35d4965721d3a84652",
        "c5f3187a2ac1f733ec674737f92009507cbbaeee75a45f35d4965721d3a84652"
      ],
      [
        "1f989da0685d2604beb35fe79b54bac6101d7e29c679bcefe6e100c65bd72d15",
        "1f989da0685d2604beb35fe79b54bac6101d7e29c679bcefe6e100c65bd72d15",
        "1f989da0685d2604beb35fe79b54bac6101d7e29c679bcefe6e100c65bd72d15"
      ],
      [
        "7ba45f58c0699aec404c05270610763b536ff4d5281251ddaf200b351ce707b9",
        "7ba45f58c0699aec404c05270610763b536ff4d5281251ddaf200b351ce707b9",
        "7ba45f58c0699aec404c05270610763b536ff4d5281251ddaf200b351ce707b9"
      ]
    ],
    "expectedOffsets": [
      [
        11,
        29,
        11
      ],
      [
        11,
        29,
        11
      ],
      [
        11,
        29,
        11
      ],
      [
        11,
        147,
        11
      ],
      [
        11,
        147,
        11
      ],
      [
        22,
        147,
        22
      ],
      [
        22,
        147,
        22
      ],
      [
        22,
        158,
        22
      ]
    ],
    "expectedOperations": [
      [
        "append",
        0,
        7,
        [
          13,
          11
        ]
      ],
      [
        "position",
        1,
        19,
        [
          5,
          8
        ]
      ],
      [
        "append",
        1,
        -1,
        [
          17,
          9
        ]
      ],
      [
        "position",
        0,
        4,
        [
          7,
          3
        ]
      ],
      [
        "position",
        0,
        -1,
        [
          6,
          5
        ]
      ],
      [
        "append",
        0,
        0,
        [
          9,
          12
        ]
      ],
      [
        "position",
        1,
        -1,
        [
          4,
          7
        ]
      ]
    ],
    "expectedOverwrittenBytes": 45,
    "expectedSizes": [
      97,
      121,
      121,
      147,
      147,
      147,
      168,
      168
    ],
    "expectedWriteCounts": [
      24,
      13,
      26,
      10,
      11,
      21,
      11
    ],
    "fixtureAssertions": 14,
    "hostRwfAppendExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidRwfAppendExecuted": false,
    "appendAtomicityTested": false,
    "appendedBytes": 71,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 3,
    "comparedBytes": 3348,
    "concurrentWritersTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "duplicateOffsetSharingVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_rwf_append",
    "explicitOffsetPreservedVerified": true,
    "externalNetworkUsed": false,
    "fileModeOwnerUnchangedVerified": true,
    "fullReadbacks": 24,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostRwfAppendVerified": true,
    "implicitOffsetAdvancedVerified": true,
    "independentOffsetIsolationVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3"
      ],
      [
        "83551e60745daa20953181166590a5b3899b52179bc525a41cbf434d30c6fa02",
        "83551e60745daa20953181166590a5b3899b52179bc525a41cbf434d30c6fa02",
        "83551e60745daa20953181166590a5b3899b52179bc525a41cbf434d30c6fa02"
      ],
      [
        "e7201226b00a0826e109b87201349646319df14eec6b7527fc06b14986ca7fbd",
        "e7201226b00a0826e109b87201349646319df14eec6b7527fc06b14986ca7fbd",
        "e7201226b00a0826e109b87201349646319df14eec6b7527fc06b14986ca7fbd"
      ],
      [
        "5c7da55ada1b37875ac722bd733064adbe95e24d0114984de534a78415da8945",
        "5c7da55ada1b37875ac722bd733064adbe95e24d0114984de534a78415da8945",
        "5c7da55ada1b37875ac722bd733064adbe95e24d0114984de534a78415da8945"
      ],
      [
        "9b2390f6c6da3fb325938509e3e7dd94f92e4ca51ec6969536f7d0925b888281",
        "9b2390f6c6da3fb325938509e3e7dd94f92e4ca51ec6969536f7d0925b888281",
        "9b2390f6c6da3fb325938509e3e7dd94f92e4ca51ec6969536f7d0925b888281"
      ],
      [
        "c5f3187a2ac1f733ec674737f92009507cbbaeee75a45f35d4965721d3a84652",
        "c5f3187a2ac1f733ec674737f92009507cbbaeee75a45f35d4965721d3a84652",
        "c5f3187a2ac1f733ec674737f92009507cbbaeee75a45f35d4965721d3a84652"
      ],
      [
        "1f989da0685d2604beb35fe79b54bac6101d7e29c679bcefe6e100c65bd72d15",
        "1f989da0685d2604beb35fe79b54bac6101d7e29c679bcefe6e100c65bd72d15",
        "1f989da0685d2604beb35fe79b54bac6101d7e29c679bcefe6e100c65bd72d15"
      ],
      [
        "7ba45f58c0699aec404c05270610763b536ff4d5281251ddaf200b351ce707b9",
        "7ba45f58c0699aec404c05270610763b536ff4d5281251ddaf200b351ce707b9",
        "7ba45f58c0699aec404c05270610763b536ff4d5281251ddaf200b351ce707b9"
      ]
    ],
    "observedOffsets": [
      [
        11,
        29,
        11
      ],
      [
        11,
        29,
        11
      ],
      [
        11,
        29,
        11
      ],
      [
        11,
        147,
        11
      ],
      [
        11,
        147,
        11
      ],
      [
        22,
        147,
        22
      ],
      [
        22,
        147,
        22
      ],
      [
        22,
        158,
        22
      ]
    ],
    "observedOperations": [
      [
        "append",
        0,
        7,
        [
          13,
          11
        ]
      ],
      [
        "position",
        1,
        19,
        [
          5,
          8
        ]
      ],
      [
        "append",
        1,
        -1,
        [
          17,
          9
        ]
      ],
      [
        "position",
        0,
        4,
        [
          7,
          3
        ]
      ],
      [
        "position",
        0,
        -1,
        [
          6,
          5
        ]
      ],
      [
        "append",
        0,
        0,
        [
          9,
          12
        ]
      ],
      [
        "position",
        1,
        -1,
        [
          4,
          7
        ]
      ]
    ],
    "observedSizes": [
      97,
      121,
      121,
      147,
      147,
      147,
      168,
      168
    ],
    "observedWriteCounts": [
      24,
      13,
      26,
      10,
      11,
      21,
      11
    ],
    "openFlagsChanged": false,
    "ordinaryCalls": 4,
    "ordinaryOverwriteAfterAppendVerified": true,
    "outcome": "host_rwf_append_oracle_pass",
    "overwrittenBytes": 45,
    "packageInstallAttempted": false,
    "perCallAppendVerified": true,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48318259846",
    "rwfAppendCalls": 3,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "bce26d1374db2b096d288f4b7665693985c738cb",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedStatusFlagsVerified": true,
    "writtenBytes": 116
  },
  "artifact": {
    "id": 16292976225,
    "name": "black-host-rwf-append-aggregate",
    "sizeBytes": 1457,
    "digest": "sha256:5df58ef7be0235e8d46fa33694cd2e25f9b988c326fbe5f338604ed9ec32fa5d",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "6104c52d3322bfa8fba25454a20ae88a983e753b",
    "workflow": "de71ba06b73d6c56b9aac8fceea4d92d038ad160"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const payload=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact RWF_APPEND observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_rwf_append_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostRwfAppendExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","duplicateOffsetSharingVerified","explicitOffsetPreservedVerified","fileModeOwnerUnchangedVerified","hostRwfAppendVerified","implicitOffsetAdvancedVerified","independentOffsetIsolationVerified","ordinaryOverwriteAfterAppendVerified","perCallAppendVerified","temporaryDirectoryRetired","unchangedStatusFlagsVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidRwfAppendExecuted","appendAtomicityTested","cleanupError","concurrentWritersTested","crashPersistenceTested","crossFilesystemTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","openFlagsChanged","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const ops=[["append",0,7,[13,11]],["position",1,19,[5,8]],["append",1,-1,[17,9]],["position",0,4,[7,3]],["position",0,-1,[6,5]],["append",0,0,[9,12]],["position",1,-1,[4,7]]],owners=[0,1,0],pos=[11,29];
 let file=payload(17,97),appended=0,overwritten=0;
 const sizes=[file.length],offsets=[owners.map(o=>pos[o])],counts=[],hashes=[Array(3).fill(sha(file))];
 for(const [step,[kind,slot,off,vec]] of ops.entries()){
  const data=Buffer.concat(vec.map((n,i)=>payload(59+31*step+17*i,n))),dest=kind==="append"?file.length:(off===-1?pos[slot]:off);
  req(dest<=file.length,"valid destination");
  const next=Buffer.alloc(Math.max(file.length,dest+data.length));file.copy(next);data.copy(next,dest);file=next;
  if(off===-1)pos[slot]=dest+data.length;
  if(kind==="append")appended+=data.length;else overwritten+=data.length;
  counts.push(data.length);sizes.push(file.length);offsets.push(owners.map(o=>pos[o]));hashes.push(Array(3).fill(sha(file)));
 }
 const compared=3*sizes.reduce((x,y)=>x+y,0);
 req(eq(a.observedOperations,ops)&&eq(s.expectedOperations,ops)&&eq(a.observedSizes,sizes)&&eq(s.expectedSizes,sizes)&&eq(a.observedOffsets,offsets)&&eq(s.expectedOffsets,offsets)&&eq(a.observedWriteCounts,counts)&&eq(s.expectedWriteCounts,counts)&&eq(a.observedImageSha256,hashes)&&eq(s.expectedImageSha256,hashes),"independent write and description model");
 req(appended===71&&overwritten===45&&a.appendedBytes===appended&&s.expectedAppendedBytes===appended&&a.overwrittenBytes===overwritten&&s.expectedOverwrittenBytes===overwritten&&a.writtenBytes===116&&counts.reduce((x,y)=>x+y,0)===116&&compared===3348&&a.comparedBytes===compared&&s.expectedComparedBytes===compared,"byte accounting");
 req(a.rwfAppendCalls===3&&a.ordinaryCalls===4&&a.fullReadbacks===24&&a.closedDescriptors===3&&s.expectedClosedDescriptors===3,"operation and retirement counts");
 req(r.priorArchiveVerification.negativeControlsRejected===263&&r.priorArchiveVerification.androidFutimensOmitExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_rwf_append/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-rwf-append.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===276,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,appendedBytes:record.aggregate.appendedBytes,hostRwfAppendVerified:true,androidRwfAppendExecuted:false}));
