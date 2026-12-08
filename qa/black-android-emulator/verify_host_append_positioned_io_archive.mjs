import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48152133513.json"));
const expected={
  "run": 48152133513,
  "job": 147781752544,
  "sourceRevision": "215d724b8ee3b721c91895ce24717b82598569de",
  "workflowConclusion": "success",
  "regressionRun": 48152133381,
  "regressionJob": 147781752890,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48150360101,
    "archiveOnly": true,
    "negativeControlsRejected": 170,
    "copiedBytes": 129,
    "comparedBytes": 1450,
    "eofZeroResults": 2,
    "hostCopyFileRangeVerified": true,
    "androidCopyFileRangeExecuted": false
  },
  "selfTest": {
    "expectedAppendFlags": [
      [
        false,
        true
      ],
      [
        false,
        true
      ],
      [
        false,
        true
      ],
      [
        false,
        true
      ],
      [
        false,
        true
      ],
      [
        false,
        true
      ]
    ],
    "expectedAppendedBytes": 41,
    "expectedComparedBytes": 499,
    "expectedImageSha256": [
      "1e2953e8b783fb91f0a8f97360a5df8c98023957e940a064d4971e9336c32076",
      "3b7358fad050d5770b247bd3db62eb4724dc91146e9c75e4b74bdfeaa717ef40",
      "daa0b4a4d94b720d676f99a878b0dc41b67898d5b9be1e3fbc0afee605327160",
      "03801fa490ba742b66e2959127a0513b9e647aa7f2243147e25bac5007450823",
      "a324fc797fae82b62d6b3f64b6590f29a9750af1eafa2434008921ecfb76db5a",
      "17ac5453f039fd04891b28bd20240b6cfb5280e8003c5264a228b6247e8ef741"
    ],
    "expectedOffsets": [
      [
        12,
        5
      ],
      [
        12,
        77
      ],
      [
        19,
        77
      ],
      [
        19,
        77
      ],
      [
        19,
        77
      ],
      [
        19,
        105
      ]
    ],
    "expectedOverwrittenBytes": 16,
    "expectedSizes": [
      64,
      77,
      77,
      88,
      88,
      105
    ],
    "expectedWriteCounts": [
      13,
      7,
      11,
      9,
      17
    ],
    "expectedWrittenBytes": 57,
    "fixtureAssertions": 12,
    "hostAppendPositionedIoExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidAppendPositionedIoExecuted": false,
    "appendPwritePreservesCurrentOffsetVerified": true,
    "appendWriteIgnoresSeekVerified": true,
    "appendedBytes": 41,
    "atomicAppendUnderConcurrencyVerified": false,
    "cleanupError": false,
    "closedDescriptors": 2,
    "comparedBytes": 499,
    "concurrentWritersTested": false,
    "crashPersistenceTested": false,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_append_positioned_io",
    "expectedImageSha256": [
      "1e2953e8b783fb91f0a8f97360a5df8c98023957e940a064d4971e9336c32076",
      "3b7358fad050d5770b247bd3db62eb4724dc91146e9c75e4b74bdfeaa717ef40",
      "daa0b4a4d94b720d676f99a878b0dc41b67898d5b9be1e3fbc0afee605327160",
      "03801fa490ba742b66e2959127a0513b9e647aa7f2243147e25bac5007450823",
      "a324fc797fae82b62d6b3f64b6590f29a9750af1eafa2434008921ecfb76db5a",
      "17ac5453f039fd04891b28bd20240b6cfb5280e8003c5264a228b6247e8ef741"
    ],
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostAppendPositionedIoVerified": true,
    "hostMachine": "x86_64",
    "independentOffsetsAndFlagsVerified": true,
    "linuxAppendPwriteAtEofVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedAppendFlags": [
      [
        false,
        true
      ],
      [
        false,
        true
      ],
      [
        false,
        true
      ],
      [
        false,
        true
      ],
      [
        false,
        true
      ],
      [
        false,
        true
      ]
    ],
    "observedImageSha256": [
      "1e2953e8b783fb91f0a8f97360a5df8c98023957e940a064d4971e9336c32076",
      "3b7358fad050d5770b247bd3db62eb4724dc91146e9c75e4b74bdfeaa717ef40",
      "daa0b4a4d94b720d676f99a878b0dc41b67898d5b9be1e3fbc0afee605327160",
      "03801fa490ba742b66e2959127a0513b9e647aa7f2243147e25bac5007450823",
      "a324fc797fae82b62d6b3f64b6590f29a9750af1eafa2434008921ecfb76db5a",
      "17ac5453f039fd04891b28bd20240b6cfb5280e8003c5264a228b6247e8ef741"
    ],
    "observedOffsets": [
      [
        12,
        5
      ],
      [
        12,
        77
      ],
      [
        19,
        77
      ],
      [
        19,
        77
      ],
      [
        19,
        77
      ],
      [
        19,
        105
      ]
    ],
    "observedSizes": [
      64,
      77,
      77,
      88,
      88,
      105
    ],
    "observedWriteCounts": [
      13,
      7,
      11,
      9,
      17
    ],
    "ordinaryPwritePreservesCurrentOffsetVerified": true,
    "ordinaryPwriteUsesExplicitOffsetVerified": true,
    "ordinaryWriteUsesOwnOffsetVerified": true,
    "outcome": "host_append_positioned_io_oracle_pass",
    "overwrittenBytes": 16,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "portablePosixBehaviorVerified": false,
    "privateAssetsUsed": false,
    "rawDescriptorsRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "run": "48152133513",
    "sameOwnedFileIndependentOpensVerified": true,
    "schema": 1,
    "sdkProvisionAttempted": false,
    "secondAppendUsesCurrentEofVerified": true,
    "sharedGameplayVerified": false,
    "sourceRevision": "215d724b8ee3b721c91895ce24717b82598569de",
    "stage": "complete",
    "statusFlagsChangedAfterOpen": false,
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "writtenBytes": 57
  },
  "artifact": {
    "id": 16210867572,
    "name": "black-host-append-positioned-io-aggregate",
    "sizeBytes": 1241,
    "digest": "sha256:2f250f1d6827c63cf4b5f4cbd25165d7ada0fad1dd5a94d51c70dad469c721e4",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "fbbbac32c0a3656e5164f9cab28253e0fb500991",
    "workflow": "0634bee3b7b54d85c2f32c5673a5c4f21cf1bc3d"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact append positioned IO observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_append_positioned_io_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostAppendPositionedIoExecuted===false&&s.fixtureAssertions===12,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","appendPwritePreservesCurrentOffsetVerified","appendWriteIgnoresSeekVerified","hostAppendPositionedIoVerified","independentOffsetsAndFlagsVerified","linuxAppendPwriteAtEofVerified","nonRoot","ordinaryPwritePreservesCurrentOffsetVerified","ordinaryPwriteUsesExplicitOffsetVerified","ordinaryWriteUsesOwnOffsetVerified","sameOwnedFileIndependentOpensVerified","secondAppendUsesCurrentEofVerified","temporaryDirectoryRetired"])req(a[k]===true,"measured "+k);
 for(const k of ["androidAppendPositionedIoExecuted","atomicAppendUnderConcurrencyVerified","cleanupError","concurrentWritersTested","crashPersistenceTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","portablePosixBehaviorVerified","privateAssetsUsed","rawDescriptorsRetained","rawPathsRetained","rawPayloadRetained","sdkProvisionAttempted","sharedGameplayVerified","statusFlagsChangedAfterOpen","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.writtenBytes===57&&a.appendedBytes===41&&a.overwrittenBytes===16&&a.comparedBytes===499&&a.closedDescriptors===2,"counts");
 req(equal(a.observedWriteCounts,[13,7,11,9,17])&&equal(a.observedSizes,[64,77,77,88,88,105])&&equal(a.observedOffsets,[[12,5],[12,77],[19,77],[19,77],[19,77],[19,105]])&&equal(a.observedAppendFlags,[[false,true],[false,true],[false,true],[false,true],[false,true],[false,true]]),"trace");
 req(a.observedWriteCounts.reduce((x,y)=>x+y,0)===a.writtenBytes&&a.appendedBytes+a.overwrittenBytes===a.writtenBytes&&a.observedSizes.reduce((x,y)=>x+y,0)===a.comparedBytes&&a.observedSizes.at(-1)-a.observedSizes[0]===a.appendedBytes,"accounting");
 req(a.writtenBytes===s.expectedWrittenBytes&&a.appendedBytes===s.expectedAppendedBytes&&a.overwrittenBytes===s.expectedOverwrittenBytes&&a.comparedBytes===s.expectedComparedBytes&&equal(a.observedWriteCounts,s.expectedWriteCounts)&&equal(a.observedSizes,s.expectedSizes)&&equal(a.observedOffsets,s.expectedOffsets)&&equal(a.observedAppendFlags,s.expectedAppendFlags)&&equal(a.observedImageSha256,a.expectedImageSha256)&&equal(a.expectedImageSha256,s.expectedImageSha256),"oracle");
 req(r.priorArchiveVerification.negativeControlsRejected===170&&r.priorArchiveVerification.copiedBytes===129&&r.priorArchiveVerification.comparedBytes===1450&&r.priorArchiveVerification.eofZeroResults===2&&r.priorArchiveVerification.androidCopyFileRangeExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_append_positioned_io/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-append-positioned-io.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===165,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,writtenBytes:57,appendedBytes:41,overwrittenBytes:16,comparedBytes:499,hostAppendPositionedIoVerified:true,androidAppendPositionedIoExecuted:false}));
