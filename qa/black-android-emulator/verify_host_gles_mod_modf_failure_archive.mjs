import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48098348447.json"));
const expected={
  "run": 48098348447,
  "job": 147590535730,
  "sourceRevision": "4aeb1ad87c53e83a90c1baa4aa52593bc35b9b8e",
  "workflowConclusion": "failure",
  "regressionRun": 48098348416,
  "regressionConclusion": "success",
  "selfTest": {
    "expectedHashes": [
      "4500c9191c7435d7f11142f738cea72c0646615ef7468f217fb4d20606657c66",
      "a2df183dd33681c94a8b07f914fda6d3c2c60d1d942b5b648b3ced6556c156d8"
    ],
    "expectedIntComponents": 512,
    "expectedPixelsPerAttachment": 64,
    "hostGlesExecuted": false,
    "oracleSelfTestPassed": true
  },
  "aggregate": {
    "androidShaderExecuted": false,
    "drawCalls": 0,
    "eglCleanupError": null,
    "eglCleanupSucceeded": null,
    "eglVersion": null,
    "emulatorExecuted": false,
    "evidenceKind": "host_mesa_software_gles3_mod_modf",
    "glCleanupError": null,
    "glError": null,
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "hostModModfVerified": false,
    "librariesLoaded": false,
    "nativeArm64Verified": false,
    "outcome": "preinstalled_egl_or_gles_unavailable",
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "programLinked": false,
    "rawDriverStringsRetained": false,
    "readbacks": [],
    "rendererClass": null,
    "run": "48098348447",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "shaderStagesCompiled": 0,
    "sharedGameplayVerified": false,
    "signedIntegerAttachments": 0,
    "softwareEs3ContextVerified": false,
    "sourceRevision": "4aeb1ad87c53e83a90c1baa4aa52593bc35b9b8e",
    "stage": "library_admission"
  },
  "artifact": {
    "id": 16182424923,
    "name": "black-host-gles-mod-modf-aggregate",
    "sizeBytes": 636,
    "digest": "sha256:aca9495203f0105dcf2704a32a15ade00a64173b3132072647eb851a7cc57710",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "python": "7d96476315bd57a72255d4dc7e3c7342397f4b48",
    "vertex": "2972a46599f8380bff29b683d631e5dab58c513f",
    "fragment": "1f3161e65dd38a61c321163d15f0d00980592a3e",
    "workflow": "be04019863f9c09c49509e46029fa95472d92ce4"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const blob=b=>createHash("sha1").update("blob "+b.length+"\0").update(b).digest("hex");
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact bounded failure");
 const a=r.aggregate,s=r.selfTest;
 req(r.workflowConclusion==="failure"&&r.regressionConclusion==="success"&&a.stage==="library_admission"&&a.outcome==="preinstalled_egl_or_gles_unavailable","library admission failure");
 req(s.oracleSelfTestPassed===true&&s.hostGlesExecuted===false&&s.expectedIntComponents===512&&s.expectedPixelsPerAttachment===64&&s.expectedHashes.length===2,"expected oracle only");
 for(const k of ["androidShaderExecuted","emulatorExecuted","guestBootObserved","historicalRootCauseVerified","hostModModfVerified","librariesLoaded","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","programLinked","rawDriverStringsRetained","sdkProvisionAttempted","sharedGameplayVerified","softwareEs3ContextVerified"])req(a[k]===false,"no promotion "+k);
 req(a.drawCalls===0&&a.shaderStagesCompiled===0&&a.signedIntegerAttachments===0&&a.readbacks.length===0,"no actual readback");
 for(const k of ["eglCleanupError","eglCleanupSucceeded","eglVersion","glCleanupError","glError","rendererClass"])req(a[k]===null,"unobserved "+k);
}
verify(record);
for(const [path,key] of [["probe.py","python"],["probe.vert","vertex"],["probe.frag","fragment"]])req(blob(read("./host_gles_mod_modf/"+path))===record.sourceBlobs[key],"source pin "+key);
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);
const extra=JSON.parse(JSON.stringify(record));extra.aggregate.readbacks.push({attachment:0,mismatchedComponents:0});
let rejected=false;try{verify(extra);}catch{rejected=true;}req(rejected,"fabricated readback");negatives++;
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,hostShaderAcceptance:false,androidShaderAcceptance:false,measuredReadbacks:0}));
