import { readFileSync } from "node:fs";
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
// Archive failed observation; never promote to acceptance.
function verify(record,map,prior,source){
 const req=(x,m)=>{if(!x)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const a=record.aggregate,p=a.application,t=a.instrumentationStatus;
 req(record.run===47999962107&&record.job===147252424219&&record.sourceRevision==="9bfbca17d255696b15ad61fb3e8c7ef16e5be711"&&a.sourceRevision===record.sourceRevision&&a.run===String(record.run),"provenance");
 req(a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_x86_64_stencil_depth_fail_draw"&&a.failureStage==="native_stencil_depth_fail_draw_instrumentation"&&a.outcome==="native_stencil_depth_fail_draw_oracle_failed","failed identity");
 const flags=Object.fromEntries(Object.entries(prior.aggregate).filter(([k,v])=>typeof v==="boolean").map(([k,v])=>[k.endsWith("AcceptanceUnchanged")?k:k.replaceAll("StencilSeparateOpDraw","StencilDepthFailDraw").replaceAll("stencilSeparateOpDraw","stencilDepthFailDraw"),v]));
 for(const k of ["nativeEs3PbufferContextVerified","stencilDepthFailDrawResourceRetirementVerified","probeCompleted","nativeX86UniformDrivenOutputBehaviorVerified","nativeX86StencilDepthFailDrawVerified","uniformUpdateAndDisabledTargetPixelsVerified","allSixQueriesObserved"])flags[k]=false;
 for(const k of ["uniformQueriesMatch","attributeQueriesMatch","fragmentQueriesMatchDeclaredAndAbsent","allSixQueriesNoError","activeUniformEnumerationMatches","activeAttributeEnumerationMatches","uniformArrayLocationsMatch"])flags[k]=null;
 flags.batch172StencilSeparateOpDrawAcceptanceUnchanged=true;
 req(Object.keys(a).filter(k=>typeof a[k]==="boolean").length===Object.values(flags).filter(v=>typeof v==="boolean").length,"flag shape");
 for(const [k,v] of Object.entries(flags))req(a[k]===v,"flag "+k);
 req(a.gameApkBuilt===false&&a.gameApkInstalled===false&&a.privateAssetsUsed===false&&a.nativeArm64Verified===false&&a.physicalPhonePairVerified===false&&a.sharedGameplayVerified===false&&a.batch121NegativeCountAcceptanceRemainsFalse===true,"scope");
 req(a.emulatorVersion==="37.3.10"&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic.runtimeBannerVersion==="37.3.10"&&a.guestIdentity.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest");
 req(a.packageIdentity.elfMachine===62&&a.packageIdentity.elfClassBits===64&&a.packageIdentity.elfType===3&&a.packageIdentity.nativeLibraryEntries===1&&a.packageIdentity.eglGles3DependenciesVerified===true&&a.installExitCode===0&&a.packageAbiQueryExitCode===0,"package");
 req(p.outcome==="incomplete"&&p.identityVerified===true&&p.libraryLoaded===true&&p.javaCallerRetained===true&&eq(p.native,{})&&eq(p.trace,[])&&p.lastCompletedPhase===9&&eq(p.nativeDiagnostic,{lastCompletedPhase:9,failedCheck:90}),"incomplete observation");
 req(eq(Object.keys(p.outputQueries),map.queryFields)&&map.queryFields.length===46&&Object.values(p.outputQueries).every(v=>v===0),"no observed interface queries");
 req(a.instrumentationResultCode===0&&a.checkpointReportConsistent===true&&eq(t,{reportMarkerCategory:"single_candidate",completionCodeCategory:"canceled",checkpointSequenceValid:true,checkpointCount:13,lastCheckpoint:12,lastNativePhase:9,processCrashMarkerObserved:false,instrumentationFailedMarkerObserved:false,rawOutputRetained:false}),"checkpoint");
 const gate="stencilDepthFailRb!=0&&glIsRenderbuffer(stencilDepthFailRb)&&(GLuint)get_int(GL_RENDERBUFFER_BINDING)==stencilDepthFailRb&&rw==SIDE&&rh==SIDE&&rf==GL_DEPTH24_STENCIL8&&rbits==8&&dbits==24&&attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER&&(GLuint)attachment_value(GL_STENCIL_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==stencilDepthFailRb&&attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE)==GL_RENDERBUFFER&&(GLuint)attachment_value(GL_DEPTH_ATTACHMENT,GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME)==stencilDepthFailRb";
 req(map.checks.length===96&&new Set(map.checks.map(c=>c.id)).size===96&&map.checks.find(c=>c.id===90)?.expression===gate,"failed composite gate");
 const normalized=source.replace(/\s+/g,"");for(const c of map.checks)req(normalized.includes("require_check("+c.id+","+c.expression+")"),"source gate "+c.id);
 req(normalized.includes("glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH24_STENCIL8,SIDE,SIDE)")&&normalized.includes("glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_STENCIL_ATTACHMENT,GL_RENDERBUFFER,stencilDepthFailRb)"),"packed source route");
 const oracle={...prior.oracleSelfTest,negativeControlsRejected:799};delete oracle.stencilSeparateOpFaceIsolationAndFixedCapturedPointerRequired;delete oracle.fullClearAndStencilSeparateOpRestorationRequired;oracle.stencilDepthFailPackedAttachmentAndFixedCapturedPointerRequired=true;oracle.fullClearAndStencilDepthFailRestorationRequired=true;
 req(Object.keys(record.oracleSelfTest).length===Object.keys(oracle).length&&Object.entries(oracle).every(([k,v])=>record.oracleSelfTest[k]===v),"source selftest");
 req(eq(record.inventorySelfTest,prior.inventorySelfTest),"inventory selftest");
 req(eq(record.artifact,{id:16141007580,bytes:3346,zipSha256:"8ecd237330948ba0e2635d3e4d0ec1807eb549dd329a17976d0d0debaa387b07",metadataMatchesUploadLog:true,independentDownloadHashVerified:false}),"artifact");
 return {run:record.run,failedCheck:90,lastCompletedPhase:9,checkpointCount:13,observedQueryFields:0,nativeFieldsObserved:0,sourceSelfTestNegatives:799,compositeSubconditionIdentified:false,packedAttachmentAcceptance:false,depthFailDrawAcceptance:false,arm64Acceptance:false};
}
function negatives(record,map,prior,source){
 let count=0;
 const mutate=(target,path,value)=>{const copy=JSON.parse(JSON.stringify(target==="record"?record:map));let o=copy;for(let i=0;i<path.length-1;i++)o=o[path[i]];o[path[path.length-1]]=value;let rejected=false;try{verify(target==="record"?copy:record,target==="map"?copy:map,prior,source);}catch{rejected=true;}if(!rejected)throw Error("accepted mutation "+path.join("."));count++;};
 for(const [k,v] of Object.entries(record.aggregate))if(typeof v==="boolean"||v===null&&["uniformQueriesMatch","attributeQueriesMatch","fragmentQueriesMatchDeclaredAndAbsent","allSixQueriesNoError","activeUniformEnumerationMatches","activeAttributeEnumerationMatches","uniformArrayLocationsMatch"].includes(k))mutate("record",["aggregate",k],!v);
 for(const k of Object.keys(record.aggregate.application.outputQueries))mutate("record",["aggregate","application","outputQueries",k],1);
 for(const k of ["outcome","failureStage","sourceRevision","run","instrumentationResultCode"])mutate("record",["aggregate",k],null);
 for(const k of ["outcome","lastCompletedPhase","identityVerified","libraryLoaded","javaCallerRetained","native","trace","nativeDiagnostic"])mutate("record",["aggregate","application",k],null);
 for(const [k,v] of Object.entries(record.aggregate.instrumentationStatus))mutate("record",["aggregate","instrumentationStatus",k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const key of ["oracleSelfTest","artifact","inventorySelfTest"])for(const [k,v] of Object.entries(record[key]))mutate("record",[key,k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(let i=0;i<map.checks.length;i++)mutate("map",["checks",i,"expression"],"0");
 for(const k of ["run","job","sourceRevision"])mutate("record",[k],null);
 return count;
}
const record=JSON.parse(load("./evidence/47999962107.json")),map=JSON.parse(load("./evidence/batch173-diagnostic-sites.json")),prior=JSON.parse(load("./evidence/47998376480.json")),source=load("./x86_app_stencil_depth_fail_draw/arm_texture_layers_probe.c");
console.log(JSON.stringify({...verify(record,map,prior,source),negativeControlsRejected:negatives(record,map,prior,source)},null,2));
