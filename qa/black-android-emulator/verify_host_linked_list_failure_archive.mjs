import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48527154970.json"));
const expected={
  "run": 48527154970,
  "job": 149084794054,
  "sourceRevision": "5d6b2d2929a6147059e49591eff0f2d20cbc44d9",
  "workflowConclusion": "failure",
  "regressionRun": 48527154613,
  "regressionJob": 149084792805,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48525455621,
    "archiveOnly": true,
    "negativeControlsRejected": 820,
    "finds": 48,
    "searches": 48,
    "fieldChecks": 1344,
    "hostLinearSearchVerified": true,
    "androidLinearSearchExecuted": false
  },
  "steps": [
    {
      "number": 1,
      "name": "Set up job",
      "conclusion": "success"
    },
    {
      "number": 2,
      "name": "Run actions/checkout@11bd71901bbe5b1630ceea73d27597364c9af683",
      "conclusion": "success"
    },
    {
      "number": 3,
      "name": "Compile owned native host probe without installation",
      "conclusion": "failure"
    },
    {
      "number": 4,
      "name": "Verify owned linked list reference",
      "conclusion": "skipped"
    },
    {
      "number": 5,
      "name": "Observe owned forward backward links and reinsertion",
      "conclusion": "skipped"
    },
    {
      "number": 6,
      "name": "Retain bounded host aggregate",
      "conclusion": "success"
    },
    {
      "number": 12,
      "name": "Post Run actions/checkout@11bd71901bbe5b1630ceea73d27597364c9af683",
      "conclusion": "success"
    },
    {
      "number": 13,
      "name": "Complete job",
      "conclusion": "success"
    }
  ],
  "diagnostics": [
    "qa/black-android-emulator/host_linked_list/probe.c: In function ‘run_role’:",
    "qa/black-android-emulator/host_linked_list/probe.c:97:19: error: array subscript -1 is below array bounds of ‘struct node[4]’ [-Werror=array-bounds=]",
    "qa/black-android-emulator/host_linked_list/probe.c:14:27: note: while referencing ‘nodes’",
    "qa/black-android-emulator/host_linked_list/probe.c:99:18: error: array subscript -1 is below array bounds of ‘int[4]’ [-Werror=array-bounds=]",
    "qa/black-android-emulator/host_linked_list/probe.c:90:28: note: while referencing ‘active’",
    "cc1: all warnings being treated as errors",
    "##[error]Process completed with exit code 1.",
    "##[warning]No files were found with the provided path: /home/runner/work/_temp/black-host-linked-list/aggregate.json. No artifacts will be uploaded."
  ],
  "artifactCount": 0,
  "stage": "compile",
  "exitCode": 1,
  "oracleSelfTestExecuted": false,
  "hostLinkedListExecuted": false,
  "hostLinkedListVerified": false,
  "androidLinkedListExecuted": false,
  "emulatorExecuted": false,
  "nativeArm64Verified": false,
  "physicalPhonePairVerified": false,
  "sharedGameplayVerified": false,
  "historicalRootCauseVerified": false,
  "rerunPerformed": false,
  "sourceBlobs": {
    "c": "8fcae3eea08ea892aa390fd81aef954a9c019b86",
    "workflow": "fc6f74bb6704ccbf76c9d7c824df8aa4dabf714b"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function model(r){
 const req=(ok,msg)=>{if(!ok)throw Error(msg)};
 req(r.workflowConclusion==="failure"&&r.stage==="compile"&&r.exitCode===1&&r.artifactCount===0,"compile failure only");
 const s=new Map(r.steps.map(x=>[x.number,x.conclusion]));
 req(s.get(1)==="success"&&s.get(2)==="success"&&s.get(3)==="failure"&&s.get(4)==="skipped"&&s.get(5)==="skipped"&&s.get(6)==="success","step conclusions");
 const errs=r.diagnostics.filter(l=>l.includes("error: array subscript -1"));
 req(errs.length===2&&errs[0].includes("probe.c:97:19:")&&errs[0].includes("struct node[4]")&&errs[1].includes("probe.c:99:18:")&&errs[1].includes("int[4]")&&errs.every(l=>l.includes("-Werror=array-bounds=")),"compiler diagnostics");
 req(r.diagnostics.some(l=>l==="cc1: all warnings being treated as errors")&&r.diagnostics.some(l=>l.includes("exit code 1"))&&r.diagnostics.some(l=>l.includes("No artifacts will be uploaded")),"termination");
 req(r.regressionConclusion==="success"&&r.priorArchiveVerification.negativeControlsRejected===820,"prior regression");
 for(const k of ["oracleSelfTestExecuted","hostLinkedListExecuted","hostLinkedListVerified","androidLinkedListExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","rerunPerformed"])req(r[k]===false,"scope "+k);
}
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact observed compile failure archive");
 model(r);
}
verify(record);
const bytes=read("./host_linked_list/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"pinned source");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-linked-list.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===62,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,stage:record.stage,exitCode:record.exitCode,artifactCount:record.artifactCount,hostLinkedListExecuted:false,hostLinkedListVerified:false,androidLinkedListExecuted:false}));
