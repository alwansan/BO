import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
import {verifyWorkflowTreePin} from "./verify_lab_workflow_tree_pin.mjs";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48564097118.json"));
const expected={"run":48564097118,"job":149213994622,"sourceRevision":"85a92e50b5972f0687e75e5078c746db38d6d00b","workflowConclusion":"failure","regressionRun":48564097048,"regressionJob":149213994737,"regressionConclusion":"success","priorArchiveVerification":{"run":48562227088,"archiveOnly":true,"negativeControlsRejected":461,"doubles":72,"floats":72,"exact":144,"cancellation":48,"hostFusedMultiplyAddVerified":true,"androidFusedMultiplyAddExecuted":false},"steps":[{"number":1,"name":"Set up job","conclusion":"success"},{"number":2,"name":"Run actions/checkout@11bd71901bbe5b1630ceea73d27597364c9af683","conclusion":"success"},{"number":3,"name":"Compile owned native host probe without installation","conclusion":"failure"},{"number":4,"name":"Verify owned integer remainder reference","conclusion":"skipped"},{"number":5,"name":"Observe truncation and nearest-even remainder distinction","conclusion":"skipped"},{"number":6,"name":"Retain bounded host aggregate","conclusion":"success"},{"number":12,"name":"Post Run actions/checkout@11bd71901bbe5b1630ceea73d27597364c9af683","conclusion":"success"},{"number":13,"name":"Complete job","conclusion":"success"}],"diagnostics":["qa/black-android-emulator/host_float_remainder/probe.c:22:25: error: ‘truncf’ redeclared as different kind of symbol","bits/mathcalls.h:305:1: note: previous declaration of ‘truncf’ with type ‘float(float)’","##[error]Process completed with exit code 1.","##[warning]No files were found with the provided path: [runner-temp]/black-host-float-remainder/aggregate.json. No artifacts will be uploaded."],"diagnosticPathsNormalized":true,"artifactCount":0,"stage":"compile","exitCode":1,"oracleSelfTestExecuted":false,"hostFloatRemainderExecuted":false,"hostFloatRemainderVerified":false,"androidFloatRemainderExecuted":false,"emulatorExecuted":false,"nativeArm64Verified":false,"physicalPhonePairVerified":false,"sharedGameplayVerified":false,"historicalRootCauseVerified":false,"rerunPerformed":false,"sourceBlobs":{"c":"d020e834df6bc585daa185ff853e200ad0c1509d","workflow":"fa83b1290f131f2a33e370e56dd700ee899fcab4"}};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact observed floating remainder compile failure archive");
 req(r.workflowConclusion==="failure"&&r.stage==="compile"&&r.exitCode===1&&r.artifactCount===0,"compile scope");
 const step=p=>r.steps.find(x=>x.name.startsWith(p))?.conclusion;
 req(step("Compile owned")==="failure"&&step("Verify owned")==="skipped"&&step("Observe truncation")==="skipped"&&step("Retain bounded")==="success","step conclusions");
 req(r.diagnostics.length===4&&r.diagnostics[0].includes("probe.c:22:25")&&r.diagnostics[0].includes("‘truncf’ redeclared as different kind of symbol")&&r.diagnostics[1].includes("previous declaration")&&r.diagnostics[1].includes("float(float)")&&r.diagnostics[2].includes("exit code 1")&&r.diagnostics[3].includes("No artifacts will be uploaded")&&r.diagnosticPathsNormalized===true,"compiler failure evidence");
 req(r.regressionConclusion==="success"&&r.priorArchiveVerification.negativeControlsRejected===461,"prior regression");
 for(const k of ["oracleSelfTestExecuted","hostFloatRemainderExecuted","hostFloatRemainderVerified","androidFloatRemainderExecuted","emulatorExecuted","nativeArm64Verified","physicalPhonePairVerified","sharedGameplayVerified","historicalRootCauseVerified","rerunPerformed"])req(r[k]===false,k);
}
verify(record);
const bytes=read("./host_float_remainder/probe.c");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.c,"source pin");
verifyWorkflowTreePin(".github/workflows/black-qa-emulator-host-float-remainder.yml",record.sourceBlobs.workflow);
let negatives=0;
function walk(v,path=[]){if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;}
walk(record);req(negatives===60,"negative count");
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,stage:record.stage,exitCode:record.exitCode,artifactCount:record.artifactCount,hostFloatRemainderExecuted:false,hostFloatRemainderVerified:false,androidFloatRemainderExecuted:false}));
