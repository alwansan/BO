import { readFileSync } from "node:fs";
// Offline archive consistency only, not fresh execution or independent authenticity.
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
function verify(record,map,source,prior,priorMap,pinnedMap){
 const req=(p,m)=>{if(!p)throw Error(m)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 const a=record.aggregate,n=a.application.native,q=a.application.outputQueries,m=map.depthEqualDraw;
 const rename=k=>k.replaceAll("DepthWriteMask","DepthEqual").replaceAll("depthWriteMask","depthEqual");
 req(record.run===48006728342&&record.job===147274664524&&record.sourceRevision==="f79cb0809812ca3a5681338ac7502f2a811c8b07"&&a.sourceRevision===record.sourceRevision&&a.run===String(record.run),"provenance");
 req(a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_x86_64_depth_equal_draw"&&a.outcome==="x86_64_app_depth_equal_draw_and_uniform_pixels_native_guest_verified","identity");
 const flags=Object.fromEntries(Object.entries(prior.aggregate).filter(([k,v])=>typeof v==="boolean").map(([k,v])=>[k.endsWith("AcceptanceUnchanged")||k.endsWith("AcceptanceRemainsFalse")?k:rename(k),v]));
 flags.batch175DepthWriteMaskDrawAcceptanceUnchanged=true;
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
 const cells=Array.from({length:64},(_,i)=>{const x=i%8,y=Math.floor(i/8),p=[(x+.5)/4-1,(y+.5)/4-1],front=contains(tri[0],p),back=contains(tri[1],p);req(front!==back,"geometry");return{front,back,seed:x>=1&&x<6&&y>=2&&y<5?.75:.25};});
 const stored=cells.map(c=>c.front?.5:c.seed),accepted=stored.map(d=>d===.5),count=v=>v.filter(Boolean).length;
 const covered=count(accepted),front=count(cells.map((c,i)=>c.front&&accepted[i])),back=count(cells.map((c,i)=>c.back&&accepted[i]));
 const widths=Array.from({length:8},(_,i)=>count(accepted.slice(i*8,i*8+8))),lequal=count(stored.map(d=>.5<=d)),gequal=count(stored.map(d=>.5>=d)),notequal=count(stored.map(d=>.5!==d)),skip=count(cells.map(c=>c.seed===.5));
 req(covered===36&&front===36&&back===0&&eq(widths,[8,7,6,5,4,3,2,1])&&lequal===39&&gequal===61&&notequal===28&&skip===0,"depth oracle");
 const fnv=bytes=>{let h=2166136261;for(const x of bytes)h=Math.imul(h^x,16777619)>>>0;return h;};
 const A=[32,96,160,224],B=[112,48,176,208],guard=[8,40,72,104],dest=[16,64,128,240],colors=[A,B,A].flatMap(x=>[x,guard]);
 const hashes=colors.map((c,i)=>fnv(Array.from({length:64},(_,p)=>i===2&&!accepted[p]?dest:c).flat()));
 req(hashes[2]===1896815301&&eq(map.hashes,hashes)&&eq(map.expectedColors,colors)&&eq(map.readAttachmentSequence,[0,1,0,1,0,1]),"pixel oracle");
 const expected=Object.fromEntries(Object.entries(prior.aggregate.application.native).map(([k,v])=>[rename(k),v]));
 Object.assign(expected,{depthEqualCoveredPixels:36,depthEqualClearedPixels:28,read2Hash:hashes[2],depthEqualWriteDraws:1,depthEqualWriteVertices:3,depthEqualWriteStateChecks:1});
 req(Object.keys(n).length===96&&Object.keys(expected).length===96&&map.nativeFields.length===96&&new Set(map.nativeFields).size===96&&map.expectedNativeValues.length===96,"native shape");
 map.nativeFields.forEach((k,i)=>req(Object.hasOwn(expected,k)&&n[k]===expected[k]&&map.expectedNativeValues[i]===expected[k],"native "+k));
 req(eq(map.queryFields,priorMap.queryFields)&&Object.keys(q).length===46,"query shape");
 for(const k of map.queryFields)req(q[k]===prior.aggregate.application.outputQueries[k],"query "+k);
 req(map.checks.length===104&&new Set(map.checks.map(c=>c.id)).size===104&&map.baselineBatch126CBlob==="7753f9abb08b3c7ae5935a6065d680d16586a4af","gate shape");
 const compact=source.replace(/\s+/g,"");for(const c of map.checks)req(compact.includes("require_check("+c.id+","+c.expression+")"),"source gate "+c.id);
 for(const id of [90,97,98,99,100,101,102,103,104,94,95]){const p=priorMap.checks.find(c=>c.id===id);req(map.checks.find(c=>c.id===id).expression===rename(p.expression),"retained attachment gate "+id);}
 req(eq(m.explicitAttachmentPoints,["GL_DEPTH_ATTACHMENT","GL_STENCIL_ATTACHMENT"])&&m.stencilFormat==="GL_DEPTH24_STENCIL8"&&m.depthBits===24&&m.stencilBits===8&&eq(m.seedRectangle,rect)&&eq(m.depthSeedValues,[.25,.75])&&eq(m.depthRange,[0,1])&&eq(m.readDepthRange,[0,1])&&m.fragmentWindowDepth===.5&&m.readFragmentWindowDepth===.5&&m.depthFunctionDuringWrite==="GL_ALWAYS"&&m.depthFunction==="GL_EQUAL"&&eq(m.depthWriteMasksDuringWrite,[true])&&eq(m.writeFirstValues,[0])&&eq(m.writeCounts,[3])&&eq(m.stencilEnabled,[false,false,false])&&m.stencilComparisonUsed===false,"depth map");
 req(eq(m.initialVertices,vertices)&&eq(m.coveredRowWidths,widths)&&m.coveredPixels===covered&&m.clearedPixels===64-covered&&m.frontCoveredPixels===front&&m.backCoveredPixels===back&&m.changedHash===hashes[2]&&m.drawCalls===4&&m.totalRequestedVertices===21&&m.lequalCounterfactualCoveredPixels===lequal&&m.gequalCounterfactualCoveredPixels===gequal&&m.notequalCounterfactualCoveredPixels===notequal&&m.skippedWriteCounterfactualCoveredPixels===skip&&m.independentStencilReadback===false&&m.depthSeedReadbackIndependent===false,"geometry map");
 const ordered=["glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE)","glDepthFunc(GL_ALWAYS)","glEnable(GL_DEPTH_TEST)","glDepthMask(GL_TRUE)","require_check(96,","glDrawArrays(GL_TRIANGLES,0,3)","glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE)","glDepthFunc(GL_EQUAL)","glDepthMask(GL_FALSE)","require_check(88,","glDrawArrays(GL_TRIANGLES,0,6)","if(tested){glDisable(GL_DEPTH_TEST)","glDepthMask(GL_TRUE)","glDepthFunc(GL_LESS)","glDepthRangef(0.0f,1.0f)","require_check(89,"];
 let last=-1;for(const op of ordered){let i=compact.indexOf(op,last+1);req(i>last,"order "+op);last=i;}
 req(compact.includes("covered=(x+y<=7)")&&!compact.includes("glEnable(GL_STENCIL_TEST)")&&compact.split("glDrawArrays(").length===3&&compact.split("glFramebufferRenderbuffer(").length===3,"independent depth route");
 req(eq(map,pinnedMap),"exact diagnostic snapshot");
 const oracle={...prior.oracleSelfTest,negativeControlsRejected:825};delete oracle.depthWriteMaskOppositeTriangleWritesAndFixedCapturedPointerRequired;delete oracle.fullClearAndDepthWriteMaskRestorationRequired;oracle.depthEqualRasterizedDepthAndFixedCapturedPointerRequired=true;oracle.fullClearAndDepthEqualRestorationRequired=true;
 req(Object.keys(record.oracleSelfTest).length===Object.keys(oracle).length&&Object.entries(oracle).every(([k,v])=>record.oracleSelfTest[k]===v),"self test");
 req(eq(record.inventorySelfTest,prior.inventorySelfTest),"inventory");
 req(eq(record.artifact,{id:16143328043,bytes:4161,zipSha256:"e134e97ff72d74ebf3e8a32f4cbd34e1d123467238b7c3cd53c2c43bdba3fe64",metadataMatchesUploadLog:true,independentDownloadHashVerified:false}),"artifact");
 return {run:record.run,coveredPixels:covered,clearedPixels:64-covered,frontCoveredPixels:front,backCoveredPixels:back,coveredRowWidths:widths,changedHash:hashes[2],lequal,gequal,notequal,skip,nativeFields:96,sites:104,phases:29,checkpoints:33,queries:46,draws:4,vertices:21,exactBufferBytes:96,pixelBytes:1536,disabledBytes:768,independentDepthReadback:false,independentStencilReadback:false,batch173Acceptance:false,arm64Acceptance:false};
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
 for(const [k,v] of Object.entries(map.depthEqualDraw))mutate("map",["depthEqualDraw",k],Array.isArray(v)?[]:typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const key of ["oracleSelfTest","artifact","inventorySelfTest"])for(const [k,v] of Object.entries(record[key]))mutate("record",[key,k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const k of ["run","job","sourceRevision"])mutate("record",[k],null);
 return count;
}
const record=JSON.parse(load("./evidence/48006728342.json")),map=JSON.parse(load("./evidence/batch176-diagnostic-sites.json")),source=load("./x86_app_depth_equal_draw/arm_texture_layers_probe.c"),prior=JSON.parse(load("./evidence/48005766731.json")),priorMap=JSON.parse(load("./evidence/batch175-diagnostic-sites.json")),pinnedMap=JSON.parse(load("./x86_app_depth_equal_draw/diagnostic_sites.json"));
console.log(JSON.stringify({...verify(record,map,source,prior,priorMap,pinnedMap),negativeControlsRejected:negatives(record,map,source,prior,priorMap,pinnedMap)},null,2));
