import {readFileSync} from "node:fs";
// Failed Batch135-D evidence only. Never promotes partial execution to acceptance.
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
function verify(record,baseline,map,source){
 const req=(x,m)=>{if(!x)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const a=record.aggregate,b=baseline.aggregate,o=record.oracleSelfTest,st=a.instrumentationStatus,app=a.application;
 req(record.run===47941368367&&record.job===147055445708&&record.sourceRevision==="caf958fb228431d1764a607ce4dd0b10baa27acf"&&a.run===String(record.run)&&a.sourceRevision===record.sourceRevision,"provenance");
 req(a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_x86_64_post_relink_detach_diagnostic"&&a.failureStage==="native_post_relink_detach_diagnostic_instrumentation"&&a.outcome==="native_post_relink_detach_diagnostic_oracle_failed","failed outcome");
 const removed=["postRelinkShaderDetachResourceRetirementVerified","translatedArm64PostRelinkShaderDetachVerified","nativeX86PostRelinkShaderDetachVerified"];
 const expected=Object.fromEntries(Object.entries(b).filter(([k,v])=>typeof v==="boolean"&&!removed.includes(k)));
 Object.assign(expected,{nativeEs3PbufferContextVerified:false,probeCompleted:false,nativeX86UniformDrivenOutputBehaviorVerified:false,uniformUpdateAndDisabledTargetPixelsVerified:false,postRelinkDetachDiagnosticResourceRetirementVerified:false,translatedArm64PostRelinkDetachDiagnosticVerified:false,nativeX86PostRelinkDetachDiagnosticVerified:false,batch135FirstAttemptAcceptanceRemainsFalse:true});
 const flags=Object.fromEntries(Object.entries(a).filter(([,v])=>typeof v==="boolean"));
 req(Object.keys(flags).length===Object.keys(expected).length&&Object.entries(expected).every(([k,v])=>flags[k]===v),"scope and no promotion");
 req(eq(a.guestIdentity,{abi:"x86_64",kernel:"x86_64",api:35,bootRuntimeMatches:true})&&a.accelerationUsable===true&&a.emulatorVersion==="37.3.10"&&a.emulatorProvisionExitCode===0&&a.ndkInventory.after.state==="present"&&a.ndkInventory.after.revisionMatches===true&&a.ndkInventory.after.compilerExecutable===true,"environment");
 req(a.packageIdentity.elfMachine===62&&a.packageIdentity.elfClassBits===64&&a.packageIdentity.elfType===3&&a.packageIdentity.nativeLibraryEntries===1&&a.packageIdentity.eglGles3DependenciesVerified===true&&a.packageIdentity.librarySha256==="0be58c1b2b6c170aefbe5eecc36bb58064c037492549e23a1b9325043f75677c"&&a.packageIdentity.apkSha256==="ac11e1fef832bcfa438a9826648a9d71878f9c3155743a93e8b57d6d77c4ec46"&&a.installExitCode===0&&a.packageAbiQueryExitCode===0,"package");
 req(a.instrumentationResultCode===0&&eq(st,{reportMarkerCategory:"single_candidate",completionCodeCategory:"canceled",checkpointSequenceValid:true,checkpointCount:26,lastCheckpoint:25,lastNativePhase:22,processCrashMarkerObserved:false,instrumentationFailedMarkerObserved:false,rawOutputRetained:false}),"canceled checkpoint");
 req(app.outcome==="incomplete"&&app.identityVerified===true&&app.libraryLoaded===true&&app.javaCallerRetained===true&&eq(app.native,{})&&eq(app.trace,[])&&app.lastCompletedPhase===22&&eq(app.nativeDiagnostic,{lastCompletedPhase:22,failedCheck:110}),"partial report");
 req(eq(app.outputQueries,b.application.outputQueries)&&Object.keys(app.outputQueries).length===46,"observed initial queries");
 req(o.oracleSelfTestPassed===true&&o.negativeControlsRejected===934&&o.queryCategoryCombinationsChecked===4096&&o.validControlCombinations===48&&o.fragmentExactWithValidControls===3&&o.enumerationNegativePrefixesChecked===42&&o.arrayLocationCombinationsChecked===256&&o.validArrayLocationCombinations===2&&o.batch135SourcePinned===true&&o.originalDetachFailureArchived===true&&o.compoundGateSplitByStageProgramAndFieldRequired===true&&o.allOriginalDetachPredicatesRetained===true&&o.oneSharedFragmentDetachFromCurrentBAfterUploadRequired===true&&o.bothLinkedExecutablesAndUniformArraysRetainedAfterDetachRequired===true&&o.exactAttachmentSetsAndLiveUnflaggedShadersRequired===true&&o.partialNotPromoted===true&&Object.entries(o).filter(([,v])=>typeof v==="boolean").every(([,v])=>v===true),"source oracle");
 req(eq(record.inventorySelfTest,{inventoryOraclePassed:true,noBundledRetry:true,incompletePackageRejected:true,missingPackageFailureStops:true,rawSdkOutputRetained:false,initialDataLayoutOraclePassed:true,missingOrAmbiguousDataRejected:true}),"inventory self test");
 req(eq(record.artifact,{id:16114463057,bytes:3016,zipSha256:"27b63ef6991ef51eb92dce5edf4b87bd73c779115062d11043e56cd0c14a9f15",metadataMatchesUploadLog:true,independentDownloadHashVerified:false}),"artifact");
 const gate=map.checks.find(x=>x.id===110);
 req(map.checks.length===121&&new Set(map.checks.map(x=>x.id)).size===121&&map.nativeFields.length===112&&gate.expression==="attached[1]==0","failed tail gate");
 req(eq(map.detachDiagnostic.sites.find(x=>x.id===110),{id:110,stage:"before-B-updated-draw",program:"B",field:"unused-buffer-slot"})&&map.detachDiagnostic.originalRun===47939736705&&map.detachDiagnostic.originalSite===96,"localization");
 const normalized=source.replace(/\s+/g,"");
 req(map.checks.every(c=>normalized.includes("require_check("+c.id+","+c.expression+")"))&&normalized.includes("glDetachShader(otherProgram,frag);")&&normalized.indexOf("glDetachShader(otherProgram,frag);")<normalized.indexOf("verify_detached_pair(&s,program,otherProgram,vert,frag,otherProgram);"),"source order");
 return {run:record.run,failedCheck:110,failedProgram:"B",failedField:"unused-buffer-slot",phase:22,checkpoints:26,sourceNegativeControls:934,completeNativeResult:false,runtimeAcceptance:false,arm64Acceptance:false,rootCauseEstablished:false};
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
const record=JSON.parse(load("./evidence/47941368367.json")),baseline=JSON.parse(load("./evidence/47939736705.json")),map=JSON.parse(load("./evidence/batch135-d-localization-sites.json")),source=load("./x86_app_post_relink_shader_detach_diagnostic/arm_texture_layers_probe.c");
console.log(JSON.stringify({...verify(record,baseline,map,source),negativeControlsRejected:negatives(record,baseline,map,source)},null,2));
