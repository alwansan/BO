import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48365988708.json"));
const expected={
  "run": 48365988708,
  "job": 148524966104,
  "sourceRevision": "8efcbdd6d4eba48c1bdb724945c90f570216ef51",
  "workflowConclusion": "success",
  "regressionRun": 48365988467,
  "regressionJob": 148524965587,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48364043289,
    "archiveOnly": true,
    "negativeControlsRejected": 208,
    "comparedBytes": 260,
    "fchdirCalls": 5,
    "hostFchdirCwdVerified": true,
    "androidFchdirCwdExecuted": false
  },
  "selfTest": {
    "expectedAdvice": [
      [
        18,
        4096,
        4096
      ],
      [
        19,
        4096,
        4096
      ]
    ],
    "expectedAdviceCalls": 2,
    "expectedChildComparedBytes": 49152,
    "expectedChildExits": 2,
    "expectedChildPipeDescriptorsClosed": 4,
    "expectedChildReadbacks": 4,
    "expectedChildReports": 2,
    "expectedClosedMappings": 3,
    "expectedClosedParentPipeDescriptors": 4,
    "expectedComparedBytes": 98304,
    "expectedEofReads": 2,
    "expectedForks": 2,
    "expectedParentComparedBytes": 49152,
    "expectedParentReadbacks": 4,
    "expectedPatchBytes": 274,
    "expectedPatchCalls": 6,
    "expectedPatches": [
      [
        0,
        17,
        29,
        131
      ],
      [
        1,
        4127,
        47,
        149
      ],
      [
        2,
        8245,
        61,
        173
      ]
    ],
    "expectedPhases": [
      [
        [
          "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          "7004e328f4a88fda6857c4f9d2ab098b0391be7945561d147ffa973ddd539cb7",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "ad7facb2586fc6e966c004d7d1d16b024f5805ff7cb47c7a85dabd8b48892ca7",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            4096,
            0
          ]
        ],
        [
          "0fbfa459454f5e13e5b8becafc17fcf87a67a6e493747f80afc4a9d6e611f489",
          [
            "032bbc13ec497aabdd4f064f73840d750af3fa73c788f21e558b8673bf7084ee",
            "60ebbbc0876e2d873d12068cdc017dd0882c737eb4fc3cc8d375d969108caea6",
            "7939c72a1404473be6ccdacd6fdc94beae2d12e10b81b63732ecd216a07e41f0"
          ],
          [
            0,
            4049,
            0
          ]
        ],
        [
          "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            0,
            0
          ]
        ]
      ],
      [
        [
          "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          "902830a407e16c83c9f5ba0edacbc2c23f85271e460fea9b595722ec0af0ffaf",
          [
            "62ac1d229b980a952f25cee404a6d5979e223f8720e104ac3635cfa908aac3a0",
            "1291c759b01c5be16d78435f3300a6f5a35436f8d50cfec137f081f7a2f02523",
            "c730bf9c980071182983583473393369eedc5dc45173d9098269e8a411e1ea19"
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            0,
            0
          ]
        ]
      ]
    ],
    "fixtureAssertions": 12,
    "hostWipeonforkExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "adviceCalls": 2,
    "allOwnedObjectsRetired": true,
    "androidWipeonforkExecuted": false,
    "childComparedBytes": 49152,
    "childExitAndEofVerified": true,
    "childExits": 2,
    "childPatchesVerified": true,
    "childPipeDescriptorsClosed": 4,
    "childReadbacks": 4,
    "childReports": 2,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedMappings": 3,
    "closedParentPipeDescriptors": 4,
    "comparedBytes": 98304,
    "concurrentMutationTested": false,
    "deniedOperationsTested": false,
    "emulatorExecuted": false,
    "eofReads": 2,
    "evidenceKind": "host_linux_owned_madvise_wipeonfork",
    "execTested": false,
    "externalNetworkUsed": false,
    "forks": 2,
    "grandchildTested": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostWipeonforkVerified": true,
    "keepRestoresInheritanceVerified": true,
    "multithreadedForkTested": false,
    "nativeArm64Verified": false,
    "neighborPagesPreservedVerified": true,
    "nonRoot": true,
    "observedAdvice": [
      [
        18,
        4096,
        4096
      ],
      [
        19,
        4096,
        4096
      ]
    ],
    "observedPatches": [
      [
        0,
        17,
        29,
        131
      ],
      [
        1,
        4127,
        47,
        149
      ],
      [
        2,
        8245,
        61,
        173
      ]
    ],
    "observedPhases": [
      [
        [
          "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          "7004e328f4a88fda6857c4f9d2ab098b0391be7945561d147ffa973ddd539cb7",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "ad7facb2586fc6e966c004d7d1d16b024f5805ff7cb47c7a85dabd8b48892ca7",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            4096,
            0
          ]
        ],
        [
          "0fbfa459454f5e13e5b8becafc17fcf87a67a6e493747f80afc4a9d6e611f489",
          [
            "032bbc13ec497aabdd4f064f73840d750af3fa73c788f21e558b8673bf7084ee",
            "60ebbbc0876e2d873d12068cdc017dd0882c737eb4fc3cc8d375d969108caea6",
            "7939c72a1404473be6ccdacd6fdc94beae2d12e10b81b63732ecd216a07e41f0"
          ],
          [
            0,
            4049,
            0
          ]
        ],
        [
          "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            0,
            0
          ]
        ]
      ],
      [
        [
          "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          "902830a407e16c83c9f5ba0edacbc2c23f85271e460fea9b595722ec0af0ffaf",
          [
            "62ac1d229b980a952f25cee404a6d5979e223f8720e104ac3635cfa908aac3a0",
            "1291c759b01c5be16d78435f3300a6f5a35436f8d50cfec137f081f7a2f02523",
            "c730bf9c980071182983583473393369eedc5dc45173d9098269e8a411e1ea19"
          ],
          [
            0,
            0,
            0
          ]
        ],
        [
          "d6baf2de6abc5f4168c2e7dbbb10702f923b95401209ee6e9e100fd47448ed53",
          [
            "ac58c2e6f6bd3e555062958d995b7a2922b0f8b2e641018072df021648ed0a44",
            "b0c837fd103fb252834a936094bd00e18bc71575ba7aaa32d69cdb1e18ebba49",
            "1738853b1333b17c4b86fb8423b87b7ff9b6f216ff5266615f432bd2e2319762"
          ],
          [
            0,
            0,
            0
          ]
        ]
      ]
    ],
    "outcome": "host_madvise_wipeonfork_oracle_pass",
    "packageInstallAttempted": false,
    "pageBytes": 4096,
    "parentComparedBytes": 49152,
    "parentReadbacks": 4,
    "parentUnchangedVerified": true,
    "patchBytes": 274,
    "patchCalls": 6,
    "permissionsChanged": false,
    "physicalCowMeasured": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawAddressesRetained": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "rawPidsRetained": false,
    "run": "48365988708",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "8efcbdd6d4eba48c1bdb724945c90f570216ef51",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "wipeMiddleOnlyVerified": true
  },
  "artifact": {
    "id": 16315555291,
    "name": "black-host-madvise-wipeonfork-aggregate",
    "sizeBytes": 1617,
    "digest": "sha256:395ad295a313f757f6a46daa3f1ae0855259761c14891710c7ebf4951b614224",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "3f24a2eb930aa54cefeab568952b5a90bda4c8c0",
    "workflow": "06d6ef6c2fade924f01b2f7e0a99dfe242ce27de"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const data=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
const sha=b=>createHash("sha256").update(b).digest("hex");
function verify(r){
 req(eq(r,expected),"exact wipe/keep-on-fork observation");
 const a=r.aggregate,s=r.selfTest;
 req(a.stage==="complete"&&a.outcome==="host_madvise_wipeonfork_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostWipeonforkExecuted,"scope");
 const page=4096,advice=[[18,page,page],[19,page,page]],patches=[[0,17,29,131],[1,4127,47,149],[2,8245,61,173]];
 const initial=Buffer.concat([17,53,89].map(seed=>data(seed,page)));
 const view=b=>{const p=[0,1,2].map(i=>b.subarray(i*page,(i+1)*page));return [sha(b),p.map(sha),p.map(x=>x.reduce((n,v)=>n+Number(v===0),0))];};
 const phases=[0,1].map(i=>{const before=Buffer.from(initial);if(i===0)before.fill(0,page,2*page);const after=Buffer.from(before);for(const [slot,off,n,seed] of patches){req(off>=slot*page&&off+n<=(slot+1)*page,"bounded patch");data(seed+i,n).copy(after,off);}return [initial,before,after,initial].map(view);});
 for(const [k,v] of Object.entries({Advice:advice,Patches:patches,Phases:phases}))req(eq(a["observed"+k],v)&&eq(s["expected"+k],v),"independent "+k);
 for(const [k,v] of Object.entries({AdviceCalls:2,Forks:2,ChildReports:2,ChildExits:2,ParentReadbacks:4,ChildReadbacks:4,ComparedBytes:98304,ParentComparedBytes:49152,ChildComparedBytes:49152,PatchCalls:6,PatchBytes:274,ClosedMappings:3,ClosedParentPipeDescriptors:4,ChildPipeDescriptorsClosed:4,EofReads:2}))req(a[k[0].toLowerCase()+k.slice(1)]===v&&s["expected"+k]===v,"count "+k);
 req(eq(phases.map(p=>p.map(x=>x[2])),[[[0,0,0],[0,4096,0],[0,4049,0],[0,0,0]],[[0,0,0],[0,0,0],[0,0,0],[0,0,0]]]),"range-local zero counts");
 for(const k of ["androidWipeonforkExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","concurrentMutationTested","multithreadedForkTested","physicalCowMeasured","execTested","deniedOperationsTested","grandchildTested","cleanupError","externalNetworkUsed","privateAssetsUsed"])req(a[k]===false,"scope "+k);
 req(a.allOwnedObjectsRetired&&a.parentUnchangedVerified&&a.neighborPagesPreservedVerified&&a.keepRestoresInheritanceVerified,"retirement and inheritance");
}
verify(record);
const b=read("./host_madvise_wipeonfork/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-madvise-wipeonfork.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===245,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,adviceCalls:record.aggregate.adviceCalls,hostWipeonforkVerified:true,androidWipeonforkExecuted:false}));
