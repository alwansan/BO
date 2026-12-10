import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48473423901.json"));
const expected={
  "run": 48473423901,
  "job": 148903049706,
  "sourceRevision": "6166e4cf7a31ed9dedfb32137abfabbb07f5ce63",
  "workflowConclusion": "success",
  "regressionRun": 48473423790,
  "regressionJob": 148903049458,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48472257916,
    "archiveOnly": true,
    "negativeControlsRejected": 143,
    "nameSets": 13,
    "mainReadbacks": 15,
    "workerReadbacks": 15,
    "hostPthreadNamesVerified": true,
    "androidPthreadNamesExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostPthreadSpinlocksExecuted": false,
    "expectedSlotCounts": [
      12,
      12
    ],
    "expectedSlotSums": [
      2448,
      2460
    ],
    "expectedSlotMasks": [
      5592405,
      11184810
    ],
    "expectedRoleWrites": [
      8,
      8,
      8
    ],
    "expectedInitializations": 2,
    "expectedCreates": 2,
    "expectedJoins": 2,
    "expectedLockCalls": 24,
    "expectedTrylockCalls": 2,
    "expectedUnlockCalls": 26,
    "expectedGuardChecks": 26,
    "expectedIdentityChecks": 3,
    "expectedDestroys": 2,
    "expectedLedgerEntries": 24
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_pthread_spinlocks",
    "run": "48473423901",
    "sourceRevision": "6166e4cf7a31ed9dedfb32137abfabbb07f5ce63",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedSlotCounts": [
      12,
      12
    ],
    "observedSlotSums": [
      2448,
      2460
    ],
    "observedSlotMasks": [
      5592405,
      11184810
    ],
    "observedRoleWrites": [
      8,
      8,
      8
    ],
    "initializations": 2,
    "creates": 2,
    "joins": 2,
    "lockCalls": 24,
    "trylockCalls": 2,
    "unlockCalls": 26,
    "guardChecks": 26,
    "identityChecks": 3,
    "destroys": 2,
    "ledgerEntries": 24,
    "hostPthreadSpinlocksVerified": true,
    "privateSpinlocksVerified": true,
    "positiveAcquisitionVerified": true,
    "postJoinTrylockVerified": true,
    "ledgerCoverageVerified": true,
    "exclusiveEntryGuardPassed": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidPthreadSpinlocksExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "contentionProven": false,
    "fairnessTested": false,
    "busyTrylockTested": false,
    "processSharedTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawAddressesRetained": false,
    "ledgerOrderRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_pthread_spinlocks_oracle_pass"
  },
  "artifact": {
    "id": 16366961464,
    "name": "black-host-pthread-spinlocks-aggregate",
    "sizeBytes": 816,
    "digest": "sha256:b085406ceaf94aa81b2e48359f7e42babf12828d3fa95fa4153210beb6da1602",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "0a0cc7877f3c8e1b4f0bcfdefa0bdd3eed534557",
    "workflow": "ec204c446606453a8f4bc84f4440279455253cfe"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed native pthread spinlocks archive");
 const a=r.aggregate,s=r.selfTest,counts=[0,0],sums=[0,0],masks=[0,0],roles=[0,0,0];
 for(let role=0;role<3;role++)for(let step=0;step<8;step++){
  const k=step%2,bit=2**(role*8+step);
  req(!(masks[k]&bit),"unique ledger bit");
  counts[k]++;sums[k]+=(role+1)*100+step+1;masks[k]|=bit;roles[role]++;
 }
 req(!(masks[0]&masks[1])&&(masks[0]|masks[1])===2**24-1,"disjoint full coverage");
 for(const [key,v] of Object.entries({SlotCounts:counts,SlotSums:sums,SlotMasks:masks,RoleWrites:roles}))req(eq(a["observed"+key],v)&&eq(s["expected"+key],v),"model "+key);
 const writes=roles.reduce((x,y)=>x+y,0),k=counts.length;
 const c={Initializations:k,Creates:roles.length-1,Joins:roles.length-1,LockCalls:writes,TrylockCalls:k,UnlockCalls:writes+k,GuardChecks:writes+k,IdentityChecks:roles.length,Destroys:k,LedgerEntries:writes};
 for(const [key,v] of Object.entries(c))req(a[key[0].toLowerCase()+key.slice(1)]===v&&s["expected"+key]===v,"count "+key);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_pthread_spinlocks_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostPthreadSpinlocksExecuted,"scope");
 for(const k of ["hostPthreadSpinlocksVerified","privateSpinlocksVerified","positiveAcquisitionVerified","postJoinTrylockVerified","ledgerCoverageVerified","exclusiveEntryGuardPassed","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidPthreadSpinlocksExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","contentionProven","fairnessTested","busyTrylockTested","processSharedTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","ledgerOrderRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_pthread_spinlocks/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pthread-spinlocks.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===101,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,lockCalls:record.aggregate.lockCalls,ledgerEntries:record.aggregate.ledgerEntries,hostPthreadSpinlocksVerified:true,androidPthreadSpinlocksExecuted:false}));
