import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48372161349.json"));
const expected={
  "run": 48372161349,
  "job": 148547014205,
  "sourceRevision": "9054407da1fcc455eb97ffb6edd6f9da0fe9ad5f",
  "workflowConclusion": "success",
  "regressionRun": 48372161183,
  "regressionJob": 148547018368,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48370278605,
    "archiveOnly": true,
    "negativeControlsRejected": 238,
    "comparedBytes": 295380,
    "truncateCalls": 4,
    "hostMappedTruncateVerified": true,
    "androidMappedTruncateExecuted": false
  },
  "selfTest": {
    "expectedClosedMappings": 1,
    "expectedComparedBytes": 73728,
    "expectedFinalDeltaBytes": 0,
    "expectedFullReadbacks": 6,
    "expectedLockCalls": 2,
    "expectedOperations": [
      [
        "lock",
        0,
        2
      ],
      [
        "lock",
        1,
        2
      ],
      [
        "unlock",
        1,
        1
      ],
      [
        "unlock",
        0,
        1
      ],
      [
        "unlock",
        2,
        1
      ]
    ],
    "expectedPeakDeltaBytes": 12288,
    "expectedSnapshots": [
      [
        0,
        [],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        8192,
        [
          0,
          1
        ],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        12288,
        [
          0,
          1,
          2
        ],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        8192,
        [
          0,
          2
        ],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        4096,
        [
          2
        ],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        0,
        [],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ]
    ],
    "expectedStatusReads": 7,
    "expectedUnlockCalls": 3,
    "fixtureAssertions": 12,
    "hostPageLockExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidPageLockExecuted": false,
    "cleanupError": false,
    "closedMappings": 1,
    "comparedBytes": 73728,
    "concurrentMutationTested": false,
    "counterRestoredAfterClose": true,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_page_lock",
    "exactProcessLockDeltasVerified": true,
    "externalNetworkUsed": false,
    "finalDeltaBytes": 0,
    "fullReadbacks": 6,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPageLockVerified": true,
    "lockCalls": 2,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedOperations": [
      [
        "lock",
        0,
        2
      ],
      [
        "lock",
        1,
        2
      ],
      [
        "unlock",
        1,
        1
      ],
      [
        "unlock",
        0,
        1
      ],
      [
        "unlock",
        2,
        1
      ]
    ],
    "observedSnapshots": [
      [
        0,
        [],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        8192,
        [
          0,
          1
        ],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        12288,
        [
          0,
          1,
          2
        ],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        8192,
        [
          0,
          2
        ],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        4096,
        [
          2
        ],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ],
      [
        0,
        [],
        "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53"
      ]
    ],
    "otherProcessStatusRead": false,
    "outcome": "host_page_lock_oracle_pass",
    "overlapNotDoubleCountedVerified": true,
    "packageInstallAttempted": false,
    "pageBytes": 4096,
    "partialUnlockAccountingVerified": true,
    "peakDeltaBytes": 12288,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "physicalResidencyMeasured": false,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawPayloadRetained": false,
    "rawStatusRetained": false,
    "resourceLimitAdmitted": true,
    "resourceLimitsChanged": false,
    "resourceLimitsUnchangedVerified": true,
    "run": "48372161349",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "9054407da1fcc455eb97ffb6edd6f9da0fe9ad5f",
    "stage": "complete",
    "statusReads": 7,
    "swapBehaviorTested": false,
    "timingPerformanceVerified": false,
    "unchangedContentVerified": true,
    "unlockCalls": 3
  },
  "artifact": {
    "id": 16318148176,
    "name": "black-host-page-lock-aggregate",
    "sizeBytes": 985,
    "digest": "sha256:30f412225ff3694594444ac139ff8c33962e101ca7d275e0f858686a27deda0b",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "59db2c0cc53d04564f70a8142cea14b544b1d4d3",
    "workflow": "e4d1f2483f45b8ed1adb5bf1ea903a893c66c8a0"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact page lock observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_page_lock_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&a.pageBytes===4096&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostPageLockExecuted,"scope");
 const page=4096,ops=[["lock",0,2],["lock",1,2],["unlock",1,1],["unlock",0,1],["unlock",2,1]];
 const digest=sha(Buffer.concat([17,53,89].map(seed=>data(seed,page))));
 const locked=new Set(),rows=[[0,[],digest]];
 for(const [kind,first,count] of ops){
  req(first>=0&&first+count<=3&&count>0,"owned page range");
  for(let i=first;i<first+count;i++){if(kind==="lock")locked.add(i);else{req(locked.has(i),"positive unlock");locked.delete(i);}}
  rows.push([locked.size*page,[...locked].sort((a,b)=>a-b),digest]);
 }
 for(const [k,v] of Object.entries({Operations:ops,Snapshots:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 for(const [k,v] of Object.entries({LockCalls:2,UnlockCalls:3,StatusReads:7,FullReadbacks:6,ComparedBytes:73728,ClosedMappings:1,PeakDeltaBytes:12288,FinalDeltaBytes:0}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(eq(rows.map(x=>x[0]),[0,8192,12288,8192,4096,0])&&locked.size===0,"exact deltas");
 for(const k of ["androidPageLockExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","physicalResidencyMeasured","swapBehaviorTested","resourceLimitsChanged","otherProcessStatusRead","rawStatusRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
 req(a.allOwnedObjectsRetired&&a.counterRestoredAfterClose&&a.resourceLimitAdmitted&&a.resourceLimitsUnchangedVerified&&a.unchangedContentVerified,"cleanup and scope");
}
verify(record);
const b=read("./host_page_lock/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-page-lock.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===152,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,lockCalls:record.aggregate.lockCalls,hostPageLockVerified:true,androidPageLockExecuted:false}));
