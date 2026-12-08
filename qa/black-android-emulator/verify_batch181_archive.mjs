import { readFileSync } from "node:fs";
// Offline archive consistency only, not fresh execution or independent authenticity.
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
function verify(record,map,source,prior,priorMap,pinnedMap){
 const req=(p,m)=>{if(!p)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const a=record.aggregate,n=a.application.native,q=a.application.outputQueries,m=map.discardDepthPreservationDraw;
 const rename=k=>k.replaceAll("PolygonOffsetDepth","DiscardDepthPreservation").replaceAll("polygonOffsetDepth","discardDepthPreservation").replaceAll("discardDepthPreservationSetCalls","discardDepthPreservationPrepassDraws").replaceAll("discardDepthPreservationParametersVerified","discardDepthPreservationPrepassVertices").replaceAll("discardDepthPreservationStateChecks","discardDepthPreservationPrepassStateChecks");
 req(record.run===48013973001&&record.job===147298419647&&record.sourceRevision==="66f1c278b4402f6c55efbc6562b459e32046e2e1"&&a.sourceRevision===record.sourceRevision&&a.run===String(record.run),"provenance");
 req(a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_x86_64_discard_depth_preservation_draw"&&a.outcome==="x86_64_app_discard_depth_preservation_draw_and_uniform_pixels_native_guest_verified","identity");
 const flags=Object.fromEntries(Object.entries(prior.aggregate).filter(([k,v])=>typeof v==="boolean").map(([k,v])=>[k.endsWith("AcceptanceUnchanged")||k.endsWith("AcceptanceRemainsFalse")?k:rename(k),v]));
 flags.batch180PolygonOffsetDepthDrawAcceptanceUnchanged=true;
 req(Object.keys(a).filter(k=>typeof a[k]==="boolean").length===Object.keys(flags).length,"scope shape");
 for(const [k,v] of Object.entries(flags))req(a[k]===v,"scope "+k);
 req(a.batch173StencilDepthFailDrawAcceptanceRemainsFalse===true&&a.batch121NegativeCountAcceptanceRemainsFalse===true&&a.nativeArm64Verified===false&&a.physicalPhonePairVerified===false&&a.sharedGameplayVerified===false&&a.privateAssetsUsed===false,"explicit scope");
 req(a.emulatorVersion==="37.3.10"&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic.runtimeBannerVersion==="37.3.10"&&a.libpulseRepair.verified===true&&a.guestIdentity.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest");
 req(a.packageIdentity.elfMachine===62&&a.packageIdentity.elfClassBits===64&&a.packageIdentity.elfType===3&&a.packageIdentity.nativeLibraryEntries===1&&a.packageIdentity.eglGles3DependenciesVerified===true&&/^[0-9a-f]{64}$/.test(a.packageIdentity.librarySha256)&&/^[0-9a-f]{64}$/.test(a.packageIdentity.apkSha256),"package");
 req(a.installExitCode===0&&a.packageAbiQueryExitCode===0&&a.ndkInventory.after.state==="present"&&a.ndkInventory.after.revisionMatches===true&&a.ndkInventory.after.compilerExecutable===true&&a.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout==="official_empty_data_marker"&&a.publicSdkInventory.previousBundledInstallRepeated===false,"SDK");
 req(a.application.outcome==="pass"&&a.application.identityVerified===true&&a.application.libraryLoaded===true&&a.application.javaCallerRetained===true&&a.application.nativeDiagnostic===null&&a.application.lastCompletedPhase===29&&eq(a.application.trace,Array.from({length:29},(_,i)=>i+1)),"application");
 const st=a.instrumentationStatus;req(a.instrumentationResultCode===-1&&st.reportMarkerCategory==="single_candidate"&&st.completionCodeCategory==="success"&&st.checkpointSequenceValid===true&&st.checkpointCount===33&&st.lastCheckpoint===32&&st.lastNativePhase===29&&st.processCrashMarkerObserved===false&&st.instrumentationFailedMarkerObserved===false&&st.rawOutputRetained===false,"checkpoints");
 const vertices=[-1,-1,1.125,-1,-1,1.125,-1,1.125,1.125,1.125,1.125,-1],rect=[1,2,5,3];
 const points=Array.from({length:6},(_,i)=>vertices.slice(i*2,i*2+2)),tri=[points.slice(0,3),points.slice(3)];
 const cross=(a,b,c)=>(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
 const contains=(t,p)=>{let e=t.map((q,i)=>cross(q,t[(i+1)%3],p));return e.every(x=>x>0)||e.every(x=>x<0);};
 req(cross(...tri[0])>0&&cross(...tri[1])<0,"winding");
 const prepassDepth=(0+.25)/2,readDepth=(0+1)/2;
 const cells=Array.from({length:64},(_,i)=>{const x=i%8,y=Math.floor(i/8),p=[(x+.5)/4-1,(y+.5)/4-1],front=contains(tri[0],p),back=contains(tri[1],p);req(front!==back,"geometry");return{front,back,discard:prepassDepth<.375&&(x+.5<3||y+.5>=4),finalDiscard:readDepth<.375&&(x+.5<3||y+.5>=4),seed:x>=1&&x<6&&y>=2&&y<5?.75:.25};});
 const count=v=>v.filter(Boolean).length,accepted=cells.map(c=>!c.finalDiscard&&readDepth<(c.discard?c.seed:prepassDepth)),ignored=cells.map(c=>readDepth<prepassDepth),skipped=cells.map(c=>readDepth<c.seed),inverted=cells.map(c=>readDepth<(c.discard?prepassDepth:c.seed));
 const covered=count(accepted),front=count(cells.map((c,i)=>c.front&&accepted[i])),back=count(cells.map((c,i)=>c.back&&accepted[i])),discarded=count(cells.map(c=>c.discard));
 const widths=Array.from({length:8},(_,i)=>count(accepted.slice(i*8,i*8+8)));
 req(discarded===44&&count(cells.map(c=>c.finalDiscard))===0&&covered===9&&front===7&&back===2&&eq(widths,[0,0,2,2,5,0,0,0])&&count(ignored)===0&&count(skipped)===15&&count(inverted)===6,"depth oracle");
 const fnv=bytes=>{let h=2166136261;for(const x of bytes)h=Math.imul(h^x,16777619)>>>0;return h;};
 const A=[32,96,160,224],B=[112,48,176,208],guard=[8,40,72,104],dest=[16,64,128,240],colors=[A,B,A].flatMap(x=>[x,guard]),hashOf=mask=>fnv(mask.flatMap(p=>p?B:dest));
 const hashes=colors.map((c,i)=>fnv(Array.from({length:64},(_,p)=>i===2&&!accepted[p]?dest:c).flat()));
 req(hashes[2]===3448038597&&hashOf(ignored)===4057878981&&hashOf(skipped)===829953733&&hashOf(inverted)===1439794117&&eq(map.hashes,hashes)&&eq(map.expectedColors,colors)&&eq(map.readAttachmentSequence,[0,1,0,1,0,1]),"pixel oracle");
 const expected=Object.fromEntries(Object.entries(prior.aggregate.application.native).map(([k,v])=>[rename(k),v]));
 Object.assign(expected,{read2Hash:hashes[2],discardDepthPreservationPrepassVertices:6});
 req(Object.keys(n).length===96&&Object.keys(expected).length===96&&map.nativeFields.length===96&&new Set(map.nativeFields).size===96&&map.expectedNativeValues.length===96,"native shape");
 map.nativeFields.forEach((k,i)=>req(Object.hasOwn(expected,k)&&n[k]===expected[k]&&map.expectedNativeValues[i]===expected[k],"native "+k));
 req(eq(map.queryFields,priorMap.queryFields)&&Object.keys(q).length===46,"query shape");
 for(const k of map.queryFields)req(q[k]===prior.aggregate.application.outputQueries[k],"query "+k);
 req(map.checks.length===104&&new Set(map.checks.map(c=>c.id)).size===104&&map.baselineBatch126CBlob==="7753f9abb08b3c7ae5935a6065d680d16586a4af","gate shape");
 const compact=source.replace(/\s+/g,"");for(const c of map.checks)req(compact.includes("require_check("+c.id+","+c.expression+")"),"source gate "+c.id);
 for(const id of [90,97,98,99,100,101,102,103,104,94,95]){const p=priorMap.checks.find(c=>c.id===id);req(map.checks.find(c=>c.id===id).expression===rename(p.expression),"retained attachment gate "+id);}
 req(eq(m.explicitAttachmentPoints,["GL_DEPTH_ATTACHMENT","GL_STENCIL_ATTACHMENT"])&&m.stencilFormat==="GL_DEPTH24_STENCIL8"&&m.depthBits===24&&m.stencilBits===8&&eq(m.seedRectangle,rect)&&eq(m.depthSeedValues,[.25,.75])&&eq(m.readDepthRange,[0,1])&&eq(m.rangeRestored,[0,1])&&m.vertexClipZExpression==="0.0"&&m.vertexClipW===1&&m.shaderDepthOverride===false&&m.depthFunction==="GL_LESS"&&eq(m.stencilEnabled,[false,false,false])&&m.stencilComparisonUsed===false&&eq(m.depthWriteMaskDuringPrimaryDraws,[true,false,true])&&eq(m.polygonOffsetEnabled,[false,false,false]),"depth map");
 req(eq(m.initialVertices,vertices)&&eq(m.coveredRowWidths,widths)&&m.coveredPixels===covered&&m.clearedPixels===64-covered&&m.frontCoveredPixels===front&&m.backCoveredPixels===back&&m.changedHash===hashes[2]&&m.drawCalls===4&&m.totalRequestedVertices===24&&m.prepassDraws===1&&m.prepassVertices===6&&m.prepassStateChecks===1&&eq(m.prepassDepthRange,[0,.25])&&m.prepassWindowDepth===prepassDepth&&m.readWindowDepth===readDepth&&m.prepassDepthFunction==="GL_ALWAYS"&&m.prepassDepthWriteMask===true&&eq(m.prepassColorMask,[false,false,false,false])&&m.shaderDiscardPredicate==="gl_FragCoord.z<0.375&&(gl_FragCoord.x<3.0||gl_FragCoord.y>=4.0)"&&m.prepassDiscardedPixels===44&&m.prepassSurvivingPixels===20&&m.finalDiscardedPixels===0&&m.ignoredDiscardCounterfactualCoveredPixels===count(ignored)&&m.ignoredDiscardCounterfactualHash===hashOf(ignored)&&m.skippedPrepassCounterfactualCoveredPixels===count(skipped)&&m.skippedPrepassCounterfactualHash===hashOf(skipped)&&m.invertedDiscardCounterfactualCoveredPixels===count(inverted)&&m.invertedDiscardCounterfactualHash===hashOf(inverted)&&m.independentStencilReadback===false&&m.depthSeedReadbackIndependent===false&&m.independentPrepassDepthReadback===false&&m.prepassCountsAnalyticOnly===true,"geometry map");
 const ordered=["constinttested=updated==2;","glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE)","glDepthFunc(GL_ALWAYS)","glDepthMask(GL_TRUE)","glEnable(GL_DEPTH_TEST)","glDepthRangef(0.0f,0.25f)","require_check(96,","glDrawArrays(GL_TRIANGLES,0,6)","glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE)","glDepthRangef(0.0f,1.0f)","glDepthFunc(GL_LESS)","glDepthMask(GL_FALSE)","require_check(88,","glDrawArrays(GL_TRIANGLES,0,6)","if(tested){glDisable(GL_DEPTH_TEST)","require_check(89,"];
 let last=-1;for(const op of ordered){let i=compact.indexOf(op,last+1);req(i>last,"order "+op);last=i;}
 req(compact.includes("covered=(x>=1&&x<6&&y>=2&&y<5&&(x<3||y>=4))")&&compact.includes("gl_Position=vec4(position,0.0,1.0)")&&compact.includes("if(gl_FragCoord.z<0.375&&(gl_FragCoord.x<3.0||gl_FragCoord.y>=4.0))discard;")&&!compact.includes("gl_FragDepth=")&&!compact.includes("glEnable(GL_STENCIL_TEST)")&&!compact.includes("glEnable(GL_POLYGON_OFFSET_FILL)")&&compact.split("glDrawArrays(").length===3&&compact.split("glClearBufferfv(GL_DEPTH,0,").length===3&&compact.split("glFramebufferRenderbuffer(").length===3,"independent discard route");
 req(eq(map,pinnedMap),"exact diagnostic snapshot");
 const oracle={...prior.oracleSelfTest,negativeControlsRejected:828};delete oracle.polygonOffsetDepthSlopeDependentOffsetAndFixedCapturedPointerRequired;delete oracle.fullClearAndPolygonOffsetDepthRestorationRequired;oracle.discardDepthPreservationShaderDiscardPrepassAndFixedCapturedPointerRequired=true;oracle.fullClearAndDiscardDepthPreservationRestorationRequired=true;
 req(Object.keys(record.oracleSelfTest).length===Object.keys(oracle).length&&Object.entries(oracle).every(([k,v])=>record.oracleSelfTest[k]===v),"self test");
 req(eq(record.inventorySelfTest,prior.inventorySelfTest),"inventory");
 req(eq(record.artifact,{id:16146991089,bytes:4233,zipSha256:"8238549efc93f5b3d21001ef1747ae39cda12f175b4a15312eccfe4afbe04326",metadataMatchesUploadLog:true,independentDownloadHashVerified:false}),"artifact");
 return {run:record.run,coveredPixels:covered,clearedPixels:64-covered,frontCoveredPixels:front,backCoveredPixels:back,coveredRowWidths:widths,changedHash:hashes[2],analyticPrepassDiscarded:discarded,analyticPrepassSurviving:64-discarded,ignoredCoveredPixels:count(ignored),ignoredHash:hashOf(ignored),skippedCoveredPixels:count(skipped),skippedHash:hashOf(skipped),invertedCoveredPixels:count(inverted),invertedHash:hashOf(inverted),nativeFields:96,sites:104,phases:29,checkpoints:33,queries:46,draws:4,vertices:24,exactBufferBytes:96,pixelBytes:1536,disabledBytes:768,independentDepthReadback:false,independentStencilReadback:false,batch173Acceptance:false,arm64Acceptance:false};
}
function negatives(record,map,source,prior,priorMap,pinnedMap){
 let count=0;
 const mutate=(target,path,value)=>{const copy=JSON.parse(JSON.stringify(target==="record"?record:map));let o=copy;for(let i=0;i<path.length-1;i++)o=o[path[i]];o[path[path.length-1]]=value;let rejected=false;try{verify(target==="record"?copy:record,target==="map"?copy:map,source,prior,priorMap,pinnedMap);}catch{rejected=true;}if(!rejected)throw Error("accepted mutation "+path.join("."));count++;};
 for(const [k,v] of Object.entries(record.aggregate.application.native))mutate("record",["aggregate","application","native",k],v+1);
 for(const [k,v] of Object.entries(record.aggregate.application.outputQueries))mutate("record",["aggregate","application","outputQueries",k],v+1);
 for(const [k,v] of Object.entries(record.aggregate))if(typeof v==="boolean")mutate("record",["aggregate",k],!v);
 for(let i=0;i<map.expectedNativeValues.length;i++)mutate("map",["expectedNativeValues",i],map.expectedNativeValues[i]+1);
 for(let i=0;i<map.hashes.length;i++)mutate("map",["hashes",i],map.hashes[i]^1);
 for(let i=0;i<map.checks.length;i++)mutate("map",["checks",i,"expression"],"0");
 for(const [k,v] of Object.entries(map.discardDepthPreservationDraw))mutate("map",["discardDepthPreservationDraw",k],Array.isArray(v)?[]:typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const key of ["oracleSelfTest","artifact","inventorySelfTest"])for(const [k,v] of Object.entries(record[key]))mutate("record",[key,k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const k of ["run","job","sourceRevision"])mutate("record",[k],null);
 return count;
}
const record=JSON.parse(load("./evidence/48013973001.json")),map=JSON.parse(load("./evidence/batch181-diagnostic-sites.json")),source=load("./x86_app_discard_depth_preservation_draw/arm_texture_layers_probe.c"),prior=JSON.parse(load("./evidence/48012514777.json")),priorMap=JSON.parse(load("./evidence/batch180-diagnostic-sites.json")),pinnedMap=JSON.parse(load("./x86_app_discard_depth_preservation_draw/diagnostic_sites.json"));
console.log(JSON.stringify({...verify(record,map,source,prior,priorMap,pinnedMap),negativeControlsRejected:negatives(record,map,source,prior,priorMap,pinnedMap)},null,2));
