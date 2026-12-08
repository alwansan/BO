import { readFileSync } from "node:fs";
// Offline archive consistency only, not fresh execution or independent authenticity.
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
function verify(record,map,source,prior,priorMap,pinnedMap){
 const req=(p,m)=>{if(!p)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const a=record.aggregate,n=a.application.native,q=a.application.outputQueries,m=map.perspectiveDivideDraw;
 const rename=k=>k.replaceAll("ClipDepthPlanes","PerspectiveDivide").replaceAll("clipDepthPlanes","perspectiveDivide").replaceAll("perspectiveDivideClipped","perspectiveDivideProjected");
 req(record.run===48018545094&&record.job===147313558524&&record.sourceRevision==="a8a63793dd2fde0d7a01e93fbaa3d5c264581cf1"&&a.sourceRevision===record.sourceRevision&&a.run===String(record.run),"provenance");
 req(a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_x86_64_perspective_divide_draw"&&a.outcome==="x86_64_app_perspective_divide_draw_and_uniform_pixels_native_guest_verified","identity");
 const flags=Object.fromEntries(Object.entries(prior.aggregate).filter(([k,v])=>typeof v==="boolean").map(([k,v])=>[k.endsWith("AcceptanceUnchanged")||k.endsWith("AcceptanceRemainsFalse")?k:rename(k),v]));
 flags.batch183ClipDepthPlanesDrawAcceptanceUnchanged=true;
 req(Object.keys(a).filter(k=>typeof a[k]==="boolean").length===Object.keys(flags).length,"scope shape");
 for(const [k,v] of Object.entries(flags))req(a[k]===v,"scope "+k);
 req(a.batch173StencilDepthFailDrawAcceptanceRemainsFalse===true&&a.batch121NegativeCountAcceptanceRemainsFalse===true&&a.nativeArm64Verified===false&&a.physicalPhonePairVerified===false&&a.sharedGameplayVerified===false&&a.privateAssetsUsed===false,"explicit scope");
 req(a.emulatorVersion==="37.3.10"&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic.runtimeBannerVersion==="37.3.10"&&a.libpulseRepair.verified===true&&a.guestIdentity.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest");
 req(a.packageIdentity.elfMachine===62&&a.packageIdentity.elfClassBits===64&&a.packageIdentity.elfType===3&&a.packageIdentity.nativeLibraryEntries===1&&a.packageIdentity.eglGles3DependenciesVerified===true&&/^[0-9a-f]{64}$/.test(a.packageIdentity.librarySha256)&&/^[0-9a-f]{64}$/.test(a.packageIdentity.apkSha256),"package");
 req(a.installExitCode===0&&a.packageAbiQueryExitCode===0&&a.ndkInventory.after.state==="present"&&a.ndkInventory.after.revisionMatches===true&&a.ndkInventory.after.compilerExecutable===true&&a.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout==="official_empty_data_marker"&&a.publicSdkInventory.previousBundledInstallRepeated===false,"SDK");
 req(a.application.outcome==="pass"&&a.application.identityVerified===true&&a.application.libraryLoaded===true&&a.application.javaCallerRetained===true&&a.application.nativeDiagnostic===null&&a.application.lastCompletedPhase===29&&eq(a.application.trace,Array.from({length:29},(_,i)=>i+1)),"application");
 const st=a.instrumentationStatus;req(a.instrumentationResultCode===-1&&st.reportMarkerCategory==="single_candidate"&&st.completionCodeCategory==="success"&&st.checkpointSequenceValid===true&&st.checkpointCount===33&&st.lastCheckpoint===32&&st.lastNativePhase===29&&st.processCrashMarkerObserved===false&&st.instrumentationFailedMarkerObserved===false&&st.rawOutputRetained===false,"checkpoints");
 const vertices=[-1,-1,1.125,-1,-1,1.125,-1,1.125,1.125,1.125,1.125,-1],rect=[1,2,5,3],points=Array.from({length:6},(_,i)=>vertices.slice(i*2,i*2+2)),weights=points.map(p=>1.75+.5*p[0]),projected=points.map((p,i)=>p.map(x=>x/weights[i])),tri=[projected.slice(0,3),projected.slice(3)];
 const cross=(a,b,c)=>(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);
 const contains=(t,p)=>{let e=t.map((q,i)=>cross(q,t[(i+1)%3],p));req(e.every(x=>Math.abs(x)>1e-9),"sample on projected edge");return e.every(x=>x>0)||e.every(x=>x<0);};
 req(cross(...tri[0])>0&&cross(...tri[1])<0&&points.every((p,i)=>weights[i]>0&&p.every(v=>Math.abs(v)<weights[i]))&&32/255<.25&&112/255>.25,"clip volume and branch");
 const cells=Array.from({length:64},(_,i)=>{const x=i%8,y=Math.floor(i/8),p=[(x+.5)/4-1,(y+.5)/4-1],front=contains(tri[0],p),back=contains(tri[1],p),d=23-2*x,nx=7*(2*x-7),ny=7*(2*y-7);req(!(front&&back)&&(front||back)===(nx>=-2*d&&4*nx<=9*d&&ny>=-2*d&&4*ny<=9*d),"inverse mapping");return{front,back,constant:p.every(z=>z>=-1/1.75&&z<=1.125/1.75)};});
 const count=v=>v.filter(Boolean).length,accepted=cells.map(c=>c.front||c.back),constant=cells.map(c=>c.constant),none=cells.map(()=>true);
 const covered=count(accepted),front=count(cells.map(c=>c.front)),back=count(cells.map(c=>c.back)),widths=Array.from({length:8},(_,i)=>count(accepted.slice(i*8,i*8+8)));
 req(covered===25&&front===17&&back===8&&eq(widths,[0,2,5,5,5,5,3,0])&&count(constant)===25&&!eq(constant,accepted),"projection oracle");
 const fnv=bytes=>{let h=2166136261;for(const x of bytes)h=Math.imul(h^x,16777619)>>>0;return h;};
 const A=[32,96,160,224],B=[112,48,176,208],guard=[8,40,72,104],dest=[16,64,128,240],colors=[A,B,A].flatMap(x=>[x,guard]),hashOf=mask=>fnv(mask.flatMap(p=>p?B:dest));
 const hashes=colors.map((c,i)=>fnv(Array.from({length:64},(_,p)=>i===2&&!accepted[p]?dest:c).flat()));
 req(hashes[2]===1877114053&&hashOf(constant)===816485317&&hashOf(none)===4056601029&&eq(map.hashes,hashes)&&eq(map.expectedColors,colors)&&eq(map.readAttachmentSequence,[0,1,0,1,0,1]),"pixel oracle");
 const expected=Object.fromEntries(Object.entries(prior.aggregate.application.native).map(([k,v])=>[rename(k),v]));
 Object.assign(expected,{read2Hash:hashes[2],perspectiveDivideCoveredPixels:25,perspectiveDivideClearedPixels:39});
 req(Object.keys(n).length===96&&Object.keys(expected).length===96&&map.nativeFields.length===96&&new Set(map.nativeFields).size===96&&map.expectedNativeValues.length===96,"native shape");
 map.nativeFields.forEach((k,i)=>req(Object.hasOwn(expected,k)&&n[k]===expected[k]&&map.expectedNativeValues[i]===expected[k],"native "+k));
 req(eq(map.queryFields,priorMap.queryFields)&&Object.keys(q).length===46,"query shape");
 for(const k of map.queryFields)req(q[k]===prior.aggregate.application.outputQueries[k],"query "+k);
 req(map.checks.length===104&&new Set(map.checks.map(c=>c.id)).size===104&&map.baselineBatch126CBlob==="7753f9abb08b3c7ae5935a6065d680d16586a4af","gate shape");
 const compact=source.replace(/\s+/g,"");for(const c of map.checks)req(compact.includes("require_check("+c.id+","+c.expression+")"),"source gate "+c.id);
 for(const id of [90,97,98,99,100,101,102,103,104,94,95]){const p=priorMap.checks.find(c=>c.id===id);req(map.checks.find(c=>c.id===id).expression===rename(p.expression),"retained attachment gate "+id);}
 req(eq(m.explicitAttachmentPoints,["GL_DEPTH_ATTACHMENT","GL_STENCIL_ATTACHMENT"])&&m.stencilFormat==="GL_DEPTH24_STENCIL8"&&m.depthBits===24&&m.stencilBits===8&&eq(m.seedRectangle,rect)&&eq(m.seedValues,[46,208])&&eq(m.depthSeedValues,[.25,.75])&&eq(m.readDepthRange,[0,1])&&eq(m.rangeRestored,[0,1])&&m.vertexClipZExpression==="0.0"&&m.vertexClipWExpression==="tint[0].r>0.25?1.75+0.5*position.x:1.0"&&m.shaderDepthOverride===false&&m.shaderDiscard===false&&eq(m.stencilEnabled,[false,false,false])&&m.stencilComparisonUsed===false&&eq(m.depthTestEnabledDuringPrimaryDraws,[false,false,false])&&eq(m.depthWriteMaskDuringPrimaryDraws,[true,true,true])&&eq(m.polygonOffsetEnabled,[false,false,false]),"raster map");
 req(eq(m.initialVertices,vertices)&&eq(m.coveredRowWidths,widths)&&m.coveredPixels===covered&&m.clearedPixels===64-covered&&m.frontCoveredPixels===front&&m.backCoveredPixels===back&&m.changedHash===hashes[2]&&m.drawCalls===3&&m.totalRequestedVertices===18&&m.projectedDraws===1&&m.projectedRequestedVertices===6&&m.projectedStateChecks===1&&m.sharedTintBranchThreshold===.25&&eq(m.tintFirstRedByStage,[32/255,112/255,32/255])&&eq(m.clipWByVertex,weights)&&eq(m.projectedNdcByVertex,projected)&&m.allBVerticesStrictlyInsideHomogeneousClipVolume===true&&m.sampleCentersOnProjectedEdges===0&&m.constantWCounterfactual===1.75&&m.constantWCounterfactualCoveredPixels===25&&m.constantWCounterfactualHash===hashOf(constant)&&m.unitWCounterfactualCoveredPixels===64&&m.unitWCounterfactualHash===hashOf(none)&&m.independentStencilReadback===false&&m.depthSeedReadbackIndependent===false&&m.independentProjectedGeometryReadback===false,"geometry map");
 const ordered=["constinttested=updated==2;","require_check(96,","require_check(88,","require_check(29,","glDrawArrays(GL_TRIANGLES,0,6)","if(tested){++s->v[F_PERSPECTIVE_DIVIDE_PROJECTED_DRAWS]","require_check(89,"];
 let last=-1;for(const op of ordered){let i=compact.indexOf(op,last+1);req(i>last,"order "+op);last=i;}
 req(compact.includes("covered=(7*(2*x-7)>=-2*(23-2*x)&&28*(2*x-7)<=9*(23-2*x)&&7*(2*y-7)>=-2*(23-2*x)&&28*(2*y-7)<=9*(23-2*x))")&&compact.includes("uniformhighpvec4tint[2];voidmain(){floatw=tint[0].r>0.25?1.75+0.5*position.x:1.0;gl_Position=vec4(position,0.0,w);}")&&!compact.includes("discard;")&&!compact.includes("gl_FragDepth=")&&!compact.includes("glEnable(GL_DEPTH_TEST)")&&!compact.includes("glEnable(GL_STENCIL_TEST)")&&!compact.includes("glEnable(GL_POLYGON_OFFSET_FILL)")&&compact.split("glDrawArrays(").length===2&&compact.split("glClearBufferfv(GL_DEPTH,0,").length===3&&compact.split("glFramebufferRenderbuffer(").length===3,"independent projection route");
 req(eq(map,pinnedMap),"exact diagnostic snapshot");
 const oracle={...prior.oracleSelfTest,negativeControlsRejected:825};delete oracle.clipDepthPlanesSharedUniformBranchAndFixedCapturedPointerRequired;delete oracle.fullClearAndClipDepthPlanesRestorationRequired;oracle.perspectiveDivideNonconstantPositiveWAndFixedCapturedPointerRequired=true;oracle.fullClearAndPerspectiveDivideRestorationRequired=true;
 req(Object.keys(record.oracleSelfTest).length===Object.keys(oracle).length&&Object.entries(oracle).every(([k,v])=>record.oracleSelfTest[k]===v),"self test");
 req(eq(record.inventorySelfTest,prior.inventorySelfTest),"inventory");
 req(eq(record.artifact,{id:16148304610,bytes:4257,zipSha256:"396844b5e3bbc8395ae58e9c5097bfb669d73abfe25321171a6806fc9b468841",metadataMatchesUploadLog:true,independentDownloadHashVerified:false}),"artifact");
 return {run:record.run,coveredPixels:covered,clearedPixels:64-covered,frontCoveredPixels:front,backCoveredPixels:back,coveredRowWidths:widths,changedHash:hashes[2],constantWCovered:count(constant),constantWHash:hashOf(constant),unitWHash:hashOf(none),nativeFields:96,sites:104,phases:29,checkpoints:33,queries:46,draws:3,vertices:18,exactBufferBytes:96,pixelBytes:1536,disabledBytes:768,independentGeometryReadback:false,independentDepthReadback:false,independentStencilReadback:false,batch173Acceptance:false,arm64Acceptance:false};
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
 for(const [k,v] of Object.entries(map.perspectiveDivideDraw))mutate("map",["perspectiveDivideDraw",k],Array.isArray(v)?[]:typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const key of ["oracleSelfTest","artifact","inventorySelfTest"])for(const [k,v] of Object.entries(record[key]))mutate("record",[key,k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const k of ["run","job","sourceRevision"])mutate("record",[k],null);
 return count;
}
const record=JSON.parse(load("./evidence/48018545094.json")),map=JSON.parse(load("./evidence/batch184-diagnostic-sites.json")),source=load("./x86_app_perspective_divide_draw/arm_texture_layers_probe.c"),prior=JSON.parse(load("./evidence/48017129540.json")),priorMap=JSON.parse(load("./evidence/batch183-diagnostic-sites.json")),pinnedMap=JSON.parse(load("./x86_app_perspective_divide_draw/diagnostic_sites.json"));
console.log(JSON.stringify({...verify(record,map,source,prior,priorMap,pinnedMap),negativeControlsRejected:negatives(record,map,source,prior,priorMap,pinnedMap)},null,2));
