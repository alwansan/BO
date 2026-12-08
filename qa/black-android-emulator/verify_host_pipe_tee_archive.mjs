import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48154234948.json"));
const expected={
  "run": 48154234948,
  "job": 147789178982,
  "sourceRevision": "bff2200e00d8e2c3f5d04842c2b17a5cdd2f8a11",
  "workflowConclusion": "success",
  "regressionRun": 48154234743,
  "regressionJob": 147789177138,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48152133513,
    "archiveOnly": true,
    "negativeControlsRejected": 165,
    "writtenBytes": 57,
    "appendedBytes": 41,
    "overwrittenBytes": 16,
    "comparedBytes": 499,
    "hostAppendPositionedIoVerified": true,
    "androidAppendPositionedIoExecuted": false
  },
  "selfTest": {
    "expectedComparedBytes": 289,
    "expectedDestinationComparedBytes": 139,
    "expectedDestinationReadCounts": [
      37,
      61,
      41
    ],
    "expectedDestinationSha256": "ca9968e48b03fea777bbc7151753560541d36a6845e4e75870cefa29b0989668",
    "expectedEmptyChecks": 6,
    "expectedSourceComparedBytes": 150,
    "expectedSourceReadCounts": [
      19,
      90,
      41
    ],
    "expectedSourceSha256": "96d0aed5a95189c5c566537aaaf2f2e6775df4a253aab77c29171dbb20ad5d1a",
    "expectedStates": [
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
        1
      ],
      [
        1,
        0
      ],
      [
        1,
        0
      ],
      [
        1,
        1
      ],
      [
        1,
        0
      ],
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
        1
      ],
      [
        1,
        0
      ],
      [
        0,
        0
      ]
    ],
    "expectedTeeCounts": [
      37,
      61,
      41
    ],
    "expectedTeeRequests": [
      37,
      61,
      64
    ],
    "expectedWriteCounts": [
      109,
      41
    ],
    "fixtureAssertions": 11,
    "hostPipeTeeExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidPipeTeeExecuted": false,
    "cleanupError": false,
    "closedDescriptors": 4,
    "comparedBytes": 289,
    "concurrentWritersTested": false,
    "destinationComparedBytes": 139,
    "distinctOwnedPipesVerified": true,
    "duplicatedBytes": 139,
    "emptyChecks": 6,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_pipe_tee_duplication",
    "expectedDestinationSha256": "ca9968e48b03fea777bbc7151753560541d36a6845e4e75870cefa29b0989668",
    "expectedSourceSha256": "96d0aed5a95189c5c566537aaaf2f2e6775df4a253aab77c29171dbb20ad5d1a",
    "externalNetworkUsed": false,
    "firstDuplicateSourcePrefixPreservedVerified": true,
    "firstSourceFullyPreservedVerified": true,
    "freshDataAfterDrainVerified": true,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostPipeTeeVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedDestinationReadCounts": [
      37,
      61,
      41
    ],
    "observedDestinationSha256": "ca9968e48b03fea777bbc7151753560541d36a6845e4e75870cefa29b0989668",
    "observedSourceReadCounts": [
      19,
      90,
      41
    ],
    "observedSourceSha256": "96d0aed5a95189c5c566537aaaf2f2e6775df4a253aab77c29171dbb20ad5d1a",
    "observedStates": [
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
        1
      ],
      [
        1,
        0
      ],
      [
        1,
        0
      ],
      [
        1,
        1
      ],
      [
        1,
        0
      ],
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
        1
      ],
      [
        1,
        0
      ],
      [
        0,
        0
      ]
    ],
    "observedTeeCounts": [
      37,
      61,
      41
    ],
    "observedTeeRequests": [
      37,
      61,
      64
    ],
    "observedWriteCounts": [
      109,
      41
    ],
    "outcome": "host_pipe_tee_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "physicalZeroCopyVerified": false,
    "pipeCapacityLimitTested": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPayloadRetained": false,
    "retiredRegistrations": 2,
    "run": "48154234948",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "secondDuplicateStartsAtAdvancedSourceHeadVerified": true,
    "sharedGameplayVerified": false,
    "shortDuplicatePreservesFullSourceVerified": true,
    "sourceComparedBytes": 150,
    "sourceRevision": "bff2200e00d8e2c3f5d04842c2b17a5cdd2f8a11",
    "spliceTransferTested": false,
    "stage": "complete",
    "timingPerformanceVerified": false,
    "vmspliceTested": false,
    "writerClosureTested": false
  },
  "artifact": {
    "id": 16211073891,
    "name": "black-host-pipe-tee-aggregate",
    "sizeBytes": 1034,
    "digest": "sha256:68a55af4641de120d6221f8142dc73f2e1156e227fdde0f703ca6584f7373b72",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "2361259721e140ecefea7c5ae92f2b3f05c72ea6",
    "workflow": "5398b730a0142145fdd10c2e2cfe64e4f57962eb"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
const sum=a=>a.reduce((x,y)=>x+y,0);
function verify(r){
 req(eq(r,expected),"exact pipe tee observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_pipe_tee_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed&&s.hostPipeTeeExecuted===false&&s.fixtureAssertions===11,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","distinctOwnedPipesVerified","firstDuplicateSourcePrefixPreservedVerified","firstSourceFullyPreservedVerified","freshDataAfterDrainVerified","hostPipeTeeVerified","secondDuplicateStartsAtAdvancedSourceHeadVerified","shortDuplicatePreservesFullSourceVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidPipeTeeExecuted","cleanupError","concurrentWritersTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","physicalZeroCopyVerified","pipeCapacityLimitTested","privateAssetsUsed","rawDescriptorsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","spliceTransferTested","timingPerformanceVerified","vmspliceTested","writerClosureTested"])req(a[k]===false,"no promotion "+k);
 req(eq(a.observedWriteCounts,[109,41])&&eq(a.observedTeeRequests,[37,61,64])&&eq(a.observedTeeCounts,[37,61,41])&&eq(a.observedSourceReadCounts,[19,90,41])&&eq(a.observedDestinationReadCounts,[37,61,41])&&eq(a.observedStates,[[0,0],[1,0],[1,1],[1,0],[1,0],[1,1],[1,0],[0,0],[1,0],[1,1],[1,0],[0,0]]),"trace");
 req(a.emptyChecks===6&&a.closedDescriptors===4&&a.retiredRegistrations===2&&a.duplicatedBytes===139&&a.comparedBytes===289,"counts");
 req(sum(a.observedWriteCounts)===sum(a.observedSourceReadCounts)&&sum(a.observedSourceReadCounts)===a.sourceComparedBytes&&sum(a.observedTeeCounts)===a.duplicatedBytes&&sum(a.observedDestinationReadCounts)===a.destinationComparedBytes&&a.sourceComparedBytes+a.destinationComparedBytes===a.comparedBytes,"accounting");
 for(const [k,v] of Object.entries({States:"States",WriteCounts:"WriteCounts",TeeRequests:"TeeRequests",TeeCounts:"TeeCounts",SourceReadCounts:"SourceReadCounts",DestinationReadCounts:"DestinationReadCounts",SourceSha256:"SourceSha256",DestinationSha256:"DestinationSha256"}))req(eq(a["observed"+k],s["expected"+v]),"oracle "+k);
 req(a.expectedSourceSha256===a.observedSourceSha256&&a.expectedDestinationSha256===a.observedDestinationSha256&&s.expectedComparedBytes===a.comparedBytes&&s.expectedSourceComparedBytes===a.sourceComparedBytes&&s.expectedDestinationComparedBytes===a.destinationComparedBytes&&s.expectedEmptyChecks===a.emptyChecks,"reference accounting");
 req(r.priorArchiveVerification.negativeControlsRejected===165&&r.priorArchiveVerification.androidAppendPositionedIoExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_pipe_tee/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pipe-tee.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===158,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,duplicatedBytes:139,comparedBytes:289,hostPipeTeeVerified:true,androidPipeTeeExecuted:false}));
