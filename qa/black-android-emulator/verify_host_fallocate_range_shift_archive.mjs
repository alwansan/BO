import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48320353612.json"));
const expected={
  "run": 48320353612,
  "job": 148360870011,
  "sourceRevision": "1029308b801d8df5bf0e35c897b22a05e1039bf8",
  "workflowConclusion": "success",
  "regressionRun": 48320353206,
  "regressionJob": 148360869103,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48318259846,
    "archiveOnly": true,
    "negativeControlsRejected": 276,
    "comparedBytes": 3348,
    "appendedBytes": 71,
    "hostRwfAppendVerified": true,
    "androidRwfAppendExecuted": false
  },
  "selfTest": {
    "expectedClosedDescriptors": 2,
    "expectedCollapsedBytes": 12288,
    "expectedComparedBytes": 172202,
    "expectedFullReadbacks": 10,
    "expectedImageSha256": [
      [
        "b8d96f9f653a9c33a7033414a29237217750000b42380b76051e5b594184fc0d",
        "b8d96f9f653a9c33a7033414a29237217750000b42380b76051e5b594184fc0d"
      ],
      [
        "c402125ef4f38193da260a580e43c5e42462620087e04ecaa6a3737e204682b6",
        "c402125ef4f38193da260a580e43c5e42462620087e04ecaa6a3737e204682b6"
      ],
      [
        "481e4dd49d5fd8eba58ad30e533e7376a4174f544f4d340ba8a0214bdb75a811",
        "481e4dd49d5fd8eba58ad30e533e7376a4174f544f4d340ba8a0214bdb75a811"
      ],
      [
        "8d0cef4d77d9a851e0fd66338984b9698e8b4f05e737cc0b71e46378ec0db27e",
        "8d0cef4d77d9a851e0fd66338984b9698e8b4f05e737cc0b71e46378ec0db27e"
      ],
      [
        "4279df4f1deb66be0914e6c992725588f79601298508960d13137cc64fe0acf9",
        "4279df4f1deb66be0914e6c992725588f79601298508960d13137cc64fe0acf9"
      ]
    ],
    "expectedInsertedBytes": 8192,
    "expectedOffsets": [
      [
        37,
        19000
      ],
      [
        37,
        19000
      ],
      [
        37,
        19000
      ],
      [
        37,
        19000
      ],
      [
        37,
        19000
      ]
    ],
    "expectedOperations": [
      [
        "collapse",
        4096,
        4096
      ],
      [
        "insert",
        8192,
        4096
      ],
      [
        "collapse",
        12288,
        8192
      ],
      [
        "insert",
        4096,
        4096
      ]
    ],
    "expectedRows": [
      [
        0,
        1,
        2,
        3,
        4
      ],
      [
        0,
        2,
        3,
        4
      ],
      [
        0,
        2,
        -1,
        3,
        4
      ],
      [
        0,
        2,
        -1
      ],
      [
        0,
        -1,
        2,
        -1
      ]
    ],
    "expectedSizes": [
      20497,
      16401,
      20497,
      12305,
      16401
    ],
    "expectedZeroCounts": [
      0,
      0,
      4096,
      4096,
      8192
    ],
    "fixtureAssertions": 14,
    "hostFallocateRangeShiftExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidFallocateRangeShiftExecuted": false,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 2,
    "collapseShiftVerified": true,
    "collapsedBytes": 12288,
    "comparedBytes": 172202,
    "concurrentMutationTested": false,
    "crashPersistenceTested": false,
    "crossFilesystemTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_fallocate_range_shift",
    "externalNetworkUsed": false,
    "fallocateCalls": 4,
    "filesystemBlockSize": 4096,
    "filesystemFragmentSize": 4096,
    "fullReadbacks": 10,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostFallocateRangeShiftVerified": true,
    "hostMachine": "x86_64",
    "independentOffsetsUnchangedVerified": true,
    "insertZeroRangeShiftVerified": true,
    "insertedBytes": 8192,
    "mappedFileTested": false,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      [
        "b8d96f9f653a9c33a7033414a29237217750000b42380b76051e5b594184fc0d",
        "b8d96f9f653a9c33a7033414a29237217750000b42380b76051e5b594184fc0d"
      ],
      [
        "c402125ef4f38193da260a580e43c5e42462620087e04ecaa6a3737e204682b6",
        "c402125ef4f38193da260a580e43c5e42462620087e04ecaa6a3737e204682b6"
      ],
      [
        "481e4dd49d5fd8eba58ad30e533e7376a4174f544f4d340ba8a0214bdb75a811",
        "481e4dd49d5fd8eba58ad30e533e7376a4174f544f4d340ba8a0214bdb75a811"
      ],
      [
        "8d0cef4d77d9a851e0fd66338984b9698e8b4f05e737cc0b71e46378ec0db27e",
        "8d0cef4d77d9a851e0fd66338984b9698e8b4f05e737cc0b71e46378ec0db27e"
      ],
      [
        "4279df4f1deb66be0914e6c992725588f79601298508960d13137cc64fe0acf9",
        "4279df4f1deb66be0914e6c992725588f79601298508960d13137cc64fe0acf9"
      ]
    ],
    "observedOffsets": [
      [
        37,
        19000
      ],
      [
        37,
        19000
      ],
      [
        37,
        19000
      ],
      [
        37,
        19000
      ],
      [
        37,
        19000
      ]
    ],
    "observedOperations": [
      [
        "collapse",
        4096,
        4096
      ],
      [
        "insert",
        8192,
        4096
      ],
      [
        "collapse",
        12288,
        8192
      ],
      [
        "insert",
        4096,
        4096
      ]
    ],
    "observedRows": [
      [
        0,
        1,
        2,
        3,
        4
      ],
      [
        0,
        2,
        3,
        4
      ],
      [
        0,
        2,
        -1,
        3,
        4
      ],
      [
        0,
        2,
        -1
      ],
      [
        0,
        -1,
        2,
        -1
      ]
    ],
    "observedSizes": [
      20497,
      16401,
      20497,
      12305,
      16401
    ],
    "observedZeroCounts": [
      0,
      0,
      4096,
      4096,
      8192
    ],
    "offsetBeyondEofPreservedVerified": true,
    "outcome": "host_fallocate_range_shift_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalAllocationMeasured": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48320353612",
    "sameFileVisibilityVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "1029308b801d8df5bf0e35c897b22a05e1039bf8",
    "stage": "complete",
    "tailPreservedVerified": true,
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "unchangedFlagsModeOwnerVerified": true
  },
  "artifact": {
    "id": 16293817751,
    "name": "black-host-fallocate-range-shift-aggregate",
    "sizeBytes": 1269,
    "digest": "sha256:1a7114219d1b4e7bccac9f061d6787a30934205ca287c5f2f43a59bebb37714f",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "ed6f51fa117c204cc5893030de1a1bc5b8f9dd78",
    "workflow": "7ca00e6787d4fa8620c5986571688768e632d687"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sha=b=>createHash("sha256").update(b).digest("hex");
const payload=(seed,n)=>Buffer.from(Array.from({length:n},(_,i)=>(seed+31*i)%251+1));
function verify(r){
 req(eq(r,expected),"exact range-shift observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_fallocate_range_shift_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostFallocateRangeShiftExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","cloexecVerified","collapseShiftVerified","hostFallocateRangeShiftVerified","independentOffsetsUnchangedVerified","insertZeroRangeShiftVerified","nonRoot","offsetBeyondEofPreservedVerified","sameFileVisibilityVerified","tailPreservedVerified","temporaryDirectoryRetired","unchangedFlagsModeOwnerVerified"])req(a[k]===true,"observed "+k);
 for(const k of ["androidFallocateRangeShiftExecuted","cleanupError","concurrentMutationTested","crashPersistenceTested","crossFilesystemTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","mappedFileTested","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalAllocationMeasured","physicalPhonePairVerified","privateAssetsUsed","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const page=4096,regions=[17,59,113,149,193].map(x=>payload(x,page)),tail=payload(227,17),ops=[["collapse",4096,4096],["insert",8192,4096],["collapse",12288,8192],["insert",4096,4096]];
 let row=[0,1,2,3,4],rows=[],sizes=[],zeros=[],hashes=[],offsets=[],collapsed=0,inserted=0;
 function snap(){const b=Buffer.concat([...row.map(x=>x===-1?Buffer.alloc(page):regions[x]),tail]);rows.push([...row]);sizes.push(b.length);zeros.push(row.filter(x=>x===-1).length*page);hashes.push([sha(b),sha(b)]);offsets.push([37,19000]);}
 snap();
 for(const [kind,off,len] of ops){req(off%page===0&&len%page===0&&off<row.length*page,"valid range");if(kind==="collapse"){row.splice(off/page,len/page);collapsed+=len;}else{row.splice(off/page,0,...Array(len/page).fill(-1));inserted+=len;}snap();}
 for(const [key,value] of Object.entries({Operations:ops,Rows:rows,Sizes:sizes,ZeroCounts:zeros,ImageSha256:hashes,Offsets:offsets})){req(eq(a["observed"+key],value)&&eq(s["expected"+key],value),"independent "+key);}
 const compared=2*sizes.reduce((x,y)=>x+y,0);
 req(compared===172202&&a.comparedBytes===compared&&s.expectedComparedBytes===compared&&collapsed===12288&&inserted===8192&&a.collapsedBytes===collapsed&&s.expectedCollapsedBytes===collapsed&&a.insertedBytes===inserted&&s.expectedInsertedBytes===inserted,"byte accounting");
 req(a.filesystemBlockSize===page&&a.filesystemFragmentSize===page&&a.fallocateCalls===4&&a.fullReadbacks===10&&s.expectedFullReadbacks===10&&a.closedDescriptors===2&&s.expectedClosedDescriptors===2&&Math.min(...sizes)<19000,"admission and retirement");
 req(r.priorArchiveVerification.negativeControlsRejected===276&&r.priorArchiveVerification.androidRwfAppendExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_fallocate_range_shift/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-fallocate-range-shift.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===206,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:record.aggregate.comparedBytes,hostFallocateRangeShiftVerified:true,androidFallocateRangeShiftExecuted:false}));
