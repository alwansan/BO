import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48293476571.json"));
const expected={
  "run": 48293476571,
  "job": 148266701157,
  "sourceRevision": "c6db1a2f7fb0ee86b1ec93846a7c2390318f61dc",
  "workflowConclusion": "success",
  "regressionRun": 48293476338,
  "regressionJob": 148266700122,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48291624689,
    "archiveOnly": true,
    "negativeControlsRejected": 218,
    "maximumCounter": "18446744073709551614",
    "totalRead": "36893488147419103270",
    "hostEventfdSaturationVerified": true,
    "androidEventfdSaturationExecuted": false
  },
  "selfTest": {
    "expectedBatches": [
      [],
      [
        [
          0,
          "create",
          "a1"
        ],
        [
          0,
          "ignored",
          ""
        ]
      ],
      [],
      [
        [
          1,
          "create",
          "b1"
        ]
      ],
      [
        [
          1,
          "create",
          "b2"
        ]
      ],
      [],
      [
        [
          0,
          "create",
          "a3"
        ],
        [
          0,
          "ignored",
          ""
        ]
      ],
      [],
      [
        [
          1,
          "create",
          "b3"
        ]
      ],
      [
        [
          1,
          "ignored",
          ""
        ]
      ],
      []
    ],
    "expectedComparedBytes": 304,
    "expectedCreateEvents": 5,
    "expectedEmptyChecks": 11,
    "expectedEvents": 8,
    "expectedFileLengths": [
      23,
      29,
      31,
      37,
      41,
      43,
      47,
      53
    ],
    "expectedFileSha256": [
      "6091d0f04b3ffe318e79bd73d62e36c022d7d435003e563c210c0418b463c57c",
      "18c1499068df49766811d932b950332e3cad00f8fcb131e8ea07c0a018a80118",
      "17de51d546782606ea58d78df2e6b1bf290af93c6257b0bfb52e7d77d2eff84a",
      "e83ac6971ae00929c5fff1fcba40c0568f1db26b78ef3cc3355c3e7e39dfe54b",
      "e9c2e76b43726865eeea3a628fb91614fa037c0bb50319dd6242a136a59e87f4",
      "d769d9812396f38f4c2a06459ffc73d3845b28a0e0dfe70065e14c2d7f9f49b2",
      "68a67cb348ad59f0a606f537ac44dbaaf5b77c50e5ab90dbe27efba6767e873b",
      "9876d90b4a2214fc351061af91fe4000b80a6ce9f185c2a0ca514b5996bfb690"
    ],
    "expectedIgnoredEvents": 3,
    "expectedOperations": [
      [
        "initial"
      ],
      [
        "create",
        0,
        "a1",
        23
      ],
      [
        "create",
        0,
        "a2",
        29
      ],
      [
        "create",
        1,
        "b1",
        31
      ],
      [
        "create",
        1,
        "b2",
        37
      ],
      [
        "rearm",
        0
      ],
      [
        "create",
        0,
        "a3",
        41
      ],
      [
        "create",
        0,
        "a4",
        43
      ],
      [
        "create",
        1,
        "b3",
        47
      ],
      [
        "remove",
        1
      ],
      [
        "create",
        1,
        "b4",
        53
      ]
    ],
    "expectedReadiness": [
      0,
      1,
      0,
      1,
      1,
      0,
      1,
      0,
      1,
      1,
      0
    ],
    "fixtureAssertions": 14,
    "hostInotifyOneshotExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidInotifyOneshotExecuted": false,
    "blockingWaitTested": false,
    "cleanupError": false,
    "closedFileStreams": 16,
    "closedInotifyDescriptors": 1,
    "comparedBytes": 304,
    "concurrentCreatorsTested": false,
    "createEvents": 5,
    "emptyChecks": 11,
    "emulatorExecuted": false,
    "eventCount": 8,
    "evidenceKind": "host_linux_owned_inotify_oneshot",
    "expectedFileSha256": [
      "6091d0f04b3ffe318e79bd73d62e36c022d7d435003e563c210c0418b463c57c",
      "18c1499068df49766811d932b950332e3cad00f8fcb131e8ea07c0a018a80118",
      "17de51d546782606ea58d78df2e6b1bf290af93c6257b0bfb52e7d77d2eff84a",
      "e83ac6971ae00929c5fff1fcba40c0568f1db26b78ef3cc3355c3e7e39dfe54b",
      "e9c2e76b43726865eeea3a628fb91614fa037c0bb50319dd6242a136a59e87f4",
      "d769d9812396f38f4c2a06459ffc73d3845b28a0e0dfe70065e14c2d7f9f49b2",
      "68a67cb348ad59f0a606f537ac44dbaaf5b77c50e5ab90dbe27efba6767e873b",
      "9876d90b4a2214fc351061af91fe4000b80a6ce9f185c2a0ca514b5996bfb690"
    ],
    "explicitRemoveIgnoredVerified": true,
    "explicitWatchRemoves": 1,
    "externalNetworkUsed": false,
    "fileReadbackVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostInotifyOneshotVerified": true,
    "hostMachine": "x86_64",
    "ignoredEvents": 3,
    "inactiveWatchSuppressionVerified": true,
    "independentPersistentWatchVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedBatches": [
      [],
      [
        [
          0,
          "create",
          "a1"
        ],
        [
          0,
          "ignored",
          ""
        ]
      ],
      [],
      [
        [
          1,
          "create",
          "b1"
        ]
      ],
      [
        [
          1,
          "create",
          "b2"
        ]
      ],
      [],
      [
        [
          0,
          "create",
          "a3"
        ],
        [
          0,
          "ignored",
          ""
        ]
      ],
      [],
      [
        [
          1,
          "create",
          "b3"
        ]
      ],
      [
        [
          1,
          "ignored",
          ""
        ]
      ],
      []
    ],
    "observedFileLengths": [
      23,
      29,
      31,
      37,
      41,
      43,
      47,
      53
    ],
    "observedFileSha256": [
      "6091d0f04b3ffe318e79bd73d62e36c022d7d435003e563c210c0418b463c57c",
      "18c1499068df49766811d932b950332e3cad00f8fcb131e8ea07c0a018a80118",
      "17de51d546782606ea58d78df2e6b1bf290af93c6257b0bfb52e7d77d2eff84a",
      "e83ac6971ae00929c5fff1fcba40c0568f1db26b78ef3cc3355c3e7e39dfe54b",
      "e9c2e76b43726865eeea3a628fb91614fa037c0bb50319dd6242a136a59e87f4",
      "d769d9812396f38f4c2a06459ffc73d3845b28a0e0dfe70065e14c2d7f9f49b2",
      "68a67cb348ad59f0a606f537ac44dbaaf5b77c50e5ab90dbe27efba6767e873b",
      "9876d90b4a2214fc351061af91fe4000b80a6ce9f185c2a0ca514b5996bfb690"
    ],
    "observedOperations": [
      [
        "initial"
      ],
      [
        "create",
        0,
        "a1",
        23
      ],
      [
        "create",
        0,
        "a2",
        29
      ],
      [
        "create",
        1,
        "b1",
        31
      ],
      [
        "create",
        1,
        "b2",
        37
      ],
      [
        "rearm",
        0
      ],
      [
        "create",
        0,
        "a3",
        41
      ],
      [
        "create",
        0,
        "a4",
        43
      ],
      [
        "create",
        1,
        "b3",
        47
      ],
      [
        "remove",
        1
      ],
      [
        "create",
        1,
        "b4",
        53
      ]
    ],
    "observedReadiness": [
      0,
      1,
      0,
      1,
      1,
      0,
      1,
      0,
      1,
      1,
      0
    ],
    "oneShotAutoRetirementVerified": true,
    "outcome": "host_inotify_oneshot_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "postDrainIdleChecks": 11,
    "postRemoveSuppressionVerified": true,
    "privateAssetsUsed": false,
    "queueOverflowTested": false,
    "rawDescriptorsRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "rearmVerified": true,
    "renameTested": false,
    "retiredPollRegistrations": 1,
    "run": "48293476571",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "c6db1a2f7fb0ee86b1ec93846a7c2390318f61dc",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "watchAdds": 3,
    "watchDescriptorReuseRequired": false
  },
  "artifact": {
    "id": 16279418192,
    "name": "black-host-inotify-oneshot-aggregate",
    "sizeBytes": 1483,
    "digest": "sha256:03b4031717a46d733ec4d028e5e2894ed6ed86f78fad83020d4fe9c07483e9d2",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "e94e6f2c468c6bdd2235b936f69d410543df1ad0",
    "workflow": "4900e8002a6355503f0fc1e48ddde0801508838c"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact inotify one-shot observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_inotify_oneshot_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostInotifyOneshotExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","explicitRemoveIgnoredVerified","fileReadbackVerified","hostInotifyOneshotVerified","inactiveWatchSuppressionVerified","independentPersistentWatchVerified","oneShotAutoRetirementVerified","postRemoveSuppressionVerified","rearmVerified","temporaryDirectoryRetired"])req(a[k]===true,"measured "+k);
 for(const k of ["androidInotifyOneshotExecuted","blockingWaitTested","cleanupError","concurrentCreatorsTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","queueOverflowTested","rawDescriptorsRetained","rawPathsRetained","rawPayloadRetained","renameTested","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified","watchDescriptorReuseRequired"])req(a[k]===false,"no promotion "+k);
 const active=[true,true],batches=[],lengths=[],hashes=[];let adds=2,removes=0;
 for(const op of s.expectedOperations){
   const [kind,d,name,len]=op;let batch=[];
   if(kind==="initial"){}
   else if(kind==="rearm"){req(d===0&&!active[d],"rearm");active[d]=true;adds++;}
   else if(kind==="remove"){req(d===1&&active[d],"remove");active[d]=false;removes++;batch.push([d,"ignored",""]);}
   else {req(kind==="create"&&[0,1].includes(d),"create");const index=lengths.length;lengths.push(len);hashes.push(createHash("sha256").update(Buffer.from(Array.from({length:len},(_,i)=>(31*i+71*index+17)%251+1))).digest("hex"));if(active[d]){batch.push([d,"create",name]);if(d===0){batch.push([d,"ignored",""]);active[d]=false;}}}
   batches.push(batch);
 }
 const events=batches.flat(),readiness=batches.map(x=>Number(x.length>0));
 req(eq(a.observedOperations,s.expectedOperations)&&eq(a.observedBatches,batches)&&eq(s.expectedBatches,batches)&&eq(a.observedReadiness,readiness)&&eq(s.expectedReadiness,readiness),"independent watch model");
 req(eq(a.observedFileLengths,lengths)&&eq(s.expectedFileLengths,lengths)&&eq(a.observedFileSha256,hashes)&&eq(a.expectedFileSha256,hashes)&&eq(s.expectedFileSha256,hashes),"independent payload model");
 req(eq(active,[false,false])&&adds===3&&removes===1&&a.watchAdds===adds&&a.explicitWatchRemoves===removes&&events.length===8&&a.eventCount===8&&events.filter(x=>x[1]==="create").length===5&&a.createEvents===5&&events.filter(x=>x[1]==="ignored").length===3&&a.ignoredEvents===3,"event counts");
 req(batches.length===11&&a.emptyChecks===11&&a.postDrainIdleChecks===11&&lengths.reduce((x,y)=>x+y,0)===304&&a.comparedBytes===304&&a.closedFileStreams===16&&a.closedInotifyDescriptors===1&&a.retiredPollRegistrations===1,"retirement");
 req(r.priorArchiveVerification.negativeControlsRejected===218&&r.priorArchiveVerification.androidEventfdSaturationExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_inotify_oneshot/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-inotify-oneshot.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===265,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,eventCount:record.aggregate.eventCount,comparedBytes:record.aggregate.comparedBytes,hostInotifyOneshotVerified:true,androidInotifyOneshotExecuted:false}));
