import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48478541982.json"));
const expected={
  "run": 48478541982,
  "job": 148920024921,
  "sourceRevision": "cc5eebbb4de7d1b5169e23683599730af1d5aafa",
  "workflowConclusion": "success",
  "regressionRun": 48478541671,
  "regressionJob": 148920024377,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48477283913,
    "archiveOnly": true,
    "negativeControlsRejected": 125,
    "publications": 3,
    "comparedBytes": 384,
    "hostProcessSharedCondVerified": true,
    "androidProcessSharedCondExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostRobustMutexExecuted": false,
    "expectedPartialCounts": [
      8,
      8
    ],
    "expectedCompleteCounts": [
      8,
      8
    ],
    "expectedForks": 3,
    "expectedReaps": 3,
    "expectedOwnerExits": 2,
    "expectedNormalAcquisitions": 5,
    "expectedOwnerDeadAcquisitions": 2,
    "expectedConsistentCalls": 2,
    "expectedUnlocks": 5,
    "expectedPartialComparedWords": 16,
    "expectedCompleteComparedWords": 40,
    "expectedChildIdentityChecks": 3,
    "expectedAttrChecks": 2,
    "expectedAttrDestroys": 1,
    "expectedMutexDestroys": 1,
    "expectedUnmaps": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_robust_mutex",
    "run": "48478541982",
    "sourceRevision": "cc5eebbb4de7d1b5169e23683599730af1d5aafa",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedPartialCounts": [
      8,
      8
    ],
    "observedCompleteCounts": [
      8,
      8
    ],
    "forks": 3,
    "reaps": 3,
    "ownerExits": 2,
    "normalAcquisitions": 5,
    "ownerDeadAcquisitions": 2,
    "consistentCalls": 2,
    "unlocks": 5,
    "partialComparedWords": 16,
    "completeComparedWords": 40,
    "childIdentityChecks": 3,
    "attrChecks": 2,
    "attrDestroys": 1,
    "mutexDestroys": 1,
    "unmaps": 1,
    "hostRobustMutexVerified": true,
    "sharedRobustAttributesVerified": true,
    "ownedOwnerExitVerified": true,
    "ownerDeadAcquisitionVerified": true,
    "partialStateVerified": true,
    "consistentRepairVerified": true,
    "normalReacquisitionVerified": true,
    "freshChildReadbackVerified": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidRobustMutexExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "unrecoverableStateTested": false,
    "externalProcessesTargeted": false,
    "forcedTerminationUsed": false,
    "contendedWaitTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawProcessIdsRetained": false,
    "rawAddressesRetained": false,
    "rawPayloadRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_robust_mutex_oracle_pass"
  },
  "artifact": {
    "id": 16368962787,
    "name": "black-host-robust-mutex-aggregate",
    "sizeBytes": 830,
    "digest": "sha256:ba4741f252de3af77c05657e20b2fa6143e61519aa6ed57b1930e00daf733089",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "3851401cc9287da03cd5780e83c5296231fd5035",
    "workflow": "a5c8059b9f7b85ded3637264788e28cb508bcbd7"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed native robust mutex archive");
 const a=r.aggregate,s=r.selfTest,cycles=2,words=8;
 const complete=epoch=>Array.from({length:words},(_,i)=>1000+epoch*137+i*23);
 const partialCounts=[],completeCounts=[];
 for(let g=1;g<=cycles;g++){
  const before=complete(g-1),after=complete(g),partial=[...after.slice(0,words/2),...before.slice(words/2)];
  req(partial.filter((v,i)=>v!==before[i]).length===words/2,"half epoch written");
  partialCounts.push(partial.length);completeCounts.push(after.length);
 }
 req(eq(a.observedPartialCounts,partialCounts)&&eq(s.expectedPartialCounts,partialCounts)&&eq(a.observedCompleteCounts,completeCounts)&&eq(s.expectedCompleteCounts,completeCounts),"independent partial/complete epoch model");
 const c={Forks:cycles+1,Reaps:cycles+1,OwnerExits:cycles,NormalAcquisitions:2*cycles+1,OwnerDeadAcquisitions:cycles,ConsistentCalls:cycles,Unlocks:2*cycles+1,PartialComparedWords:cycles*words,CompleteComparedWords:(2*cycles+1)*words,ChildIdentityChecks:cycles+1,AttrChecks:2,AttrDestroys:1,MutexDestroys:1,Unmaps:1};
 for(const [key,v] of Object.entries(c))req(a[key[0].toLowerCase()+key.slice(1)]===v&&s["expected"+key]===v,"count "+key);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_robust_mutex_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostRobustMutexExecuted,"scope");
 for(const k of ["hostRobustMutexVerified","sharedRobustAttributesVerified","ownedOwnerExitVerified","ownerDeadAcquisitionVerified","partialStateVerified","consistentRepairVerified","normalReacquisitionVerified","freshChildReadbackVerified","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidRobustMutexExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","unrecoverableStateTested","externalProcessesTargeted","forcedTerminationUsed","contendedWaitTested","deniedOperationsTested","timingPerformanceVerified","rawProcessIdsRetained","rawAddressesRetained","rawPayloadRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_robust_mutex/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-robust-mutex.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===100,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,consistentCalls:record.aggregate.consistentCalls,completeComparedWords:record.aggregate.completeComparedWords,hostRobustMutexVerified:true,androidRobustMutexExecuted:false}));
