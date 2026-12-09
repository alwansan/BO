import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48307277403.json"));
const expected={
  "run": 48307277403,
  "job": 148314876886,
  "sourceRevision": "d6407d298ba9ad65dd7374af40a00748dbba603d",
  "workflowConclusion": "success",
  "regressionRun": 48307277325,
  "regressionJob": 148314876922,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48305516739,
    "archiveOnly": true,
    "negativeControlsRejected": 109,
    "comparedBytes": 32768,
    "parentComparedBytes": 16384,
    "childConfirmedComparedBytes": 16384,
    "hostForkMappingIsolationVerified": true,
    "androidForkMappingIsolationExecuted": false
  },
  "selfTest": {
    "expectedBufferCapacity": 64,
    "expectedClosedDescriptors": 10,
    "expectedCursorStates": [
      [
        0,
        0,
        0
      ],
      [
        1,
        1,
        0
      ],
      [
        2,
        2,
        0
      ],
      [
        2,
        2,
        2
      ],
      [
        0,
        0,
        2
      ],
      [
        2,
        2,
        2
      ]
    ],
    "expectedEntriesPerScan": 9,
    "expectedEntryComparisons": 27,
    "expectedEofChecks": 5,
    "expectedScanTags": [
      [
        0,
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8
      ],
      [
        0,
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8
      ],
      [
        0,
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8
      ]
    ],
    "fixtureAssertions": 14,
    "hostDirectoryCursorExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "aliasRewindVerified": true,
    "allOwnedObjectsRetired": true,
    "androidDirectoryCursorExecuted": false,
    "bufferCapacity": 64,
    "bufferGuardChecks": 26,
    "cleanupError": false,
    "cloexecVerified": true,
    "closedDescriptors": 10,
    "concurrentMutationTested": false,
    "crossFilesystemTested": false,
    "directoryOrderAssumed": false,
    "emulatorExecuted": false,
    "entryComparisons": 27,
    "eofChecks": 5,
    "evidenceKind": "host_linux_owned_directory_cursor",
    "exactEntryIdentityVerified": true,
    "externalNetworkUsed": false,
    "firstBatchEntries": 1,
    "getdentsCalls": 26,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostDirectoryCursorVerified": true,
    "hostMachine": "x86_64",
    "independentCursorVerified": true,
    "nativeArm64Verified": false,
    "nonRoot": true,
    "observedCursorStates": [
      [
        0,
        0,
        0
      ],
      [
        1,
        1,
        0
      ],
      [
        2,
        2,
        0
      ],
      [
        2,
        2,
        2
      ],
      [
        0,
        0,
        2
      ],
      [
        2,
        2,
        2
      ]
    ],
    "observedScanTags": [
      [
        0,
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8
      ],
      [
        0,
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8
      ],
      [
        0,
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8
      ]
    ],
    "outcome": "host_directory_cursor_oracle_pass",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawCookiesRetained": false,
    "rawDescriptorsRetained": false,
    "rawInodesRetained": false,
    "rawPathsRetained": false,
    "run": "48307277403",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "sharedContinuationVerified": true,
    "sharedGameplayVerified": false,
    "sourceRevision": "d6407d298ba9ad65dd7374af40a00748dbba603d",
    "stage": "complete",
    "temporaryDirectoryRetired": true,
    "timingPerformanceVerified": false
  },
  "artifact": {
    "id": 16286251388,
    "name": "black-host-directory-cursor-aggregate",
    "sizeBytes": 845,
    "digest": "sha256:38f45681e0897e0099368763d941dc252fada298ae06716ab7a9d69f0e02b1d2",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "8a4ae8d404976f68cd8d433f45ffe3403a3c222b",
    "workflow": "84a37d51577cf37bdc5926952af9aaeabea6c2e9"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact directory cursor observation");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="success"&&r.regressionConclusion==="success"&&a.stage==="complete"&&a.outcome==="host_directory_cursor_oracle_pass"&&a.hostMachine==="x86_64"&&a.nonRoot,"host scope");
 req(s.oracleSelfTestPassed===true&&s.hostDirectoryCursorExecuted===false&&s.fixtureAssertions===14,"reference self-test");
 for(const k of ["aliasRewindVerified","allOwnedObjectsRetired","cloexecVerified","exactEntryIdentityVerified","hostDirectoryCursorVerified","independentCursorVerified","sharedContinuationVerified","temporaryDirectoryRetired"])req(a[k]===true,"measured "+k);
 for(const k of ["androidDirectoryCursorExecuted","cleanupError","concurrentMutationTested","crossFilesystemTested","directoryOrderAssumed","emulatorExecuted","externalNetworkUsed","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawCookiesRetained","rawDescriptorsRetained","rawInodesRetained","rawPathsRetained","sdkProvisionAttempted","sharedGameplayVerified","timingPerformanceVerified"])req(a[k]===false,"no promotion "+k);
 const names=[".","..",...Array.from({length:7},(_,i)=>"entry_"+String(i).padStart(11,"0"))],tags=names.map((_,i)=>i);
 const lengths=names.map(n=>Math.ceil((19+n.length+1)/8)*8);
 let shared=0,independent=0;const states=[];
 for(const op of ["initial","partial","finish_shared","finish_independent","rewind_shared","finish_shared"]){
  if(op==="partial")shared=1;else if(op==="finish_shared")shared=2;else if(op==="finish_independent")independent=2;else if(op==="rewind_shared")shared=0;
  states.push([shared,shared,independent]);
 }
 const scans=[tags,tags,tags];
 req(eq(a.observedCursorStates,states)&&eq(s.expectedCursorStates,states)&&eq(a.observedScanTags,scans)&&eq(s.expectedScanTags,scans),"independent cursor and set model");
 req(a.bufferCapacity===64&&s.expectedBufferCapacity===64&&lengths.every(n=>n<=64)&&lengths.reduce((x,y)=>x+y,0)>64,"buffer admission");
 req(a.entryComparisons===scans.flat().length&&s.expectedEntryComparisons===27&&s.expectedEntriesPerScan===9&&a.eofChecks===5&&s.expectedEofChecks===5&&a.closedDescriptors===10&&s.expectedClosedDescriptors===10,"exact set and retirement accounting");
 req(a.firstBatchEntries>=1&&a.firstBatchEntries<9&&a.bufferGuardChecks===a.getdentsCalls&&a.getdentsCalls>=Math.ceil(lengths.reduce((x,y)=>x+y,0)/64)*3+a.eofChecks&&a.getdentsCalls<=a.entryComparisons+a.eofChecks,"bounded observed batch accounting");
 req(r.priorArchiveVerification.negativeControlsRejected===109&&r.priorArchiveVerification.androidForkMappingIsolationExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_directory_cursor/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-directory-cursor.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===165,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,entryComparisons:record.aggregate.entryComparisons,getdentsCalls:record.aggregate.getdentsCalls,hostDirectoryCursorVerified:true,androidDirectoryCursorExecuted:false}));
