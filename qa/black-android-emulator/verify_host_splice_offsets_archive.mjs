import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48280760908.json"));
const expected={
  "run": 48280760908,
  "job": 148222388160,
  "sourceRevision": "e1b86b1ea8d99c948a2804fc04cae62831bab82e",
  "workflowConclusion": "success",
  "regressionRun": 48280760830,
  "regressionJob": 148222387333,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48167343391,
    "archiveOnly": true,
    "negativeControlsRejected": 172,
    "comparedBytes": 102400,
    "adviceCalls": 2,
    "hostMadviseDontneedVerified": true,
    "androidMadviseDontneedExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 888,
    "expectedCounts": [
      43,
      19,
      24,
      31,
      31,
      18,
      18,
      0
    ],
    "expectedDestinationSha256": [
      "4d65b6347304f58f89c9837b5c3f339fb1a8eecbc3c2c6e059d81c336c89a252",
      "61f880c3ba1ece5b2014e8f8940873728acbcae525ea8ae9508ea854c755f23c",
      "1efcd654f80d35b44a7ed65d885ab8a036cabd459a40da85fcfad7750510435a",
      "abaca2276fe143ba6b8aa38c88d9456331755af4a6b2ac79d1ec388ba80d7fe7",
      "2f17f6e42e81ffb94bca2088e3328176c291e0c051c7ece1f677c1c7835e838b"
    ],
    "expectedDestinationSizes": [
      101,
      101,
      101,
      101,
      138
    ],
    "expectedEmptyChecks": 5,
    "expectedMovedBytes": 92,
    "expectedOffsets": [
      [
        11,
        23
      ],
      [
        11,
        23
      ],
      [
        11,
        42
      ],
      [
        11,
        42
      ],
      [
        42,
        42
      ],
      [
        42,
        73
      ],
      [
        42,
        73
      ],
      [
        42,
        73
      ],
      [
        42,
        73
      ]
    ],
    "expectedOperations": [
      [
        0,
        43,
        37
      ],
      [
        1,
        19,
        null
      ],
      [
        1,
        24,
        77
      ],
      [
        0,
        31,
        null
      ],
      [
        1,
        31,
        null
      ],
      [
        0,
        64,
        155
      ],
      [
        1,
        18,
        120
      ],
      [
        0,
        16,
        173
      ]
    ],
    "expectedReadiness": [
      0,
      1,
      1,
      0,
      1,
      0,
      1,
      0,
      0
    ],
    "expectedSourceSha256": "5c502eba03bdad266185c57255629eea92fab99772b0e29a212f87731a235bad",
    "fixtureAssertions": 14,
    "hostSpliceOffsetsExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidSpliceOffsetsExecuted": false,
    "cleanupError": false,
    "closedDescriptors": 4,
    "comparedBytes": 888,
    "concurrentAccessTested": false,
    "destinationGapZeroVerified": true,
    "destinationImagesVerified": true,
    "diskPersistenceTested": false,
    "emptyChecks": 5,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_splice_offsets",
    "expectedDestinationSha256": [
      "4d65b6347304f58f89c9837b5c3f339fb1a8eecbc3c2c6e059d81c336c89a252",
      "61f880c3ba1ece5b2014e8f8940873728acbcae525ea8ae9508ea854c755f23c",
      "1efcd654f80d35b44a7ed65d885ab8a036cabd459a40da85fcfad7750510435a",
      "abaca2276fe143ba6b8aa38c88d9456331755af4a6b2ac79d1ec388ba80d7fe7",
      "2f17f6e42e81ffb94bca2088e3328176c291e0c051c7ece1f677c1c7835e838b"
    ],
    "expectedSourceSha256": "5c502eba03bdad266185c57255629eea92fab99772b0e29a212f87731a235bad",
    "explicitOffsetsPreservedVerified": true,
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostSpliceOffsetsVerified": true,
    "implicitOffsetsAdvancedVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedCounts": [
      43,
      19,
      24,
      31,
      31,
      18,
      18,
      0
    ],
    "observedDestinationSha256": [
      "4d65b6347304f58f89c9837b5c3f339fb1a8eecbc3c2c6e059d81c336c89a252",
      "61f880c3ba1ece5b2014e8f8940873728acbcae525ea8ae9508ea854c755f23c",
      "1efcd654f80d35b44a7ed65d885ab8a036cabd459a40da85fcfad7750510435a",
      "abaca2276fe143ba6b8aa38c88d9456331755af4a6b2ac79d1ec388ba80d7fe7",
      "2f17f6e42e81ffb94bca2088e3328176c291e0c051c7ece1f677c1c7835e838b"
    ],
    "observedDestinationSizes": [
      101,
      101,
      101,
      101,
      138
    ],
    "observedOffsets": [
      [
        11,
        23
      ],
      [
        11,
        23
      ],
      [
        11,
        42
      ],
      [
        11,
        42
      ],
      [
        42,
        42
      ],
      [
        42,
        73
      ],
      [
        42,
        73
      ],
      [
        42,
        73
      ],
      [
        42,
        73
      ]
    ],
    "observedOperations": [
      [
        0,
        43,
        37
      ],
      [
        1,
        19,
        null
      ],
      [
        1,
        24,
        77
      ],
      [
        0,
        31,
        null
      ],
      [
        1,
        31,
        null
      ],
      [
        0,
        64,
        155
      ],
      [
        1,
        18,
        120
      ],
      [
        0,
        16,
        173
      ]
    ],
    "observedReadiness": [
      0,
      1,
      1,
      0,
      1,
      0,
      1,
      0,
      0
    ],
    "observedSourceSha256": [
      "5c502eba03bdad266185c57255629eea92fab99772b0e29a212f87731a235bad",
      "5c502eba03bdad266185c57255629eea92fab99772b0e29a212f87731a235bad"
    ],
    "outcome": "host_splice_offsets_oracle_pass",
    "packageInstallAttempted": false,
    "partialPipeConsumptionVerified": true,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "physicalZeroCopyVerified": false,
    "pipeCapacityLimitTested": false,
    "pipeToDestinationBytes": 92,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "retiredPollRegistrations": 1,
    "run": "48280760908",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceEofShortAndZeroVerified": true,
    "sourcePreservedVerified": true,
    "sourceRevision": "e1b86b1ea8d99c948a2804fc04cae62831bab82e",
    "sourceToPipeBytes": 92,
    "spliceCalls": 8,
    "stage": "complete",
    "teeTested": false,
    "timingPerformanceVerified": false,
    "vmspliceTested": false
  },
  "artifact": {
    "id": 16271636964,
    "name": "black-host-splice-offsets-aggregate",
    "sizeBytes": 1276,
    "digest": "sha256:d22fe8b929d70eebd63bf0ef7ffb66e9f3e430566a8a52876d55b172eafb1d6e",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "631d9a0e17d8dfb35b2af8a72d415febc5110ec0",
    "workflow": "3f57b6276f25826776d8853732764c3664e347a9"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact splice offset observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_splice_offsets_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostSpliceOffsetsExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","destinationGapZeroVerified","destinationImagesVerified","explicitOffsetsPreservedVerified","hostSpliceOffsetsVerified","implicitOffsetsAdvancedVerified","partialPipeConsumptionVerified","sourceEofShortAndZeroVerified","sourcePreservedVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidSpliceOffsetsExecuted","cleanupError","concurrentAccessTested","diskPersistenceTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","physicalZeroCopyVerified","pipeCapacityLimitTested","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","teeTested","timingPerformanceVerified","vmspliceTested"])req(a[k]===false,"no promotion "+k);
 req(eq(a.observedOperations,[[0,43,37],[1,19,null],[1,24,77],[0,31,null],[1,31,null],[0,64,155],[1,18,120],[0,16,173]])&&eq(a.observedCounts,[43,19,24,31,31,18,18,0])&&eq(a.observedOffsets,[[11,23],[11,23],[11,42],[11,42],[42,42],[42,73],[42,73],[42,73],[42,73]])&&eq(a.observedReadiness,[0,1,1,0,1,0,1,0,0]),"trace");
 req(eq(a.observedDestinationSizes,[101,101,101,101,138])&&a.comparedBytes===888&&a.comparedBytes===a.observedDestinationSizes.reduce((x,y)=>x+y,346),"images");
 const moved=d=>a.observedCounts.reduce((n,c,i)=>n+(a.observedOperations[i][0]===d?c:0),0);
 req(a.sourceToPipeBytes===moved(0)&&a.pipeToDestinationBytes===moved(1)&&moved(0)===92&&moved(1)===92&&a.spliceCalls===8&&a.emptyChecks===5&&a.closedDescriptors===4&&a.retiredPollRegistrations===1,"counts");
 for(const k of ["Operations","Counts","Offsets","Readiness","DestinationSizes","DestinationSha256"])req(eq(a["observed"+k],s["expected"+k]),"oracle "+k);
 req(eq(a.expectedDestinationSha256,s.expectedDestinationSha256)&&eq(a.observedSourceSha256,[s.expectedSourceSha256,s.expectedSourceSha256])&&a.expectedSourceSha256===s.expectedSourceSha256&&a.comparedBytes===s.expectedComparedBytes&&a.sourceToPipeBytes===s.expectedMovedBytes&&a.emptyChecks===s.expectedEmptyChecks,"reference");
 req(r.priorArchiveVerification.negativeControlsRejected===172&&r.priorArchiveVerification.androidMadviseDontneedExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_splice_offsets/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-splice-offsets.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===221,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:888,movedBytes:92,hostSpliceOffsetsVerified:true,androidSpliceOffsetsExecuted:false}));
