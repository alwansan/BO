import {readFileSync} from "node:fs";
// Failed Batch135 evidence only. Never promotes partial execution to acceptance.
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
function verify(record,baseline,map,source){
 const req=(x,m)=>{if(!x)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const a=record.aggregate,b=baseline.aggregate,o=record.oracleSelfTest,st=a.instrumentationStatus,app=a.application;
 req(record.run===47939736705&&record.job===147049788686&&record.sourceRevision==="5964f31369b4d136763864c22289453b03da21e3"&&a.run===String(record.run)&&a.sourceRevision===record.sourceRevision,"provenance");
 req(a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_x86_64_post_relink_shader_detach"&&a.failureStage==="native_post_relink_shader_detach_instrumentation"&&a.outcome==="native_post_relink_shader_detach_oracle_failed","failed outcome");
 const removed=["inactiveShaderRelinkResourceRetirementVerified","translatedArm64InactiveShaderRelinkVerified","nativeX86InactiveShaderRelinkVerified"];
 const expected=Object.fromEntries(Object.entries(b).filter(([k,v])=>typeof v==="boolean"&&!removed.includes(k)));
 Object.assign(expected,{nativeEs3PbufferContextVerified:false,probeCompleted:false,nativeX86UniformDrivenOutputBehaviorVerified:false,uniformUpdateAndDisabledTargetPixelsVerified:false,postRelinkShaderDetachResourceRetirementVerified:false,translatedArm64PostRelinkShaderDetachVerified:false,nativeX86PostRelinkShaderDetachVerified:false,batch134InactiveShaderRelinkAcceptanceUnchanged:true});
 const flags=Object.fromEntries(Object.entries(a).filter(([,v])=>typeof v==="boolean"));
 req(Object.keys(flags).length===Object.keys(expected).length&&Object.entries(expected).every(([k,v])=>flags[k]===v),"scope and no promotion");
 req(eq(a.guestIdentity,{abi:"x86_64",kernel:"x86_64",api:35,bootRuntimeMatches:true})&&a.accelerationUsable===true&&a.emulatorVersion==="37.3.10"&&a.emulatorProvisionExitCode===0&&a.ndkInventory.after.state==="present"&&a.ndkInventory.after.revisionMatches===true&&a.ndkInventory.after.compilerExecutable===true,"environment");
 req(a.packageIdentity.elfMachine===62&&a.packageIdentity.elfClassBits===64&&a.packageIdentity.elfType===3&&a.packageIdentity.nativeLibraryEntries===1&&a.packageIdentity.eglGles3DependenciesVerified===true&&a.packageIdentity.librarySha256==="910f7b23d590502452587b0d2cb57b57bd40ae5a081fe24c439645d09148d336"&&a.packageIdentity.apkSha256==="65d976616b1bbc118d321ec6a3c67110c6128680cf9047e1b541fde5ef7db7ae"&&a.installExitCode===0&&a.packageAbiQueryExitCode===0,"package");
 req(a.instrumentationResultCode===0&&eq(st,{reportMarkerCategory:"single_candidate",completionCodeCategory:"canceled",checkpointSequenceValid:true,checkpointCount:26,lastCheckpoint:25,lastNativePhase:22,processCrashMarkerObserved:false,instrumentationFailedMarkerObserved:false,rawOutputRetained:false}),"canceled checkpoint");
 req(app.outcome==="incomplete"&&app.identityVerified===true&&app.libraryLoaded===true&&app.javaCallerRetained===true&&eq(app.native,{})&&eq(app.trace,[])&&app.lastCompletedPhase===22&&eq(app.nativeDiagnostic,{lastCompletedPhase:22,failedCheck:96}),"partial report");
 req(eq(app.outputQueries,b.application.outputQueries)&&Object.keys(app.outputQueries).length===46,"observed initial queries");
 req(o.oracleSelfTestPassed===true&&o.negativeControlsRejected===845&&o.queryCategoryCombinationsChecked===4096&&o.validControlCombinations===48&&o.fragmentExactWithValidControls===3&&o.enumerationNegativePrefixesChecked===42&&o.arrayLocationCombinationsChecked===256&&o.validArrayLocationCombinations===2&&o.batch134SourcePinned===true&&o.oneSharedFragmentDetachFromCurrentBAfterUploadRequired===true&&o.bothLinkedExecutablesAndUniformArraysRetainedAfterDetachRequired===true&&o.exactAttachmentSetsAndLiveUnflaggedShadersRequired===true&&o.partialNotPromoted===true&&Object.entries(o).filter(([,v])=>typeof v==="boolean").every(([,v])=>v===true),"source oracle");
 req(eq(record.inventorySelfTest,{inventoryOraclePassed:true,noBundledRetry:true,incompletePackageRejected:true,missingPackageFailureStops:true,rawSdkOutputRetained:false,initialDataLayoutOraclePassed:true,missingOrAmbiguousDataRejected:true}),"inventory self test");
 req(eq(record.artifact,{id:16112348610,bytes:3005,zipSha256:"9dce75e7f738339872a486fdbb72875de3b599b66a81218eac711eff9120851f",metadataMatchesUploadLog:true,independentDownloadHashVerified:false}),"artifact");
 const gate=map.checks.find(x=>x.id===96);
 req(map.checks.length===99&&new Set(map.checks.map(x=>x.id)).size===99&&map.nativeFields.length===112&&gate.expression==="linked==GL_TRUE&&flag==GL_FALSE&&vert!=frag&&attachedCount==2-j&&count==2-j&&(j==0?((attached[0]==vert&&attached[1]==frag)||(attached[0]==frag&&attached[1]==vert)):(attached[0]==vert&&attached[1]==0))","original compound gate");
 const normalized=source.replace(/\s+/g,"");
 req(map.checks.every(c=>normalized.includes("require_check("+c.id+","+c.expression+")"))&&normalized.includes("glDetachShader(otherProgram,frag);")&&normalized.indexOf("glDetachShader(otherProgram,frag);")<normalized.indexOf("verify_detached_pair(&s,program,otherProgram,vert,frag,otherProgram);"),"source order");
 return {run:record.run,failedCheck:96,phase:22,checkpoints:26,sourceNegativeControls:845,completeNativeResult:false,runtimeAcceptance:false,arm64Acceptance:false,rootCauseEstablished:false};
}
function negatives(record,baseline,map,source){
 let count=0;
 const mutate=(path,value)=>{const c=JSON.parse(JSON.stringify(record));let o=c;for(const k of path.slice(0,-1))o=o[k];o[path.at(-1)]=value;let rejected=false;try{verify(c,baseline,map,source);}catch{rejected=true;}if(!rejected)throw Error("accepted mutation "+path.join("."));count++;};
 for(const [k,v] of Object.entries(record.aggregate))if(typeof v==="boolean")mutate(["aggregate",k],!v);
 for(const [k,v] of Object.entries(record.aggregate.application.outputQueries))mutate(["aggregate","application","outputQueries",k],v+1);
 for(const [k,v] of Object.entries(record.aggregate.instrumentationStatus))mutate(["aggregate","instrumentationStatus",k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const [k,v] of Object.entries(record.oracleSelfTest))if(typeof v==="boolean"||typeof v==="number")mutate(["oracleSelfTest",k],typeof v==="boolean"?!v:v+1);
 for(const [k,v] of Object.entries(record.artifact))mutate(["artifact",k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const k of ["run","job","sourceRevision"])mutate([k],null);
 for(const [path,value] of [[["aggregate","application","native"],{machine:62}],[["aggregate","application","trace"],[1]],[["aggregate","application","nativeDiagnostic"],null],[["aggregate","application","nativeDiagnostic","failedCheck"],95],[["aggregate","application","nativeDiagnostic","lastCompletedPhase"],23],[["aggregate","application","lastCompletedPhase"],29],[["aggregate","application","outcome"],"pass"],[["aggregate","instrumentationResultCode"],-1],[["aggregate","outcome"],"pass"],[["aggregate","failureStage"],"wrong"]])mutate(path,value);
 return count;
}
const record=JSON.parse(load("./evidence/47939736705.json")),baseline=JSON.parse(load("./evidence/47937948982.json")),map=JSON.parse(load("./evidence/batch135-failed-diagnostic-sites.json")),source=load("./x86_app_post_relink_shader_detach/arm_texture_layers_probe.c");
console.log(JSON.stringify({...verify(record,baseline,map,source),negativeControlsRejected:negatives(record,baseline,map,source)},null,2));
