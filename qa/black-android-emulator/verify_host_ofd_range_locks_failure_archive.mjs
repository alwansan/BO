import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48281431101.json"));
const expected={
  "run": 48281431101,
  "job": 148224747572,
  "sourceRevision": "984fb7a6276664c1c175adf458f879bbba07ffd0",
  "workflowConclusion": "failure",
  "regressionRun": 48281431067,
  "regressionJob": 148224747370,
  "regressionConclusion": "success",
  "priorArchiveVerification": {
    "run": 48280760908,
    "archiveOnly": true,
    "negativeControlsRejected": 221,
    "comparedBytes": 888,
    "movedBytes": 92,
    "hostSpliceOffsetsVerified": true,
    "androidSpliceOffsetsExecuted": false
  },
  "steps": [
    {
      "name": "Set up job",
      "conclusion": "success"
    },
    {
      "name": "Run actions/checkout@11bd71901bbe5b1630ceea73d27597364c9af683",
      "conclusion": "success"
    },
    {
      "name": "Verify OFD range lock reference",
      "conclusion": "failure"
    },
    {
      "name": "Observe owned file byte-range locks",
      "conclusion": "skipped"
    },
    {
      "name": "Retain bounded host aggregate",
      "conclusion": "success"
    },
    {
      "name": "Post Run actions/checkout@11bd71901bbe5b1630ceea73d27597364c9af683",
      "conclusion": "success"
    },
    {
      "name": "Complete job",
      "conclusion": "success"
    }
  ],
  "failure": {
    "stage": "reference_self_test",
    "traceback": [
      "Traceback (most recent call last):",
      "  File \"/home/runner/work/BO/BO/qa/black-android-emulator/host_ofd_range_locks/probe.py\", line 217, in <module>",
      "    self_test()",
      "  File \"/home/runner/work/BO/BO/qa/black-android-emulator/host_ofd_range_locks/probe.py\", line 102, in self_test",
      "    assert sum(op[0]==\"get\" for op in OPS)==14",
      "           ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^",
      "AssertionError"
    ],
    "exitCode": 1,
    "artifactWarning": "##[warning]No files were found with the provided path: /home/runner/work/_temp/black-host-ofd-range-locks/aggregate.json. No artifacts will be uploaded.",
    "expectedQueryCount": 14,
    "sourceQueryCount": 13,
    "expectedSetCount": 10,
    "sourceSetCount": 11,
    "category": "fixture_operation_count_mismatch"
  },
  "artifactCount": 0,
  "scope": {
    "hostOfdRangeLocksExecuted": false,
    "hostOfdRangeLocksVerified": false,
    "androidOfdRangeLocksExecuted": false,
    "emulatorExecuted": false,
    "nativeArm64Verified": false,
    "physicalPhonePairVerified": false,
    "sharedGameplayVerified": false,
    "rerunPerformed": false
  },
  "sourceBlobs": {
    "python": "e51bdf3d241fdbac7aaf7611b7e5d51753c568cf",
    "workflow": "ad099fe3e03b8c2b58c8d177a787ffeccf5bba2c"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
function verify(r){
 req(eq(r,expected),"exact OFD self-test failure observation");
 req(r.workflowConclusion==="failure"&&r.regressionConclusion==="success"&&r.artifactCount===0,"failure scope");
 const f=r.failure;
 req(f.category==="fixture_operation_count_mismatch"&&f.stage==="reference_self_test"&&f.exitCode===1&&f.expectedQueryCount===14&&f.sourceQueryCount===13&&f.expectedSetCount===10&&f.sourceSetCount===11,"fixture counts");
 req(f.traceback.some(x=>x.includes('assert sum(op[0]=="get" for op in OPS)==14'))&&f.traceback.at(-1)==="AssertionError"&&f.artifactWarning.includes("No artifacts will be uploaded"),"failure trace");
 req(r.steps.find(s=>s.name==="Verify OFD range lock reference")?.conclusion==="failure"&&r.steps.find(s=>s.name==="Observe owned file byte-range locks")?.conclusion==="skipped","actual job steps");
 req(Object.values(r.scope).every(x=>x===false),"no promotion");
 req(r.priorArchiveVerification.negativeControlsRejected===221&&r.priorArchiveVerification.androidSpliceOffsetsExecuted===false,"prior scope");
}
verify(record);
const b=read("./host_ofd_range_locks/probe.py");
req(createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex")===record.sourceBlobs.python,"pinned source");
const src=b.toString("utf8"),op=src.slice(src.indexOf("OPS=["),src.indexOf("EXPECTED="));
req((op.match(/\["get",/g)||[]).length===13&&(op.match(/\["set",/g)||[]).length===11,"recount source without executing");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-ofd-range-locks.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);req(negatives===54,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,fixtureOperationCountMismatch:true,sourceQueryCount:13,sourceSetCount:11,hostOfdRangeLocksExecuted:false,androidOfdRangeLocksExecuted:false,artifactCount:0}));
