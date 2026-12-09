import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48370278605.json"));
const expected={
  "run": 48370278605,
  "job": 148540330170,
  "sourceRevision": "e4bbfd38d419ee10fcac8906ad1c31ff931ff244",
  "workflowConclusion": "success",
  "regressionRun": 48370278482,
  "regressionJob": 148540329913,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48368243392,
    "archiveOnly": true,
    "negativeControlsRejected": 466,
    "comparedBytes": 3531,
    "setflCalls": 4,
    "hostAppendStatusToggleVerified": true,
    "androidAppendStatusToggleExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "snap",
        0
      ],
      [
        "truncate",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "truncate",
        1
      ],
      [
        "snap",
        2
      ],
      [
        "patch",
        0
      ],
      [
        "snap",
        3
      ],
      [
        "truncate",
        2
      ],
      [
        "snap",
        4
      ],
      [
        "truncate",
        3
      ],
      [
        "snap",
        5
      ],
      [
        "patch",
        1
      ],
      [
        "snap",
        6
      ]
    ],
    "expectedClosedDescriptors": 2,
    "expectedClosedMappings": 2,
    "expectedComparedBytes": 295380,
    "expectedFileReadbacks": 14,
    "expectedFullReadbacks": 28,
    "expectedMappedPatchCalls": 1,
    "expectedMappedReadbacks": 14,
    "expectedPatchBytes": 78,
    "expectedPatches": [
      [
        "map",
        8175,
        47,
        113
      ],
      [
        "pwrite",
        10003,
        31,
        151
      ]
    ],
    "expectedPositionedPatchCalls": 1,
    "expectedSnapshots": [
      [
        12288,
        0,
        [
          19,
          71
        ],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        4213,
        0,
        [
          19,
          71
        ],
        "ddb37dbb41b254be8100892d6154126dc1a5d24f72853127db435bf62141df5a"
      ],
      [
        12288,
        8075,
        [
          19,
          71
        ],
        "68cca118af485b0db558b3eff07a793e7a28596ce5c9ad8380529db7a05b4636"
      ],
      [
        12288,
        8028,
        [
          19,
          71
        ],
        "3602b686cefa72a733c22ce04a76e79730353e3351455ac1284904bd510fa179"
      ],
      [
        8192,
        3962,
        [
          19,
          71
        ],
        "d15a9e905dd73b9346fd6af732f37d263c460b8a0a85d8d6765c89b13a052f97"
      ],
      [
        12288,
        8058,
        [
          19,
          71
        ],
        "587795dad45db69ccc1818b0bbb6dbaa3a2cd80d0221ed410eaaa2f5df693406"
      ],
      [
        12288,
        8027,
        [
          19,
          71
        ],
        "7a4e118c55b0e7829db87a68612013f5fbb92e70d4a5761503cfaa3347cde807"
      ]
    ],
    "expectedTruncateCalls": 4,
    "expectedTruncates": [
      4213,
      12288,
      8192,
      12288
    ],
    "fixtureAssertions": 12,
    "hostMappedTruncateExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidMappedTruncateExecuted": false,
    "beyondEofAccessTested": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 2,
    "closedMappings": 2,
    "comparedBytes": 295380,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "crossProcessTested": false,
    "deniedOperationsTested": false,
    "discardedTailNotRestoredVerified": true,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_mapped_truncate",
    "exactSizeAndOffsetsVerified": true,
    "existingMappingsRetainedVerified": true,
    "externalNetworkUsed": false,
    "fileReadbacks": 14,
    "fullReadbacks": 28,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostMappedTruncateVerified": true,
    "mappedPatchCalls": 1,
    "mappedPatchVisibleToDescriptorsVerified": true,
    "mappedReadbacks": 14,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "snap",
        0
      ],
      [
        "truncate",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "truncate",
        1
      ],
      [
        "snap",
        2
      ],
      [
        "patch",
        0
      ],
      [
        "snap",
        3
      ],
      [
        "truncate",
        2
      ],
      [
        "snap",
        4
      ],
      [
        "truncate",
        3
      ],
      [
        "snap",
        5
      ],
      [
        "patch",
        1
      ],
      [
        "snap",
        6
      ]
    ],
    "observedPatches": [
      [
        "map",
        8175,
        47,
        113
      ],
      [
        "pwrite",
        10003,
        31,
        151
      ]
    ],
    "observedSnapshots": [
      [
        12288,
        0,
        [
          19,
          71
        ],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        4213,
        0,
        [
          19,
          71
        ],
        "ddb37dbb41b254be8100892d6154126dc1a5d24f72853127db435bf62141df5a"
      ],
      [
        12288,
        8075,
        [
          19,
          71
        ],
        "68cca118af485b0db558b3eff07a793e7a28596ce5c9ad8380529db7a05b4636"
      ],
      [
        12288,
        8028,
        [
          19,
          71
        ],
        "3602b686cefa72a733c22ce04a76e79730353e3351455ac1284904bd510fa179"
      ],
      [
        8192,
        3962,
        [
          19,
          71
        ],
        "d15a9e905dd73b9346fd6af732f37d263c460b8a0a85d8d6765c89b13a052f97"
      ],
      [
        12288,
        8058,
        [
          19,
          71
        ],
        "587795dad45db69ccc1818b0bbb6dbaa3a2cd80d0221ed410eaaa2f5df693406"
      ],
      [
        12288,
        8027,
        [
          19,
          71
        ],
        "7a4e118c55b0e7829db87a68612013f5fbb92e70d4a5761503cfaa3347cde807"
      ]
    ],
    "observedTruncates": [
      4213,
      12288,
      8192,
      12288
    ],
    "outcome": "host_mapped_truncate_oracle_pass",
    "packageInstallAttempted": false,
    "pageBytes": 4096,
    "partialPagePrefixPreservedVerified": true,
    "patchBytes": 78,
    "permissionsChanged": false,
    "physicalAllocationMeasured": false,
    "physicalPhonePairVerified": false,
    "positionedPatchCalls": 1,
    "positionedPatchVisibleToMappingsVerified": true,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48370278605",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sigbusTested": false,
    "sourceRevision": "e4bbfd38d419ee10fcac8906ad1c31ff931ff244",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "truncateCalls": 4,
    "unchangedIdentityFlagsVerified": true,
    "zeroReextensionVerified": true
  },
  "artifact": {
    "id": 16316291871,
    "name": "black-host-mapped-truncate-aggregate",
    "sizeBytes": 1407,
    "digest": "sha256:829bb9819d603eb40c52a77f92e1a6fb59bcd266eab44e080d7ca57d17e38ead",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "d8eadaa5d73724f2cf4dd74863e763d3e90b789d",
    "workflow": "1944e650a6e9b6104914d7016dcf6c04dc5b2ae2"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact mapped truncate observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_mapped_truncate_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&a.pageBytes===4096&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostMappedTruncateExecuted,"scope");
 const page=4096,truncates=[4213,12288,8192,12288],patches=[["map",8175,47,113],["pwrite",10003,31,151]];
 const actions=[["snap",0],["truncate",0],["snap",1],["truncate",1],["snap",2],["patch",0],["snap",3],["truncate",2],["snap",4],["truncate",3],["snap",5],["patch",1],["snap",6]];
 let image=Buffer.concat([17,53,89].map(seed=>data(seed,page))),compared=0;const rows=[];
 for(const [kind,i] of actions){
  if(kind==="snap"){req(i===rows.length,"snapshot order");rows.push([image.length,image.reduce((n,v)=>n+Number(v===0),0),[19,71],sha(image)]);compared+=4*image.length;}
  else if(kind==="truncate"){const next=truncates[i];req(next>0&&next<=3*page,"valid extent");const buf=Buffer.alloc(next);image.copy(buf,0,0,Math.min(next,image.length));image=buf;}
  else {const [,off,n,seed]=patches[i];req(off>=0&&off+n<=image.length,"valid patch");data(seed,n).copy(image,off);}
 }
 for(const [k,v] of Object.entries({Actions:actions,Truncates:truncates,Patches:patches,Snapshots:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 for(const [k,v] of Object.entries({TruncateCalls:4,MappedPatchCalls:1,PositionedPatchCalls:1,PatchBytes:78,FullReadbacks:28,MappedReadbacks:14,FileReadbacks:14,ComparedBytes:compared,ClosedMappings:2,ClosedDescriptors:2}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(compared===295380&&eq(rows.map(x=>x[1]),[0,0,8075,8028,3962,8058,8027]),"exact totals");
 for(const k of ["androidMappedTruncateExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","beyondEofAccessTested","sigbusTested","crossProcessTested","concurrentMutationTested","physicalAllocationMeasured","crashPersistenceTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
 req(a.allOwnedObjectsRetired&&a.temporaryDirectoryRetired&&a.existingMappingsRetainedVerified&&a.zeroReextensionVerified&&a.mappedPatchVisibleToDescriptorsVerified&&a.positionedPatchVisibleToMappingsVerified,"cleanup and visibility");
}
verify(record);
const b=read("./host_mapped_truncate/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-mapped-truncate.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===238,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,truncateCalls:record.aggregate.truncateCalls,hostMappedTruncateVerified:true,androidMappedTruncateExecuted:false}));
