import {readFileSync} from "node:fs";
import {createHash} from "node:crypto";
// Exact retained bounded aggregate, not new execution or proof of provenance.
const read=p=>readFileSync(new URL(p,import.meta.url));
const record=JSON.parse(read("./evidence/48094079851.json"));
const expected={
  "run": 48094079851,
  "job": 147575325826,
  "sourceRevision": "a3c481e5a606d68c08b9c2a535206191b707031c",
  "workflowConclusion": "success",
  "regressionRun": 48094079727,
  "regressionConclusion": "success",
  "selfTest": {
    "fixtureAssertions": 12,
    "hostCommandsExecuted": false,
    "inventoryParserSelfTestPassed": true
  },
  "aggregate": {
    "actualLoaderResolutionVerified": false,
    "aptCacheRefreshed": false,
    "emulatorExecuted": false,
    "emulatorVersionCommandExecuted": false,
    "evidenceKind": "fresh_host_readonly_emulator_dependency_inventory",
    "guestBootObserved": false,
    "historicalRootCauseVerified": false,
    "hostMachine": "x86_64",
    "kvmInventory": {
      "accelerationTested": false,
      "characterDeviceObserved": true,
      "opened": false,
      "readAccessCheck": false,
      "writeAccessCheck": false
    },
    "nativeArm64Verified": false,
    "outcome": "read_only_inventory_observed",
    "packageInstallAttempted": false,
    "packageInventory": {
      "dpkg": {
        "exitCode": 1,
        "installedVersion": null,
        "packageState": "unknown",
        "status": "completed"
      },
      "loaderCache": {
        "exactSonameEntries": 0,
        "exitCode": 0,
        "explicitX86_64Entries": 0,
        "status": "completed"
      },
      "localAptCache": {
        "candidateExplicitNone": false,
        "candidateVersion": "1:16.1+dfsg1-2ubuntu10.1",
        "exitCode": 0,
        "installedExplicitNone": true,
        "installedVersion": null,
        "status": "completed"
      }
    },
    "permissionsChanged": false,
    "physicalPhonePairVerified": false,
    "privateAssetsUsed": false,
    "rawCommandOutputRetained": false,
    "run": "48094079851",
    "schema": 1,
    "sdkInventory": {
      "launcher": {
        "dynamicSection": null,
        "elf64LittleEndianMachine": null,
        "executableBitAccessible": null,
        "fileState": "absent"
      },
      "packageRevision": null,
      "packageRevisionState": "absent",
      "qemu": {
        "dynamicSection": null,
        "elf64LittleEndianMachine": null,
        "executableBitAccessible": null,
        "fileState": "absent"
      },
      "rootMatchesStandard": true,
      "rootPresent": true
    },
    "sdkProvisionAttempted": false,
    "shaderExecuted": false,
    "sharedGameplayVerified": false,
    "sourceRevision": "a3c481e5a606d68c08b9c2a535206191b707031c"
  },
  "artifact": {
    "id": 16182517780,
    "name": "black-readonly-inventory-aggregate",
    "sizeBytes": 853,
    "digest": "sha256:99a93095bd3a8db20a3c5e7c627ac8e25f1d8065233cd66de1b1559116cd7eee",
    "metadataAndUploadLogAgree": true,
    "independentlyDownloadedAndHashed": false
  },
  "sourceBlobs": {
    "inventory": "ef882838cd4bc320993e09eda5c42188230a1e68",
    "workflow": "9fe478ea3f8195f2cf6b561059c340e4c200fd46"
  }
};
const req=(ok,msg)=>{if(!ok)throw Error(msg)};
const blob=bytes=>createHash("sha1").update("blob "+bytes.length+"\0").update(bytes).digest("hex");
function verify(r){
 req(JSON.stringify(r)===JSON.stringify(expected),"exact retained inventory");
 const a=r.aggregate,p=a.packageInventory,k=a.kvmInventory,s=a.sdkInventory;
 req(a.outcome==="read_only_inventory_observed"&&a.hostMachine==="x86_64"&&r.selfTest.fixtureAssertions===12&&r.selfTest.hostCommandsExecuted===false,"scope");
 for(const key of ["actualLoaderResolutionVerified","aptCacheRefreshed","emulatorExecuted","emulatorVersionCommandExecuted","guestBootObserved","historicalRootCauseVerified","nativeArm64Verified","packageInstallAttempted","permissionsChanged","physicalPhonePairVerified","privateAssetsUsed","rawCommandOutputRetained","sdkProvisionAttempted","shaderExecuted","sharedGameplayVerified"])req(a[key]===false,"no promotion "+key);
 req(p.dpkg.exitCode===1&&p.dpkg.packageState==="unknown"&&p.dpkg.installedVersion===null,"unknown dpkg, not assumed missing");
 req(p.localAptCache.exitCode===0&&p.localAptCache.installedExplicitNone===true&&p.localAptCache.candidateVersion==="1:16.1+dfsg1-2ubuntu10.1","local cache only");
 req(p.loaderCache.exitCode===0&&p.loaderCache.exactSonameEntries===0&&p.loaderCache.explicitX86_64Entries===0,"cache count only");
 req(s.rootMatchesStandard===true&&s.rootPresent===true&&s.packageRevision===null&&s.packageRevisionState==="absent","sdk inventory only");
 for(const bin of [s.launcher,s.qemu])req(bin.fileState==="absent"&&bin.dynamicSection===null&&bin.elf64LittleEndianMachine===null&&bin.executableBitAccessible===null,"no ELF observation");
 req(k.characterDeviceObserved===true&&k.readAccessCheck===false&&k.writeAccessCheck===false&&k.opened===false&&k.accelerationTested===false,"access predicates only");
}
verify(record);
req(blob(read("./runtime_inventory_readonly/inventory.py"))===record.sourceBlobs.inventory,"source pin");
let negatives=0;
function walk(v,path=[]){
 if(v!==null&&typeof v==="object"){for(const [k,x] of Object.entries(v))walk(x,[...path,k]);return;}
 const c=JSON.parse(JSON.stringify(record));let x=c;for(const k of path.slice(0,-1))x=x[k];
 x[path.at(-1)]=v===null?false:typeof v==="boolean"?!v:typeof v==="number"?v+1:"changed";
 let rejected=false;try{verify(c);}catch{rejected=true;}req(rejected,"mutation "+path.join("."));negatives++;
}
walk(record);
console.log(JSON.stringify({run:record.run,archiveOnly:true,negativeControlsRejected:negatives,actualLoaderResolutionVerified:false,historicalRootCauseVerified:false,shaderAcceptance:false}));
