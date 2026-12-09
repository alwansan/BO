import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48316382416.json"));
const expected={
  "run": 48316382416,
  "job": 148346799364,
  "sourceRevision": "cbeab7c74c890a20d41b42b767ca28fe0db4a8d5",
  "workflowConclusion": "success",
  "regressionRun": 48316381994,
  "regressionJob": 148346797876,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48314589541,
    "archiveOnly": true,
    "negativeControlsRejected": 171,
    "comparedBytes": 210,
    "sourceComparedBytes": 24576,
    "hostVmspliceVectorsVerified": true,
    "androidVmspliceVectorsExecuted": false
  },
  "selfTest": {
    "expectedCalls": 8,
    "expectedClosedDescriptors": 3,
    "expectedExplicitFields": 10,
    "expectedFileComparedBytes": 554,
    "expectedOffsets": [
      11,
      19,
      23
    ],
    "expectedOmittedFields": 6,
    "expectedOperations": [
      [
        [
          0,
          0,
          1
        ],
        [
          2,
          2,
          3
        ]
      ],
      [
        [
          1,
          4,
          -1
        ]
      ],
      [
        [
          0,
          -1,
          5
        ]
      ],
      [
        [
          2,
          -1,
          6
        ]
      ],
      [
        [
          1,
          -1,
          -1
        ]
      ],
      [
        [
          2,
          7,
          -1
        ]
      ],
      [
        [
          0,
          8,
          9
        ]
      ]
    ],
    "expectedRows": [
      [
        [
          0,
          1
        ],
        [
          0,
          1
        ],
        [
          2,
          3
        ]
      ],
      [
        [
          4,
          1
        ],
        [
          4,
          1
        ],
        [
          2,
          3
        ]
      ],
      [
        [
          4,
          5
        ],
        [
          4,
          5
        ],
        [
          2,
          3
        ]
      ],
      [
        [
          4,
          5
        ],
        [
          4,
          5
        ],
        [
          2,
          6
        ]
      ],
      [
        [
          4,
          5
        ],
        [
          4,
          5
        ],
        [
          2,
          6
        ]
      ],
      [
        [
          4,
          5
        ],
        [
          4,
          5
        ],
        [
          7,
          6
        ]
      ],
      [
        [
          8,
          9
        ],
        [
          8,
          9
        ],
        [
          7,
          6
        ]
      ]
    ],
    "expectedTimes": [
      [
        1700000000,
        123456789
      ],
      [
        1700000037,
        123464708
      ],
      [
        1700000074,
        123472627
      ],
      [
        1700000111,
        123480546
      ],
      [
        1700000148,
        123488465
      ],
      [
        1700000185,
        123496384
      ],
      [
        1700000222,
        123504303
      ],
      [
        1700000259,
        123512222
      ],
      [
        1700000296,
        123520141
      ],
      [
        1700000333,
        123528060
      ]
    ],
    "expectedTimestampPairs": 21,
    "fixtureAssertions": 14,
    "hostFutimensOmitExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidFutimensOmitExecuted": false,
    "bothOmittedNoChangeVerified": true,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 3,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "ctimeCompared": false,
    "currentTimeUsed": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_futimens_omit",
    "exactNanosecondValuesVerified": true,
    "explicitFields": 10,
    "externalNetworkUsed": false,
    "fileComparedBytes": 554,
    "fileImageAndOffsetsUnchangedVerified": true,
    "fileModeOwnerUnchangedVerified": true,
    "fixedTimes": [
      [
        1700000000,
        123456789
      ],
      [
        1700000037,
        123464708
      ],
      [
        1700000074,
        123472627
      ],
      [
        1700000111,
        123480546
      ],
      [
        1700000148,
        123488465
      ],
      [
        1700000185,
        123496384
      ],
      [
        1700000222,
        123504303
      ],
      [
        1700000259,
        123512222
      ],
      [
        1700000296,
        123520141
      ],
      [
        1700000333,
        123528060
      ]
    ],
    "futimensCalls": 8,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostFutimensOmitVerified": true,
    "hostMachine": "x86_64",
    "independentFileIsolationVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedFileSha256": [
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ],
      [
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a774a865992204e4b8d527d8ee4ee2aac4fd0f6c6b7d0c3293d88d1f770d4ce3",
        "a8fd8e0d6705737417a0b2f18e5f2e98ed00652dcbdb312e274e76d3c65fe305"
      ]
    ],
    "observedOperations": [
      [
        [
          0,
          0,
          1
        ],
        [
          2,
          2,
          3
        ]
      ],
      [
        [
          1,
          4,
          -1
        ]
      ],
      [
        [
          0,
          -1,
          5
        ]
      ],
      [
        [
          2,
          -1,
          6
        ]
      ],
      [
        [
          1,
          -1,
          -1
        ]
      ],
      [
        [
          2,
          7,
          -1
        ]
      ],
      [
        [
          0,
          8,
          9
        ]
      ]
    ],
    "observedRows": [
      [
        [
          0,
          1
        ],
        [
          0,
          1
        ],
        [
          2,
          3
        ]
      ],
      [
        [
          4,
          1
        ],
        [
          4,
          1
        ],
        [
          2,
          3
        ]
      ],
      [
        [
          4,
          5
        ],
        [
          4,
          5
        ],
        [
          2,
          3
        ]
      ],
      [
        [
          4,
          5
        ],
        [
          4,
          5
        ],
        [
          2,
          6
        ]
      ],
      [
        [
          4,
          5
        ],
        [
          4,
          5
        ],
        [
          2,
          6
        ]
      ],
      [
        [
          4,
          5
        ],
        [
          4,
          5
        ],
        [
          7,
          6
        ]
      ],
      [
        [
          8,
          9
        ],
        [
          8,
          9
        ],
        [
          7,
          6
        ]
      ]
    ],
    "offsets": [
      11,
      19,
      23
    ],
    "omittedFields": 6,
    "outcome": "host_futimens_omit_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48316382416",
    "sameFileVisibilityVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "singleFieldOmitPreservationVerified": true,
    "sourceRevision": "cbeab7c74c890a20d41b42b767ca28fe0db4a8d5",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timestampPairs": 21,
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16289544424,
    "name": "black-host-futimens-omit-aggregate",
    "sizeBytes": 1211,
    "digest": "sha256:93e9dd48532b26d3852f94d6a2282fa45fc4a55e87b909f7226c4cb18075d8ea",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "22b7eeb50787ab654a5b8d7939bf5cd39b7ca5dd",
    "workflow": "ef53eacf45ef4d68e993c570f04600b02bf7d3c6"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact futimens omit observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_futimens_omit_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostFutimensOmitExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","bothOmittedNoChangeVerified","cloexecVerified","exactNanosecondValuesVerified","fileImageAndOffsetsUnchangedVerified","fileModeOwnerUnchangedVerified","hostFutimensOmitVerified","independentFileIsolationVerified","sameFileVisibilityVerified","singleFieldOmitPreservationVerified","temporaryDirectoryRetired"])req(a[k]===true,"measured "+k);
 for(const k of ["androidFutimensOmitExecuted","cleanupError","concurrentMutationTested","crashPersistenceTested","crossFilesystemTested","ctimeCompared","currentTimeUsed","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const ops=[[[0,0,1],[2,2,3]],[[1,4,-1]],[[0,-1,5]],[[2,-1,6]],[[1,-1,-1]],[[2,7,-1]],[[0,8,9]]],times=Array.from({length:10},(_,i)=>[1700000000+37*i,123456789+7919*i]),owners=[0,0,1],store=[[-2,-2],[-2,-2]],rows=[];
 let calls=0,explicit=0,omitted=0;
 for(const phase of ops){
  for(const [slot,at,mt] of phase){
   calls++;
   for(const [k,v] of [at,mt].entries()){
    if(v===-1){req(store[owners[slot]][k]>=0,"initialized omitted field");omitted++;}
    else{req(times[v][1]>=0&&times[v][1]<1000000000,"valid nanoseconds");store[owners[slot]][k]=v;explicit++;}
   }
  }
  rows.push(owners.map(o=>[...store[o]]));
 }
 const files=[[17,97],[59,83]].map(([seed,n])=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1)));
 const hashes=owners.map(o=>sha(files[o])),compared=2*owners.reduce((n,o)=>n+files[o].length,0),pairs=rows.flat().length;
 req(eq(a.fixedTimes,times)&&eq(s.expectedTimes,times)&&eq(a.observedOperations,ops)&&eq(s.expectedOperations,ops)&&eq(a.observedRows,rows)&&eq(s.expectedRows,rows),"independent timestamp model");
 req(calls===8&&explicit===10&&omitted===6&&pairs===21&&a.futimensCalls===calls&&s.expectedCalls===calls&&a.explicitFields===explicit&&s.expectedExplicitFields===explicit&&a.omittedFields===omitted&&s.expectedOmittedFields===omitted&&a.timestampPairs===pairs&&s.expectedTimestampPairs===pairs,"exact counts");
 req(compared===554&&a.fileComparedBytes===compared&&s.expectedFileComparedBytes===compared&&eq(a.observedFileSha256,[hashes,hashes])&&eq(a.offsets,[11,19,23])&&eq(s.expectedOffsets,[11,19,23])&&a.closedDescriptors===3&&s.expectedClosedDescriptors===3,"file image and retirement");
 req(r.priorArchiveVerification.negativeControlsRejected===171&&r.priorArchiveVerification.androidVmspliceVectorsExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_futimens_omit/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-futimens-omit.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===263,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,timestampPairs:record.aggregate.timestampPairs,fileComparedBytes:record.aggregate.fileComparedBytes,hostFutimensOmitVerified:true,androidFutimensOmitExecuted:false}));
