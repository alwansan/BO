import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48427527314.json"));
const expected={
  "run": 48427527314,
  "job": 148745035662,
  "sourceRevision": "dfdd21a57ebf222f07ba45091819dbc9c5d4b593",
  "workflowConclusion": "success",
  "regressionRun": 48427527142,
  "regressionJob": 148745035140,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48425685027,
    "archiveOnly": true,
    "negativeControlsRejected": 394,
    "acquireCalls": 6,
    "comparedBytes": 896,
    "hostProcessRwlockVerified": true,
    "androidProcessRwlockExecuted": false
  },
  "selfTest": {
    "expectedCallbackCalls": 2,
    "expectedCallbackIdentityChecks": 2,
    "expectedCallbacks": [
      [
        0,
        0,
        0,
        "m"
      ],
      [
        1,
        1,
        3,
        "t"
      ]
    ],
    "expectedComparedBytes": 3072,
    "expectedFinalCounts": [
      1,
      1
    ],
    "expectedGuardComparedBytes": 1024,
    "expectedGuardDigest": "70ff281e2712d44f0c3a55c8a9b2d122fd0b67948bac204efdd3117b0363f015",
    "expectedGuardReadbacks": 16,
    "expectedImageViews": 32,
    "expectedOnceCalls": 12,
    "expectedPhases": 5,
    "expectedPlan": [
      [
        "m",
        [
          [
            0,
            "once"
          ],
          [
            0,
            "write",
            7,
            19,
            41
          ],
          [
            0,
            "once"
          ]
        ]
      ],
      [
        "t",
        [
          [
            1,
            "once"
          ],
          [
            0,
            "once"
          ],
          [
            1,
            "write",
            13,
            23,
            67
          ],
          [
            1,
            "once"
          ]
        ]
      ],
      [
        "m",
        [
          [
            1,
            "once"
          ],
          [
            0,
            "write",
            71,
            17,
            89
          ],
          [
            0,
            "once"
          ]
        ]
      ],
      [
        "t",
        [
          [
            0,
            "once"
          ],
          [
            1,
            "once"
          ],
          [
            1,
            "write",
            63,
            29,
            113
          ],
          [
            1,
            "once"
          ]
        ]
      ],
      [
        "t",
        [
          [
            1,
            "once"
          ],
          [
            0,
            "once"
          ]
        ]
      ]
    ],
    "expectedRows": [
      [
        0,
        0,
        "m",
        [
          1,
          0
        ],
        [
          "acfcdf2d2af181c586ef8aa8e946fa553ce3916a7c50623f2b9d8b68ce7e73d0",
          "2ea9ab9198d1638007400cd2c3bef1cc745b864b76011a0e1bc52180ac6452d4"
        ]
      ],
      [
        1,
        0,
        "m",
        [
          1,
          0
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "2ea9ab9198d1638007400cd2c3bef1cc745b864b76011a0e1bc52180ac6452d4"
        ]
      ],
      [
        2,
        0,
        "m",
        [
          1,
          0
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "2ea9ab9198d1638007400cd2c3bef1cc745b864b76011a0e1bc52180ac6452d4"
        ]
      ],
      [
        3,
        1,
        "t",
        [
          1,
          1
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "7b0fd9b8575c883058c5a6ef5e476f899f485af32d7776db6c30652c69ff57a6"
        ]
      ],
      [
        4,
        1,
        "t",
        [
          1,
          1
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "7b0fd9b8575c883058c5a6ef5e476f899f485af32d7776db6c30652c69ff57a6"
        ]
      ],
      [
        5,
        1,
        "t",
        [
          1,
          1
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        6,
        1,
        "t",
        [
          1,
          1
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        7,
        2,
        "m",
        [
          1,
          1
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        8,
        2,
        "m",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        9,
        2,
        "m",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        10,
        3,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        11,
        3,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        12,
        3,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "21df23cc89f93e0ce3a6eb18d267ec1935e2600e54073b333596de5611838066"
        ]
      ],
      [
        13,
        3,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "21df23cc89f93e0ce3a6eb18d267ec1935e2600e54073b333596de5611838066"
        ]
      ],
      [
        14,
        4,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "21df23cc89f93e0ce3a6eb18d267ec1935e2600e54073b333596de5611838066"
        ]
      ],
      [
        15,
        4,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "21df23cc89f93e0ce3a6eb18d267ec1935e2600e54073b333596de5611838066"
        ]
      ]
    ],
    "expectedSteps": 16,
    "expectedThreadIdentityChecks": 5,
    "expectedThreadsJoined": 3,
    "expectedWrites": [
      [
        1,
        0,
        7,
        19,
        41
      ],
      [
        5,
        1,
        13,
        23,
        67
      ],
      [
        8,
        0,
        71,
        17,
        89
      ],
      [
        12,
        1,
        63,
        29,
        113
      ]
    ],
    "expectedWrittenBytes": 88,
    "fixtureAssertions": 12,
    "hostPthreadOnceExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "allWorkersJoinedVerified": true,
    "androidPthreadOnceExecuted": false,
    "callbackCalls": 2,
    "callbackCancellationTested": false,
    "callbackIdentityChecks": 2,
    "callbackThreadIdentityVerified": true,
    "cleanupError": false,
    "comparedBytes": 3072,
    "concurrentOnceTested": false,
    "crossThreadVisibilityVerified": true,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_pthread_once",
    "exactOnceCountsVerified": true,
    "externalNetworkUsed": false,
    "finalCounts": [
      1,
      1
    ],
    "guardComparedBytes": 1024,
    "guardDigest": "70ff281e2712d44f0c3a55c8a9b2d122fd0b67948bac204efdd3117b0363f015",
    "guardPreservedVerified": true,
    "guardReadbacks": 16,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPthreadOnceVerified": true,
    "imageViews": 32,
    "independentControlsVerified": true,
    "modifiedImagesPreservedVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedCallbacks": [
      [
        0,
        0,
        0,
        "m"
      ],
      [
        1,
        1,
        3,
        "t"
      ]
    ],
    "observedPlan": [
      [
        "m",
        [
          [
            0,
            "once"
          ],
          [
            0,
            "write",
            7,
            19,
            41
          ],
          [
            0,
            "once"
          ]
        ]
      ],
      [
        "t",
        [
          [
            1,
            "once"
          ],
          [
            0,
            "once"
          ],
          [
            1,
            "write",
            13,
            23,
            67
          ],
          [
            1,
            "once"
          ]
        ]
      ],
      [
        "m",
        [
          [
            1,
            "once"
          ],
          [
            0,
            "write",
            71,
            17,
            89
          ],
          [
            0,
            "once"
          ]
        ]
      ],
      [
        "t",
        [
          [
            0,
            "once"
          ],
          [
            1,
            "once"
          ],
          [
            1,
            "write",
            63,
            29,
            113
          ],
          [
            1,
            "once"
          ]
        ]
      ],
      [
        "t",
        [
          [
            1,
            "once"
          ],
          [
            0,
            "once"
          ]
        ]
      ]
    ],
    "observedRows": [
      [
        0,
        0,
        "m",
        [
          1,
          0
        ],
        [
          "acfcdf2d2af181c586ef8aa8e946fa553ce3916a7c50623f2b9d8b68ce7e73d0",
          "2ea9ab9198d1638007400cd2c3bef1cc745b864b76011a0e1bc52180ac6452d4"
        ]
      ],
      [
        1,
        0,
        "m",
        [
          1,
          0
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "2ea9ab9198d1638007400cd2c3bef1cc745b864b76011a0e1bc52180ac6452d4"
        ]
      ],
      [
        2,
        0,
        "m",
        [
          1,
          0
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "2ea9ab9198d1638007400cd2c3bef1cc745b864b76011a0e1bc52180ac6452d4"
        ]
      ],
      [
        3,
        1,
        "t",
        [
          1,
          1
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "7b0fd9b8575c883058c5a6ef5e476f899f485af32d7776db6c30652c69ff57a6"
        ]
      ],
      [
        4,
        1,
        "t",
        [
          1,
          1
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "7b0fd9b8575c883058c5a6ef5e476f899f485af32d7776db6c30652c69ff57a6"
        ]
      ],
      [
        5,
        1,
        "t",
        [
          1,
          1
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        6,
        1,
        "t",
        [
          1,
          1
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        7,
        2,
        "m",
        [
          1,
          1
        ],
        [
          "3d34abe4a6a24ad7383ddd0a9c533f28a4a0ce18778fffd7c51395e8ab93498c",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        8,
        2,
        "m",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        9,
        2,
        "m",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        10,
        3,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        11,
        3,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "ffeffff9816ed1ace3b6e7e512494de839a0f48834668cd6f1450cf5773cbf52"
        ]
      ],
      [
        12,
        3,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "21df23cc89f93e0ce3a6eb18d267ec1935e2600e54073b333596de5611838066"
        ]
      ],
      [
        13,
        3,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "21df23cc89f93e0ce3a6eb18d267ec1935e2600e54073b333596de5611838066"
        ]
      ],
      [
        14,
        4,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "21df23cc89f93e0ce3a6eb18d267ec1935e2600e54073b333596de5611838066"
        ]
      ],
      [
        15,
        4,
        "t",
        [
          1,
          1
        ],
        [
          "fa1b713a3490045c7666a941f73706c8e9ba3633d428fc78bbce16e32cdd5296",
          "21df23cc89f93e0ce3a6eb18d267ec1935e2600e54073b333596de5611838066"
        ]
      ]
    ],
    "observedWrites": [
      [
        1,
        0,
        7,
        19,
        41
      ],
      [
        5,
        1,
        13,
        23,
        67
      ],
      [
        8,
        0,
        71,
        17,
        89
      ],
      [
        12,
        1,
        63,
        29,
        113
      ]
    ],
    "onceCalls": 12,
    "outcome": "host_pthread_once_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "phases": 5,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawPayloadRetained": false,
    "rawThreadIdsRetained": false,
    "run": "48427527314",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "dfdd21a57ebf222f07ba45091819dbc9c5d4b593",
    "stage": "complete",
    "steps": 16,
    "threadIdentityChecks": 5,
    "threadsJoined": 3,
    "timingPerformanceVerified": false,
    "writtenBytes": 88
  },
  "artifact": {
    "id": 16345741622,
    "name": "black-host-pthread-once-aggregate",
    "sizeBytes": 1514,
    "digest": "sha256:92a6f7c78bc8b51a51bfb41133b1af39193c2dc16fdeea7daa5314ad4ef4ffe3",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "308ce07fbc07984034da813773727481fe232588",
    "workflow": "b971b24bab2df3e72e9399ba38aba630cfbe1f28"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const payload=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact observed pthread_once archive");
 const a=r.aggregate,s=r.selfTest;
 const plan=[["m",[[0,"once"],[0,"write",7,19,41],[0,"once"]]],["t",[[1,"once"],[0,"once"],[1,"write",13,23,67],[1,"once"]]],["m",[[1,"once"],[0,"write",71,17,89],[0,"once"]]],["t",[[0,"once"],[1,"once"],[1,"write",63,29,113],[1,"once"]]],["t",[[1,"once"],[0,"once"]]]];
 const images=[Buffer.alloc(96),Buffer.alloc(96)],counts=[0,0],rows=[],callbacks=[],writes=[];
 let calls=0,wb=0,threads=0;
 for(const [phase,[actor,ops]] of plan.entries()){
  threads+=Number(actor==="t");
  for(const op of ops){
   const [slot,kind,off,len,seed]=op,step=rows.length;
   if(kind==="once"){calls++;if(counts[slot]===0){counts[slot]++;payload([17,97][slot],96).copy(images[slot]);callbacks.push([slot,phase,step,actor]);}}
   else{req(counts[slot]===1&&off>=0&&len>0&&off+len<=96,"valid write");payload(seed,len).copy(images[slot],off);writes.push([step,slot,off,len,seed]);wb+=len;}
   rows.push([step,phase,actor,[...counts],images.map(sha)]);
  }
 }
 for(const [k,v] of Object.entries({Plan:plan,Rows:rows,Callbacks:callbacks,Writes:writes}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 req(eq(a.finalCounts,counts)&&eq(s.expectedFinalCounts,counts),"final counts");
 const checks={Phases:plan.length,OnceCalls:calls,CallbackCalls:callbacks.length,ThreadsJoined:threads,Steps:rows.length,ImageViews:2*rows.length,ComparedBytes:192*rows.length,GuardReadbacks:rows.length,GuardComparedBytes:64*rows.length,WrittenBytes:wb,ThreadIdentityChecks:plan.length,CallbackIdentityChecks:callbacks.length};
 for(const [k,v] of Object.entries(checks))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(a.guardDigest===sha(payload(53,64))&&s.expectedGuardDigest===a.guardDigest,"guard digest");
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_pthread_once_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostPthreadOnceExecuted,"scope");
 for(const k of ["hostPthreadOnceVerified","independentControlsVerified","exactOnceCountsVerified","callbackThreadIdentityVerified","crossThreadVisibilityVerified","modifiedImagesPreservedVerified","guardPreservedVerified","allWorkersJoinedVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidPthreadOnceExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","rawAddressesRetained","rawThreadIdsRetained","rawPayloadRetained","concurrentOnceTested","callbackCancellationTested","deniedOperationsTested","cleanupError","externalNetworkUsed","privateAssetsUsed","timingPerformanceVerified"])req(a[k]===false,"scope "+k);
}
verify(record);
const b=read("./host_pthread_once/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pthread-once.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===470,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,onceCalls:record.aggregate.onceCalls,comparedBytes:record.aggregate.comparedBytes,hostPthreadOnceVerified:true,androidPthreadOnceExecuted:false}));
