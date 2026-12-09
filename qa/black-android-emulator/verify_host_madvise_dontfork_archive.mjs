import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48403819166.json"));
const expected={
  "run": 48403819166,
  "job": 148660504862,
  "sourceRevision": "9046b8d97aa3ab11f8d53b24db74efea8d9676ee",
  "workflowConclusion": "success",
  "regressionRun": 48403819042,
  "regressionJob": 148660504586,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48401843688,
    "archiveOnly": true,
    "negativeControlsRejected": 210,
    "comparedBytes": 222,
    "directoryViews": 24,
    "hostDirectoryRecreationVerified": true,
    "androidDirectoryRecreationExecuted": false
  },
  "selfTest": {
    "expectedAbsentChildPages": 4,
    "expectedAdviceCalls": 4,
    "expectedChildComparedBytes": 65536,
    "expectedChildExitCodes": [
      0,
      0,
      0,
      0,
      0
    ],
    "expectedChildMapViews": 5,
    "expectedChildPageViews": 20,
    "expectedChildRows": [
      [
        "initial",
        -1,
        [
          1,
          1,
          1,
          1
        ],
        [
          "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
          "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
          "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
          "cf3d6cf758e9e72b828e5eb0d57be4c74a8429fe8e92b0fae9b18e30cbe4d207"
        ]
      ],
      [
        "dontfork",
        1,
        [
          1,
          0,
          1,
          1
        ],
        [
          "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
          null,
          "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
          "cf3d6cf758e9e72b828e5eb0d57be4c74a8429fe8e92b0fae9b18e30cbe4d207"
        ]
      ],
      [
        "dontfork",
        3,
        [
          1,
          0,
          1,
          0
        ],
        [
          "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
          null,
          "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
          null
        ]
      ],
      [
        "dofork",
        1,
        [
          1,
          1,
          1,
          0
        ],
        [
          "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
          "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
          "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
          null
        ]
      ],
      [
        "dofork",
        3,
        [
          1,
          1,
          1,
          1
        ],
        [
          "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
          "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
          "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
          "cf3d6cf758e9e72b828e5eb0d57be4c74a8429fe8e92b0fae9b18e30cbe4d207"
        ]
      ]
    ],
    "expectedClosedMappings": 1,
    "expectedForkCalls": 5,
    "expectedPageHashes": [
      "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
      "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
      "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
      "cf3d6cf758e9e72b828e5eb0d57be4c74a8429fe8e92b0fae9b18e30cbe4d207"
    ],
    "expectedParentComparedBytes": 98304,
    "expectedParentMapViews": 6,
    "expectedParentPageViews": 24,
    "expectedParentRows": [
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ]
    ],
    "expectedPlan": [
      [
        "initial",
        -1
      ],
      [
        "dontfork",
        1
      ],
      [
        "dontfork",
        3
      ],
      [
        "dofork",
        1
      ],
      [
        "dofork",
        3
      ]
    ],
    "expectedPresentChildPages": 16,
    "expectedReapedChildren": 5,
    "expectedTotalComparedBytes": 163840,
    "fixtureAssertions": 12,
    "hostMadviseDontforkExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "absentChildPages": 4,
    "absentPagesAccessed": false,
    "adviceCalls": 4,
    "allOwnedObjectsRetired": true,
    "androidMadviseDontforkExecuted": false,
    "childComparedBytes": 65536,
    "childExitCodes": [
      0,
      0,
      0,
      0,
      0
    ],
    "childMapCoverageConfirmedByExit": true,
    "childMapViews": 5,
    "childPageViews": 20,
    "cleanupError": false,
    "closedMappings": 1,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_madvise_dontfork",
    "exactInheritedBytesConfirmedByExit": true,
    "externalNetworkUsed": false,
    "forkCalls": 5,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostMadviseDontforkVerified": true,
    "nativeArm64Verified": false,
    "neighborPagesPreservedVerified": true,
    "nonRoot": true,
    "normalChildExitsVerified": true,
    "observedChildRows": [
      [
        "initial",
        -1,
        [
          1,
          1,
          1,
          1
        ],
        [
          "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
          "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
          "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
          "cf3d6cf758e9e72b828e5eb0d57be4c74a8429fe8e92b0fae9b18e30cbe4d207"
        ]
      ],
      [
        "dontfork",
        1,
        [
          1,
          0,
          1,
          1
        ],
        [
          "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
          null,
          "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
          "cf3d6cf758e9e72b828e5eb0d57be4c74a8429fe8e92b0fae9b18e30cbe4d207"
        ]
      ],
      [
        "dontfork",
        3,
        [
          1,
          0,
          1,
          0
        ],
        [
          "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
          null,
          "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
          null
        ]
      ],
      [
        "dofork",
        1,
        [
          1,
          1,
          1,
          0
        ],
        [
          "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
          "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
          "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
          null
        ]
      ],
      [
        "dofork",
        3,
        [
          1,
          1,
          1,
          1
        ],
        [
          "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
          "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
          "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
          "cf3d6cf758e9e72b828e5eb0d57be4c74a8429fe8e92b0fae9b18e30cbe4d207"
        ]
      ]
    ],
    "observedParentRows": [
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ],
      [
        1,
        1,
        1,
        1
      ]
    ],
    "observedPlan": [
      [
        "initial",
        -1
      ],
      [
        "dontfork",
        1
      ],
      [
        "dontfork",
        3
      ],
      [
        "dofork",
        1
      ],
      [
        "dofork",
        3
      ]
    ],
    "outcome": "host_madvise_dontfork_oracle_pass",
    "packageInstallAttempted": false,
    "pageHashes": [
      "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
      "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
      "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762",
      "cf3d6cf758e9e72b828e5eb0d57be4c74a8429fe8e92b0fae9b18e30cbe4d207"
    ],
    "parentComparedBytes": 98304,
    "parentMapViews": 6,
    "parentPageViews": 24,
    "permissionsChanged": false,
    "physicalMemoryInspected": false,
    "physicalPhonePairVerified": false,
    "presentChildPages": 16,
    "privateAssetsUsed": false,
    "rangeLocalExclusionVerified": true,
    "rangeLocalRestorationVerified": true,
    "rawAddressesRetained": false,
    "rawMapRowsRetained": false,
    "rawPayloadRetained": false,
    "rawPidsRetained": false,
    "reapedChildren": 5,
    "run": "48403819166",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "9046b8d97aa3ab11f8d53b24db74efea8d9676ee",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "totalComparedBytes": 163840,
    "unchangedParentMapBytesVerified": true
  },
  "artifact": {
    "id": 16333527447,
    "name": "black-host-madvise-dontfork-aggregate",
    "sizeBytes": 1228,
    "digest": "sha256:23b24457b1ecc6f38646e9787057acc41c20ee6b61e93965cc9bf537ae1dea24",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "b723e47b7fac30b0c37e5696f17ede730319ba0e",
    "workflow": "8dcab633ecc73e0298f2f352f586e489e4fc35a8"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact madvise fork inclusion observation");
 const a=r.aggregate,s=r.selfTest,page=4096;
 const plan=[["initial",-1],["dontfork",1],["dontfork",3],["dofork",1],["dofork",3]];
 const hashes=[17,53,89,125].map(seed=>sha(data(seed,page)));
 const bits=[1,1,1,1],rows=[];
 for(const [mode,i] of plan){
  if(mode==="dontfork"){req(bits[i]===1,"valid exclusion");bits[i]=0;}
  else if(mode==="dofork"){req(bits[i]===0,"valid restoration");bits[i]=1;}
  else req(mode==="initial"&&i===-1,"baseline");
  rows.push([mode,i,[...bits],hashes.map((h,j)=>bits[j]?h:null)]);
 }
 const n=rows.length,parent=Array.from({length:n+1},()=>[1,1,1,1]),present=rows.reduce((t,x)=>t+x[2].reduce((m,b)=>m+b,0),0);
 for(const [k,v] of Object.entries({Plan:plan,ChildRows:rows,ParentRows:parent}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 req(eq(a.pageHashes,hashes)&&eq(s.expectedPageHashes,hashes),"page hashes");
 for(const [k,v] of Object.entries({AdviceCalls:n-1,ForkCalls:n,ReapedChildren:n,ChildExitCodes:Array(n).fill(0),ChildMapViews:n,ChildPageViews:4*n,PresentChildPages:present,AbsentChildPages:4*n-present,ParentMapViews:parent.length,ParentPageViews:4*parent.length,ChildComparedBytes:page*present,ParentComparedBytes:page*4*parent.length,TotalComparedBytes:page*(present+4*parent.length),ClosedMappings:1}))req(eq(a[k[0].toLowerCase()+k.slice(1)],v)&&eq(s["expected"+k],v),"count "+k);
 req(present===16&&a.totalComparedBytes===163840&&a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_madvise_dontfork_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostMadviseDontforkExecuted,"scope");
 for(const k of ["hostMadviseDontforkVerified","rangeLocalExclusionVerified","rangeLocalRestorationVerified","childMapCoverageConfirmedByExit","exactInheritedBytesConfirmedByExit","unchangedParentMapBytesVerified","neighborPagesPreservedVerified","normalChildExitsVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidMadviseDontforkExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","absentPagesAccessed","physicalMemoryInspected","rawAddressesRetained","rawMapRowsRetained","rawPidsRetained","rawPayloadRetained","concurrentMutationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_madvise_dontfork/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-madvise-dontfork.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===276,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,totalComparedBytes:record.aggregate.totalComparedBytes,childPageViews:record.aggregate.childPageViews,parentPageViews:record.aggregate.parentPageViews,hostMadviseDontforkVerified:true,androidMadviseDontforkExecuted:false}));
