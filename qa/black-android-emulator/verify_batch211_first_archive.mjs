import {readFileSync} from "node:fs";
// Offline failure archive only, not new execution.
const load=p=>readFileSync(new URL(p,import.meta.url),"utf8");
const expected={
  "run": 48081992254,
  "job": 147532261229,
  "regressionRun": 48081992016,
  "sourceRevision": "3b36cb00d98f6e8ada49e83d0b6856905fce28e8",
  "evidenceKind": "source_self_test_failure_before_emulator",
  "outcome": "exception_module_shadowed_by_clamped_integer",
  "workflowConclusion": "failure",
  "regressionConclusion": "success",
  "sourceSelfTestConclusion": "failure",
  "runtimeStepConclusion": "skipped",
  "aggregateArtifactCount": 0,
  "acceptance": {
    "sourceSelfTestPassed": false,
    "emulatorExecuted": false,
    "stepSmoothstepAcceptance": false,
    "nativeArm64Acceptance": false,
    "gameplayAcceptance": false,
    "physicalPhonePairAcceptance": false,
    "batch207FirstAttemptAcceptance": false,
    "batch195Acceptance": false,
    "batch210AcceptanceUnchanged": true
  },
  "sourceBlobs": {
    "python": "3f481ce44464df28c5a10d1ff1c55eb8eb2a7c72",
    "c": "e890ef13d8a97d2b7c5ba0b36b351e51d556ccee",
    "java": "35ab691e1958a25cedf8e33cba357f714b6ddb53",
    "diagnosticMap": "96e484bc7850ee59c02c98c10f4292cd8da00102"
  },
  "inventorySelfTest": {
    "inventoryOraclePassed": true,
    "noBundledRetry": true,
    "incompletePackageRejected": true,
    "missingPackageFailureStops": true,
    "rawSdkOutputRetained": false,
    "initialDataLayoutOraclePassed": true,
    "missingOrAmbiguousDataRejected": true
  },
  "diagnostic": {
    "moduleAliasLine": 19,
    "shadowAssignmentLine": 314,
    "exceptionHandlerLine": 502,
    "variable": "w",
    "initialExpectedRejection": "direct_wlan.Blocked: interface_query_shape_or_phase",
    "terminalException": "AttributeError: 'int' object has no attribute 'Blocked'",
    "measuredPixelHash": null,
    "actualNativeValuesObserved": false
  },
  "planned": {
    "hash": 1006110917,
    "covered": 25,
    "background": 39,
    "normal": 9,
    "swapped": 16
  },
  "pythonSnapshot": {
    "19": "w=prior.w",
    "314": "        nx,ny,nz=a;u,w0,w=map(clamp,a)",
    "316": "        assert value_score==9*(nx>=0)-12*(ny>=2)+15*(nz>=4)+u*u*(6-u)-w0*w0*(6-w0)+w*w*(6-w)",
    "330": "    assert step_counts==[[6,6,13],[12,5,8],[18,3,4]] and smooth_counts==[[12,5,4,4,0],[7,5,5,5,3],[8,3,4,3,7]] and domain_counts==[[6,6,13,0,0],[2,5,15,3,0],[5,3,10,3,4]]",
    "338": "    assert fnv(class_image(classes))==1006110917 and fnv(class_image([1 if k else 0 for k in classes]))==1877114053 and fnv(class_image([2 if k else 0 for k in classes]))==3133780933",
    "341": "    assert [fnv(img) for img in images]==[v[f\"read{i}Hash\"] for i in range(6)]",
    "500": "    for x in cases:",
    "501": "        try:r,code=parse_result(output(x))",
    "502": "        except w.Blocked:rejected+=1",
    "503": "        else:assert not full_pass(r,code);rejected+=1",
    "506": "        except w.Blocked:rejected+=1"
  },
  "logExcerpts": [
    "Traceback (most recent call last):",
    "  File \"/home/runner/work/BO/BO/qa/black-android-emulator/x86_app_step_smoothstep_draw/arm_texture_layers_probe.py\", line 501, in self_test",
    "    try:r,code=parse_result(output(x))",
    "               ^^^^^^^^^^^^^^^^^^^^^^^",
    "  File \"/home/runner/work/BO/BO/qa/black-android-emulator/x86_app_step_smoothstep_draw/arm_texture_layers_probe.py\", line 217, in parse_result",
    "    r=validate(json.loads(items[0],object_pairs_hook=n.strict_pairs));code=int(codes[0])",
    "      ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^",
    "  File \"/home/runner/work/BO/BO/qa/black-android-emulator/x86_app_step_smoothstep_draw/arm_texture_layers_probe.py\", line 161, in validate",
    "    need(query_diagnostic_consistent(r[\"outputQueries\"],phase,diag,native),\"interface_query_shape_or_phase\")",
    "  File \"/home/runner/work/BO/BO/qa/black-android-emulator/surface_lifecycle/surface_probe.py\", line 39, in need",
    "    raise w.Blocked(reason)",
    "direct_wlan.Blocked: interface_query_shape_or_phase",
    "",
    "During handling of the above exception, another exception occurred:",
    "",
    "Traceback (most recent call last):",
    "  File \"/home/runner/work/BO/BO/qa/black-android-emulator/x86_app_step_smoothstep_draw/arm_texture_layers_probe.py\", line 716, in <module>",
    "    self_test()",
    "  File \"/home/runner/work/BO/BO/qa/black-android-emulator/x86_app_step_smoothstep_draw/arm_texture_layers_probe.py\", line 502, in self_test",
    "    except w.Blocked:rejected+=1",
    "           ^^^^^^^^^",
    "AttributeError: 'int' object has no attribute 'Blocked'",
    "##[error]Process completed with exit code 1.",
    "##[warning]No files were found with the provided path: /home/runner/work/_temp/black-x86-app-step-smoothstep-draw/aggregate.json. No artifacts will be uploaded."
  ]
};
function verify(record,map,pinnedMap){
 const req=(ok,msg)=>{if(!ok)throw Error(msg)},eq=(a,b)=>JSON.stringify(a)===JSON.stringify(b);
 req(eq(record,expected),"exact bounded failure evidence");
 req(eq(map,pinnedMap),"exact diagnostic snapshot");
 const s=record.pythonSnapshot,m=map.stepSmoothstepDraw;
 req(s[19]==="w=prior.w"&&s[314].includes("u,w0,w=map(clamp,a)")&&s[316].includes("w*w*(6-w)")&&s[502].includes("except w.Blocked")&&record.logExcerpts.includes("direct_wlan.Blocked: interface_query_shape_or_phase")&&record.logExcerpts.includes(record.diagnostic.terminalException),"module alias shadowing");
 req(record.acceptance.sourceSelfTestPassed===false&&record.runtimeStepConclusion==="skipped"&&record.aggregateArtifactCount===0&&record.diagnostic.measuredPixelHash===null&&record.inventorySelfTest.inventoryOraclePassed===true,"failure scope");
 req(map.expectedNativeValues.length===96&&map.nativeFields.length===96&&map.checks.length===104&&map.queryFields.length===46&&map.hashes[2]===record.planned.hash&&m.changedHash===record.planned.hash&&m.coveredPixels===25&&m.clearedPixels===39&&m.normalPixels===9&&m.swappedPixels===16,"planned values only");
 return {run:record.run,shadowAssignmentLine:314,failedHandlerLine:502,actualEmulatorRuns:0,artifactCount:0,stepSmoothstepAcceptance:false,plannedHashNotObserved:record.planned.hash};
}
function negatives(record,map,pinnedMap){
 let count=0;const mutate=(target,path,value)=>{const c=JSON.parse(JSON.stringify(target==="record"?record:map));let o=c;for(let i=0;i<path.length-1;i++)o=o[path[i]];o[path.at(-1)]=value;let rejected=false;try{verify(target==="record"?c:record,target==="map"?c:map,pinnedMap);}catch{rejected=true;}if(!rejected)throw Error("accepted "+path.join("."));count++;};
 const walk=(value,path)=>{if(value!==null&&typeof value==="object"){for(const [k,v] of Object.entries(value))walk(v,[...path,k]);}else mutate("record",path,value===null?false:typeof value==="boolean"?!value:typeof value==="number"?value+1:"changed");};walk(record,[]);
 for(let i=0;i<map.checks.length;i++)mutate("map",["checks",i,"expression"],"0");
 for(let i=0;i<map.expectedNativeValues.length;i++)mutate("map",["expectedNativeValues",i],map.expectedNativeValues[i]+1);
 for(let i=0;i<map.hashes.length;i++)mutate("map",["hashes",i],map.hashes[i]+1);
 for(const [k,v] of Object.entries(map.stepSmoothstepDraw))mutate("map",["stepSmoothstepDraw",k],Array.isArray(v)?[]:typeof v==="boolean"?!v:typeof v==="number"?v+1:"wrong");
 return count;
}

const record=JSON.parse(load("./evidence/48081992254.json")),map=JSON.parse(load("./evidence/batch211-first-diagnostic-sites.json")),pinnedMap=JSON.parse(load("./x86_app_step_smoothstep_draw/diagnostic_sites.json"));
console.log(JSON.stringify({...verify(record,map,pinnedMap),negativeControlsRejected:negatives(record,map,pinnedMap)},null,2));
