import {readFileSync} from "node:fs";
// Offline failure archive only, not new execution.
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
const expected={
  "run": 48072724950,
  "job": 147499547679,
  "regressionRun": 48072724742,
  "sourceRevision": "f76e9a1331a3991ae3541d451cc41277391f24f3",
  "evidenceKind": "source_parse_failure_before_emulator",
  "outcome": "unescaped_apostrophe_in_embedded_json",
  "workflowConclusion": "failure",
  "regressionConclusion": "success",
  "sourceSelfTestConclusion": "failure",
  "runtimeStepConclusion": "skipped",
  "aggregateArtifactCount": 0,
  "acceptance": {
    "sourceSelfTestPassed": false,
    "inventorySelfTestObserved": false,
    "emulatorExecuted": false,
    "matrixDeterminantAcceptance": false,
    "nativeArm64Acceptance": false,
    "gameplayAcceptance": false,
    "physicalPhonePairAcceptance": false,
    "batch195Acceptance": false,
    "batch206AcceptanceUnchanged": true
  },
  "sourceBlobs": {
    "python": "2b8a687d4e3cbca1c24f2ccd0ad7b65c088ffbcc",
    "c": "3e2fa2ecbc4dd9bc7fdfefac717af01030c36ec5",
    "java": "74b84ada63cd8d81435ecdb56c410ace751ccd69",
    "diagnosticMap": "b4c88255293bdd8843884ab7cb299b8f3be198cd"
  },
  "diagnostic": {
    "line": 388,
    "exception": "SyntaxError",
    "message": "unterminated string literal",
    "unescapedText": "omit cofactors' second terms",
    "actualNativeValuesObserved": false,
    "measuredPixelHash": null
  },
  "planned": {
    "hash": 3265076677,
    "covered": 25,
    "background": 39,
    "normal": 7,
    "swapped": 18
  },
  "pythonSnapshot": "    assert source_map[\"matrixDeterminantDraw\"]==json.loads('{\"stages\":[\"A-unit-W-original-color\",\"B-positive-W-matrix-determinant\",\"A-unit-W-original-color\"],\"initialVertices\":[-1,-1,1.125,-1,-1,1.125,-1,1.125,1.125,1.125,1.125,-1],\"bufferBytes\":48,\"usage\":\"GL_STATIC_DRAW\",\"capturedOffset\":0,\"vertexStride\":8,\"firstValues\":[0,0,0],\"drawnVertices\":18,\"drawPointerChecks\":3,\"stagePointerChecks\":2,\"storeStateChecks\":2,\"readAccess\":\"GL_MAP_READ_BIT\",\"readOrder\":[\"before-B\",\"after-B-before-A\"],\"readSizes\":[48,48],\"readDiagnosticSites\":[80,81],\"reads\":2,\"readBytes\":96,\"mapStateChecks\":2,\"unmaps\":2,\"unmappedChecks\":2,\"bindingChecks\":4,\"completionChecks\":2,\"retainedVboIdentity\":true,\"retainedVaoIdentity\":true,\"noBufferWritesOrPointerChangesAfterInitialization\":true,\"clearColor\":[16,64,128,240],\"changedReadIndex\":2,\"changedHash\":3265076677,\"extendedGates\":[29,31,64],\"noDrawHelperProgramRebind\":true,\"noNewBufferOrRelink\":true,\"sites\":[76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104],\"phase\":19,\"drawCounts\":[6,6,6],\"primitive\":\"GL_TRIANGLES\",\"scissorEnabled\":[false,false,false],\"preclearChecks\":3,\"drawStateChecks\":3,\"restoreChecks\":3,\"viewportRectangle\":[0,0,8,8],\"blendEnabled\":[false,false,false],\"fullMask\":[true,true,true,true],\"disabledDraws\":2,\"enabledDraws\":1,\"cullEnabled\":[false,false,false],\"coveredRowWidths\":[0,2,5,5,5,5,3,0],\"coveredPixels\":25,\"clearedPixels\":39,\"stencilEnabled\":[false,false,false],\"stencilFormat\":\"GL_DEPTH24_STENCIL8\",\"stencilBits\":8,\"seedRectangle\":[1,2,5,3],\"seedValues\":[46,208],\"seedClears\":2,\"seedStateChecks\":3,\"attachmentChecks\":2,\"stencilRetired\":1,\"stencilFunctions\":[\"GL_ALWAYS\",\"GL_ALWAYS\",\"GL_ALWAYS\"],\"stencilWriteMasks\":[255,255,255],\"stencilOps\":[\"GL_KEEP\",\"GL_KEEP\",\"GL_KEEP\"],\"seedOnlyScissor\":true,\"independentStencilReadback\":false,\"seedWriteMasks\":[255,255,255],\"expectedSeedValues\":[46,208],\"stencilValueMasks\":[255,255,255],\"frontRefs\":[0,0,0],\"backRefs\":[0,0,0],\"triangleWinding\":[\"CCW\",\"CW\"],\"frontCoveredPixels\":17,\"backCoveredPixels\":8,\"frontFace\":\"GL_CCW\",\"totalRequestedVertices\":18,\"noIntermediateRawStencilReadback\":true,\"depthBits\":24,\"depthAttachmentSharesStencilRenderbuffer\":true,\"depthSeedValues\":[0.25,0.75],\"depthSeedClearCalls\":2,\"depthSeedRectangle\":[1,2,5,3],\"depthFunction\":\"GL_LESS\",\"depthRange\":[0,1],\"depthSeedReadbackIndependent\":false,\"explicitAttachmentPoints\":[\"GL_DEPTH_ATTACHMENT\",\"GL_STENCIL_ATTACHMENT\"],\"packedAttachmentGateSites\":[90,97,98,99,100,101,102,103,104],\"packedAttachmentGatePhase\":9,\"priorCompositeConjunctsPreserved\":true,\"depthTestEnabledDuringPrimaryDraws\":[false,false,false],\"readDepthRange\":[0,1],\"stencilComparisonUsed\":false,\"drawCalls\":3,\"restoredScissorRectangle\":[0,0,8,8],\"vertexClipZExpression\":\"0.0\",\"rangeRestored\":[0,1],\"depthWriteMaskDuringPrimaryDraws\":[true,true,true],\"depthWriteMaskRestored\":true,\"polygonOffsetEnabled\":[false,false,false],\"polygonOffsetFactor\":0,\"polygonOffsetUnits\":0,\"shaderDepthOverride\":false,\"stencilStateRestored\":true,\"sharedTintBranchThreshold\":0.25,\"tintFirstRedByStage\":[0.12549019607843137,0.4392156862745098,0.12549019607843137],\"shaderDiscard\":false,\"vertexClipWExpression\":\"tint[0].r>0.25?1.75+0.5*position.x:1.0\",\"clipWByVertex\":[1.25,2.3125,1.25,1.25,2.3125,2.3125],\"projectedNdcByVertex\":[[-0.8,-0.8],[0.4864864864864865,-0.43243243243243246],[-0.8,0.9],[-0.8,0.9],[0.4864864864864865,0.4864864864864865],[0.4864864864864865,-0.43243243243243246]],\"allBVerticesStrictlyInsideHomogeneousClipVolume\":true,\"sampleCentersOnProjectedEdges\":0,\"independentProjectedGeometryReadback\":false,\"fragmentColorPredicate\":\"tint[0].r>0.25&&selected\",\"normalColor\":[112,48,176,208],\"swappedColor\":[176,48,112,208],\"normalPixels\":7,\"swappedPixels\":18,\"colorClassesByPixel\":[0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1,2,2,2,0,0,0,2,2,2,2,2,0,0,0,2,2,2,1,2,0,0,0,2,2,2,1,1,0,0,0,2,2,2,0,0,0,0,0,0,0,0,0,0,0,0],\"noColorSwapCounterfactualHash\":1877114053,\"allCoveredSwappedCounterfactualHash\":3133780933,\"countsDerivedFromExactPixelOracle\":true,\"vertexSuppliedVarying\":false,\"frontFaceByStage\":[\"GL_CCW\",\"GL_CCW\",\"GL_CCW\"],\"fragmentIntegerPrecision\":\"highp\",\"coordinateConversion\":\"int(gl_FragCoord.x),int(gl_FragCoord.y)\",\"fragmentFloatPrecision\":\"highp\",\"counterfactualOperations\":[\"add 2x2 cross products\",\"negate 2x2 determinant\",\"omit 2x2 off-diagonal term\",\"negate 3x3 determinant\",\"keep only positive Sarrus terms\",\"omit cofactors' second terms\",\"add middle cofactor instead of subtracting\"],\"counterfactualHashes\":[36785093,651949509,1939974341,2984819653,3767092165,3559848901,289165509],\"scoreExpression\":\"d2+d3\",\"selectionExpression\":\"score>=1\",\"scoreRange\":[-11,49],\"scoreThresholdCounts\":[7,3,15],\"valueRanges\":[[-12,6],[-11,59]],\"classificationDraws\":1,\"classificationRequestedVertices\":6,\"classificationStateChecks\":1,\"classificationDiagnosticSite\":96,\"matrixDeterminantSource\":\"int x=int(gl_FragCoord.x),y=int(gl_FragCoord.y);mat2 a=mat2(vec2(ivec2(x-3,y-3)),vec2(ivec2(y-2,x-2)));mat3 b=mat3(vec3(ivec3(x-2,y-3,1)),vec3(ivec3(2,x-y,y-2)),vec3(ivec3(y-3,1,x-3)));int d2=int(determinant(a));int d3=int(determinant(b));bool selected=d2+d3>=1;\",\"independentScalarScore\":\"d2+d3 using scalar products\",\"resultOrder\":[\"d2\",\"d3\"],\"independentRawMatrixDeterminantReadback\":false,\"inputMatrixDimensions\":[[2,2],[3,3]],\"inputColumnExpressions\":[[[\"x-3\",\"y-3\"],[\"y-2\",\"x-2\"]],[[\"x-2\",\"y-3\",\"1\"],[\"2\",\"x-y\",\"y-2\"],[\"y-3\",\"1\",\"x-3\"]]],\"determinantExpressions\":[\"int(determinant(a))\",\"int(determinant(b))\"],\"independentScalarExpressions\":[\"(x-3)*(x-2)-(y-3)*(y-2)\",\"(x-2)*(x-y)*(x-3)+2+(y-3)*(y-3)*(y-2)-(y-3)*(x-y)-2*(y-3)*(x-3)-(x-2)*(y-2)\"],\"cofactorAndSarrusCheckedCenters\":64,\"resultRangesAcrossAllCenters\":[[-20,20],[-38,179]],\"maximumAbsoluteEntry\":7,\"smallExactlyRepresentableIntegralEntries\":true,\"resultNegativeZeroPositiveCounts\":[[10,8,7],[7,1,17]],\"singularInputsIncluded\":true,\"inverseUsed\":false}')",
  "logExcerpts": [
    "  File \"/home/runner/work/BO/BO/qa/black-android-emulator/x86_app_matrix_determinant_draw/arm_texture_layers_probe.py\", line 388",
    "SyntaxError: unterminated string literal (detected at line 388)",
    "##[error]Process completed with exit code 1.",
    "##[warning]No files were found with the provided path: /home/runner/work/_temp/black-x86-app-matrix-determinant-draw/aggregate.json. No artifacts will be uploaded."
  ]
};
function verify(record,map,pinnedMap){
 const req=(ok,msg)=>{if(!ok)throw Error(msg)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 req(eq(record,expected),"exact bounded failure evidence");
 req(eq(map,pinnedMap),"exact diagnostic snapshot");
 const m=map.matrixDeterminantDraw,embedded=JSON.stringify(m),failedLine="    assert source_map[\"matrixDeterminantDraw\"]==json.loads('"+embedded+"')";
 req(record.pythonSnapshot===failedLine&&embedded.includes(record.diagnostic.unescapedText)&&record.diagnostic.unescapedText.includes("'")&&record.logExcerpts[1]==="SyntaxError: unterminated string literal (detected at line 388)"&&record.runtimeStepConclusion==="skipped"&&record.aggregateArtifactCount===0,"reconstruct unescaped Python literal");
 req(map.expectedNativeValues.length===96&&map.nativeFields.length===96&&map.checks.length===104&&map.queryFields.length===46&&map.hashes[2]===record.planned.hash&&m.changedHash===record.planned.hash&&m.coveredPixels===25&&m.clearedPixels===39&&m.normalPixels===7&&m.swappedPixels===18&&record.diagnostic.measuredPixelHash===null,"planned values only");
 return {run:record.run,failedLine:388,actualEmulatorRuns:0,artifactCount:0,matrixDeterminantAcceptance:false,plannedHashNotObserved:record.planned.hash};
}
function negatives(record,map,pinnedMap){
 let count=0;const mutate=(target,path,value)=>{const c=JSON.parse(JSON.stringify(target==="record"?record:map));let o=c;for(let i=0;i<path.length-1;i++)o=o[path[i]];o[path.at(-1)]=value;let rejected=false;try{verify(target==="record"?c:record,target==="map"?c:map,pinnedMap);}catch{rejected=true;}if(!rejected)throw Error("accepted "+path.join("."));count++;};
 const walk=(value,path)=>{if(value!==null&&typeof value==="object"){for(const [k,v] of Object.entries(value))walk(v,[...path,k]);}else mutate("record",path,value===null?false:typeof value==="boolean"?!value:typeof value==="number"?value+1:"changed");};walk(record,[]);
 for(let i=0;i<map.checks.length;i++)mutate("map",["checks",i,"expression"],"0");
 for(let i=0;i<map.expectedNativeValues.length;i++)mutate("map",["expectedNativeValues",i],map.expectedNativeValues[i]+1);
 for(let i=0;i<map.hashes.length;i++)mutate("map",["hashes",i],map.hashes[i]+1);
 for(const [k,v] of Object.entries(map.matrixDeterminantDraw))mutate("map",["matrixDeterminantDraw",k],Array.isArray(v)?[]:typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 return count;
}

const record=JSON.parse(load("./evidence/48072724950.json")),map=JSON.parse(load("./evidence/batch207-first-diagnostic-sites.json")),pinnedMap=JSON.parse(load("./x86_app_matrix_determinant_draw/diagnostic_sites.json"));
console.log(JSON.stringify({...verify(record,map,pinnedMap),negativeControlsRejected:negatives(record,map,pinnedMap)},null,2));
