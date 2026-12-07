import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
// Archive the source-only failure exactly; this does not run the emulator or promote Batch139.
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
function verify(record,python,source,baseline,map,blob){
 const req=(condition,label)=>{if(!condition)throw Error(label)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const expected={"schema":1,"run":47948095651,"job":147078742617,"sourceRevision":"48169c8de4e84f18ec79c39cdef7a7a6506c0893","workflowConclusion":"failure","regressionRun":47948095469,"regressionJob":147078741256,"regressionConclusion":"success","steps":[{"number":3,"name":"Validate bounded attachment query and retained pixel oracle","conclusion":"failure"},{"number":4,"name":"Verify maxCount one, NULL count, full exact set and retained A-B-A draws","conclusion":"skipped"},{"number":5,"name":"Retain only bounded aggregate","conclusion":"success"}],"traceback":["Traceback (most recent call last):","  File \"/home/runner/work/BO/BO/qa/black-android-emulator/x86_app_attachment_query_capacity/arm_texture_layers_probe.py\", line 640, in <module>","    self_test()","  File \"/home/runner/work/BO/BO/qa/black-android-emulator/x86_app_attachment_query_capacity/arm_texture_layers_probe.py\", line 290, in self_test","    assert expected_source.count(old)==1","           ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^","AssertionError","##[error]Process completed with exit code 1."],"artifactCount":0,"sourceSelfTestPassed":false,"emulatorStepStarted":false,"syntheticApkBuilt":false,"syntheticApkInstalled":false,"applicationResultObserved":false,"runtimeAcceptance":false,"nativeArm64Verified":false,"physicalPhonePairVerified":false,"sharedGameplayVerified":false,"privateAssetsUsed":false,"failedPythonBlob":"0e2f6f2795d0b4489d7fbb6cda586f9b9812c85a","unchangedProbeCBlob":"884f1a9f1ea367d8c8052555a8f923e80a72b176","baselineCBlob":"7753f9abb08b3c7ae5935a6065d680d16586a4af","failedReplay":{"replacementIndex":7,"oldAnchorCount":0,"oldAndNewIdentical":true},"repair":{"oldJniSymbol":"Java_org_blacklab_x86uniformprogramisolation_ArmTextureLayersProbe_observe","newJniSymbol":"Java_org_blacklab_x86attachmentcapacity_ArmTextureLayersProbe_observe","onlyPythonReplacementPairChanged":true,"sourceReplayExact":true,"acceptancePredicatesChanged":false}};
 req(eq(record,expected),"immutable failed attempt");
 const oldSym=record.repair.oldJniSymbol,newSym=record.repair.newJniSymbol;
 const oldPair=JSON.stringify([newSym,newSym]),newPair=JSON.stringify([oldSym,newSym]);
 req(python.split(newPair).length===2&&!python.includes(oldPair),"corrected JNI replay pair");
 const failed=python.replace(newPair,oldPair);
 req(blob(failed)===record.failedPythonBlob&&blob(source)===record.unchangedProbeCBlob&&blob(baseline)===record.baselineCBlob,"exact prior blobs");
 const pairs=s=>{const l=s.split("\n").find(x=>x.trim().startsWith("replacements=["));return JSON.parse(l.slice(l.indexOf("[")));};
 const reconstruct=s=>{let value=baseline;for(const [index,[old,nu]] of pairs(s).entries()){const count=value.split(old).length-1;if(count!==1)return {index,count,identical:old===nu};value=value.replace(old,nu);}return {source:value};};
 req(eq(reconstruct(failed),{index:7,count:0,identical:true}),"failed original replay");
 req(reconstruct(python).source===source,"fixed full source replay");
 req(pairs(python).length===8&&pairs(python).every(([a,b])=>a!==b),"eight effective exact transforms");
 req(map.nativeFields.length===78&&map.checks.length===86&&new Set(map.checks.map(x=>x.id)).size===86,"unchanged native oracle");
 const normalized=source.replace(/\s+/g,"");
 req(map.checks.every(x=>normalized.includes("require_check("+x.id+","+x.expression+")")),"all native gates retained");
 const cap=map.attachmentCapacity;
 req(cap.truncatedMaxCount===1&&cap.optionalNullCount===true&&cap.truncatedReturnedCount===1&&cap.fullMaxCount===2&&cap.fullExactOriginalSet===true&&cap.guardChecks===12&&cap.noRebindBeforeDraw===true&&cap.noAdditionalUploadOrRelink===true,"capacity boundary");
 const line=python.split("\n").find(x=>x.trim().startsWith('for old,new in [["GL_ACTIVE_UNIFORMS'));
 const mutants=JSON.parse(line.slice(line.indexOf("[["),line.lastIndexOf("]]")+2));
 req(mutants.length===39&&mutants.every(([a,b])=>source.includes(a)&&a!==b),"effective source mutations");
 return {run:record.run,sourceSelfTestPassed:false,emulatorStarted:false,artifactCount:0,failedReplayIndex:7,exactCorrectedReplay:true,allNativeGatesUnchanged:true,sourceMutationTargets:39,runtimeAcceptance:false,arm64Acceptance:false};
}
function negatives(record,python,source,baseline,map,blob){
 let count=0;
 const visit=(path,value)=>{if(value!==null&&typeof value==="object"){for(const [k,v] of Object.entries(value))visit([...path,k],v);return;}const clone=JSON.parse(JSON.stringify(record));let obj=clone;for(const key of path.slice(0,-1))obj=obj[key];obj[path.at(-1)]=typeof value==="boolean"?!value:typeof value==="number"?value+1:"changed";let rejected=false;try{verify(clone,python,source,baseline,map,blob);}catch{rejected=true;}if(!rejected)throw Error("accepted record mutation "+path.join("."));count++;};
 visit([],record);
 for(const [p,c,b,m] of [[python.replace(JSON.stringify([record.repair.oldJniSymbol,record.repair.newJniSymbol]),JSON.stringify([record.repair.newJniSymbol,record.repair.newJniSymbol])),source,baseline,map],[python,source+"\n",baseline,map],[python,source,baseline+"\n",map],[python,source,baseline,{...map,attachmentCapacity:{...map.attachmentCapacity,guardChecks:0}}]]){let rejected=false;try{verify(record,p,c,b,m,blob);}catch{rejected=true;}if(!rejected)throw Error("accepted source/map mutation");count++;}
 return count;
}
const blob=s=>createHash("sha1").update("blob "+Buffer.byteLength(s,"utf8")+"\0").update(s).digest("hex");
const record=JSON.parse(load("./evidence/47948095651.json")),python=load("./x86_app_attachment_query_capacity/arm_texture_layers_probe.py"),source=load("./x86_app_attachment_query_capacity/arm_texture_layers_probe.c"),baseline=load("./x86_app_uniform_program_isolation/arm_texture_layers_probe.c"),map=JSON.parse(load("./x86_app_attachment_query_capacity/diagnostic_sites.json"));
console.log(JSON.stringify({...verify(record,python,source,baseline,map,blob),negativeControlsRejected:negatives(record,python,source,baseline,map,blob)},null,2));
