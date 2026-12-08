import { readFileSync } from "node:fs";
// Offline archive consistency only, not fresh execution or independent authenticity.
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
function verify(record,map,baseline,prior,source){
 const req=(x,m)=>{if(!x)throw Error(m)},eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
 const a=record.aggregate,n=a.application.native,q=a.application.outputQueries;
 req(record.run===47973858936&&record.job===147166316658&&record.sourceRevision==="0a7f081dfdea61cfcb65387fe59beb1419467a73"&&a.sourceRevision===record.sourceRevision&&a.run===String(record.run),"provenance");
 req(a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_x86_64_vertex_first_draw"&&a.outcome==="x86_64_app_vertex_first_draw_and_uniform_pixels_native_guest_verified","identity");
 const previousFlags=Object.fromEntries(Object.entries(prior.aggregate).filter(([k,v])=>typeof v==="boolean").map(([k,v])=>[k.replaceAll("VertexOffsetSwitch","VertexFirstDraw").replaceAll("vertexOffsetSwitch","vertexFirstDraw"),v]));
 previousFlags.batch154VertexOffsetSwitchAcceptanceUnchanged=true;
 req(Object.keys(a).filter(k=>typeof a[k]==="boolean").length===Object.keys(previousFlags).length,"scope shape");
 for(const [k,v] of Object.entries(previousFlags))req(a[k]===v,"scope "+k);
 req(a.gameApkBuilt===false&&a.gameApkInstalled===false&&a.privateAssetsUsed===false&&a.physicalPhonePairVerified===false&&a.nativeArm64Verified===false&&a.sharedGameplayVerified===false&&a.batch121NegativeCountAcceptanceRemainsFalse===true&&a.batch147UniformNameCapacityAcceptanceRemainsFalse===true&&a.batch148AttributeNameCapacityAcceptanceRemainsFalse===true&&a.batch151VertexCopyUpdateAcceptanceRemainsFalse===true,"explicit scope");
 req(a.emulatorVersion==="37.3.10"&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic.runtimeBannerVersion==="37.3.10"&&a.libpulseRepair.verified===true&&a.guestIdentity.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest");
 req(a.packageIdentity.elfMachine===62&&a.packageIdentity.elfClassBits===64&&a.packageIdentity.elfType===3&&a.packageIdentity.nativeLibraryEntries===1&&a.packageIdentity.eglGles3DependenciesVerified===true&&/^[0-9a-f]{64}$/.test(a.packageIdentity.librarySha256)&&/^[0-9a-f]{64}$/.test(a.packageIdentity.apkSha256),"package");
 req(a.installExitCode===0&&a.packageAbiQueryExitCode===0&&a.ndkInventory.after.state==="present"&&a.ndkInventory.after.revisionMatches===true&&a.ndkInventory.after.compilerExecutable===true&&a.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout==="official_empty_data_marker"&&a.publicSdkInventory.previousBundledInstallRepeated===false,"SDK");
 req(a.application.outcome==="pass"&&a.application.identityVerified===true&&a.application.libraryLoaded===true&&a.application.javaCallerRetained===true&&a.application.nativeDiagnostic===null&&a.application.lastCompletedPhase===29&&eq(a.application.trace,Array.from({length:29},(_,i)=>i+1)),"application");
 const st=a.instrumentationStatus;req(a.instrumentationResultCode===-1&&st.reportMarkerCategory==="single_candidate"&&st.completionCodeCategory==="success"&&st.checkpointSequenceValid===true&&st.checkpointCount===33&&st.lastCheckpoint===32&&st.lastNativePhase===29&&st.processCrashMarkerObserved===false&&st.instrumentationFailedMarkerObserved===false&&st.rawOutputRetained===false,"checkpoints");
 // Independent geometry from initialized vertex positions, sample centers in NDC.
 const vertices=[-1,-1,3,-1,-1,3,7,9,-1,-1,0.5,-1,-1,1.75,11,13];
 const widths=Array.from({length:8},(_,y)=>Array.from({length:8},(_,x)=>((x+0.5)/6+(y+0.5)/11)<1).filter(Boolean).length);
 req(eq(widths,[6,5,5,4,4,3,2,2])&&widths.reduce((a,b)=>a+b,0)===31,"independent geometry");
 const fnv=bytes=>{let v=2166136261;for(const x of bytes)v=Math.imul(v^x,16777619)>>>0;return v;};
 const A=[32,96,160,224],B=[112,48,176,208],guard=[8,40,72,104],colors=[A,B,A].flatMap(x=>[x,guard]);
 const hashes=colors.map((color,i)=>fnv(Array.from({length:64},(_,p)=>i===2&&p%8>=widths[Math.floor(p/8)]?[0,0,0,0]:color).flat()));
 req(hashes[2]===2348890597&&eq(map.expectedColors,colors)&&eq(map.hashes,hashes)&&eq(map.readAttachmentSequence,[0,1,0,1,0,1]),"pixels");
 const expected=Object.fromEntries(baseline.nativeFields.map((k,i)=>[k,baseline.expectedNativeValues[i]]));
 Object.assign(expected,{vertexFirstStages:2,vertexFirstBindingChecks:4,vertexFirstStoreStateChecks:2,vertexFirstPointerChecks:2,vertexFirstReadCalls:2,vertexFirstMapStateChecks:2,vertexFirstUnmaps:2,vertexFirstPostUnmappedChecks:2,vertexFirstReadBytes:128,vertexFirstCompletionChecks:2,vertexFirstZeroDraws:2,vertexFirstNonzeroDraws:1,vertexFirstDrawPointerChecks:3,vertexFirstDrawVertices:9,vertexFirstCoveredPixels:31,vertexFirstClearedPixels:33});
 for(let i=0;i<6;i++){expected["read"+i+"Matches"]=256;expected["read"+i+"Hash"]=hashes[i];}
 req(Object.keys(expected).length===86&&Object.keys(n).length===86&&map.nativeFields.length===86&&new Set(map.nativeFields).size===86&&map.expectedNativeValues.length===86,"native count");
 map.nativeFields.forEach((k,i)=>req(Object.hasOwn(expected,k)&&n[k]===expected[k]&&map.expectedNativeValues[i]===expected[k],"native "+k));
 req(eq(map.queryFields,baseline.queryFields)&&Object.keys(q).length===46,"query shape");
 const queries=[2,1,1,1,3,1,1,1,1,1,1,1,2,1,1,1,1,1,1,1,1,1,2,1,1,2,1,1,1,1,1,1,1,1,1,3,1,1,2,1,1,3,1,1,1,1];map.queryFields.forEach((k,i)=>req(q[k]===queries[i],"query "+k));
 req(map.baselineBatch126CBlob==="7753f9abb08b3c7ae5935a6065d680d16586a4af"&&map.checks.length===86&&new Set(map.checks.map(x=>x.id)).size===86,"sites");
 for(const c of baseline.checks){if([29,31,64].includes(c.id))continue;req(eq(map.checks.find(x=>x.id===c.id),c),"retained "+c.id);}
 const normalized=source.replace(/\s+/g,"");for(const c of map.checks)req(normalized.includes("require_check("+c.id+","+c.expression+")"),"source gate "+c.id);
 req(eq(map.vertexFirstDraw,{stages:["A-first0","B-first4","A-first0"],initialVertices:vertices,bufferBytes:64,usage:"GL_STATIC_DRAW",capturedOffset:0,vertexStride:8,firstValues:[0,4,0],drawCount:3,separatorIndex:3,suffixIndex:7,zeroFirstDraws:2,nonzeroFirstDraws:1,drawnVertices:9,drawPointerChecks:3,stagePointerChecks:2,storeStateChecks:2,readAccess:"GL_MAP_READ_BIT",readOrder:["before-B","after-B-before-A"],readSizes:[64,64],readDiagnosticSites:[80,81],reads:2,readBytes:128,mapStateChecks:2,unmaps:2,unmappedChecks:2,bindingChecks:4,completionChecks:2,retainedVboIdentity:true,retainedVaoIdentity:true,noBufferWritesOrPointerChangesAfterInitialization:true,coveredRowWidths:widths,coveredPixels:31,clearedPixels:33,clearColor:[0,0,0,0],changedReadIndex:2,changedHash:2348890597,extendedGates:[29,31,64],noDrawHelperProgramRebind:true,noNewBufferOrRelink:true,sites:[76,77,78,79,80,81,82,83,84,85,86],phase:19}),"draw map");
 req(eq(map.programIsolation,baseline.programIsolation)&&eq(map.bulkUpload,baseline.bulkUpload)&&eq(map.uniformElementColors,baseline.uniformElementColors),"retained array");
 for(const op of ["glDrawArrays(GL_TRIANGLES,first,3)","glVertexAttribPointer((GLuint)position,2,GL_FLOAT,GL_FALSE,2*sizeof(GLfloat),NULL)","glMapBufferRange(GL_ARRAY_BUFFER,0,sizeof(expected),GL_MAP_READ_BIT)","covered=(22*x+12*y+17<132)","verify_first_draw_store(&s,program,otherProgram,otherProgram,vao,vbo,(GLuint)position,0)","verify_first_draw_store(&s,program,otherProgram,program,vao,vbo,(GLuint)position,1)"])req(normalized.includes(op),"source "+op);
 for(const call of ["glBufferData(","glGenBuffers(","glVertexAttribPointer(","glDrawArrays(","glShaderSource(","glCompileShader(","glLinkProgram("])req(normalized.split(call).length===2,"single "+call);
 for(const call of ["glBufferSubData(","GL_MAP_WRITE_BIT","glCopyBufferSubData(","glFlushMappedBufferRange("])req(!normalized.includes(call),"forbidden "+call);
 req(eq(record.artifact,{id:16129371823,bytes:3905,zipSha256:"bfaa6ea2106d4b0365ba0bbd60d31185e150c6954a2d4085d77c7d56ed44c800",metadataMatchesUploadLog:true,independentDownloadHashVerified:false}),"artifact");
 const oracle={...prior.oracleSelfTest,negativeControlsRejected:733};delete oracle.sameBufferCapturedOffsetSwitchRequired;delete oracle.distinctReadbacksAndOffsetRestorationRequired;oracle.nonzeroFirstAndFixedCapturedPointerRequired=true;oracle.drawRangeSelectionAndRestorationRequired=true;
 req(Object.keys(record.oracleSelfTest).length===Object.keys(oracle).length&&Object.entries(oracle).every(([k,v])=>record.oracleSelfTest[k]===v),"self test");
 req(eq(record.inventorySelfTest,prior.inventorySelfTest),"inventory");
 return {run:record.run,nativeFields:86,sites:86,fullReads:2,exactBufferBytes:128,drawPointerChecks:3,stagePointerChecks:2,zeroFirstDraws:2,nonzeroFirstDraws:1,vertices:9,coveredPixels:31,clearedPixels:33,changedHash:hashes[2],pixelBytes:1536,disabledBytes:768,draws:3,arm64Acceptance:false};
}
function negatives(record,map,baseline,prior,source){
 let count=0;const mutate=(target,path,value)=>{const copy=JSON.parse(JSON.stringify(target==="record"?record:map));let o=copy;for(let i=0;i<path.length-1;i++)o=o[path[i]];o[path[path.length-1]]=value;let rejected=false;try{verify(target==="record"?copy:record,target==="map"?copy:map,baseline,prior,source);}catch{rejected=true;}if(!rejected)throw Error("accepted mutation "+path.join("."));count++;};
 for(const [k,v] of Object.entries(record.aggregate.application.native))mutate("record",["aggregate","application","native",k],v+1);
 for(const [k,v] of Object.entries(record.aggregate.application.outputQueries))mutate("record",["aggregate","application","outputQueries",k],v+1);
 for(const [k,v] of Object.entries(record.aggregate))if(typeof v==="boolean")mutate("record",["aggregate",k],!v);
 for(let i=0;i<map.expectedNativeValues.length;i++)mutate("map",["expectedNativeValues",i],map.expectedNativeValues[i]+1);
 for(let i=0;i<map.hashes.length;i++)mutate("map",["hashes",i],map.hashes[i]^1);
 for(let i=0;i<map.checks.length;i++)mutate("map",["checks",i,"expression"],"0");
 for(const key of ["vertexFirstDraw","programIsolation","bulkUpload","uniformElementColors"])for(const [k,v] of Object.entries(map[key]))mutate("map",[key,k],Array.isArray(v)?[]:typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const key of ["oracleSelfTest","artifact","inventorySelfTest"])for(const [k,v] of Object.entries(record[key]))mutate("record",[key,k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const k of ["run","job","sourceRevision"])mutate("record",[k],null);
 return count;
}
const record=JSON.parse(load("./evidence/47973858936.json")),map=JSON.parse(load("./evidence/batch155-diagnostic-sites.json")),baseline=JSON.parse(load("./x86_app_uniform_program_isolation/diagnostic_sites.json")),prior=JSON.parse(load("./evidence/47972588633.json")),source=load("./x86_app_vertex_first_draw/arm_texture_layers_probe.c");
console.log(JSON.stringify({...verify(record,map,baseline,prior,source),negativeControlsRejected:negatives(record,map,baseline,prior,source)},null,2));
