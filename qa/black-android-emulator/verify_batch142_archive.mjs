import { readFileSync } from "node:fs";
// Batch142 archive-only independent reconstruction; no runtime or authenticity claim.
const load=path=>readFileSync(new URL(path,import.meta.url),"utf8");
function verify(record,map,baseline,source){
 const req=(x,m)=>{if(!x)throw Error(m)},eq=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
 const a=record.aggregate,n=a.application.native,q=a.application.outputQueries;
 req(record.run===47955758147&&record.job===147105195972&&record.sourceRevision==="0883cd3bee74d878e57ff598d09ddb55aca072e5"&&a.sourceRevision===record.sourceRevision&&a.run===String(record.run),"provenance");
 req(a.schema===1&&a.evidenceKind==="owned_single_x86_64_app_native_x86_64_shader_source_segments"&&a.outcome==="x86_64_app_shader_source_segments_and_uniform_pixels_native_guest_verified","identity");
 const falseFlags="gameApkBuilt gameApkInstalled privateAssetsUsed externalProbeTargets sharedGameplayVerified physicalPhonePairVerified nativeArm64Verified vulkanPresentationVerified physicalDisplayVerified screenshotsRetained nativeWindowPresentationVerified physicalGpuVerified crossContextSharingVerified generalEs3CompatibilityVerified gameTextureLayerPathTested rawGlNamesRetained rawPixelBytesRetained arm64InstallAttempted installedArm64AbiSelected translatedArm64ShaderSourceSegmentsVerified nativeArmGuestBootVerified fragmentQueriesMatchDeclaredAndAbsent rawInstrumentationOutputRetained translationPerformanceVerified rawProcessIdsRetained nativeArrayLayerStorageVerified nativeLayerAttachmentSwitchingVerified nativeSelectiveLayerUpdateVerified nativeArraySamplerPixelsVerified nativeTextureLayerRetirementVerified arbitraryVertexFormatsVerified arrayMipmappingVerified arrayFilteringVerified textureLayerPerformanceVerified translationAdvertisementVerified".split(" ");
 const trueFlags="syntheticApkBuilt syntheticApkInstalled nativeEs3PbufferContextVerified shaderSourceSegmentsResourceRetirementVerified appResultObserved probeCompleted instrumentationDiagnosticEnabled nativeX86GuestAdmissionVerified x86InstallAttempted installedX86AbiSelected nativeX86UniformDrivenOutputBehaviorVerified nativeX86ShaderSourceSegmentsVerified uniformUpdateAndDisabledTargetPixelsVerified uniformQueriesMatch attributeQueriesMatch allSixQueriesObserved allSixQueriesNoError activeUniformEnumerationMatches activeAttributeEnumerationMatches uniformArrayLocationsMatch accelerationUsable installSuccessMarker instrumentationTransportExitZero checkpointReportConsistent".split(" ");
 for(const k of falseFlags)req(a[k]===false,"scope "+k);
 for(const k of trueFlags)req(a[k]===true,"required "+k);
 const batches=[75,...Array.from({length:49},(_,i)=>93+i)];
 const actual=Object.keys(a).filter(k=>/^batch\d+.*(?:AcceptanceUnchanged|AcceptanceRemainsFalse)$/.test(k));
 req(eq([...new Set(actual.map(k=>Number(k.match(/^batch(\d+)/)[1])))].sort((x,y)=>x-y),batches)&&actual.every(k=>a[k]===true),"prior acceptance boundaries");
 req(a.emulatorVersion==="37.3.10"&&a.emulatorProvisionExitCode===0&&a.runtimeDiagnostic.runtimeBannerVersion==="37.3.10"&&a.libpulseRepair.verified===true&&a.guestIdentity.abi==="x86_64"&&a.guestIdentity.kernel==="x86_64"&&a.guestIdentity.api===35&&a.guestIdentity.bootRuntimeMatches===true,"guest");
 req(a.packageIdentity.elfMachine===62&&a.packageIdentity.elfClassBits===64&&a.packageIdentity.elfType===3&&a.packageIdentity.nativeLibraryEntries===1&&a.packageIdentity.eglGles3DependenciesVerified===true&&/^[0-9a-f]{64}$/.test(a.packageIdentity.librarySha256)&&/^[0-9a-f]{64}$/.test(a.packageIdentity.apkSha256),"package identity");
 req(a.installExitCode===0&&a.packageAbiQueryExitCode===0&&a.ndkInventory.after.state==="present"&&a.ndkInventory.after.revisionMatches===true&&a.ndkInventory.after.compilerExecutable===true&&a.publicSdkInventory.finalInventory["system-images;android-35;google_apis;x86_64"].initialDataLayout==="official_empty_data_marker"&&a.publicSdkInventory.previousBundledInstallRepeated===false,"SDK");
 req(a.application.outcome==="pass"&&a.application.identityVerified===true&&a.application.libraryLoaded===true&&a.application.javaCallerRetained===true&&a.application.nativeDiagnostic===null&&a.application.lastCompletedPhase===29&&eq(a.application.trace,Array.from({length:29},(_,i)=>i+1)),"application");
 const st=a.instrumentationStatus;req(a.instrumentationResultCode===-1&&st.reportMarkerCategory==="single_candidate"&&st.completionCodeCategory==="success"&&st.checkpointSequenceValid===true&&st.checkpointCount===33&&st.lastCheckpoint===32&&st.lastNativePhase===29&&st.processCrashMarkerObserved===false&&st.instrumentationFailedMarkerObserved===false&&st.rawOutputRetained===false,"checkpoints");
 const fnv=color=>{let v=2166136261;for(let i=0;i<256;i++)v=Math.imul(v^color[i%4],16777619)>>>0;return v;};
 const A=[32,96,160,224],B=[112,48,176,208],guard=[8,40,72,104];
 const colors=[A,B,A].flatMap(x=>[x,guard]),hashes=colors.map(fnv);
 req(eq(map.expectedColors,colors)&&eq(map.hashes,hashes)&&eq(map.readAttachmentSequence,colors.map((_,i)=>i%2)),"pixel oracle");
 const expected=Object.fromEntries(baseline.nativeFields.map((k,i)=>[k,baseline.expectedNativeValues[i]]));
 Object.assign(expected,{sourceSubmitCalls:2,sourceExplicitSegments:4,sourceZeroSegments:2,sourceNulSegments:2,sourceInputUnchangedChecks:2,sourceOverwrittenBuffers:8,sourceExactReads:4,sourceLengthChecks:4,sourceStorageGuardChecks:4,sourceLengthGuardChecks:4,sourceExactBytes:500,sourcePreCompileStateChecks:2});
 for(let i=0;i<6;i++){expected["read"+i+"Matches"]=256;expected["read"+i+"Hash"]=hashes[i];}
 req(Object.keys(expected).length===82&&Object.keys(n).length===82&&map.nativeFields.length===82&&new Set(map.nativeFields).size===82&&map.expectedNativeValues.length===82,"native count");
 for(let i=0;i<map.nativeFields.length;i++){const k=map.nativeFields[i];req(Object.hasOwn(expected,k)&&n[k]===expected[k]&&map.expectedNativeValues[i]===expected[k],"native "+k);}
 req(eq(map.queryFields,baseline.queryFields)&&Object.keys(q).length===46,"query shape");
 const queries=[2,1,1,1,3,1,1,1,1,1,1,1,2,1,1,1,1,1,1,1,1,1,2,1,1,2,1,1,1,1,1,1,1,1,1,3,1,1,2,1,1,3,1,1,1,1];
 map.queryFields.forEach((k,i)=>req(q[k]===queries[i],"query "+k));
 req(map.baselineBatch126CBlob==="7753f9abb08b3c7ae5935a6065d680d16586a4af"&&map.checks.length===83&&new Set(map.checks.map(x=>x.id)).size===83,"site shape");
 for(const c of baseline.checks){if(c.id===64)continue;req(eq(map.checks.find(x=>x.id===c.id),c),"retained site "+c.id);}
 const normalized=source.replace(/\s+/g,"");
 for(const c of map.checks)req(normalized.includes("require_check("+c.id+","+c.expression+")"),"source gate "+c.id);
 req(eq(map.shaderSourceSegments,{"sourceLengths":[100,150],"submittedShaders":2,"segmentsPerShader":4,"lengths":[17,0,11,-1],"positiveExplicitSegments":4,"zeroLengthSegments":2,"nulTerminatedSegments":2,"poisonExcludedFromExplicitSegments":true,"inputBuffersUnchangedChecks":2,"overwrittenBuffers":8,"overwriteBeforeCompile":true,"sourceReadsBeforeAndAfterCompile":4,"exactSourceBytes":500,"sourceLengthChecks":4,"storageGuards":4,"lengthGuards":4,"preCompileStateChecks":2,"fullStorageBytes":512,"lengthGuardBefore":-7,"lengthGuardAfter":-9,"storageCanary":90,"noAdditionalCompileOrLink":true,"sites":[76,77,78,79,80,81,82,83],"phases":[11,12]}),"source segment map");
 req(eq(map.programIsolation,baseline.programIsolation)&&eq(map.bulkUpload,baseline.bulkUpload)&&eq(map.uniformElementColors,baseline.uniformElementColors),"retained array oracle");
 const order=["constGLintlengths[4]={17,0,11,-1};","glShaderSource(sh,4,pieces,lengths);","dest[j]='!';","verify_submitted_source(s,sh,source,expectedLength);","glCompileShader(sh);","verify_submitted_source(s,sh,source,expectedLength);"];let last=-1;for(const op of order){const index=normalized.indexOf(op,last+1);req(index>last,"source order "+op);last=index+op.length-1;}
 req(normalized.split("glShaderSource(").length===2&&normalized.split("glCompileShader(").length===2&&normalized.split("verify_submitted_source(s,sh,source,expectedLength);").length===3,"submission call counts");
 req(normalized.includes("memcpy(storage[0],source,17);storage[0][18]=0;")&&normalized.includes("storage[1][0]='!';storage[1][1]=0;")&&normalized.includes("memcpy(storage[2],source+17,11);storage[2][12]=0;")&&normalized.includes("memcpy(storage[3],source+28,expectedLength-28+1);"),"segment content");
 req(!source.slice(source.indexOf("static void draw_case("),source.indexOf("\n}",source.indexOf("static void draw_case("))).includes("glUseProgram("),"draw rebind");
 req(eq(record.artifact,{"id":16120742814,"bytes":3769,"zipSha256":"05c609010ac4a81a7e2075c196e1ad6d543249687f6298fe70ff81719c01530f","metadataMatchesUploadLog":true,"independentDownloadHashVerified":false}),"artifact metadata");
 req(eq(record.oracleSelfTest,{"oracleSelfTestPassed":true,"negativeControlsRejected":705,"queryCategoryCombinationsChecked":4096,"validControlCombinations":48,"fragmentExactWithValidControls":3,"twoDistinctProgramObjectsAndVertexBufferRequired":true,"batch126SourcePinned":true,"explicitMixedLengthSegmentsRequired":true,"inputCopyBeforeCompileRequired":true,"exactSourceBeforeAfterCompileAndGuardsRequired":true,"retainedArraysAndBindingWithoutDrawRebindRequired":true,"activeInterfaceEnumerationRequired":true,"enumerationNegativePrefixesChecked":42,"enumeratedNameRequeryRequired":true,"arrayLocationCombinationsChecked":256,"validArrayLocationCombinations":2,"arrayElementIsolationRequired":true,"bulkUniformCountTwoRequired":true,"bulkReadbacksBothElementsRequired":true,"sameShaderAttachmentIdentityRequired":true,"independentSecondProgramLocationsRequired":true,"currentAndInactiveProgramBothElementReadbacksRequired":true,"noUploadOnReturnRequired":true,"abaPixelOracleRequired":true,"pixelOracleIndependentOfFragmentQueryMatch":true,"partialNotPromoted":true}),"self test exact");
 const inv=record.inventorySelfTest;req(inv.inventoryOraclePassed===true&&inv.noBundledRetry===true&&inv.incompletePackageRejected===true&&inv.missingPackageFailureStops===true&&inv.rawSdkOutputRetained===false&&inv.initialDataLayoutOraclePassed===true&&inv.missingOrAmbiguousDataRejected===true,"inventory");
 return {run:record.run,nativeFields:82,sites:83,sourceSubmitCalls:2,explicitSegments:4,zeroSegments:2,nulSegments:2,overwrittenBuffers:8,sourceExactReads:4,sourceExactBytes:500,pixelBytes:1536,disabledBytes:768,draws:3,arm64Acceptance:false};
}
function negatives(record,map,baseline,source,verify){
 let count=0;const mutate=(target,path,value)=>{const copy=JSON.parse(JSON.stringify(target==="record"?record:map));let o=copy;for(let i=0;i<path.length-1;i++)o=o[path[i]];o[path[path.length-1]]=value;let rejected=false;try{verify(target==="record"?copy:record,target==="map"?copy:map,baseline,source);}catch{rejected=true;}if(!rejected)throw Error("accepted mutation "+path.join("."));count++;};
 for(const [k,v] of Object.entries(record.aggregate.application.native))mutate("record",["aggregate","application","native",k],v+1);
 for(const [k,v] of Object.entries(record.aggregate.application.outputQueries))mutate("record",["aggregate","application","outputQueries",k],v+1);
 for(const [k,v] of Object.entries(record.aggregate))if(typeof v==="boolean")mutate("record",["aggregate",k],!v);
 for(let i=0;i<map.expectedNativeValues.length;i++)mutate("map",["expectedNativeValues",i],map.expectedNativeValues[i]+1);
 for(let i=0;i<map.hashes.length;i++)mutate("map",["hashes",i],map.hashes[i]^1);
 for(let i=0;i<map.checks.length;i++)mutate("map",["checks",i,"expression"],"0");
 for(const key of ["shaderSourceSegments","programIsolation","bulkUpload","uniformElementColors"])for(const [k,v] of Object.entries(map[key]))mutate("map",[key,k],Array.isArray(v)?[]:typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const key of ["oracleSelfTest","artifact"])for(const [k,v] of Object.entries(record[key]))mutate("record",[key,k],typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 for(const k of ["run","job","sourceRevision"])mutate("record",[k],null);
 return count;
}
const record=JSON.parse(load("./evidence/47955758147.json")),map=JSON.parse(load("./evidence/batch142-diagnostic-sites.json")),baseline=JSON.parse(load("./x86_app_uniform_program_isolation/diagnostic_sites.json")),source=load("./x86_app_shader_source_segments/arm_texture_layers_probe.c");
const result=verify(record,map,baseline,source);
console.log(JSON.stringify({...result,negativeControlsRejected:negatives(record,map,baseline,source,verify)},null,2));
