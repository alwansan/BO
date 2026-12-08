import { readFileSync } from "node:fs";
// Offline archive consistency only, not fresh execution or independent authenticity.
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
function verify(record,map,baseline,prior,source){
 const req=(x,m)=>{if(!x)throw Error(m)},eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
 const a=record.aggregate,n=a.application.native,q=a.application.outputQueries;
 req(record.run===47982926962&&record.job===147196330634&&record.sourceRevision==="c16fad79a7604de2e6a02a9f3ed154fafe79c506"&&a.sourceRevision===record.sourceRevision&&a.run===String(record.run),"provenance");
 req(a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_x86_64_blend_draw"&&a.outcome==="x86_64_app_blend_draw_and_uniform_pixels_native_guest_verified","identity");
 const previousFlags=Object.fromEntries(Object.entries(prior.aggregate).filter(([k,v])=>typeof v==="boolean").map(([k,v])=>[k.replaceAll("ColorMaskDraw","BlendDraw").replaceAll("colorMaskDraw","blendDraw"),v]));
 previousFlags.batch160ColorMaskDrawAcceptanceUnchanged=true;
 req(Object.keys(a).filter(k=>typeof a[k]==="boolean").length===Object.keys(previousFlags).length,"scope shape");
 for(const [k,v] of Object.entries(previousFlags))req(a[k]===v,"scope "+k);
 req(a.gameApkBuilt===false&&a.gameApkInstalled===false&&a.privateAssetsUsed===false&&a.physicalPhonePairVerified===false&&a.nativeArm64Verified===false&&a.sharedGameplayVerified===false&&a.batch121NegativeCountAcceptanceRemainsFalse===true&&a.batch147UniformNameCapacityAcceptanceRemainsFalse===true&&a.batch148AttributeNameCapacityAcceptanceRemainsFalse===true&&a.batch151VertexCopyUpdateAcceptanceRemainsFalse===true,"explicit scope");
 req(a.emulatorVersion==="37.3.10"&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic.runtimeBannerVersion==="37.3.10"&&a.libpulseRepair.verified===true&&a.guestIdentity.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest");
 req(a.packageIdentity.elfMachine===62&&a.packageIdentity.elfClassBits===64&&a.packageIdentity.elfType===3&&a.packageIdentity.nativeLibraryEntries===1&&a.packageIdentity.eglGles3DependenciesVerified===true&&/^[0-9a-f]{64}$/.test(a.packageIdentity.librarySha256)&&/^[0-9a-f]{64}$/.test(a.packageIdentity.apkSha256),"package");
 req(a.installExitCode===0&&a.packageAbiQueryExitCode===0&&a.ndkInventory.after.state==="present"&&a.ndkInventory.after.revisionMatches===true&&a.ndkInventory.after.compilerExecutable===true&&a.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout==="official_empty_data_marker"&&a.publicSdkInventory.previousBundledInstallRepeated===false,"SDK");
 req(a.application.outcome==="pass"&&a.application.identityVerified===true&&a.application.libraryLoaded===true&&a.application.javaCallerRetained===true&&a.application.nativeDiagnostic===null&&a.application.lastCompletedPhase===29&&eq(a.application.trace,Array.from({length:29},(_,i)=>i+1)),"application");
 const st=a.instrumentationStatus;req(a.instrumentationResultCode===-1&&st.reportMarkerCategory==="single_candidate"&&st.completionCodeCategory==="success"&&st.checkpointSequenceValid===true&&st.checkpointCount===33&&st.lastCheckpoint===32&&st.lastNativePhase===29&&st.processCrashMarkerObserved===false&&st.instrumentationFailedMarkerObserved===false&&st.rawOutputRetained===false,"checkpoints");
 const vertices=[-1,-1,1.125,-1,-1,1.125,1.25,1.125],dest=[16,64,128,240];
 const fnv=bytes=>{let v=2166136261;for(const x of bytes)v=Math.imul(v^x,16777619)>>>0;return v;};
 const A=[32,96,160,224],B=[112,48,176,208],guard=[8,40,72,104],colors=[A,B,A].flatMap(x=>[x,guard]),mixed=B.map((v,i)=>i<3?Math.min(255,v+dest[i]):dest[i]);
 req(eq(mixed,[128,112,255,240])&&B[2]+dest[2]===304&&B[3]!==dest[3],"independent blend arithmetic");
 const hashes=colors.map((color,i)=>fnv(Array.from({length:64},()=>i===2?mixed:color).flat()));
 req(hashes[2]===3530476485&&eq(map.expectedColors,colors)&&eq(map.hashes,hashes)&&eq(map.readAttachmentSequence,[0,1,0,1,0,1]),"pixels");
 const expected=Object.fromEntries(baseline.nativeFields.map((k,i)=>[k,baseline.expectedNativeValues[i]]));
 Object.assign(expected,{blendStages:2,blendBindingChecks:4,blendStoreStateChecks:2,blendPointerChecks:2,blendReadCalls:2,blendMapStateChecks:2,blendUnmaps:2,blendPostUnmappedChecks:2,blendReadBytes:64,blendCompletionChecks:2,blendDisabledDraws:2,blendEnabledDraws:1,blendDrawPointerChecks:3,blendDrawVertices:12,blendRgbBytes:192,blendAlphaBytes:64,blendPreclearChecks:3,blendDrawStateChecks:3,blendRestoreChecks:3});
 for(let i=0;i<6;i++){expected["read"+i+"Matches"]=256;expected["read"+i+"Hash"]=hashes[i];}
 req(Object.keys(expected).length===89&&Object.keys(n).length===89&&map.nativeFields.length===89&&new Set(map.nativeFields).size===89&&map.expectedNativeValues.length===89,"native count");
 map.nativeFields.forEach((k,i)=>req(Object.hasOwn(expected,k)&&n[k]===expected[k]&&map.expectedNativeValues[i]===expected[k],"native "+k));
 req(eq(map.queryFields,baseline.queryFields)&&Object.keys(q).length===46,"query shape");
 const queries=[2,1,1,1,3,1,1,1,1,1,1,1,2,1,1,1,1,1,1,1,1,1,2,1,1,2,1,1,1,1,1,1,1,1,1,3,1,1,2,1,1,3,1,1,1,1];map.queryFields.forEach((k,i)=>req(q[k]===queries[i],"query "+k));
 req(map.baselineBatch126CBlob==="7753f9abb08b3c7ae5935a6065d680d16586a4af"&&map.checks.length===89&&new Set(map.checks.map(x=>x.id)).size===89,"sites");
 for(const c of baseline.checks){if([29,31,64].includes(c.id))continue;req(eq(map.checks.find(x=>x.id===c.id),c),"retained "+c.id);}
 const normalized=source.replace(/\s+/g,"");for(const c of map.checks)req(normalized.includes("require_check("+c.id+","+c.expression+")"),"source gate "+c.id);
 const expectedMap={stages:["A-unblended","B-blended","A-unblended"],initialVertices:vertices,bufferBytes:32,usage:"GL_STATIC_DRAW",capturedOffset:0,vertexStride:8,firstValues:[0,0,0],drawnVertices:12,drawPointerChecks:3,stagePointerChecks:2,storeStateChecks:2,readAccess:"GL_MAP_READ_BIT",readOrder:["before-B","after-B-before-A"],readSizes:[32,32],readDiagnosticSites:[80,81],reads:2,readBytes:64,mapStateChecks:2,unmaps:2,unmappedChecks:2,bindingChecks:4,completionChecks:2,retainedVboIdentity:true,retainedVaoIdentity:true,noBufferWritesOrPointerChangesAfterInitialization:true,clearColor:dest,changedReadIndex:2,changedHash:3530476485,extendedGates:[29,31,64],noDrawHelperProgramRebind:true,noNewBufferOrRelink:true,sites:[76,77,78,79,80,81,82,83,84,85,86,87,88,89],phase:19,drawCounts:[4,4,4],primitive:"GL_TRIANGLE_STRIP",scissorEnabled:[false,false,false],preclearChecks:3,drawStateChecks:3,restoreChecks:3,viewportRectangle:[0,0,8,8],blendEnabled:[false,true,false],fullMask:[true,true,true,true],expectedBlendedColor:mixed,disabledDraws:2,enabledDraws:1,rgbChannelBytes:192,alphaChannelBytes:64,blendFactors:["GL_ONE","GL_ONE","GL_ZERO","GL_ONE"],restoredFactors:["GL_ONE","GL_ZERO","GL_ONE","GL_ZERO"],blendEquations:["GL_FUNC_ADD","GL_FUNC_ADD"]};
 req(eq(map.blendDraw,expectedMap),"draw map");
 req(eq(map.programIsolation,baseline.programIsolation)&&eq(map.bulkUpload,baseline.bulkUpload)&&eq(map.uniformElementColors,baseline.uniformElementColors),"retained array");
 const ordered=["require_check(87,","glClearBufferfv(GL_COLOR,0,clear0)","glClearBufferfv(GL_COLOR,1,guard)","glBlendEquationSeparate(GL_FUNC_ADD,GL_FUNC_ADD)","glBlendFuncSeparate(GL_ONE,GL_ONE,GL_ZERO,GL_ONE)","glEnable(GL_BLEND)","require_check(88,","glDrawArrays(GL_TRIANGLE_STRIP,0,4)","if(blended){glDisable(GL_BLEND);","glBlendFuncSeparate(GL_ONE,GL_ZERO,GL_ONE,GL_ZERO)","require_check(89,"];
 let last=-1;for(const op of ordered){const at=normalized.indexOf(op);req(at>last,"ordered "+op);last=at;}
 for(const op of ["glVertexAttribPointer((GLuint)position,2,GL_FLOAT,GL_FALSE,2*sizeof(GLfloat),NULL)","glMapBufferRange(GL_ARRAY_BUFFER,0,sizeof(expected),GL_MAP_READ_BIT)","rgb=(channel<3)","field==F_READ_2_MATCHES?(rgb?(GLubyte)(sum>255?255:sum):clear[channel]):color[channel]","clear0[4]={16.0f/255.0f,64.0f/255.0f,128.0f/255.0f,240.0f/255.0f}","verify_blend_draw_store(&s,program,otherProgram,otherProgram,vao,vbo,(GLuint)position,0)","verify_blend_draw_store(&s,program,otherProgram,program,vao,vbo,(GLuint)position,1)"])req(normalized.includes(op),"source "+op);
 for(const call of ["glBufferData(","glGenBuffers(","glVertexAttribPointer(","glDrawArrays(","glShaderSource(","glCompileShader(","glLinkProgram(","glBlendFuncSeparate(GL_ONE,GL_ONE,GL_ZERO,GL_ONE)","glBlendFuncSeparate(GL_ONE,GL_ZERO,GL_ONE,GL_ZERO)","glEnable(GL_BLEND)"])req(normalized.split(call).length===2,"single "+call);
 req(normalized.split("glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE)").length===2&&normalized.split("glDisable(GL_BLEND)").length===3&&normalized.split("glGetBooleanv(GL_COLOR_WRITEMASK,mask)").length===4,"restoration");
 for(const call of ["glEnable(GL_SCISSOR_TEST)","glBufferSubData(","GL_MAP_WRITE_BIT","glCopyBufferSubData(","glFlushMappedBufferRange("])req(!normalized.includes(call),"forbidden "+call);
 req(eq(record.artifact,{id:16131914666,bytes:3973,zipSha256:"aa232a9e2439c92a54e1134e8132c572395bc1937bd9378ab91d4106df1ccf08",metadataMatchesUploadLog:true,independentDownloadHashVerified:false}),"artifact");
 const oracle={...prior.oracleSelfTest,negativeControlsRejected:754};delete oracle.colorMaskAndFixedCapturedPointerRequired;delete oracle.fullClearAndColorMaskRestorationRequired;oracle.blendFactorsAndFixedCapturedPointerRequired=true;oracle.fullClearAndBlendRestorationRequired=true;
 req(Object.keys(record.oracleSelfTest).length===Object.keys(oracle).length&&Object.entries(oracle).every(([k,v])=>record.oracleSelfTest[k]===v),"self test");
 req(eq(record.inventorySelfTest,prior.inventorySelfTest),"inventory");
 return {run:record.run,nativeFields:89,sites:89,fullReads:2,exactBufferBytes:64,drawPointerChecks:3,stagePointerChecks:2,disabledDraws:2,enabledDraws:1,preclearChecks:3,drawStateChecks:3,restoreChecks:3,vertices:12,rgbChannelBytes:192,alphaChannelBytes:64,changedHash:hashes[2],pixelBytes:1536,disabledBytes:768,draws:3,arm64Acceptance:false};
}
function negatives(record,map,baseline,prior,source){
 let count=0;const mutate=(target,path,value)=>{const copy=JSON.parse(JSON.stringify(target==="record"?record:map));let o=copy;for(let i=0;i<path.length-1;i++)o=o[path[i]];o[path[path.length-1]]=value;let rejected=false;try{verify(target==="record"?copy:record,target==="map"?copy:map,baseline,prior,source);}catch{rejected=true;}if(!rejected)throw Error("accepted mutation "+path.join("."));count++;};
 for(const [k,v] of Object.entries(record.aggregate.application.native))mutate("record",["aggregate","application","native",k],v+1);
 for(const [k,v] of Object.entries(record.aggregate.application.outputQueries))mutate("record",["aggregate","application","outputQueries",k],v+1);
 for(const [k,v] of Object.entries(record.aggregate))if(typeof v==="boolean")mutate("record",["aggregate",k],!v);
 for(let i=0;i<map.expectedNativeValues.length;i++)mutate("map",["expectedNativeValues",i],map.expectedNativeValues[i]+1);
 for(let i=0;i<map.hashes.length;i++)mutate("map",["hashes",i],map.hashes[i]^1);
 for(let i=0;i<map.checks.length;i++)mutate("map",["checks",i,"expression"],"0");
 for(const key of ["blendDraw","programIsolation","bulkUpload","uniformElementColors"])for(const [k,v] of Object.entries(map[key]))mutate("map",[key,k],Array.isArray(v)?[]:typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const key of ["oracleSelfTest","artifact","inventorySelfTest"])for(const [k,v] of Object.entries(record[key]))mutate("record",[key,k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const k of ["run","job","sourceRevision"])mutate("record",[k],null);
 return count;
}
const record=JSON.parse(load("./evidence/47982926962.json")),map=JSON.parse(load("./evidence/batch161-diagnostic-sites.json")),baseline=JSON.parse(load("./x86_app_uniform_program_isolation/diagnostic_sites.json")),prior=JSON.parse(load("./evidence/47981629526.json")),source=load("./x86_app_blend_draw/arm_texture_layers_probe.c");
console.log(JSON.stringify({...verify(record,map,baseline,prior,source),negativeControlsRejected:negatives(record,map,baseline,prior,source)},null,2));
