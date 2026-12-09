import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48286646404.json"));
const expected={
  "run": 48286646404,
  "job": 148243040843,
  "sourceRevision": "6a2f4ec68f9669c32b74a53f624280b8aecc1de4",
  "workflowConclusion": "success",
  "regressionRun": 48286646257,
  "regressionJob": 148243040416,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48284808860,
    "archiveOnly": true,
    "negativeControlsRejected": 318,
    "comparedBytes": 3874,
    "linkCalls": 2,
    "unlinkCalls": 3,
    "hostHardlinkAliasesVerified": true,
    "androidHardlinkAliasesExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 73728,
    "expectedEnxioCount": 8,
    "expectedImageSha256": [
      "de676bae28a480011d3d012db14bef539324e62a841a9627863c689bea168af3",
      "db1c8b842f060c3235e353cc759b1db91f8e4bd1880dd8a2d1e2771b5889701a",
      "c1f8608a07911471863ac34094d36e8de550b4cacd0608c172e5f547e55dbc25"
    ],
    "expectedOffsetRows": [
      [
        17,
        0,
        8209,
        8209,
        8209
      ],
      [
        4096,
        4109,
        8192,
        16384,
        8211,
        16407,
        20480,
        20480,
        20487,
        20487
      ],
      [
        4096,
        12288,
        8223,
        12288,
        16384,
        12297,
        16384,
        20480,
        20480,
        20480,
        20480
      ]
    ],
    "expectedOperations": [
      [
        [
          0,
          0
        ],
        [
          1,
          0
        ],
        [
          1,
          8209
        ],
        [
          0,
          20480
        ],
        [
          1,
          24576
        ]
      ],
      [
        [
          0,
          0
        ],
        [
          0,
          4109
        ],
        [
          1,
          4109
        ],
        [
          0,
          8192
        ],
        [
          1,
          8211
        ],
        [
          0,
          16407
        ],
        [
          1,
          16384
        ],
        [
          0,
          20480
        ],
        [
          1,
          20487
        ],
        [
          0,
          24576
        ]
      ],
      [
        [
          0,
          0
        ],
        [
          1,
          4096
        ],
        [
          0,
          8223
        ],
        [
          1,
          8223
        ],
        [
          0,
          12288
        ],
        [
          1,
          12297
        ],
        [
          0,
          16384
        ],
        [
          1,
          16401
        ],
        [
          0,
          20480
        ],
        [
          0,
          24576
        ],
        [
          1,
          24576
        ]
      ]
    ],
    "expectedQueryCount": 26,
    "expectedResults": [
      [
        null,
        0,
        8209,
        null,
        null
      ],
      [
        4096,
        4109,
        8192,
        16384,
        8211,
        16407,
        20480,
        null,
        20487,
        null
      ],
      [
        4096,
        12288,
        8223,
        12288,
        16384,
        12297,
        16384,
        20480,
        null,
        null,
        null
      ]
    ],
    "expectedWrittenBytes": 12288,
    "expectedWrittenPages": [
      1,
      4,
      2
    ],
    "expectedZeroCounts": [
      24576,
      16384,
      12288
    ],
    "fixtureAssertions": 14,
    "hostSparseSeekExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "adjacentExtentMergeVerified": true,
    "allOwnedObjectsRetired": true,
    "androidSparseSeekExecuted": false,
    "cleanupError": false,
    "closedDescriptors": 1,
    "comparedBytes": 73728,
    "concurrentAccessTested": false,
    "disjointDataExtentsVerified": true,
    "diskFilesystemTested": false,
    "emulatorExecuted": false,
    "enxioCount": 8,
    "evidenceKind": "host_linux_owned_memfd_sparse_seek",
    "exactZeroAndDataBytesVerified": true,
    "expectedImageSha256": [
      "de676bae28a480011d3d012db14bef539324e62a841a9627863c689bea168af3",
      "db1c8b842f060c3235e353cc759b1db91f8e4bd1880dd8a2d1e2771b5889701a",
      "c1f8608a07911471863ac34094d36e8de550b4cacd0608c172e5f547e55dbc25"
    ],
    "externalNetworkUsed": false,
    "failedSeekOffsetPreservedVerified": true,
    "fixedFileSize": 24576,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "holePunchTested": false,
    "hostMachine": "x86_64",
    "hostSparseSeekVerified": true,
    "initialSparseRangeVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedImageSha256": [
      "de676bae28a480011d3d012db14bef539324e62a841a9627863c689bea168af3",
      "db1c8b842f060c3235e353cc759b1db91f8e4bd1880dd8a2d1e2771b5889701a",
      "c1f8608a07911471863ac34094d36e8de550b4cacd0608c172e5f547e55dbc25"
    ],
    "observedOffsetRows": [
      [
        17,
        0,
        8209,
        8209,
        8209
      ],
      [
        4096,
        4109,
        8192,
        16384,
        8211,
        16407,
        20480,
        20480,
        20487,
        20487
      ],
      [
        4096,
        12288,
        8223,
        12288,
        16384,
        12297,
        16384,
        20480,
        20480,
        20480,
        20480
      ]
    ],
    "observedOperations": [
      [
        [
          0,
          0
        ],
        [
          1,
          0
        ],
        [
          1,
          8209
        ],
        [
          0,
          20480
        ],
        [
          1,
          24576
        ]
      ],
      [
        [
          0,
          0
        ],
        [
          0,
          4109
        ],
        [
          1,
          4109
        ],
        [
          0,
          8192
        ],
        [
          1,
          8211
        ],
        [
          0,
          16407
        ],
        [
          1,
          16384
        ],
        [
          0,
          20480
        ],
        [
          1,
          20487
        ],
        [
          0,
          24576
        ]
      ],
      [
        [
          0,
          0
        ],
        [
          1,
          4096
        ],
        [
          0,
          8223
        ],
        [
          1,
          8223
        ],
        [
          0,
          12288
        ],
        [
          1,
          12297
        ],
        [
          0,
          16384
        ],
        [
          1,
          16401
        ],
        [
          0,
          20480
        ],
        [
          0,
          24576
        ],
        [
          1,
          24576
        ]
      ]
    ],
    "observedResults": [
      [
        null,
        0,
        8209,
        null,
        null
      ],
      [
        4096,
        4109,
        8192,
        16384,
        8211,
        16407,
        20480,
        null,
        20487,
        null
      ],
      [
        4096,
        12288,
        8223,
        12288,
        16384,
        12297,
        16384,
        20480,
        null,
        null,
        null
      ]
    ],
    "observedWrittenPages": [
      1,
      4,
      2
    ],
    "observedZeroCounts": [
      24576,
      16384,
      12288
    ],
    "outcome": "host_sparse_seek_oracle_pass",
    "packageInstallAttempted": false,
    "pageSize": 4096,
    "permissionsChanged": false,
    "physicalAllocationMeasured": false,
    "physicalPhonePairVerified": false,
    "physicalReclamationVerified": false,
    "positionedIoOffsetPreservedVerified": true,
    "privateAssetsUsed": false,
    "queryCount": 26,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "resizeDuringObservationTested": false,
    "run": "48286646404",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "6a2f4ec68f9669c32b74a53f624280b8aecc1de4",
    "stage": "complete",
    "timingPerformanceVerified": false,
    "trailingHoleAndEofVerified": true,
    "writtenBytes": 12288
  },
  "artifact": {
    "id": 16274069600,
    "name": "black-host-sparse-seek-aggregate",
    "sizeBytes": 1292,
    "digest": "sha256:5f246b9fa2822e0f440cfe3db3e41b47f7782e9b80378f9531e98d797169b96f",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "8478f2e78e83898344e1e2a790f1a72100bd0777",
    "workflow": "ffb57503d9454377622fdc07cd2583a444ae5c53"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact sparse seek observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_sparse_seek_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true&&a.pageSize===4096,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostSparseSeekExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["adjacentExtentMergeVerified","allOwnedObjectsRetired","disjointDataExtentsVerified","exactZeroAndDataBytesVerified","failedSeekOffsetPreservedVerified","hostSparseSeekVerified","initialSparseRangeVerified","positionedIoOffsetPreservedVerified","trailingHoleAndEofVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidSparseSeekExecuted","cleanupError","concurrentAccessTested","diskFilesystemTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","holePunchTested","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalAllocationMeasured","physicalPhonePairVerified","physicalReclamationVerified","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","resizeDuringObservationTested","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const size=24576,page=4096,pages=[[],[1,4],[1,2,4]];
 const expectedOps=[[[0,0],[1,0],[1,8209],[0,20480],[1,24576]],[[0,0],[0,4109],[1,4109],[0,8192],[1,8211],[0,16407],[1,16384],[0,20480],[1,20487],[0,24576]],[[0,0],[1,4096],[0,8223],[1,8223],[0,12288],[1,12297],[0,16384],[1,16401],[0,20480],[0,24576],[1,24576]]];
 const model=(used,k,o)=>{if(o>=size)return null;const want=k===0;for(let i=o;i<size;i++)if(used.includes(Math.floor(i/page))===want)return i;return want?null:size;};
 const results=expectedOps.map((row,i)=>row.map(([k,o])=>model(pages[i],k,o)));
 const offsets=results.map(row=>{let pos=17;return row.map(v=>{if(v!==null)pos=v;return pos;});});
 req(eq(a.observedOperations,expectedOps)&&eq(a.observedResults,results)&&eq(a.observedOffsetRows,offsets),"extent model");
 req(eq(a.observedWrittenPages,[1,4,2])&&eq(a.observedZeroCounts,pages.map(row=>size-row.length*page))&&a.fixedFileSize===size&&a.writtenBytes===3*page&&a.queryCount===26&&a.queryCount===results.flat().length&&a.enxioCount===8&&a.enxioCount===results.flat().filter(x=>x===null).length&&a.comparedBytes===3*size&&a.closedDescriptors===1,"counts");
 for(const k of ["Operations","Results","OffsetRows","WrittenPages","ZeroCounts","ImageSha256"])req(eq(a["observed"+k],s["expected"+k]),"oracle "+k);
 req(eq(a.expectedImageSha256,s.expectedImageSha256)&&a.comparedBytes===s.expectedComparedBytes&&a.queryCount===s.expectedQueryCount&&a.enxioCount===s.expectedEnxioCount&&a.writtenBytes===s.expectedWrittenBytes,"reference");
 req(r.priorArchiveVerification.negativeControlsRejected===318&&r.priorArchiveVerification.androidHardlinkAliasesExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_sparse_seek/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-sparse-seek.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===305,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:73728,queryCount:26,enxioCount:8,hostSparseSeekVerified:true,androidSparseSeekExecuted:false}));
