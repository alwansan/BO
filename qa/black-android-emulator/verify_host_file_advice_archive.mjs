import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48380312653.json"));
const expected={
  "run": 48380312653,
  "job": 148576230340,
  "sourceRevision": "a0d8a9a3921542c718a691df5db1ea023e36ff00",
  "workflowConclusion": "success",
  "regressionRun": 48380312313,
  "regressionJob": 148576228629,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48378281215,
    "archiveOnly": true,
    "negativeControlsRejected": 314,
    "comparedBytes": 3615,
    "syncCalls": 6,
    "hostFileSyncVerified": true,
    "androidFileSyncExecuted": false
  },
  "selfTest": {
    "expectedActions": [
      [
        "snap",
        0
      ],
      [
        "advice",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "advice",
        1
      ],
      [
        "snap",
        2
      ],
      [
        "advice",
        2
      ],
      [
        "snap",
        3
      ],
      [
        "patch",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "advice",
        3
      ],
      [
        "snap",
        5
      ],
      [
        "advice",
        4
      ],
      [
        "snap",
        6
      ],
      [
        "advice",
        5
      ],
      [
        "snap",
        7
      ]
    ],
    "expectedAdvice": [
      [
        0,
        "NORMAL",
        0,
        0
      ],
      [
        1,
        "SEQUENTIAL",
        13,
        71
      ],
      [
        2,
        "RANDOM",
        29,
        97
      ],
      [
        0,
        "WILLNEED",
        0,
        173
      ],
      [
        2,
        "DONTNEED",
        17,
        83
      ],
      [
        1,
        "NOREUSE",
        89,
        0
      ]
    ],
    "expectedAdviceCalls": 6,
    "expectedClosedDescriptors": 3,
    "expectedComparedBytes": 4152,
    "expectedFullReadbacks": 24,
    "expectedPatch": [
      2,
      71,
      37,
      53
    ],
    "expectedPatchBytes": 37,
    "expectedPatchCalls": 1,
    "expectedPositiveLengthCalls": 4,
    "expectedSnapshots": [
      [
        173,
        [
          13,
          13,
          89
        ],
        "520fa2a1af5cf417673b14daeb8e1e0832d594e02f271bd2909f9d323973b3e0"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "520fa2a1af5cf417673b14daeb8e1e0832d594e02f271bd2909f9d323973b3e0"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "520fa2a1af5cf417673b14daeb8e1e0832d594e02f271bd2909f9d323973b3e0"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "520fa2a1af5cf417673b14daeb8e1e0832d594e02f271bd2909f9d323973b3e0"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "3646fc3b005a50126e318d123f7f9f8b4b96c5e49f2cd6ba4cdf199f0578e2bc"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "3646fc3b005a50126e318d123f7f9f8b4b96c5e49f2cd6ba4cdf199f0578e2bc"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "3646fc3b005a50126e318d123f7f9f8b4b96c5e49f2cd6ba4cdf199f0578e2bc"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "3646fc3b005a50126e318d123f7f9f8b4b96c5e49f2cd6ba4cdf199f0578e2bc"
      ]
    ],
    "expectedZeroLengthCalls": 2,
    "fixtureAssertions": 12,
    "hostFileAdviceExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "adviceCalls": 6,
    "adviceNonmutationVerified": true,
    "allOwnedObjectsRetired": true,
    "allSixAdviceCallsSucceeded": true,
    "androidFileAdviceExecuted": false,
    "boundedAndThroughEofRangesVerified": true,
    "cacheEvictionVerified": false,
    "cacheResidencyMeasured": false,
    "cleanupError": false,
    "closedDescriptors": 3,
    "comparedBytes": 4152,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_file_advice",
    "exactContentReadbacksVerified": true,
    "externalNetworkUsed": false,
    "fullReadbacks": 24,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostFileAdviceVerified": true,
    "hostMachine": "x86_64",
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedActions": [
      [
        "snap",
        0
      ],
      [
        "advice",
        0
      ],
      [
        "snap",
        1
      ],
      [
        "advice",
        1
      ],
      [
        "snap",
        2
      ],
      [
        "advice",
        2
      ],
      [
        "snap",
        3
      ],
      [
        "patch",
        0
      ],
      [
        "snap",
        4
      ],
      [
        "advice",
        3
      ],
      [
        "snap",
        5
      ],
      [
        "advice",
        4
      ],
      [
        "snap",
        6
      ],
      [
        "advice",
        5
      ],
      [
        "snap",
        7
      ]
    ],
    "observedAdvice": [
      [
        0,
        "NORMAL",
        0,
        0
      ],
      [
        1,
        "SEQUENTIAL",
        13,
        71
      ],
      [
        2,
        "RANDOM",
        29,
        97
      ],
      [
        0,
        "WILLNEED",
        0,
        173
      ],
      [
        2,
        "DONTNEED",
        17,
        83
      ],
      [
        1,
        "NOREUSE",
        89,
        0
      ]
    ],
    "observedPatch": [
      2,
      71,
      37,
      53
    ],
    "observedSnapshots": [
      [
        173,
        [
          13,
          13,
          89
        ],
        "520fa2a1af5cf417673b14daeb8e1e0832d594e02f271bd2909f9d323973b3e0"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "520fa2a1af5cf417673b14daeb8e1e0832d594e02f271bd2909f9d323973b3e0"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "520fa2a1af5cf417673b14daeb8e1e0832d594e02f271bd2909f9d323973b3e0"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "520fa2a1af5cf417673b14daeb8e1e0832d594e02f271bd2909f9d323973b3e0"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "3646fc3b005a50126e318d123f7f9f8b4b96c5e49f2cd6ba4cdf199f0578e2bc"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "3646fc3b005a50126e318d123f7f9f8b4b96c5e49f2cd6ba4cdf199f0578e2bc"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "3646fc3b005a50126e318d123f7f9f8b4b96c5e49f2cd6ba4cdf199f0578e2bc"
      ],
      [
        173,
        [
          13,
          13,
          89
        ],
        "3646fc3b005a50126e318d123f7f9f8b4b96c5e49f2cd6ba4cdf199f0578e2bc"
      ]
    ],
    "outcome": "host_file_advice_oracle_pass",
    "packageInstallAttempted": false,
    "patchBytes": 37,
    "patchCalls": 1,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "physicalStorageMeasured": false,
    "positionedPatchVisibleVerified": true,
    "positiveLengthCalls": 4,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "readAheadVerified": false,
    "run": "48380312653",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "a0d8a9a3921542c718a691df5db1ea023e36ff00",
    "stage": "complete",
    "systemWideCacheChangeAttempted": false,
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedIdentityOffsetsFlagsVerified": true,
    "zeroLengthCalls": 2
  },
  "artifact": {
    "id": 16323078733,
    "name": "black-host-file-advice-aggregate",
    "sizeBytes": 1179,
    "digest": "sha256:ef50aed230258bb44a4d8330f5876c5294fd66f4c17385d87317b8dd918d6bdd",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "0b08a24a2af3318add3273debaf504d833280e4e",
    "workflow": "ff049085e95338d10ca588004d4ab2862d241fc2"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact positive file advice observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_file_advice_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostFileAdviceExecuted,"scope");
 const advice=[[0,"NORMAL",0,0],[1,"SEQUENTIAL",13,71],[2,"RANDOM",29,97],[0,"WILLNEED",0,173],[2,"DONTNEED",17,83],[1,"NOREUSE",89,0]],patch=[2,71,37,53];
 const actions=[["snap",0],["advice",0],["snap",1],["advice",1],["snap",2],["advice",2],["snap",3],["patch",0],["snap",4],["advice",3],["snap",5],["advice",4],["snap",6],["advice",5],["snap",7]];
 const image=data(17,173),rows=[],calls=[];
 for(const [kind,i] of actions){
  if(kind==="snap"){req(i===rows.length,"snapshot order");rows.push([image.length,[13,13,89],sha(image)]);}
  else if(kind==="advice"){const row=advice[i];req(row[2]>=0&&row[2]<image.length&&row[3]>=0&&row[2]+row[3]<=image.length,"valid range");calls.push(row);}
  else{req(kind==="patch"&&i===0,"patch");data(patch[3],patch[2]).copy(image,patch[1]);}
 }
 for(const [k,v] of Object.entries({Actions:actions,Advice:calls,Patch:patch,Snapshots:rows}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 for(const [k,v] of Object.entries({AdviceCalls:6,ZeroLengthCalls:2,PositiveLengthCalls:4,PatchCalls:1,PatchBytes:37,FullReadbacks:3*rows.length,ComparedBytes:3*173*rows.length,ClosedDescriptors:3}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(rows.length===8&&new Set(calls.map(x=>x[1])).size===6&&calls.filter(x=>x[3]===0).length===2&&3*173*rows.length===4152,"exact totals");
 for(const k of ["androidFileAdviceExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","cacheEvictionVerified","readAheadVerified","cacheResidencyMeasured","physicalStorageMeasured","systemWideCacheChangeAttempted","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
 req(a.allOwnedObjectsRetired&&a.temporaryDirectoryRetired&&a.allSixAdviceCallsSucceeded&&a.adviceNonmutationVerified&&a.unchangedIdentityOffsetsFlagsVerified,"cleanup and scope");
}
verify(record);
const b=read("./host_file_advice/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-file-advice.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===279,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,adviceCalls:record.aggregate.adviceCalls,hostFileAdviceVerified:true,androidFileAdviceExecuted:false}));
