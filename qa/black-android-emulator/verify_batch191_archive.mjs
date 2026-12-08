import { readFileSync } from "node:fs";
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
// Failed archived observation only; not fresh execution or independent authenticity.
function verify(record,map,prior,source,pinnedMap){
 const req=(x,m)=>{if(!x)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const a=record.aggregate,p=a.application,t=a.instrumentationStatus;
 req(record.run===48036923597&&record.job===147375946723&&record.sourceRevision==="6f3fa5320faf2ce05a403195b9a2cae82b8de3b5"&&a.sourceRevision===record.sourceRevision&&a.run===String(record.run),"provenance");
 req(a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_x86_64_line_vertex_id_draw"&&a.failureStage==="native_line_vertex_id_draw_instrumentation"&&a.outcome==="native_line_vertex_id_draw_oracle_failed","failed identity");
 const rename=k=>k.replaceAll("PointCoord","LineVertexId").replaceAll("pointCoord","lineVertexId");
 const flags=Object.fromEntries(Object.entries(prior.aggregate).filter(([k,v])=>typeof v==="boolean").map(([k,v])=>[k.endsWith("AcceptanceUnchanged")||k.endsWith("AcceptanceRemainsFalse")?k:rename(k),v]));
 for(const k of ["nativeEs3PbufferContextVerified","lineVertexIdDrawResourceRetirementVerified","probeCompleted","nativeX86UniformDrivenOutputBehaviorVerified","nativeX86LineVertexIdDrawVerified","uniformUpdateAndDisabledTargetPixelsVerified"])flags[k]=false;
 flags.batch190aPointCoordDrawAcceptanceUnchanged=true;
 req(Object.keys(a).filter(k=>typeof a[k]==="boolean").length===Object.keys(flags).length,"flag shape");for(const [k,v] of Object.entries(flags))req(a[k]===v,"scope "+k);
 req(a.gameApkBuilt===false&&a.gameApkInstalled===false&&a.privateAssetsUsed===false&&a.nativeArm64Verified===false&&a.physicalPhonePairVerified===false&&a.sharedGameplayVerified===false&&a.batch121NegativeCountAcceptanceRemainsFalse===true&&a.batch173StencilDepthFailDrawAcceptanceRemainsFalse===true&&a.batch187FrontFacingDrawAcceptanceRemainsFalse===true&&a.batch190FirstAttemptAcceptanceRemainsFalse===true,"explicit scope");
 req(a.emulatorVersion==="37.3.10"&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic.runtimeBannerVersion==="37.3.10"&&a.libpulseRepair.verified===true&&a.guestIdentity.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest");
 req(a.packageIdentity.elfMachine===62&&a.packageIdentity.elfClassBits===64&&a.packageIdentity.elfType===3&&a.packageIdentity.nativeLibraryEntries===1&&a.packageIdentity.eglGles3DependenciesVerified===true&&a.installExitCode===0&&a.packageAbiQueryExitCode===0&&/^[0-9a-f]{64}$/.test(a.packageIdentity.apkSha256)&&/^[0-9a-f]{64}$/.test(a.packageIdentity.librarySha256),"package");
 req(a.ndkInventory.after.state==="present"&&a.ndkInventory.after.revisionMatches===true&&a.ndkInventory.after.compilerExecutable===true&&a.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout==="official_empty_data_marker"&&a.publicSdkInventory.previousBundledInstallRepeated===false,"SDK");
 req(p.outcome==="incomplete"&&p.identityVerified===true&&p.libraryLoaded===true&&p.javaCallerRetained===true&&eq(p.native,{})&&eq(p.trace,[])&&p.lastCompletedPhase===19&&eq(p.nativeDiagnostic,{lastCompletedPhase:19,failedCheck:31}),"incomplete observation");
 req(eq(Object.keys(p.outputQueries),map.queryFields)&&map.queryFields.length===46&&eq(p.outputQueries,prior.aggregate.application.outputQueries),"observed queries");
 req(a.instrumentationResultCode===0&&a.checkpointReportConsistent===true&&eq(t,{reportMarkerCategory:"single_candidate",completionCodeCategory:"canceled",checkpointSequenceValid:true,checkpointCount:23,lastCheckpoint:22,lastNativePhase:19,processCrashMarkerObserved:false,instrumentationFailedMarkerObserved:false,rawOutputRetained:false}),"checkpoint");
 req(map.checks.length===104&&new Set(map.checks.map(c=>c.id)).size===104&&map.checks.find(c=>c.id===31)?.expression==="pixels[i]==expected"&&map.baselineBatch126CBlob==="7753f9abb08b3c7ae5935a6065d680d16586a4af","failed gate");
 const normalized=source.replace(/\s+/g,"");for(const c of map.checks)req(normalized.includes("require_check("+c.id+","+c.expression+")"),"source gate "+c.id);
 const order=["mark(&s,19);","draw_case(&s,fb,targets,vao,otherProgram,vbo,(GLuint)otherPosition,2);","s.v[F_READ_2_HASH]=read_target(&s,0,otherColor,F_READ_2_MATCHES);","s.v[F_READ_3_HASH]=read_target(&s,1,guard,F_READ_3_MATCHES);","mark(&s,20);"];let cursor=-1;for(const token of order){let i=normalized.indexOf(token,cursor+1);req(i>cursor,"phase localization");cursor=i;}
 req(normalized.includes("glDrawArrays(tested?GL_LINES:GL_TRIANGLES,tested?2:0,tested?4:6)")&&normalized.includes("glGetFloatv(GL_ALIASED_LINE_WIDTH_RANGE,lineRange)")&&normalized.includes("glGetFloatv(GL_LINE_WIDTH,&lineWidth)")&&normalized.includes("lineWidth==1.0f")&&normalized.includes("gl_VertexID<2")&&normalized.includes("gl_VertexID==2")&&normalized.includes("gl_VertexID==3")&&!normalized.includes("glEnable(GL_CULL_FACE)"),"source route");
 req(eq(map,pinnedMap)&&map.hashes[2]===1881022661&&map.lineVertexIdDraw.changedHash===1881022661,"planned map only");
 const oracle={...prior.oracleSelfTest,negativeControlsRejected:833};delete oracle.pointCoordSizeAndFixedCapturedPointerRequired;delete oracle.fullClearAndPointCoordRestorationRequired;oracle.lineVertexIdNonzeroFirstAndUnitWidthRequired=true;oracle.fullClearAndLineVertexIdRestorationRequired=true;
 req(Object.keys(record.oracleSelfTest).length===Object.keys(oracle).length&&Object.entries(oracle).every(([k,v])=>record.oracleSelfTest[k]===v),"self test");
 req(eq(record.inventorySelfTest,prior.inventorySelfTest),"inventory");req(eq(record.artifact,{id:16155799487,bytes:3538,zipSha256:"59a634052b13b33e214790c15b61c56ad264e847cd5afec9b6f7b692f30512e1",metadataMatchesUploadLog:true,independentDownloadHashVerified:false}),"artifact");
 return {run:record.run,failedCheck:31,lastCompletedPhase:19,checkpointCount:23,observedQueryFields:46,nativeFieldsObserved:0,sourceSelfTestNegatives:833,plannedHashNotObserved:1881022661,failedReadAttachmentIdentified:false,failedPixelIdentified:false,rootCauseEstablished:false,lineVertexIdAcceptance:false,arm64Acceptance:false};
}
function negatives(record,map,prior,source,pinnedMap){
 let count=0;const mutate=(target,path,value)=>{const copy=JSON.parse(JSON.stringify(target==="record"?record:map));let o=copy;for(let i=0;i<path.length-1;i++)o=o[path[i]];o[path[path.length-1]]=value;let rejected=false;try{verify(target==="record"?copy:record,target==="map"?copy:map,prior,source,pinnedMap);}catch{rejected=true;}if(!rejected)throw Error("accepted mutation "+path.join("."));count++;};
 for(const [k,v] of Object.entries(record.aggregate))if(typeof v==="boolean")mutate("record",["aggregate",k],!v);
 for(const [k,v] of Object.entries(record.aggregate.application.outputQueries))mutate("record",["aggregate","application","outputQueries",k],v+1);
 for(const k of ["outcome","failureStage","sourceRevision","run","instrumentationResultCode"])mutate("record",["aggregate",k],null);
 for(const k of ["outcome","lastCompletedPhase","identityVerified","libraryLoaded","javaCallerRetained","native","trace","nativeDiagnostic"])mutate("record",["aggregate","application",k],null);
 for(const [k,v] of Object.entries(record.aggregate.instrumentationStatus))mutate("record",["aggregate","instrumentationStatus",k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const key of ["oracleSelfTest","artifact","inventorySelfTest"])for(const [k,v] of Object.entries(record[key]))mutate("record",[key,k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(let i=0;i<map.checks.length;i++)mutate("map",["checks",i,"expression"],"0");
 for(const [k,v] of Object.entries(map.lineVertexIdDraw))mutate("map",["lineVertexIdDraw",k],Array.isArray(v)?[]:typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const k of ["run","job","sourceRevision"])mutate("record",[k],null);
 return count;
}

const record=JSON.parse(load("./evidence/48036923597.json")),map=JSON.parse(load("./evidence/batch191-diagnostic-sites.json")),prior=JSON.parse(load("./evidence/48035016433.json")),source=load("./x86_app_line_vertex_id_draw/arm_texture_layers_probe.c"),pinnedMap=JSON.parse(load("./x86_app_line_vertex_id_draw/diagnostic_sites.json"));
console.log(JSON.stringify({...verify(record,map,prior,source,pinnedMap),negativeControlsRejected:negatives(record,map,prior,source,pinnedMap)},null,2));
