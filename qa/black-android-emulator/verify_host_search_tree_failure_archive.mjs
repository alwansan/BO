import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48500334019.json"));
const expected={
  "run": 48500334019,
  "job": 148992798654,
  "sourceRevision": "b9f75aaebb6c6b77b4700f48f7a5ee06785167df",
  "workflowConclusion": "failure",
  "regressionRun": 48500333886,
  "regressionJob": 148992797972,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48498776875,
    "archiveOnly": true,
    "negativeControlsRejected": 210,
    "tables": 12,
    "finds": 48,
    "hostHashTableVerified": true,
    "androidHashTableExecuted": false
  },
  "steps": [
    {
      "name": "Compile owned native host probe without installation",
      "conclusion": "failure"
    },
    {
      "name": "Verify owned search tree reference",
      "conclusion": "skipped"
    },
    {
      "name": "Observe owned search tree deletion and traversal",
      "conclusion": "skipped"
    },
    {
      "name": "Retain bounded host aggregate",
      "conclusion": "success"
    }
  ],
  "compilerDiagnostics": [
    "qa/black-android-emulator/host_search_tree/probe.c:11:8: error: redefinition of ‘struct entry’",
    "   11 | struct entry { int key,payload,retired; };",
    "      |        ^~~~~",
    "In file included from qa/black-android-emulator/host_search_tree/probe.c:3:",
    "/usr/include/search.h:69:16: note: originally defined here",
    "   69 | typedef struct entry",
    "      |                ^~~~~",
    "##[error]Process completed with exit code 1."
  ],
  "failureStage": "compile",
  "failureCause": "probe struct entry tag collides with search.h",
  "compilerExitCode": 1,
  "artifactCount": 0,
  "artifactUploadWarningObserved": true,
  "selfTestExecuted": false,
  "nativeProbeExecuted": false,
  "hostSearchTreeVerified": false,
  "androidSearchTreeExecuted": false,
  "emulatorExecuted": false,
  "nativeArm64Verified": false,
  "physicalPhonePairVerified": false,
  "sharedGameplayVerified": false,
  "retryAttempted": false,
  "sourceBlobs": {
    "c": "05d93505adff369ce3661f3cdac8bc8dd820e998",
    "workflow": "d8c92a191aee279cbb7954f1bdc69bc07d67fa5e"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact archived search tree compile failure");
 req(r.workflowConclusion==="failure"&&r.failureStage==="compile"&&r.compilerExitCode===1&&r.regressionConclusion==="success","failed compile, successful independent regression");
 req(JSON.stringify(r.steps.map(s=>s.conclusion))===JSON.stringify(["failure","skipped","skipped","success"]),"no native execution");
 req(r.compilerDiagnostics[0].includes("redefinition of")&&r.compilerDiagnostics[0].includes("struct entry")&&r.compilerDiagnostics[4].includes("/usr/include/search.h:69:16")&&r.compilerDiagnostics[7].includes("exit code 1"),"observed compiler conflict");
 req(r.artifactCount===0&&r.artifactUploadWarningObserved===true,"no runtime aggregate");
 for(const k of ["selfTestExecuted","nativeProbeExecuted","hostSearchTreeVerified","androidSearchTreeExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","retryAttempted"])req(r[k]===false,"scope "+k);
 req(r.priorArchiveVerification.negativeControlsRejected===210&&r.priorArchiveVerification.hostHashTableVerified===true,"prior archive verification");
}
verify(record);
const bytes=read("./host_search_tree/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned failed source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-search-tree.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===46,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,failureStage:record.failureStage,hostSearchTreeVerified:false,nativeProbeExecuted:false,artifactCount:0,retryAttempted:false}));
