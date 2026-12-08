import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48096032342.json"));
const expected={
  "run": 48096032342,
  "job": 147582263098,
  "sourceRevision": "e2bd3cf8ed475cb8a000898312514a93f28ee774",
  "workflowConclusion": "success",
  "regressionRun": 48096032175,
  "regressionConclusion": "success",
  "selfTest": {
    "aptExecuted": false,
    "fixtureAssertions": 15,
    "resolverParserSelfTestPassed": true
  },
  "aggregate": {
    "actualLoaderResolutionVerified": false,
    "aptCacheRefreshed": false,
    "commandStatus": "completed",
    "emulatorExecuted": false,
    "evidenceKind": "fresh_host_readonly_apt_resolver_simulation",
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "nativeArm64Verified": false,
    "noDownloadRequested": true,
    "nonRoot": true,
    "outcome": "simulation_observed",
    "packageDownloadabilityVerified": false,
    "packageInstallAttempted": false,
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawCommandOutputRetained": false,
    "run": "48096032342",
    "schema": 1,
    "sdkProvisionAttempted": false,
    "shaderExecuted": false,
    "sharedGameplayVerified": false,
    "simulationRequested": true,
    "solver": {
      "actionCounts": null,
      "actionLinesConsistent": false,
      "exitCode": 100,
      "failureCategory": "unclassified",
      "localResolutionPlanObserved": false,
      "summary": null,
      "targetAction": "unknown",
      "targetPlannedVersion": null
    },
    "sourceRevision": "e2bd3cf8ed475cb8a000898312514a93f28ee774",
    "targetPackage": "libpulse0:amd64"
  },
  "artifact": {
    "id": 16183718603,
    "name": "black-readonly-resolver-simulation-aggregate",
    "sizeBytes": 681,
    "digest": "sha256:062e6d668f3290655c1df0f7c53a456d6a610dd99701d377044029be09d16238",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "resolver": "21d1f8c7e3097d1b7ff43c225e81e22d3efd4085",
    "workflow": "b583cbc0585882e7d26b5e1a5fe96af6192ba072"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact retained resolver observation");
 const a=r.aggregate,s=a.solver;
 req(a.simulationRequested===true&&a.noDownloadRequested===true&&a.nonRoot===true&&a.commandStatus==="completed"&&a.outcome==="simulation_observed","bounded simulation only");
 req(r.selfTest.fixtureAssertions===15&&r.selfTest.aptExecuted===false&&r.selfTest.resolverParserSelfTestPassed===true,"parser fixture scope");
 for(const k of ["actualLoaderResolutionVerified","aptCacheRefreshed","emulatorExecuted","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageDownloadabilityVerified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawCommandOutputRetained","sdkProvisionAttempted","shaderExecuted","sharedGameplayVerified"])req(a[k]===false,"no promotion "+k);
 req(s.exitCode===100&&s.failureCategory==="unclassified"&&s.localResolutionPlanObserved===false&&s.actionLinesConsistent===false&&s.actionCounts===null&&s.summary===null&&s.targetAction==="unknown"&&s.targetPlannedVersion===null,"no valid dependency plan");
}
verify(record);
const bytes=read("./runtime_resolver_simulation/resolver.py");
req(createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex")===record.sourceBlobs.resolver,"source pin");
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,solverExitCode:100,localResolutionPlanObserved:false,historicalRootCauseVerified:false,shaderAcceptance:false}));
