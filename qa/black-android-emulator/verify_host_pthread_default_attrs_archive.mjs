import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48474681001.json"));
const expected={
  "run": 48474681001,
  "job": 148907230223,
  "sourceRevision": "c19169ad4523fedc41698444d21447b62453ab29",
  "workflowConclusion": "success",
  "regressionRun": 48474680846,
  "regressionJob": 148907229642,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48473423901,
    "archiveOnly": true,
    "negativeControlsRejected": 101,
    "lockCalls": 24,
    "ledgerEntries": 24,
    "hostPthreadSpinlocksVerified": true,
    "androidPthreadSpinlocksExecuted": false
  },
  "selfTest": {
    "fixtureAssertions": 12,
    "oracleSelfTestPassed": true,
    "hostPthreadDefaultAttrsExecuted": false,
    "expectedTemplatePages": [
      2,
      3,
      5
    ],
    "expectedWorkerPages": [
      2,
      4,
      3,
      4,
      5,
      4
    ],
    "expectedDefaultGets": 9,
    "expectedGuardSets": 4,
    "expectedDefaultSets": 4,
    "expectedAttrDestroys": 15,
    "expectedCreates": 6,
    "expectedJoins": 6,
    "expectedIdentityChecks": 6,
    "expectedWorkerReads": 6,
    "expectedTemplateChecks": 3,
    "expectedSnapshotChecks": 3,
    "expectedOverrideChecks": 3,
    "expectedRestores": 1
  },
  "aggregate": {
    "schema": 1,
    "evidenceKind": "host_linux_owned_pthread_default_attrs",
    "run": "48474681001",
    "sourceRevision": "c19169ad4523fedc41698444d21447b62453ab29",
    "hostMachine": "x86_64",
    "nonRoot": true,
    "observedTemplatePages": [
      2,
      3,
      5
    ],
    "observedWorkerPages": [
      2,
      4,
      3,
      4,
      5,
      4
    ],
    "defaultGets": 9,
    "guardSets": 4,
    "defaultSets": 4,
    "attrDestroys": 15,
    "creates": 6,
    "joins": 6,
    "identityChecks": 6,
    "workerReads": 6,
    "templateChecks": 3,
    "snapshotChecks": 3,
    "overrideChecks": 3,
    "restores": 1,
    "hostPthreadDefaultAttrsVerified": true,
    "defaultTemplateReadbackVerified": true,
    "nullAttrInheritanceVerified": true,
    "explicitOverrideVerified": true,
    "savedSnapshotsPreserved": true,
    "unrelatedTemplateFieldsPreserved": true,
    "originalTemplateRestored": true,
    "allOwnedObjectsRetired": true,
    "cleanupError": false,
    "androidPthreadDefaultAttrsExecuted": false,
    "emulatorExecuted": false,
    "guestBootObserved": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "historicalRootCauseVerified": false,
    "guardProtectionTested": false,
    "stackExhaustionTested": false,
    "workerStackExtentTested": false,
    "concurrentDefaultMutationsTested": false,
    "deniedOperationsTested": false,
    "timingPerformanceVerified": false,
    "rawThreadIdsRetained": false,
    "rawAddressesRetained": false,
    "originalTemplateValuesRetained": false,
    "externalNetworkUsed": false,
    "privateAssetsUsed": false,
    "permissionsChanged": false,
    "packageInstallAttempted": false,
    "sdkProvisionAttempted": false,
    "stage": "complete",
    "outcome": "host_pthread_default_attrs_oracle_pass"
  },
  "artifact": {
    "id": 16366159807,
    "name": "black-host-pthread-default-attrs-aggregate",
    "sizeBytes": 824,
    "digest": "sha256:6ea089c42eb76e8d2c16b8a637af8c5e19d98dfb02381c80505f768a1e8acb23",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "c": "e13f99548561ede2b59cf325d1504d7c4c5bd6a4",
    "workflow": "3b5e16e75df2b72864cf6a8153cbd0481a23cdc9"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact observed native pthread default attrs archive");
 const a=r.aggregate,s=r.selfTest,template=[2,3,5],explicit=4,workers=template.flatMap(x=>[x,explicit]),g=template.length;
 req(template.every(x=>x!==explicit)&&new Set(template).size===g,"distinct settings");
 req(eq(a.observedTemplatePages,template)&&eq(s.expectedTemplatePages,template)&&eq(a.observedWorkerPages,workers)&&eq(s.expectedWorkerPages,workers),"independent guard-page template model");
 const c={DefaultGets:2+2*g+1,GuardSets:g+1,DefaultSets:g+1,AttrDestroys:2+2*g+workers.length+1,Creates:workers.length,Joins:workers.length,IdentityChecks:workers.length,WorkerReads:workers.length,TemplateChecks:g,SnapshotChecks:g,OverrideChecks:g,Restores:1};
 for(const [key,v] of Object.entries(c))req(a[key[0].toLowerCase()+key.slice(1)]===v&&s["expected"+key]===v,"count "+key);
 req(a.hostMachine==="x86_64"&&a.nonRoot&&a.stage==="complete"&&a.outcome==="host_pthread_default_attrs_oracle_pass"&&s.fixtureAssertions===12&&s.oracleSelfTestPassed&&!s.hostPthreadDefaultAttrsExecuted,"scope");
 for(const k of ["hostPthreadDefaultAttrsVerified","defaultTemplateReadbackVerified","nullAttrInheritanceVerified","explicitOverrideVerified","savedSnapshotsPreserved","unrelatedTemplateFieldsPreserved","originalTemplateRestored","allOwnedObjectsRetired"])req(a[k]===true,"verified "+k);
 for(const k of ["androidPthreadDefaultAttrsExecuted","emulatorExecuted","guestBootObserved","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","guardProtectionTested","stackExhaustionTested","workerStackExtentTested","concurrentDefaultMutationsTested","deniedOperationsTested","timingPerformanceVerified","rawThreadIdsRetained","rawAddressesRetained","originalTemplateValuesRetained","cleanupError","externalNetworkUsed","privateAssetsUsed","permissionsChanged","packageInstallAttempted","sdkProvisionAttempted"])req(a[k]===false,"scope "+k);
}
verify(record);
const bytes=read("./host_pthread_default_attrs/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-pthread-default-attrs.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===105,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,defaultSets:record.aggregate.defaultSets,workerReads:record.aggregate.workerReads,hostPthreadDefaultAttrsVerified:true,androidPthreadDefaultAttrsExecuted:false}));
