import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48310899555.json"));
const expected={
  "run": 48310899555,
  "job": 148327462221,
  "sourceRevision": "c7ef45c6e4e17d9d18aab2517646934625baa634",
  "workflowConclusion": "success",
  "regressionRun": 48310898305,
  "regressionJob": 148327458377,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48309242169,
    "archiveOnly": true,
    "negativeControlsRejected": 166,
    "comparedBytes": 1155,
    "readbacks": 15,
    "hostRelativeSymlinkVerified": true,
    "androidRelativeSymlinkExecuted": false
  },
  "selfTest": {
    "expectedAttributeComparedBytes": 420,
    "expectedAttributeSha256": [
      [
        [
          null,
          null
        ],
        [
          null,
          null
        ],
        [
          null,
          null
        ]
      ],
      [
        [
          "8387964bb039cc6bbe8fd7711c2a86010f3ac9235da4f4b536462f8263730e1d",
          null
        ],
        [
          "8387964bb039cc6bbe8fd7711c2a86010f3ac9235da4f4b536462f8263730e1d",
          null
        ],
        [
          null,
          null
        ]
      ],
      [
        [
          "8387964bb039cc6bbe8fd7711c2a86010f3ac9235da4f4b536462f8263730e1d",
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        ],
        [
          "8387964bb039cc6bbe8fd7711c2a86010f3ac9235da4f4b536462f8263730e1d",
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        ],
        [
          "159d348f2c21ed262e87fe06514d3c63e6d1b37a17f9e10962d29ec6c8abcb7b",
          null
        ]
      ],
      [
        [
          "3f1c326f579937ea0c4f0b2512b1f842f515d8d867a5183fd31a90545c8444e7",
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        ],
        [
          "3f1c326f579937ea0c4f0b2512b1f842f515d8d867a5183fd31a90545c8444e7",
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        ],
        [
          "159d348f2c21ed262e87fe06514d3c63e6d1b37a17f9e10962d29ec6c8abcb7b",
          null
        ]
      ],
      [
        [
          "3f1c326f579937ea0c4f0b2512b1f842f515d8d867a5183fd31a90545c8444e7",
          null
        ],
        [
          "3f1c326f579937ea0c4f0b2512b1f842f515d8d867a5183fd31a90545c8444e7",
          null
        ],
        [
          "88d2952c8c7bdb100ca9f18e2bb0ea30a27ec1e27ee0878d18c0bc293401054c",
          null
        ]
      ],
      [
        [
          null,
          null
        ],
        [
          null,
          null
        ],
        [
          "88d2952c8c7bdb100ca9f18e2bb0ea30a27ec1e27ee0878d18c0bc293401054c",
          null
        ]
      ],
      [
        [
          null,
          null
        ],
        [
          null,
          null
        ],
        [
          null,
          null
        ]
      ]
    ],
    "expectedClosedDescriptors": 3,
    "expectedFileComparedBytes": 1939,
    "expectedListChecks": 21,
    "expectedMissingGets": 26,
    "expectedOffsets": [
      11,
      19,
      23
    ],
    "expectedOperations": [
      [],
      [
        [
          "create",
          0,
          0,
          0
        ]
      ],
      [
        [
          "create",
          1,
          1,
          1
        ],
        [
          "create",
          2,
          0,
          2
        ]
      ],
      [
        [
          "replace",
          1,
          0,
          3
        ]
      ],
      [
        [
          "remove",
          0,
          1,
          -1
        ],
        [
          "replace",
          2,
          0,
          4
        ]
      ],
      [
        [
          "remove",
          1,
          0,
          -1
        ]
      ],
      [
        [
          "remove",
          2,
          0,
          -1
        ]
      ]
    ],
    "expectedStates": [
      [
        [
          -1,
          -1
        ],
        [
          -1,
          -1
        ],
        [
          -1,
          -1
        ]
      ],
      [
        [
          0,
          -1
        ],
        [
          0,
          -1
        ],
        [
          -1,
          -1
        ]
      ],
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
          -1
        ]
      ],
      [
        [
          3,
          1
        ],
        [
          3,
          1
        ],
        [
          2,
          -1
        ]
      ],
      [
        [
          3,
          -1
        ],
        [
          3,
          -1
        ],
        [
          4,
          -1
        ]
      ],
      [
        [
          -1,
          -1
        ],
        [
          -1,
          -1
        ],
        [
          4,
          -1
        ]
      ],
      [
        [
          -1,
          -1
        ],
        [
          -1,
          -1
        ],
        [
          -1,
          -1
        ]
      ]
    ],
    "expectedSuccessfulGets": 16,
    "fixtureAssertions": 14,
    "hostUserXattrExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidUserXattrExecuted": false,
    "attributeComparedBytes": 420,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 3,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_user_xattr",
    "externalNetworkUsed": false,
    "fileComparedBytes": 1939,
    "fileImageAndOffsetsUnchangedVerified": true,
    "fileModeOwnerUnchangedVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostUserXattrVerified": true,
    "independentFileIsolationVerified": true,
    "listChecks": 21,
    "missingGets": 26,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedAttributeSha256": [
      [
        [
          null,
          null
        ],
        [
          null,
          null
        ],
        [
          null,
          null
        ]
      ],
      [
        [
          "8387964bb039cc6bbe8fd7711c2a86010f3ac9235da4f4b536462f8263730e1d",
          null
        ],
        [
          "8387964bb039cc6bbe8fd7711c2a86010f3ac9235da4f4b536462f8263730e1d",
          null
        ],
        [
          null,
          null
        ]
      ],
      [
        [
          "8387964bb039cc6bbe8fd7711c2a86010f3ac9235da4f4b536462f8263730e1d",
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        ],
        [
          "8387964bb039cc6bbe8fd7711c2a86010f3ac9235da4f4b536462f8263730e1d",
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        ],
        [
          "159d348f2c21ed262e87fe06514d3c63e6d1b37a17f9e10962d29ec6c8abcb7b",
          null
        ]
      ],
      [
        [
          "3f1c326f579937ea0c4f0b2512b1f842f515d8d867a5183fd31a90545c8444e7",
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        ],
        [
          "3f1c326f579937ea0c4f0b2512b1f842f515d8d867a5183fd31a90545c8444e7",
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
        ],
        [
          "159d348f2c21ed262e87fe06514d3c63e6d1b37a17f9e10962d29ec6c8abcb7b",
          null
        ]
      ],
      [
        [
          "3f1c326f579937ea0c4f0b2512b1f842f515d8d867a5183fd31a90545c8444e7",
          null
        ],
        [
          "3f1c326f579937ea0c4f0b2512b1f842f515d8d867a5183fd31a90545c8444e7",
          null
        ],
        [
          "88d2952c8c7bdb100ca9f18e2bb0ea30a27ec1e27ee0878d18c0bc293401054c",
          null
        ]
      ],
      [
        [
          null,
          null
        ],
        [
          null,
          null
        ],
        [
          "88d2952c8c7bdb100ca9f18e2bb0ea30a27ec1e27ee0878d18c0bc293401054c",
          null
        ]
      ],
      [
        [
          null,
          null
        ],
        [
          null,
          null
        ],
        [
          null,
          null
        ]
      ]
    ],
    "observedFileSha256": [
      [
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "8c5ec6a7b3f7d7937881a2c5e9b155e855cbff522099f307c21c1d7bed134ec0"
      ],
      [
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "8c5ec6a7b3f7d7937881a2c5e9b155e855cbff522099f307c21c1d7bed134ec0"
      ],
      [
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "8c5ec6a7b3f7d7937881a2c5e9b155e855cbff522099f307c21c1d7bed134ec0"
      ],
      [
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "8c5ec6a7b3f7d7937881a2c5e9b155e855cbff522099f307c21c1d7bed134ec0"
      ],
      [
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "8c5ec6a7b3f7d7937881a2c5e9b155e855cbff522099f307c21c1d7bed134ec0"
      ],
      [
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "8c5ec6a7b3f7d7937881a2c5e9b155e855cbff522099f307c21c1d7bed134ec0"
      ],
      [
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "9cb268254aba2482f900c8234d44c59647e598f011e7103c7a534c449f718f22",
        "8c5ec6a7b3f7d7937881a2c5e9b155e855cbff522099f307c21c1d7bed134ec0"
      ]
    ],
    "observedOperations": [
      [],
      [
        [
          "create",
          0,
          0,
          0
        ]
      ],
      [
        [
          "create",
          1,
          1,
          1
        ],
        [
          "create",
          2,
          0,
          2
        ]
      ],
      [
        [
          "replace",
          1,
          0,
          3
        ]
      ],
      [
        [
          "remove",
          0,
          1,
          -1
        ],
        [
          "replace",
          2,
          0,
          4
        ]
      ],
      [
        [
          "remove",
          1,
          0,
          -1
        ]
      ],
      [
        [
          "remove",
          2,
          0,
          -1
        ]
      ]
    ],
    "observedStates": [
      [
        [
          -1,
          -1
        ],
        [
          -1,
          -1
        ],
        [
          -1,
          -1
        ]
      ],
      [
        [
          0,
          -1
        ],
        [
          0,
          -1
        ],
        [
          -1,
          -1
        ]
      ],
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
          -1
        ]
      ],
      [
        [
          3,
          1
        ],
        [
          3,
          1
        ],
        [
          2,
          -1
        ]
      ],
      [
        [
          3,
          -1
        ],
        [
          3,
          -1
        ],
        [
          4,
          -1
        ]
      ],
      [
        [
          -1,
          -1
        ],
        [
          -1,
          -1
        ],
        [
          4,
          -1
        ]
      ],
      [
        [
          -1,
          -1
        ],
        [
          -1,
          -1
        ],
        [
          -1,
          -1
        ]
      ]
    ],
    "offsets": [
      11,
      19,
      23
    ],
    "operationCounts": {
      "create": 3,
      "remove": 3,
      "replace": 2
    },
    "outcome": "host_user_xattr_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "replaceRemoveVerified": true,
    "run": "48310899555",
    "sameFileAttributeVisibilityVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "securityAttributesTouched": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "c7ef45c6e4e17d9d18aab2517646934625baa634",
    "stage": "complete",
    "successfulGets": 16,
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "zeroLengthAttributeVerified": true
  },
  "artifact": {
    "id": 16288293023,
    "name": "black-host-user-xattr-aggregate",
    "sizeBytes": 1444,
    "digest": "sha256:a04a08e04d5e1689b6f5818e978020e0ec51a72039f21b48a2314657886243f7",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "6848a780a34f1b0089e3e6c6367dbed36e8a6356",
    "workflow": "145d768aad4ef7429b9eac4b0cf8fa699537529b"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const payload=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact user xattr observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_user_xattr_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostUserXattrExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","fileImageAndOffsetsUnchangedVerified","fileModeOwnerUnchangedVerified","hostUserXattrVerified","independentFileIsolationVerified","replaceRemoveVerified","sameFileAttributeVisibilityVerified","temporaryDirectoryRetired","zeroLengthAttributeVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidUserXattrExecuted","cleanupError","concurrentMutationTested","crashPersistenceTested","crossFilesystemTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","securityAttributesTouched","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const phases=[[],[["create",0,0,0]],[["create",1,1,1],["create",2,0,2]],[["replace",1,0,3]],[["remove",0,1,-1],["replace",2,0,4]],[["remove",1,0,-1]],[["remove",2,0,-1]]];
 const owners=[0,0,1],store=[new Map(),new Map()],lengths=[37,0,19,53,11],seeds=[17,0,59,113,149],states=[],hashes=[],fileHashes=[];
 const files=[payload(29,97),payload(71,83)];
 let compared=0,missing=0,success=0,fileCompared=0,lists=0;
 const counts={create:0,remove:0,replace:0};
 for(const phase of phases){
  for(const [op,slot,key,v] of phase){
   const obj=store[owners[slot]];
   req(obj.has(key)===(op!=="create"),"valid attribute operation");
   if(op==="remove")obj.delete(key);else obj.set(key,v);counts[op]++;
  }
  const row=owners.map(o=>[0,1].map(k=>store[o].get(k)??-1));states.push(row);
  hashes.push(row.map(pair=>pair.map(v=>{if(v<0){missing++;return null;}success++;compared+=lengths[v];return sha(payload(seeds[v],lengths[v]));})));
  fileHashes.push(owners.map(o=>{lists++;fileCompared+=files[o].length;return sha(files[o]);}));
 }
 req(eq(a.observedOperations,phases)&&eq(s.expectedOperations,phases)&&eq(a.observedStates,states)&&eq(s.expectedStates,states)&&eq(a.observedAttributeSha256,hashes)&&eq(s.expectedAttributeSha256,hashes),"independent attribute model");
 req(eq(a.observedFileSha256,fileHashes)&&fileCompared===1939&&a.fileComparedBytes===fileCompared&&s.expectedFileComparedBytes===fileCompared,"unchanged file image model");
 req(compared===420&&a.attributeComparedBytes===compared&&s.expectedAttributeComparedBytes===compared&&success===16&&missing===26&&lists===21&&a.successfulGets===success&&s.expectedSuccessfulGets===success&&a.missingGets===missing&&s.expectedMissingGets===missing&&a.listChecks===lists&&s.expectedListChecks===lists,"exact counts");
 req(eq(a.operationCounts,counts)&&eq(counts,{create:3,remove:3,replace:2})&&eq(a.offsets,[11,19,23])&&eq(s.expectedOffsets,[11,19,23])&&a.closedDescriptors===3&&s.expectedClosedDescriptors===3,"operation and retirement counts");
 req(r.priorArchiveVerification.negativeControlsRejected===166&&r.priorArchiveVerification.androidRelativeSymlinkExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_user_xattr/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-user-xattr.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===339,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,attributeComparedBytes:record.aggregate.attributeComparedBytes,fileComparedBytes:record.aggregate.fileComparedBytes,hostUserXattrVerified:true,androidUserXattrExecuted:false}));
