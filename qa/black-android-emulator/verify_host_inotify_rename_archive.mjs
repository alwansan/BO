import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48140515995.json"));
const expected={
  "run": 48140515995,
  "job": 147740535183,
  "sourceRevision": "891815696469d5c04f4d64f04e592465f1bd8de5",
  "workflowConclusion": "success",
  "regressionRun": 48140515459,
  "regressionJob": 147740534020,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48138548612,
    "archiveOnly": true,
    "negativeControlsRejected": 203,
    "comparedBytes": 96,
    "blockedAttempts": 6,
    "traceEvents": 17,
    "hostFlockDescriptionVerified": true,
    "androidFlockExecuted": false
  },
  "selfTest": {
    "expectedBatchCounts": [
      1,
      2,
      1,
      1,
      1
    ],
    "expectedComparedBytes": 83,
    "expectedEmptyChecks": 6,
    "expectedMovePairs": 1,
    "expectedPayloadSha256": "33e47f07f857869a5e6d38edf142a16ed8f006ad38675f552b017f3cd2176648",
    "expectedPollMasks": [
      0,
      1,
      0,
      1,
      0,
      1,
      0,
      1,
      0,
      1,
      0
    ],
    "expectedTrace": [
      [
        "A",
        256,
        "file",
        "zero"
      ],
      [
        "A",
        64,
        "file",
        "move"
      ],
      [
        "B",
        128,
        "file",
        "move"
      ],
      [
        "B",
        512,
        "file",
        "zero"
      ],
      [
        "A",
        32768,
        "none",
        "zero"
      ],
      [
        "B",
        32768,
        "none",
        "zero"
      ]
    ],
    "fixtureAssertions": 12,
    "hostInotifyRenameExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "allOwnedObjectsRetired": true,
    "androidInotifyExecuted": false,
    "cleanupError": false,
    "comparedBytes": 83,
    "concurrentMutationsTested": false,
    "createEventVerified": true,
    "crossFilesystemRenameTested": false,
    "deleteEventVerified": true,
    "distinctWatchesVerified": true,
    "emptyChecks": 6,
    "emulatorExecuted": false,
    "evidenceKind": "host_linux_owned_directory_inotify_rename",
    "expectedPayloadSha256": "33e47f07f857869a5e6d38edf142a16ed8f006ad38675f552b017f3cd2176648",
    "externalNetworkUsed": false,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostInotifyRenameVerified": true,
    "hostMachine": "x86_64",
    "ignoredEvents": 2,
    "inotifyFlagsVerified": true,
    "matchedMovePairs": 1,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedBatchCounts": [
      1,
      2,
      1,
      1,
      1
    ],
    "observedPayloadSha256": "33e47f07f857869a5e6d38edf142a16ed8f006ad38675f552b017f3cd2176648",
    "observedPollMasks": [
      0,
      1,
      0,
      1,
      0,
      1,
      0,
      1,
      0,
      1,
      0
    ],
    "observedTrace": [
      [
        "A",
        256,
        "file",
        "zero"
      ],
      [
        "A",
        64,
        "file",
        "move"
      ],
      [
        "B",
        128,
        "file",
        "move"
      ],
      [
        "B",
        512,
        "file",
        "zero"
      ],
      [
        "A",
        32768,
        "none",
        "zero"
      ],
      [
        "B",
        32768,
        "none",
        "zero"
      ]
    ],
    "outcome": "host_inotify_rename_oracle_pass",
    "ownedDistinctDirectoriesVerified": true,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "pollRegistrationRetired": true,
    "privateAssetsUsed": false,
    "queueOverflowTested": false,
    "rawDescriptorsRetained": false,
    "rawPathsRetained": false,
    "rawPayloadRetained": false,
    "rawRenameCookiesRetained": false,
    "rawWatchIdsRetained": false,
    "recursiveWatchTested": false,
    "renameIdentityVerified": true,
    "renamePairCookieMatchedVerified": true,
    "renamedPayloadVerified": true,
    "run": "48140515995",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "891815696469d5c04f4d64f04e592465f1bd8de5",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false,
    "watchRemovalVerified": true
  },
  "artifact": {
    "id": 16204745801,
    "name": "black-host-inotify-rename-aggregate",
    "sizeBytes": 987,
    "digest": "sha256:ca56be628afa5b090261258c2a4dbdcfa4243403a31c4faf6af373d9a7a48a39",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "02500b039066c5e1d2608f4ea69558b27750a9c5",
    "workflow": "4474e77b46ace6e9e42fad92fc8fc8112bed6ab4"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const equal=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(equal(r,expected),"exact inotify rename observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_inotify_rename_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot===true,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostInotifyRenameExecuted===false&&s.fixtureAssertions===12,"reference self-test");
 for(const k of ["allOwnedObjectsRetired","createEventVerified","deleteEventVerified","distinctWatchesVerified","hostInotifyRenameVerified","inotifyFlagsVerified","nonRoot","ownedDistinctDirectoriesVerified","pollRegistrationRetired","renameIdentityVerified","renamePairCookieMatchedVerified","renamedPayloadVerified","temporaryDirectoryRetired","watchRemovalVerified"])req(a[k]===true,"measured "+k);
 for(const k of ["androidInotifyExecuted","cleanupError","concurrentMutationsTested","crossFilesystemRenameTested","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","queueOverflowTested","rawDescriptorsRetained","rawPathsRetained","rawPayloadRetained","rawRenameCookiesRetained","rawWatchIdsRetained","recursiveWatchTested","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 req(a.comparedBytes===83&&a.emptyChecks===6&&a.matchedMovePairs===1&&a.ignoredEvents===2,"event counts");
 req(equal(a.observedTrace,[["A",256,"file","zero"],["A",64,"file","move"],["B",128,"file","move"],["B",512,"file","zero"],["A",32768,"none","zero"],["B",32768,"none","zero"]])&&equal(a.observedBatchCounts,[1,2,1,1,1])&&equal(a.observedPollMasks,[0,1,0,1,0,1,0,1,0,1,0]),"exact trace");
 req(a.observedBatchCounts.reduce((x,y)=>x+y,0)===a.observedTrace.length&&a.observedTrace.length===6&&a.observedTrace.filter(t=>t[1]===32768).length===2,"event accounting");
 req(a.comparedBytes===s.expectedComparedBytes&&a.emptyChecks===s.expectedEmptyChecks&&a.matchedMovePairs===s.expectedMovePairs&&equal(a.observedTrace,s.expectedTrace)&&equal(a.observedBatchCounts,s.expectedBatchCounts)&&equal(a.observedPollMasks,s.expectedPollMasks)&&a.observedPayloadSha256===a.expectedPayloadSha256&&a.expectedPayloadSha256===s.expectedPayloadSha256,"oracle");
 req(r.priorArchiveVerification.negativeControlsRejected===203&&r.priorArchiveVerification.comparedBytes===96&&r.priorArchiveVerification.blockedAttempts===6&&r.priorArchiveVerification.traceEvents===17&&r.priorArchiveVerification.androidFlockExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_inotify_rename/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-inotify-rename.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===160,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,comparedBytes:83,traceEvents:6,matchedMovePairs:1,hostInotifyRenameVerified:true,androidInotifyExecuted:false}));
